# TASKBOARD.md — live phase status

Legend: `[x]` done · `[~]` in progress · `[ ]` not started.
Updated at every phase gate (see `CHANGELOG.md`).

---

## Phase 0 — Research & plan
- [x] Read `modelence/open-soccer` — structure, physics constants, AI/match sections catalogued → `docs/SOURCES.md` §1
- [x] Read `iampopovich/OpenPitchbox` — pitch geometry, match state machine, keeper model, tests → `docs/SOURCES.md` §2
- [x] Read `dbasilioesp/game-design-documents` — **contains no template, only a link list**; used its curated guidance instead → `docs/SOURCES.md` §3, `docs/DECISIONS.md` D-003
- [x] Read `godotengine/godot-demo-projects` — fixed-step/interpolation, kinematic character, multitouch, input remap, RTL mirroring, IK, FSM → `docs/SOURCES.md` §4
- [x] Browse `quaternius.com` — pack shortlist + CC0 confirmation → `docs/ASSETS.md` §1
- [x] Browse `gameuidatabase.com` — 20 reference patterns recorded → `docs/UI_REFERENCES.md`
- [x] Choose stack, write `docs/TECH.md` with engine decision + justification
- [x] Repository scaffold, formatting/lint config, CI workflows
- [x] "Hello engine" headless packaged app builds and runs locally (`homti --version`)
- [x] Docs v1: GDD, TECH, SOURCES, ASSETS, UI_REFERENCES, PERF, TESTPLAN, DECISIONS, RISK, README, CHANGELOG

## Phase 1 — Foundation
- [x] C++20 project layout (`src/{core,ecs,physics,character,animation,ai,rules,replay,render,audio,ui,entities,maps,data,bindings}`) with CMake targets, Debug/Release, warnings-as-errors
- [x] Fixed-timestep loop: accumulator, interpolation, spiral-of-death protection
- [x] Simulation→render SoA layout with interpolation; deterministic RNG streams
- [x] Input system: touch pointers with finger ids, floating joystick, buttons, keyboard, gamepad abstraction
- [x] Quality tier detector + governor (Low/Medium/High, dynamic resolution)
- [x] Asset loader with progress, retry and caching
- [x] Debug overlay: FPS, frame time, draw calls, triangles, memory, sim time (rasterised text, PNG dump)
- [x] Scene bootstrap: test ground, capsule player, ball
- [x] Headless renderer backend (CPU rasteriser → real PNG screenshots) behind an RHI interface
- [x] Public C ABI (`engine_*`, `input_*`, `state_*`, `match_*`, `settings_*`)
- [x] Android JNI bridge skeleton + Java lifecycle hooks (source + CI build)
- [x] iOS Xcode project + macOS CI recipe (workflow)
- [x] Windows/MSVC CI workflow
- [x] Automated unit + smoke tests on the packaged build (CTest)
- [x] Balance JSON schema (`docs/schemas/balance.schema.json`) + schema tests
- [x] `tools-java/`: `Json`, AtlasPacker, MapExporter, LocalizationCompiler,
  AssetLicenseAuditor with JUnit tests (CI job `java-tools`)
- [~] All 6 CI jobs green — `format`, `build` x4, `sanitizers`, `jni-glue`,
  `android`, `java-tools`; the APK is published to the `apk-latest` release
- [~] iOS bundle build switched off on request (shell kept in `ios/`)
- [ ] Wire `QualityGovernor::state().resolutionScale` into the framebuffer
  (resize + upscale path); it is reported today but never applied —
  `docs/PERF.md` §5 "Known gap"
- [ ] Gauntlet-style soak on a physical Android device (needs device runner)

## Phase 2 — Hero street map
- [ ] Modular balcony-block facade pieces (kitbash from CC0 building kit)
- [ ] Window emissive atlas (lit/dark/TV flicker)
- [ ] Asphalt set: patches, cracks, manhole, tyre marks, wetness
- [ ] Kerb/sidewalk with paint remnants, weeds, litter
- [ ] Parked + moving cars, Algerian plates, glass/paint materials
- [ ] Trees with wind shader + leaf particles
- [ ] Street lamps: glow, halo, flicker, dusk activation
- [ ] Sky dome: gradient, horizon glow, star, wires
- [ ] Lightmap/AO bake for static geometry
- [ ] Debug-camera preset framing matching the reference photo
- [ ] Performance pass: instancing, merging, LOD, impostors
- [ ] ≥ 30 fps on Low (measured on device) + screenshot proof

## Phase 3 — Ball and player
- [ ] Import/rig 10 bodies, retarget animation sets
- [ ] Locomotion blend tree with inertia + turning
- [ ] Ball model, physics material table, Magnus, CCD
- [ ] Possession & touch model, dribble, shielding
- [ ] Pass system (short/long/through/wall)
- [ ] Shot system (charge, aim, error cone, shot types)
- [ ] Stone goals + goal-line detection + crossbar rule
- [ ] Ball–car/wall/kerb/lamp collisions with sounds
- [ ] Unit tests: 50 scripted shots, 100 random collisions, determinism hash
- [ ] Foot IK + kick-contact animation events

## Phase 4 — Match loop
- [ ] Team setup, kick-off, score, timer, win condition
- [ ] AI roles, utility scoring, perception, error model
- [ ] Goalkeeper AI + kid-keeper variant
- [ ] House-rules engine + rule toggles UI
- [ ] Ball-lost/fetch logic, traffic pause logic
- [ ] Result screen + stats collection
- [ ] Automated 100-match simulation with stuck-state detection
- [ ] Balance pass on attributes and difficulty

## Phase 5 — Animation and feel
- [ ] Full dribble skills, feints, tackles, falls, headers, volleys
- [ ] Celebration sets + idle-life animations
- [ ] Hand poses (call for ball, fist, point)
- [ ] Facial system: eyes track ball, blink, mouth shapes
- [ ] Camera polish, goal cam, replay, slow-mo
- [ ] Hit-stop micro-pauses on strong contacts
- [ ] Particle polish: dust, sweat, sparks, leaves

## Phase 6 — Audio and atmosphere
- [ ] Audio engine: pooling, spatialisation, ducking, iOS unlock
- [ ] Full audio event table implemented (3–6 variants each)
- [ ] Ambient layers per map and time of day
- [ ] Dynamic music (menu/match/match point/goal/result)
- [ ] Darija voice lines + subtitles
- [ ] Traffic, balcony, animal events

## Phase 7 — Content and meta
- [ ] Maps M2–M5 built and optimised
- [ ] Modes: tournament, career, challenges, penalty, winner stays
- [ ] Cosmetics, shop, missions, achievements, daily rewards
- [ ] Localization AR/FR/EN with RTL
- [ ] Photo mode + gallery
- [ ] Share-clip export (native MP4, GIF fallback)

## Phase 8 — Optimisation and QA
- [ ] Low-end profiling report; draw calls/memory/load reduced
- [ ] Install size: content packs, streaming, per-platform compression
- [ ] Zero log errors, zero known crashes
- [ ] 30-minute soak clean

## Phase 9 — Polish and release
- [ ] UI motion + sound polish, final balance
- [ ] README + install/packaging guide (Android, Windows, iOS), changelog, credits
- [ ] Final QA matrix sign-off, signed builds, demo video script + screenshot list
