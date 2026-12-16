# HOMTI FOOT — Test Plan & Verification Checklist (`docs/TESTPLAN.md`)

## 1. Automated Verification Suite (`npm test`)

Runs deterministically in Node.js (zero flaky network/GPU dependencies):

1. **Physics Sanity (`tests/physics.test.ts`):**
   - Ball launched at `MAX_SPEED` (36 m/s) across 1,000 ticks never produces `NaN`/`Infinity`.
   - Ball never escapes street containment bounds (`|x| <= pitchHalfX + goalDepth + margin`, `|z| <= streetHalfZ + margin`, `y >= BALL_R`).
   - High-speed shots aimed directly at stone goalposts or thin end-walls never tunnel through (`CCD` check).
   - Ball crossing the outside of a stone goal never registers as a goal (`in_box` entry validation).
   - Ball crossing inside the goal mouth at ground and aerial height registers exactly one goal on the correct side.
   - Magnus spin curves ball laterally in the expected direction relative to spin sign.
   - Puddle surface slows ball significantly faster than asphalt.
   - Parked car AABB collision reflects ball cleanly with proper restitution.

2. **AI & Match Sim Stability (`tests/ai.test.ts`):**
   - Full headless 3-minute **2v2**, **3v3**, **4v4**, and **5v5** matches complete cleanly (`phase === 'ended'`, zero exceptions, zero `NaN` player positions).
   - All house rules (`classic`, `oneTouch`, `rushKeeper`, `noKeeper`, `goldenGoal`) function and enforce scoring rules correctly.
   - AI players never freeze outside bounds or cluster at identical coordinates.
   - Goalkeeper saves moderate centered shots and can be beaten by corner curled shots.
   - Traffic event spawns, pauses/resumes play cleanly, and returns ball/players to valid states.
   - Replay buffer records deterministic frames and replays without corrupting live simulation state.

3. **Storage, Economy & Progression (`tests/storage.test.ts`):**
   - Profile save/load round-trips cleanly with schema validation and corrupt-JSON recovery fallback.
   - Daily rewards respect streak increment and reject double-claim on the same day.
   - Shop purchase deducts coins once, unlocks cosmetic, refuses insufficient funds.
   - Coupe de la Houma tournament bracket advances winners correctly through final trophy & unlocks next map.

4. **Input Mapping & Localization (`tests/input_i18n.test.ts`):**
   - Virtual joystick dead-zone, radial clamp, and acceleration curve behave monotonically.
   - Input buffering expires cleanly after `0.40s` and fires first-time actions when possession begins.
   - All 3 locales (`en`, `fr`, `ar`) contain identical translation key sets (zero missing keys!) and Arabic flags `dir: 'rtl'`.

5. **Performance Smoke Test (`tests/perf.test.ts`):**
   - 10,000 fixed simulation ticks of a 5v5 match execute in well under `2,500 ms` on CPU (leaving massive frame headroom even on weak mobile CPUs!).

## 2. Phase Gate Manual & Visual QA Checklist

- [ ] **Typecheck:** `npm run typecheck` passes with 0 errors.
- [ ] **Production Build:** `npm run build` succeeds cleanly with 0 warnings/errors affecting runtime.
- [ ] **Automated Tests:** `npm test` passes 100%.
- [ ] **HTTP / Live Preview Smoke Check:** Served preview responds `200 OK` with zero missing JS/CSS/manifest assets.
- [ ] **Visual / Console Inspection:** Playable canvas loads with Cité des blocs dusk palette, HLM balconies, laundry, lit windows, lamps, parked cars, Fiat 500, yellow/white curb, stone goals, players, ball, crisp HUD, zero uncaught errors.
- [ ] **Touch & Desktop Controls:** Joystick/WASD moves player, Pass/Shoot charge/Sprint/Skill/Tackle/Switch all respond cleanly.
- [ ] **RTL Arabic Switch:** Switching to Arabic mirrors layout (`dir="rtl"`) cleanly without overlapping HUD buttons.
- [ ] **All 5 Maps Load & Dispose Cleanly:** Switching between Cité des blocs, Casbah, Toits rouges, Place de la cité, and Rue de village keeps memory stable and renders unique geometry/lighting.
- [ ] **PWA Check:** `manifest.webmanifest` valid, `sw.js` valid syntax & caches built bundle.
