#include <assert.h>
#include <stdint.h>

#include "gamepulse_command.h"

int main(void)
{
    gamepulse_scheduler_t scheduler;
    gamepulse_scheduler_init(&scheduler);

    gamepulse_command_t command = {
        .operation = GAMEPULSE_COMMAND_ADD,
        .game_id = "torn",
        .label = "Energy",
        .duration_ms = 60000,
        .priority = 2,
    };
    gamepulse_command_result_t result =
        gamepulse_command_apply(&scheduler, &command, 1000);
    assert(result.status == GAMEPULSE_COMMAND_OK);
    assert(result.timer_id != 0 && result.timer_count == 1);
    const uint32_t id = result.timer_id;
    int slot = gamepulse_scheduler_find_id(&scheduler, id);
    assert(slot >= 0);
    assert(scheduler.actions[slot].timer.state == GAMEPULSE_TIMER_RUNNING);

    command = (gamepulse_command_t) {
        .operation = GAMEPULSE_COMMAND_UPDATE,
        .timer_id = id,
        .label = "Energy full",
        .duration_ms = 120000,
    };
    result = gamepulse_command_apply(&scheduler, &command, 2000);
    assert(result.status == GAMEPULSE_COMMAND_OK && result.timer_id == id);
    assert(scheduler.actions[slot].timer.duration_ms == 120000);
    assert(scheduler.actions[slot].timer.state == GAMEPULSE_TIMER_RUNNING);
    assert(scheduler.actions[slot].priority == 2);

    command = (gamepulse_command_t) {
        .operation = GAMEPULSE_COMMAND_PAUSE, .timer_id = id
    };
    result = gamepulse_command_apply(&scheduler, &command, 3000);
    assert(result.status == GAMEPULSE_COMMAND_OK);
    command.operation = GAMEPULSE_COMMAND_RESUME;
    result = gamepulse_command_apply(&scheduler, &command, 4000);
    assert(result.status == GAMEPULSE_COMMAND_OK);

    command = (gamepulse_command_t) {
        .operation = GAMEPULSE_COMMAND_LIST
    };
    result = gamepulse_command_apply(&scheduler, &command, 5000);
    assert(result.status == GAMEPULSE_COMMAND_OK && result.timer_count == 1);
    gamepulse_timer_snapshot_t snapshots[GAMEPULSE_MAX_ACTIONS];
    assert(gamepulse_command_list(&scheduler, snapshots,
                                  GAMEPULSE_MAX_ACTIONS, 5000) == 1);
    assert(snapshots[0].timer_id == id);
    assert(snapshots[0].remaining_ms == 118000);
    assert(snapshots[0].label[0] == 'E');

    command = (gamepulse_command_t) {
        .operation = GAMEPULSE_COMMAND_COMPLETE, .timer_id = id
    };
    result = gamepulse_command_apply(&scheduler, &command, 126000);
    assert(result.status == GAMEPULSE_COMMAND_NOT_READY);
    gamepulse_scheduler_update(&scheduler, 124000);
    result = gamepulse_command_apply(&scheduler, &command, 124000);
    assert(result.status == GAMEPULSE_COMMAND_OK);

    command = (gamepulse_command_t) {
        .operation = GAMEPULSE_COMMAND_DELETE, .timer_id = id
    };
    result = gamepulse_command_apply(&scheduler, &command, 124000);
    assert(result.status == GAMEPULSE_COMMAND_OK);
    assert(result.timer_count == 0);
    result = gamepulse_command_apply(&scheduler, &command, 124000);
    assert(result.status == GAMEPULSE_COMMAND_NOT_FOUND);

    command = (gamepulse_command_t) {
        .operation = GAMEPULSE_COMMAND_PAUSE, .timer_id = 999
    };
    result = gamepulse_command_apply(&scheduler, &command, 0);
    assert(result.status == GAMEPULSE_COMMAND_NOT_FOUND);
    assert(gamepulse_command_apply(NULL, &command, 0).status ==
           GAMEPULSE_COMMAND_INVALID);

    gamepulse_scheduler_init(&scheduler);
    gamepulse_rule_t regeneration = {
        .type = GAMEPULSE_RULE_REGENERATION,
        .current_value = 20,
        .target_value = 100,
        .units_per_interval = 2,
        .interval_ms = 60000,
    };
    command = (gamepulse_command_t) {
        .operation = GAMEPULSE_COMMAND_ADD,
        .game_id = "torn",
        .label = "Energy full",
        .rule = &regeneration,
    };
    result = gamepulse_command_apply(&scheduler, &command, 5000);
    assert(result.status == GAMEPULSE_COMMAND_OK);
    slot = gamepulse_scheduler_find_id(&scheduler, result.timer_id);
    assert(slot >= 0);
    assert(scheduler.actions[slot].timer.duration_ms == 2400000);
    assert(scheduler.actions[slot].rule.type == GAMEPULSE_RULE_REGENERATION);
    assert(gamepulse_command_list(&scheduler, snapshots,
                                  GAMEPULSE_MAX_ACTIONS, 5000) == 1);
    assert(snapshots[0].rule.current_value == 20);
    assert(snapshots[0].remaining_ms == 2400000);
    return 0;
}
