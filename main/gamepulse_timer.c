#include "gamepulse_timer.h"

static uint64_t elapsed_since(uint64_t start_ms, uint64_t now_ms)
{
    /* A backwards clock sample must not increase elapsed time. */
    return now_ms >= start_ms ? now_ms - start_ms : 0;
}

uint64_t gamepulse_timer_remaining_ms(const gamepulse_timer_t *timer,
                                      uint64_t now_ms)
{
    if (!timer) return 0;
    if (timer->state != GAMEPULSE_TIMER_RUNNING) return timer->remaining_ms;

    const uint64_t elapsed = elapsed_since(timer->started_at_ms, now_ms);
    return elapsed >= timer->remaining_ms ? 0 : timer->remaining_ms - elapsed;
}

bool gamepulse_timer_init(gamepulse_timer_t *timer, uint64_t duration_ms)
{
    if (!timer || duration_ms == 0) return false;
    timer->duration_ms = duration_ms;
    timer->remaining_ms = duration_ms;
    timer->started_at_ms = 0;
    timer->state = GAMEPULSE_TIMER_IDLE;
    return true;
}

bool gamepulse_timer_start(gamepulse_timer_t *timer, uint64_t now_ms)
{
    if (!timer || timer->duration_ms == 0) return false;
    timer->remaining_ms = timer->duration_ms;
    timer->started_at_ms = now_ms;
    timer->state = GAMEPULSE_TIMER_RUNNING;
    return true;
}

bool gamepulse_timer_pause(gamepulse_timer_t *timer, uint64_t now_ms)
{
    if (!timer || timer->state != GAMEPULSE_TIMER_RUNNING) return false;
    timer->remaining_ms = gamepulse_timer_remaining_ms(timer, now_ms);
    timer->state = timer->remaining_ms == 0
                 ? GAMEPULSE_TIMER_READY : GAMEPULSE_TIMER_PAUSED;
    return true;
}

bool gamepulse_timer_resume(gamepulse_timer_t *timer, uint64_t now_ms)
{
    if (!timer || timer->state != GAMEPULSE_TIMER_PAUSED ||
        timer->remaining_ms == 0) return false;
    timer->started_at_ms = now_ms;
    timer->state = GAMEPULSE_TIMER_RUNNING;
    return true;
}

bool gamepulse_timer_update(gamepulse_timer_t *timer, uint64_t now_ms)
{
    if (!timer || timer->state != GAMEPULSE_TIMER_RUNNING) return false;
    if (gamepulse_timer_remaining_ms(timer, now_ms) != 0) return false;
    timer->remaining_ms = 0;
    timer->state = GAMEPULSE_TIMER_READY;
    return true;
}

bool gamepulse_timer_complete(gamepulse_timer_t *timer)
{
    if (!timer || timer->state != GAMEPULSE_TIMER_READY) return false;
    timer->remaining_ms = 0;
    timer->state = GAMEPULSE_TIMER_IDLE;
    return true;
}

bool gamepulse_timer_reset(gamepulse_timer_t *timer)
{
    if (!timer || timer->duration_ms == 0) return false;
    timer->remaining_ms = timer->duration_ms;
    timer->started_at_ms = 0;
    timer->state = GAMEPULSE_TIMER_IDLE;
    return true;
}
