<p align="right"><strong>English</strong> · <a href="PRD.zh_CN.md">简体中文</a></p>

# GamePulse — Product Requirements

## Goal

GamePulse is a voice-first, multi-game tracker for FoloToy AI Passport. Users tell Passport what happened or what they want to track; the AI updates the relevant tracker. The display is a glanceable dashboard and manual fallback, not the main data-entry method.

Target: ESP32-C3, 8 MB flash, no PSRAM, 240 × 320 portrait display. Compatibility mode: `standard`; all essential controls work with UP, DOWN, and OK on Standard and Motion editions. Motion input is not required.

## Games and extensibility

- Initial examples: Torn, HoboWars, Masked City, Zed City, and Cartel Empire.
- Users can add more games without changing the tracker engine or recompiling a hard-coded game list.
- Every tracker stores a game identifier string, not a numeric index into a fixed game array.
- Game display names and optional aliases are editable application data and persist across reboot.
- The initial embedded target is 64 concurrent trackers, configurable after RAM/NVS measurements. The data model must not assume a fixed five-game list.

## Tracker types

Each tracker belongs to one game and has its own stable ID, display name, rule, alarm preference, and optional sync source. Support these independent types:

1. **Regenerating bar:** current value, maximum/target value, positive units per interval, and interval duration. Calculate time to full.
2. **Draining bar:** current value, alert/target value (commonly zero), units lost per interval, and interval duration. Calculate time to the target.
3. **Manual countdown:** user or AI supplies a duration or absolute due time, e.g. travel, education, bank investment, or a game-specific event.
4. **Fixed cooldown:** an action starts a fixed cooldown, e.g. 24 hours. Provide start/restart and reset-to-ready operations.
5. **Daily reset:** a recurring event at a configured local clock time, e.g. 01:00 every day. Calculate the next occurrence using a trustworthy local time source.

Regeneration/drain rules must support two timing modes:
- **Elapsed intervals:** the next tick occurs one full interval after the event or confirmed update.
- **Clock marks:** ticks align to wall-clock boundaries (e.g. every 10 minutes at :00, :10, :20), not to the time of the last update.

Do not conflate a fixed cooldown with a resource bar. Each type has explicit semantics and validation. A timer reaching its target becomes READY; a bar reaching its configured target displays FULL/AT TARGET as appropriate.

## Voice-first interaction

The AI interprets natural language and invokes a structured GamePulse command interface; the microcontroller does not run an LLM locally.

Example requests:
- "Torn energy is at 75; update it."
- "I just spent 20 nerve."
- "My travel finishes in 35 minutes."
- "Start a 24-hour recycle point cooldown."
- "Set my daily raid alarm for 1 AM."
- "Turn off the alarm for medicine cooldown."
- "What is ready now, and what comes next?"

The command interface must support creating, updating, pausing, resuming, completing, deleting, listing, and changing alarm preferences for trackers. Resource-event commands should update current values using saved rules; the AI must ask when the new current value cannot be derived safely. Stable IDs—not display order—identify trackers.

The AI must:
- Resolve game names and aliases against the user's configured game list.
- Ask a short clarification when game, tracker, amount, or target is ambiguous.
- Never invent a resource value, duration, or successful operation.
- Distinguish relative durations from absolute clock times.
- Confirm destructive or ambiguous replacement/deletion before acting.

## User-configurable rules

Every tracker owns its own editable rule. Reusable presets may be copied, but editing one tracker must never silently change another.

- Regeneration: current, maximum/target, units gained per interval, interval length, and elapsed-vs-clock-mark timing.
- Drain: current, alert/target value, units lost per interval, interval length, and elapsed-vs-clock-mark timing.
- Manual countdown: duration or due time.
- Fixed cooldown: cooldown duration and optional action label.
- Daily reset: local reset time and recurrence.

The AI should reuse saved rules so users do not need to repeat configuration on every update. If the user reports an amount spent/gained, calculate the new value only when the prior value and event amount are known and trustworthy. Otherwise ask. Clamp or reject values outside configured bounds; never silently wrap values.

## Dashboard and management

The web reference supplied by the user groups a large tracker list by game and presents a compact "next upcoming and ready" summary. GamePulse should adapt the information hierarchy to its 240 × 320 screen:

1. **Next Up:** nearest due/ready trackers, game + tracker names, status, and a compact upcoming count/list.
2. **Game view:** configured games and their trackers, grouped by game. Identical tracker names in different games remain distinct.
3. **Tracker detail:** current/maximum value or remaining time, rule summary, alarm state, update/start/reset controls, and edit/delete actions.
4. **Add tracker:** select/create game, name, type, rule fields, alarm preference, and optional sync source.
5. **Settings:** time-source health, voice connection, brightness, power behavior, and integrations.

The physical UI must be a small-screen adaptation, not a literal dense web-page port. UP/DOWN navigate; OK selects; long-press behavior must be verified against BSP examples before implementation. Voice is the preferred path for frequent updates.

## Alarms and notifications

- Each tracker has an independent alarm enabled/disabled setting.
- Ready events must be visible in the dashboard; audible/vibration behavior must respect hardware capabilities and user settings.
- Multiple trackers becoming ready together must be handled without losing notifications.
- Alarm preference persists independently from timer state.

## Torn integration and sync

Torn API synchronization is optional and opt-in. The UI should expose connection state, manual sync, credential replacement, last successful sync, and configured auto-sync interval. Auto-sync must be explicitly enabled, rate-limited, and run only when connectivity and power policy permit. A browser-only "while tab is visible" behavior from the reference website does not apply directly to the embedded device; GamePulse should use a device-appropriate background policy.

Use only documented API fields and user-provided credentials. Never assume the API exposes every tracker. Manual and voice updates remain available for unsupported data. API keys must not appear in logs, source control, AI prompts, or display text after entry.

## Layouts and snapshots

Support two distinct backup concepts:

- **Layout preset:** saves tracker definitions, game grouping, rules, alarms, and sync configuration, but does not overwrite live resource values or running due times when restored. Trackers restored from a layout but absent from the current setup start in a safe fresh/unknown state.
- **Snapshot:** saves both configuration and live state, including current bar values and running timer deadlines. Restore must clearly warn that it replaces current live state.

Presets are local initially. Cross-device synchronization is a later capability and must not be implied until account/storage infrastructure exists. Restore operations require confirmation and a versioned schema.

## Timer behavior and storage

- Store stable tracker ID, game ID, type, label, rule, alarm preference, current state/value, priority, and creation order.
- Persist trackers, game profiles, layouts, and snapshots in NVS using a versioned schema; measure storage before raising the initial 64-tracker limit.
- Use monotonic time during a running session. For clock-mark ticks and daily resets, use a trustworthy wall clock. After reboot, reconstruct elapsed time only from a trustworthy wall clock; otherwise mark affected trackers as needing time correction rather than guessing.
- Sort Next Up by earliest due time, then user priority, then creation order.
- Trackers for different games run concurrently.

## Power and reliability

- Default brightness around 70%; expose a setting and persist it.
- Dim after roughly 45 seconds of inactivity; turn the display off after roughly 3 minutes, with configurable timeout and optional always-on mode.
- Wake on any physical button and consume the wake press.
- Show battery state when available; degrade gracefully when unavailable.
- Keep audio, network, and storage work out of button callbacks and LVGL rendering.
- No motion sensor dependency.

## Acceptance criteria

- More than 16 concurrent trackers work; initial target is 64.
- Custom game IDs and aliases work without changing tracker-engine code.
- All five tracker types and both interval timing modes have host tests.
- Voice commands can update configured trackers without repeating their rules and ask for missing/ambiguous values.
- Alarm preferences are independent and persistent.
- Layout restore preserves live values; snapshot restore restores them with confirmation.
- Torn sync is opt-in, documented-field-only, and never exposes credentials.
- Restart recovery never fabricates elapsed time.
- Static, firmware, and device validation are reported separately.

## Implementation constraints and assumptions

- The current branch is an ESP-IDF 5.5.3 application and has no voice assistant runtime integrated yet.
- FoloToy voice services or an MCP-capable assistant runtime may be used, but compatibility with this branch must be proven before selecting the final transport.
- The 64-tracker capacity is a first target, not a promise of unlimited storage. Increase only after memory and persistence measurements.
