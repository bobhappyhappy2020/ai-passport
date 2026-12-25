#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GAMEPULSE_TRACKER_CAPACITY 64
#define GAMEPULSE_TRACKER_GAME_ID_MAX 24
#define GAMEPULSE_TRACKER_LABEL_MAX 32

typedef enum {
    GAMEPULSE_TRACKER_REGENERATION = 0,
    GAMEPULSE_TRACKER_DRAIN,
    GAMEPULSE_TRACKER_MANUAL_COUNTDOWN,
    GAMEPULSE_TRACKER_FIXED_COOLDOWN,
    GAMEPULSE_TRACKER_DAILY_RESET,
} gamepulse_tracker_type_t;

typedef enum {
    GAMEPULSE_TICK_ELAPSED = 0,
    GAMEPULSE_TICK_CLOCK_MARKS,
} gamepulse_tick_mode_t;

typedef enum {
    GAMEPULSE_TRACKER_UNKNOWN = 0,
    GAMEPULSE_TRACKER_IDLE,
    GAMEPULSE_TRACKER_ACTIVE,
    GAMEPULSE_TRACKER_READY,
    GAMEPULSE_TRACKER_PAUSED,
} gamepulse_tracker_state_t;

typedef struct {
    bool used;
    uint32_t id;
    uint32_t order;
    char game_id[GAMEPULSE_TRACKER_GAME_ID_MAX];
    char label[GAMEPULSE_TRACKER_LABEL_MAX];
    gamepulse_tracker_type_t type;
    gamepulse_tracker_state_t state;
    bool alarm_enabled;
    uint8_t priority;

    /* Regeneration/drain configuration and the value at the anchor time. */
    uint32_t current_value;
    uint32_t target_value;
    uint32_t units_per_tick;
    uint64_t interval_ms;
    gamepulse_tick_mode_t tick_mode;
    uint64_t anchor_monotonic_ms;
    uint64_t anchor_wall_ms;

    /* Countdown/cooldown state uses the monotonic clock while running. */
    uint64_t duration_ms;
    uint64_t remaining_ms;
    uint64_t started_monotonic_ms;

    /* Daily reset uses a fixed UTC offset; DST changes require updating it. */
    uint16_t daily_minute;
    int16_t utc_offset_minutes;
    int64_t last_acknowledged_local_day;
} gamepulse_tracker_t;

typedef struct {
    uint32_t tracker_id;
    uint32_t order;
    char game_id[GAMEPULSE_TRACKER_GAME_ID_MAX];
    char label[GAMEPULSE_TRACKER_LABEL_MAX];
    gamepulse_tracker_type_t type;
    gamepulse_tracker_state_t state;
    bool alarm_enabled;
    uint8_t priority;
    uint32_t current_value;
    uint32_t target_value;
    uint64_t remaining_ms;
    uint64_t due_wall_ms;
} gamepulse_tracker_snapshot_t;

typedef struct {
    gamepulse_tracker_t trackers[GAMEPULSE_TRACKER_CAPACITY];
    uint32_t next_id;
    uint32_t next_order;
} gamepulse_tracker_store_t;

void gamepulse_tracker_store_init(gamepulse_tracker_store_t *store);

int gamepulse_tracker_add_bar(
    gamepulse_tracker_store_t *store, const char *game_id, const char *label,
    gamepulse_tracker_type_t type, uint32_t current_value,
    uint32_t target_value, uint32_t units_per_tick, uint64_t interval_ms,
    gamepulse_tick_mode_t tick_mode, bool alarm_enabled, uint8_t priority,
    uint64_t monotonic_now_ms, uint64_t wall_now_ms);

int gamepulse_tracker_add_countdown(
    gamepulse_tracker_store_t *store, const char *game_id, const char *label,
    gamepulse_tracker_type_t type, uint64_t duration_ms, bool start_now,
    bool alarm_enabled, uint8_t priority, uint64_t monotonic_now_ms);

int gamepulse_tracker_add_daily_reset(
    gamepulse_tracker_store_t *store, const char *game_id, const char *label,
    uint16_t daily_minute, int16_t utc_offset_minutes, bool alarm_enabled,
    uint8_t priority, uint64_t wall_now_ms);

int gamepulse_tracker_find_id(const gamepulse_tracker_store_t *store,
                              uint32_t tracker_id);
bool gamepulse_tracker_set_value(gamepulse_tracker_store_t *store,
                                 uint32_t tracker_id, uint32_t current_value,
                                 uint64_t monotonic_now_ms,
                                 uint64_t wall_now_ms);
bool gamepulse_tracker_apply_delta(gamepulse_tracker_store_t *store,
                                   uint32_t tracker_id, int64_t delta,
                                   uint64_t monotonic_now_ms,
                                   uint64_t wall_now_ms);
bool gamepulse_tracker_acknowledge_daily(gamepulse_tracker_store_t *store,
                                          uint32_t tracker_id,
                                          uint64_t wall_now_ms);
bool gamepulse_tracker_start_cooldown(gamepulse_tracker_store_t *store,
                                      uint32_t tracker_id,
                                      uint64_t monotonic_now_ms);
bool gamepulse_tracker_set_alarm(gamepulse_tracker_store_t *store,
                                 uint32_t tracker_id, bool enabled);
bool gamepulse_tracker_remove(gamepulse_tracker_store_t *store,
                              uint32_t tracker_id);

bool gamepulse_tracker_snapshot(const gamepulse_tracker_store_t *store,
                                uint32_t tracker_id,
                                uint64_t monotonic_now_ms,
                                uint64_t wall_now_ms,
                                gamepulse_tracker_snapshot_t *snapshot);

/* Returns total matching trackers; writes up to capacity in urgency order. */
size_t gamepulse_tracker_top(const gamepulse_tracker_store_t *store,
                             gamepulse_tracker_snapshot_t *snapshots,
                             size_t capacity, uint64_t monotonic_now_ms,
                             uint64_t wall_now_ms);
