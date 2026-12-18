# Sky Fury — architecture

## Runtime flow
`main.gd` owns the continuous state machine and owns/arbitrates the arena, fighters, camera, VFX, audio, UI, saves, and mode progression. `arena.gd` generates the continuous world and collision. `fighter.gd` owns a fighter's rig, input/AI intent, combat state, flight and forms. `ai_controller.gd` is a utility/behavior-tree hybrid. `projectile.gd` simulates ki projectiles and beams. `vfx.gd` bounds particles and rigid debris. `audio_director.gd` owns spatial/layered audio. `ui.gd` and `touch_controls.gd` own presentation and input layout.

## Native boundary
`combat_core.gd` is a factory/fallback with the same method API as `SkyFuryCore` in `src/`. The GDExtension is registered at scene initialization. Native code handles performance-critical math and deterministic simulation; GDScript handles gameplay glue, content, UI, and scene objects. A missing native library falls back to the GDScript implementation for desktop QA; Android release builds are intended to include the Android libraries.

## Physics and destruction
Godot Physics provides character collision, rigid vehicles, rigid debris, and terrain collision. Buildings/trees/vehicles emit damage/fracture signals to the main controller. `vfx.gd` caps live debris and effects, puts settled fragments to sleep, and retires old fragments. This is a mobile-conscious alternative to an unbounded destruction simulation; Jolt is not currently integrated.

## Content pipeline
`tools/generate_assets.py` uses a fixed seed to create original PBR texture sets, a heightfield, fighter/form/combo data, animation curves, an icon, and synthesized PCM audio/music. The release build imports these resources through Godot. `docs/ASSET_LICENSES.csv` is copied to `assets/credits.csv` for the in-game credits screen.

## Android
`android_plugin/` builds a Kotlin `GodotPlugin` AAR. `android/plugins/SkyFuryAndroid.gdap` registers it using Godot 4.8's plugin format. The bridge in `scripts/android_bridge.gd` is a no-op off Android. `build.sh` and `.github/workflows/android.yml` perform native compilation, import, export, alignment, signing, verification, and release upload.

## Saving and localization
`save_manager.gd` writes versioned JSON to `user://sky_fury_save.json`, merging known settings/progression fields and rejecting unsupported versions. UI strings are dictionaries for English, French, and Arabic; Arabic sets RTL layout direction. Touch layout is separately persisted as JSON.
