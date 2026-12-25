#include "gamepulse_tracker_command.h"

static size_t count_trackers(const gamepulse_tracker_store_t *store)
{
    size_t count = 0;
    if (!store) return 0;
    for (int i = 0; i < GAMEPULSE_TRACKER_CAPACITY; ++i) {
        if (store->trackers[i].used) ++count;
    }
    return count;
}

gamepulse_tracker_command_result_t gamepulse_tracker_command_apply(
    gamepulse_tracker_store_t *store,
    const gamepulse_tracker_command_t *command,
    uint64_t monotonic_now_ms, uint64_t wall_now_ms)
{
    gamepulse_tracker_command_result_t result = {
        .status = GAMEPULSE_TRACKER_CMD_INVALID,
        .tracker_id = 0,
        .tracker_count = count_trackers(store),
    };
    if (!store || !command) return result;

    int index = -1;
    switch (command->operation) {
    case GAMEPULSE_TRACKER_CMD_ADD_BAR:
        if (!command->game_id || !command->label) return result;
        index = gamepulse_tracker_add_bar(store, command->game_id,
            command->label, command->type, command->current_value,
            command->target_value, command->units_per_tick,
            command->interval_ms, command->tick_mode, command->alarm_enabled,
            command->priority, monotonic_now_ms, wall_now_ms);
        break;
    case GAMEPULSE_TRACKER_CMD_ADD_COUNTDOWN:
        if (!command->game_id || !command->label) return result;
        index = gamepulse_tracker_add_countdown(store, command->game_id,
            command->label, command->type, command->duration_ms,
            command->start_now, command->alarm_enabled, command->priority,
            monotonic_now_ms);
        break;
    case GAMEPULSE_TRACKER_CMD_ADD_DAILY_RESET:
        if (!command->game_id || !command->label) return result;
        index = gamepulse_tracker_add_daily_reset(store, command->game_id,
            command->label, command->daily_minute, command->utc_offset_minutes,
            command->alarm_enabled, command->priority, wall_now_ms);
        break;
    case GAMEPULSE_TRACKER_CMD_SET_VALUE:
        if (gamepulse_tracker_set_value(store, command->tracker_id,
                command->current_value, monotonic_now_ms, wall_now_ms)) {
            result.status = GAMEPULSE_TRACKER_CMD_OK;
            result.tracker_id = command->tracker_id;
        }
        break;
    case GAMEPULSE_TRACKER_CMD_APPLY_DELTA:
        if (gamepulse_tracker_apply_delta(store, command->tracker_id,
                command->delta, monotonic_now_ms, wall_now_ms)) {
            result.status = GAMEPULSE_TRACKER_CMD_OK;
            result.tracker_id = command->tracker_id;
        }
        break;
    case GAMEPULSE_TRACKER_CMD_START:
        if (gamepulse_tracker_start_cooldown(store, command->tracker_id,
                                              monotonic_now_ms)) {
            result.status = GAMEPULSE_TRACKER_CMD_OK;
            result.tracker_id = command->tracker_id;
        }
        break;
    case GAMEPULSE_TRACKER_CMD_ACKNOWLEDGE:
        if (gamepulse_tracker_acknowledge_daily(store, command->tracker_id,
                                                 wall_now_ms)) {
            result.status = GAMEPULSE_TRACKER_CMD_OK;
            result.tracker_id = command->tracker_id;
        }
        break;
    case GAMEPULSE_TRACKER_CMD_SET_ALARM:
        if (gamepulse_tracker_set_alarm(store, command->tracker_id,
                                        command->alarm_enabled)) {
            result.status = GAMEPULSE_TRACKER_CMD_OK;
            result.tracker_id = command->tracker_id;
        }
        break;
    case GAMEPULSE_TRACKER_CMD_DELETE:
        if (gamepulse_tracker_remove(store, command->tracker_id)) {
            result.status = GAMEPULSE_TRACKER_CMD_OK;
            result.tracker_id = command->tracker_id;
        }
        break;
    default:
        return result;
    }

    if (command->operation <= GAMEPULSE_TRACKER_CMD_ADD_DAILY_RESET) {
        if (index < 0) {
            result.status = count_trackers(store) >= GAMEPULSE_TRACKER_CAPACITY
                ? GAMEPULSE_TRACKER_CMD_FULL : GAMEPULSE_TRACKER_CMD_INVALID;
        } else {
            result.status = GAMEPULSE_TRACKER_CMD_OK;
            result.tracker_id = store->trackers[index].id;
        }
    } else if (result.status != GAMEPULSE_TRACKER_CMD_OK) {
        result.status = gamepulse_tracker_find_id(store, command->tracker_id) < 0
            ? GAMEPULSE_TRACKER_CMD_NOT_FOUND : GAMEPULSE_TRACKER_CMD_INVALID;
    }
    result.tracker_count = count_trackers(store);
    return result;
}
