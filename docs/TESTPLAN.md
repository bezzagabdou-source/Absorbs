# Test plan and evidence

## Automated per-phase baseline

- Production build succeeds from clean dependencies.
- Unit tests: deterministic fixed-step update; finite/bounded actor state; normalized input; quality-tier bounds; match state transitions/watchdog.
- Browser smoke: load game route, verify WebGL2/fallback behavior, tick the loop, verify diagnostics, joystick changes actor state, keyboard works, tier selector persists.
- PWA smoke: manifest valid, worker registers in secure context, core shell paths are same-origin and cached; offline fallback is readable.
- Console: zero uncaught errors; capture warnings and explain any browser-generated capability warnings.

## Manual/device QA matrix

| Target / condition | Required check | Evidence/status |
|---|---|---|
| Desktop Chromium headless | production page render, controls, console | Add screenshot/log under `docs/qa/` per release phase |
| iPhone Safari (current) | WebGL2, landscape, safe areas, touch, audio unlock, offline install | Not available in sandbox; mandatory before release |
| Older iPhone Safari | memory, sustained 30 FPS, thermal quality governor | Pending physical-device test |
| Low-end Android, 2 GB | 30 FPS Low; multi-touch; orientation | Pending physical-device test |
| Mid Android / tablet | Medium tier, layout and performance | Pending physical-device test |
| Slow 4G / offline | first-interactive/load budgets, offline cold and warm start | Pending browser network emulation |
| Arabic RTL | mirrored controls/text shaping/numerals | Pending localization phase |
| Soak (30 min) | memory trends, deadlocks, audio-context interruptions | Pending complete match loop |

## Game-specific test checklist

Physics safety/CCD and deterministic replay; AI progress under 10 Hz decision cadence; save migration/corruption recovery; every map/mode start/end; all control gestures and accidental multi-press handling; camera obstruction; all audio event paths; traffic and fetch interruption; reduced motion; color-blind readability. Tests are added with corresponding feature phases, not falsely marked passed before implementation.

## Evidence recording

Place generated logs/screenshots in `docs/qa/` with date, browser/device/profile, build commit and measured values. Never label a simulated profile as a physical device. Phase 1 sandbox can only verify compilation/runtime and browser automation if available.
