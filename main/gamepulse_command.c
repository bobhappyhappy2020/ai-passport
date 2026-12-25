#include "gamepulse_command.h"

#include <string.h>

static uint8_t count_timers(const gamepulse_scheduler_t *scheduler)
{
    uint8_t count = 0;
    if (!scheduler) return 0;
    for (int i = 0; i < GAMEPULSE_MAX_ACTIONS; ++i) {
        if (scheduler->actions[i].used) ++count;
    }
    return count;
}

static bool copy_optional(char *destination, size_t capacity,
                          const char *source)
{
    if (!source || source[0] == '\0') return true;
    size_t length = 0;
    while (length < capacity && source[length] != '\0') ++length;
    if (length == 0 || length >= capacity) return false;
    memcpy(destination, source, length + 1);
    return true;
}

gamepulse_command_result_t gamepulse_command_apply(
    gamepulse_scheduler_t *scheduler,
    const gamepulse_command_t *command,
    uint64_t now_ms)
{
    gamepulse_command_result_t result = {
        .status = GAMEPULSE_COMMAND_INVALID,
        .timer_id = 0,
        .timer_count = count_timers(scheduler),
    };
    if (!scheduler || !command) return result;

    if (command->operation == GAMEPULSE_COMMAND_LIST) {
        result.status = GAMEPULSE_COMMAND_OK;
        return result;
    }

    if (command->operation == GAMEPULSE_COMMAND_ADD) {
        if (!command->game_id || !command->label || command->duration_ms == 0) {
            return result;
        }
        const int slot = gamepulse_scheduler_add(
            scheduler, command->game_id, command->label,
            command->duration_ms, command->priority);
        if (slot < 0) {
            result.status = count_timers(scheduler) >= GAMEPULSE_MAX_ACTIONS
                          ? GAMEPULSE_COMMAND_FULL : GAMEPULSE_COMMAND_INVALID;
            result.timer_count = count_timers(scheduler);
            return result;
        }
        if (!gamepulse_scheduler_start(scheduler, slot, now_ms)) {
            (void)gamepulse_scheduler_remove(scheduler, slot);
            return result;
        }
        result.status = GAMEPULSE_COMMAND_OK;
        result.timer_id = scheduler->actions[slot].id;
        result.timer_count = count_timers(scheduler);
        return result;
    }

    const int slot = gamepulse_scheduler_find_id(scheduler, command->timer_id);
    if (slot < 0) {
        result.status = GAMEPULSE_COMMAND_NOT_FOUND;
        return result;
    }

    gamepulse_action_t *action = &scheduler->actions[slot];
    bool ok = false;
    switch (command->operation) {
    case GAMEPULSE_COMMAND_UPDATE:
        if (command->duration_ms == 0 ||
            !copy_optional(action->game_id, sizeof(action->game_id),
                           command->game_id) ||
            !copy_optional(action->label, sizeof(action->label),
                           command->label)) {
            return result;
        }
        if (!gamepulse_timer_init(&action->timer, command->duration_ms)) {
            return result;
        }
        ok = gamepulse_timer_start(&action->timer, now_ms);
        break;
    case GAMEPULSE_COMMAND_PAUSE:
        ok = gamepulse_scheduler_pause(scheduler, slot, now_ms);
        break;
    case GAMEPULSE_COMMAND_RESUME:
        ok = gamepulse_scheduler_resume(scheduler, slot, now_ms);
        break;
    case GAMEPULSE_COMMAND_COMPLETE:
        ok = action->timer.state == GAMEPULSE_TIMER_READY &&
             gamepulse_scheduler_complete(scheduler, slot);
        if (!ok) result.status = GAMEPULSE_COMMAND_NOT_READY;
        break;
    case GAMEPULSE_COMMAND_DELETE:
        ok = gamepulse_scheduler_remove(scheduler, slot);
        break;
    case GAMEPULSE_COMMAND_ADD:
    case GAMEPULSE_COMMAND_LIST:
    default:
        return result;
    }

    if (!ok) {
        if (result.status != GAMEPULSE_COMMAND_NOT_READY) {
            result.status = GAMEPULSE_COMMAND_INVALID;
        }
        return result;
    }

    result.status = GAMEPULSE_COMMAND_OK;
    result.timer_id = command->timer_id;
    result.timer_count = count_timers(scheduler);
    return result;
}
