#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    GAMEPULSE_RULE_FIXED_COUNTDOWN = 0,
    GAMEPULSE_RULE_REGENERATION = 1,
} gamepulse_rule_type_t;

typedef struct {
    gamepulse_rule_type_t type;
    uint64_t duration_ms;          /* Fixed countdown duration. */
    uint32_t current_value;        /* Current resource amount for regeneration. */
    uint32_t target_value;         /* Amount at which the timer is ready. */
    uint32_t units_per_interval;   /* Resource restored per interval. */
    uint64_t interval_ms;          /* Duration of one regeneration interval. */
} gamepulse_rule_t;

/* Validate a user-configured rule and calculate its countdown duration. */
bool gamepulse_rule_duration_ms(const gamepulse_rule_t *rule,
                                uint64_t *duration_ms);
