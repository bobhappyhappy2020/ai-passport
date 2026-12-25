#include <assert.h>
#include <stdint.h>

#include "gamepulse_tracker_command.h"

#define MINUTE UINT64_C(60000)

int main(void)
{
    gamepulse_tracker_store_t store;
    gamepulse_tracker_store_init(&store);
    gamepulse_tracker_command_t command = {
        .operation = GAMEPULSE_TRACKER_CMD_ADD_BAR,
        .game_id = "torn",
        .label = "Energy",
        .type = GAMEPULSE_TRACKER_REGENERATION,
        .current_value = 50,
        .target_value = 100,
        .units_per_tick = 5,
        .interval_ms = 10 * MINUTE,
        .tick_mode = GAMEPULSE_TICK_CLOCK_MARKS,
        .alarm_enabled = true,
        .priority = 2,
    };
    gamepulse_tracker_command_result_t result =
        gamepulse_tracker_command_apply(&store, &command, 0, 5 * MINUTE);
    assert(result.status == GAMEPULSE_TRACKER_CMD_OK);
    assert(result.tracker_count == 1);
    const uint32_t id = result.tracker_id;

    command = (gamepulse_tracker_command_t) {
        .operation = GAMEPULSE_TRACKER_CMD_APPLY_DELTA,
        .tracker_id = id,
        .delta = -20,
    };
    result = gamepulse_tracker_command_apply(&store, &command, 0, 6 * MINUTE);
    assert(result.status == GAMEPULSE_TRACKER_CMD_OK);
    gamepulse_tracker_snapshot_t snapshot;
    assert(gamepulse_tracker_snapshot(&store, id, 0, 6 * MINUTE, &snapshot));
    assert(snapshot.current_value == 30);

    command = (gamepulse_tracker_command_t) {
        .operation = GAMEPULSE_TRACKER_CMD_SET_ALARM,
        .tracker_id = id,
        .alarm_enabled = false,
    };
    result = gamepulse_tracker_command_apply(&store, &command, 0, 6 * MINUTE);
    assert(result.status == GAMEPULSE_TRACKER_CMD_OK);
    assert(gamepulse_tracker_snapshot(&store, id, 0, 6 * MINUTE, &snapshot));
    assert(!snapshot.alarm_enabled);

    command = (gamepulse_tracker_command_t) {
        .operation = GAMEPULSE_TRACKER_CMD_ADD_COUNTDOWN,
        .game_id = "hobowars",
        .label = "Cooldown",
        .type = GAMEPULSE_TRACKER_FIXED_COOLDOWN,
        .duration_ms = 24 * 60 * MINUTE,
        .start_now = false,
        .alarm_enabled = true,
    };
    result = gamepulse_tracker_command_apply(&store, &command, 100, 6 * MINUTE);
    assert(result.status == GAMEPULSE_TRACKER_CMD_OK);
    const uint32_t cooldown_id = result.tracker_id;

    command = (gamepulse_tracker_command_t) {
        .operation = GAMEPULSE_TRACKER_CMD_START,
        .tracker_id = cooldown_id,
    };
    result = gamepulse_tracker_command_apply(&store, &command, 100, 6 * MINUTE);
    assert(result.status == GAMEPULSE_TRACKER_CMD_OK);

    command = (gamepulse_tracker_command_t) {
        .operation = GAMEPULSE_TRACKER_CMD_DELETE,
        .tracker_id = cooldown_id,
    };
    result = gamepulse_tracker_command_apply(&store, &command, 100, 6 * MINUTE);
    assert(result.status == GAMEPULSE_TRACKER_CMD_OK);
    assert(result.tracker_count == 1);

    /* Daily reset acknowledgement is exposed through the command adapter. */
    command = (gamepulse_tracker_command_t) {
        .operation = GAMEPULSE_TRACKER_CMD_ADD_DAILY_RESET,
        .game_id = "masked-city",
        .label = "Daily Raid",
        .daily_minute = 60,
        .utc_offset_minutes = 480,
        .alarm_enabled = true,
    };
    const uint64_t before_reset = UINT64_C(1766680200000);
    result = gamepulse_tracker_command_apply(&store, &command, 0, before_reset);
    assert(result.status == GAMEPULSE_TRACKER_CMD_OK);
    const uint32_t daily_id = result.tracker_id;
    command = (gamepulse_tracker_command_t) {
        .operation = GAMEPULSE_TRACKER_CMD_ACKNOWLEDGE,
        .tracker_id = daily_id,
    };
    result = gamepulse_tracker_command_apply(&store, &command, 0,
                                              before_reset + 31 * MINUTE);
    assert(result.status == GAMEPULSE_TRACKER_CMD_OK);
    command.tracker_id = 9999;
    result = gamepulse_tracker_command_apply(&store, &command, 0, before_reset);
    assert(result.status == GAMEPULSE_TRACKER_CMD_NOT_FOUND);
    return 0;
}
