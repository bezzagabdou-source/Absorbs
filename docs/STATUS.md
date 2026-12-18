# Sky Fury — honest implementation status

Last updated: 2026-12-18 (sandbox UTC).

## Implemented in source (verification in progress)
- Native Godot 4 project with a continuous menu → arena → combat/flight → results run.
- Original six-fighter roster, four transformation data stages, eight-step combo definitions, procedural `Skeleton3D` rigs, bone animation, hair/cloth secondary motion, and analytic IK approximations.
- 1.2 km × 1.2 km heightfield arena with collision, city buildings, vehicles, trees, temple, rooftop/floating islands, lake/waterfall, procedural sky, day presets, storm rain, and race rings.
- Melee chains, ki projectiles, continuous beam collision, guard/parry/dodge resolution, momentum, hit-stop, camera shake/zoom, flight, transformations, finishers, and defeat flow.
- Destructible buildings/vehicles/trees, bounded rigid debris pool with sleeping, impact particles, shockwave rings, smoke/explosion effects, and grass shockwave shader uniforms.
- Original synthesized spatial audio, reverb buses, layered music, compressor/ducking, versioned JSON saves, achievements, story/free/survival/training/race/daily mode wiring, and Arabic/English/French UI strings with RTL layout selection.
- Multi-touch joystick/action buttons, camera swipe, saved touch layout editor, gamepad input mappings, and Kotlin Android integration source.
- C++ GDExtension source, desktop/Android CMake build path, one-command build script, GitHub Actions Android release workflow, asset license CSV, credits, decisions, and this status document.

## Partial / not yet verified
- Godot import, GDScript parsing, runtime behavior, native extension loading, and the AI-vs-AI full-fight selftest are being validated; do not infer success from source presence.
- Android APK export/signing and release upload have a CI pipeline but are not yet confirmed successful.
- Emulator installation/launch/full-fight testing, screenshots/video capture, 30-minute crash soak, thermal testing, and mid-range Snapdragon performance are not yet measured.
- Full-size generation succeeded in the sandbox and was validated in the project's ignored `assets/generated/`: 162 files total / 493,536,972 bytes including the manifest (161 payload files / 493,536,603 bytes excluding it). This is generated source content, not yet a measured final-APK size. Quick assets remain development-only; CI regenerates the full set.
- Advanced requested features remain partial: mocap-quality animation, full cloth simulation, Jolt, cascaded shadow/SSAO/DOF parity on every mobile GPU, complete occlusion/texture streaming, every advanced VFX/audio layer, and all progression unlocks/outfits/skill-tree depth.

## Missing / not claimed
- No signed APK download is claimed until the CI release artifact exists and is verified.
- No local emulator test, captured gameplay video, or measured 60 FPS/2.5 GB/30-minute result is claimed.
- No web build is supplied, intentionally.

## Verification records
See `docs/PERFORMANCE.md`, `docs/QA.md`, and release logs for actual measurements. Any failed or skipped check must be recorded there rather than hidden.
