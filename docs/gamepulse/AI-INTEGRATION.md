<p align="right"><strong>English</strong> · <a href="AI-INTEGRATION.zh_CN.md">简体中文</a></p>

# GamePulse AI Integration

## Intended experience

The user speaks naturally to the Passport. The assistant interprets the request and invokes a GamePulse tool; GamePulse validates and applies the operation locally. The assistant then reports the actual result.

The ESP32-C3 does not run the language model. Speech recognition and language understanding belong to the connected voice-assistant service.

## Recommended tool surface

Register these device-side tools through the selected MCP-capable assistant runtime:

| Tool | Required arguments | Behavior |
| --- | --- | --- |
| `gamepulse.add_timer` | `game_id`, `label`, `duration_seconds` | Create and start a timer; return its stable ID. |
| `gamepulse.update_timer` | `timer_id`, `duration_seconds` | Replace its countdown and restart it. Optional `game_id` and `label` rename/reassign it. |
| `gamepulse.pause_timer` | `timer_id` | Pause a running timer. |
| `gamepulse.resume_timer` | `timer_id` | Resume a paused timer. |
| `gamepulse.complete_timer` | `timer_id` | Mark a READY timer complete. |
| `gamepulse.delete_timer` | `timer_id` | Delete a timer. |
| `gamepulse.list_timers` | none | Return all active, paused, ready, and idle timer records. |

Durations are integer seconds at the tool boundary and converted to milliseconds after range validation. Timer IDs are stable identifiers, never array positions.

## User-defined rules

Each timer/action owns its own rule. The user can configure a fixed countdown duration or a regeneration formula (current value, target value, units restored per interval, interval length). GamePulse calculates the required countdown using the saved rule and rounds regeneration up to a whole interval. Rules may be copied as presets, but editing one action must not modify another action's rule.

When the user says a resource was consumed, AI should use the saved rule and a trusted current resource value. If the current value is unknown, ask the user; do not infer it from an old or assumed value. Voice commands can then simply report events or request a timer change without asking the user to repeat the full rule each time.

## Natural-language interpretation rules

- "Torn energy will be full in 45 minutes" means add/start a 2,700-second timer for the Torn energy action.
- "I just spent energy" should use a configured Torn energy rule and the known/current resource amount if available. If the required amount or rule is unknown, ask a short clarification instead of guessing.
- "Move the HoboWars timer to 20 minutes" must identify the intended existing timer. If more than one matches, ask which one.
- "What's ready?" and "what is next?" should call `gamepulse.list_timers` and answer from returned state, not model memory.
- Do not claim a change succeeded until the device tool returns success.
- A natural-language mention of a timer is not authorization to delete or replace an ambiguous existing timer.

## Game profiles and rules

Game IDs are stable slugs such as `torn`, `hobowars`, `masked-city`, `zed-city`, and `cartel-empire`. New IDs are accepted by the timer engine; the application layer owns display names, aliases, action presets, and optional regeneration/cooldown rules.

Profiles should be editable/persisted data, not a compile-time enum. For resource regeneration, store the rate/formula and maximum/current resource assumptions needed to calculate a full-ready timer. If current state cannot be obtained from a documented API or supplied by the user, ask rather than invent it.

## Current implementation boundary

- The portable scheduler supports 64 concurrent timer slots and arbitrary game ID strings.
- Each timer has a stable ID.
- `gamepulse_command_apply()` is the transport-independent command boundary. It supports add, update, pause, resume, complete, and delete operations. `gamepulse_command_list()` returns stable-ID snapshots of every stored timer for the AI list tool.
- The current GamePulse branch still uses ESP-IDF 5.5.3 and has no voice assistant/MCP transport integrated.
- FoloToy's XiaoZhi Passport project documents device-side MCP tool registration, but its current project requirements specify ESP-IDF 6.0.1 or later. Integrating that runtime directly therefore requires an explicit SDK migration decision; alternatively, a compatible MCP/voice transport must be ported and validated for this branch.

## Security and reliability

- Do not embed Wi-Fi credentials, API keys, or server tokens in source.
- Validate tool arguments and timer IDs on-device even when the LLM supplies them.
- Keep storage and network work in worker tasks, not button callbacks or the LVGL task.
- Persist timers with a versioned schema. On reboot, use only a trustworthy wall clock to reconstruct elapsed time.
- Voice integration is not complete until an end-to-end spoken command is demonstrated on physical hardware.
