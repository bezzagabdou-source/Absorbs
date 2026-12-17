# HOMTI FOOT — Game Design Document

**Version** 1.0 · Phase 0 deliverable · Status: approved for production
**Genre** arcade-realistic street football · **Players** 2v2 – 5v5 (+ modes)
**Platforms** Android (APK/AAB) · Windows · iOS (Xcode project, macOS CI)
**Languages** Arabic (MSA menus + Darija flavour) · French · English (full RTL)
**Engine** Homti Engine — native C++20 (see `docs/TECH.md`)

> Structure follows the guidance the `game-design-documents` source repo itself
> points to ("a GDD your team can actually use": short sections, checklists,
> audience-first). That repository contains no template file — see
> `docs/SOURCES.md` §3 and `docs/DECISIONS.md` D-003.

---

## 1. High concept (one paragraph)

An afternoon street match between the blocks: two stones as goalposts, a
neighbour's car passing and everyone stopping, the orange lamps turning on at
sunset, mom shouting from the balcony. **HOMTI FOOT** is a fast, warm, funny
arcade street-football game set in Algerian neighbourhoods (*el-houma*), built as
a real native game for normal phones — heavy-looking, light-running, and made so
that a 30-year-old Algerian smiles and says *"hada howa el houma."*

## 2. Design pillars (every feature must serve at least one)

1. **Nostalgia first.** Authentic street detail beats visual polish.
2. **One more match.** Short matches (3 min), instant rematch, shareable goals.
3. **Thumbs feel instant.** Input → action ≤ 80 ms; no menu ever blocks play.
4. **Heavy look, light cost.** 30 fps minimum on a 4-year-old budget Android.
5. **Kid-friendly & honest.** No gambling, no pay-to-win, no dark patterns, no
   personal data.

## 3. Player fantasy & tone

- You are a kid of the quarter with a ball and two stones.
- Tone: warm, funny, authentic, a bit rough. Never corporate, never mocking.
- Text tone: short sentences, Darija flavour in tips/shouts, MSA where clarity
  matters, French where it is natural in Algeria.

## 4. Core loop

```
  ┌─ Play a 3-minute street match ──► Score / do skill moves ──┐
  │                                                          ▼
  │            Earn Dinars de rue + reputation + clip     ┌─────────┐
  │                                                      │ Result  │
  └─── Unlock cosmetics / next street / story card ◄─────│ screen  │
                  ▲                                      └────┬────┘
                  └────── "One more match" / Rematch ◄────────┘
```

- **Minute-to-minute:** move → dribble → pass/shoot → defend → score → celebrate.
- **Session-to-session:** daily missions, streaks, career chapters, rivalries.
- **Long-term:** reputation 0–50 ("Gamin du quartier" → "Légende de la houma"),
  80+ achievements, 50+ collectibles, career map of Algeria.

## 5. Game modes

| Mode | Description | Status target |
|---|---|---|
| Quick Match | 2v2–5v5, first to 3/5/7 or timed 3/5 min | Phase 4 |
| Coupe de la Houma | Tournament across wilayas; unlock maps | Phase 7 |
| Career | 6 chapters × (5 matches + boss), story cards, rivals | Phase 7 |
| Skills Challenge | nutmegs, juggling, wall rebounds, target shots | Phase 7 |
| Penalty shootout | between two stones | Phase 7 |
| Local versus | 2 controllers/phones (later) | post-launch |
| Online | behind a flag, WebRTC-style (later) | post-launch |

### Street house rules (selectable, per match)
No referee · no offside · no out-of-bounds unless lost behind wall/cars (a kid
fetches it) · "goal by 1 touch only" · rush keeper · no keeper · next goal wins ·
winner stays · disputed fouls = funny 2–3 s argument, play continues · traffic
event pauses play briefly.

## 6. World — the five streets

Real proportions throughout: street width, 0.12–0.15 m kerb height, sidewalk,
gutter, manhole, *dos d'âne* speed bump. Goals are **two stones/bricks or a pair
of sandals/backpacks**; goal width imaginary (3–6 m, configurable) with clear
visual markers and an optional chalk line; imaginary crossbar height 2 m.

| # | Map | Mood / time | Play style |
|---|---|---|---|
| **M1** | **Cité des blocs (hero)** | golden hour → dusk, lamps ON | 28 m × 11 m straight street; long 6–7 floor balcony block left; parked cars + white van right; trees & lamps at the far end. Balanced, the "postcard". |
| M2 | Ruelle de la Casbah | warm afternoon beams, deep shadow | 3.5–5 m alley, whitewashed walls, blue doors, arches, stairs. Wall-passes everywhere, echo reverb. |
| M3 | Quartier aux toits rouges | late afternoon, long shadows | Brick houses, rebar rooftops, water tanks, satellite dishes; asphalt centre + dirt edges + puddle. |
| M4 | Place de la cité | early evening, lamps just on | Open square, benches, dry fountain, playground edge, kiosk; suits 4v4–5v5. |
| M5 | Rue du village | bright hazy afternoon | Dusty road, olive/fig trees, low houses, hills; uneven dirt bounces. |
| M6 (bonus) | Terrain vague · Parking de cité · Toit d'immeuble · Bord de mer | — | Budget-permitting. |

### Hero map (M1) — fidelity checklist (from the reference photo)
- [x] 6–7 floor block, continuous balconies, black iron railings, red-brown
      lower band, cream columns, unplastered patches, drain pipes, electrical boxes
- [x] hanging laundry + striped blanket + green balcony cover; lit warm windows,
      some dark, some TV-flickering
- [x] patched asphalt with repair seams, one round manhole, broken kerb with
      yellow/white paint remnants, weed strip, litter, tyre marks, dust at walls
- [x] cars: dark Stepway-style crossover, grey hatchback, white Master-style van,
      black SUV parked; dark small Fiat-style car **moving** (traffic event);
      Algerian-style plates (wilaya 16 variants)
- [x] leafy yellow-green trees at the far end + one bare tree, vertex wind
- [x] three orange globe lamps, one flickering, dusk activation
- [x] deep blue dusk sky, red-orange horizon glow, one bright star/planet,
      crossing wire top-left
- [x] two stone pairs 4.5 m apart (default), cat, pigeons, balcony shouts

### Authenticity checklist (review every map against this)
Wires crossing the sky · laundry & satellite dishes · mismatched paint and
half-finished walls · patched asphalt & broken kerbs · unevenly parked cars ·
plants in cracks and balcony cans · Arabic/French signage with imperfect
lettering · small shops with shutters · orange lamps & uneven light · warm
yellow windows with curtains · cats/pigeons/stray dogs · kids' items (small
bike, deflated ball, school bags) · ambient moped/horn/radio/balcony calls ·
nothing sterile.

### Map events (scheduled, per map data file)
Car pass (40–90 s) · kid on a bicycle · mother shouting from a balcony · cat
crossing · pigeons taking off after a hard shot · shop radio · traffic stop-the-
match mini-moment with a funny callout.

## 7. Characters

### Roster (10 archetypes)
| Name | Age | Build | Style | Personality |
|---|---|---|---|---|
| Yacine | 14 | small | fast dribbler | always laughing |
| Karim | 17 | tall strong | shield & pass | calm |
| Amine | 15 | skinny | step-over king | tricky |
| Walid | 18 | stocky | hard tackler | shouts a lot |
| Sofiane | 16 | balanced | captain | organises everyone |
| Riad | 17 | lean | left-foot sniper | quiet finisher |
| Bilal | 11 | tiny | quick, big heart | fearless |
| Hamza | 16 | keeper | gardening-glove dives | dramatic |
| Nassim | 22 | older | silky first touch | neighbourhood legend |
| Lyes | 13 | new kid | unlocks via career | shy → brave |

Each: 3 outfit sets, 2 hairstyles, 2 shoe styles, unique idle + celebration.
Character creator: face, hair, shirt, shoes, number (light).

### Customisation catalogue
skin tones ×12 · hair ×20 · beard ×6 · face shape ×6 · shirts ×30 · shorts ×15
· socks ×10 · shoes ×15 · cap/headband ×8 · wristband ×6 · captain armband ·
balls ×10 · stone styles ×8 · celebrations ×10 · crests ×20.

### Animation state machine (full list, Appendix E of the brief)
Locomotion (idle_breathe, idle_tired, walk, jog, run, sprint, turn_90/180,
strafe_L/R, backpedal, stop_skid, accelerate_burst) · with-ball (dribble_close/
fast/shield, touch_L/R, drag_back, step_over_L/R, roulette_L/R, nutmeg, flick_up,
juggle_foot/thigh, chest/thigh/head control, sole_roll) · passing/shooting
(pass_short/long/through/wall, cross_low/high, shot_power/placed/chip/knuckle/
outside, volley_side/front, bicycle_kick, header_stand/jump, back_heel) ·
defense (jockey, tackle_stand, tackle_slide_L/R, shoulder_charge, block_shot,
intercept_reach, stumble_light, fall_hard, get_up, argue_gesture, point_gesture,
call_ball_hand) · keeper (stance_ready, dive_low/high_L/R, dive_fingertip,
catch_chest, punch, throw_overarm, kick_drop, frustrated) · celebrations (run_arms_out,
knee_slide, shirt_over_head, dance_1/2/3, hug_team, jump_chest_bump, point_to_sky,
kiss_wrist, shush, pray_gratitude, fall_on_back_laughing) · idle life (fix_shorts,
wipe_sweat, tie_shoe, shout_to_team, look_at_car, wave_to_balcony).

Requirements: blends smooth, foot-slide < 2 cm, no pops, foot IK on uneven
asphalt, head look-at at the ball, inertia lean on turns, breathing rate from
stamina, shoulders slump when tired.

## 8. Controls (touch-first)

**Left 45%:** floating joystick — appears where the thumb lands, dead zone 8%,
configurable curve (linear/ease), max radius 70 px scaled by screen, snaps back
in 60 ms, analog walk→jog→run.

**Right cluster (default right-handed):**
- **Shoot** (large, bottom-right): tap = shot, hold = power arc, release =
  shoot; direction from joystick or adjustable aim assist.
- **Pass**: tap = best teammate, hold = long, double-tap = one-two/wall pass,
  swipe = through ball.
- **Sprint** (hold) with stamina ring.
- **Skill**: tap = body feint, swipe L/R = step-over, swipe back = drag-back,
  double-tap = roulette, hold+swipe = nutmeg.
- **Tackle/Switch**: tap = tackle/jockey, double-tap = slide, auto-switch to
  nearest defender.
- **Contextual** (Header/Volley) appears only when valid.
- Two-finger tap = pause. Swipe on right screen = quick skill.

**Assists** 0–100%: aim, pass, auto-sprint, simplified skill.
**Latency:** input→action ≤ 80 ms, 150 ms buffer, debounced multi-press.
**Customisation:** drag-and-drop button editor, size/opacity sliders,
left-handed preset, saved per device. **Haptics:** light=pass, medium=shot,
strong=goal. Gamepad + keyboard mapping for desktop/testing.

## 9. Physics

- Ball: size 5 street version, mass 0.43 kg, r 0.11 m, drag Cd ≈ 0.25, Magnus
  spin, rolling resistance per surface, restitution per surface, scuff growth,
  worn/plastic/leather variants.
- Surfaces: asphalt, dirt, cobble, concrete, grass patch, puddle (slower + splash).
- Collisions: walls, cars, kerbs, stones, trees, players — each with sound +
  particle. CCD for the ball, no tunneling at 40 m/s.
- Player↔ball: possession = foot proximity × control quality (skill, pressure,
  ball speed, body orientation); imperfect first touches; loose balls physical.
- Shoulder contests, light pushes, stumbles, ragdoll-lite falls; asphalt slides
  are short and dusty.
- Numeric safety: clamped velocities, NaN/Inf guards, sleep thresholds, no energy
  gain from collisions, sub-steps for fast ball.
- Edge cases: ball stuck between car and wall → nudge after 1.5 s or kid-fetch;
  ball under a parked car → crouch-and-pull animation; kerb = tiny random
  deflection; lamp pole = metallic damped clang; **window = dull thud, never
  breaking glass** + angry balcony voice line; over-roof shots = lost ball.

### Starting constants (`data/balance.json`, tune by playtest)
mass 0.43 kg · r 0.11 m · Cd 0.25 · rolling resistance: asphalt 0.015, dirt
0.06, grass 0.045, puddle 0.09 · restitution: asphalt 0.78, wall 0.70, car
0.55, dirt 0.45, grass 0.55 · worn ball: −15% bounce, tiny roll bias ·
charge full 0.5 s · input buffer 0.5 s · gravity tuned to arcade feel (sources:
open-soccer 18 m/s², OpenPitchbox 13 m/s² — we start at 16 and playtest).

## 10. AI

- **Roles/shapes:** Anchor, Wing runner, Playmaker, Striker, Goalkeeper (or rush
  keeper); 2v2 = Attacker + Defender with flexible swap.
- **Utility actions** scored each decision tick: pass, dribble, shoot, hold,
  support, cover, press, intercept, call for ball, clear — from distance to
  goal, angle, pressure, stamina, risk, teammate openness, personality,
  difficulty.
- **Perception:** vision cone + reaction delay — Easy 450 ms, Normal 300 ms,
  Hard 180 ms, Legend 120 ms. The AI does not know everything.
- **Error model:** mishit probability, late tackles, wrong decisions, small
  per-tick randomness so matches feel human.
- **Teamwork:** triangles, wall-pass detection near walls/cars, switching play,
  overlapping runs, covering an empty goal.
- **Keeper:** positions on the arc between ball and stones, reads shot direction
  from body animation, reaction time, dive selection, rebounds, distribution,
  occasional goofy mistakes (never "the ball passed through him").
- **Personalities:** aggressive, selfish, team player, show-off, lazy, tricky.
- **Difficulty adaptation:** transparent rubber-band within strict limits, never
  cheating on physics; Legend = no assists.
- **Performance:** decision tick 10 Hz, steering 60 Hz, ≤ 1 ms/frame total, no
  heap allocation in the tick.

## 11. Match flow state machine

```
PreMatch(intro sweep, stones measured by a kid, coin toss with a stone)
   → KickOff("3-2-1-Yalla!" + two-finger whistle)
   → LivePlay(possession, tackles, passes, shots, saves, traffic events)
        ├─ GoalSequence(replay, banner, celebration, reset) → back to KickOff
        ├─ Interruption(car pass · ball lost & fetched · argument · balcony shout)
        └─ FullTime(score, MVP, stats, rewards, rematch)
```
Every state has clean enter/exit, no stuck states, and a **watchdog that recovers
any deadlock within 3 s**.

## 12. Graphics & look

- PBR with baked AO + lightmaps on static geometry; dynamic shadows only for
  players/ball/cars (blob shadows on Low).
- Sunset lighting: warm key, cool skylight, orange lamp glow, long soft shadows,
  rim light on characters. Lighting recipe table in `docs/TECH.md`.
- Sky: procedural gradient + HDRI, soft clouds, dusk stars, sun disc + bloom,
  crossing wires.
- Post FX per tier: bloom, ACES, warm/teal grade, vignette, subtle grain,
  directional blur on fast cars, depth haze, lens dust; wet-asphalt sheen High
  only.
- Effects: dust, grill smoke, steam, leaves, ball-hit sparks, tackle dust puffs,
  sweat droplets, window emissive atlas with TV flicker, silhouettes behind
  curtains.
- Mandatory performance tricks: instancing, merged statics, distance culling,
  LOD, atlases, compressed textures, pooling, minimal shader variants, zero
  per-frame allocation, frustum culling, dynamic resolution.
- Debug overlay (hidden toggle): FPS, frame time, draw calls, triangles,
  memory, sim time; budgets logged in `docs/PERF.md`.

## 13. Audio

Full event table (each with 3–6 variants) lives in `data/audio_events.json` and
`docs/GDD.md` Appendix table of the brief — ball kicks/bounces/rolls per
surface, wall/car/metal/stone hits, footsteps per surface, slides, grunts,
breath, Darija shouts (pass/shoot/cover/mine/goal/foul), celebrations, balcony
crowd, mother calling, car pass/horn/idle, moped, dog, pigeons, wind, lamp buzz,
TV, shop radio, UI sounds, two-finger whistle, goal/match stings.

- Ambience per map + time of day, spatialised with falloff, ducked on goals.
- Dynamic music: calm menu → rising at match point (mandole/darbouka/rai-chaabi
  flavour, royalty-free or generated).
- iOS: unlock audio on first touch, resume after interruptions.

## 14. UI / UX

Screens: splash · main menu (living street bg) · play menu · match setup (map
carousel, team size, rules, difficulty, limits, stone distance) · team builder ·
career map of Algeria (Algiers, Oran, Constantine, Annaba, Tizi Ouzou, Béjaïa,
Sétif, Blida, Batna, Biskra, Ghardaïa, Tlemcen, Mostaganem, Skikda, Tamanrasset)
· challenges · shop (cosmetics only, earned currency) · settings (graphics,
controls, audio, language, accessibility, data, about/credits) · pause · result
(highlights, MVP, stats, rewards) · photo mode · gallery ("Memories").

- Reference patterns: `docs/UI_REFERENCES.md` (20 patterns from
  gameuidatabase.com).
- Goal moment: camera punch-in, slow-mo, animated **"GOOOOL!"** banner with the
  neighbourhood crest, dust/paper confetti, balcony crowd cheer, replay from 2
  angles, scorer card.
- Transitions: fast pattern wipes (≤ 300 ms), never blocking.
- Accessibility: colour-blind markers, large text, reduced motion, haptics
  toggle, one-hand mode, simplified controls.

## 15. Camera

Default **Street Broadcast**: low angle behind-and-beside, FOV 55–65, smooth
damping, look-ahead toward ball direction, occlusion avoidance by raycast with
soft push-in. Narrow-alley mode (tighter FOV, closer), top view (tilted),
goal cam (punch-in + slow-mo + scorer shoulder + balcony crowd + stone-angle
replay), 3–5 s skippable cinematic intros per map. Shake only on strong shots
and landings; reduced-motion removes it. Never clips, never loses the ball,
handles orientation change.

## 16. Progression, economy, retention

- Currencies: **Dinars de rue** (soft) and **Étoiles** (rare, achievements).
  No real-money purchases; optional cosmetic pack behind a feature flag.
- Reputation 0–50 with named tiers; rival neighbourhoods with stories.
- Daily login calendar, 3 daily missions, weekly challenge, streak bonus.
- 80+ achievements (First Goal, Tunnel Master, Wall Wizard, Golden Hour, Lamps
  On, Clean Sheet, Comeback Kid, Long Shot, Curve Artist, Knuckle King, Header
  Hero, Volley Virtuoso, Slide Saver, Keeper Wall, Fast Fingers, Street Legend,
  … see full list in `data/missions.json`).
- Anti-frustration: short matches, quick restart, fair AI, smart tips after a
  loss, comeback bonus, instant highlight reel, shareable clip with the
  neighbourhood name.
- Ethics: no dark patterns, no gambling, no manipulative timers, kid-friendly,
  no personal data beyond optional anonymous analytics **with consent**.

## 17. Nostalgia design (emotional core)

Scratches on the ball · a shoe left as a goal · "dkhoul tji!" from a balcony ·
chalk drawings on the wall · a faded poster · a school backpack as goalpost · a
bottle cap · a tea glass on a windowsill · a faint radio from a window. Loading
tips in Darija with humour ("ma tdirch faul, el jar ykhrej yehder m3ak!").
Menu music: soft mandole and darbouka loop. Photo mode + postcard export.
"Memories" gallery of best goals. Optional **"Remember the street"**: name your
own neighbourhood on the banner and scoreboard (user text, filtered).

## 18. Localization

Arabic (MSA menus + Darija voice/text flavour), French, English. All strings in
`data/strings/*.json` — never hardcoded; pluralisation rules; font fallbacks
with correct Arabic shaping; full RTL mirroring of logical anchors (not
scale(-1)); localised numbers and dates; subtitles toggle for voice lines.

## 19. Safety, privacy, legal

No accounts · local save by default · consent-gated anonymous analytics · no
tracking of children · no violence beyond football contact · no offensive
gestures · no alcohol/tobacco depiction · every CC-BY asset and library licence
listed on an in-game Terms & Attribution screen.

## 20. Acceptance criteria (per phase)

| Phase | Must be proven |
|---|---|
| 0 | GDD + TECH written; `SOURCES.md` lists all six mandatory sources with concrete reuse; repo + CI green. |
| 1 | Packaged build launches (Windows + Android), iOS project compiles on macOS CI, joystick moves a capsule at 60 fps, tier selector works, debug overlay shows frame time. |
| 2 | Hero street ≥ 30 fps on Low, recognisable as the reference photo, lamps/sky/trees/car-pass correct. |
| 3 | Rigged player runs/dribbles/passes/shoots; ball tests pass; 50 scripted shots detect goals correctly. |
| 4 | Full 3v3 from kick-off to result; AI on 3 difficulties; no stuck states in 100 automated matches. |
| 5 | All animation sets, foot IK, polished camera, goal replay + slow-mo. |
| 6 | Complete audio event table, ambience reacts to time of day, traffic events stable. |
| 7 | All maps/modes/meta, AR/FR/EN complete. |
| 8 | Low-end profiling report, memory in budget, zero log errors, 30-min soak clean. |
| 9 | Signed Android + Windows builds, iOS project + CI recipe, README/install steps tested from scratch. |

See `docs/TASKBOARD.md` for the live checklist and `docs/TESTPLAN.md` for how
each is tested.

## 21. Open questions / risks

Tracked in `docs/RISK.md`. Top three: (1) free CC0 models for the Algerian car
fleet — mitigation: kitbash + recolour + generic silhouettes; (2) animation
retargeting artefacts across 10 bodies — mitigation: bone-mapping table + test
on all bodies; (3) scope — mitigation: strict phase gates, cut optional content
first, never cut performance or stability.
