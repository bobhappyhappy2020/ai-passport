 <p align="right"><strong>English</strong> · <a href="PRD.zh_CN.md">简体中文</a></p>

# GamePulse — Product Requirements

## Goal

GamePulse is a voice-first, multi-game timer assistant for FoloToy AI Passport. Its primary workflow is conversational: tell the Passport what happened or what you want to track, and the AI updates the timers. The display is a glanceable dashboard and a manual fallback, not the main data-entry method.

Target: ESP32-C3, 8 MB flash, no PSRAM, 240 × 320 portrait display. Compatibility mode: `standard`; all essential controls work with UP, DOWN, and OK on Standard and Motion editions. Motion input is not required.

## Games and extensibility

- Initial examples: Torn, HoboWars, Masked City, Zed City, and Cartel Empire.
- Users can add more games without changing the timer engine or recompiling a hard-coded game list.
- Every timer stores a game identifier string, not a numeric index into a fixed five-game array.
- Game display names and optional aliases are application data and must be persistable.
- Timers are not limited to 16. The first embedded implementation supports up to 64 concurrent action timers, with the limit isolated in one configuration constant and reviewed against measured heap/NVS use before increasing it.

## Voice-first interaction

The intended interaction is a natural-language conversation with an AI assistant. The AI interprets speech and invokes a structured GamePulse command interface; the microcontroller does not attempt to run an LLM locally.

Example requests:
- "Torn energy will be full in 45 minutes."
- "I just used my nerve. It should recover in two hours."
- "Add a 30-minute HoboWars timer."
- "Change my Zed City scavenging timer to 20 minutes."
- "Mark the Cartel Empire timer as done."
- "What is ready now, and what comes next?"

The command interface must support adding, updating, pausing, resuming, completing, deleting, and listing timers. Each timer has a stable ID so a follow-up command can target the correct timer even if the display order changes.

The AI must:
- Resolve game names and aliases against the user's configured game list.
- Ask a short clarification when the game, action, or duration is ambiguous.
- Confirm the interpreted game/action/duration after a successful change.
- Never invent a duration or claim a timer was updated when the command failed.
- Distinguish "in 30 minutes" (a relative countdown) from a clock time such as "at 6:30".
- Ask before replacing or deleting an existing timer when the target is uncertain.

## AI integration architecture

- Speech capture, speech-to-text, LLM interpretation, and text-to-speech are separate services; GamePulse owns timer state and validates structured commands.
- Prefer an AI tool/MCP integration when the chosen Passport voice-assistant runtime supports it. A transport adapter must call the same portable command API used by host tests.
- Keep network credentials out of firmware source. Any Wi-Fi provisioning, cloud account, server endpoint, or API key must be configured explicitly and stored securely.
- Do not claim voice control is complete until an actual end-to-end voice request is tested on the device.
- The current BSP exposes microphone PCM read/write, but that alone is not speech recognition or an AI assistant. The selected STT/LLM/TTS or MCP runtime must be integrated and validated separately.

## User-configurable timer rules

Every timer can use its own rule; users are not forced to accept game-wide hard-coded cooldowns. A rule can be:

- **Fixed countdown:** user sets a duration such as 30 minutes, 2 hours, or a custom value.
- **Regeneration:** user sets current amount, target amount, units restored per interval, and the interval length. GamePulse calculates the time needed to reach the target, rounding up to the next whole interval.

Rules can be edited independently for each timer/action. A reusable preset may be copied to another action, but changing one timer's rule must not silently change other timers. AI can create or update a timer using the saved rule; if the user says a resource was spent, the assistant must ask for the new current amount unless a trusted API or previously confirmed value is available. Rules and timer state must be persisted together using a versioned schema.

## Timer behavior and storage

- Support at least 64 concurrent timers in the initial implementation; keep the capacity configurable.
- Store a stable timer ID, game ID, action label, duration/deadline, state, priority, and creation order.
- Persist timer state and custom game profiles in NVS using a versioned schema.
- Use monotonic time during a running session. After reboot, reconstruct elapsed time only from a trustworthy wall clock; otherwise mark affected timers as needing time correction rather than guessing.
- Expired timers become READY and remain visible until completed or restarted.
- Sort by earliest due time, then user priority, then creation order.
- Timers for different games run concurrently.

## Dashboard and manual fallback

1. **Next Up dashboard** — nearest actionable timer, game, action, remaining time, ready state, and a compact upcoming list.
2. **Games** — configured games, aliases, and their timers.
3. **Timer details** — edit, pause, resume, complete, reset, or delete.
4. **Settings** — voice connection status, brightness, dimming, and time-source status.

Manual timer entry remains available as a fallback, but routine updates should be possible by speaking to the assistant. UP/DOWN navigate; OK selects; long-press behavior must be verified against BSP examples before implementation.

## Torn integration

Torn API synchronization is optional and opt-in. Use only documented API fields and user-provided credentials. Do not assume the API exposes every game action. Manual or AI-spoken updates remain available for unsupported timers.

## Power and reliability

- Default brightness around 70%; expose a setting and persist it.
- Dim after roughly 45 seconds of inactivity; turn the display off after roughly 3 minutes, with configurable timeout and optional always-on mode.
- Wake on any physical button and consume the wake press.
- Show battery state when available; degrade gracefully when unavailable.
- Keep audio, network, and storage work out of button callbacks and LVGL rendering.
- No motion sensor dependency.

## Acceptance criteria

- More than 16 concurrent timers work; initial target is 64.
- Custom game IDs and aliases work without changing timer-engine code.
- A voice request can create or update a timer through the AI command adapter and receives a truthful spoken/text confirmation.
- Ambiguous commands ask for clarification and do not modify the wrong timer.
- Timer IDs remain stable across list reordering and persist across reboot.
- Dashboard always identifies the next due/ready action.
- Restart recovery never fabricates elapsed time.
- Host tests cover timer logic, scheduler capacity, command validation, and ambiguous/invalid operations.
- Repository static, firmware, and device validation are reported separately.

## Implementation constraints and assumptions

- The current branch is an ESP-IDF 5.5.3 application and has no voice assistant runtime integrated yet.
- FoloToy voice services or an MCP-capable assistant runtime may be used, but compatibility with this branch must be proven before selecting the final transport.
- The 64-timer capacity is a first target, not a promise of unlimited storage. Increase only after memory and persistence measurements.
