# TESTPLAN.md — test strategy and QA matrix

## 1. Layers

| Layer | Runner | Scope | Where |
|---|---|---|---|
| Unit tests | Catch2 + CTest, every commit (Linux, Windows, macOS) | math, fixed-step, physics sanity, rules, input mapping, save/load, localisation tables, asset licence audit | `tests/unit/` |
| Determinism tests | CTest | same inputs → identical state hash across runs/threads | `tests/unit/test_determinism.cpp` |
| Simulation soak | CTest (`--soak`) | 100 automated matches, stuck-state watchdog | `tests/soak/` |
| Benchmarks | CTest (`--bench`) | sim/AI/render ms vs budgets | `tests/bench/` |
| Visual regression | CTest | rendered PNG hash/PSNR against golden frames | `tests/golden/` |
| Java tool tests | JUnit (Gradle) on CI | atlas packer, map exporter, localisation compiler, licence auditor | `tools-java/` |
| Packaged smoke | GitHub Actions | app launches, reaches menu, no log errors | `.github/workflows/*` |
| Device QA | manual + device runner | see matrix §2 | `docs/qa/` |

## 2. Device / condition matrix

| Device class | Conditions |
|---|---|
| iPhone (current + 3 years old) | cold start, orientation lock, notch/Dynamic Island safe areas, low-power mode, background/foreground |
| Low-end Android (2 GB RAM) | cold start, 30 fps Low tier, thermal throttle after 20 min, offline |
| Mid Android | 60 fps Medium, dynamic resolution behaviour |
| Tablet | layout scaling, control size presets |
| Windows PC (low/mid/high GPU) | tier detection, gamepad, keyboard remap persistence |
| All | slow network irrelevant (fully offline), system font scaling, Arabic RTL, colour-blind modes, reduced motion |

Test types: functional · performance · soak (30 min) · input stress (multi-touch)
· memory/leak · audio · localization · accessibility · regression after every
phase.

Report format: pass/fail table with screenshots and logs in `docs/qa/`.

## 3. Required suites (from the brief) and their implementation

| Requirement | Implementation | Gate |
|---|---|---|
| Ball never leaves map / no NaN | `test_ball_sanity` — 10k random impulses, assert finite & inside bounds | Phase 3 |
| Ball never tunnels at 40 m/s | `test_ball_ccd` — fire at walls/posts, assert bounce not pass-through | Phase 3 |
| Energy decreases on bounce | `test_energy_decay` | Phase 3 |
| Deterministic replay hash equality | `test_determinism` — 600 ticks twice → equal hash | Phase 1 |
| AI never deadlocks | watchdog counters in `test_match_sim` + 100-match soak | Phase 4 |
| Goal detection edge cases | `test_goal_line` — ball on line, over bar, hits stone and in, from behind | Phase 3 |
| 50 scripted shots | `test_scripted_shots` | Phase 3 |
| Input mapping | `test_actions` — remap persists, aliases resolve | Phase 1 |
| Save/load + corruption recovery | `test_save` | Phase 7 |
| Performance smoke | `bench` vs budget table in `docs/PERF.md` | every phase |
| Every sound event fires | `test_audio_events` — event table vs emitter registry | Phase 6 |
| Every map loads | `test_maps_load` | Phase 7 |
| Arabic RTL | `test_rtl_layout` — logical anchors mirrored, no negative scale | Phase 7 |
| Licence audit | `AssetLicenseAuditor` (Java) fails build on missing row | every phase |

## 4. Manual checklist per phase gate

1. Packaged build launches (state the platform and show the log).
2. Debug overlay shows sane frame time; budgets table updated in `docs/PERF.md`.
3. `ctest --output-on-failure` green; no warnings in the build log.
4. Console/log has **zero errors** (warnings must be explained).
5. Every acceptance criterion for that phase in `docs/GDD.md` §20 marked
   pass/fail with evidence.
6. Known issues list must contain no *critical* items.
