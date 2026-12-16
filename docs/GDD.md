# HOMTI FOOT — Game Design Document

> Phase 0 working GDD. This document adapts the practical design-document sections and design-resource organization found in `dbasilioesp/game-design-documents`; that repository is a curated resource index, not a fill-in GDD template. Scope is phased: Phase 1 is the playable foundation, not a claim that later features already exist.

## 1. High concept

**Homti Foot** is a touch-first arcade street-football game about quick matches between two stones in an Algerian neighborhood. It aims to make an ordinary evening street feel warm, lived-in, funny and familiar: patched asphalt, laundry, balconies, orange lamps, a passing car and the call to come home.

- **Genre:** Arcade sports / neighborhood football.
- **Audience:** Mobile players, football fans and people who recognize the el-houma feeling.
- **Platforms:** iPhone Safari first, then other mobile browsers and desktop.
- **Session:** 3–5 minutes per match; rematch should be immediate.
- **Business model:** No pay-to-win and no forced ads; cosmetic progression only.

## 2. Player promise and pillars

1. **One thumb, instant response.** Move with a floating stick, play actions with large reachable buttons.
2. **The street is part of play.** Walls and parked cars enable ricochets; stones make goals; street events pause play naturally.
3. **Algerian warmth, not generic stadium football.** Use lived-in architecture, sunset color, Darija flavor and small neighborly interruptions.
4. **Small and sturdy.** Fixed-step simulation, limited draw calls, graceful quality scaling and offline-friendly packaging.

## 3. Core loop

Choose a short match → pick a street and house rules → play to a small target → celebrate and see a compact result/reward → rematch or unlock a cosmetic. Career and collection systems are later-phase goals and must remain optional.

## 4. Match design

- **Teams:** 2v2 to 5v5, with 3v3 as the balanced default.
- **Match limits:** First to 3/5/7 or short timed match.
- **Rules:** no offside; optional one-touch, rush keeper, no keeper, next goal wins and winner stays. Boundaries are walls/obstacles rather than touchlines.
- **Goal:** a virtual goal plane between two visible stones, configurable width and height.
- **Movement:** acceleration and stamina, no instant stopping. Ball possession is proximity- and pressure-based; loose ball remains physical.
- **AI:** utility scores/cheap steering, 10 Hz tactical decisions; reaction delay and mistakes vary by difficulty.
- **Match flow:** pre-match setup, kick-off, live play, goal/brief interruption, reset and result. Every state has a watchdog timeout.

## 5. Controls

- Floating left-side joystick (45% screen touch zone), 8% dead zone, easing, 70 px nominal radius, touch-safe pointer capture.
- Large right-side buttons: pass, charged shoot, sprint, skill, tackle/switch; contextual aerial action later.
- Buffer action taps (target 150 ms); avoid browser gestures during active play; two-finger tap pauses.
- Keyboard and gamepad support for development. Left-handed layout, opacity and size are settings goals.
- Touch latency target ≤80 ms; haptics optional and capability-gated.

## 6. World and content

Five data-defined streets are planned: Cité des Blocs (hero dusk street), Ruelle de la Casbah, Quartier aux toits rouges, Place de la Cité and Rue du Village. Hero geometry starts around 28 × 11 m. Lightweight meshes, instancing, baked/fake lighting and LODs take precedence over costly realism. The first foundation scene establishes the controls and rendering shell; detailed hero-scene composition belongs to Phase 2.

## 7. Art direction

A warm sunset-to-dusk palette: blue-violet upper sky, red-orange horizon, dusty asphalt, faded cream concrete, red-brown lower wall band, yellow-green leaves and amber lamps. Compose a long apartment block on one side and parked vehicles on the other. Use procedural geometry and generated surfaces until licensed assets are verified. Keep faces and marks readable on small screens; use emissive windows, lamp billboards and blob/contact shadows on Low.

## 8. Audio direction

WebAudio event layers: soft/hard ball contacts, surface-dependent bounce, footfalls, distant traffic, pigeon/leaf ambience, balcony calls and short Darija shouts. Unlock/resume audio on first user gesture. Audio assets must be self-authored or individually license-verified; placeholders are synthesized rather than sourced without provenance.

## 9. UI and accessibility

Readable mobile HUD with safe areas: score/timer top center, pause at top-left, player marker and stamina, action buttons below/right. Use chalk-like cards and tactile color-coded controls (green pass, red shoot, yellow sprint, blue skill). Menus support Arabic RTL, French and English; large text, reduced motion, color-blind markers, haptics and simplified-control settings are planned. Avoid copying reference screenshots or proprietary art.

## 10. Progression and ethics

Local-first versioned save; cosmetics, achievements and earned street currency only. Daily challenges are optional and do not expire in a manipulative way. No account or personal data required. User-entered neighborhood names should be filtered locally before display.

## 11. Technical targets

- Weak-device target: stable 30 FPS Low; 60 FPS mid-tier; scale resolution before expensive effects.
- Fixed 60 Hz simulation, bounded catch-up, no unbounded allocations in simulation.
- First interactive shell under 3 s, total downloaded initial experience under 60 MB (target far below this during foundation).
- PWA offline shell; low-tier textures ≤1024 px and no realtime shadows.
- Test deterministic math, clamping, touch mapping, state transitions, quality settings and offline shell.

## 12. Scope and phase gates

| Phase | Deliverable | Gate |
|---|---|---|
| 0 | research, GDD, technical plan, source/asset inventory, task board | sources reviewed; risks and scope are explicit |
| 1 | browser game shell, fixed-step core, touch/keyboard input, quality tiers, debug HUD, PWA | playable on Safari-capable WebGL2 browser; build/test passes |
| 2 | Cité des Blocs hero street | recognizable dusk composition; Low-tier performance checked |
| 3 | ball/player control and stones-goal physics | deterministic physics tests and scripted scoring |
| 4 | match flow, teams and AI | complete short match and result |
| 5 | animation, camera and replay feel | no state deadlocks; camera/goal response |
| 6 | audio and street events | iOS audio unlock and event checks |
| 7 | maps, modes, meta and localization | maps/modes load; RTL reviewed |
| 8 | profiling, offline and soak QA | recorded device/profile evidence; zero critical bugs |
| 9 | polish and deployment | install/deploy guide and release QA |

## 13. Risks and mitigations

See [`RISK_REGISTER.md`](RISK_REGISTER.md). Highest risks: Emscripten toolchain is not present in the current environment; existing repository is a Next.js product rather than a game repo; requested content is far larger than a single iteration; model exactness/licensing; iPhone browser memory and thermal constraints. We will preserve existing code, add an isolated game package, use a JS-compatible development fallback, and mark real-device requirements as unverified until tested on devices.

## 14. Reference reading

The source-to-design/code mapping is recorded in [`SOURCES.md`](SOURCES.md). The design-document repository offers a curated reading list rather than a literal GDD template; this document uses a practical high-concept / pillars / loop / systems / content / technical plan outline instead of pretending otherwise.
