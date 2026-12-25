#include <assert.h>
#include <stdint.h>
#include <stddef.h>

#include "gamepulse_timer.h"

int main(void)
{
    gamepulse_timer_t timer;

    assert(!gamepulse_timer_init(NULL, 1000));
    assert(!gamepulse_timer_init(&timer, 0));
    assert(gamepulse_timer_init(&timer, 10000));
    assert(timer.state == GAMEPULSE_TIMER_IDLE);
    assert(gamepulse_timer_remaining_ms(&timer, 0) == 10000);
    assert(!gamepulse_timer_pause(&timer, 0));
    assert(!gamepulse_timer_resume(&timer, 0));

    assert(gamepulse_timer_start(&timer, 1000));
    assert(timer.state == GAMEPULSE_TIMER_RUNNING);
    assert(gamepulse_timer_remaining_ms(&timer, 3500) == 7500);
    assert(gamepulse_timer_remaining_ms(&timer, 500) == 10000);
    assert(!gamepulse_timer_update(&timer, 10999));

    assert(gamepulse_timer_pause(&timer, 4000));
    assert(timer.state == GAMEPULSE_TIMER_PAUSED);
    assert(timer.remaining_ms == 7000);
    assert(!gamepulse_timer_update(&timer, 9000));
    assert(!gamepulse_timer_pause(&timer, 9000));

    assert(gamepulse_timer_resume(&timer, 20000));
    assert(timer.state == GAMEPULSE_TIMER_RUNNING);
    assert(gamepulse_timer_remaining_ms(&timer, 26999) == 1);
    assert(gamepulse_timer_update(&timer, 27000));
    assert(timer.state == GAMEPULSE_TIMER_READY);
    assert(timer.remaining_ms == 0);
    assert(!gamepulse_timer_resume(&timer, 27000));
    assert(!gamepulse_timer_update(&timer, 28000));
    assert(gamepulse_timer_complete(&timer));
    assert(timer.state == GAMEPULSE_TIMER_IDLE);
    assert(timer.remaining_ms == 0);

    /* Starting a completed action is an explicit fresh countdown. */
    assert(gamepulse_timer_start(&timer, 30000));
    assert(gamepulse_timer_remaining_ms(&timer, 40000) == 0);
    assert(gamepulse_timer_update(&timer, 40000));
    assert(gamepulse_timer_reset(&timer));
    assert(timer.state == GAMEPULSE_TIMER_IDLE);
    assert(timer.remaining_ms == 10000);

    /* A timer that expires during pause transitions directly to READY. */
    assert(gamepulse_timer_start(&timer, 50000));
    assert(gamepulse_timer_pause(&timer, 60000));
    assert(timer.state == GAMEPULSE_TIMER_READY);
    assert(!gamepulse_timer_complete(NULL));
    assert(!gamepulse_timer_reset(NULL));
    return 0;
}
