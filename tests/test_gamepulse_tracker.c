#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "gamepulse_tracker.h"

#define MINUTE UINT64_C(60000)

int main(void)
{
    gamepulse_tracker_store_t store;
    gamepulse_tracker_store_init(&store);

    int energy = gamepulse_tracker_add_bar(&store, "torn", "Energy",
        GAMEPULSE_TRACKER_REGENERATION, 20, 100, 5, 10 * MINUTE,
        GAMEPULSE_TICK_ELAPSED, true, 1, 1000, 1000000);
    assert(energy >= 0);
    uint32_t id = store.trackers[energy].id;
    gamepulse_tracker_snapshot_t snapshot;
    assert(gamepulse_tracker_snapshot(&store, id, 1000 + 9 * MINUTE,
                                      1000000, &snapshot));
    assert(snapshot.current_value == 20 && snapshot.remaining_ms == 151 * MINUTE);
    assert(gamepulse_tracker_snapshot(&store, id, 1000 + 10 * MINUTE,
                                      1000000, &snapshot));
    assert(snapshot.current_value == 25);
    assert(snapshot.remaining_ms == 150 * MINUTE);

    /* A user-reported resource event resets the elapsed-tick anchor. */
    assert(gamepulse_tracker_apply_delta(&store, id, -10,
                                         1000 + 11 * MINUTE, 1000000));
    assert(gamepulse_tracker_snapshot(&store, id, 1000 + 11 * MINUTE,
                                      1000000, &snapshot));
    assert(snapshot.current_value == 15);
    assert(!gamepulse_tracker_apply_delta(&store, id, -1000,
                                          1000 + 12 * MINUTE, 1000000));

    int clock_bar = gamepulse_tracker_add_bar(&store, "zed-city", "Stamina",
        GAMEPULSE_TRACKER_REGENERATION, 0, 10, 2, 10 * MINUTE,
        GAMEPULSE_TICK_CLOCK_MARKS, true, 1, 0, 5 * MINUTE);
    assert(clock_bar >= 0);
    uint32_t clock_id = store.trackers[clock_bar].id;
    assert(gamepulse_tracker_snapshot(&store, clock_id, 0, 9 * MINUTE,
                                      &snapshot));
    assert(snapshot.current_value == 0 && snapshot.remaining_ms == 41 * MINUTE);
    assert(gamepulse_tracker_snapshot(&store, clock_id, 0, 10 * MINUTE,
                                      &snapshot));
    assert(snapshot.current_value == 2 && snapshot.remaining_ms == 40 * MINUTE);

    int drain = gamepulse_tracker_add_bar(&store, "torn", "BAC",
        GAMEPULSE_TRACKER_DRAIN, 100, 0, 10, 5 * MINUTE,
        GAMEPULSE_TICK_ELAPSED, true, 1, 0, 0);
    assert(drain >= 0);
    uint32_t drain_id = store.trackers[drain].id;
    assert(gamepulse_tracker_snapshot(&store, drain_id, 10 * MINUTE, 0,
                                      &snapshot));
    assert(snapshot.current_value == 80 && snapshot.remaining_ms == 40 * MINUTE);
    assert(gamepulse_tracker_set_value(&store, drain_id, 0, 10 * MINUTE, 0));
    assert(gamepulse_tracker_snapshot(&store, drain_id, 10 * MINUTE, 0,
                                      &snapshot));
    assert(snapshot.state == GAMEPULSE_TRACKER_READY);

    int cooldown = gamepulse_tracker_add_countdown(&store, "torn", "Soup",
        GAMEPULSE_TRACKER_FIXED_COOLDOWN, 24 * 60 * MINUTE, false,
        true, 1, 100);
    assert(cooldown >= 0);
    uint32_t cooldown_id = store.trackers[cooldown].id;
    assert(gamepulse_tracker_snapshot(&store, cooldown_id, 1000, 0, &snapshot));
    assert(snapshot.state == GAMEPULSE_TRACKER_IDLE);
    assert(gamepulse_tracker_start_cooldown(&store, cooldown_id, 1000));
    assert(gamepulse_tracker_snapshot(&store, cooldown_id, 1000 + MINUTE, 0,
                                      &snapshot));
    assert(snapshot.remaining_ms == 1439 * MINUTE);

    int daily = gamepulse_tracker_add_daily_reset(&store, "masked-city",
        "Daily Raid", 60, 480, true, 3, UINT64_C(1766700000000));
    assert(daily >= 0);
    uint32_t daily_id = store.trackers[daily].id;
    assert(gamepulse_tracker_snapshot(&store, daily_id, 0,
        UINT64_C(1766700000000), &snapshot));
    assert(snapshot.remaining_ms > 0 && snapshot.remaining_ms <= 24 * 60 * MINUTE);
    assert(!gamepulse_tracker_add_daily_reset(&store, "x", "bad", 1440,
                                              0, true, 0, 1000));

    /* Create before 01:00 local, then verify the reset remains ready until ack. */
    const uint64_t before_reset = UINT64_C(1766680200000); /* 00:30 at UTC+8 */
    int daily_ready = gamepulse_tracker_add_daily_reset(&store, "masked-city",
        "Raid Ready", 60, 480, true, 3, before_reset);
    assert(daily_ready >= 0);
    uint32_t ready_id = store.trackers[daily_ready].id;
    assert(gamepulse_tracker_snapshot(&store, ready_id, 0, before_reset,
                                      &snapshot));
    assert(snapshot.state == GAMEPULSE_TRACKER_ACTIVE);
    assert(snapshot.remaining_ms == 30 * MINUTE);
    assert(gamepulse_tracker_snapshot(&store, ready_id, 0,
                                      before_reset + 31 * MINUTE, &snapshot));
    assert(snapshot.state == GAMEPULSE_TRACKER_READY);
    assert(snapshot.remaining_ms == 0);
    assert(gamepulse_tracker_acknowledge_daily(&store, ready_id,
                                               before_reset + 31 * MINUTE));
    assert(!gamepulse_tracker_acknowledge_daily(&store, ready_id,
                                                before_reset + 32 * MINUTE));
    assert(gamepulse_tracker_snapshot(&store, ready_id, 0,
                                      before_reset + 32 * MINUTE, &snapshot));
    assert(snapshot.state == GAMEPULSE_TRACKER_ACTIVE);
    assert(snapshot.remaining_ms > 23 * 60 * MINUTE);

    assert(gamepulse_tracker_set_alarm(&store, id, false));
    assert(gamepulse_tracker_snapshot(&store, id, 1000, 1000000, &snapshot));
    assert(!snapshot.alarm_enabled);

    gamepulse_tracker_snapshot_t top[6];
    size_t total = gamepulse_tracker_top(&store, top, 6, 1000,
                                         UINT64_C(1766700000000));
    assert(total == 5);
    assert(gamepulse_tracker_top(NULL, top, 6, 0, 0) == 0);
    assert(gamepulse_tracker_remove(&store, id));
    assert(!gamepulse_tracker_remove(&store, id));

    /* The device home view can select six urgent entries from 64 trackers. */
    gamepulse_tracker_store_init(&store);
    for (int i = 0; i < GAMEPULSE_TRACKER_CAPACITY; ++i) {
        char label[GAMEPULSE_TRACKER_LABEL_MAX];
        (void)snprintf(label, sizeof(label), "Tracker %02d", i);
        assert(gamepulse_tracker_add_countdown(&store, "custom-game", label,
            GAMEPULSE_TRACKER_MANUAL_COUNTDOWN, MINUTE, true, true,
            (uint8_t)(i % 4), (uint64_t)i * 1000) == i);
    }
    assert(gamepulse_tracker_add_countdown(&store, "custom-game", "Overflow",
        GAMEPULSE_TRACKER_FIXED_COOLDOWN, MINUTE, true, true, 0, 0) == -1);
    total = gamepulse_tracker_top(&store, top, 6, 0, 0);
    assert(total == GAMEPULSE_TRACKER_CAPACITY);
    for (size_t i = 1; i < 6; ++i) {
        assert(top[i - 1].remaining_ms <= top[i].remaining_ms);
    }
    return 0;
}
