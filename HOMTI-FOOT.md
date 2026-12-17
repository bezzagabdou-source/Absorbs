# HOMTI FOOT

**Arcade-realistic Algerian street football — 2v2 to 5v5, fully offline,
native only.**

The game lives in [`homti-foot/`](./homti-foot/). This file is the index; the
detail is in the game's own docs.

```sh
cd homti-foot
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DHOMTI_WARNINGS_AS_ERRORS=ON
cmake --build build
ctest --test-dir build --output-on-failure
./build/homti --shot shot.png
```

## Non-negotiables

- **Native mandate.** C++ for gameplay/physics/AI/rendering, Java 17+ for the
  Android JNI layer and `tools-java/`. Unreal Engine 5.x C++ is the primary
  engine reference for the shipping build. A browser, WebGL, WebAssembly or
  PWA is never an acceptable fallback, in any phase, for any reason.
- **Fully offline.** No server dependency at runtime; every asset ships in
  the package and is logged in `homti-foot/docs/ASSETS.md`.
- **Free and legal assets only** (CC0 / CC-BY / MIT), each with URL, date and
  licence.
- **Performance first:** 30 fps on a 4-year-old budget Android or iPhone,
  60 fps on mid-range hardware, cold start under 8 seconds, ≤150 draw calls
  on the Low tier.
- **Determinism:** 60 Hz fixed step, per-system RNG, FNV-1a state hashes —
  two identical runs must produce identical hashes.

## Platforms

| Platform | Shell | Built by |
|---|---|---|
| Android (APK / AAB) | Java 17 + JNI over `src/bindings/c_api.h` | Gradle, GitHub Actions |
| Windows (exe / installer) | Win32 over the same C ABI | CMake + MSVC, GitHub Actions |
| iOS (Xcode project) | Objective-C++ over the same C ABI | Xcode, macOS GitHub Actions |

## Phase status

| Phase | Scope | Status |
|---|---|---|
| 0 | sources, GDD, decisions, task board, CI skeleton | **done** |
| 1 | engine skeleton: ECS, fixed step, ball solver, renderer, tests | **green** (121 cases / 49 752 assertions); textured street scene shipped (procedural 256² asphalt/facade/concrete/dirt + mips, raised sidewalk, goal stones) plus imported Kenney CC0 car meshes via a new glTF loader — CI green, APK updated |
| 2 | native shells (Android / iOS / Windows) + `tools-java/` | **in progress** — Android APK green in CI and published to the `apk-latest` release; `tools-java/` complete and green; iOS build switched off on request (shell kept) |
| 3 | match rules, utility AI, 5 maps, house rules | not started |
| 4 | real RHI (Vulkan / Metal), animation, audio | not started |
| 5–9 | content, localisation AR/FR/EN+RTL, polish, ship | not started |

## Documents

| Doc | Purpose |
|---|---|
| [`homti-foot/docs/GDD.md`](./homti-foot/docs/GDD.md) | game design |
| [`homti-foot/docs/SOURCES.md`](./homti-foot/docs/SOURCES.md) | every reused source: what / file / how used |
| [`homti-foot/docs/DECISIONS.md`](./homti-foot/docs/DECISIONS.md) | architecture decision records |
| [`homti-foot/docs/ASSETS.md`](./homti-foot/docs/ASSETS.md) | asset provenance and licences |
| [`homti-foot/docs/schemas/balance.schema.json`](./homti-foot/docs/schemas/balance.schema.json) | JSON schema for `data/balance.json` |
| [`homti-foot/docs/TASKBOARD.md`](./homti-foot/docs/TASKBOARD.md) | live task board |
| [`homti-foot/docs/PERF.md`](./homti-foot/docs/PERF.md) | budgets and measured FPS per tier |
| [`homti-foot/docs/TESTPLAN.md`](./homti-foot/docs/TESTPLAN.md) | test matrix and gate checklist |
| [`homti-foot/CHANGELOG.md`](./homti-foot/CHANGELOG.md) | running changelog |
| [`homti-foot/README.md`](./homti-foot/README.md) | build / run / test reference |
