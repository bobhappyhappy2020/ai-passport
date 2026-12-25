#include "gamepulse_scheduler.h"

#include <string.h>

static const gamepulse_game_profile_t s_games[GAMEPULSE_GAME_COUNT] = {
    { "torn", "Torn" },
    { "hobowars", "HoboWars" },
    { "masked-city", "Masked City" },
    { "zed-city", "Zed City" },
    { "cartel-empire", "Cartel Empire" },
};

const gamepulse_game_profile_t *gamepulse_games(size_t *count)
{
    if (count) *count = GAMEPULSE_GAME_COUNT;
    return s_games;
}

void gamepulse_scheduler_init(gamepulse_scheduler_t *scheduler)
{
    if (!scheduler) return;
    memset(scheduler, 0, sizeof(*scheduler));
}

static gamepulse_action_t *get_action(gamepulse_scheduler_t *scheduler,
                                      int index)
{
    if (!scheduler || index < 0 || index >= GAMEPULSE_MAX_ACTIONS) return NULL;
    gamepulse_action_t *action = &scheduler->actions[index];
    return action->used ? action : NULL;
}

int gamepulse_scheduler_add(gamepulse_scheduler_t *scheduler,
                            uint8_t game_index, const char *label,
                            uint64_t duration_ms, uint8_t priority)
{
    if (!scheduler || game_index >= GAMEPULSE_GAME_COUNT || !label ||
        label[0] == '\0' || duration_ms == 0) return -1;

    const size_t label_len = strlen(label);
    if (label_len >= GAMEPULSE_ACTION_LABEL_MAX) return -1;

    for (int i = 0; i < GAMEPULSE_MAX_ACTIONS; ++i) {
        gamepulse_action_t *action = &scheduler->actions[i];
        if (action->used) continue;
        if (!gamepulse_timer_init(&action->timer, duration_ms)) return -1;
        action->used = true;
        action->game_index = game_index;
        action->priority = priority;
        action->order = scheduler->next_order++;
        memcpy(action->label, label, label_len + 1);
        return i;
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
