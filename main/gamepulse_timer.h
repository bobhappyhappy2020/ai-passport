#pragma once

#include <stdbool.h>
#include <stdint.h>

/*
 * Portable timer state machine.
 *
 * All timestamps are milliseconds from one monotonic clock. The caller owns
 * persistence and must not restore a RUNNING timer with an invented timestamp.
 * This module has no ESP-IDF or LVGL dependency so it can be host-tested.
 */
typedef enum {
    GAMEPULSE_TIMER_IDLE = 0,
    GAMEPULSE_TIMER_RUNNING,
    GAMEPULSE_TIMER_PAUSED,
    GAMEPULSE_TIMER_READY,
} gamepulse_timer_state_t;

typedef struct {
    uint64_t duration_ms;
    uint64_t remaining_ms;
    uint64_t started_at_ms;
    gamepulse_timer_state_t state;
} gamepulse_timer_t;

bool gamepulse_timer_init(gamepulse_timer_t *timer, uint64_t duration_ms);
bool gamepulse_timer_start(gamepulse_timer_t *timer, uint64_t now_ms);
bool gamepulse_timer_pause(gamepulse_timer_t *timer, uint64_t now_ms);
bool gamepulse_timer_resume(gamepulse_timer_t *timer, uint64_t now_ms);
bool gamepulse_timer_update(gamepulse_timer_t *timer, uint64_t now_ms);
bool gamepulse_timer_complete(gamepulse_timer_t *timer);
bool gamepulse_timer_reset(gamepulse_timer_t *timer);
uint64_t gamepulse_timer_remaining_ms(const gamepulse_timer_t *timer,
                                      uint64_t now_ms);
