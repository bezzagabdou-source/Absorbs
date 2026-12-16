# HOMTI FOOT — Asset Ledger & Procedural Pipeline (`docs/ASSETS.md`)

All assets in HOMTI FOOT are 100% free of copyright encumbrances, trademark violations, and heavy multi-megabyte downloads.

## 1. Procedural Geometry & Materials (Original — MIT)

| Asset Category | Generator Module | Poly Budget (Low / High) | Notes |
|---|---|---|---|
| **Asphalt Road + Cracks + Patches + Chalk Lines** | `src/render/TextureAtlas.ts` | Plane 16 / 64 tris | 512 / 1024px procedural diffuse + roughness + bump canvas textures with tar seams, patched rectangles, oil stains, tire scuffs, faded chalk line toggle |
| **Sidewalk & Yellow/White Curbs** | `src/render/StreetRenderer.ts` | ~80 tris / map | Alternating `#e3b23c` / `#d8d5cc` painted curb blocks, chipped concrete wear |
| **Manhole Cover & Speed Bump (Dos d'âne)** | `src/render/StreetRenderer.ts` | ~60 tris | Cast-iron patterned manhole disc + striped asphalt bump |
| **Algerian Housing Block (HLM 6–7 floors)** | `src/maps/CiteDesBlocs.ts` + `TextureAtlas.ts` | ~1,400 tris (merged/instanced) | Continuous balconies, iron railings, warm lit windows, blue flickering TV windows, blinds, AC units, paraboles (satellite dishes), water tanks, shop shutters (*rideaux*) |
| **Laundry Lines (Vertex Wind Shader)** | `src/render/StreetRenderer.ts` | ~120 tris | Clothes shirts/towels/sheets swaying smoothly via GPU vertex shader (`uTime`), zero CPU cost |
| **Overhead Wires** | `src/render/StreetRenderer.ts` | ~180 tris | Catenary tube/line strips stretching diagonally across the sunset sky |
| **Mediterranean Trees (Ficus / Olive / Fig)** | `src/render/StreetRenderer.ts` | ~180–360 tris / tree | Instanced trunks + layered leaf clusters with custom vertex-shader wind sway |
| **Orange Sodium Street Lamps** | `src/render/StreetRenderer.ts` | ~90 tris / lamp | Curved pole, emissive sodium globe, additive volumetric light cone, insect specks on High |
| **Goal Markers (4 Styles)** | `src/render/StreetRenderer.ts` | ~30–120 tris | Limestone stones, red bricks, blue flip-flops (*claquettes*), school backpacks |
| **Algerian Vehicle Fleet (10 Models)** | `src/render/VehicleFactory.ts` | ~220–420 tris / vehicle | Dacia Sandero Stepway, Renault Master van, Fiat 500 (moving hero car + glow + motion streak), Renault 4, Peugeot 206, Peugeot 403 classic, Renault Symbol, Dacia Logan, Hyundai i10, Pickup truck. Procedural wilaya plates (`16`, `31`, `25`, `06`, `15`, `19`) |
| **Articulated Street Players** | `src/render/PlayerRig.ts` | ~950 / ~2,100 tris | Humanoid hierarchy (hips, spine, chest, head, eyes, mouth, hair/cap, L/R arms & legs, shoes/flip-flops), jersey texture generator with numbers/stripes/sweat/dirt masks |
| **Soccer Ball Variants** | `src/render/BallMesh.ts` | ~128 / ~320 tris | Classic worn leather pentagon canvas map, plastic neon ball, retro stitched brown leather, gold unlockable ball |
| **Ambient Life Props** | `src/render/StreetRenderer.ts` | ~160 tris | Trash bins, wooden crates, pallets, stray cat, bobbing pigeons, shop café table, grill smoke |
| **Sky Dome + Sunset + Stars + Sun Disc** | `src/render/SkyShader.ts` | ~256 tris | Custom GLSL Rayleigh-inspired dusk gradient, animated soft clouds, sun disc bloom halo, twinkling dusk stars |

## 2. Procedural WebAudio Library (Original — MIT)

Generated in real time with `src/audio/SoundEngine.ts`, `src/audio/AmbienceSystem.ts`, and `src/audio/MusicSequencer.ts` (zero download size, zero licensing issues). Synthesis techniques adapted from `iampopovich/OpenPitchbox/tools/gen_sfx.py` (MIT).

- Ball kicks (soft, hard, scuffed, volley, shot boom)
- Ball bounces per surface (asphalt, dirt, cobblestone, concrete, grass, puddle splash)
- Impacts (concrete wall slap, metal shutter clang, car hood/body bonk, stone post knock, net/backstop rustle)
- Footsteps, slide tackle asphalt scrape, whistle (optional classic match start/end)
- Crowd cheer swell, balcony clapping, groan on miss
- Traffic horn (classic Fiat/Renault beep-beep!), passing engine Doppler sweep
- Ambient beds (evening breeze, distant kids, pigeons, moped buzz, radio murmur, optional distant call-to-prayer synth drone OFF by default)
- Algerian dynamic soundtrack (mandole/guitar Hijaz motif + darbouka percussion)
- Short Darija callouts via synthesized formant bursts + optional Web Speech voice + subtitles toggle

## 3. Referenced External CC0 / MIT Packs (Design & Proportions Only)

| Source | Author | License | Usage |
|---|---|---|---|
| `Quaternius` Universal Base Characters / UAL1 & UAL2 / Downtown City MegaKit | Quaternius (`https://quaternius.com`) | CC0 1.0 | Studied humanoid rig hierarchy, hairstyle mix-and-match, modular facade atlas strategy. Heavy GLBs omitted to satisfy < 8s 4G mobile boot budget. |
| `OpenPitchbox` `assets/sfx` & `gen_sfx.py` | Alex Popov (`iampopovich`) | MIT | Studied deterministic SFX synthesis formulas (`thump`, `click`, `env_exp`). |
| `open-soccer` team kits | Modelence (`modelence/open-soccer`) | MIT | Referenced Algerian green/white kit palette (`#0a7a3b` / `#ffffff`); all player names & clubs are fictional neighborhood aliases to stay clean of licensing issues. |

## 4. Typography & UI Icons
- **Icons:** Inline crisp geometric SVG icons (zero external font/icon CDN requests, 100% offline!).
- **Fonts:** System geometric sans + Arabic system stack (`'Cairo', 'IBM Plex Sans Arabic', system-ui, 'Segoe UI', Tahoma, sans-serif`) for instant zero-CLS offline rendering without blocking 4G font downloads.
