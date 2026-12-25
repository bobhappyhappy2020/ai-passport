#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gamepulse_timer.h"

#define GAMEPULSE_GAME_COUNT 5
#define GAMEPULSE_MAX_ACTIONS 16
#define GAMEPULSE_ACTION_LABEL_MAX 24

typedef struct {
    const char *id;
    const char *name;
} gamepulse_game_profile_t;

typedef struct {
    bool used;
    uint8_t game_index;
    uint8_t priority;
    uint32_t order;
    char label[GAMEPULSE_ACTION_LABEL_MAX];
    gamepulse_timer_t timer;
} gamepulse_action_t;

typedef struct {
    gamepulse_action_t actions[GAMEPULSE_MAX_ACTIONS];
    uint32_t next_order;
} gamepulse_scheduler_t;

const gamepulse_game_profile_t *gamepulse_games(size_t *count);
void gamepulse_scheduler_init(gamepulse_scheduler_t *scheduler);
int gamepulse_scheduler_add(gamepulse_scheduler_t *scheduler,
                            uint8_t game_index, const char *label,
                            uint64_t duration_ms, uint8_t priority);
bool gamepulse_scheduler_remove(gamepulse_scheduler_t *scheduler, int index);
bool gamepulse_scheduler_start(gamepulse_scheduler_t *scheduler, int index,
                               uint64_t now_ms);
bool gamepulse_scheduler_pause(gamepulse_scheduler_t *scheduler, int index,
                               uint64_t now_ms);
bool gamepulse_scheduler_resume(gamepulse_scheduler_t *scheduler, int index,
                                uint64_t now_ms);
bool gamepulse_scheduler_complete(gamepulse_scheduler_t *scheduler, int index);
bool gamepulse_scheduler_reset(gamepulse_scheduler_t *scheduler, int index);
void gamepulse_scheduler_update(gamepulse_scheduler_t *scheduler,
                                uint64_t now_ms);
int gamepulse_scheduler_next(const gamepulse_scheduler_t *scheduler,
                             uint64_t now_ms);
