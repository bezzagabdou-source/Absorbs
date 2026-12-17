# Changelog — HOMTI FOOT

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions are
`MAJOR.MINOR.PATCH` and every entry lists the commit subjects that produced
it. This file is updated in the same change that introduces the behaviour.

## [Unreleased]

### Visual upgrade — textured street (Phase 1 scene)

- **Procedural texture pipeline** (`src/render/textures.{hpp,cpp}`): seeded
  256² generators for cracked asphalt, a windowed facade grid (lit and unlit),
  concrete and dirt, each followed by a box-filtered mip chain. No image files
  and no third-party pixels — every surface is generated at scene reset.
- **RHI-level sampling**: `render::Texture` plus `Material::albedoMap` /
  `uvTiling`, nearest sampling with a per-triangle mip level picked from the
  UV/screen area ratio, perspective-correct UVs, and distance fog mixed per
  pixel *after* the texture so the haze colour is never multiplied by the
  albedo.
- **Street dressing**: kerb widened into a raised 1.5 m sidewalk, roof and end
  caps so the window tile never shows on top of the blocks, goal stones with
  `BoxCollider`s (the GDD's goalposts), lamps and trees moved onto their own
  pavements, ground plane trimmed to the street width (removes ~8 % of shaded
  pixels).
- **Imported 3D props**: a minimal glTF 2.0 binary loader
  (`src/render/gltf.{hpp,cpp}`) puts Kenney's CC0 **sedan and suv** meshes on
  the street — vendored in `assets/models/` and base64-embedded in
  `src/render/models_data.cpp` (regenerate with
  `python3 scripts/embed_models.py`) so the APK reads them without a
  filesystem. The block-out boxes stay as the fallback, the car colliders now
  match the imported footprint (3.2 × 1.9 × 1.7 m), and three unit cases cover
  the file path, the embedded copy and the failure path.
- **Measured cost** (same-machine A/B, `--bench`, 640×360 low): baseline
  `e8f56e7` 50.9 ms → 66.9 ms, of which textures ≈3 ms; 33 draws / 1.4 k
  triangles / 7.2 MB peak RSS stay far inside the Low-tier budgets. Full
  breakdown in `docs/PERF.md` §5.

### Phase 2 — native shells (in progress)

- **Android shell** (`android/`): Java 17 + JNI over `src/bindings/c_api.h`,
  Gradle/AGP 8.5.2, minSdk 24 / compileSdk 34, NDK 26.3.11579264,
  `GameView`/`GameActivity`/`KeyMap`, 14 `Java_com_homti_foot_EngineBridge_*`
  natives, vector launcher icon, APK artifact from CI.
- **iOS shell** (`ios/`): Objective-C++ over the same C ABI,
  `HOMTI_TARGET_IOS` CMake bundle target (`HomtiFoot`), `Info.plist`
  (landscape, offline, full-screen), `CADisplayLink` clock, `CGImage` →
  `CALayer.contents` present, finger ids via `NSMapTable`.
- **CI** runs 6 jobs: `format`, `build` (linux-gcc, linux-clang,
  windows-msvc, macos-appleclang), `sanitizers`, `jni-glue`, `android`,
  `java-tools`. The Android job publishes the debug APK to the `apk-latest`
  release for a stable download link; the iOS bundle build was switched off
  on request (the shell sources stay in `ios/`).
- **`tools-java/`**: a dependency-free `Json` reader/writer plus
  `AtlasPacker`, `MapExporter`, `LocalizationCompiler` and
  `AssetLicenseAuditor` (Gradle + JUnit 5, Temurin 17 on CI). `gradle test`
  is green and the licence auditor runs against the real `docs/ASSETS.md`.

### Fixed

- `src/input/input.cpp` — no char-literal array subscripts; NDK clang
  rejects them (`-Wchar-subscripts`), now enabled project-wide.
- `src/assets/loader.cpp` — explicit `streampos` → `streamsize` cast so the
  32-bit `armeabi-v7a` build stays clean under `-Wshorten-64-to-32`.
- CI failure greps now exclude Gradle `> Task` lines and print the real
  error as GitHub annotations, and the Android job retries transient Maven
  `429` dependency fetches.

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
