#include <assert.h>
#include <stdint.h>

#include "gamepulse_rule.h"

int main(void)
{
    uint64_t duration = 0;
    gamepulse_rule_t rule = {
        .type = GAMEPULSE_RULE_FIXED_COUNTDOWN,
        .duration_ms = 30000,
    };
    assert(gamepulse_rule_duration_ms(&rule, &duration));
    assert(duration == 30000);

    rule = (gamepulse_rule_t) {
        .type = GAMEPULSE_RULE_REGENERATION,
        .current_value = 10,
        .target_value = 100,
        .units_per_interval = 5,
        .interval_ms = 300000,
    };
    assert(gamepulse_rule_duration_ms(&rule, &duration));
    assert(duration == 5400000); /* 18 intervals × 5 minutes */

    rule.current_value = 99;
    assert(gamepulse_rule_duration_ms(&rule, &duration));
    assert(duration == 300000); /* Round up to the next whole interval. */

    rule.current_value = 100;
    assert(gamepulse_rule_duration_ms(&rule, &duration));
    assert(duration == 0);

    rule.current_value = 0;
    rule.target_value = UINT32_MAX;
    rule.units_per_interval = 1;
    rule.interval_ms = UINT64_MAX;
    assert(!gamepulse_rule_duration_ms(&rule, &duration));

    rule.type = (gamepulse_rule_type_t)99;
    assert(!gamepulse_rule_duration_ms(&rule, &duration));
    return 0;
}
