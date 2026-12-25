<p align="right"><strong>English</strong> · <a href="PRD.zh_CN.md">简体中文</a></p>

# GamePulse — Product Requirements

## Goal

GamePulse is a compact, offline-first multi-game action and cooldown tracker for FoloToy AI Passport. It answers one question at a glance: **what should I do next, and when?**

Target: ESP32-C3, 8 MB flash, no PSRAM, 240 × 320 portrait display. Compatibility mode: `standard` — all functionality is available through UP, DOWN, and OK on both Standard and Motion editions. Motion input is not required.

## Games

Initial game profiles:
- Torn — optional API-assisted synchronization, only for fields supported by Torn's documented API and only after the user configures an API key.
- HoboWars
- Masked City
- Zed City
- Cartel Empire

Games without an API use manual timers. The data model must allow adding future games without changing timer-engine logic.

## Main experience

1. **Next Up dashboard** — show the nearest actionable timer, remaining time, game name, action label, and a compact list of other upcoming actions.
2. **Game list** — select a game and view its tracked actions.
3. **Action editor** — create an action with a name, duration, optional note, and optional repeat behavior.
4. **Timer controls** — start, pause, resume, complete, and reset an action.
5. **Settings** — brightness and screen-off timeout; API configuration only if implemented securely.

UP/DOWN move selection. OK selects or confirms. Long OK navigates back or opens contextual actions; exact short/long semantics must be checked against the BSP button API and repository examples before implementation. Wake presses must be consumed.

## Timer behavior

- Store deadlines as UTC/epoch seconds and use monotonic time for in-session countdown display where appropriate.
- Persist timer state and settings in NVS with a versioned schema.
- On reboot, reconstruct remaining time from persisted wall-clock data only if a trustworthy time source is available. Otherwise mark timers as needing time correction; never silently invent elapsed time.
- Expired timers become READY and remain visible until completed or restarted.
- Sort actionable items by earliest due time; break ties by user-defined priority and stable creation order.
- Support multiple concurrent timers per game and across games.
- Keep the timer engine independent of ESP-IDF and LVGL; cover it with host tests.

## Torn integration

Torn API support is optional and must not block manual use. Never hard-code credentials. Provide a user-entered API key only if secure storage and an explicit opt-in flow are implemented. Do not assume API endpoints expose every game action or cooldown. Unsupported actions remain manual. Network work must run in a worker task, never in button callbacks or the LVGL render path.

## UI direction

Create a fresh, purposeful dashboard rather than reusing the baseline hardware-test menu or `ui_pixel` shell. Use a dark, high-contrast "mission control" visual language with a clear next-action focus, restrained accent colors, legible typography, and compact rows. Keep critical content inside the 30 px rounded-corner safe area.

## Power and reliability

- Default brightness around 70%; expose a setting and persist it.
- Dim after roughly 45 seconds of inactivity; turn the display off after roughly 3 minutes, with configurable timeout and optional always-on mode.
- Wake on any physical button and consume the wake press.
- Show battery state when available; degrade gracefully when unavailable.
- No motion sensor dependency; Standard edition must boot and operate fully.

## Acceptance criteria

- Add, edit, start, pause, resume, complete, and delete manual action timers.
- Multiple games and simultaneous timers work correctly.
- Dashboard always identifies the next due/ready action.
- Timer state survives restart without fabricating time when wall clock is unavailable.
- Three-button navigation is complete and discoverable.
- Brightness, dimming, and screen-off settings work and persist.
- Pure logic has host tests; run repository static, firmware, and full validation gates.
- Report build, host tests, and device tests separately. Flash only after explicit user approval.

## Assumptions and open implementation constraints

- Initial app is offline-first; no cloud service or phone companion is required.
- Torn API synchronization is a later, opt-in integration, not a prerequisite for the first usable increment.
- Since the device has no touch input and only three keys, text entry for action names and API keys must be designed deliberately (for example, a character picker) or deferred to a later companion workflow.
- Real-world clock availability and reboot-time timer reconstruction must be verified against the actual firmware's time facilities before claiming accurate offline countdowns.
