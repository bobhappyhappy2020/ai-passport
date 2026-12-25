#include <assert.h>
#include <stddef.h>

#include "gamepulse_scheduler.h"

int main(void)
{
    gamepulse_scheduler_t scheduler;
    size_t game_count = 0;
    const gamepulse_game_profile_t *games = gamepulse_games(&game_count);
    assert(games != NULL && game_count == 5);
    assert(games[0].id[0] == 't' && games[4].id[0] == 'c');

    gamepulse_scheduler_init(&scheduler);
    assert(gamepulse_scheduler_next(&scheduler, 0) == -1);
    assert(gamepulse_scheduler_add(NULL, 0, "Energy", 1000, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler, 5, "Energy", 1000, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler, 0, "", 1000, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler, 0, "Energy", 0, 0) == -1);

    const int slow = gamepulse_scheduler_add(&scheduler, 0, "Energy", 60000, 1);
    const int fast = gamepulse_scheduler_add(&scheduler, 3, "Scavenge", 15000, 1);
    const int urgent = gamepulse_scheduler_add(&scheduler, 1, "Crime", 15000, 3);
    assert(slow == 0 && fast == 1 && urgent == 2);
    assert(gamepulse_scheduler_add(&scheduler, 2,
           "This label is definitely too long", 1000, 0) == -1);
    assert(gamepulse_scheduler_next(&scheduler, 0) == -1);

    assert(gamepulse_scheduler_start(&scheduler, slow, 1000));
    assert(gamepulse_scheduler_start(&scheduler, fast, 1000));
    assert(gamepulse_scheduler_start(&scheduler, urgent, 1000));
    assert(gamepulse_scheduler_next(&scheduler, 2000) == urgent);
    assert(gamepulse_scheduler_pause(&scheduler, urgent, 2000));
    assert(gamepulse_scheduler_next(&scheduler, 2000) == fast);

    gamepulse_scheduler_update(&scheduler, 16000);
    assert(scheduler.actions[fast].timer.state == GAMEPULSE_TIMER_READY);
    assert(scheduler.actions[urgent].timer.state == GAMEPULSE_TIMER_PAUSED);
    assert(gamepulse_scheduler_next(&scheduler, 16000) == fast);
    assert(gamepulse_scheduler_complete(&scheduler, fast));
    assert(gamepulse_scheduler_next(&scheduler, 16000) == slow);

    assert(gamepulse_scheduler_resume(&scheduler, urgent, 20000));
    assert(gamepulse_scheduler_next(&scheduler, 20000) == urgent);
    assert(gamepulse_scheduler_remove(&scheduler, urgent));
    assert(!gamepulse_scheduler_remove(&scheduler, urgent));
    assert(gamepulse_scheduler_next(&scheduler, 20000) == slow);

    assert(gamepulse_scheduler_reset(&scheduler, slow));
    assert(gamepulse_scheduler_next(&scheduler, 20000) == -1);
    assert(!gamepulse_scheduler_start(&scheduler, -1, 0));
    gamepulse_scheduler_update(NULL, 0);
    gamepulse_scheduler_init(NULL);
    return 0;
}
