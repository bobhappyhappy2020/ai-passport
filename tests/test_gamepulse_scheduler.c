#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "gamepulse_scheduler.h"

int main(void)
{
    gamepulse_scheduler_t scheduler;
    gamepulse_scheduler_init(&scheduler);
    assert(gamepulse_scheduler_next(&scheduler, 0) == -1);
    assert(gamepulse_scheduler_add(NULL, "torn", "Energy", 1000, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler, NULL, "Energy", 1000, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler, "", "Energy", 1000, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler, "torn", "", 1000, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler, "torn", "Energy", 0, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler,
           "this-game-id-is-far-too-long", "Energy", 1000, 0) == -1);

    const int slow = gamepulse_scheduler_add(&scheduler, "torn", "Energy", 60000, 1);
    const int fast = gamepulse_scheduler_add(&scheduler, "zed-city", "Scavenge", 15000, 1);
    const int urgent = gamepulse_scheduler_add(&scheduler, "new-game-42", "Daily quest", 15000, 3);
    assert(slow == 0 && fast == 1 && urgent == 2);
    assert(scheduler.actions[slow].id != 0);
    assert(gamepulse_scheduler_find_id(&scheduler, scheduler.actions[urgent].id) == urgent);
    assert(gamepulse_scheduler_find_id(&scheduler, 0) == -1);
    assert(gamepulse_scheduler_add(&scheduler, "torn",
           "This action label is too long for the compact record", 1000, 0) == -1);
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
    const uint32_t removed_id = scheduler.actions[urgent].id;
    assert(gamepulse_scheduler_remove(&scheduler, urgent));
    assert(!gamepulse_scheduler_remove(&scheduler, urgent));
    assert(gamepulse_scheduler_find_id(&scheduler, removed_id) == -1);
    assert(gamepulse_scheduler_next(&scheduler, 20000) == slow);

    /* The table now accepts far more than the original 16 simultaneous timers. */
    gamepulse_scheduler_init(&scheduler);
    for (int i = 0; i < GAMEPULSE_MAX_ACTIONS; ++i) {
        char label[GAMEPULSE_ACTION_LABEL_MAX];
        (void)snprintf(label, sizeof(label), "Timer %02d", i);
        assert(gamepulse_scheduler_add(&scheduler, "custom-game", label, 60000, 0) == i);
    }
    assert(gamepulse_scheduler_add(&scheduler, "custom-game", "Overflow", 1000, 0) == -1);
    assert(scheduler.actions[GAMEPULSE_MAX_ACTIONS - 1].used);

    assert(gamepulse_scheduler_reset(&scheduler, 0));
    assert(gamepulse_scheduler_next(&scheduler, 20000) == -1);
    assert(!gamepulse_scheduler_start(&scheduler, -1, 0));
    gamepulse_scheduler_update(NULL, 0);
    gamepulse_scheduler_init(NULL);
    return 0;
}
