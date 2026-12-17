# SOURCES.md — Mandatory & supplementary sources

Project: **HOMTI FOOT** — Algerian street football (native C++/Java).
Phase 0 research. Every entry records **what was taken**, **from which file**, and
**how it is used in this repository**. Licenses are respected; nothing is copied
that its license does not allow.

Research clones used for this audit live outside the repo (they are not
vendored): `/home/user/research/{open-soccer,OpenPitchbox,game-design-documents,godot-demo-projects}`.

---

## 1. `modelence/open-soccer` — ball physics, player/AI structure, match flow

- **Repo:** https://github.com/modelence/open-soccer
- **License:** MIT — Copyright (c) 2026 Modelence, Inc. (`open-soccer/LICENSE`)
- **What it is:** Arcade 11v11 football that runs on HTML5 canvas with a
  pseudo-3D broadcast camera. ~5,100 lines of gameplay TypeScript in
  `src/client/game/`, the interesting parts being `constants.ts`,
  `engine.ts` (3,518 lines), `ratings.ts`, `projection.ts`, `render.ts`.

### What we took, and where it went

| Source file | What we took | Where it is used here |
|---|---|---|
| `src/client/game/constants.ts` | The **single-scale world configuration** idea: one `PX_PER_M` derives field, goals, ball and player sizes so proportions never drift. Also the tuned tunables: arcade gravity `18 m/s²`, rolling decay `BALL_DECAY = 1.5 /s`, `CHARGE_FULL = 0.5 s`, `KICK_BUFFER = 0.5 s` input buffer, `ACCEL = 5.5 /s` steering inertia, `DRIBBLE_MULT = 0.90`, `CONTROL_DIST = player_r + ball_r + reach`, `BALL_VIS_SCALE = 1.3` (physics true size, render size scaled for readability). | `homti-foot/data/balance.json` (all of these, as editable constants) and `src/core/world_scale.*` — one `kMetresPerUnit`-style scale derives every dimension. `BALL_VIS_SCALE` is implemented literally as a render-only radius multiplier. |
| `src/client/game/ratings.ts` | The **attribute → multiplier** pattern: `attrMul(rating, spread)` with a `BASELINE = 75` where 75 → 1.0; per-attribute `spread` constants; clamped derived values (`shotSpreadMul` clamp 0.45–1.7, `dribbleKeepMul` clamp 0.62–0.99, `duelRate` from the strength difference). Comment convention: every gameplay effect of skill funnels through these helpers so balance lives in one place. | `src/core/attributes.*` + `data/attributes.json`: the same "one place for balance" rule, the same baseline/spread/clamp shape, re-based to our 0–99 street attributes. |
| `src/client/game/engine.ts` | **System ordering and match-loop structure.** The file's section order is the pipeline: lifecycle → input → helpers → movement → update → kicking/passing → teammates AI → *off-ball intelligence (FIFA-style, both teams)* → CPU team AI → possession/ball → height integration → set pieces → render. Also: charge-on-hold + release-fire kicks, first-time kicks via a buffer, defender-chases-faster-than-dribbler speed hierarchy, `PRESS_SPEED > DRIBBLE speed`. | `src/gameplay/match_loop.*` system order, `src/ai/off_ball.*`, `src/ai/team_ai.*`, `src/character/kick.*` (charge curve, buffered first-time action), and `data/balance.json` speed hierarchy. |
| `src/client/game/projection.ts` | **Broadcast camera math**: depth-dependent scale (`S_FAR`/`S_NEAR`), zoom-crop + camera pan anchored on the ball, camera clamps so the goal mouth stays framed, `setCamera()` before `proj()`. | `src/render/camera.*` — "Street Broadcast" camera: same depth-scale + pan-clamp + anchor-on-ball idea, adapted from a flat pitch to a narrow street with occlusion raycasts. |
| `src/client/game/teams/formations.ts` + `teams/*` | Data-driven formation/roles tables and per-side ratings objects. | `data/ai_profiles.json` street shapes for 2v2–5v5 (Anchor / Wing / Playmaker / Striker / Keeper). |
| `src/client/game/render.ts` | Reference for a *readable* field presentation: ball rendered larger than physics, team colour cues, tele-cam framing. | Readability rules only (`BALL_VIS_SCALE`, controlled-player ring). We do not reuse the code (different renderer, and we must not copy their look). |

### What we deliberately did **not** take
- Their web/React/Modelence stack (forbidden by the native mandate).
- Their national-team kits/crests (licensing + we need unbranded street shirts).
- Their exact pitch (105×68 m regulation) — our pitch is a street, see
  `docs/GDD.md` §World.

---

## 2. `iampopovich/OpenPitchbox` — pitch/field logic and geometry

- **Repo:** https://github.com/iampopovich/OpenPitchbox
- **License:** MIT — Copyright (c) 2026 Alex Popov (iampopovich) and
  OpenPitchbox contributors (`OpenPitchbox/LICENSE`)
- **What it is:** Indoor six-a-side football rebuilt in Godot 4 (GDScript),
  8,043 lines in `src/`, with headless tests in `tests/` (705 lines) and a
  GitHub Actions build. Closest existing design to ours: **a small enclosed
  pitch where walls are part of play**.

### What we took, and where it went

| Source file | What we took | Where it is used here |
|---|---|---|
| `src/core/consts.gd` | The **tuning bible** layout: `TICK = 1/60`, arena half-extents, goal half-width/height/depth, post radius, ball radius/gravity/drag/roll-decel/rest coefficients/max speed, player radius/accel/base-speed, `CARRY_SPEED_MUL`, `CONTROL_DIST`, touch cooldown, steal rate, slide timings, kick min/max + charge time, keeper reach/dive, match-flow delays, player-state enum, action enum, phase enum, stat min/max. | Direct structural port to `data/balance.json` + `src/rules/match_state.*` (same phase enum idea: Kickoff → Play → Goal → Fulltime → SetPiece) and `src/core/stats.*` (stat01 normalisation). |
| `src/core/ball.gd` | **Anti-tunnel sub-stepping**: clamp to `BALL_MAX_SPEED`, then `n = ceil(speed*dt / MAX_STEP)` sub-steps of ≤ 0.1 m. Floor bounce with restitution + tangential damping `×0.96`, rolling deceleration, `spin += ground_speed*dt/r`. Arena collision with **"entered through the mouth" (`in_box`) bookkeeping** so a ball is only a goal if it came in through the goal mouth, plus net restitution 0.15. | `src/physics/ball.*` — the same sub-step rule (now with CCD for very fast balls), the same `in_box` idea adapted to **two stones with an imaginary goal line**, net-less "past the line" detection, restitution/damping table per surface. |
| `src/core/match_sim.gd` (1,516 lines) | The **whole match state machine** and its ordering: `setup → start_kickoff → tick → _play_tick`; `formation_spot`; **chase ordering** (`_compute_chase_order`, `_pick_presser`); **ball-path prediction** (`PATH_N = 40`, `PATH_DT = 0.05 s` → 2 s lookahead) with `intercept_time()` / `intercept_point()`; `_lane_open()` passing-lane openness; `_keep_ball_with_owner()`; `_acquire()` / `_steals()` / `_slides()` contest resolution; `DIFF` difficulty table; **keeper model**: read the shot once per touch with a Gaussian error scaled by keeper stat and shot speed, dive only if the gap can be closed in time, "one try per touch decided at first reach"; replay ring buffer `REPLAY_TICKS = 5 s × 60 + 120`. | `src/rules/match_state.*`, `src/ai/chase_order.*`, `src/ai/intercept.*` (same 2 s / 0.05 s ball path), `src/ai/pass_lane.*`, `src/character/contest.*`, `src/ai/keeper.*`, `src/replay/ring_buffer.*`. Our street version drops fouls/cards (house rules: "no referee, disputes are funny mini-events") but keeps the phase watchdog. |
| `src/game/touch_controls.gd` | Touch layout engineering: floating stick hit-testing, `_safe_right()` safe-area inset, per-button radius, small-screen button set, opacity/size tuning. | `src/ui/touch_layout.*` (floating joystick + right-hand button cluster, safe-area insets, size/opacity sliders). |
| `src/game/input_router.gd`, `src/game/camera_rig.gd` | Action-remap routing; camera rig with damping and occlusion-free framing for a small arena. | `src/input/actions.*`, `src/render/camera.*`. |
| `tests/test_match.gd` (514 lines) | **Headless match testing as the QA backbone**: run whole matches without rendering, assert phase transitions, goals, no stuck states, stat sanity. | `tests/unit/test_match_sim.*` — same philosophy: the simulation must be provable without a renderer, which is exactly what makes CI on a phone-less runner possible. |
| `assets/third_party/quaternius/LICENSE-CC0.txt` | Independent confirmation that **Quaternius packs are CC0** and that UAL1/UAL2 retargetable humanoid animation GLBs are usable for a football game. | `docs/ASSETS.md` (character + animation sourcing). |
| `README.md` | Honest performance reporting style (real device, real fps, real start-up seconds). | The report format required by `docs/TESTPLAN.md` and `docs/PERF.md`. |

### What we deliberately did **not** take
- Their code verbatim (MIT allows it, but our engine, language and target differ;
  we port *designs and constants*, then re-tune for street football).
- Their indoor boards/nets — our goals are two stones (see GDD).

---

## 3. `dbasilioesp/game-design-documents` — GDD template

- **Repo:** https://github.com/dbasilioesp/game-design-documents
- **License:** no `LICENSE` file present in the repository (checked:
  the repo contains only `README.md` besides `.git`). Therefore **no text and no
  structure was copied**; we only followed the *links it curates*, which are
  third-party articles on how to write a GDD.
- **Reality check (documented, not silently ignored):** the repository is a
  curated **link list**, not a template repository — it contains no `.md` GDD
  skeleton. The brief asked us to "copy its GDD template"; that file does not
  exist there.
- **What we took instead (ideas only, per its own curated reading list):**
  - *"Writing a GDD your team can actually use"* (Gamasutra) → `docs/GDD.md` is
    organised as **audience-first short sections with checklists**, not a novel.
  - *Game Programming Patterns* (Nystrom) → state machine / double-buffer /
    update-method patterns cited in `docs/TECH.md` §Architecture and implemented
    in `src/rules/match_state.*`.
  - *8 Kinds of Fun* → `docs/GDD.md` §Vision & hooks (Challenge, Expression,
    Fantasy, Fellowship, Narrative, Sensation, Submission, Discovery).
  - *Steering Behaviors (Arrive/Flee)* and *Game Feel: Speed, Gravity, Friction*
    → `src/ai/steering.*` and the feel section of `data/balance.json`.
  - *jsfxr / as3sfxr* → `tools/texgen`-style procedural audio noted in
    `docs/ASSETS.md` as the fallback for procedurally generated SFX.
  - Its asset links (**Kenney, Open Game Art, Yobi3D**) → additional sourcing
    candidates in `docs/ASSETS.md`.

---

## 4. `godotengine/godot-demo-projects` — input, character, physics, UI patterns

- **Repo:** https://github.com/godotengine/godot-demo-projects
- **License:** MIT — `LICENSE.md` ("Copyright (c) 2014-present Godot Engine
  contributors"). Patterns are re-implemented in C++; no Godot code is shipped.

### What we took, and where it went

| Source demo | What we took | Where it is used here |
|---|---|---|
| `3d/physics_interpolation/` | **Fixed simulation + interpolated rendering**: a fixed-tick physics world sampled at render time with interpolated transforms (their `bullet.gd` / `player.gd` pattern). | `src/core/fixed_step.*` (`accumulator`, alpha interpolation, spiral-of-death clamp) + `state/interpolate.*`. |
| `3d/kinematic_character/` | Ground-stick character controller: snap-to-floor, slope handling, separating overlapping bodies. | `src/character/locomotion.*` (capsule player, ground snap, soft capsule separation). |
| `mobile/multitouch_view/` + `touch_helper.gd` | **Per-finger-id tracking** (down/move/up keyed by index), which is what a floating joystick + button cluster actually needs. | `src/input/touch.*` (`FingerId`, per-finger state, joystick capture/release). |
| `gui/input_mapping/` | Rebindable actions with **persistence** (`ActionRemapButton` + `KeyPersistence`). | `src/input/actions.*` + `data/controls.json` (remap + save). |
| `gui/ui_mirroring/` and `gui/bidi_and_font_features/` | RTL mirroring of `Control` layouts and bidi text handling for Arabic. | `src/ui/layout.*` (`setRtl()` mirrors logical anchors), `docs/GDD.md` §Localization. |
| `gui/accessibility/` | Accessibility-first UI controls (text scaling, contrast helpers). | `src/ui/a11y.*` (large text, colour-blind markers, reduced motion). |
| `3d/ik/` (FABRIK + look-at) | Two-bone/FABRIK IK and look-at solvers. | `src/animation/ik.*` — foot IK on uneven asphalt, head/ball look-at. |
| `2d/finite_state_machine/` | Clean state-machine node pattern with per-state enter/exit and debug display. | `src/rules/match_state.*` (enter/exit + watchdog) and `src/character/state.*`. |
| `misc/pause/` | Pausing that respects which nodes keep processing. | `src/rules/pause.*` (simulation paused, UI/audio keep running). |
| `misc/joypads/` | Gamepad discovery/remapping conventions. | `src/input/gamepad.*`. |
| `3d/graphics_settings/`, `3d/tonemap_color_correction/`, `3d/sky_shaders/`, `3d/variable_rate_shading/` | Quality-tier switching, ACES-style tonemapping, procedural sky, tier-based shading cost. | `src/render/quality.*` (Low/Medium/High + governor), `src/render/tonemap.*`, `src/render/sky.*`. |
| `3d/ragdoll_physics/` | Lightweight ragdoll setup for hard falls. | `src/character/fall.*` (ragdoll-lite upper body only, per GDD §Physics). |
| `gui/multiple_resolutions/`, `gui/translation/` | Resolution scaling and translation-file wiring. | dynamic resolution governor; `data/strings/*.json`. |

---

## 5. `quaternius.com` — CC0 3D models

- **Site:** https://quaternius.com/ (browsed in Phase 0)
- **License:** CC0 (per-pack; confirmed by the `LICENSE-CC0.txt` shipped inside
  OpenPitchbox's vendored Quaternius assets, and stated on each pack page).
- **What we took:** a shortlist (see `docs/ASSETS.md` for full URLs + license
  notes). Headline picks:

| Pack | URL | Why |
|---|---|---|
| Universal Base Characters | https://quaternius.com/packs/universalbasecharacters.html | Rigged, retargetable base bodies → our 10 street archetypes. |
| Universal Animation Library 2 | https://quaternius.com/packs/universalanimationlibrary2.html | Retargetable humanoid locomotion set → idle/walk/jog/sprint/dribble base. |
| Ultimate Animated Character Pack | https://quaternius.com/packs/ultimatedanimatedcharacter.html | Extra animated characters for the crowd of kids. |
| Ultimate Textured Buildings | https://quaternius.com/packs/ultimatetexturedbuildings.html | Building shells to kitbash the concrete block / brick houses. |
| Downtown City MegaKit | https://quaternius.com/packs/downtowncitymegakit.jpg → `downtowncitymegakit.html` | Modular city props (bins, lamps, signs, road pieces). |
| Stylized Nature MegaKit / Stylized Tree Pack | https://quaternius.com/packs/stylizednaturemegakit.html, `stylizedtree.html` | Trees, bushes, weeds for the street ends. |
| Ultimate Modular Men / Women | https://quaternius.com/packs/ultimatemodularmen.html | Modular outfits (shirts/shorts) for the character creator. |
| Animated Animal Pack | https://quaternius.com/packs/ultimateanimatedanimals.html | Cat, pigeons, stray dog ambient life. |

Note: OpenPitchbox already vendors `UAL1_Standard.glb` / `UAL2_Standard.glb`
under CC0 — we will use the same packs directly from Quaternius and log them in
`docs/ASSETS.md` with download URL + date.

---

## 6. `gameuidatabase.com` — UI/UX references

- **Site:** https://www.gameuidatabase.com/ (browsed in Phase 0; category
  taxonomy and filters read directly from the site)
- **License:** reference/inspiration only — **no assets are copied**. Screenshots
  on that site belong to their respective games; we study composition, not pixels.
- **What we took:** the site's own screen taxonomy used as a *checklist* so our
  UI cannot forget a screen, plus the 20 concrete reference categories recorded in
  `docs/UI_REFERENCES.md` (HUD info panels, clock/timer, minimap, scoring &
  combos, tutorials & hints, results screen, button layouts, settings options,
  daily/timed rewards, photo mode, …), filtered to **MOBILE** and to
  sports/gameplay HUD genres where the site offers those filters.

---

## Supplementary free sources (allowed by the brief)

| Source | License | Use |
|---|---|---|
| `github.com/catchorg/Catch2` v2.13.10 | MIT | Unit test framework, vendored as `third_party/catch2/catch.hpp`. |
| `github.com/nlohmann/json` v3.11.3 | MIT | JSON parsing for `data/*.json`, vendored as `third_party/nlohmann/json.hpp`. |
| `github.com/nothings/stb` (`stb_image_write.h`, `stb_truetype.h`) | MIT / public domain | PNG screenshot output and text rasterisation for the HUD/debug overlay, vendored in `third_party/stb/`. |
| Kenney (kenney.nl) / Open Game Art | CC0 / per-asset | Reserved for UI icons, fallback SFX and placeholder props — logged in `docs/ASSETS.md` before use. |
| Freesound (CC0 filter) | CC0 | Darija voice lines and ambience — logged per file in `docs/ASSETS.md`. |
| Poly Haven / ambientCG | CC0 / CC0-1.0 | PBR textures and HDRIs — logged per file in `docs/ASSETS.md`. |

---

## License compliance rules for this repo

1. Every file under `assets/` **must** have a row in `docs/ASSETS.md`
   (path, source URL, author, license, date retrieved). `tools-java`'s
   `AssetLicenseAuditor` fails the build if a file is missing a row.
2. Only **CC0** or **CC-BY** (with attribution rendered in the in-game Credits
   screen) assets are accepted; anything else needs written permission.
3. MIT/BSD/Apache third-party **code** stays in `third_party/` with its license
   file, and is listed in the in-game Credits screen.
4. No real brand logos, no real player likenesses, no copyrighted music.
