# GamePulse

GamePulse is an offline-first multi-game timer tracker for the FoloToy AI Passport wearable. Its dashboard is designed to show the next action across supported games, with a remaining-time countdown and quick timer controls.

## Target hardware

- ESP32-C3, 8 MB Flash, no PSRAM
- 240 × 320 portrait display
- Standard and Motion editions
- Three-button operation: UP, DOWN, and OK
- No motion-sensor dependency

## Initial game profiles

- Torn
- HoboWars
- Masked City
- Zed City
- Cartel Empire

Games without a supported API use manually configured timers. Torn API integration is optional and is not required for basic operation.

## Development status

This branch is under active development. The current implementation includes a portable timer state machine and a multi-game scheduler with host tests. The redesigned wearable UI, NVS persistence, and device validation are still pending.

See the [product requirements](docs/gamepulse/PRD.md) for behavior and acceptance criteria.

## Development

The repository requires ESP-IDF 5.5.3. Run the host/static checks with:

```bash
./tools/validate.sh --static
```

Build and full validation require the documented ESP-IDF 5.5.3 environment:

```bash
./tools/validate.sh --firmware
./tools/validate.sh
```

Do not flash the device without confirming the target and approving the specific firmware image.
