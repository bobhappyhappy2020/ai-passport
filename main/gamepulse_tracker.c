#include "gamepulse_tracker.h"

#include <limits.h>
#include <string.h>

#define DAY_MS UINT64_C(86400000)
#define MINUTE_MS UINT64_C(60000)

static size_t bounded_length(const char *value, size_t limit)
{
    size_t length = 0;
    if (!value) return limit;
    while (length < limit && value[length] != '\0') ++length;
    return length;
}

static bool valid_text(const char *game_id, const char *label)
{
    const size_t game_len = bounded_length(game_id, GAMEPULSE_TRACKER_GAME_ID_MAX);
    const size_t label_len = bounded_length(label, GAMEPULSE_TRACKER_LABEL_MAX);
    return game_len > 0 && game_len < GAMEPULSE_TRACKER_GAME_ID_MAX &&
           label_len > 0 && label_len < GAMEPULSE_TRACKER_LABEL_MAX;
}

void gamepulse_tracker_store_init(gamepulse_tracker_store_t *store)
{
    if (!store) return;
    memset(store, 0, sizeof(*store));
    store->next_id = 1;
}

static int allocate_tracker(gamepulse_tracker_store_t *store,
                            const char *game_id, const char *label,
                            gamepulse_tracker_type_t type,
                            bool alarm_enabled, uint8_t priority)
{
    if (!store || !valid_text(game_id, label)) return -1;
    for (int i = 0; i < GAMEPULSE_TRACKER_CAPACITY; ++i) {
        gamepulse_tracker_t *tracker = &store->trackers[i];
        if (tracker->used) continue;
        memset(tracker, 0, sizeof(*tracker));
        tracker->used = true;
        tracker->id = store->next_id++;
        if (tracker->id == 0) tracker->id = store->next_id++;
        tracker->order = store->next_order++;
        memcpy(tracker->game_id, game_id, strlen(game_id) + 1);
        memcpy(tracker->label, label, strlen(label) + 1);
        tracker->type = type;
        tracker->alarm_enabled = alarm_enabled;
        tracker->priority = priority;
        return i;
    }
    return -1;
}

int gamepulse_tracker_add_bar(
    gamepulse_tracker_store_t *store, const char *game_id, const char *label,
    gamepulse_tracker_type_t type, uint32_t current_value,
    uint32_t target_value, uint32_t units_per_tick, uint64_t interval_ms,
    gamepulse_tick_mode_t tick_mode, bool alarm_enabled, uint8_t priority,
    uint64_t monotonic_now_ms, uint64_t wall_now_ms)
{
    if ((type != GAMEPULSE_TRACKER_REGENERATION &&
         type != GAMEPULSE_TRACKER_DRAIN) ||
        units_per_tick == 0 || interval_ms == 0 ||
        (tick_mode != GAMEPULSE_TICK_ELAPSED &&
         tick_mode != GAMEPULSE_TICK_CLOCK_MARKS) ||
        (type == GAMEPULSE_TRACKER_REGENERATION &&
         current_value > target_value) ||
        (type == GAMEPULSE_TRACKER_DRAIN &&
         current_value < target_value) ||
        (tick_mode == GAMEPULSE_TICK_CLOCK_MARKS && wall_now_ms == 0)) {
        return -1;
    }

    const int index = allocate_tracker(store, game_id, label, type,
                                       alarm_enabled, priority);
    if (index < 0) return -1;
    gamepulse_tracker_t *tracker = &store->trackers[index];
    tracker->current_value = current_value;
    tracker->target_value = target_value;
    tracker->units_per_tick = units_per_tick;
    tracker->interval_ms = interval_ms;
    tracker->tick_mode = tick_mode;
    tracker->anchor_monotonic_ms = monotonic_now_ms;
    tracker->anchor_wall_ms = wall_now_ms;
    tracker->state = current_value == target_value
                   ? GAMEPULSE_TRACKER_READY : GAMEPULSE_TRACKER_ACTIVE;
    return index;
}

int gamepulse_tracker_add_countdown(
    gamepulse_tracker_store_t *store, const char *game_id, const char *label,
    gamepulse_tracker_type_t type, uint64_t duration_ms, bool start_now,
    bool alarm_enabled, uint8_t priority, uint64_t monotonic_now_ms)
{
    if ((type != GAMEPULSE_TRACKER_MANUAL_COUNTDOWN &&
         type != GAMEPULSE_TRACKER_FIXED_COOLDOWN) || duration_ms == 0) {
        return -1;
    }
    const int index = allocate_tracker(store, game_id, label, type,
                                       alarm_enabled, priority);
    if (index < 0) return -1;
    gamepulse_tracker_t *tracker = &store->trackers[index];
    tracker->duration_ms = duration_ms;
    tracker->remaining_ms = duration_ms;
    tracker->state = start_now ? GAMEPULSE_TRACKER_ACTIVE
                               : GAMEPULSE_TRACKER_IDLE;
    if (start_now) tracker->started_monotonic_ms = monotonic_now_ms;
    return index;
}

int gamepulse_tracker_add_daily_reset(
    gamepulse_tracker_store_t *store, const char *game_id, const char *label,
    uint16_t daily_minute, int16_t utc_offset_minutes, bool alarm_enabled,
    uint8_t priority, uint64_t wall_now_ms)
{
    if (daily_minute >= 1440 || utc_offset_minutes < -840 ||
        utc_offset_minutes > 840 || wall_now_ms == 0 ||
        wall_now_ms > (uint64_t)INT64_MAX) return -1;
    const int index = allocate_tracker(store, game_id, label,
        GAMEPULSE_TRACKER_DAILY_RESET, alarm_enabled, priority);
    if (index < 0) return -1;
    gamepulse_tracker_t *tracker = &store->trackers[index];
    tracker->daily_minute = daily_minute;
    tracker->utc_offset_minutes = utc_offset_minutes;
    const int64_t offset_ms =
        (int64_t)utc_offset_minutes * (int64_t)MINUTE_MS;
    if (offset_ms > 0 &&
        wall_now_ms > (uint64_t)(INT64_MAX - offset_ms)) {
        memset(tracker, 0, sizeof(*tracker));
        return -1;
    }
    const int64_t local_now = (int64_t)wall_now_ms + offset_ms;
    if (local_now < 0) {
        memset(tracker, 0, sizeof(*tracker));
        return -1;
    }
    const int64_t local_day = local_now / (int64_t)DAY_MS;
    const uint16_t local_minute =
        (uint16_t)(((uint64_t)local_now % DAY_MS) / MINUTE_MS);
    tracker->last_acknowledged_local_day =
        local_minute >= daily_minute ? local_day : local_day - 1;
    tracker->state = GAMEPULSE_TRACKER_ACTIVE;
    return index;
}

int gamepulse_tracker_find_id(const gamepulse_tracker_store_t *store,
                              uint32_t tracker_id)
{
    if (!store || tracker_id == 0) return -1;
    for (int i = 0; i < GAMEPULSE_TRACKER_CAPACITY; ++i) {
        if (store->trackers[i].used &&
            store->trackers[i].id == tracker_id) return i;
    }
    return -1;
}

static bool update_bar(const gamepulse_tracker_t *tracker,
                       uint64_t monotonic_now_ms, uint64_t wall_now_ms,
                       uint32_t *current_value, uint64_t *remaining_ms)
{
    if (tracker->type != GAMEPULSE_TRACKER_REGENERATION &&
        tracker->type != GAMEPULSE_TRACKER_DRAIN) return false;
    uint64_t elapsed = 0;
    uint64_t until_tick = 0;
    if (tracker->tick_mode == GAMEPULSE_TICK_ELAPSED) {
        if (monotonic_now_ms >= tracker->anchor_monotonic_ms)
            elapsed = monotonic_now_ms - tracker->anchor_monotonic_ms;
        const uint64_t ticks = elapsed / tracker->interval_ms;
        until_tick = tracker->interval_ms - (elapsed % tracker->interval_ms);
        uint64_t change = ticks > UINT64_MAX / tracker->units_per_tick
                        ? UINT64_MAX
                        : ticks * (uint64_t)tracker->units_per_tick;
        if (tracker->type == GAMEPULSE_TRACKER_REGENERATION) {
            const uint32_t distance = tracker->target_value -
                                      tracker->current_value;
            *current_value = change >= distance ? tracker->target_value
                : tracker->current_value + (uint32_t)change;
        } else {
            const uint32_t distance = tracker->current_value -
                                      tracker->target_value;
            *current_value = change >= distance ? tracker->target_value
                : tracker->current_value - (uint32_t)change;
        }
    } else {
        if (wall_now_ms == 0 || wall_now_ms < tracker->anchor_wall_ms)
            return false;
        const uint64_t anchor_tick = tracker->anchor_wall_ms /
                                     tracker->interval_ms;
        const uint64_t current_tick = wall_now_ms / tracker->interval_ms;
        const uint64_t ticks = current_tick - anchor_tick;
        until_tick = tracker->interval_ms -
                     (wall_now_ms % tracker->interval_ms);
        uint64_t change = ticks > UINT64_MAX / tracker->units_per_tick
                        ? UINT64_MAX
                        : ticks * (uint64_t)tracker->units_per_tick;
        if (tracker->type == GAMEPULSE_TRACKER_REGENERATION) {
            const uint32_t distance = tracker->target_value -
                                      tracker->current_value;
            *current_value = change >= distance ? tracker->target_value
                : tracker->current_value + (uint32_t)change;
        } else {
            const uint32_t distance = tracker->current_value -
                                      tracker->target_value;
            *current_value = change >= distance ? tracker->target_value
                : tracker->current_value - (uint32_t)change;
        }
    }

    const uint32_t distance = tracker->type == GAMEPULSE_TRACKER_REGENERATION
        ? tracker->target_value - *current_value
        : *current_value - tracker->target_value;
    if (distance == 0) {
        *remaining_ms = 0;
        return true;
    }
    const uint64_t ticks_needed = distance / tracker->units_per_tick +
        ((distance % tracker->units_per_tick) != 0);
    if (ticks_needed - 1 > (UINT64_MAX - until_tick) / tracker->interval_ms)
        return false;
    *remaining_ms = until_tick + (ticks_needed - 1) * tracker->interval_ms;
    return true;
}

static bool evaluate(const gamepulse_tracker_t *tracker,
                    uint64_t monotonic_now_ms, uint64_t wall_now_ms,
                    gamepulse_tracker_snapshot_t *snapshot)
{
    snapshot->tracker_id = tracker->id;
    snapshot->order = tracker->order;
    memcpy(snapshot->game_id, tracker->game_id, sizeof(snapshot->game_id));
    memcpy(snapshot->label, tracker->label, sizeof(snapshot->label));
    snapshot->type = tracker->type;
    snapshot->alarm_enabled = tracker->alarm_enabled;
    snapshot->priority = tracker->priority;
    snapshot->current_value = tracker->current_value;
    snapshot->target_value = tracker->target_value;
    snapshot->due_wall_ms = 0;
    snapshot->state = tracker->state;
    snapshot->remaining_ms = 0;

    if (tracker->type == GAMEPULSE_TRACKER_REGENERATION ||
        tracker->type == GAMEPULSE_TRACKER_DRAIN) {
        if (!update_bar(tracker, monotonic_now_ms, wall_now_ms,
                        &snapshot->current_value, &snapshot->remaining_ms))
            return false;
        snapshot->state = snapshot->remaining_ms == 0
                        ? GAMEPULSE_TRACKER_READY : GAMEPULSE_TRACKER_ACTIVE;
        if (wall_now_ms != 0 &&
            snapshot->remaining_ms <= UINT64_MAX - wall_now_ms)
            snapshot->due_wall_ms = wall_now_ms + snapshot->remaining_ms;
        return true;
    }

    if (tracker->type == GAMEPULSE_TRACKER_MANUAL_COUNTDOWN ||
        tracker->type == GAMEPULSE_TRACKER_FIXED_COOLDOWN) {
        if (tracker->state == GAMEPULSE_TRACKER_ACTIVE) {
            const uint64_t elapsed = monotonic_now_ms >=
                tracker->started_monotonic_ms
                ? monotonic_now_ms - tracker->started_monotonic_ms : 0;
            snapshot->remaining_ms = elapsed >= tracker->remaining_ms
                ? 0 : tracker->remaining_ms - elapsed;
            snapshot->state = snapshot->remaining_ms == 0
                            ? GAMEPULSE_TRACKER_READY : GAMEPULSE_TRACKER_ACTIVE;
        } else if (tracker->state == GAMEPULSE_TRACKER_IDLE) {
            snapshot->remaining_ms = 0;
            snapshot->state = GAMEPULSE_TRACKER_IDLE;
        } else {
            snapshot->remaining_ms = tracker->remaining_ms;
        }
        if (wall_now_ms != 0 &&
            snapshot->remaining_ms <= UINT64_MAX - wall_now_ms)
            snapshot->due_wall_ms = wall_now_ms + snapshot->remaining_ms;
        return true;
    }

    if (tracker->type == GAMEPULSE_TRACKER_DAILY_RESET) {
        if (wall_now_ms == 0) return false;
        if (wall_now_ms > (uint64_t)INT64_MAX) return false;
        const int64_t offset_ms =
            (int64_t)tracker->utc_offset_minutes * (int64_t)MINUTE_MS;
        if (offset_ms > 0 &&
            wall_now_ms > (uint64_t)(INT64_MAX - offset_ms)) return false;
        const int64_t local_now = (int64_t)wall_now_ms + offset_ms;
        if (local_now < 0) return false;
        const int64_t local_day = local_now / (int64_t)DAY_MS;
        const uint16_t local_minute =
            (uint16_t)(((uint64_t)local_now % DAY_MS) / MINUTE_MS);
        const bool due_today = local_minute >= tracker->daily_minute;
        if (due_today &&
            tracker->last_acknowledged_local_day < local_day) {
            const uint64_t due_local =
                (uint64_t)local_day * DAY_MS +
                (uint64_t)tracker->daily_minute * MINUTE_MS;
            if (due_local > (uint64_t)INT64_MAX ||
                (offset_ms < 0 && due_local >
                 (uint64_t)(INT64_MAX + offset_ms))) return false;
            const int64_t due_utc = (int64_t)due_local - offset_ms;
            if (due_utc < 0) return false;
            snapshot->due_wall_ms = (uint64_t)due_utc;
            snapshot->remaining_ms = 0;
            snapshot->state = GAMEPULSE_TRACKER_READY;
            return true;
        }

        int64_t target_day = local_day;
        if (due_today) ++target_day;
        if (target_day < 0 ||
            (uint64_t)target_day > (uint64_t)INT64_MAX / DAY_MS)
            return false;
        const uint64_t due_local = (uint64_t)target_day * DAY_MS +
            (uint64_t)tracker->daily_minute * MINUTE_MS;
        if (due_local > (uint64_t)INT64_MAX ||
            (offset_ms < 0 && due_local >
             (uint64_t)(INT64_MAX + offset_ms))) return false;
        const int64_t due_utc = (int64_t)due_local - offset_ms;
        if (due_utc < 0) return false;
        snapshot->due_wall_ms = (uint64_t)due_utc;
        snapshot->remaining_ms = snapshot->due_wall_ms - wall_now_ms;
        snapshot->state = GAMEPULSE_TRACKER_ACTIVE;
        return true;
    }
    return false;
}

bool gamepulse_tracker_snapshot(const gamepulse_tracker_store_t *store,
                                uint32_t tracker_id,
                                uint64_t monotonic_now_ms,
                                uint64_t wall_now_ms,
                                gamepulse_tracker_snapshot_t *snapshot)
{
    if (!store || !snapshot) return false;
    const int index = gamepulse_tracker_find_id(store, tracker_id);
    return index >= 0 && evaluate(&store->trackers[index], monotonic_now_ms,
                                  wall_now_ms, snapshot);
}

bool gamepulse_tracker_set_value(gamepulse_tracker_store_t *store,
                                 uint32_t tracker_id, uint32_t current_value,
                                 uint64_t monotonic_now_ms,
                                 uint64_t wall_now_ms)
{
    const int index = gamepulse_tracker_find_id(store, tracker_id);
    if (index < 0) return false;
    gamepulse_tracker_t *tracker = &store->trackers[index];
    if (tracker->type != GAMEPULSE_TRACKER_REGENERATION &&
        tracker->type != GAMEPULSE_TRACKER_DRAIN) return false;
    if ((tracker->type == GAMEPULSE_TRACKER_REGENERATION &&
         current_value > tracker->target_value) ||
        (tracker->type == GAMEPULSE_TRACKER_DRAIN &&
         current_value < tracker->target_value) ||
        (tracker->tick_mode == GAMEPULSE_TICK_CLOCK_MARKS && wall_now_ms == 0))
        return false;
    tracker->current_value = current_value;
    tracker->anchor_monotonic_ms = monotonic_now_ms;
    tracker->anchor_wall_ms = wall_now_ms;
    tracker->state = current_value == tracker->target_value
                   ? GAMEPULSE_TRACKER_READY : GAMEPULSE_TRACKER_ACTIVE;
    return true;
}

bool gamepulse_tracker_apply_delta(gamepulse_tracker_store_t *store,
                                   uint32_t tracker_id, int64_t delta,
                                   uint64_t monotonic_now_ms,
                                   uint64_t wall_now_ms)
{
    const int index = gamepulse_tracker_find_id(store, tracker_id);
    if (index < 0) return false;
    const gamepulse_tracker_t *tracker = &store->trackers[index];
    if (tracker->type != GAMEPULSE_TRACKER_REGENERATION &&
        tracker->type != GAMEPULSE_TRACKER_DRAIN) return false;

    gamepulse_tracker_snapshot_t current;
    if (!evaluate(tracker, monotonic_now_ms, wall_now_ms, &current))
        return false;
    const uint32_t value = current.current_value;
    if ((delta > 0 && (uint64_t)delta > (uint64_t)UINT32_MAX - value) ||
        (delta < 0 && (uint64_t)(-(delta + 1)) + 1 > value)) return false;
    const uint32_t updated = delta >= 0
        ? value + (uint32_t)delta
        : value - (uint32_t)(-(delta + 1)) - 1U;
    if ((tracker->type == GAMEPULSE_TRACKER_REGENERATION &&
         updated > tracker->target_value) ||
        (tracker->type == GAMEPULSE_TRACKER_DRAIN &&
         updated < tracker->target_value)) return false;
    return gamepulse_tracker_set_value(store, tracker_id, updated,
                                       monotonic_now_ms, wall_now_ms);
}

bool gamepulse_tracker_acknowledge_daily(gamepulse_tracker_store_t *store,
                                          uint32_t tracker_id,
                                          uint64_t wall_now_ms)
{
    const int index = gamepulse_tracker_find_id(store, tracker_id);
    if (index < 0 || wall_now_ms == 0 ||
        wall_now_ms > (uint64_t)INT64_MAX) return false;
    gamepulse_tracker_t *tracker = &store->trackers[index];
    if (tracker->type != GAMEPULSE_TRACKER_DAILY_RESET) return false;
    const int64_t offset_ms =
        (int64_t)tracker->utc_offset_minutes * (int64_t)MINUTE_MS;
    if (offset_ms > 0 &&
        wall_now_ms > (uint64_t)(INT64_MAX - offset_ms)) return false;
    const int64_t local_now = (int64_t)wall_now_ms + offset_ms;
    if (local_now < 0) return false;
    const int64_t local_day = local_now / (int64_t)DAY_MS;
    const uint16_t local_minute =
        (uint16_t)(((uint64_t)local_now % DAY_MS) / MINUTE_MS);
    if (local_minute < tracker->daily_minute ||
        tracker->last_acknowledged_local_day >= local_day) return false;
    tracker->last_acknowledged_local_day = local_day;
    return true;
}

bool gamepulse_tracker_start_cooldown(gamepulse_tracker_store_t *store,
                                      uint32_t tracker_id,
                                      uint64_t monotonic_now_ms)
{
    const int index = gamepulse_tracker_find_id(store, tracker_id);
    if (index < 0) return false;
    gamepulse_tracker_t *tracker = &store->trackers[index];
    if (tracker->type != GAMEPULSE_TRACKER_FIXED_COOLDOWN &&
        tracker->type != GAMEPULSE_TRACKER_MANUAL_COUNTDOWN) return false;
    tracker->remaining_ms = tracker->duration_ms;
    tracker->started_monotonic_ms = monotonic_now_ms;
    tracker->state = GAMEPULSE_TRACKER_ACTIVE;
    return true;
}

bool gamepulse_tracker_set_alarm(gamepulse_tracker_store_t *store,
                                 uint32_t tracker_id, bool enabled)
{
    const int index = gamepulse_tracker_find_id(store, tracker_id);
    if (index < 0) return false;
    store->trackers[index].alarm_enabled = enabled;
    return true;
}

bool gamepulse_tracker_remove(gamepulse_tracker_store_t *store,
                              uint32_t tracker_id)
{
    const int index = gamepulse_tracker_find_id(store, tracker_id);
    if (index < 0) return false;
    memset(&store->trackers[index], 0, sizeof(store->trackers[index]));
    return true;
}

static bool comes_before(const gamepulse_tracker_snapshot_t *left,
                         const gamepulse_tracker_snapshot_t *right)
{
    const bool left_ready = left->state == GAMEPULSE_TRACKER_READY;
    const bool right_ready = right->state == GAMEPULSE_TRACKER_READY;
    if (left_ready != right_ready) return left_ready;
    if (left->remaining_ms != right->remaining_ms)
        return left->remaining_ms < right->remaining_ms;
    if (left->priority != right->priority)
        return left->priority > right->priority;
    return left->order < right->order;
}

size_t gamepulse_tracker_top(const gamepulse_tracker_store_t *store,
                             gamepulse_tracker_snapshot_t *snapshots,
                             size_t capacity, uint64_t monotonic_now_ms,
                             uint64_t wall_now_ms)
{
    if (!store) return 0;
    size_t total = 0;
    size_t written = 0;
    for (int i = 0; i < GAMEPULSE_TRACKER_CAPACITY; ++i) {
        const gamepulse_tracker_t *tracker = &store->trackers[i];
        if (!tracker->used) continue;
        gamepulse_tracker_snapshot_t candidate;
        if (!evaluate(tracker, monotonic_now_ms, wall_now_ms, &candidate) ||
            candidate.state == GAMEPULSE_TRACKER_IDLE) continue;
        ++total;
        if (!snapshots || capacity == 0) continue;

        size_t position = 0;
        while (position < written &&
               !comes_before(&candidate, &snapshots[position])) ++position;
        if (position >= capacity) continue;
        const size_t last = written < capacity ? written : capacity - 1;
        for (size_t j = last; j > position; --j)
            snapshots[j] = snapshots[j - 1];
        snapshots[position] = candidate;
        if (written < capacity) ++written;
    }
    return total;
}
