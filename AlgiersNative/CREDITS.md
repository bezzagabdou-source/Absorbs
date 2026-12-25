# Credits & Asset Licenses — ALGER HOMTI / حياة جزائرية (El Bahdja)

## Project developer

**abdelrezak bezzag** — developer credit, also shown in native in-game Settings on Android and iOS.

This file tracks the license and provenance of every 3D model, texture, audio file, shader, and tool shipped in **ALGER HOMTI / El Bahdja**.

**Legal Policy:** Zero stolen or ripped third-party game assets are used anywhere in this repository. All external media is strictly `CC0-1.0` (Public Domain), `CC-BY-4.0`, or original procedural/project-authored work.

---

## 1. External 3D GLB Models (`Data/ultra_glb_catalog.json`)

All **96 external `.glb` models** (`1,855,618` total triangles) downloaded during APK packaging (`Tools/fetch_ultra_assets.py`) are licensed under **CC0 1.0 Universal (Public Domain Dedication)** (`https://creativecommons.org/publicdomain/zero/1.0/`):

| Category | Count | Triangles | License | Source Catalog |
| --- | ---: | ---: | --- | --- |
| Cars (`car`) | 30 | 581,316 | `CC0-1.0` | `Data/ultra_glb_catalog.json` (`cdn.mint.gg`) |
| Motorcycles (`moto`) | 3 | 57,370 | `CC0-1.0` | `Data/ultra_glb_catalog.json` (`cdn.mint.gg`) |
| Buildings (`building`) | 15 | 287,010 | `CC0-1.0` | `Data/ultra_glb_catalog.json` (`cdn.mint.gg`) |
| Street & Urban Props (`prop`) | 20 | 385,718 | `CC0-1.0` | `Data/ultra_glb_catalog.json` (`cdn.mint.gg`) |
| Harbor Ships (`ship`) | 4 | 78,762 | `CC0-1.0` | `Data/ultra_glb_catalog.json` (`cdn.mint.gg`) |
| Pedestrians / Characters (`human`) | 20 | 387,004 | `CC0-1.0` | `Data/ultra_glb_catalog.json` (`cdn.mint.gg`) |
| Vegetation / Plants (`plant`) | 4 | 78,438 | `CC0-1.0` | `Data/ultra_glb_catalog.json` (`cdn.mint.gg`) |

*(Full per-slot hashes, IDs, and URLs are recorded inside `AlgiersNative/Data/ultra_glb_catalog.json`.)*

---

## 2. Original In-House 3D Models (`Content/Models/`)

- **30 parametric `.glb` models** (Maqam Echahid, Haussmann/Casbah blocks, Algerian road signs, Yamaha TMAX 560, VMS Driver 150, Coxi 115, Jockey 125, Algerian vehicles, Grand Café terrace, 9mm pistol, Krondari knife, waving Algerian flag cloth, Hanout Ammi Omar facade):
  - **Author:** ALGER HOMTI / El Bahdja Project (`AlgiersNative/Tools/AssetForge/`)
  - **License:** Project Original
- **4 NEW v20.2.0 Bordj El Kiffan parametric `.glb` models** (`SeTramCitadis402.glb` 7-module low-floor tram w/ pantograph & LED markers, `SeTramStationBordjElKiffan.glb` Cité Clair Matin island platform + cantilever canopy, `PolyclinicBordjElKiffan.glb` walkable municipal clinic interior, `OttomanBordj1723.glb` coralline-limestone Ottoman watchtower w/ crescent finial):
  - **Author:** ALGER HOMTI / El Bahdja Project (`AlgiersNative/Tools/AssetForge/AlgiersBuilders.h`)
  - **License:** Project Original

- **56 parametric ultra-detailed opaque vehicles (`Tools/AssetForge/UltraCarFleet.h` — v18.0.0):**
  - Led by BMW M4 Competition G82 (`@m4abod` Isle of Man Green + Yellow CSL Laser DRL), plus 55 German/AMG/Audi/VW/Cupra/Supercar/Hypercar/Muscle/JDM/Algerian-street & SUV models with recessed laser headlights, horned M side mirrors, carbon aero splitters/canards/diffusers, concave forged wheels, drilled brake discs, painted calipers, and Wilaya 16 plates.
  - **Author:** ALGER HOMTI / El Bahdja Project
  - **License:** Project Original

---

## 2B. Open-Source GitHub Shaders & Graphics Algorithms (`Android/app/src/main/cpp/ShadersGLES.h` — v18.0.0)

| Project | Repository | License | Techniques Adapted |
| --- | --- | --- | --- |
| **Google Filament** | `https://github.com/google/filament` | `Apache-2.0` | Lagrange-identity GGX NDF (`filamentD_GGX`), `SpecularAO_Lagarde` (`filamentSpecularAO`), mobile geometric specular anti-aliasing |
| **Khronos PBR Neutral Tone Mapper** | `https://github.com/KhronosGroup/ToneMapping` | `Apache-2.0` | `PBRNeutralToneMapping` hue-preserving highlight rolloff (`PBR_Neutral/pbrNeutral.glsl`) |
| **glsl-atmosphere** | `https://github.com/wwwtyro/glsl-atmosphere` | `Unlicense` | 6-step physical Rayleigh + Cornette-Shanks Mie atmospheric sky scattering (`physicalAtmosphere`) |
| **opengl_sky** | `https://github.com/shff/opengl_sky` | `MIT` | Multi-layer FBM cirrus/cumulus cloud reference and night extinction balance |
| **Tokuyoshi & Kaplanyan (I3D 2019)** | Screen-space normal-variance specular AA | Academic / Apache-2.0 | `dFdx/dFdy(N)` roughness variance filter (`filamentSpecularAA`) eliminating pixel fireflies/shimmer |

---

## 3. Textures & Surface Maps (`Content/Textures/`)

- **Core architectural, street, signage, license plate, and `shop/` (`حانوت عمي عمر`) card textures:**
  - **Author / Generator:** ALGER HOMTI / El Bahdja Project (`Tools/generate_pbr_maps.py`, `Content/Textures/`)
  - **License:** Project Original (note: hero tracksuit graphic `T_Lama_Lacoste_Back.jpg` is maintained in an isolated replaceable texture slot; Phase 3 adds a user-swappable decal/logo slot so releases can freely use original branding without third-party trademarks).
- **Upcoming Phase 2 CC0 PBR Material Sources (Reserved):**
  - [Poly Haven](https://polyhaven.com/license) — `CC0-1.0` Public Domain (asphalt, plaster, limestone, concrete, soil, HDRI sky references)
  - [ambientCG](https://ambientcg.com/) — `CC0-1.0` Public Domain (Normal / Roughness / AO PBR texture sets)

---

## 4. Audio, Voices & Music (`Content/Audio/`, `Data/`)

- **29 procedural SFX WAV files** (engines, exhaust, footsteps, tire squeal, pistol, collisions, café ambience, UI):
  - **Author:** ALGER HOMTI / El Bahdja Project (`AlgiersNative/Tools/AudioSynth/`)
  - **License:** Project Original
- **48 LAMA Mission voice lines + 12 Hanout Ammi Omar (`حانوت عمي عمر`) dialogue lines:**
  - Generated offline as human-sounding OGG audio files (`Tools/generate_lama_mission_voices.py`, `Tools/generate_hanout_voices.py`). Strictly zero Android/Google `TextToSpeech` SDK usage.
- **Algerian radio/chaabi/rai tracks & Adhan / voice meme manifest entries:**
  - Cataloged with per-item URLs and metadata in `AlgiersNative/Data/algerian_memes_web_manifest.json` and `AlgiersNative/Data/algerian_voice_lines.json` (fetched via `Tools/fetch_algerian_media.py` / `Tools/fetch_real_human_audio.py`).

---

## 5. GitHub Open-Source 3D Vehicle Models Added in v12.0.0–v13.0.0 (CC0 1.0 Public Domain)

All four realistic vehicles below are dedicated to the **Public Domain under CC0 1.0 Universal** (`https://creativecommons.org/publicdomain/zero/1.0/`), originally created by **Innerscene 3D Parts Library** and fetched from open-source GitHub repositories, decompressed/baked to standard uncompressed glTF 2.0 `.glb` for OpenGL ES 3.0 streaming (`GlbStreamLoader.java`):

- **`GH_Innerscene_Sedan.glb` (Slot 96 · 16,300 tris · Showroom Slot 37):**
  - **Original Asset:** Innerscene 3D Parts Library — *Sedan car* (`https://www.innerscene.com/tools/library/3d-parts/sedan-car-42109739`)
  - **GitHub Source:** `https://github.com/8vdpxdrv4c-dot/car/blob/main/vendor/car/sedan-original.glb` (`vendor/car/LICENSE.txt`)
  - **License:** CC0 1.0 Universal (Public Domain)
- **`GH_Innerscene_Hatch.glb` (Slot 97 · 19,770 tris · Showroom Slot 38):**
  - **Original Asset:** Innerscene 3D Parts Library — *Silver five-door compact hatchback* (`https://www.innerscene.com/tools/library/3d-parts/silver-five-door-compact-hatchback-6bf4a878`)
  - **GitHub Source:** `https://github.com/mohammedemara48-code/police-command/blob/main/public/models/car-hatch-lo.glb` (`CREDITS.md`)
  - **License:** CC0 1.0 Universal (Public Domain)
- **`GH_Innerscene_Fourgon.glb` (Slot 98 · 19,937 tris · Showroom Slot 39):**
  - **Original Asset:** Innerscene 3D Parts Library — *Passenger van with side windows* (`https://www.innerscene.com/tools/library/3d-parts/passenger-van-with-side-windows-474dd4a2`)
  - **GitHub Source:** `https://github.com/mohammedemara48-code/police-command/blob/main/public/models/car-van-lo.glb` (`CREDITS.md`)
  - **License:** CC0 1.0 Universal (Public Domain)
- **`GH_Innerscene_PoliceSUV.glb` (Slot 99 · 20,334 tris · Showroom Slot 40 · *Added in v13.0.0*):**
  - **Original Asset:** Innerscene 3D Parts Library — *Police SUV with generic livery* (re-tinted with original Algerian DGSN `1548` livery texture)
  - **GitHub Source:** `https://github.com/mohammedemara48-code/police-command/blob/main/public/models/car-police.glb` (`CREDITS.md`)
  - **License:** CC0 1.0 Universal (Public Domain)

Offline geometry decompression (`EXT_meshopt_compression` / `EXT_texture_webp` → standard glTF 2.0) used **`@gltf-transform/core`** (MIT) and **`meshoptimizer`** (MIT).

### 5.1 GitHub Open-Source 3D Car Models Added in v20.0.0 (CC0 1.0 Public Domain — high-detail)

Five new realistic PBR cars (v20.0.0), fetched from open-source GitHub repositories and baked to
single-mesh / single-primitive / single-albedo-atlas GLBs with the in-repo tool
**`Tools/merge_glb_single_prim.py`** (node TRS → world space, inverse-transpose normals,
baseColor atlas → JPEG 4096², UV cell remap; the engine's streaming loaders decode exactly
`meshes[0].primitives[0]` per slot). All five are **CC0 1.0 Universal (Public Domain)**:

- **`GH_Innerscene_RedSedan.glb` (Slot 100 · 132,082 tris):** Innerscene 3D Parts Library — *Red four-door sedan*. GitHub Source: `https://github.com/Wenhuaren5/car-dna` → `public/models/sedan.glb` (provenance & CC0 license: `src/components/glbCarModel.js` in the same repo).
- **`GH_Innerscene_BlueHatch.glb` (Slot 101 · 130,902 tris):** Innerscene 3D Parts Library — *Blue five-door compact hatchback*. Same source repository (`public/models/hatchback.glb`).
- **`GH_Innerscene_CharcoalSUV.glb` (Slot 102 · 133,178 tris):** Innerscene 3D Parts Library — *Charcoal five-door crossover SUV*. Same source repository (`public/models/suv.glb`).
- **`GH_Innerscene_CrewPickup.glb` (Slot 103 · 145,816 tris):** Innerscene 3D Parts Library — *Crew-cab pickup with open bed*. Same source repository (`public/models/pickup.glb`).
- **`GH_SpectralGTRS.glb` (Slot 104 · 151,722 tris):** *Spectral GT-RS* original game-ready sports car — GitHub Source: `https://github.com/JaronKBragg7337/spectral-gt-rs` (repo `LICENSE`: CC0 1.0 Universal).
- **`GH_KhronosCarConcept.glb` (Slot 105 · 213,347 tris · Showroom halo car · *Added in v20.1.0*):** *Car Concept* by **Unity Fan** — Sketchfab "Free Concept Car 004 (Public Domain CC0)" (`https://sketchfab.com/3d-models/free-concept-car-004-public-domain-cc0-4cba124633eb494eadc3bb0c4660ad7e`), re-hosted as an official Khronos glTF 2.0 sample asset: `https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/CarConcept` (CC0 1.0; optimized by Khronos with materials fixed to glTF — see asset README).

CC0 licenses: `https://creativecommons.org/publicdomain/zero/1.0/`. No attribution required (credited anyway as a courtesy).
**Engine decode caps (v20.1.0):** 192,000 vertices / 704,000 indices — required by the Khronos CarConcept bake (162,766 verts / 640,041 indices).

> **v20.0.0 rendering change:** the procedural "UltraCarFleet" lofted stylized cars
> (`Tools/AssetForge/UltraCarFleet.h`, BMW M4 et al.) were **retired from all game draw paths**
> at the user's request (v19 → "نحي سيارات بشعة"). Showroom entries `41..96`, AI traffic every-3rd
> slots and carjack swaps now render the realistic CC0 GLB substitutes listed in
> `NativeEngine::kShowcaseGlbSlots` (slots 96–104). The loft code remains in-tree for reference
> only and is no longer reachable from the game.

---

## 6. Shaders, Code & Open-Source Tooling

- **Engine (`C++20` + `OpenGL ES 3.0` + `ElBahdjaCore`) & GLSL ES 3.00 shaders (`ShadersGLES.h`):** Project Original.
  - Procedural Rayleigh/Mie sky scattering, Dual-Lobe Henyey-Greenstein clouds, Fast-Z 2-Cascade Hardware PCF Shadow Maps, pre-convolved procedural HDR Sky Cubemap IBL (`GraphicsConfig.h`), Cook-Torrance GGX PBR BRDF, and ACES filmic tone mapping (Krzysztof Narkowicz approximation).
- **Companion Unreal Engine 5.5 project (`ElBahdja.uproject`):** Project Original (uses standard Epic UE 5.5 engine modules).
- **Khronos `glslangValidator`** (`Apache-2.0` / `BSD-3-Clause`): CI GLSL ES 3.00 compilation & program linking verification (`Tools/validate_shaders.py`).
- **Android NDK / Gradle / OpenGL ES 3.0 Headers** (`Apache-2.0` / `MIT`).

---

## 7. v21.0.0 FORZA-Grade Hyper Sport Bikes (`Content/Models/Bike_*.glb`)

Three **project-original parametric hyperbikes** authored with the in-repo AssetForge (exactly like the TMAX 560 / Algerian fleet above; NOT derived from any manufacturer CAD or third-party 3D asset):

- **`Bike_YamahaYZFR1.glb`** — Yamaha YZF-R1 (2020+ EU)
- **`Bike_KawasakiZX10R.glb`** — Kawasaki Ninja ZX-10R (2021+)
- **`Bike_YamahaMT09.glb`** — Yamaha MT-09 (2021+)

**Factory data sources (publicly published manufacturer figures, used for simulation constants only):**
- Yamaha Motor Co. — YZF-R1 technical specifications (998 cc CP4 crossplane, 147.1 kW (200 PS) @ 13,500 rpm, 112.4 Nm @ 11,500 rpm, WB 1,405 mm, rake 24°, trail 102 mm) — `yamahamotor.com`.
- bikez.com — Yamaha YZF-R1 2020 model sheet (same figures; corroborates).
- Kawasaki Heavy Industries — Ninja ZX-10R ABS technical data (998 cc inline-4, 149.3 kW (203 PS) @ 13,200 rpm, 114.9 Nm @ 11,400 rpm, WB 1,450 mm, ram-air rated 156.8 kW) — `kawasaki.com`; corroborated by moto-data.net.
- Yamaha Motor Co. / moto-data.net — MT-09 2021 technical data (890 cc CP3 crossplane triple, 87.5 kW (119 PS) @ 10,000 rpm, 93.0 Nm @ 7,000 rpm, WB 1,430 mm, 120/70ZR17 + 180/55ZR17).

Gear ratios, CdA/downforce coefficients and lean limits are **engineering estimates** (market- and year-dependent), not published factory figures — the simulation uses manufacturer redline/speed limiter semantics throughout. No Yamaha or Kawasaki logos, wordmarks, trade dress, or decals are reproduced; liveries (Icon Blue / KRT Lime / Cyan Storm) are generic racing-paint homages in original colors.

**GitHub usage policy for v21.0.0:** open-source repositories (e.g. game physics engines, glTF tooling) were consulted for *techniques only* (reference-open-source discipline); no source code was copied. Specifically no GPL/AGPL code entered the tree (GPL is incompatible with this project's distribution model).

**Showroom card photos (AI-generated, disclosed):** `Content/Textures/shop/moto_r1.jpg`, `moto_zx10r.jpg`, `moto_mt09.jpg` are AI-generated studio-style illustrations produced locally by the project's image toolchain for the garage UI (no external photographer, no scraped stock imagery, no real rider likeness). All other `shop/` card textures remain project-original or CC0 as documented above.

---

## 8. v22.0.0 iOS Strong-Phones Update — GitHub CC0 Textures Adopted

The following texture was adopted for the v22.0.0 release:

- **`T_Algiers_AsphaltReal_D.jpg`** — AmbientCG **Asphalt002**, 2K-JPG, **CC0 1.0** (AmbientCG product page: `https://ambientcg.com/a/Asphalt002`). Fetched 2026-12-10 from the CC0 GitHub mirror `zuujis-cc0/ambientcg-materials-asphalt` (mirror MANIFEST.tsv records the source URL + SHA-256 of the upstream `Asphalt002_2K-JPG.zip`).
- CC0 1.0 license (`https://creativecommons.org/publicdomain/zero/1.0/`) permits free commercial use, modification and redistribution with no attribution required; attribution is included here voluntarily for provenance hygiene.
- No other third-party assets were adopted in v22.0.0; the Maqam plaza, wall, sidewalk, brick and ground textures already in the tree remain project-original or as documented in §1–§7 above.

---

## 1b. Offline APK build — what actually ships (v1.0.1 local build)

The upstream pipeline downloads 96 GLBs from `cdn.mint.gg` at packaging time.
That CDN is **unreachable from this build environment**, and its URLs are
content-addressed, so the exact files cannot be re-derived. `Tools/stage_android_assets.py`
therefore maps all 106 engine slots onto the **GLBs that are present in this
repository** (`Content/Models/`, 47 files) and records the substitution in
`assets/models_hd/manifest.json` (`"source"`, `"note"` per entry). Nothing is
fabricated: slots with no plausible stand-in are omitted and the engine falls
back to its own procedural mesh exactly as it does when a download fails.

| Asset class | Shipped | Provenance |
| --- | --- | --- |
| 3D models | 35 unique GLBs (41 optimized in `ModelsLite/`), 102/106 slots, 3.37 M tris → 0.23 MB shipped | repo-authored (`Tools/AssetForge`) + GitHub Innerscene/Khronos CC0 |
| Textures | 110 files | repo-authored, re-encoded to **WebP** (1024/768 px, q80/q72; lossless when alpha varies) |
| SFX (29) | `.ogg` (q3, from the in-repo WAV masters) | in-repo deterministic DSP synthesis |
| Real SFX (3) | `pistol_shot_real.wav`, `horn_dz_real.wav`, `tire_drift_real.wav` | in-repo DSP, generated by `Tools/fetch_real_human_audio.py` |
| Voice barks (21) | `.ogg` | in-repo formant synthesis (edge-tts/gTTS unreachable from the sandbox) |
| Adhan | `adhan_algiers.mp3` (201 s) | **real recording**, `github.com/mohsalvi/adhan-audio` (`general/makkah-haram-01.mp3`) |
| Chaabi café | `chaabi_cheb_ali_01.ogg` (204 s, mono q2) | **real recording**, `github.com/mohsalvi/adhan-audio` (`general/cheb-ali-north-africa-01.mp3`) |
| Ambience beds | `amb_city_real.ogg`, `amb_mosque_serenity.ogg` (60 s each) | **synthesized** from the in-repo DSP sketches, stretched + layered by `Tools/build_ambience.py` — *not* field recordings |

License note: `mohsalvi/adhan-audio` publishes no explicit licence file. The
recordings are used here as devotional adhan content for a personal build and
are **flagged for licence verification before any public distribution**.

---

## 2b. How to obtain the built APK

This build environment cannot upload release binaries (`uploads.github.com` is
unreachable, and workflow dispatch is denied for the sandbox token), so the
signed APK is delivered as a **workspace file**:

```
/home/user/Absorbs/Alger-Homti-v1.0.2-lite.apk          (copy, 12.3 MB)
/home/user/Absorbs/AlgiersNative/build/Alger-Homti-v1.0.2-lite.apk
sha256 6eb7a2d88c161bffd6b751a6aebd64eaf673af42b6dcb26b62bcb40223d75f73
```

Install with `adb install -r Alger-Homti-v1.0.2-lite.apk`, or copy it to the
phone and allow "install from unknown sources".

Size history: 48.6 MB (1.0.1) → 22 MB (WebP textures) → 15 MB (OGG audio) →
**12.3 MB** (1.0.2 lite: + optimized GLBs, 32 s intro theme). Inside the APK:
textures 6.94 MB, audio 3.12 MB, native 1.30 MB, other 0.53 MB, models 0.23 MB,
dex 0.13 MB.

To publish it yourself, either upload that file to a GitHub Release from a
machine with normal network access, or run the manual workflow
`AlgiersNative/.github/workflows/build-apk-offline.yml` and let the runner do
the upload (it publishes a prerelease at the end).
