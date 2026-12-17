# Changelog — HOMTI FOOT

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions are
`MAJOR.MINOR.PATCH` and every entry lists the commit subjects that produced
it. This file is updated in the same change that introduces the behaviour.

## [Unreleased]

### Phase 2 — native shells (not started)

- Android (Java 17 + JNI), iOS (Objective-C++), Windows (Win32) shells
- `tools-java/`: AtlasPacker, MapExporter, LocalizationCompiler,
  AssetLicenseAuditor (Gradle + JUnit, Temurin 17 on CI)

## [0.1.0] — 2026-12-17

Phase 0 complete and Phase 1 engine green.

### Added — Phase 0 (planning and sources)

- `docs/GDD.md` — game design: audience, pillars, controls, modes, maps,
  progression, 8-kinds-of-fun mapping, accessibility, localisation.
- `docs/SOURCES.md` — every external source we read, with what was taken,
  which file it landed in, and how it is used (MIT/CC0 items only).
- `docs/DECISIONS.md` — ADR log. D-002: custom C++20 "Homti Engine" with an
  RHI abstraction; never a web stack (native mandate).
- `docs/ASSETS.md`, `docs/UI_REFERENCES.md`, `docs/TASKBOARD.md`,
  `docs/PERF.md`, `docs/TESTPLAN.md`, `docs/RISK.md`.
- Vendored dependencies under `third_party/`: Catch2 v2.13.10 (MIT),
  nlohmann/json v3.11.3 (MIT), stb 1.9 (MIT), font8x8 (public domain).
- `.clang-format`, `.clang-tidy`, `.gitignore`.

### Added — Phase 1 (engine skeleton)

- `src/core/` — scalar/angle/Vec2/Vec3/Mat4/Color math, `FixedStep` with a
  spiral-of-death clamp and dropped-tick accounting, FNV-1a state hashing,
  per-system deterministic RNG, ring-buffer logging, scoped profiler.
- `src/ecs/` — 128-entity SoA world (transform, velocity, body, stamina,
  team, stats, animation), fixed event ring, `stateHash()`.
- `src/physics/` — material table (asphalt/cement/dirt/turf/metal/wood),
  `BallSolver`: sub-stepped integration, bounce + spin retention, Magnus
  force, rolling resistance as `mu * g`, spin decay, box occlusion, surface
  impacts, lost-ball detection, capsule separation.
- `src/character/` — acceleration curves, turn inertia, walk/jog/sprint,
  stamina with **latched exhaustion hysteresis** (off at 5, back on at 15).
- `src/render/` — procedural meshes (plane/box/sphere/capsule/cylinder),
  scene + sky + lights, broadcast camera with damping and occlusion push,
  quality governor (resolution → shadows → post-FX → particles), CPU
  forward RHI: depth test, Gouraud, ACES tonemap, fog, blob shadows,
  8×8 debug overlay, PNG output via stb.
- `src/input/` — floating virtual stick, action buttons with hold/double-tap/
  swipe semantics, keyboard and gamepad mapping, handedness mirroring,
  swipe gestures (through ball, step-over, nutmeg, drag-back).
- `src/gameplay/` — `Game` shell: scene bootstrap (ground, street blocks,
  lamps, cars, player capsule, ball), 60 Hz fixed-step simulation with
  interpolation, frame report, quality governor wiring, debug overlay.
- `src/bindings/c_api.h` — stable `engine_*` C ABI: lifecycle, frame step,
  touch/key/gamepad input, tier and overlay control, frame report, PNG
  screenshot, state hash. NULL-safe on every entry point.
- `data/balance.json` + `src/data/balance.*` — tunables loaded at boot with
  defaults and a warning path when the file is missing.
- `tests/` — 113 Catch2 cases (49 608 assertions) plus `c_api_smoke.c`,
  a translation unit compiled by a **C compiler** that links the C++ engine.

### Test results (Phase 1 gate)

| Target | Result |
|---|---|
| `unit` (Catch2, 113 cases / 49 608 assertions) | pass |
| `c_smoke` (pure C ABI) | pass |
| `smoke` (600 ticks, 0 dropped) | pass |
| `bench` (300 frames) | pass |
| `shot` (PNG written and verified) | pass |

Known issues: none critical. The CPU raster backend runs ~7 fps at
1280×720 in the CI sandbox — expected, it is a reference backend and the
GPU RHI lands in Phase 4; performance work is tracked in `docs/PERF.md`.

### Commits

- `chore(homti-foot): project scaffolding, design docs and vendored deps`
- `feat(homti-foot): Phase 1 engine — ECS, fixed-step, ball solver, renderer, tests`
- `feat(homti-foot): stable C ABI for platform shells`

[Unreleased]: https://github.com/bezzagabdou-source/Absorbs/commits/main
[0.1.0]: https://github.com/bezzagabdou-source/Absorbs/commits/main
