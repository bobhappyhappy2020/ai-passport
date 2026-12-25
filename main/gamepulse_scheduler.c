#include "gamepulse_scheduler.h"

#include <string.h>

#include "gamepulse_rule.h"

static size_t bounded_length(const char *value, size_t limit)
{
    size_t length = 0;
    if (!value) return limit;
    while (length < limit && value[length] != '\0') ++length;
    return length;
}

void gamepulse_scheduler_init(gamepulse_scheduler_t *scheduler)
{
    if (!scheduler) return;
    memset(scheduler, 0, sizeof(*scheduler));
    scheduler->next_id = 1;
}

static gamepulse_action_t *get_action(gamepulse_scheduler_t *scheduler,
                                      int index)
{
    if (!scheduler || index < 0 || index >= GAMEPULSE_MAX_ACTIONS) return NULL;
    gamepulse_action_t *action = &scheduler->actions[index];
    return action->used ? action : NULL;
}

int gamepulse_scheduler_add(gamepulse_scheduler_t *scheduler,
                            const char *game_id, const char *label,
                            uint64_t duration_ms, uint8_t priority)
{
    if (!scheduler || !game_id || !label || duration_ms == 0) return -1;

    const size_t game_len = bounded_length(game_id, GAMEPULSE_GAME_ID_MAX);
    const size_t label_len = bounded_length(label, GAMEPULSE_ACTION_LABEL_MAX);
    if (game_len == 0 || game_len >= GAMEPULSE_GAME_ID_MAX ||
        label_len == 0 || label_len >= GAMEPULSE_ACTION_LABEL_MAX) return -1;

    for (int i = 0; i < GAMEPULSE_MAX_ACTIONS; ++i) {
        gamepulse_action_t *action = &scheduler->actions[i];
        if (action->used) continue;
        if (!gamepulse_timer_init(&action->timer, duration_ms)) return -1;

        uint32_t id = scheduler->next_id++;
        if (id == 0) id = scheduler->next_id++;
        action->used = true;
        action->id = id;
        action->priority = priority;
        action->order = scheduler->next_order++;
        memcpy(action->game_id, game_id, game_len + 1);
        memcpy(action->label, label, label_len + 1);
        action->rule.type = GAMEPULSE_RULE_FIXED_COUNTDOWN;
        action->rule.duration_ms = duration_ms;
        return i;
    }
    return -1;
}

int gamepulse_scheduler_add_rule(gamepulse_scheduler_t *scheduler,
                                 const char *game_id, const char *label,
                                 const gamepulse_rule_t *rule,
                                 uint8_t priority, uint64_t now_ms)
{
    uint64_t duration_ms = 0;
    if (!gamepulse_rule_duration_ms(rule, &duration_ms)) return -1;
    const uint64_t timer_duration = duration_ms == 0 ? 1 : duration_ms;
    const int index = gamepulse_scheduler_add(
        scheduler, game_id, label, timer_duration, priority);
    if (index < 0) return -1;

    gamepulse_action_t *action = &scheduler->actions[index];
    action->rule = *rule;
    if (duration_ms == 0) {
        action->timer.remaining_ms = 0;
        action->timer.state = GAMEPULSE_TIMER_READY;
    } else if (!gamepulse_timer_start(&action->timer, now_ms)) {
        (void)gamepulse_scheduler_remove(scheduler, index);
        return -1;
    }
    return index;
}

bool gamepulse_scheduler_set_rule(gamepulse_scheduler_t *scheduler, int index,
                                  const gamepulse_rule_t *rule,
                                  uint64_t now_ms)
{
    gamepulse_action_t *action = get_action(scheduler, index);
    uint64_t duration_ms = 0;
    if (!action || !gamepulse_rule_duration_ms(rule, &duration_ms)) return false;

    const uint64_t timer_duration = duration_ms == 0 ? 1 : duration_ms;
    if (!gamepulse_timer_init(&action->timer, timer_duration)) return false;
    action->rule = *rule;
    if (duration_ms == 0) {
        action->timer.remaining_ms = 0;
        action->timer.state = GAMEPULSE_TIMER_READY;
        return true;
    }
    return gamepulse_timer_start(&action->timer, now_ms);
}

int gamepulse_scheduler_find_id(const gamepulse_scheduler_t *scheduler,
                                uint32_t action_id)
{
    if (!scheduler || action_id == 0) return -1;
    for (int i = 0; i < GAMEPULSE_MAX_ACTIONS; ++i) {
        const gamepulse_action_t *action = &scheduler->actions[i];
        if (action->used && action->id == action_id) return i;
    }
    return -1;
}

bool gamepulse_scheduler_remove(gamepulse_scheduler_t *scheduler, int index)
{
    gamepulse_action_t *action = get_action(scheduler, index);
    if (!action) return false;
    memset(action, 0, sizeof(*action));
    return true;
}

bool gamepulse_scheduler_start(gamepulse_scheduler_t *scheduler, int index,
                               uint64_t now_ms)
{
    gamepulse_action_t *action = get_action(scheduler, index);
    return action && gamepulse_timer_start(&action->timer, now_ms);
}

bool gamepulse_scheduler_pause(gamepulse_scheduler_t *scheduler, int index,
                               uint64_t now_ms)
{
    gamepulse_action_t *action = get_action(scheduler, index);
    return action && gamepulse_timer_pause(&action->timer, now_ms);
}

bool gamepulse_scheduler_resume(gamepulse_scheduler_t *scheduler, int index,
                                uint64_t now_ms)
{
    gamepulse_action_t *action = get_action(scheduler, index);
    return action && gamepulse_timer_resume(&action->timer, now_ms);
}

bool gamepulse_scheduler_complete(gamepulse_scheduler_t *scheduler, int index)
{
    gamepulse_action_t *action = get_action(scheduler, index);
    return action && gamepulse_timer_complete(&action->timer);
}

bool gamepulse_scheduler_reset(gamepulse_scheduler_t *scheduler, int index)
{
    gamepulse_action_t *action = get_action(scheduler, index);
    return action && gamepulse_timer_reset(&action->timer);
}

void gamepulse_scheduler_update(gamepulse_scheduler_t *scheduler,
                                uint64_t now_ms)
{
    if (!scheduler) return;
    for (int i = 0; i < GAMEPULSE_MAX_ACTIONS; ++i) {
        gamepulse_action_t *action = get_action(scheduler, i);
        if (action) (void)gamepulse_timer_update(&action->timer, now_ms);
    }
}

int gamepulse_scheduler_next(const gamepulse_scheduler_t *scheduler,
                             uint64_t now_ms)
{
    if (!scheduler) return -1;

    int best_index = -1;
    uint64_t best_remaining = UINT64_MAX;
    uint8_t best_priority = 0;
    uint32_t best_order = UINT32_MAX;

    for (int i = 0; i < GAMEPULSE_MAX_ACTIONS; ++i) {
        const gamepulse_action_t *action = &scheduler->actions[i];
        if (!action->used ||
            (action->timer.state != GAMEPULSE_TIMER_RUNNING &&
             action->timer.state != GAMEPULSE_TIMER_READY)) continue;

        const uint64_t remaining =
            gamepulse_timer_remaining_ms(&action->timer, now_ms);
        if (best_index < 0 || remaining < best_remaining ||
            (remaining == best_remaining && action->priority > best_priority) ||
            (remaining == best_remaining && action->priority == best_priority &&
             action->order < best_order)) {
            best_index = i;
            best_remaining = remaining;
            best_priority = action->priority;
            best_order = action->order;
        }
    }
    return best_index;
}
