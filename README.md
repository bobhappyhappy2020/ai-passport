# GamePulse

GamePulse is a voice-first, multi-game timer assistant for the FoloToy AI Passport wearable. The goal is to let you tell the AI assistant what happened in a game and have it update the timer, while the screen shows the next action across all games.

## Target hardware

- ESP32-C3, 8 MB Flash, no PSRAM
- 240 × 320 portrait display
- Standard and Motion editions
- Three-button fallback: UP, DOWN, and OK
- No motion-sensor dependency

## Games and timers

Initial examples: Torn, HoboWars, Masked City, Zed City, and Cartel Empire. The timer engine accepts custom game IDs so more games can be added without changing its core.

The scheduler currently supports 64 concurrent timers with stable timer IDs. Each timer can have its own fixed countdown or configurable regeneration rule (current value, target value, amount restored per interval, and interval length). New game IDs can be added without changing the timer engine.

## Voice integration status

A portable command layer is in place for adding, updating, pausing, resuming, completing, deleting, and listing timers. The actual voice assistant/MCP transport is not yet integrated. See the [AI integration plan](docs/gamepulse/AI-INTEGRATION.md) for the intended voice workflow and current SDK compatibility constraint.

## Development status

This branch is under active development. The portable timer engine, 64-slot scheduler, command adapter, and focused host tests are implemented. The redesigned wearable UI, NVS persistence, voice transport, and device validation are still pending.

See the [product requirements](docs/gamepulse/PRD.md) for behavior and acceptance criteria.

## Development

The current branch uses ESP-IDF 5.5.3. Run the host/static checks with:

```bash
./tools/validate.sh --static
```

Build and full validation require the documented ESP-IDF 5.5.3 environment:

```bash
./tools/validate.sh --firmware
./tools/validate.sh
```

Do not flash the device without confirming the target and approving the specific firmware image.
