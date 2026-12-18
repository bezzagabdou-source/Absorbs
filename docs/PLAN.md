# Sky Fury — implementation plan

## Scope and delivery contract
- Original, franchise-free fighting/flying game; Godot 4 native Android project.
- C++ gameplay/core extension, GDScript presentation/content glue, Kotlin Android integration.
- One continuous arena run: menu -> select fighter/mode -> combat/flight/transformations -> results -> progression save.
- Signed arm64 Android 8.0+ APK, reproducible build, CI release workflow, source and documentation.
- No web build, no copyrighted character assets, no fabricated test results.

## Milestones (execute in order)
1. **Project setup and reproducible toolchain** — create Godot project, asset generator, C++ extension scaffolding, Android Gradle plugin, build scripts, documentation and CI.
2. **Terrain, sky and arena** — procedural 1.2 km playable terrain, city/forest/cliffs/water/rooftop/floating islands, layered materials, day/weather presets and scalable rendering.
3. **Original characters and rigs** — six original procedural humanoid fighters with silhouettes, PBR texture sets, skeletal rigs and four transformation states each.
4. **Animation and locomotion** — procedural stance, locomotion, aerial, hit, guard, dodge, knockback and victory animation; foot/look/hand IK where supported by the runtime rig.
5. **Combat core** — C++ hit detection, damage/momentum, combos, ki, projectiles/beams, blocks/parries/dodges, hit-stop, camera shake and AI steering/flight physics.
6. **Flight and transformations** — takeoff, hover, banking, speed trails, sonic boom, transformation charge and stat/aura changes.
7. **Destruction and VFX** — pooled rigid debris, fractures, glass/concrete/terrain damage, particles, smoke/fire/shockwaves and impact feedback.
8. **Audio** — original procedural layered effects, spatial sources, ambience, dynamic music and Android haptics.
9. **UI, touch controls and modes** — responsive HUD/menu, repositionable touch layout, gamepad input, Arabic/English/French, settings, story/free battle/survival/training/race/daily modes, saves/unlocks/credits.
10. **AI and progression** — difficulty levels, distinct fighter styles, habit adaptation, ten-fight ladder, multi-phase final boss and persistent progression.
11. **Optimization** — quality tiers, LOD/pooling/sleeping debris, adaptive resolution, memory/thermal instrumentation and performance measurements.
12. **Android build and signing** — arm64 Godot export, Kotlin plugin, APK zipalign/sign v2/v3, release keystore handling and GitHub Actions release.
13. **QA and delivery** — headless tests, Android/emulator smoke test where infrastructure permits, gameplay capture/screenshots, full-fight test, honest STATUS/PERFORMANCE/DECISIONS/CREDITS and download links.

## Gate after each milestone
Build/import and run automated tests. A milestone is marked complete only when its implementation and checks exist; otherwise it is explicitly recorded as partial/missing in `docs/STATUS.md`.

## Initial environment findings
The repository had no Godot, Java, Android SDK/NDK, emulator, or Gradle installation. The sandbox has 2 CPUs, ~3.8 GiB RAM and ~20 GiB free disk. Network egress is restricted to the hosts supplied by the environment. The build will therefore use GitHub-hosted Android tooling where necessary and will not claim local emulator testing unless it actually occurs.
