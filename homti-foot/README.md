# HOMTI FOOT — حومتي فوت

> **Algerian Street Football (Mobile-First 3D Web Game & PWA)**
> Sunset between the concrete blocks, two stones as goalposts, orange sodium lamps flickering on, laundry swaying on iron balconies, a parked Dacia Sandero Stepway & white Renault Master van, and a Fiat 500 honking right through your match!

---

## Features

- **5 Playable Algerian Streets:**
  1. **Cité des Blocs** *(Hero map)* — 6–7 floor HLM concrete block with balconies, wrought-iron railings, fluttering laundry, warm lit & blue flickering TV windows, cracked asphalt with puddles/manhole/dos d'âne, alternating yellow/white curbs, orange sodium lamps, swaying trees, overhead wires, parked Dacia Sandero Stepway / Peugeot 206 / white Renault Master van, moving Fiat 500 with glowing headlights & sunset sky.
  2. **Ruelle de la Casbah** — Narrow white-blue alley, cobblestone, stairs, bougainvillea.
  3. **Quartier à Toits Rouges** — Red-brick unfinished rooftops, rebar columns, blue water tanks.
  4. **Place de la Cité** — Open sunny square, benches, playground rim, Peugeot 403 & Renault 4.
  5. **Rue de Village** — Dusty lane, olive trees, sunset Atlas mountain silhouettes.
- **Modes:** Quick Match (2v2 to 5v5), **Coupe de la Houma** (knockout tournament across wilayas), **Career** (upgrades & story beats), **Skills Challenge** (Nutmeg Run, Wall-Pass Combo, Target Shot, Keepy-Uppies), **Penalty Shootout**, and 60-second **Interactive Tutorial**.
- **Authentic Street Rules:** 1-Touch Only, Rush Keeper (*Goal Volant*), No Keeper, Next Goal Wins, Disputed Foul arguments (*"Makach faute!"*), Passing Traffic (*"STOP! TOMOBILE!"*), and switchable Goal Markers (**stones, bricks, sandals, backpacks**).
- **Physics & Controls:** Deterministic 60 Hz sub-stepped CCD physics (zero tunneling), Magnus curve, surface-dependent friction & bounces (asphalt, cobble, concrete, dirt, grass, puddles), floating virtual joystick + thumb-arc buttons (Pass, Shoot charge ring, Lob, Skill/Tackle, Sprint, Switch), full Keyboard & Gamepad support.
- **Procedural Graphics & Audio:** Zero heavy external binaries! Procedural PBR CanvasTexture atlases, instanced railings/particles, vertex-shader wind for trees & laundry, dynamic DPR scaler, Low/Medium/High quality tiers + 3-second benchmark, WebAudio SFX + darbouka/mandole groove + Darija callouts & subtitles.
- **Localization:** English (`EN`), French (`FR`), Arabic/Darija (`AR` with full `dir="rtl"` mirroring).
- **PWA Offline:** Installable fullscreen landscape web app with service worker cache.

---

## Controls

| Action | Touch | Keyboard | Gamepad |
|---|---|---|---|
| Move / Aim | Floating Left Stick | `W A S D` / Arrows | Left Stick |
| Pass | `PASS` | `J` / `Z` / `Enter` | `A` |
| Shoot (Hold to charge) | `SHOOT` | `K` / `Space` / `X` | `B` |
| Lob / Chip | `LOB` | `L` | `Y` |
| Skill / Feint / Tackle | `SKILL` / `TACKLE` (swipe for feint) | `I` / `F` / `E` | `X` |
| Sprint | `RUN` | `Shift` | `RT` |
| Switch Player | `SWITCH` | `Q` / `Tab` | `LB` |
| Camera / Pause / FPS Debug | Top Icons | `C` / `Esc` / `F3` | `Start` |

---

## Run, Test & Build

```bash
cd homti-foot
npm install
npm run dev          # Starts Vite dev server on 0.0.0.0:5173
npm run typecheck    # Strict TypeScript check
npm test             # Deterministic headless physics/AI/storage/i18n/perf suite
npm run build        # Static production bundle in dist/
npm run preview      # Preview production bundle on 0.0.0.0:4173
npm run package      # Creates ../homti-foot-release.zip
```

---

## Deploy (Vercel / GitHub Pages)

### Vercel
1. Push the repository to GitHub.
2. Import the project on Vercel and set **Root Directory** to `homti-foot`.
3. Build command: `npm run build`, Output directory: `dist`.
4. Click **Deploy**.

### GitHub Pages
1. Build locally or via Actions: `cd homti-foot && npm run build`.
2. Publish `homti-foot/dist/` (relative `./` base path already configured in `vite.config.ts`).

---

## Documentation & Mandatory Sources
- `docs/GDD.md` — Game Design Document
- `docs/SOURCES.md` — Mandatory sources audit (`open-soccer`, `OpenPitchbox`, `game-design-documents`, `godot-demo-projects`, `quaternius.com`, `gameuidatabase.com`)
- `docs/TECH.md` — Architecture & stack justification
- `docs/ASSETS.md` — Procedural & license ledger
- `docs/PERF.md` — Low/Medium/High budgets & optimization strategy
- `docs/TESTPLAN.md` — Automated & manual QA checklists
