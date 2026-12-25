#pragma once

#include <stdbool.h>
#include <stdint.h>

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
} gamepulse_command_t;

typedef struct {
    gamepulse_command_status_t status;
    uint32_t timer_id;
    uint8_t timer_count;
} gamepulse_command_result_t;

/* Portable command boundary for a future MCP/voice transport adapter. */
gamepulse_command_result_t gamepulse_command_apply(
    gamepulse_scheduler_t *scheduler,
    const gamepulse_command_t *command,
    uint64_t now_ms);
