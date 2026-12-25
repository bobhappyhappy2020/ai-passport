<p align="right"><strong>English</strong> · <a href="AI-INTEGRATION.zh_CN.md">简体中文</a></p>

# GamePulse AI Integration

## Intended experience

The user speaks naturally to Passport. The assistant interprets the request and invokes a GamePulse tool; GamePulse validates and applies the operation locally. The assistant reports only the result returned by the device.

The ESP32-C3 does not run the language model. Speech recognition and language understanding belong to the connected voice-assistant service.

## Recommended tool surface

The initial timer command API is a transport-independent foundation. The full tracker tool surface should grow to include:

| Tool | Required arguments | Behavior |
| --- | --- | --- |
| `gamepulse.add_tracker` | `game_id`, `label`, `tracker_type`, type-specific rule | Create a tracker with a stable ID. |
| `gamepulse.update_tracker` | `tracker_id`, changed fields | Update only supplied fields; validate atomically. |
| `gamepulse.resource_event` | `tracker_id`, `delta` or confirmed `current_value` | Apply a reported gain/spend using the saved rule; reject unknown/ambiguous state. |
| `gamepulse.start_cooldown` | `tracker_id` | Start/restart its configured fixed cooldown. |
| `gamepulse.acknowledge_daily_reset` | `tracker_id` | Acknowledge today's due event and schedule the next daily occurrence. |
| `gamepulse.set_alarm` | `tracker_id`, `enabled` | Change only that tracker's alarm preference. |
| `gamepulse.pause_tracker` | `tracker_id` | Pause a supported running countdown. |
| `gamepulse.resume_tracker` | `tracker_id` | Resume a paused countdown. |
| `gamepulse.complete_tracker` | `tracker_id` | Mark a ready tracker acknowledged/completed. |
| `gamepulse.delete_tracker` | `tracker_id` | Delete a tracker after resolving identity/confirmation. |
| `gamepulse.list_trackers` | optional game/filter | Return values, rules, status, alarm and sync metadata. |
| `gamepulse.next_up` | none | Return nearest due trackers and all currently ready trackers. |

Tracker types:
- `regeneration`: current, maximum/target, units gained, interval, and tick mode.
- `drain`: current, alert/target, units lost, interval, and tick mode.
- `manual_countdown`: duration or absolute due time.
- `fixed_cooldown`: duration, started by an explicit action.
- `daily_reset`: local clock time and recurrence.

For regeneration and drain, `tick_mode` is either `elapsed` (interval measured from a confirmed event/update) or `clock_marks` (aligned to wall-clock boundaries). Clock-mark and daily-reset calculations require a trustworthy wall clock.

The existing `gamepulse.add_timer`, `update_timer`, `pause_timer`, `resume_timer`, `complete_timer`, `delete_timer`, and `list_timers` APIs remain a compatibility layer while the richer tracker model is implemented. Durations at the transport boundary use integer seconds and are range-checked before conversion.

## User-defined rules and event interpretation

Each tracker owns its rule. Reusable presets may be copied, but editing one tracker must not mutate another.

The AI should reuse saved rules. Examples:
- "Torn energy is at 75" -> set the confirmed current value to 75 and recalculate.
- "I spent 20 nerve" -> subtract 20 from the last trusted current value only if it is still valid; otherwise ask for the current value.
- "Start my recycle point cooldown" -> start that tracker's configured fixed cooldown.
- "Turn off the medicine cooldown alarm" -> change only that tracker's alarm flag.
- "My daily raid resets at 1 AM" -> configure the local daily reset time after confirming the intended game/time zone if unclear.

For resource events, never infer an amount from conversational context if it is not explicit. Reject underflow/overflow or ask how to handle it; do not silently wrap or clamp unless the user explicitly configured that behavior. The device's successful response is the source of truth.

## Natural-language interpretation rules

- Resolve game and tracker names using configured names and aliases. The same label in two games is not a unique target.
- Ask a short clarification when multiple trackers match or when a required current value/time zone is missing.
- Distinguish relative durations ("in 30 minutes") from wall-clock times ("at 6:30 PM").
- "What's ready?" and "what is next?" must use live device state, not model memory.
- Do not claim an update succeeded until the device tool returns success.
- A mention of a tracker is not authorization to delete or replace an ambiguous tracker.

## Game profiles, sync, and presets

Game IDs are stable slugs; new games are user data, not a compile-time enum. Application data owns display names, aliases, tracker definitions, and optional API mappings.

Torn API sync is opt-in. Only documented fields may be mapped. Keep API credentials out of source, logs, model prompts, and display output. Sync must expose its last successful time and configured interval, respect rate limits, and leave unsupported trackers manually/voice editable. A sync failure must not overwrite good local data with guessed/default values.

A **layout preset** restores tracker definitions, rules, alarms, and sync settings without overwriting current live values or active deadlines. A **snapshot** restores both configuration and live values/deadlines and therefore requires explicit confirmation. Cross-device preset synchronization is not part of the initial offline-first implementation.

## Current implementation boundary

Implemented in the portable C layer:
- 64 tracker slots with arbitrary game ID strings and stable IDs.
- Regeneration and drain bars, including elapsed and clock-mark tick modes.
- Manual countdowns, fixed cooldowns, and daily resets using a fixed UTC offset.
- Resource set/delta operations, cooldown start, independent alarm preference, deletion, snapshots, and urgency-sorted top-list selection.
- A transport-independent tracker command adapter with focused host tests wired into `tools/validate.sh`.

Not implemented yet:
- Persistent NVS storage and reboot/time-source recovery.
- Physical dashboard and the top-five/six screen.
- Actual alarm delivery/snooze/acknowledgement.
- Editing an existing tracker's full rule through the command adapter.
- Layout presets, snapshots, Torn API sync, and cross-device sync.
- MCP/voice transport and end-to-end speech testing.

The older `gamepulse_command_apply()` timer API remains as a compatibility layer. The current branch uses ESP-IDF 5.5.3 and has no voice assistant/MCP transport integrated. FoloToy's XiaoZhi Passport project documents device-side MCP tool registration, but its current project requirements specify ESP-IDF 6.0.1 or later. Direct integration requires an explicit SDK migration decision; alternatively, a compatible MCP/voice transport must be ported and validated for this branch.

## Security and reliability

- Validate all tool arguments on-device, even when the LLM supplies them.
- Keep storage and network work in worker tasks, not button callbacks or the LVGL task.
- Persist tracker state with a versioned schema. Use monotonic time within a session and a trustworthy wall clock for cross-reboot, clock-mark, and daily-reset calculations.
- If time cannot be trusted, mark affected trackers as needing correction rather than inventing elapsed time.
- Voice integration is not complete until an end-to-end spoken command is demonstrated on physical hardware.
