#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gamepulse_tracker.h"

typedef enum {
    GAMEPULSE_TRACKER_CMD_ADD_BAR = 0,
    GAMEPULSE_TRACKER_CMD_ADD_COUNTDOWN,
    GAMEPULSE_TRACKER_CMD_ADD_DAILY_RESET,
    GAMEPULSE_TRACKER_CMD_SET_VALUE,
    GAMEPULSE_TRACKER_CMD_APPLY_DELTA,
    GAMEPULSE_TRACKER_CMD_START,
    GAMEPULSE_TRACKER_CMD_ACKNOWLEDGE,
    GAMEPULSE_TRACKER_CMD_SET_ALARM,
    GAMEPULSE_TRACKER_CMD_DELETE,
} gamepulse_tracker_command_op_t;

typedef enum {
    GAMEPULSE_TRACKER_CMD_OK = 0,
    GAMEPULSE_TRACKER_CMD_INVALID,
    GAMEPULSE_TRACKER_CMD_NOT_FOUND,
    GAMEPULSE_TRACKER_CMD_FULL,
} gamepulse_tracker_command_status_t;

/* String and rule fields are borrowed only for the duration of apply(). */
typedef struct {
    gamepulse_tracker_command_op_t operation;
    uint32_t tracker_id;
    const char *game_id;
    const char *label;
    gamepulse_tracker_type_t type;
    uint32_t current_value;
    uint32_t target_value;
    uint32_t units_per_tick;
    uint64_t interval_ms;
    gamepulse_tick_mode_t tick_mode;
    uint64_t duration_ms;
    bool start_now;
    uint16_t daily_minute;
    int16_t utc_offset_minutes;
    bool alarm_enabled;
    uint8_t priority;
    int64_t delta;
} gamepulse_tracker_command_t;

typedef struct {
    gamepulse_tracker_command_status_t status;
    uint32_t tracker_id;
    size_t tracker_count;
} gamepulse_tracker_command_result_t;

gamepulse_tracker_command_result_t gamepulse_tracker_command_apply(
    gamepulse_tracker_store_t *store,
    const gamepulse_tracker_command_t *command,
    uint64_t monotonic_now_ms, uint64_t wall_now_ms);
