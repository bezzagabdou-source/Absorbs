# UI_REFERENCES.md — mobile sports HUD/menu reference patterns

Source: **Game UI Database** (https://www.gameuidatabase.com/) — browsed in
Phase 0. The site's own screen taxonomy is used as a completeness checklist so
no screen type is forgotten. **No image or asset is copied**; these are
composition/layout references only (their screenshots belong to their games).

Browsed entry points (read directly):

- Welcome + full taxonomy: https://www.gameuidatabase.com/
- All Gameplay & HUD screens: https://www.gameuidatabase.com/index.php?&set=0&scrn=904
- Buttons & Controls group: https://www.gameuidatabase.com/index.php?&set=0&scrn=907

The taxonomy pages expose per-platform filters (Console&PC / **Mobile** / Retro /
VR) and per-genre filters — our references are scoped to **MOBILE** and to
sports/action gameplay.

---

## The 20 reference patterns we adopt

Each row: pattern → the site category it comes from → what HOMTI FOOT does with it.

| # | Pattern | Reference category (gameuidatabase.com) | How we apply it |
|---|---|---|---|
| 1 | **Minimal in-play HUD**: score + clock only, everything else contextual | Gameplay & HUDs — `scrn=904` (filter: Mobile) | Top-centre score as two stone icons + chalk clock box; ≤18% of screen (GDD §HUD). |
| 2 | **Clock & timer as its own readable module** | Clock & Timer — `scrn=137` | Match timer in a chalk-style box; counts to the time limit, flash at match point. |
| 3 | **Scoring & combo feedback zone** | Scoring & Combos — `scrn=136` | Goal banner "GOOOOL!" + streak/comeback callouts, animated once then dismissed. |
| 4 | **Player vitals as a compact ring, not a bar** | Player Vitals — `scrn=133` | Stamina ring bottom-centre under the controlled player, small and discrete. |
| 5 | **Objective / contextual hints near the action** | Objectives & Goals — `scrn=153`, `scrn=156` | Micro-prompts ("Pass!", "Header!") appear beside the relevant button only when valid. |
| 6 | **Tutorial & hint layer that never blocks** | Tutorials & Hints — `scrn=159`, Guided Tutorial — `scrn=152` | 60–90 s interactive tutorial, every instruction <8 words, skippable (GDD §Tutorial). |
| 7 | **Results screen as the reward moment** | Results Screen — `scrn=53`, Rewards & XP — `scrn=54` | Big score, MVP card, stats, rewards animation, Rematch front and centre. |
| 8 | **Button layout / control customisation screen** | Button Layouts — `scrn=23`, Buttons & Controls — `scrn=907` | Drag-and-drop touch button editor, size/opacity sliders, left-handed preset. |
| 9 | **Settings split into labelled groups** | All Settings Options — `scrn=21` (+ Display `28`, Audio `29`, UI & Accessibility `30`, Language `27`) | Settings page structure mirrors these five groups 1:1. |
| 10 | **Accessibility as a first-class settings group** | UI & Accessibility — `scrn=30` | Colour-blind markers, text scale, reduced motion, haptics toggle, one-hand mode. |
| 11 | **Loading screen with content, not a spinner** | Loading Screen — `scrn=3` | Chalk progress bar + Darija tip (GDD §Loading tips). |
| 12 | **Title / mode select with a living background** | Title Screen — `scrn=1`, Mode & Screen Select — `scrn=2` | Main menu over a slowly drifting dusk street; Play / Career / Challenges / Shop / Settings. |
| 13 | **Pre-game setup as a short stack** | All Custom Game Rules — `scrn=45`, Choose Players — `scrn=8`, Difficulty — `scrn=40`, Pre-Game Menu — `scrn=43` | Map carousel → team size → house-rule toggles → difficulty → time/score limit. |
| 14 | **Stage/level select with previews** | All Stage/Level Select — `scrn=42` | Map carousel with live preview thumbnail of each street. |
| 15 | **Daily & timed rewards screen** | Daily and Timed Rewards — `scrn=124` | Daily login calendar + 3 daily missions with progress bars (no manipulative timers). |
| 16 | **Challenges & achievements with progress** | Challenges & Achievements — `scrn=82` | 80+ achievements with progress counters and reward values. |
| 17 | **Photo & camera mode** | Photo & Camera Mode — `scrn=24` | Freeze frame, free camera, warm-film/golden-hour filters, postcard export. |
| 18 | **Gallery for saved collectables/extras** | Gallery Menu — `scrn=129` | "Memories" gallery storing best goal clips + photos. |
| 19 | **Pause overlay with resume-first ordering** | Pause — `scrn=44` | Resume / Restart / Settings / Quit + one random Darija tip. |
| 20 | **Leaderboard & profile totals** | Leaderboards & Ranking — `scrn=55`, Profile & Game Totals — `scrn=83` | Local-only career map of Algeria, reputation level 0–50, career stats (offline, no account). |

### Explicitly **avoided** reference categories
- Gachas / Crates / Boosters (`scrn=125`, `177`, `178`, `179`) — brief forbids
  gambling mechanics.
- Premium Store / IAP (`scrn=121`, `122`) — no real-money purchases; shop is
  earned-currency cosmetics only.
- Chat / Friends / Report (`scrn=196`, `197`, `200`) — no accounts, no data
  collection, kid-friendly.

---

## Composition rules extracted from the references

1. **One focal element per screen.** In play: the ball. In menus: the primary
   button (Play / Rematch).
2. **Safe area first.** Every anchor resolves through
   `safe_area inset (left, top, right, bottom)` before layout — notches and
   dynamic islands are assumed.
3. **Thumb-reachable right cluster.** Action buttons live in the bottom-right
   40% arc; the left 45% is reserved for the floating stick (touch-first).
4. **Opacity + size are user settings**, not fixed art: default button opacity
   0.85, min 0.4; icon art drawn at 48 px logical so it stays crisp at any size.
5. **Feedback ≤ 50 ms.** Press states are immediate (scale 0.94 + tint), never
   gated on the simulation.
6. **RTL is a layout mode, not a scale(-1).** Logical anchors (start/end) are
   mirrored for Arabic; icon glyphs that have directionality are swapped, not
   flipped (see `gui/ui_mirroring` pattern, `docs/SOURCES.md` §4).
7. **Colour is never the only signal.** Team colour is always paired with a
   shape (ring vs arrow) for colour-blind safety.

## Button style guide (from the brief, aligned to the references)

| Action | Colour | Icon | Default size | Press feedback |
|---|---|---|---|---|
| Pass | green `#37B34A` | arrow to teammate | 72 dp | scale 0.94, ring flash |
| Shoot | red `#E23B3B` | boot / target | 88 dp | power arc fills around the button while held |
| Sprint | yellow `#F2C230` | double chevron | 64 dp | stamina ring drains |
| Skill | blue `#2F80ED` | feint arrows | 64 dp | swipe trail drawn |
| Tackle/Switch | grey `#8A8F98` | boot swipe | 64 dp | dust puff |

All buttons: rounded (radius 50%), subtle 3D press (inner shadow), readable at
48 px, adjustable opacity, visual feedback within 50 ms.
