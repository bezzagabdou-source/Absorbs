# HOMTI FOOT — Mandatory Sources & Attribution (`docs/SOURCES.md`)

Every mandatory source listed in the specification was opened, read, studied, and adapted. Licenses are respected across all code and documentation.

---

## 1. `modelence/open-soccer`
- **URL:** https://github.com/modelence/open-soccer
- **License:** MIT License (`Copyright (c) 2026 Modelence, Inc.`)
- **Files Inspected:**
  - `README.md` — architecture overview, control scheme (charge shot/pass, jockey, switch, practice mode)
  - `LICENSE` — MIT license terms verified
  - `src/client/game/constants.ts` — real-world pitch/goal/ball scale derived from single metre factor (`PLAYER_R = 0.52m`, `BALL_R = 0.11m`), broadcast framing
  - `src/client/game/math.ts` — stateless pure geometry helpers (`len`, `dist`, `clamp`, `shade`, `distToSegment`)
  - `src/client/game/ratings.ts` — FIFA-style attribute multiplier formulas (`paceMul`, `paceAccelMul`, `shotPowerMul`, `shotSpreadMul`, `passPowerMul`, `passSpreadMul`, `dribbleKeepMul`, `dribbleTurnMul`, `tackleReachMul`, `duelRate` centered around baseline rating)
  - `src/client/game/projection.ts` — broadcast tele-camera zoom/anchor clamping logic
  - `src/client/game/engine.ts` — decoupled engine architecture keeping simulation outside React/UI hot loop, input buffering, charge mechanic
  - `src/client/game/teams/algeria.ts` — Algerian kit color palette reference (`#0a7a3b` emerald green, `#ffffff` white) and player role distribution
- **How Used in HOMTI FOOT:**
  - Ported `ratings.ts` formulas into `src/core/ratings.ts` (adapted from 0–99 FIFA scale to Homti Foot's 1–20 street rating and 1–99 display mapping).
  - Ported pure math helpers (`distToSegment`, `clamp`, `shade`) into `src/core/math.ts`.
  - Adapted decoupled headless engine loop (`GameEngine` completely independent of DOM/UI state updates, pushing throttled HUD snapshots).
  - Adapted charge-on-hold shot/pass mechanic and Algerian green/white kit palette inspiration (using unbranded street team names and kits).

---

## 2. `iampopovich/OpenPitchbox`
- **URL:** https://github.com/iampopovich/OpenPitchbox
- **License:** MIT License (`Copyright (c) 2026 Alex Popov (iampopovich) and OpenPitchbox contributors`)
- **Files Inspected:**
  - `README.md` — 6v6 walled arena design, Android Redmi Note 9 performance observations (~35 fps with Low profile), career structure, touch control ergonomics
  - `LICENSE` — MIT license terms verified
  - `src/core/consts.gd` — tuning constants (`TICK = 1/60`, `BALL_MAX_SPEED`, `GRAVITY`, `BALL_AIR_DRAG`, `BALL_ROLL_DECEL`, `BALL_FLOOR_REST`, `BALL_WALL_REST`, `CARRY_SPEED_MUL`, `SLIDE_SPEED`, `BUFFER_TIME = 0.42s`, `STEAL_RATE`)
  - `src/core/ball.gd` — sub-stepped CCD ball physics (`MAX_STEP = 0.1m`), anti-tunneling wall/post/goal-mouth containment logic (`in_box` entry check so balls bouncing off the outside never register as goals!)
  - `src/core/player.gd` — player state machine, buffered first-time actions, kick wind-up timer, keeper shot-reading error (`gk_read_touch` / `gk_read_err`)
  - `src/core/team_ai.gd` — role-based shape (`presser`, `cover`, `attack_spot`, `defend_spot`, teammate `SPACING` repulsion so teams never bunch up, first-time shot check, aerial chance)
  - `src/game/camera_rig.gd` — 4 camera modes (Broadcast, Low/Sideline, End-to-end, Overhead) with exponential smoothing & camera shake
  - `src/game/touch_controls.gd` — thumb-arc button offsets in button radii, floating multi-touch stick finger tracking, safe-area inset handling, scale/opacity settings
  - `tools/gen_sfx.py` — deterministic procedural sound synthesis patterns (`thump`, `click`, `lowpass`, `highpass`, `env_exp`, `tone` with vibrato)
  - `assets/third_party/quaternius/LICENSE-CC0.txt` & `README.md` — confirmed CC0 1.0 status of Quaternius Universal Base Characters & UAL1/UAL2
- **How Used in HOMTI FOOT:**
  - Ported sub-stepped CCD ball integration (`MAX_STEP = 0.08m`) and `in_box` goal-mouth validation into `src/physics/BallPhysics.ts`, extended with Magnus spin effect, surface-type friction/bounce tables, puddle splash, curb bevels, parked cars, and stone goalpost cylinders.
  - Ported `TeamAI` presser/cover/spacing repulsion and GK shot-read error logic into `src/ai/TeamAI.ts` and `src/ai/GoalkeeperAI.ts`.
  - Ported 4-camera preset math and smooth exponential damping into `src/render/CameraRig.ts`, extended with street wall collision raycast/clamping.
  - Ported touch button thumb-arc layout, multi-touch pointer ID tracking, and safe-area offsets into `src/ui/TouchControls.ts`.
  - Ported procedural SFX synthesis building blocks (`thump`, filtered noise burst clicks, resonant metallic post hits, exponential envelopes) into TypeScript WebAudio in `src/audio/SoundEngine.ts`.

---

## 3. `dbasilioesp/game-design-documents`
- **URL:** https://github.com/dbasilioesp/game-design-documents
- **License:** Curated public reference repository (external linked articles)
- **Resources Studied:**
  - `README.md` — Design Document section (*"Writing a GDD your team can actually use"* structure), Game Feel Tips (speed, gravity, friction), Steering Behaviors (seek/arrive/separation), Level Design readability, Audio jsfxr/synthesis notes.
- **How Used in HOMTI FOOT:**
  - Structured `docs/GDD.md` using the practical production GDD template (High Concept, Pillars, Core Loop, Modes, Rules, Worlds, Physics Spec, AI, Audio, UI/UX, Progression, Phased Scope).
  - Applied steering arrival damping (`min(dist * 2.5, maxSpeed)`) and separation repulsion in `src/ai/Steering.ts`.
  - Applied Game Feel principles (input buffering, hit-stop micro-pause on hard shots/goals, camera punch-in, dust puffs, screen shake decay).

---

## 4. `godotengine/godot-demo-projects`
- **URL:** https://github.com/godotengine/godot-demo-projects
- **License:** MIT License (`LICENSE.md`)
- **Demos Inspected:**
  - `3d/platformer/player/player.gd` — 3D character controller patterns (acceleration/deceleration curves, `SHARP_TURN_THRESHOLD`, air control factor, velocity smoothing, reset interpolation on teleport)
  - `3d/kinematic_character/README.md` — kinematic slide-along-wall collision response (`move_and_slide` equivalent)
  - `3d/physics_interpolation/README.md` — fixed-timestep interpolation concepts and teleport reset flag (`resetInterpolation()`) so kickoffs/resets never streak across the street
  - `gui/bidi_and_font_features/README.md` — BiDi / RTL Arabic layout considerations & font shaping
  - `mobile/multitouch_view` — multi-pointer isolation for simultaneous joystick + action buttons
- **How Used in HOMTI FOOT:**
  - Ported sharp-turn lean/momentum physics, accel/decel split, and kinematic wall slide response into `src/physics/PlayerPhysics.ts`.
  - Implemented explicit `prevPos -> currPos` interpolation with `snap()` reset on kickoff/teleport in `src/core/Interpolator.ts` and `src/entities/PlayerEntity.ts`.
  - Applied strict BiDi/RTL direction mirroring (`dir="rtl"`) and CSS logical properties (`inset-inline-*`, `margin-inline-*`) in `src/ui/` for Arabic/Darija alongside French and English.

---

## 5. `quaternius.com`
- **URL:** https://quaternius.com
- **License:** CC0 1.0 Universal (Public Domain Dedication)
- **Packs Inspected:**
  - **Universal Base Characters** (`https://quaternius.com/packs/universalbasecharacters.html`) — humanoid proportions, mix-and-match hairstyles, CC0 rig topology (~13k tris full source reference)
  - **Universal Animation Library 1 & 2** — bipedal humanoid animation clip taxonomy (idle, walk, jog, sprint, jump, slide, dive, wave)
  - **Downtown City MegaKit** (`https://quaternius.com/packs/downtowncitymegakit.html`) — modular building facade strategy, shared optimized texture atlases, fake interior window depth technique, vertex-color wear
- **How Used in HOMTI FOOT:**
  - **Important Mobile Budget Decision:** Raw Quaternius GLBs (`UAL1_Standard.glb` 7.6 MB, `UAL2_Standard.glb` 8.1 MB, 4K PNG character textures ~14 MB) would violate our mandatory **< 8s load on 4G** and **1.5–5k tri mobile budget** rules.
  - Therefore, HOMTI FOOT applies Quaternius's **modular kitbash & fake-interior window facade architecture**, **humanoid skeletal hierarchy & rig proportions**, **hairstyle variety**, and **shared procedural atlas strategy** to build ultra-lightweight, GPU-friendly procedural articulated characters (~1.0k Low / ~2.1k High tris) and modular Algerian buildings/vehicles that load instantaneously (< 1s!) with zero heavy external binaries.

---

## 6. `gameuidatabase.com`
- **URL:** https://www.gameuidatabase.com
- **License:** Reference study only (zero assets, screenshots, or images copied)
- **References Studied:**
  - Mobile & Sports HUD filters (`index.php?tag=10`), *Flick Kick Football Kickoff* (`gameData.php?id=1375`), *FIFA 20*, *Rocket League*, *Rematch* HUD organization, *Horizon Chase 2* (`gameData.php?id=1520`) landscape mobile button layouts
- **How Used in HOMTI FOOT:**
  - Informed scoreboard placement (compact top-center capsule clear of thumbs and notches), high-contrast timer/goal pill, translucent floating controls keeping >75% of the street viewport clear, charge-ring feedback around the Shoot button, quick context-sensitive action badges, bold diagonal goal celebration banner, and crisp single-screen results summary with instant rematch CTA.

---

## Additional Free/Internal References
- **WebGL2 / Three.js** (`three`, MIT License) — rendering, shaders, instancing, procedural CanvasTexture PBR maps
- **Procedural Audio & Textures:** 100% originally synthesized in code (no copyrighted recordings, no trademarked logos, no uncredited textures).
