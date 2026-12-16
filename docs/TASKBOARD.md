# HOMTI FOOT task board

Legend: `[x]` completed in the repository; `[~]` researched/planned or partial implementation; `[ ]` not yet implemented. Phase completion is separate from checklist progress.

**Phase status:** Phase 0 research/docs are complete. Phase 1 has a runnable browser foundation but is **not acceptance-complete**: Emscripten WASM compilation/load, automated browser-console evidence, and physical iPhone/low-end Android validation remain blocked/pending.

## Phase 0 — Research & Plan
- [x] Open/read open-soccer; document ball/game loop/AI structure and target adaptation.
- [x] Open/read OpenPitchbox; document geometry, rebounds, controls and match patterns.
- [x] Read game-design-documents; note it is a resource library, synthesize a practical GDD outline.
- [x] Read Godot demo repo and 3D directory; port relevant patterns conceptually.
- [x] Browse Quaternius; shortlist character/city candidates and record license/source.
- [x] Browse Game UI Database; log 20 categories/patterns with links, no screenshot reuse.
- [x] Decide stack and document rationale, constraints and risk register.
- [~] CI / lint / test setup — root CI is pre-existing; game-specific CI added with Phase 1 package.
- [ ] Hello WASM artifact — blocked until Emscripten toolchain is available; source and build recipe in Phase 1.
- [x] First versions of docs and risks written.

## Phase 1 — Foundation
- [~] CMake/Emscripten C++ build source and scalar/SIMD options (toolchain not installed in sandbox).
- [ ] Java 17/Gradle asset/localization tooling and JUnit checks (JDK/Gradle unavailable in sandbox).
- [x] Fixed 60 Hz core, bounded accumulation/interpolation.
- [x] Typed bridge shape + JS development fallback (backend is reported).
- [x] Touch joystick/buttons and keyboard controls.
- [x] Quality tiers/governor and debug overlay.
- [x] Minimal generated scene/game loop and graceful WebGL initialization error (scene assets are procedural).
- [x] PWA manifest, service worker, landscape/safe-area behavior.
- [~] Automated unit/build + HTTP smoke; headless browser automation unavailable in sandbox.
- [ ] Verified compiled WASM on iPhone Safari and 4-year-old Android (toolchain/device unavailable in sandbox).

## Phase 2 — Hero street
- [ ] Cité des Blocs modular building and balconies.
- [ ] Emissive windows, asphalt wear/manhole/curb, props and plates.
- [ ] Parked/moving car and street event.
- [ ] Trees, lamps, dusk sky, wires and atmosphere.
- [ ] Low-tier scene performance and screenshot evidence.

## Phase 3 — Ball and player
- [ ] Player roster/rig/locomotion and ball physics.
- [ ] Possession, touches, pass, charged shots and stone goals.
- [ ] Physics safety, CCD, deterministic match/replay tests.

## Phase 4 — Match loop
- [ ] Teams, kickoff, score/timer/rules, results and stats.
- [ ] Utility AI/keeper/difficulty and interruptions.
- [ ] Automated match deadlock suite.

## Phase 5 — Animation and feel
- [ ] Skill moves, tackles, falls, celebration and IK.
- [ ] Camera/replay/slow-mo and VFX response.

## Phase 6 — Audio and atmosphere
- [ ] Audio unlock, spatial/effect pools, map ambience and event variants.
- [ ] Traffic/balcony/animal moments and Darija subtitle set.

## Phase 7 — Content and meta
- [ ] Four additional data-driven maps and map selector.
- [ ] Tournament/career/challenge/penalty/winner-stays flows.
- [ ] Cosmetics/rewards/local save/AR-FR-EN and RTL.

## Phase 8/9 — Optimization, QA, release
- [ ] Low-end physical profile, memory/load budget, offline/soak testing.
- [ ] Zero-console-error regression and final QA matrix.
- [ ] Vercel/GitHub Pages deployment guide, credits, release screenshots/demo script.
