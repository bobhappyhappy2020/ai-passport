#include "gamepulse_rule.h"

#include <limits.h>

bool gamepulse_rule_duration_ms(const gamepulse_rule_t *rule,
                                uint64_t *duration_ms)
{
    if (!rule || !duration_ms) return false;

    if (rule->type == GAMEPULSE_RULE_FIXED_COUNTDOWN) {
        if (rule->duration_ms == 0) return false;
        *duration_ms = rule->duration_ms;
        return true;
    }

    if (rule->type != GAMEPULSE_RULE_REGENERATION ||
        rule->units_per_interval == 0 || rule->interval_ms == 0) {
        return false;
    }

    if (rule->current_value >= rule->target_value) {
        *duration_ms = 0;
        return true;
    }

    const uint64_t missing =
        (uint64_t)rule->target_value - (uint64_t)rule->current_value;
    const uint64_t units = rule->units_per_interval;
    const uint64_t intervals = missing / units + ((missing % units) != 0);
    if (intervals > UINT64_MAX / rule->interval_ms) return false;
    *duration_ms = intervals * rule->interval_ms;
    return true;
}
