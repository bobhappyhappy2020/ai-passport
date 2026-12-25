#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "gamepulse_scheduler.h"

typedef enum {
    GAMEPULSE_COMMAND_ADD = 0,
    GAMEPULSE_COMMAND_UPDATE,
    GAMEPULSE_COMMAND_PAUSE,
    GAMEPULSE_COMMAND_RESUME,
    GAMEPULSE_COMMAND_COMPLETE,
    GAMEPULSE_COMMAND_DELETE,
    GAMEPULSE_COMMAND_LIST,
} gamepulse_command_op_t;

typedef enum {
    GAMEPULSE_COMMAND_OK = 0,
    GAMEPULSE_COMMAND_INVALID,
    GAMEPULSE_COMMAND_NOT_FOUND,
    GAMEPULSE_COMMAND_FULL,
    GAMEPULSE_COMMAND_NOT_READY,
} gamepulse_command_status_t;

/* Strings are borrowed for the duration of apply(); no pointers are retained. */
typedef struct {
    gamepulse_command_op_t operation;
    uint32_t timer_id;       /* Required except ADD and LIST. */
    const char *game_id;     /* Required for ADD; optional for UPDATE. */
    const char *label;       /* Required for ADD; optional for UPDATE. */
    uint64_t duration_ms;    /* Required for ADD and UPDATE. */
    uint8_t priority;        /* Used by ADD; retained by UPDATE when omitted. */
    const gamepulse_rule_t *rule; /* Optional custom rule for ADD/UPDATE. */
} gamepulse_command_t;

typedef struct {
    gamepulse_command_status_t status;
    uint32_t timer_id;
    uint8_t timer_count;
} gamepulse_command_result_t;

typedef struct {
    uint32_t timer_id;
    char game_id[GAMEPULSE_GAME_ID_MAX];
    char label[GAMEPULSE_ACTION_LABEL_MAX];
    uint8_t priority;
    gamepulse_timer_state_t state;
    uint64_t remaining_ms;
    gamepulse_rule_t rule;
} gamepulse_timer_snapshot_t;

size_t gamepulse_command_list(const gamepulse_scheduler_t *scheduler,
                              gamepulse_timer_snapshot_t *snapshots,
                              size_t capacity, uint64_t now_ms);

/* Portable command boundary for a future MCP/voice transport adapter. */
gamepulse_command_result_t gamepulse_command_apply(
    gamepulse_scheduler_t *scheduler,
    const gamepulse_command_t *command,
    uint64_t now_ms);
