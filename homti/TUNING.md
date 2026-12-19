# HOMTI tuning, diagnostics and measurement protocol

This document describes the current prototype's authoritative simulation and the
evidence needed before changing its feel. It is not a claim of PES/FIFA parity or
physical-device acceptance.

## 1. Authority and deterministic order

- `Match.fixedUpdate(dt)` is the only gameplay authority. The normal step is
  `PHYSICS.fixedDt = 1 / 120` seconds (120 Hz).
- `Game.js` accumulates real frame time, runs at most
  `PHYSICS.maxStepsPerFrame = 10` steps, and drops excess accumulated time rather
  than allowing an unbounded spiral. `RenderInterpolator.js` only samples pooled
  previous/current transforms for display; it never writes match state.
- The fixed order is **decision → movement → shooting/tackle contact → possession
  → ball step**. There is one gait/possession evaluation per authoritative step.
  A committed kick sets a short `ball.ignoreTime` lockout so the same contact
  step cannot recapture and cancel it; normal reception resumes after the window.
- `FootballAI` makes team decisions every `AI.decisionInterval = 0.1` seconds
  (10 Hz), with `decisionJitterSkill = 0`. Steering persists between decisions.
- Rosters, attributes, formations, and utility choices use seeded integer hashes,
  not frame-by-frame dice. Audio texture may use presentation randomness; camera
  shake is a deterministic function of match time and is not part of match state.
- `hashMatch()` in `tests/stress-fixtures.js` covers the ball, players, AI clocks,
  score/statistics, restarts, and formation. Equal seeds and inputs must produce
  equal final hashes, step counts, and event counts.

## 2. Tuning map

Change one group at a time and rerun the protocol below. Distances are metres,
velocities m/s, angles radians, and time seconds.

| System | Important current settings | Meaning / guardrail |
| --- | --- | --- |
| Ball | `gravity 9.81`, `maxBallSpeed 32`, `fixedDt 1/120` | Size-5 ball, bounded impulse and fixed-step integration. |
| Air/spin | `airDensity 1.225`, `dragCoefficient 0.47`, `dragScale 0.55`, `magnusScale 0.0018`, `spinDamping 0.32`, `spinDrag 0.0012` | Quadratic drag, Magnus acceleration, spin decay and backspin drag. |
| Ground | `groundRestitution 0.56`, `lowSpeedRestitution 0.22`, `grassFriction 0.62`, `asphaltFriction 1.10`, `rollingResistance 0.32`, `moisture 0.18` | Turf/street response and low-speed settling. |
| Sleep/CCD | `sleepSpeed 0.035`, `sleepSpin 0.12`, `sleepTime 0.30`, `maxSubstepDistance 0.045` | Rest hysteresis and maximum native travel per environment substep. |
| Pitch | `halfWidth 25`, `halfLength 40` | A 50 × 80 m playing area; formations, markings, goals, AI shape, restarts, street dressing and cameras derive from these dimensions. |
| Close control | `controlRadius 1.12`, `innerControlRadius 0.26`, `releaseDistance 1.50`, `releaseSeconds 0.60`, `captureRadius 0.98` | Only the foot region receives the normal spring/cap; bounded active recovery and loss hysteresis are not a parent attachment or permanent magnet. |
| First touch | `firstTouchAbsorb 0.76`, `maxCaptureSpeed 13.5`, `captureHeight 0.90` | Deterministic absorption is clamped to 0.60–0.82; fast/high balls are not magnetically captured. Continuous foot-window reception complements gait-contact events. |
| Touch clock | `baseTouchInterval 0.30`, `minTouchInterval 0.22`, `maxTouchInterval 0.38`, `touchImpulse 0.72` | Impulses occur on anatomical gait-contact events, not every render frame. |
| Shooting | `contactReach 1.18`, `idealBootDistance 0.12`, `contactTime 0.12`, `shotSpeedMin 10`, `shotSpeedMax 25` | A shot commits only in its boot-contact window; power is charge/contact/skill dependent and capped by ball physics. |
| AI | `decisionInterval 0.1`, `maxPressers 2`, `shotRange 26`, `tackleGrace 0.55`, `shotWeight 1.0`, `passWeight 0.92`, `dribbleWeight 0.82` | Deterministic utility choices and bounded pressing. Pass-option score contributes to pass utility; low shots occupy a valid sub-band of shot range. Reception grace applies only to the explicitly controlled human carrier. |
| Goalkeeper | `reactionMin 0.15`, `reactionMax 0.35`, `armLength 0.58`, `diveSpeed 7.2`, `maxPredictiveDiveBonus 1.25` | Predicted reachability and anatomical arm/glove contact; one save attempt is latched per threat. |
| Camera | `closeDistance 7.8`, `closeHeight 4.35`, `cameraZoom 0.78–1.55` | Stable playable distance through countdown/restarts; zoom changes distance/height without random switching or FOV punches. |
| Rendering | `QUALITY.low/medium/high`, `resolutionScale`, `animationStride`, `ballVisualScale 1.18` | Presentation quality only. The football's rendered diameter is 0.2596 m while physics stays at 0.22 m. Do not change the 120 Hz authority or physics boundary to improve FPS/readability. |

The source of truth for values is `src/config.js`; the table is a guide, not a
second configuration file.

## 3. Native physics, fallback and CCD semantics

`native/ball_physics.cpp` is original C++17 and is compiled by
`scripts/build-homti-native.mjs` into the locally embedded
`native/homti-physics.wasm`. `native/build-info.json` records the source and Wasm
SHA-256 hashes. The JS ABI currently uses 16 state doubles, 28 configuration
doubles, an 8-double event stride, and at most 16 events per native call.

- **Native environment CCD:** the C++ step divides travel into bounded substeps
  and sweeps turf, goal frames, nets, and goal-line crossings.
- **Player capsules:** `BallPhysics.js` sweeps the ball segment against leg/body
  capsules in a JavaScript adapter around native substeps. This is intentionally
  reported separately from native environment CCD.
- `diagnostics().continuousCollision` is an aggregate: it is true only when
  native environment CCD and player-capsule CCD are both active. The individual
  `nativeEnvironmentCCD`, `playerCapsuleCCD`, and `playerCapsuleBackend` fields
  are the authoritative breakdown. The explicitly requested JavaScript
  compatibility fallback has player sweeping but not native environment CCD, so
  its aggregate is false; it is never silently presented as Wasm.
- Native and compatibility **prediction** use the same numerical drag/spin/
  gravity/ground sequence. `ball-physics.test.js` compares trajectories and goal
  intersections within `1e-8`, and checks that prediction does not mutate live
  state. The older live fallback integrator remains a labelled compatibility
  path, not a bit-for-bit replacement for the authoritative C++ match physics.

Run `npm run homti:native` after changing C++ or the native ABI. Rebuild the web
and Android mirrors afterwards with `npm run homti:build`.

## 4. Live debug view

Toggle with **F3**, **Backquote**, or the HUD debug button. The pooled overlay
shows:

- inner/outer control circles and player zones;
- the selected/owning player, possession state, and anatomical foot–ball distance;
- passing-lane lines and steering anchors;
- the predicted ball path using the same predictor as the goalkeeper;
- both goalkeepers' predicted goal intersection and reachability readouts.

`window.__HOMTI_DIAGNOSTICS__()` exposes physics backend/CCD fields, fixed-step
and AI counters, interpolation alpha/accumulator/dropped-step state, and debug
vertex/keeper diagnostics. Canvas label text is refreshed at 10 Hz; geometry is
updated from the current authoritative state. Debug rendering is not a second
physics world.

## 5. Repeatable measurement protocol

From the repository root:

```sh
npm run homti:native
npm run homti:test
npm run homti:stress -- --out homti/test-results/stress.json
npm run homti:build
npm run homti:smoke
npm run homti:offline
npm run homti:verify-assets
# On a configured Java 17 / Android SDK 36 machine:
npm run homti:android
```

The default stress command writes JSON and fails on any failed fixture, non-finite
match, incomplete match, or unequal replay. It includes:

1. A both-team manual-control matrix drives 180 real fixed-update/contact steps per pass and rejects every `controlledId` transition not caused by an explicit direct/cycle request. It checks one committed pass, fixed-order cycling and direct selection of all five players for both teams. This complements, but does not replace, real Chromium touch testing or a physical-phone playtest.
2. Three bounded 7,200-step (60-second) isolated control runs: straight lane,
   curve, and sharp square waypoints. The gate is horizontal **player–ball**
   distance `<= 1.5 m`, zero escapes, and zero possession losses. Anatomical
   **foot–ball** distance is reported separately; it includes the boot offset and
   is not silently substituted for the player–ball metric. Opponents/AI are
   disabled only in this isolated fixture.
3. 100 deterministic reception scenarios, checking contact gating, absorption,
   both feet, and no duplicate reception.
4. 100 deterministic shooting scenarios, checking boot-contact commit, finite
   bounded impulses, both feet, and exactly one shot statistic.
5. 100 deterministic goalkeeper scenarios, checking anatomical reach, catch/parry
   coverage, and once-per-threat save latching.
6. Eight full-match runs across `5v5`, `4-3-3`, `4-4-2`, and `3-5-2`, plus a
   repeated-seed replay pair. The default match duration is 0.5 simulated
   minutes; the replay pair uses at most 0.25 minutes.

For a quick CLI smoke run, for example:

```sh
npm run homti:stress -- --matches 2 --minutes 0.1 --out homti/test-results/stress-smoke.json
```

Reports and screenshots are under ignored `homti/test-results/`; do not commit
large generated reports or device datasets. The workflow runs the same default
stress gate before building the APK.

## 6. Evidence boundaries

- Isolated reception/shot/save/control fixtures are positive, opponents-disabled
  scenarios. They do not prove open-play acceptance or cover every possible
  tackle/turn.
- Full-match matrices establish finite, deterministic, two-way simulation over
  the tested seeds; they do not establish real-football or PES/FIFA parity.
- Browser smoke uses Chromium/SwiftShader and includes a forced goal to exercise
  the celebration UI. It is not a physical-device FPS, battery, touch-latency, or
  acceptance measurement.
- A successful Wasm compile, native diagnostic, or offline reload is not proof of
  gameplay correctness. Keep the native/fallback and CCD distinctions visible in
  reports and release notes.
