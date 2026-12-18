# Sky Fury

Sky Fury is an original, franchise-free native Godot 4 fighting and flying game. The playable arena is generated locally from original procedural meshes, PBR texture sets, animation, and audio; no Dragon Ball or other copyrighted character assets are used.

## Run

```bash
# Desktop/editor (Godot 4.8+)
godot --path sky_fury

# Generate the real content set and run headless checks
python3 sky_fury/tools/generate_assets.py --output sky_fury/assets/generated
```

## Android

```bash
cd sky_fury
./build.sh
```

The build script expects `GODOT_BIN`, `ANDROID_HOME`, `ANDROID_NDK`, and JDK 17 (or their standard equivalents). It generates assets, imports the project, exports an arm64 APK, zipaligns it, and signs it with a release keystore. See `docs/BUILD.md` and `.github/workflows/android.yml` for the reproducible CI path.

## Source map

- `scripts/main.gd` — continuous run/state machine and scene wiring
- `scripts/arena.gd` — 1.2 km procedural arena, city, terrain, sky and weather
- `scripts/fighter.gd` — original rigged fighters, combat, flight and transformations
- `scripts/combat_core.gd` — GDScript fallback for the C++ combat extension
- `src/` — C++ GDExtension combat/projectile/fracture/AI math
- `scripts/ui.gd` — HUD, menus, localized touch controls and layout editor
- `scripts/audio_director.gd` — spatial/layered original audio
- `android/` — Kotlin Android integration and Gradle plugin project
- `tools/generate_assets.py` — deterministic original texture/mesh/audio generator

The C++ extension is optional on desktop so the game remains testable without a native toolchain; the Android CI build compiles and packages it. See `docs/STATUS.md` for exact verification and limitations.
