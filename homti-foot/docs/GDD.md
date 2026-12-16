# HOMTI FOOT — Game Design Document (GDD)

*Structured following practical game design document conventions referenced in [`dbasilioesp/game-design-documents`](https://github.com/dbasilioesp/game-design-documents) (one-page pitch, core loop, mechanics, systems, art/audio pillars, UX flow, edge cases, and milestone scope).*

---

## 1. High Concept & Vision

- **Title:** HOMTI FOOT (حومتي فوت — *My Neighborhood Football*)
- **Genre:** Arcade-realistic 3D street football (2v2 / 3v3 / 4v4 / 5v5)
- **Platform:** Mobile Web (PWA, landscape-locked, touch-first), desktop Web (keyboard & gamepad)
- **Target Audience:** Algerian and North African football fans, diaspora, and casual arcade sports players globally
- **Tone:** Warm, nostalgic, witty, authentic, rough around the edges — *never corporate*
- **Core Fantasy:** Playing the late-afternoon *houma* match between concrete housing blocks as the sky turns fiery orange, using two stones as goalposts, bouncing one-twos off parked cars and walls, stopping the game when a neighbor's Fiat 500 honks through, and yelling *"GOOOOL!"* under the glowing sodium street lamps while someone's mom shouts down from the 4th-floor balcony.

### Design Pillars
1. **Unmistakably El-Houma:** Concrete blocks, laundry swaying on iron balconies, yellow-and-white curbs, wilaya license plates, sodium lamps flicking on at dusk, Darija banter.
2. **Heavy-Looking, Light-Running:** Sunset lighting, PBR asphalt cracks, glossy cars, and expressive players running at **30+ FPS on budget 4-year-old phones** and booting in **< 8 seconds on 4G**.
3. **Instant Thumbs, Deep Mastery:** Pick up in 60 seconds with virtual stick + 4 thumb-arc buttons; master curl shots, wall passes, step-overs, roulettes, nutmegs, and goalkeeper timing.
4. **One More Match:** 3-minute brisk matches, house rules, hilarious mid-match events (traffic pause, foul arguments), shareable replay clips, daily streaks, and the *Coupe de la Houma* across Algerian wilayas.

---

## 2. Core Gameplay Loop

1. **Pre-Match (5–10 s):** Pick mode (Quick Match, Coupe de la Houma, Career, Skills Challenge, Penalties), map, team size (2v2–5v5), house rules, and goal marker style (stones, bricks, sandals, backpacks).
2. **Kickoff:** Short street intro shot, optional chalk line, players line up behind halfway line.
3. **Play Loop:**
   - Move / sprint / jockey with floating left joystick.
   - **Possession:** Pass (short/through/wall pass), Shoot (hold to charge, curve/chip/knuckle/power), Skill (swipe or tap for body feint, step-over, drag-back, roulette, nutmeg).
   - **Defending:** Switch player, contain/shield, standing tackle, slide tackle (dust burst on asphalt).
   - **Street Events:** Moving vehicle crosses the lane every 40–90 s ("STOP! TOMOBILE!" pause moment or live ricochet); disputed hard fouls trigger a brief funny argument callout before play resumes; ball kicked far behind walls triggers a quick fetch vignette.
4. **Goal Moment:** Slow-motion punch-in, big street-art banner **"GOOOOL!"** with neighborhood crest, paper/dust confetti, balcony cheers, scorer card, multi-angle instant replay (skip-ready).
5. **Post-Match:** Match stats, XP / Reputation / *Dinar-Coins*, career story beat or tournament bracket advance, instant rematch or shareable goal clip.

---

## 3. Game Modes

| Mode | Summary | Win Condition |
|---|---|---|
| **Quick Match** | 2v2, 3v3, 4v4, or 5v5 on any unlocked street | First to 3/5/7 goals or 3/5 min timed (+ golden goal option) |
| **Coupe de la Houma** | Knockout tournament across 5 Algerian wilayas (16 Alger → 31 Oran → 25 Constantine → 06 Béjaïa → 11 Tamanrasset / Village) | Beat all rounds to lift the neighborhood trophy & unlock streets/cosmetics |
| **Career** | Your street kid rises from a dusty lane to neighborhood legend; upgrade stats (Pace, Shooting, Passing, Dribbling, Defending, Physical), short comic-style Darija story cards, rivals | Build reputation tier from *Gamin du coin* to *Légende d'El-Houma* |
| **Skills Challenge** | Solo drills: Nutmeg Run, Juggling Streak, Wall-Pass Combo, Target Shot (hanging tire / shutter frame) | Beat bronze/silver/gold score targets |
| **Penalty Shootout** | Alternating 5-round shootout between two stones with a kid goalkeeper diving on reaction | Most scored after 5 rounds (+ sudden death) |
| **Local / Online (Flags)** | Future-flagged feature toggles behind `featureFlags` (local keyboard split / WebRTC stub disabled cleanly until server configured) | Disabled in MVP UI with no broken buttons |

---

## 4. House Rules (Selectable)

- **Classic Street:** No offside, no referee, walls/cars keep ball in play, traffic pauses allowed.
- **1-Touch Only:** Goals only count if scored off a first-time volley/pass (HUD badge flashes valid/invalid!).
- **Rush Keeper (Goal Volant):** Keeper may roam upfield and sprint back.
- **No Keeper (Koula):** Tiny stone goals, pure precision & wall passes.
- **Next Goal Wins (Golden Goal):** Sudden death tense finish.
- **Winner Stays (3 vs 3 rotation feel):** Streak counter tracks consecutive wins for extra coin multiplier.
- **Disputed Fouls:** Hard tackles from behind occasionally trigger a funny *"Wach bik?!" / "Makach faute!"* mini-banner before play continues.

---

## 5. Worlds — 5 Algerian Streets

| # | Map | Mood & Time | Surface | Signature Landmarks & Props |
|---|---|---|---|---|
| 1 | **Cité des blocs** *(Hero)* | Sunset / Dusk transitioning to orange sodium lamps | Cracked patched asphalt, puddle gloss, manhole, speed bump | 6–7 floor concrete HLM block with continuous balconies, iron railings, laundry, warm lit windows, shop arcade with shutters, parked Dacia Sandero Stepway, grey hatchback, white Renault Master van, moving Fiat 500, overhead wires |
| 2 | **Ruelle de la Casbah** | Warm late afternoon | Cobblestone + worn limestone flags | White-blue Mediterranean walls, arched doorways, stairs behind the lane, bougainvillea, hanging carpets, brass lantern sconces |
| 3 | **Quartier à toits rouges** | Golden hour | Dusty concrete & asphalt patch | Unplastered red-brick houses, rebar rooftop columns, blue/black water tanks, satellite dishes, stray cat, pigeons |
| 4 | **Place de la cité** | Bright afternoon | Concrete pavers + grass edge | Open square with olive/ficus trees, benches, painted playground edge, fountain rim, parked Peugeot 403 & Renault 4 |
| 5 | **Rue de village** | Crisp dusk / orange hills | Packed dirt + gravel edges | Low adobe/plaster village houses, fig & olive trees, distant Atlas hills silhouette, flatbread cart, donkey/moped silhouette |

### Algerian Vehicle Fleet
- Dacia Sandero Stepway (dark metallic), white Renault Master van, Fiat 500 (dark moving hero traffic car), Renault 4, Renault Symbol, Dacia Logan, Peugeot 206, Peugeot 301, Peugeot 403 (classic), Hyundai i10 / Accent, Kia Picanto, Suzuki Maruti-style compact, small flatbed pickup truck.
- Procedural wilaya license plates (Alger `16`, Oran `31`, Constantine `25`, Béjaïa `06`, Tizi Ouzou `15`, Sétif `19`).

---

## 6. Physics & Mechanics Spec

- **Fixed Timestep:** 60 Hz (`TICK = 1 / 60s`), accumulator clamped to `0.1s` (prevents spiral of death), interpolated rendering (`alpha = accumulator / TICK`).
- **Continuous Collision Detection (CCD):** Ball sub-steps whenever `speed * dt > 0.08m`, eliminating tunneling through stone goalposts, walls, curbs, or cars.
- **Ball Properties:** Selectable variants:
  - *Classic Worn Leather* (balanced bounce, curl, medium roll drag)
  - *Plastic Street Ball (Koura Plastique)* (lighter, livelier bounce, wilder Magnus curve, drifts more in wind)
  - *Heavy Match Ball* (crisper passes, lower bounce, heavier shots)
- **Surfaces:** Asphalt (fast roll, crisp bounce), Dirt (higher roll drag, dust puff), Cobblestone (slight jitter deflect), Concrete (fast/hard), Grass patch (soft slow), Puddle (heavy drag + splash spray).
- **Magnus Effect:** Spin vector `omega` bends flight path (`F_magnus = k * omega x v`), decaying over flight and altered by surface contact.
- **Shot Types:** Ground pass, through ball (leads target's velocity vector), lofted cross/lob, placed finesse shot (side curl), power shot (charged high velocity), chip shot (high arc over keeper), knuckle shot (late dip & wobble), outside-foot curl (trivela), volley/header/bicycle kick when ball height > `0.45m`.
- **Player Stats (1–20 street rating mapped around Open-Soccer's baseline formula):** Pace (`PAC`), Shooting (`SHO`), Passing (`PAS`), Dribbling (`DRI`), Defending (`DEF`), Physical (`PHY`), Goalkeeping (`GK`).
- **Input Buffering & Coyote Time:** Actions buffered for `0.40s` so tapping Shoot/Pass right before receiving executes a crisp first-time kick. Switching uses smart ball-proximity + directional scoring with brief cooldown.

---

## 7. Characters & Animation

- 10 distinct street archetypes varying in height (kid, teen, adult), build, skin tone, hairstyle (buzzed, curly, cap, short, afro, messy), shirt (Algerian green/white/red inspired generic strips, Algiers street club inspired stripes, plain tees), shorts/tracksuit/jeans, sneakers/flip-flops.
- Rigged hierarchical articulated humanoid skeleton (`hips -> spine -> chest -> neck -> head`, arms with shoulder/elbow/hand, legs with thigh/knee/foot).
- GPU-friendly vertex count: ~1.4k–2.4k tris (High), ~850–1.2k tris (Low LOD).
- Canvas-generated jersey textures (numbers, stripes, collars, scuffs), sweat/dirt darkening mask interpolating with stamina usage and slide tackles.
- Procedural eyes tracking the ball, periodic blink, open mouth during shots/shouts/goals.
- Animation State Machine + Blend Tree: Idle, Walk, Jog, Sprint, Strafe, Lean-into-turn, Dribble, First-Touch Control, Pass/Long/Cross, Power/Placed/Chip/Knuckle/Volley/Header/Bicycle Shot, Stand Tackle, Slide Tackle, Feint L/R, Step-over, Drag-back, Roulette, Shield, Fall/Get-up, GK Ready/Dive (low/high/left/right), Celebrations (knee slide, fist pump, airplane run, joy jump, sujud-style gratitude), Argument gesture.

---

## 8. AI Architecture

- **Tick Split:** Strategic utility/behavior evaluation at 10 Hz; smooth steering/movement/interception at 60 Hz.
- **Roles:** Dynamic `presser`, `cover`, `support`, `striker`, `keeper`. Inspired by `OpenPitchbox` `TeamAI` spacing repulsion + `open-soccer` attribute scaling.
- **Attacking:** Evaluates shoot value (angle, distance, keeper offset, blocked lane), pass value (open teammate, forward progress, wall-pass bounce off walls!), dribble/feint when isolated, or shield when pressed from behind.
- **Defending:** One presser closes ball carrier, one cover drops goal-side on the inside lane, remaining players mark open runners and keep spacing.
- **Goalkeeper:** Tracks ball line at mouth depth, reacts after skill-based delay + shot-reading error (beats keeper realistically on curled top-corner or deflected shots, never phases through).
- **Personalities:** Aggressive, Dribbler, Lazy, Tricky, Neighborhood Legend (boss tier with sharper passes, feints, and tighter pressing).

---

## 9. Audio & Atmosphere

- 100% WebAudio procedural synthesizer + optional CC0/spatial bus with voice pooling (zero network stall, crisp offline support):
  - Ball: soft pass thump, hard shot boom, scuffed kick, per-surface bounce (asphalt/cobble/dirt/puddle splash), wall concrete slap, metallic car body/hood bonk, stone goalpost clack, rolling rumble.
  - Movement: footsteps per surface, asphalt slide scrape + dust hiss, sprint breathing.
  - Darija Callouts (with subtitles toggle!): *"Passi!"*, *"Hna!"*, *"Ya wlid!"*, *"Tire!"*, *"Faute!"*, *"Tomobile!"*, *"Goooool!"* rendered cleanly via formants/Web Speech fallback + crisp crowd cheer swells & rhythmic chants (user-toggleable).
  - Ambience (per-map & time-of-day): warm evening breeze, distant kids, pigeons cooing, moped buzz, passing car engine + horn, radio/TV murmur, barking dog, balcony shout cue, optional distant call-to-prayer toggle (OFF by default unless user enables in Settings).
  - Music: dynamic Algerian-flavored procedural loop (mandole/guitar-inspired Hijaz/Maqam pentatonic pluck + darbouka percussion *doum-tek-tek-doum-tek*), gentle in menus, energized at match point, ducks smoothly during goal celebration.

---

## 10. UI/UX, Localization & Accessibility

- **Inspired by `gameuidatabase.com` mobile sports HUDs:** Clean translucent top scoreboard pill (Team A crest & score | Timer / Goal cap | Team B crest & score), minimal pause & camera icon, floating bottom-left virtual stick, right-thumb ergonomic button arc (Pass, Shoot/Charge ring, Sprint, Skill/Swipe Feint, Tackle/Switch), context badge (Volley/Header/Chip/Cross) only when valid.
- **Algerian Street-Art Aesthetic:** Deep dusk navy + warm amber sodium accents + Algerian emerald green `#0e7a43`, crimson `#c8372d`, chalk white `#f4efe6`, zellige diamond geometric SVG borders.
- **Languages (RTL-complete):** English (`EN`), French (`FR`), Arabic / Darija (`AR` with `dir="rtl"` mirrored layouts and Arabic font stack).
- **Accessibility:** Color-blind safe player ring markers (shapes + colors), large text toggle, reduced motion toggle, customizable button size/opacity/left-right handedness, subtitles toggle.
- **Screens:** Splash/Loading (tips in Darija + retry safety), Main Menu (live animated sunset *Cité des blocs* camera orbiting in background!), Mode Select, Team Builder / Player Customizer, Map Select, Career Hub (Algeria wilaya map & stats), Tournament Bracket, Skills Hub, Shop (cosmetics only, zero real-money), Daily Rewards, Pause, Results & Replay, Settings (Graphics, Controls, Audio, Language, Accessibility), 60-second Interactive Tutorial.

---

## 11. Economy, Progression & Addiction Loop

- Soft currency: **Houma Coins (DA)** earned per match, goal bonuses, nutmegs, wall-pass assists, daily challenges, and win streaks.
- **Daily Reward Calendar** (7-day streak chest) & **3 Daily Challenges** (e.g., score off a wall pass, win without conceding, land 2 nutmegs).
- **Cosmetics Shop:** Unlockable street jerseys, sneakers/flip-flops, ball skins (worn leather, retro hex, gold street, plastic), goal marker styles (stones, red bricks, blue sandals, school backpacks), celebrations.
- **Reputation Tiers:** *Petit du Quartier* → *Buteur du Bloc* → *Numéro 10* → *Star de la Wilaya* → *Légende d'El-Houma*.
- **Shareable Goal Replay:** Records 6–8 s ring buffer of canvas frames / MediaRecorder WebM when supported (plus crisp snapshot PNG fallback) with download/share button.

---

## 12. Phased Delivery Roadmap

- **Phase 0:** Research all 6 mandatory sources; author `GDD.md`, `SOURCES.md`, `TECH.md`, `ASSETS.md`, `PERF.md`, `TESTPLAN.md`.
- **Phase 1:** Foundation — Vite + TS + Three.js project scaffold, fixed-timestep loop, event bus, quality tiers + 3 s benchmark, touch joystick + buttons + keyboard + gamepad input manager, save storage, debug FPS/draw-call overlay, error boundary.
- **Phase 2:** Hero street map (`Cité des blocs`) — sunset sky shader, stars, clouds, concrete HLM blocks with balconies/iron railings/laundry/lit windows, shop arcade, cracked asphalt PBR + puddles + manholes + speed bump + yellow/white curbs, orange sodium lamps + fake light cones, swaying trees, overhead wires, Algerian cars (Dacia Sandero Stepway, grey hatchback, Renault Master van, Fiat 500), dust particles, drifting leaves.
- **Phase 3:** Ball & Player — articulated rigged player skeleton, canvas-baked kits/faces, full procedural animation state machine, custom CCD ball physics with Magnus spin & surface properties, dribble/pass/shoot/curl/chip/skill, stones/bricks/sandals/backpacks goals, goal detection & celebration trigger.
- **Phase 4:** Match loop — 2v2–5v5 teams, utility AI (teammates, opponents, difficulties, goalkeeper), house rules, scoring, timer, kickoffs, foul arguments, results screen, instant rematch.
- **Phase 5:** Animation & Feel — step-over/feint/drag-back/roulette/nutmeg, standing & slide tackles, ragdoll-lite fall, headers/volleys/bicycle kicks, GK dives, dynamic broadcast/low/end/top camera with wall collision avoidance, slow-motion goal replays from 2 angles.
- **Phase 6:** Audio & Atmosphere — complete WebAudio SFX synthesizer, pooled spatial audio, Darija callouts + subtitles, per-map ambience, dynamic darbouka/mandole music, moving traffic events with horn & stop-play banner, dynamic dusk lamps turning on.
- **Phase 7:** Content & Meta — all 5 playable streets, Coupe de la Houma tournament, Career mode with Algeria wilaya map & upgrades, Skills Challenge, Penalty Shootout, Team/Character editor, Shop, Daily Rewards & Challenges, full AR (RTL) / FR / EN localization.
- **Phase 8:** Optimization & QA — profiling, instancing/merging audit, dynamic DPR scaling, memory & leak checks, PWA offline service worker + manifest, automated test suite (physics sanity, AI non-freeze, save/load, input mapping, perf smoke).
- **Phase 9:** Polish & Release — UI transitions, zellige accents, 60 s interactive tutorial, replay video/PNG clip export, final QA verification pass, README deploy guide, clean ZIP package.
