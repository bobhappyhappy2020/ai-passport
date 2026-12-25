#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gamepulse_timer.h"
#include "gamepulse_rule.h"

/* Static slots keep allocation predictable on the ESP32-C3 (no PSRAM). */
#define GAMEPULSE_MAX_ACTIONS 64
#define GAMEPULSE_GAME_ID_MAX 24
#define GAMEPULSE_ACTION_LABEL_MAX 32

typedef struct {
    bool used;
    uint32_t id;             /* Stable ID for AI/tool updates; never a slot index. */
    char game_id[GAMEPULSE_GAME_ID_MAX];
    char label[GAMEPULSE_ACTION_LABEL_MAX];
    uint8_t priority;
    uint32_t order;
    gamepulse_timer_t timer;
    gamepulse_rule_t rule;
} gamepulse_action_t;

typedef struct {
    gamepulse_action_t actions[GAMEPULSE_MAX_ACTIONS];
    uint32_t next_id;
    uint32_t next_order;
} gamepulse_scheduler_t;

void gamepulse_scheduler_init(gamepulse_scheduler_t *scheduler);
int gamepulse_scheduler_add(gamepulse_scheduler_t *scheduler,
                            const char *game_id, const char *label,
                            uint64_t duration_ms, uint8_t priority);
int gamepulse_scheduler_add_rule(gamepulse_scheduler_t *scheduler,
                                 const char *game_id, const char *label,
                                 const gamepulse_rule_t *rule,
                                 uint8_t priority, uint64_t now_ms);
bool gamepulse_scheduler_set_rule(gamepulse_scheduler_t *scheduler, int index,
                                  const gamepulse_rule_t *rule,
                                  uint64_t now_ms);
int gamepulse_scheduler_find_id(const gamepulse_scheduler_t *scheduler,
                                uint32_t action_id);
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
