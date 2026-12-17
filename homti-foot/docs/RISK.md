# RISK.md — risk register (monitored every phase)

| # | Risk | Likelihood | Impact | Mitigation | Owner / trigger |
|---|---|---|---|---|---|
| R1 | App too large / slow to start | Med | High | content packs, streaming, lazy-load AI & replay modules, platform texture/audio compression (ASTC/BC, OGG), visible progress, cold-start timer in CI | every phase gate: cold start < 8 s |
| R2 | Mobile memory limits (iOS/Android) | Med | High | strict texture budgets, unload assets on map change, no transient allocations in tick, arena/pool allocators only | RSS in bench output |
| R3 | Thermal throttling on weak phones | High | Med | quality governor (resolution → shadows → post → particles), 30 fps cap option, no per-frame heap | soak test 20 min on low-end |
| R4 | Missing free models for the Algerian car fleet | High | Med | kitbash nearest CC0 car + recolour, generic silhouettes, no brand badges, document in `docs/ASSETS.md` | Phase 2 |
| R5 | Animation retargeting artefacts across 10 bodies | Med | Med | explicit bone-mapping table, retarget test on **all** bodies, foot-slide < 2 cm assertion | Phase 3/5 |
| R6 | Audio autoplay/interruption on iOS | Med | Low | unlock on first touch, resume after interruption, session category set early | Phase 6 |
| R7 | Touch input conflicts with platform gestures | Med | Med | pointer events with `preventDefault`, disable pull-to-refresh, safe-area insets, tested on device | Phase 1 |
| R8 | Licensing mistakes | Low | High | `AssetLicenseAuditor` fails build on any file without a `docs/ASSETS.md` row; only CC0/CC-BY; in-game attribution screen | every CI run |
| R9 | Scope explosion | High | High | strict phase gates; cut optional content first; **never** cut performance or stability; taskboard is the contract | every phase |
| R10 | AI perceived as cheating | Med | Med | transparent rubber-band limits documented in `data/ai_profiles.json`; Legend mode has no assists; perception delay + vision cone | Phase 4 |
| R11 | No GPU in CI → rendering regressions slip | Med | Med | CPU rasteriser backend renders the real scene in CI (golden PNG tests); GPU path tested on device runners | every commit |
| R12 | No local JDK in this environment → Java tools untested locally | Med | Low | `tools-java` compiles & tests in CI (Temurin 17); local runs reported as *pending CI*, never as passed (D-009) | every push |
| R13 | UE5 later adoption creates a rewrite | Low | Med | engine keeps the brief's module boundaries (`HomtiCore`…`HomtiTools`) and a single C ABI so a UE5 adapter can wrap it (see `docs/TECH.md`) | if UE5 is adopted |
| R14 | Determinism broken by FP differences across platforms | Med | High | fixed 60 Hz, single-precision sim with guarded math, no `fast-math`, per-platform replay hash stored separately, tests compare within-platform | Phase 1 |
| R15 | Arabic shaping/RTL bugs | Med | Med | dedicated RTL layout test, real Arabic font with shaping, logical anchors only, device QA in Arabic | Phase 7 |
