# HOMTI FOOT

Arcade-realistic Algerian street football — 2v2 to 5v5, native only.

HOMTI FOOT is written from scratch in C++20 ("Homti Engine"): gameplay,
physics, AI and rendering are all native code. There is **no web stack** — no
HTML5, no WebGL, no WebAssembly, no PWA. The Android shell is Java + JNI, the
iOS shell is Objective-C++ over the same C ABI, and the Windows shell is Win32.

> Status: **Phase 1** — engine skeleton green. See `CHANGELOG.md` and
> `docs/TASKBOARD.md` for what is done and what is next.

## Layout

| Path | What lives there |
|---|---|
| `src/core/` | math, 60 Hz fixed step, RNG, hashing, logging, profiler |
| `src/ecs/` | SoA entity world, components, events |
| `src/physics/` | materials, BallSolver (bounce, Magnus, spin, surfaces), capsules |
| `src/character/` | locomotion: acceleration, turn inertia, stamina, separation |
| `src/ai/` | utility AI, keeper, off-ball movement (Phase 3) |
| `src/rules/` | match state, house-rules engine (Phase 3) |
| `src/render/` | meshes, scene, camera, quality governor, CPU RHI backend |
| `src/input/` | touch, keyboard, gamepad, rebindable actions |
| `src/gameplay/` | the `Game` shell: scene bootstrap, fixed-step loop, overlay |
| `src/bindings/` | `c_api.h` — the stable C ABI every platform shell uses |
| `data/balance.json` | tunables (open-soccer / OpenPitchbox derived, see docs/SOURCES.md) |
| `tests/` | Catch2 suite + a pure-C ABI smoke test |
| `docs/` | GDD, sources, decisions, assets, perf, test plan, risk |
| `third_party/` | Catch2, nlohmann/json, stb, font8x8 (MIT / CC0 / public domain) |

## Build

Requires CMake ≥ 3.20, Ninja (or Make) and GCC 12+ / Clang 14+ / MSVC 2022.

```sh
cd homti-foot
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DHOMTI_WARNINGS_AS_ERRORS=ON
cmake --build build
```

Options:

| Option | Default | Effect |
|---|---|---|
| `HOMTI_WARNINGS_AS_ERRORS` | `OFF` | `-Werror` with the full strict flag set |
| `HOMTI_ENABLE_SANITIZERS` | `OFF` | ASan + UBSan on the engine and tests |
| `HOMTI_BUILD_TESTS` | `ON` | build `homti_tests` and `homti_c_smoke` |

## Run

```sh
./build/homti                     # 600-tick smoke run, prints a JSON report
./build/homti --bench 300         # frame-time benchmark
./build/homti --shot out.png      # render one frame and write a PNG
./build/homti --soak 1            # 10 000 simulated ticks, no rendering
./build/homti --size 640x360 --tier low --no-overlay
```

Exit codes: `0` pass, `1` failed invariant, `2` bad usage.

## Test

```sh
ctest --test-dir build --output-on-failure
```

Five targets: `unit` (Catch2), `c_smoke` (pure C ABI), `smoke` (600 ticks),
`bench` (300 frames) and `shot` (writes a PNG).

## Pre-commit hook

```sh
git config core.hooksPath homti-foot/scripts/hooks
```

Checks clang-format on staged engine sources (< 2 s). Add
`HOMTI_HOOK_FULL=1` to also run the unit suite before each commit.

## Continuous integration

`.github/workflows/homti-ci.yml` runs on every change under `homti-foot/`:

| Job | What it proves |
|---|---|
| `clang-format` | style gate with a pinned clang-format 23.1.8 |
| `linux-gcc` / `linux-clang` | strict `-Werror` build + full `ctest` |
| `windows-msvc` | MSVC `/W4 /WX` build + full `ctest` |
| `macos-appleclang` | AppleClang build + full `ctest` (iOS toolchain stand-in) |
| `asan-ubsan` | unit + C-ABI suite under AddressSanitizer/UBSan |
| `jni-glue` | the JNI glue compiles against the C ABI |
| `android` | NDK build of `homti_jni` + `gradle :app:assembleDebug` |
| `java-tools` | `tools-java` JUnit suite + the asset-licence audit on `docs/ASSETS.md` |

The Android job also publishes the freshly built debug APK as the `apk-latest`
release asset, so there is always a one-click download:

<https://github.com/bezzagabdou-source/Absorbs/releases/download/apk-latest/app-debug.apk>

The iOS bundle build is switched off for now (the Objective-C++ shell in
`ios/` is kept; re-enable the `ios` job in the workflow when it is wanted).

The build-time tools live in `tools-java/` — see its README for
`atlasPacker`, `mapExporter`, `localizationCompiler` and
`assetLicenseAuditor`.

## Debug overlay

`fps / frame ms / sim ms / render ms / draw calls / triangles / entities /
ball speed / tier / state hash` — drawn with the bundled 8×8 bitmap font, so
it works on every platform with zero font dependencies.

## Licence of third-party code

See `third_party/*/LICENSE*`. Everything else in this directory is part of
HOMTI FOOT; asset provenance is logged in `docs/ASSETS.md`, and every
external idea or constant we reused is recorded in `docs/SOURCES.md`.
