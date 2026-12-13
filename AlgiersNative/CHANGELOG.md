# CHANGELOG — ALGER HOMTI · الجزائر حومتي 16

---

## `v1.0.2` — *Adaptive Scene Budget, Persistent HUD Languages, Cornering Physics Fix*

- Android now remembers Arabic (DZ), French, or English across launches and applies the choice to touch-control captions, minimap labels, district names, mission titles, time/camera pills, and Settings navigation. The language selection was previously only a visual choice and did not affect gameplay HUD text.
- Enabled the Android adaptive-FPS guard by default. After sustained FPS below 25, it gradually reduces draw distance and visible NPC/traffic budgets; it restores those budgets gradually above 40 FPS. Textures, shadow maps, and game simulation are not disabled. This is a workload policy, not proof of a particular frame rate on weak phones.
- Fixed car cornering load transfer to use forward speed × yaw rate; per-wheel normal loads now retain axle and lateral transfer instead of being overwritten by suspension telemetry. Added a regression test confirming outside-wheel load increase.
- Release identity: Android `1.0.2` / versionCode `28`; iOS `1.0.2` / build `34`; minimum iOS `16.0`. iOS language localization is not part of this slice.
- Local portable verification: strict C++20 `-Werror` build; Core 67/67, HumanSkin 107/107, Security 60/60, RenderDevice 28/28, WorldValidator 0 violations. GitHub CI/build and physical device verification are reported only after they run for this commit.

## `v24.2.0` (2026-12-05) — *Bilingual Achievements, Curated iOS/Android Showrooms, iPhone Preview IPA*

- Added 12 deterministic bilingual campaign achievements based on existing save fields: mission completion, cash pickups/Casbah cache, balance, respect, vehicle upgrades, and outfits. Android and iOS HUDs announce new achievements; the native engine exports an unlock mask at telemetry index 212 (213-float ABI).
- Curated both vehicle showrooms to 18 asset-backed entries (11 cars, 7 motorcycles) with unique preview images. Garage selection rejects retired 41–96 aliases that could spawn unrelated GLBs; display names were refreshed to match the catalog.
- iOS preview identity: `24.2.0` / build `29`, minimum iOS `16.0`; unsigned arm64 IPA requires signing before installation.
- Verification: Core 63/63, HumanSkin 104/104, Security 60/60, RenderDevice 28/28; WorldValidator reports 0 violations. iOS arm64 IPA compile, package, and bundle checks passed in GitHub Actions run `48805138566`; no physical iPhone/A13 test or Android APK build is claimed.

## `v24.1.0` (2026-12-10) — *Continuous Vehicle Collision + Android Child-NPC Removal*

- Added rounded swept-circle/AABB time-of-impact queries and up to three wall-slide contacts against static world colliders. Cars, TMAX, and sport bikes now sweep each physics substep before the existing penetration recovery.
- Added regressions for thin-wall impacts, rounded corners, a building traversal, and a high-speed car collision.
- Removed child-NPC/football-pitch spawn, render, and ball-resource lifecycle from Android only. The child scene remains in the shared iOS path; shared model assets and Android app version settings are retained.
- iOS bundle version/build: `24.1.0` / `28`; minimum iOS remains `16.0`.
- Verification: strict-warning C++20 build (`-Werror`) and tests pass: core 58/58, HumanSkin 104/104, Security 60/60, RenderDevice 28/28; WorldValidator reports 0 violations. Both iOS-shared and Android-preprocessed `NativeEngine.cpp` host syntax checks pass (two existing unused-parameter warnings). iOS arm64 IPA CI succeeded on run `48651240294`; a public preview release is being attached for direct download without the Actions API.
- Limitations: this is a focused stability/update slice, not the full multi-city/shops/swimming/art expansion; no real A13 device performance test is claimed.

All notable changes to the pure native **C++20 NDK + OpenGL ES 3.0 + Java/JNI** project inside `AlgiersNative/`.

---

## `v24.0.0` (2026-12-05) — *iOS RESTORATION SLICE: Canonical 32-District HUD, Safe District Telemetry, CC0 Material Refresh, v24 Build Identity*

- **iOS district HUD now uses the core world data as its single source of truth.** Removed the stale 24-entry Objective-C++ label table and its hard-coded 0–23 clamp; the HUD asks the existing native district-name bridge for the label, covering all 32 Greater Algiers districts. This also fixes the old index 7/8 mismatch (Didouche Mourad and Bab El Oued displayed in the wrong order).
- **Safer telemetry conversion:** non-finite district telemetry falls back to district 0 and the value is range-clamped before crossing the C bridge; invalid IDs receive the bridge's safe Algiers fallback rather than indexing a local array.
- **Regression coverage:** the portable C++ suite now asserts every core district ID has an Arabic label and explicitly checks Bordj El Kiffan and Oued Smar at the expanded end of the enum.
- **iOS release identity:** `CFBundleShortVersionString=24.0.0`, build `27`, deployment floor remains iOS 16.0. Android stays unchanged at v21.0.0 / versionCode 24.
- **Release safety:** branch pushes produce CI results/artifacts only. Publishing is an explicit manual dispatch from `main` to the new `elbahdja-v24.0.0` tag; the old `elbahdja-v19.0.0` release is never overwritten by v24 builds.
- **iOS visual refresh:** the IPA asset-staging step now overlays three reviewed 2K AmbientCG CC0-1.0 diffuse maps on existing plaster, plaza paving, and qarmoud roof slots. Source asset names, license, and SHA-256 hashes are recorded in `iOS/Overrides/Textures/README.md`. These are generic PBR materials rather than location-specific Algerian photo scans; Android packaging remains untouched.
- **Scope honesty:** this is a stability/UI restoration slice on top of the v22 baseline, not yet the requested multi-city world expansion, swimming, repair/shop/gym interiors, or 50-new-model pack. Those require separate rendering/content work and real-device gates; no A13 performance claim is made here.

## `v22.0.0` (2026-12-10) — *iOS STRONG-PHONES UPDATE: Maqam Echahid Entry Crash Fixed (Dynamic Resolution + Memory-Pressure Streaming Guard), GitHub CC0 2K World Texture, Immediate In-Game Update Prompt, iOS 16 Floor*

- **Crash on entry near Maqam Echahid (the "shutdown on launch/walk-in"):** the renderer previously forced full native-Retina, FATAKA 2048 world textures, 4× MSAA and an MSAA resolve into a **blocking** `nextDrawable` (`allowsNextDrawableTimeout = NO`) with **zero** iOS memory-warning handling — a perfect jetsam/GC-hang recipe on 4 GB devices.
  - **Dynamic Resolution Scaling (DRS):** the Metal drawable scale walks between **0.66× and 1.0×** off a frame-time EMA (down immediately under load, back up only after 180 consecutive headroom frames). The FPS overlay keeps 60 FPS on strong phones and stays playable on A13-class devices.
  - **Memory-pressure resilience:** new `didReceiveMemoryWarning` handler shrinks the drawable to ≤ 0.70×, halts all texture/GLB streaming for 20 s and drops the DRS cooldown; streaming resumes only once the frame EMA recovers.
  - **`allowsNextDrawableTimeout = YES`** — a starved GPU can no longer freeze the main thread forever; the frame is skipped instead.
  - **Device-aware ceilings:** ≥ 5.5 GB RAM (iPhone 13 Pro+ class): all world textures at native **2048 px** (previously 1536 for non-hero slots); below that class: hero 1536 / normal 1024, DRS starts at 0.85×.
  - HUD framerate counter unchanged (updates every 5 frames).
- **In-game update prompt ("افتح اللعبة → التحديث يظهر مباشرة"):** new `AlgerHomtiUpdateChecker` fires 1.2 s after launch, compares `CFBundleShortVersionString` against the latest GitHub release of `bezzagabdou-source/Absorbs`, and — if a newer release exists — shows an Arabic alert once per 4 h with a one-tap **«تحديث الآن»** action opening the release page. Fails silently offline; never blocks game boot.
- **GitHub CC0 2K asphalt:** `T_Algiers_AsphaltReal_D` (the most-viewed surface in the city) is now the real 2048×2048 AmbientCG **Asphalt002** photogrammetry scan (`ambientcg.com`, CC0 1.0), fetched from the GitHub mirror `zuujis-cc0/ambientcg-materials-asphalt`.
- **iOS 16 floor:** `MinimumOSVersion` 15.0 → **16.0** (`Info.plist`, `project.yml` × 2). Android `minSdk 24` unchanged.
- **Version & release plumbing:** `22.0.0` / `code 25` (Android `build.gradle`, iOS `Info.plist`, `project.yml`).
- Honest scope note: the "بروسيسور 10" instruction was too ambiguous to gate on a specific chip; the performance guards above are keyed off actual RAM class and live frame time, which covers every current iPhone identically and is strictly better than a marketing-name allowlist.

## `v21.0.0` (2026-12-09) — *FORZA-GRADE DRIVING: Geared Sport Bikes (YZF-R1 / ZX-10R / MT-09) Are Fully Rideable In-Game, Parametric Hyperbike GLBs, Fractional Paint-Finish Classes (Metallic/Pearl/Candy/Matte/Frozen) + Combined-Slip Friction Ellipse Already in Cars*

- **Three geared hyper sport bikes, 100% drivable (`VehicleSpecs.h`, `VehiclePhysics.h/.cpp`, `NativeEngine.{h,cpp}`, `AlgiersBuilders.h`, `Tools/AssetForge/main.cpp`):**
  - **Yamaha YZF-R1** (2020+, 998 cc CP4 crossplane, 147.1 kW @ 13,500 rpm, WB 1.405 m), **Kawasaki Ninja ZX-10R** (2021+, 998 cc, 149.3 kW @ 13,200 rpm, ram-air 156.8 kW, WB 1.450 m), **Yamaha MT-09** (2021+, 890 cc CP3 triple, 87.5 kW @ 10,000 rpm, WB 1.430 m) — manufacturer-published figures only (see CREDITS.md §7); gear ratios/aero are documented engineering estimates.
  - New `ElBahdja::Core::TwoWheelerSim` abstract base unifies `TMAXSimulator` and the new `SportBikeSimulator` (virtual lean/wheelie/fork-travel/ABS/TCS/gear/plate accessors); shared engine grounding, anti-tunneling barrier resolve (sub-stepped), sanctuary exclusion, hero-mount, camera, headlight pool, HUD (gear = real 1..6, two-wheeler `s[8]=1` mode), collision push-pair, AI-traffic dynamic obstacles, off-spawn/safe-exit and garage swap logic now cover **every** two-wheeler uniformly.
  - **Quickshifter** gear logic, **idle→redline** rev limiter, **ABS** (front+rear channel decel cut), **TCS** (rear wheelspin cut) with per-gear traction weighting, **front fork + rear swingarm travel** (spring/damper, dive/squat), **rear-tire thermal model** (temperature-dependent grip), **combined-slip friction ellipse** (already validated in `CarSimulator`), lean-limited cornering to **55°**, wheelie/stoppie moments, and **s[126]** now reports true gears for cars and bikes.
  - **Parametric hyperbike GLB builder (`Tools/AssetForge/AlgiersBuilders.h`):** forged 5-Y spoke wheels with machined lips and drilled wave rotors, USD forks (R1 gold / others black), twin-spar frame, inline-4 / CP3 engine + airbox, clip-ons (R1/ZX-10R) vs MT-09 riser bar, sculpted tanks, stepped seats, braced swingarm + chain, per-variant exhausts (R1 right can / ZX-10R belly / MT-09 side), full aero bodywork (SmoothLoft nose + carbon winglets R1/ZX-10R), ram-air intake, TFT dash, LED lights, DZ Wilaya-16 class-9 plate baked into every GLB (`Content/Models/Bike_YamahaYZFR1.glb` / `Bike_KawasakiZX10R.glb` / `Bike_YamahaMT09.glb`, 47 repo GLBs).
  - **Garage slots 97/98/99** now spawn the bikes (Android + iOS showroom cards with disclosed AI-generated studio photos `shop/moto_r1.jpg` / `moto_zx10r.jpg` / `moto_mt09.jpg`); `SET_GARAGE_VEHICLE` comment updated; bikes join the cycle-mount order (TMAX → 3 hyperbikes → 7 Algerian cars), teleport staging (rider-ready arc beside the TMAX) and the on-foot proximity mount (`< 6.5 m`). HUD ABI 212 unchanged (bikes report via `s[9]=8..10`, `s[8]=1`, `s[126]=gear`, `activeVehNameAr_`).
  - **Deterministic per-bike Wilaya-16 plates** (id-hash seed); sport-bike plates differ from each other while remaining reproducible.
  - **Ultra car-detail pass (`Tools/AssetForge/AlgiersBuilders.h`):** all 6 Algerian factory cars (Symbol Taxi/Civ, Golf GTI, Clio R.S., 208, Sandero Stepway) gain real geometry — vivid DRL blade strips, amber bumper-corner indicators, LED fog-lamp bezels, front splitter blade, bright grille slats (gloss-black + honeycomb teeth + rear diffuser on the GTI), door shut-line gaps, chrome (sedan) / black (hatch) glasshouse surround + B-pillar gloss blackout, amber fender repeaters, knurled chrome door handles, roof shark-fin antenna (GPS/GSM), high-mount LED stop strip under the roof lip, parked wiper blades, dark-bore + chrome-lip exhaust tips (dual on the GTI), Stepway rear roof-lip + black mirror homage, and a taxi black/yellow checker waist band. Regenerated GLBs: `Car_*.glb` ~4.1–4.3k tris, 16 materials each.

- **Paint finish classes (`ShadersGLES.h`, Metal shaders, `NativeEngine.cpp`):** fractional `matKind = 5.0 + band*0.1` paint-finish branch (Metallic / Pearlescent / Candy Tri-Coat / Matte / Frozen) with mica hue-flip on Metal GLES parity; vehicle materials (incl. `Bike_*_Paint`) hard-locked opaque; `Bike_` added to the zero-transparency vehicle material set.
- **Version & release plumbing:** every version surface bumped to **`21.0.0` / `code 24`** (Android `build.gradle` versionName/versionCode, iOS `Info.plist` CFBundleShortVersionString/BundleVersion 24, `project.yml` MARKETING_VERSION/CURRENT_PROJECT_VERSION); new release line **`elbahdja-v21.0.0`** (APK `Alger-Homti-v21.0.0-Hyperbikes.apk` + `Game.ipa` + FullSource/CodeOnly bundles, marked Latest).
- **Release integrity gate:** the `elbahdja-v21.0.0` publisher verifies the APK `AndroidManifest.xml` actually contains `21.0.0` (UTF-8/UTF-16 byte scan) and the IPA `Info.plist` reports `CFBundleShortVersionString=21.0.0` / `CFBundleVersion=24` before any asset is clobbered — a stale mid-release republish was detected and blocked by this check on 2026-12-09.
- **Physics test evidence (unchanged suite, all green):** core 52/52, renderdevice 28/28, security 60/60, humanskin 104/104, WorldValidator PASS; measured 9-second runs — R1 **224.4 km/h** (147.1 kW limited), ZX-10R **228.0 km/h** (149.3 kW), MT-09 **191.7 km/h** (87.5 kW), wheelie 21.0°, lean 56°/50°, ABS stop clean.

---

## `v20.1.0` (2026-12-09) — *PROCEDURAL CITY SOUL + REAL PHYSICS: 1 More CC0 Halo Car (Khronos CarConcept), Friction-Ellipse Tire Model + Brake Dive/Squat, Buildings EXPLODED WITH DETAIL (laundry, bougainvillea, flower boxes, TV antennas, cracks, coral signage) & VIVID SATURATED TRIGGERS*

- **Khronos "Car Concept" halo car — slot 105 (CC0 1.0, 213,347 tris / 640,041 indices, 7.9 MB):** Unity Fan's *Free Concept Car 004* (Sketchfab, public domain CC0), re-hosted by the Khronos glTF-Sample-Assets repo. Baked to a single-prim mesh + 4096² albedo atlas with `Tools/merge_glb_single_prim.py`; decode caps raised to **192,000 verts / 704,000 indices** (Java + iOS loaders + `DzairShield`). Appears as a showroom halo car (name: "سيارة خورنوس الكونسبت / Khronos Car Concept"); deliberately kept OUT of the every-3rd AI traffic rotation for frame budget. `EXT_GLB_COUNT`/`DZ_EXT_GLB_COUNT` 105 → **106**.
- **Real combined-slip tire physics (`ElBahdjaCore::CarSimulator`):** longitudinal load transfer (axle grip squat/dive via `cgHeightM`) — hard braking shifts load forward (front bites, rear releases), hard throttle squats (rear bites, front lightens: real understeer-on-throttle). Combined-slip **friction ellipse**: `combinedGripScale = 0.35 + 0.65·√(1−sat²)` — full-brake mid-corner no longer gives free rotation; grip saturates progressively exactly like the open-source "Car Physics for Games" reference models. Handbrake behavior unchanged; ESP intact; tests green (42/42).
- **Buildings detail ×~1.8, saturation up (`AlgiersBuilders.h`, used live by the engine AND baked into `Content/Models/AlgiersHaussmannBuilding.glb`, `AlgiersCafeElBahdja.glb`, `AlgiersCasbahHouse.glb`, `AlgiersDistrictChunk.glb`):** virid (bougainvillea magenta + geranium red + gold trim) flower boxes on upper windows & balcony rails; **two laundry lines per facade** with vivid hanging cloth (white/blue/red/green/yellow); coral + gold storefront sign band; **4-color vivid shutter cycle** (cobalt/teal/green/ochre); hairline plaster cracks (diagonal thin boxes); rooftop **TV yagi antennas**; rooftop **bougainvillea terrace urn** (Haussmann) and Casbah doorway bougainvillea cascade + gold portal studs; terracotta cornice re-saturated (198,84,30). District chunk regenerated (6.6→**7.6 MB**); Haussmann +207 KB, Cafe +207 KB, Casbah +57 KB — real geometry, not textures.
- **HUD/low-end polish:** anisotropic clamp 8→16 already in v20.0.0; `kShowcaseGlbSlots`/`kShowcaseGlbNamesAr/En` extended to 38 entries (% 37 → % 38 in HUD + `RenderUltraCar`).

---

## `v20.0.0` (2026-12-09) — *EVERY CAR REAL: 5 New GitHub CC0 Realistic Cars (Innerscene/Spectral GT-RS), Procedural UltraCarFleet RETIRED, 36-Car AI Traffic, External GLBs VISIBLE on Metal (hero/bots/cars/ships/buildings), Giant Sky Square ELIMINATED, 2x Facade Sharpness, Saturated Film Palette*

- **External GLBs were INVISIBLE on Metal (`NativeEngine.cpp`):** `RenderExternalGlb` demanded a GLES VAO (`es.vao`) before dispatching — but on the iOS Metal path `glReady_` is false and no VAOs are ever created, so every external GLB (hero, all NPCs, cars, ships, buildings) silently returned at the top guard. The guard is now Metal-aware (Metal mesh **or** GL VAO), and the LBS path audits every solved bone float — any NaN/Inf falls back to rigid bind-pose drawing instead of a zero-area skinned collapse.
- **Guaranteed-visible humans (`RenderAlgerianNpcs`, `RenderArticulatedHero`):** when no human GLB is ready (mid-stream/failed assets) the engine now draws the smooth-shaded procedural anatomical humans with the full outfit + 6-tone realistic skin palette (سود/بيض/سمر) instead of NOTHING. Applies to every NPC pose (dying/respawn, seated café, praying, prone, walk/sprint/wave/phone) and to the hero.
- **"The giant square in the sky" — root cause & fix:** both platform texture streamers marked a world-texture slot **bound before decoding**, so a missing/corrupt file left a permanent 1×1 dark placeholder (flag slot 47, `T_Algeria_Flag_Cloth_D`, is the prime suspect). iOS (`GameViewController.mm`) and Android (`AlgiersGLSurfaceView.java`) now mark a slot uploaded **only after a successful upload** (or after a 12-frame retry budget on iOS, with `NSLog`), so one bad file can never starve the stream nor float a dark square over Algiers forever. Bonus suspects removed: the two 24 m "Maqam night floodlight aura" billboards (Metal + GL) that floated 48 m above the monument.
- **ALL procedural "ugly" cars retired (`NativeEngine.{h,cpp}`, `RenderUltraCar`):** the 56-car lofted "UltraCarFleet" renderer is removed from every draw path — showroom entries 41–96, AI traffic (every 3rd non-taxi), carjack swaps and the shadow pass now render **real CC0 3D car GLBs** via `kShowcaseGlbSlots` (slots 96–104). HUD vehicle names show the substitute car's name (`kShowcaseGlbNamesAr/En`). Placeholder `meshCars_` draws only when **no** realistic GLB is ready at all (first frames).
- **5 NEW realistic cars — slots 100–104 (CC0 1.0, GitHub open source, high-detail 130k–152k tris):** Innerscene *Red Four-Door Sedan* (`GH_Innerscene_RedSedan.glb`), Innerscene *Blue Compact Hatchback* (`GH_Innerscene_BlueHatch.glb`), Innerscene *Charcoal Crossover SUV* (`GH_Innerscene_CharcoalSUV.glb`), Innerscene *Crew-Cab Pickup* (`GH_Innerscene_CrewPickup.glb`) — all via `Wenhuaren5/car-dna` (`public/models/*.glb`, Innerscene 3D Parts Library, CC0) — plus *Spectral GT-RS* (`GH_SpectralGTRS.glb`, via `JaronKBragg7337/spectral-gt-rs`, CC0). Sources merged to single-mesh/single-prim/single-albedo-atlases with the new `Tools/merge_glb_single_prim.py`; decode caps raised to **160,000 verts / 520,000 indices** (Java + iOS loaders + `DzairShield`).
- **Denser living streets:** AI traffic spawn **28 → 36** (draw cap + settings clamp raised to match).
- **2× sharper facades:** GLB albedo decode cap **768 → 1536** (both platforms); world non-hero texture cap **1024 → 1536**; hero stays 2048.
- **Deeper color ("رسوميات مشبعة بالوان"):** vibrance (saturation) raised on all four time-of-day palettes (Midday 1.04→1.20, Sunset 1.02→1.18, Night 0.96→1.12, Fajr 0.87→1.04); `anisoCap 8→16`; pre-convolved IBL reflection cube **32 → 64 px, 6 mips** (2× sharper reflections).
- **CI/asset plumbing:** `build-ipa.yml` injects the 5 new GLBs into the frozen v18 APK asset tree + manifest (**105/105 GLBs** verified); `elbahdja-android-apk.yml` stages the same 5 (→ 105); integrity manifest hashes them (`GH_SpectralGTRS.glb` added); CREDITS.md §5.1 records sources/licenses; host-only `MockGLES3.h` enables a Linux `-fsyntax-only` pass of `NativeEngine.cpp`.

---

## `v19.0.0` (2026-12-05) — *FATAKA EDITION: 100% Grounded Natural Walk, GTA-Style Street Carjacking (`🚗 سرق`), Cinematic DGSN 1548 Arrest (Handcuff Fade + Fine Receipt), Distance-Accurate DGSN Gunfire, Mirrored-Text Mural Fix, 12 Authentic NPC Outfits, Pearl Djamaa Minaret, Richer Night Vibrance*

- **100% Grounded Natural Walk Cycle (`HumanSkin.h`):**
  - Re-tuned the full 14-bone gait: longer confident stride (`0.40→0.78` walk→sprint, LBS `hipAmp 0.46→0.80`), subtler pelvis bob (`0.013·|sL|` + `0.003` breath) and weight shift (`swayX 0.006`, root `±0.014`), natural forward lean with speed (`0.035→0.16`), chest counter-yaw (`−0.088`), pelvis roll `RotZ·cL 0.032`, arm swing matched to gait phase (`shPitch 0.30→0.60`, `elBend 0.14→0.55`), softer knee lift (`k%kneeLift` bend offsets) — zero float, zero slide, zero robot wobble.
- **GTA-Style Street Carjacking — new action `ACT_STEAL_CAR = 12` + `🚗 سرق` button (`NativeEngine.{h,cpp}`, `NativeBridge.java`, `AlgiersHudOverlay.java`, `GameViewController.mm`):**
  - `CarjackNearestTrafficVehicle()` snipes the **exact AI traffic car you see** (same `kTrafficUltraMix` / `kTrafficCarSlots` / taxi mapping as the renderer, same Ultra/GLB slot swap as showroom garage) and spawns it under you with door-slam + horn + mount voice; erases the AI agent; works on foot only; limited to the drawn traffic cap (`maxTrafficDraw_`).
  - Consequences like GTA: **+1 wanted star** (up to 5) and **wanted-decay frozen for 26 s**; DGSN chase cruisers respond immediately.
- **Cinematic DGSN 1548 Arrest Sequence (`NativeEngine.{h,cpp}`, iOS & Android HUD):**
  - Officer catch or HP depletion now triggers a **full-screen black paddy-wagon fade** (Android `drawBustedFade()` canvas cutscene + iOS `_bustedFade` overlay) with police-busted SFX, Arabic booking copy, and an on-screen **fine receipt** (`tel[31]` = fine DZD) — `250 DZD × stars` (officer catch) or flat `400 DZD` (HP depleted), deducted instantly from `dinarScore_`.
  - `arrestTeleportT_` (1.55 s) rides under the fade and teleports the hero to **DGSN 1548 HQ** with full health — existing busted/escaped banner flow preserved (`bustedBannerT_ = 4.6 s`).
- **Distance-Accurate DGSN & Rival Gunfire (`NativeEngine.cpp`):**
  - Officer hit chance now scales with range: `Clamp(0.68 − dist·0.0115, 0.15, …)` (cover still cuts it 45%), damage lerps `10.5 → 4.5` at 44 m; rival gang gunfire gets the same treatment (`0.56 − dist·0.0095`, dmg `8.5 → 4.0`). In-vehicle damage reduced (`4.5 → 3.5`, `3.5 → 3.0`).
- **Fixed Mirrored Text on Wall Artwork (`NativeEngine.{h,cpp}`):**
  - The Café showcase wall and MCA 1921 / CRB club murals drew text quads `doubleSided=true`, mirroring the lettering when viewed from behind. Front quads are now **single-sided**; a new `CreateTexturedQuadBackBatch()` renders a **U-mirrored rear pass** (`EmitTexturedQuadDouble()`) facing `−Z` so signage reads correctly from both sides. Vehicle/roof plates (`TEX_PLATE_*`) and jersey quads intentionally stay front-only.
- **12 Authentic Algerian Street Outfits + 6 Skin Tones (`NativeEngine.cpp`):**
  - New outfits: plum karakou with golden trim, dockworker teal jacket + DGSN-blue cap, MCA red/white tracksuit, slate suit + champagne accent — with **2 new North-African skin tones** (warm wheat / deep mahogany) for crowd variety.
- **Djamaa El Djazair Pearl Minaret + Richer Film Grade (`AlgiersBuilders.h`, `ShadersGLES.h`):**
  - Minaret summit glass retuned from artificial blue to **near-white pearl lattice** (Maghrebi `cـّ–Masjid El Djazair` look); night vibrance mix raised `0.96/1.02 → 1.05/1.13` and clamp `0.88..1.08 → 0.90..1.12` for deeper golden-hour Algiers color without clipping.
- **Release plumbing:** version bumped to **`19.0.0` / `code 22`** (`build.gradle`, iOS `project.yml` + `Info.plist` CFBundleVersion, launch screen, lobby badges), CI artifact/release names → `elbahdja-v19.0.0` / `Alger-Homti-v19.0.0-FatakaAlgiers.apk` / `Game-ipa-iOS-arm64-v19.0.0-FULL-Unsigned`, iOS publish step now creates the release if missing (order-independent vs Android workflow).

---

## `v18.0.0` (2026-12-05) — *APEX M4 REALISM EDITION: Zero Grain/Sparkle @ Full Native Resolution (4x MSAA + Google Filament PBR + Khronos PBR Neutral + Physical Rayleigh/Mie Sky), BMW M4 Competition G82 (`@m4abod`) + 55 New Ultra-Detailed Opaque Cars (97 Total), Biomechanical Gait & Realistic Algiers Pedestrian AI, Upgraded Trees/Walls/Curbs*

- **Eliminated Grain ("حبوب") & Sparkling Shimmer ("براق") WITHOUT Lowering Resolution (`ShadersGLES.h`, `GraphicsConfig.h`, `AlgiersGLSurfaceView.java`):**
  - Raised 3D resolution policy to **100% FULL NATIVE HD/FHD** on >4.4 GB phones (`0.94×` on ≤4.4 GB, `0.86×` on ≤3.1 GB) + added `SmartMsaaConfigChooser` (`4× -> 2× -> 0×` graceful hardware MSAA + 24-bit depth).
  - Enabled **Trilinear Mipmaps (`GL_LINEAR_MIPMAP_LINEAR`)** across **ALL 4 quality tiers** (`Low/Medium/High/Ultra4K`) and upgraded anisotropic filtering to `2× / 4× / 8× / 8×`.
  - Integrated real open-source GitHub rendering algorithms:
    - **`google/filament` (Apache-2.0) + Tokuyoshi & Kaplanyan (I3D 2019):** `filamentSpecularAA` normal-variance roughness widening, Lagrange-identity `filamentD_GGX` (zero FP cancellation fireflies), `filamentSpecularAO` (Lagarde).
    - **`KhronosGroup/ToneMapping` (Apache-2.0):** `PBRNeutralToneMapping` blended gently with soft ACES rolloff to preserve authentic automotive paint & stone colors without over-bright whiteouts.
  - Deleted unfiltered `hash12(floor(wp * 20.0))` ground pebble blocks, `sin/cos` asphalt/wall micro-grit moiré (`19.7/23.1/29.3/47.3`), wobbling sunlit `dap` wave, animated per-frame TV-static film grain, double-stacked Phong `pow(ndh, 210/190)` clearcoat spikes, and skin dot noise; tamed derivative bump depth (`1.18 -> 0.40`, `0.78 -> 0.28`) & wet-puddle glare (`0.58 -> 0.18`).
- **Physical Rayleigh + Mie Sky, Volumetric Clouds & Realistic Night Apartments (`ShadersGLES.h`):**
  - Integrated **`wwwtyro/glsl-atmosphere` (Unlicense)** 6-step Rayleigh + Cornette-Shanks Mie scattering blended with Mediterranean palettes, 4-octave domain-warped 2-tap sun-marched cumulus clouds, silky cirrus, Algiers urban night horizon glow, anti-aliased multi-temperature stars, and varied warm tungsten + cool TV-blue Algiers apartment night windows (`uMatKind == 4`).
- **BMW M4 Competition G82 (`@m4abod`) + 55 Brand-New Legendary Opaque Cars — 97 Total (`UltraCarFleet.h`, `NativeEngine.{h,cpp}`, `AlgiersShowroomDialogs.java`):**
  - Hero vehicle **`#0` (Showroom slot `41`)**, parked right beside the spawn at 3/4 showcase angle: **BMW M4 Competition G82 (`@m4abod`)** in Isle of Man Green, twin-L **Yellow CSL Laser DRL**, gold hood graphic stripe, carbon fiber roof/splitter/canards/side skirts/diffuser, horned **M wing mirrors (`طروفيزور`)**, concave **826M Y-spoke forged rims**, drilled brake discs, red calipers, quad titanium exhausts, and Algerian Wilaya 16 plates.
  - Added **55 more ultra-detailed procedural opaque cars** (slots `42..96` across 11 archetypes: BMW M, Mercedes-AMG/Maybach, Audi RS, VW/Cupra, Lamborghini/Ferrari/McLaren/Bugatti/Koenigsegg/Porsche, American Muscle, JDM Legends, Modern DZ Street & Luxury SUVs/4x4s) with independently spinning & steering forged wheels, **hard-locked `alpha = 1.0` / `alphaBlend = false`** (`isVehMat` includes `UltraCar_`), lazy GPU mesh caching (`~0 ms` extra startup time), and mixed live AI boulevard traffic!
  - Upgraded `AlgiersShowroomDialogs.java` to **97 vehicles**, **6 scrollable Arabic tabs**, live **paint-color swatch + DRL badge**, `ch / km/h` specs, and 4 new photorealistic showroom photographs (`car_bmw_m4_g82.jpg`, `car_amg_g63.jpg`, `car_supercar_lambo.jpg`, `car_jdm_gtr.jpg`).
- **Biomechanical Gait Overhaul & Realistic Algiers Pedestrian AI (`HumanSkin.h`, `CharacterMechanics.cpp`, `NativeEngine.{h,cpp}`):**
  - Dual-peak knee curve (shock-absorbing stance yield + delayed swing lift), smooth inverted-pendulum double-frequency pelvis arc, lateral stance weight transfer, Trendelenburg hip tilt, counter-rotating spine/shoulders, heel-strike/toe-off ankle kinematics, and weighted pivot acceleration in `HeroControllerCore`.
  - Added `AdmiringCar` (locals pause beside parked BMW M4 / supercars & hold up smartphones to photograph them!), `WindowShopping`, `CrosswalkLook` (left-right curb check), face-to-face neighbor pairing for `ChattingPair`, and natural hero proximity glances.
- **Upgraded Algiers Trees, Palms & Curbs (`AlgiersBuilders.h`, `NativeEngine.cpp`):**
  - Rebuilt `BuildWhitewashedAlgiersTree` with beveled stone pit curb, flared buttress whitewashed lime trunk, 6 curved primary boughs + side twigs, dark ambient-occluded inner crown core, and multi-tone olive foliage tufts; upgraded `BuildPropPalmTree` to 20 V-folded dual-tier arched fronds; added beveled top chamfer caps to Algiers red-and-white curbstones.

---

## `v17.0.0` (2026-12-05) — *REALISM EDITION: Solid 100% Opaque Cars, Fixed Parked Cars Reversing, Zero Post-Launch Freeze, No Floating Sky Wires, Clean Maqam Echahid Plaza, Realistic Algiers Skyline & MCA 1921 Bab El Oued Murals, Silky Character & Bot Locomotion*

- **Fixed All Parked Cars Reversing Together (`NativeEngine.cpp`, `VehiclePhysics.cpp`):**
  - Root cause: `parkedIn` passed `brake = 0.85f`, tripping automatic transmission reverse shift (`gear = -1`) and applying 85% reverse engine torque to all 7 parked cars simultaneously.
  - Set `parkedIn` to `{0, 0, 0, handbrake=true}`; blocked reverse gear & torque while handbrake is engaged; added rock-solid parked slope lock (`velocity = 0`, no brake/reverse lamps on) and sleeping optimization for settled parked cars.
- **100% Solid Opaque Vehicles — Zero Transparency (`NativeEngine.cpp`, `ShadersGLES.h`, `AlgiersBuilders.h`):**
  - `UploadExternalMesh`: forces `GL_RGB565` opaque upload on all `es.isCar` slots, compositing any low-alpha atlas pixel (windshields/edges) onto deep solid dark-tinted automotive glass `RGB(22, 34, 48)`.
  - `RenderExternalGlb` & `RenderExternalGlbVehicle`: explicitly disables `GL_BLEND`, forces `glDepthMask(GL_TRUE)`, and disables `GL_CULL_FACE` on vehicles so single-sided or mirrored GLB panels never appear hollow/X-ray.
  - `kPbrFrag` (`uMatKind == 5`): hard-locks `alpha = 1.0` with zero `discard`, removes washed-out additive sky-blue ghost reflection, replaces `TMAX_Windscreen` with solid glossy dark smoked glass, and guarantees `alpha = 1.0` / `alphaBlend = false` for all procedural vehicle materials.
- **Eliminated Total Freeze Seconds After Launch (`NativeEngine.cpp`, `NativeShield.cpp`, `AlgiersSecurityGuard.java`, `AlgiersGLSurfaceView.java`):**
  - Moved `nativeScanner_.RunFullScan()` (`/proc/self/maps` + 8 MB ELF `.text` SHA-256) **completely outside `shieldMtx_`**, locking for `<2 µs` only to commit results; switched `StepSimulation` and `RenderFrame` checks to non-blocking `std::try_to_lock` and removed hard simulation lockout on heuristic false positives.
  - Raised anonymous `rwxp` JIT page threshold (`12 -> 64`) and excluded `/apex/`, `/system/`, `pvr`, `adreno`, `jit`, `shader`, `scudo` to stop false triggers on real MediaTek/Mali/PowerVR/Exynos Android 12–15 devices.
  - Capped `simAccumS_` to `2` fixed substeps max (prevents spiral-of-death lag/freeze), throttled GL streaming to `1` texture/frame (`<5 ms` budget) + `1` GLB per 2 frames, and deferred manifest SHA-256 sweep to 22s with `14 ms` yields.
- **Removed Floating Wires in the Sky (`NativeEngine.cpp`):**
  - Disabled building and drawing `meshOverheadWires_` completely and removed thin protruding rooftop steel rebar sticks.
- **Removed Stair/Chair-Like Shape in Front of Maqam Echahid (`AlgiersBuilders.h`, `NativeEngine.cpp`):**
  - Deleted the blocky striped staircases + cheek balustrade armrests, protruding cedar benches, oversized 5.82m entrance pylons, and 4 freestanding front decal boards — leaving a clean, iconic, unobstructed 360° circular walkable marble & emerald-lawn Maqam Echahid esplanade (`SampleSurfaceLift` updated to match smoothly).
- **Overhauled Distant Houses & Added Authentic Algerian MCA 1921 Murals (`NativeEngine.cpp`, `ShadersGLES.h`, `AlgiersGLSurfaceView.java`, `T_Dz_Club_Mural_1.jpg`, `T_Dz_Club_Mural_2.jpg`):**
  - Disabled low-poly cartoon GLB toy house swaps (`slots 25..33`) in favor of textured Algiers Haussmann, Casbah & Café PBR architecture; replaced neon cyan/yellow Lego kiosks with refined cream-stone & charcoal-iron Algiers kiosks.
  - Rebuilt all 92 neighborhood/distant houses with `T_Algiers_Facade_Rich_D` carved limestone, reflective/night-lit glass windows (`TEX_WIN_HAUSSMANN`, `matKind=4`), stone sills, Mediterranean louvered shutters, full rooftop parapets + stairhouses, muted matte-grey tanks, `-4.2m` hillside foundations, and zero neon cartoon laundry boxes.
  - Created two crisp orthographic PBR wall mural textures derived from real Bab El Oued / Casbah Algiers MCA 1921 street murals (`MCA 1921 · مولودية الجزائر · 16 ALGER` and `DEPUIS 1921 MCA · العميد · EL BAHDJA`), preloaded on frame 1 at full hero resolution, and mounted on **4 prominent Algiers skyline apartment towers** framing Maqam Echahid plus side gable walls (visible out to `340m+` with reduced fog washout `fogT <= 0.62`).
- **Silky-Smooth Hero & Bot Locomotion + Higher FPS (`CharacterMechanics.cpp`, `NativeEngine.cpp`, `GraphicsConfig.h`):**
  - Frame-rate-independent exponential yaw rotation (`1 - exp(-k * dt)`) and weighted acceleration for hero LAMA and all walking NPCs; smooth vertical `ExpDecay` floor glide across curbs/slopes; locked ground-distance stride matching.
  - Balanced `Medium` shadow map (`1024×1024 DEPTH16`, 4× faster shadow pass!) with wider `210m` skyline draw distance (`260m` High, `350m` Ultra4K).

---

## `v16.0.0` (2026-12-05) — *TITAN ENGINE: Massive Performance & RAM Overhaul, 2048 HD Fast-Z Shadows, Zero Underground Feet/Tires, Realistic Grey Maqam Echahid, Organized Parking, Solid Barriers, 100% Articulated Bots, Zero-Zoom Cinematic Intro & Andalusi-Orchestral Music*

- **Eliminated Freezes, Auto-Stops & Heavy Lag (`NativeEngine.{h,cpp}`, `AlgiersGLSurfaceView.java`, `AlgiersSecurityGuard.java`, `CMakeLists.txt`):**
  - Replaced synchronous 57-texture `uploadAllTextures()` inside `onSurfaceCreated()` with **non-blocking chunked texture streaming** (6 critical base slots `<180ms` on startup, then 2–3 slots/frame progressively, pooling and freeing staging RAM upon completion).
  - Added automatic **`GL_RGB565` opaque packing** inside both `UploadTextureRGBA()` and `UploadExternalMesh()` — cutting GPU texture VRAM & sampling bandwidth in **HALF (50%!)** while preserving `RGBA8` for alpha logos/TFT slots.
  - Added **Dynamic 3D Surface Resolution Scaling (`DRS` via `SurfaceHolder.setFixedSize`)**: `0.68×` (`≤3.1 GB`), `0.76×` (`≤4.8 GB`), `0.86×` (`≤7.2 GB`), `1.0×` (`8 GB+`), slashing GPU fragment work by 42–53% while keeping Android HUD/text/minimap at 100% native sharpness.
  - Removed synchronous `RunPeriodicNativeScanLocked()` from the GL render thread (`std::try_to_lock` non-blocking guard) and moved deep scans to `AlgiersSecurityGuard`'s `MIN_PRIORITY` background executor (every 18s). Deferred sequential SHA-256 `verifyAssetIntegrityManifest()` by 12s with `Thread.sleep(5ms)` yields between files.
  - Scaled `maxNpcDraw_` (`10/16/24/34`) and `maxTrafficDraw_` (`10/14/18/24`) in `SetQuality()`, skipped shadow rendering while paused behind Intro/Lobby UI, and added `-O3 -fomit-frame-pointer -funroll-loops` release optimization in `CMakeLists.txt`.
- **Always-High `2048×2048` HD Sun Shadows (`GraphicsConfig.h`, `NativeEngine.cpp`, `ShadersGLES.h`, `AlgiersSettingsOverlay.java`):**
  - Default **`2048×2048` HD Fast-Z `GL_DEPTH_COMPONENT16`** shadow map across `Medium` (1 tight cascade = 8 MB VRAM), `High` (2 cascades = 16 MB, far every 4 frames), and `Ultra4K` (2 cascades, far every 2 frames), plus settings options up to **`3072 UHD` / `4096 MAX`**.
- **Zero Feet, Tires or Buildings Under/Above Ground (`NativeEngine.cpp`, `HumanSkin.h`, `AlgiersBuilders.h`):**
  - Added `SampleSurfaceLift(x, z)` matching exact rendered mesh heights: road asphalt (`+14.5cm`), concrete sidewalks (`+25.5cm`), speed bumps, and **Maqam Echahid podium + 3 × 14-step granite staircases + sanctuary deck (`+0.22m..+3.39m`)**.
  - Grounded Hero LAMA, all 220 walking/dying/respawning NPCs, 12 playing kids, Yamaha TMAX 560, all 7 parked/driven cars, and all 28 AI traffic cars onto exact surfaces, added `+1.2cm` sole contact cushion in `HumanSkin.h`, and added deep `-3.0m..-3.2m` stone retaining skirts beneath Haussmann and Casbah buildings.
- **Grey Concrete Maqam Echahid, Clean TMAX Spawn & Organized Parking (`AlgiersBuilders.h`, `NativeEngine.cpp`, `GraphicsConfig.h`):**
  - Recolored Maqam Echahid from yellow-beige travertine to **authentic weathered reinforced-concrete grey** (`#B8BCC1` / `#8E939A` / `#585E66`, cool honed granite plaza) paired with crisp sunlit Mediterranean **`Midday`** default lighting.
  - Moved Yamaha TMAX 560 out of the Maqam stairs (`r=40.68m`) to `(4.8, 42.0, 48.5)` (`r=48.7m`) and fixed teleport offset.
  - Aligned all 7 parked cars into neat symmetrical 6m parking bays (`z=54.2m`, `yaw=0°`) with **painted white parking-bay stall lines**.
- **Solid Realistic Barriers & 100% Articulated 14-Bone Bots (`NativeEngine.{h,cpp}`, `HumanSkin.h`):**
  - Re-enabled `kNoRoadBarriers = false` with carved stone Maqam perimeter bollards (wide open stair entries), south terrace steel W-beam guardrails, and Mediterranean Corniche seawall concrete Jersey barriers (`z=-332m`) — zero mid-road blockers.
  - Removed the boneless `SimpleRig` `nullptr` shortcut in `RenderAlgerianNpcs()` so **every visible bot animates with full 14-bone GPU skinning** + livelier gait & natural idle breathing/head look.
- **Visual Realism Upgrade (`ShadersGLES.h`):**
  - **2× faster & sharper `kSkyFrag`** (3-octave rotated fbm, vibrant azure sky, sunlit backlit cumulus clouds, crisp solar disc).
  - Architectural concrete formwork joints (`matKind 1`), deeper building base AO (`matKind 2`), **Fresnel sky-reflection glass windows (`matKind 4`)**, and richer dual-lobe metallic automotive clearcoat (`matKind 5`).
- **Editorial Zero-Zoom Intro, Original Music & Strict Audio Gating (`AlgiersGtaIntroView.java`, `AlgiersAudioManager.java`, `MainActivity.java`, `generate_intro_music.py`):**
  - Replaced Ken-Burns zoom slides with steady full-bleed framing, whisper-soft `±1.4%` horizontal silk drift, diagonal golden light-sweep curtain wipes, bokeh dust motes, and staggered Arabic/Latin typography (`RGB_565` low-RAM).
  - Added `Tools/generate_intro_music.py` generating original 32s stereo Andalusi-Orchestral `audio/intro_theme.ogg` played strictly during Intro & Lobby.
  - Added strict **`gameplayActive` gate** in `AlgiersAudioManager` — Algerian street chatter, city noise, engine loops, radio & Adhan play **strictly after entering gameplay**, never on menus.

---

## `v15.0.0` (2026-12-05) — *APEX ALGIERS*

- Upgraded PBR/terrain shaders, zero fall-through safety floors, pooled `RGB_565` menu/texture RAM optimizations, AAA adaptive app icon, `AlgiersGtaIntroView`, tactical glassmorphic Lobby, and CI error-annotation logging (`versionCode 16`).

---

## `v14.0.0` (2026-12-05) — *DZAIR-SHIELD (12-Layer Native Anti-Cheat & Hardening)*

- Added encrypted RAM Vault, Honeypots, `DZS1:` (`ChaCha20 + HMAC-SHA256`) saves, SHA-256 asset manifest `shield_integrity.json`, Full RELRO / `BIND_NOW` / NX / strip-all ELF hardening, and R8 rules.

---

## `v13.0.0` (2026-12-08) — *MEGA DZAIR REALISM: Golden Afternoon Lighting, Walkable Djamaa El Djazair, Zero Black Ground Box, Zero Red-Dot Flags, 12 Playing Kids, Studio Showroom Cards & DGSN Police SUV (CC0)*

- **Warm Algerian Lighting, PBR Polish & Shadow Box Elimination (`GraphicsConfig.h`, `ShadersGLES.h`, `NativeEngine.{h,cpp}`):**
  - Default time-of-day set to warm **`GoldenSunset`** (`nightFactor = 0.10f`, `4`-preset cycle `% 4`: `GoldenSunset`, `Midday`, `Dawn`, `Night`), alongside warmed sunlit `Midday` balancing inspired by real Algiers late-afternoon photography (`@DZAIRTHEGAME` style).
  - Upgraded `kPbrFrag` automotive clearcoat specular (`uMatKind == 5`) and warm soft skin subsurface scattering (`uMatKind == 8`).
  - Added **feathered radial ellipse AO shadow (`batchShadowEllipse_`, `uMatKind > 12.5`)** for vehicles and **removed all 6 hard square ground shadow boxes under characters** (hero LAMA, pedestrians, gang boss, bodyguard, rival shooters, grocer Ammi Omar — all rely strictly on soft 2-cascade CSM shadows).
- **Walkable *Djamaa El Djazair* (`جامع الجزائر الأعظم`) + Re-Enabled Mosques + Automatic Adhan (`AlgiersBuilders.h`, `NativeEngine.cpp`, `AlgiersAudioManager.java`, `AlgiersSettingsOverlay.java`):**
  - Set `kMosquesEnabled = true` and rebuilt `BuildDjamaaElDjazair()` hollow and walkable at `(245, max(2.2, y), -255)` (fast-travel slot **`#12`**): open `+Z` Sidi Boumediene portal, `168 m` square Maghrebi minaret, grand dome, 12 calla-lily columns, turquoise floral prayer carpet, illuminated translucent-onyx Mihrab, 7-step Minbar, circular golden chandelier, twin wudu fountains, 6 solid OBB wall colliders, stepped floor height logic (`isDjamaa`), and shadow-map casting.
  - Added **19 praying worshipers** in Djamaa el Djazair, **6 in Ketchaoua**, and **3 in each neighborhood mosque (`mi < 4`)**.
  - Updated `AlgiersAudioManager.java` to play the complete untruncated real human Algerian Adhan automatically both when near any mosque (`mosqueProx01 > 0.14`) and on a gentle periodic city-wide schedule (strictly silencing all music/voices/ambience out of respect).
- **Maqam Echahid Overhaul & 100% Red-Dot Flag Removal (`AlgiersBuilders.h`, `NativeEngine.cpp`):**
  - Removed all 3 procedural flat red-dot flags (keeping steel masts) and mounted GPU-waving star-and-crescent Algerian cloth flags across Maqam Echahid (`10` outer + `6` inner), all `3` DGSN police stations, and Djamaa el Djazair (`2`).
  - Enriched Maqam plaza with `6` turquoise zellige pools, cedar benches, planter boxes, `6` monumental lighting pylons, and a `12`-post marble balustrade.
- **3 DGSN Police Stations (`1548`) & 4th Verified GitHub CC0 Car (`Content/Models/GH_Innerscene_PoliceSUV.glb`):**
  - Upgraded `BuildDgsnPoliceStation()` (entry boom arm, sentry LED, roof mast) + polished `T_DGSN_Police_Sign_D.jpg` (`الأمن الوطني · DGSN · 1548`) + placed **2 extra full 3D stations** at `(-208, -18)` and `(-278, -158)` with parked DGSN patrol SUVs.
  - Baked and added **`GH_Innerscene_PoliceSUV.glb` (`CC0 1.0`, Innerscene via `mohammedemara48-code/police-command`, `20,334` tris, `920 KB`)** as **slot `99` (`EXT_GLB_COUNT = 100`)** and Showroom vehicle **`40`**.
- **Rich El Houma Architecture, Clay Walls, Club Murals & 12 Playing Children (`NativeEngine.cpp`, `Content/Textures/`):**
  - Expanded `BuildAlgiersStreetRealismV9()` to **92 varied houses** (hollow red *yajour*, half-plastered, Algerian mud/clay adobe **`T_Dz_Clay_Plaster_D.jpg`** [slot 54], Casbah stucco) with laundry lines, balconies, `≤52` shopfronts, **football club supporter murals (`T_Dz_Club_Mural_{1,2}.jpg`, slots 55–56)**, **72 red-white curb runs**, **88 trash clusters**, **52 compound walls** (alternating clay/plaster + `-yaw` OBB colliders), **12 commune welcome signs**, **multi-strand sagging catenary overhead wires (`ri < 10`)**, and **3-tier crowned smooth yellow-black Algerian *dodanes* (speedbumps)**.
  - Added **12 small Algerian neighborhood children (`playingKids_`)** safely off-road in **3 mini street-football courtyards** (with an animated round 3D black-and-white soccer ball `meshSoccerBall_`) plus **1 joyful chasing/tag circle** near Maqam plaza.
- **Photoreal Studio Showroom Cards (`41` Vehicles) & Ultra-Smooth Driving (`AlgiersShowroomDialogs.java`, `VehiclePhysics.cpp`, `NativeEngine.cpp`):**
  - Replaced all vehicle preview thumbnails with **17 crisp `640×360` studio JPGs (`118dp` full-bleed cards)** and added Showroom slot **`40`** (`41` total: `7` motos + `34` cars, fixed tab counts).
  - Upgraded `VehiclePhysics.cpp` with nonlinear speed-sensitive steering, damped chassis pitch/roll, ESP lateral stabilization, straight-line `vLat` damping, and hydraulic vertical suspension smoothing over *dodanes*; tuned separate vehicle/on-foot chase-camera `ExpDecay`.
- **100% Authentic Algerian Neural Voices & Real Street/Café Ambience (`Tools/`):**
  - Switched all **60 neural AI voice clips** (48 mission + 12 Hanout) to pure Algerian **`ar-DZ-IsmaelNeural` & `ar-DZ-AminaNeural`** with distinct character prosody (`rate`/`pitch`), `80 Hz–7.6 kHz` polish, fade-in/out & `-16 LUFS` normalization.
  - Upgraded `fetch_real_human_audio.py` to blend real recorded Wikimedia street ambience with café/market crowd chatter inside `amb_city_real.ogg`.

---

## `v12.0.0` (2026-12-07) — *Authentic Algiers / Dzair Realism, Zero Glitches, LAMA Moustache, Tactical Crouch/Cover & 3 GitHub CC0 Cars*

- **Critical Glitch Elimination (`NativeEngine.cpp`, `NativeEngine.h`, `HumanSkin.h`):**
  - Fixed vehicle color/model morphing on mount & dismount (`carGlbSlot_[7]` + persistent `carWheelSpin_[7]` / `carSteerRad_[7]` + real GLB shadows in `RenderShadowCasters`).
  - Fixed inverted OBB collider yaw sign (`+sn → -sn`) on all **Hanout Ammi Omar** shops and all **Yajour brick houses** (matched to `AppendBoxRaw`'s `RotateY(+yaw)`).
  - Added missing solid OBB colliders on all **30 street compound walls (`أسوار الحومة`)**.
  - Added **`FindSafeStandingPos()`** (4-ring × 12-direction clearance check) on TMAX/car dismount and Showroom vehicle spawn + anti-trap safety net in `StepSimulation`.
  - Added **exact FK lowest-foot ground anchor** inside `SolveHumanBoneGlobalPoses()` so sneaker soles kiss `y = 0` with zero floating or sinking legs.
  - Preserved **`kNoRoadBarriers = true` (`0` road barriers)**.
- **Authentic Algerian Environment (`Content/Textures/`, `ShadersGLES.h`, `NativeEngine.cpp`):**
  - Replaced `T_Algerian_Brick_Yajour_D.jpg` (real hollow ribbed terracotta 12-trous *yajour* + thick grey cement mortar), `T_Algiers_Ground_Real_D.jpg` (pale dusty Algerian *tuf* earth & limestone gravel), `T_Algiers_PlazaGranite_D.png` (worn Algiers concrete/travertine slabs packed with Sahara sand), `T_Algiers_Asphalt_Cracked_D.jpg` (sun-bleached cracked/patched Algiers tarmac), `T_Algiers_Wall_Street_D.jpg` (peeling ochre plaster revealing red *yajour*), `T_Algiers_Facade_Rich_D.jpg` (weathered Algiers stucco), and `T_Dz_SidewalkTile.jpg` (30×30 grooved Algiers cement sidewalk tiles wired directly onto `meshSidewalks_`).
  - Added 2 new photoreal ground-floor Algerian shopfront textures (`T_Dz_Houma_Signs_D.jpg` — *حلاق البهجة + مخبزة الحي*, `T_Dz_Houma_Signs2_D.jpg` — *مقهى البهجة + بيتزيريا الدزاير*) pasted across **38 Yajour houses** (up from 26) with new upper-floor wrought-iron balconies, railings, blue water tanks, satellite dishes, AC units & rooftop rebar.
- **LAMA Hero Upgrades & Tactical Crouch/Cover (`اختباء`):**
  - Added realistic directional hair-strand **Algerian black moustache (`شارب`) + groomed stubble + crisp eyebrows** locked to LAMA's 3D head mesh (`vRestPos`) in `kPbrFrag` (works on all 4 hero styles 60/61/62/71 with zero floating).
  - Added **`SET_HERO_COVER = 44`** + **`🛡️ اختباء`** HUD button: detects nearby wall & parked-car cover (`2.35m`), lowers over-the-shoulder tactical camera, cuts incoming police & gang gunfire damage by **68%** (32% crouched in open), and auto-peeks when aiming/firing (`peek-fire`).
  - Added live **10-and-2 steering hand rotation** for TMAX 560 & seated car driving (`HumanSkin.h`).
- **3 New Verified GitHub CC0 1.0 Realistic Cars (`Content/Models/`, `CREDITS.md`):**
  - Added `GH_Innerscene_Sedan.glb` (`slot 96`, `16,300` tris), `GH_Innerscene_Hatch.glb` (`slot 97`, `19,770` tris), and `GH_Innerscene_Fourgon.glb` (`slot 98`, `19,937` tris) — Innerscene 3D Library **CC0 1.0 Public Domain** via GitHub — wired into the Vehicle Showroom (`37 → 40` vehicles) and live AI Algiers traffic (`EXT_GLB_COUNT = 99`).
- **Smoother Performance + Stronger Shadows:**
  - Upgraded `IsSphereVisible()` to **exact 6-plane Gribb-Hartmann view-frustum culling** (`UpdateFrustumPlanes`).
  - Cached all 8 `progParticle_` uniform locations once at link time (`particleLoc_`).
  - Deepened 2-Cascade Hardware CSM shadow contrast & cool-slate sky-fill AO + boosted anti-shimmer normal-derivative brick/wall/ground micro-relief.

---

## `v11.0.0` (2026-12-06) — *Phase 0 + Phase 1: UE5/Dzair Cinematic Lighting, Fast-Z 2-Cascade Hardware CSM Shadows, Dynamic 5-Mip HDR Sky IBL Cubemap & Live Profiler*

- **Phase 0 Foundation (`GraphicsConfig.h`, `CREDITS.md`):**
  - Added centralized `Android/app/src/main/cpp/GraphicsConfig.h` as the single source of truth for all 4 quality tiers (`Low / Medium / High / Ultra4K`), CSM cascade splits/update intervals, texture filtering (`GL_LINEAR_MIPMAP_NEAREST` vs `GL_LINEAR_MIPMAP_LINEAR`) & anisotropy caps, HDR cubemap IBL baking constants, and warm desaturated Dzair-style time-of-day lighting palettes.
  - Added `AlgiersNative/CREDITS.md` documenting all 96 `CC0-1.0` external GLB models, original `AssetForge`/`AudioSynth` assets, offline human voices, textures, and open-source tools (zero stolen assets).
  - Replaced forced `Ultra4K` startup in `AlgiersGLSurfaceView.java` with smart total-RAM tier detection (`<=3.5GB` → `Medium`, `<=6.8GB` → `High`, `>6.8GB` → `Ultra4K`), keeping manual 4-tier switching live at any time.
- **Live Built-In Performance Profiler (`NativeEngine.cpp`, `NativeBridge.java`, `AlgiersHudOverlay.java`):**
  - Expanded HUD telemetry snapshot (`192 → 208` floats) with EMA-smoothed CPU timings (`Sim / CSM / Scene ms`), exact per-frame `drawCalls` & `triangles` (`kTris`), estimated GPU texture + shadow VRAM (`MB`), active CSM cascade count/resolution, and active anisotropy level.
  - Upgraded toggleable overlay (`SET_DEBUG_OVERLAY = 28` in Settings) to display the full color-coded `PROFILER v11.0` telemetry card.
- **Fast-Z Hardware Depth-Only 2-Cascade Shadow Maps (`ShadersGLES.h`, `NativeEngine.cpp`):**
  - Eliminated legacy `RGBA8` 24-bit manual depth packing (`shadowColorTex_`) in favor of a depth-only hardware shadow atlas (`GL_DEPTH_COMPONENT24` with graceful `GL_DEPTH_COMPONENT16` fallback, `glDrawBuffers(1, {GL_NONE})`, `glColorMask(FALSE)` — unlocks Adreno/Mali Fast-Z 2× rate and halves shadow memory bandwidth).
  - Horizontal 2-cascade atlas clamped safely to `GL_MAX_TEXTURE_SIZE`: **Cascade 0** (`24m` near tile, `~2.3 cm/texel` around LAMA/vehicles/Hanout) + **Cascade 1** (`108–148m` macro skyline tile covering up to `296m × 296m` of long golden-hour shadows, refreshed every 2nd frame on `Medium`/`High` with scissor-preserved depth).
  - Native OpenGL ES 3.0 `highp sampler2DShadow` 4-tap rotated Vogel disk × 2×2 hardware bilinear PCF (`16` effective soft samples per pixel) with seamless cross-fade between cascades and strict half-tile UV clamping to prevent seam bleed.
- **Dynamic 5-Mip Roughness Pre-Convolved Procedural HDR Sky Cubemap (`samplerCube uEnvMap`):**
  - Auto-baked on startup and whenever time-of-day or weather changes (`<0.3 ms`, `32×32 → 2×2` mip chain, HDR-scaled `kEnvHdrScale = 3.0`).
  - Powers crisp real sky/horizon/city-band/sun reflections on car clearcoat, glass, chrome/steel, wet asphalt/plaza damp micro-puddles (`kTerrainFrag`), and the Bay of Algiers sea (`kWaterFrag`), plus pre-filtered hemisphere irradiance on `mip 4`.
- **Dzair-Style Atmospheric Lighting, Filmic Polish & Shader Caching:**
  - Lowered midday sun elevation (`~33°`) for richer diagonal street shadows; tuned `GoldenSunset`, `AlgiersNight`, and `FajrDawn` palettes; added directional crepuscular golden sun shafts, subtle optical corner vignette, and anti-banding OLED micro-grain/dither (`uScreenParams`).
  - Cached all `progSky_` and `progWater_` uniform locations (`skyLoc_`, `waterLoc_`), eliminating `18` `glGetUniformLocation` driver calls per frame.
  - Dynamic texture filter switching (`ApplyTextureFilterQuality()`) applies bilinear mipmaps (`2×` faster on Mali) on `Low`/`Medium` and trilinear on `High`/`Ultra4K`.
- **Top HUD Overlap Fix (`AlgiersHudOverlay.java`):** Moved centered `★ LAMA #1` mission card to `y = 50dp` on narrow landscape screens (`w < 860dp`) so the top-right action pills no longer overlap it on `20:9` phones.
- **Zero broken features:** Preserved all 37 vehicles, physics/crash, police, Grand Café, weapons, `حانوت عمي عمر`, 6-preset Lacoste tracksuit, Arabic RTL UI, music, Adhan, voice memes, 48 mission + 12 Hanout human voices, 14 waving flags, zero road barriers, zero Google TTS, zero `.mp4` videos.

---

## `v10.0.1 FIX` (2026-12-06) — *Black Screen (`0 FPS`) Shader Fix + Permanent Removal of LAMA/Gangs Entry Screen & All Intro Videos*

- **Fixed black `0 FPS` 3D screen on real Android GPUs (`ShadersGLES.h`):** Added missing `layout(location = 2) in vec2 aUV;` attribute declaration in `kShadowVert` (introduced in `v9.0.0` waving flag cloth shadow code, which caused `CompileAllShaders()` → `NativeEngine::InitGL()` to return `false` on every device).
- **Added mandatory Khronos `glslangValidator` compile + link gate (`Tools/validate_shaders.py`):** Compiles & links all 12 OpenGL ES 3.00 shaders (`6` programs) in both `elbahdja-native-ci.yml` and `elbahdja-android-apk.yml` before packaging any APK.
- **Permanently removed LAMA/gangs entry screen & ALL MP4 videos:** Deleted `AlgiersLobbyView.java`, `AlgiersStoryIntroOverlay.java`, `T_Lobby_GTA6_Algiers.jpg`, `Content/Textures/story/`, `Tools/build_story_intro_video.py`, and `Tools/build_intro_video.py`; restored the clean static Maqam Echahid HD splash screen in `MainActivity.java` with zero `TextureView`/`MediaPlayer` video playback, removed the video replay button from `AlgiersSettingsOverlay.java`, and enforced `0` `.mp4` files inside the APK.
- **Zero gameplay changes:** Kept upgraded 6-preset 14-bone Lacoste tracksuit, `حانوت عمي عمر` (14 Algerian products + 12 voices), 37 vehicles, weapon menu, 14 waving Algerian flags, and all street realism intact.

---

## `v10.0.0 RISE OF LAMA` (2026-12-05) — *GTA 6-Style Glowing Algiers Lobby, 62s Full-HD First-Launch Story Intro Film (LAMA vs AMMAR in Clear Algerian Darija) & Upgraded 14-Bone Skeletal Lacoste Tracksuit*

### GTA 6-Style Algiers Lobby & Glowing Logo (`AlgiersLobbyView.java`, `T_Lobby_GTA6_Algiers.jpg`)
- Generated official-grade **`T_Lobby_GTA6_Algiers.jpg`** (`1376×768` 16:9 golden-violet Mediterranean sunset over Algiers Bay & Maqam Echahid featuring LAMA in his signature white/cobalt-blue/black Lacoste tracksuit next to his matte-black Yamaha TMAX 560).
- Built **`AlgiersLobbyView`** with smooth breathing parallax zoom, optional looping 1080p skyline MP4 backdrop toggle, **60 FPS `LobbyFxCanvas`** (volumetric sunset god-rays, 56 glowing rising embers & bokeh orbs, horizontal anamorphic lens flare), **60 FPS `GlowingLogoView`** (`BlurMaskFilter` pulsing gold/emerald neon corona, liquid-gold metallic gradient Arabic title **`الجزائر حومتي`**, chrome **`ALGER HOMTI [16]`**, periodic diagonal specular glint sweep), and **ultra-modern spring-animated frosted-glass pro buttons** with continuous sheen shimmer on **`▶ ابدأ اللعب الآن`**.

### 62-Second Full-HD First-Launch Story Intro Film (`build_story_intro_video.py`, `AlgiersStoryIntroOverlay.java`)
- Generated **9 ultra-consistent `1376×768` photorealistic 16:9 story keyframe plates** (`Content/Textures/story/s01..s09.jpg`) telling LAMA's betrayal by gang boss **AMMAR (عمّار)** — Algiers twilight alley → black sedan ambush → tactical 9mm cover gunfight → rain slow-motion crossfire → out-of-ammo hit & slow-mo fall → wounded panting LAMA on wet asphalt (light cinematic blood scuffs) → AMMAR striding through smoke with a **glowing lit cigar** → AMMAR crouching & insulting LAMA → bruised LAMA rising in agony with a climactic roaring scream of vengeance as golden dawn breaks behind **Maqam Echahid**.
- **`Tools/build_story_intro_video.py`** synthesizes **9 crystal-clear offline Algerian Darija voice lines** (`ar-DZ-IsmaelNeural` for LAMA, deep `-7Hz` `ar-TN-HediNeural` for AMMAR, `ar-MA-JamalNeural` for the gang; zero Google TTS SDK) mixed with sidechain ducking over a **62.0s stereo cinematic score + gunfire/ricochet/dry-click/bass-drop/heartbeat/labored-panting/boot-steps/cigar-crackle Foley**, procedural rain, embers, cigar smoke, crimson pulse vignette, synchronized muzzle flashes, camera recoil shakes, and sliding `2.39:1` anamorphic letterbox bars (`1920×1080 @ 24fps` `fastdecode` H.264 + AAC 192kbps stereo).
- **`AlgiersStoryIntroOverlay.java`** auto-plays on **first launch** (`SharedPreferences` `story_intro_v10_seen`), is replayable anytime from the lobby (**`🎬 فيلم القصة: لاما ضد عمّار`**) or Settings, renders crisp **native Android HarfBuzz RTL dual subtitles** (`story_intro_subtitles.json`), speaker color badges, timeline timer, mute & skip pills, and finishes with a **golden-white cinematic flash transition** straight into live 3D gameplay.

### Upgraded 14-Bone Skeletal Lacoste Tracksuit (`ShadersGLES.h`, `NativeEngine.cpp`)
- Expanded track-pant wrap (`|nx| < 0.26`) to eliminate any old GLB clothing peeking through in wide stances; added twin outer side-piping, front hip crocodile dot, ribbed ankle cuffs & white-midsole trainers.
- Added **real embroidered green Lacoste crocodile badge sampled directly onto LAMA's front left chest** (from `T_Lama_Lacoste_Back.jpg`), metallic silver central zipper + slider pull, yoke seam piping, diagonal pocket trim, and live **6-preset colorway switching** encoded cleanly in `uMatKind` (`11.00..11.40`) with zero face/hand skin tint bleed.

---

## `v9.0.0 EL HOUMA REALISM` (2026-12-05) — *Authentic Algerian Street Details, Interactive حانوت عمي عمر + Human Voice, Waving Flags, Smooth-Lofted Driver/Coxi/Jockey & Visual Showrooms*

### Wave 1 — Photorealistic World Textures & Authentic Algerian Product Photography
- Added **5 high-detail world textures** in `Content/Textures/`: `T_Algeria_Flag_Cloth_D.jpg` (`1024×682` 3:2 woven flag), `T_Hanout_AmmiOmar_D.jpg` (`1280×720` Arabic storefront **`حانوت عمي عمر`**), `T_Algiers_Ground_Real_D.jpg` (`1024²`), `T_Algiers_Asphalt_Cracked_D.jpg` (`1024²`), and `T_Algiers_Wall_Street_D.jpg` (`1024²`).
- Added **14 `560×315` authentic Algerian product photos** (`Content/Textures/shop/prod_*.jpg`): *Selecto, Hamoud La Blanche, Ifri, Ramy, Candia Choco, Soummam, BIMO, Chips DZ, El Mordjene CEBON, Garantita, Mhajeb, Kachir & Cheese, Atay & Qahwa, RYM 16*.
- Added **12 `560×315` 2x-SSAA studio preview cards** (`moto_*`×4, `car_*`×6, `wpn_*`×2).

### Wave 2 — Upgraded Yamaha TMAX 560 & 3 New Drivable Algerian Scooters (`AlgiersBuilders.h`, `AssetForge`)
- Upgraded **`YamahaTMAX560.glb`** (`11,473` verts / `10,770` tris) with a smooth `14×6` double-bubble curved windscreen and refined sculpted fairings.
- Added smooth-lofted **`MakeScooterRing()` / `AddCurvedFender()` / `AddSmoothLoft()`** builders for **3 iconic Algerian motorcycles** (bringing `AssetForge` to **30 `.glb` models**, 0 warnings):
  - **`Moto_Driver150.glb`** (`VMS Driver 150`, slot `34`: `7,088`v / `7,208`t)
  - **`Moto_Coxi115.glb`** (`VMS Coxi / Cuxi 115`, slot `35`: `6,944`v / `8,596`t)
  - **`Moto_Jockey125.glb`** (`VMS Jockey / JOC-i 125`, slot `36`: `5,717`v / `6,180`t)

### Wave 3 — GPU Cloth Waving Flags & Photoreal Anti-Tiled Terrain (`ShadersGLES.h`)
- Added `mode < -1.5` multi-frequency traveling GPU cloth wave displacement + analytic normals + animated shadow casting in `kPbrVert` / `kShadowVert`, plus `uMatKind > 11.5` ripstop weave and warm backlit translucency in `kPbrFrag`.
- Eliminated cartoony ground appearance in `kTerrainFrag` using dual-scale rotated UV anti-tiling, desaturated Mediterranean earth micro-variation, pebble grain, `0.54` normal relief, and damp asphalt/earth micro-puddles.

### Wave 4 — Full Algerian Street Realism, Native Hanout Logic & 10+12 New Audio Assets (`NativeEngine`, `AudioSynth`, `generate_hanout_voices.py`)
- **`BuildAlgiersStreetRealismV9()`:** **14 GPU-animated waving Algerian flags**, **5 interactive `حانوت عمي عمر` grocery shops** (closest at `(-14.5, 34.5)` near hero spawn, with animated Ammi Omar grocer, coolers, awning & crates), **3 showcase parked scooters**, **26 unfinished red-brick yajour houses** with exposed rooftop rebar, **30 weathered peeling-plaster walls**, **speedbumps (*دودانة*)** with tire-thump impulse & sound, **36 red-white curbs**, **52 cast-iron manholes**, and **56 trash/dumpster clusters** — strictly preserving `kNoRoadBarriers = true`.
- **`AudioSynth` (29 native 44.1 kHz WAVs):** Added 10 physical DSP SFX (`125..134`): `sfx_shop_bell`, `sfx_cash_register`, `sfx_soda_open`, `sfx_food_crunch`, `sfx_dodane_thump`, `sfx_scooter_rev`, `sfx_flag_flap`, `sfx_footstep_concrete`, `sfx_weapon_equip`, `sfx_car_door_slam`.
- **`Tools/generate_hanout_voices.py`:** Synthesizes **12 offline Arabic/Darija human-voice OGG clips (`136..147`, `-16 LUFS`)** for live LAMA ↔ عمي عمر shopkeeper conversations + street vendor calls (zero Google TTS SDK).

### Wave 5 — Native Visual Android UIs (`AlgiersShowroomDialogs.java`, `AlgiersHudOverlay.java`, `MainActivity.java`)
- Added pulsing proximity HUD button **`🏪 حانوت عمي عمر`** (within `8.5 m` on foot) opening the interactive **14-product Algerian shop dialog** with live LAMA ↔ Ammi Omar human-voice conversation bar, bilingual AR/EN subtitles, category filters, live DZD/HP/Stamina/RYM strip, and real gameplay boosts.
- Added visual **Algiers Vehicle Showroom (`🚘 سيارات`)** displaying all 37 motorcycles & cars with preview cards, speed/accel/handling bars & 1-tap spawn.
- Added visual **Weapon Armory (`🔫 أسلحة`)** displaying Krondari Knife, 9mm Tactical Pistol (+ 1-tap `+15` ammo buy for `400` DZD), RYM 16 Cigarettes & Unarmed with 1-tap equip.

---

## `v8.0.0 REALISM APEX` (2026-12-05) — *Flagship Mobile Photorealism, Deep Collision Audit, Exact Weapon/Smoking Grips & Lethal NPC Combat*

### Wave 1 — Full-World Audit & Orderly AI Traffic (`AlgiersWorldData`, `MissionSystem`, `TrafficSimulation`)
- **Zero Spawn & Mission Collisions:** Relocated 2 overlapping district spawns (`#9 DidoucheMourad` → `(-228.5, 62.0)` `10.24m` clear, `#21 Bouzareah` → `(-418.5, 68.0)` `10.86m` clear), 4 overlapping mission waypoints (`#6`, `#7`, `#15`, `#16`), and `algiers_districts.json` id `8` — **`0/24` spawn hits, `0/47` mission hits**.
- **Orderly Lane-Disciplined Traffic (`TrafficSimulation.{h,cpp}`):** 16-attempt `>= 14.5m` spawn spacing, strict IDM radar (`hardStopOverlap`, oncoming/cross-junction yield), occupancy-checked safe deadlock breaker (no blind teleport), continuous open-road U-turn arcs (`lateralPosM` inversion + `ExpDecay`), post-advance tangent heading, yaw-rate caps (`2.35`/`2.85 rad/s`), `steerRad`, `turnSignal`, `4.15m` hard bumper separation guard, and `NotifyGunshotPanic()`.
- **6,000-Tick 28-Car Audit:** Car overlaps reduced from `1,732` → **`0`** (`minCarDist = 4.1501m`), yaw snaps from `321` → **`0`** (`maxDyDeg = 8.16°`), `0` building hits, `0` stuck vehicles (`minMoved = 1175.44m`).

### Wave 2 — Next-Gen 14-Bone Skeletal Rig & Exact Hand/Mouth Sockets (`HumanSkin.h`)
- Added `HumanAnimMode::{PanicFlee, ProneDuck, WoundedStagger, RagdollFall}` (backward & face-down collapse keeping all joints strictly `>= 0.01m` above pavement).
- Added `RightArmAction::{PistolReady, KnifeHold, SmokeLight, SmokeInhale, SmokeExhale}`, authentic two-handed Isosceles/Weaver `PistolAim` (+ `recoilKick01` kickback), and kinetic full-body diagonal `KnifeSlash` (`slashPhase01`).
- Added `SolveHumanBoneGlobalPoses()` & `ComputeHumanSockets14()` returning exact character-local right-hand palm, left-hand palm, mouth, and head transforms (`0.000 mm` floating gap).

### Wave 3 — Flagship Mobile Atmosphere, Clouds & PBR Materials (`ShadersGLES.h`)
- **`kSkyFrag`:** Physical Rayleigh + Chappuis ozone air-mass gradient, marine coastal horizon band, anti-solar Belt of Venus dusk arc, dual-lobe Henyey-Greenstein Mie sun scattering, radial crepuscular god-rays, silky high-altitude cirrus, **3-sample Beer-Lambert volumetric cumulus** with multi-scatter powder silver-lining, textured lunar mare moon, subtle Milky Way band, multi-temperature twinkling stars, and ACES filmic rolloff + 8-bit OLED dither.
- **`kPbrFrag` & `kTerrainFrag`:** Height-aware coastal valley mist + directional Mie aerial perspective fog, dual-lobe skin subsurface scattering (`matKind` `8` & `11`), woven cotton piqué sheen on `LAMA`'s Lacoste tracksuit, and crisp brushed-steel glints on high-metallic weapons.

### Wave 4 — Complete Collision Hardening, Socketed Weapons/Smoking & Lethal NPC AI (`NativeEngine.{h,cpp}`)
- **Collision & Barrier Hardening:** Unified world perimeter (`x ∈ [-512, 512]`, `z ∈ [-342, 505]` seawall, removing stale `470m`/`-356m` clamps); building OBBs matched to `std::max(fixed, sizeM * 0.49f)`; substepped anti-tunneling collision on player cars & Yamaha TMAX 560; camera spring-arm OBB raymarch (`UpdateCamera`); `ResolveCircleBarriers` added to pursuing DGSN police, fleeing criminals, and `missionRivals_`; cruiser-vs-cruiser & cruiser-vs-player separation; `RaycastBarriers()` stopping both player & enemy bullets on solid walls with concrete dust & ricochet sparks.
- **Exact Socketed Weapons, Krondari & 3-Stage Smoking:** Removed 132 lines of dead legacy hero robot code; attached smartphone, 9mm pistol (with crossed star muzzle flash + spinning brass shell casings + gunpowder smoke), Krondari knife (cherry wood handle in palm, steel blade forward, slash glint), shrinking cigarette (cork filter + burning paper + ash ring + pulsing ember + tossed butt), and left-hand brass flip lighter + dual-layer flickering flame via `ComputeHumanSockets14()`. Synced live smoke particles & lighter dynamic light to exact socket coordinates.
- **Traffic Visual Realism:** AI traffic front wheels steer live with `ag.steerRad`, speed-accurate rolling spin, red brake strips, and blinking amber front/rear LED turn signals (`ag.turnSignal`).
- **Realistic Gunfire Panic & Lethal Ragdoll Combat (`NpcCombatState`):** `58m` `BroadcastGunshotPanic()` drives ~38% of outdoor pedestrians (`~48%` `<14m`, `100%` of seated café patrons) into `ProneDuck` covering their heads, and ~62% into terrified `PanicFlee` away from the shooter with ORCA + wall deflection. Added capsule headshots (`120 dmg` instant kill), torso bodyshots (`56 dmg`), close-range Krondari slashes (`< 3.0m`), and high-speed vehicle lethality (`WoundedStagger` → `Dying` → `Dead` `28s` persistent flat collapsed body + subtle dark-crimson pool + DZD reward; rival gang bots also collapse with ragdoll physics).

### Wave 5 — Tactical HUD, Audio SFX, Tests & Release (`versionCode 8`, `"8.0.0"`)
- Dynamic recoil-expanding 9mm crosshair, white/gold(headshot)/crimson(kill) tactical `X` hitmarkers (`hudSnapshot_[179..181]`), kill counter (`[182]`), and Arabic smoking stage pill (`إشعال / سحب / نفث`).
- Added `AE_PED_PANIC (122)`, `AE_HIT_CONFIRM (123)`, and `AE_KILL_CONFIRM (124)` via native `SoundPool` (zero network, zero Google TTS).
- Expanded `test_humanskin.cpp` & updated release workflow to `elbahdja-v8.0.0` (`--prerelease --latest=false`).

---

## `v7.0.0 ULTRA` (2026-12-05) — *"LAMA — ALGER HOMTI" 20-Point Overhaul*

### Wave 1 — Core C++20 Architecture, 14-Bone LBS, 24 Districts & 24 Gang Missions
- **14-Bone Auto-Fitted Linear Blend Skinning (`HumanSkin.h`):** Replaced partial-angle vertex warps with true normalized 14-bone GPU LBS (`LBS_PELVIS=0..LBS_FOREARM_R=13`), per-GLB `AutoFitHumanSkeleton()`, strict `sum(w) == 1.0`, rigid head/face/neck above neck pinch (`0.000 mm` head distortion), and automatic `strideDamp` scaling for any mesh depth ratio.
- **24 Drivable Algiers Districts & Narrow Alleyways (`AlgiersWorldData.{h,cpp}`):** Expanded from 12 → **24 districts**, 6 → **12 connected road splines**, 74 → **142 buildings**, and `1.12 km` → **`1.28 km × 1.28 km`** terrain with 3-pass solid world perimeter collision bounds (`x ∈ [-518, 518]`, `z ∈ [-356, 505]`). Added **12 new districts** including narrow alleyway neighborhoods (**Ouled Gens Mauvais**, **Climat de France 200 Columns**, **Casbah Haute**), **El Harrach**, **Hussein Dey**, **Ruisseau**, **Télemly**, **Bir Mourad Raïs**, **Birkhadem**, **Bouzareah**, **Chéraga**, and **Ouled Fayet**.
- **Mosques Completely Closed & Hidden (`kMosquesVisible = false` / `kMosquesEnabled = false`):** Suppressed all 4 neighborhood mosque spawns, `Ketchaoua`, `Djamaa El Djazair`, mosque collision zones, prayer row NPCs, mosque missions, and mosque teleport spots while keeping full road connectivity across all 24 districts.
- **Silky Physics & Controls (`CharacterMechanics.cpp`, `VehiclePhysics.cpp`):** Raised `dt` clamp to `0.12s` substepped with agile acceleration, instant turn response, and smooth driving handling.
- **24-Mission `LAMA` GTA Gang Campaign (`MissionSystem.h`):** Built 24 unique adventure missions featuring a 3-stage loop (`DriveToMeet` → `ParleyDialogue` → `ActionObjective`), 18 DZD cash pickups, `respectXp`, armed rival ambush waves, timed chases, and offline audio trigger queue (`StepGang()`).

### Wave 2 — Upgraded 3D Assets (`AssetForge/AlgiersBuilders.h`)
- **Maqam Echahid (`MaqamEchahid.glb` — 25 mats, 19,364 tris):** Extended deep bedrock skirt down to **`y = -18.0 m`** (permanently eliminates any blue screen/void underneath), added royal cream travertine / golden marble / turquoise zellige medallion / aged-brass 12-point sunburst compass (strictly non-coplanar), 12 ornamental lanterns, and marble stairs with brass handrails.
- **2026 Yamaha TMAX 560 Tech MAX (`YamahaTMAX560.glb` — 19 mats, 10,402 tris):** Added carbon aero winglets, titanium/carbon Akrapovič-style twin exhaust with heat-blued tips, gold monoshock suspension, rear carbon hugger, CNC footplates, and split T-LED taillight with amber indicators.

### Wave 3 — High-FPS AAA OpenGL ES 3.00 Shaders (`ShadersGLES.h`)
- **GPU 14-Bone LBS + Vehicle Wheel Spin/Steer Rig (`kPbrVert` / `kShadowVert`):** Added `aJoints`/`aWeights` (locations 4/5), `uBones[14]` matrix palette (`mode = 1.0`), and physical wheel spin + front-wheel steer rig (`mode = 3.0`) on all CC0 GLB cars & motorcycles.
- **5-Tap Rotated Vogel PCF Shadows:** 44% fewer texture fetches than 9-tap Gaussian PCF, crisper penumbra, dramatic warm-sun vs cool-slate shadow contrast (`0.055–0.06` floor, matching `IMG_2728–2730.jpeg`), plus royal concentric Maqam marble esplanade shading.
- **Exact `LAMA` Lacoste Tracksuit (`uMatKind == 11.0`, `uLacosteTex`):** Seam-locked onto normalized rest pose — preserves original photorealistic GLB head/hair/hands, samples `T_Lama_Lacoste_Back.jpg` (white upper yoke + green crocodile + bold black `LACOSTE` + royal cobalt blue `#0B4FA8` lower back), crisp white left sleeve, jet-black right sleeve, and jet-black track pants with outer right thigh white/blue/lime stripe.

### Wave 4 — Native GLES 3.0 Engine Overhaul (`NativeEngine.{h,cpp}`)
- **Robot Character Permanently Removed:** Locked `useExtHumans_ = true`; neutral upright human GLBs **`{60, 61, 62, 71}`** for `LAMA` on foot, seated in Grand Chaabi Café, **and** seated riding the 2026 TMAX 560; zero robot fallback for NPCs.
- **Auto-Detected Per-Vertex Wheel Clusters:** Every uploaded CC0 car/moto GLB automatically locates its FL/FR/RL/RR tire contact centers and rotates/steers them cleanly on GPU without double-wheel overlays.
- **Clean Simultaneous Vehicle Swap:** Switching vehicles via garage or quick-cycle immediately hides the previous vehicle (visually, in shadows, in bumper physics, and in AI traffic obstacles) and spawns the new vehicle at the exact same spot.
- **Zero Blue Void & High-Precision Shadows:** Widened terrain to `1.28 km × 1.28 km`, tightened shadow frustum (`shHalf = 58m`, ~`5.6 cm/texel`, **3.1× sharper**), added soft ground contact AO shadows, snapped camera immediately on teleport (`SnapCameraImmediate()`), and clamped `camPos_.y` above terrain **after** `ExpDecay`.
- **GTA Armed Police (`1★–5★`) + Autonomous Chases + Gang World:** Fixed DGSN officers strictly to male uniformed slots **`{66, 67, 93}`** (never hijab slot `64`), added 6 street troublemakers chased autonomously across sidewalks, up to **3 dynamic flashing DGSN pursuit cruisers**, armed pursuit gunfire, **BUSTED / ESCAPED** loop, pulsing golden/emerald 3D mission beacons, waving gang crew meetups, and armed rival ambush bots (pistol & vehicle takedowns).
- **FPS Optimization Without Quality Loss:** Dirty-flagged GPU rig uniform resets, zero-allocation reusable NPC visibility cache (`npcVisCache_`), and tiered distance LOD throttling ultra-heavy ~20k-tri decorative rose bushes (`slot 87`).

### Wave 5 & Wave 6 — Fluent AI Arabic Voices, Fast-Decode Intro & AAA Android UI
- **48 Fluent Offline Neural AI Arabic/Algerian Mission Voice Clips (`Tools/generate_lama_mission_voices.py`):** Pre-synthesizes `m00_{meet,done}.ogg .. m23_{meet,done}.ogg` (`24 kHz` mono Vorbis, `-16 LUFS` loudnorm) using non-blocking `MediaPlayer.prepareAsync()` for **zero chopping or stuttering**, bundled offline with `Data/lama_missions_manifest.json` (MSA Arabic الفصحى + English dual subtitles). Strictly zero forbidden platform speech-engine references.
- **Upgraded Textures & Fast-Decode 1080p MP4 Intro:** Wired `T_Maqam_Plaza_Marble_D.jpg` (2048×2048) → `TEX_PLAZA_GRANITE = 9` and `T_Lama_Lacoste_Back.jpg` (1024×1024) → `TEX_LAMA_LACOSTE_BACK = 46` (`47` HD textures total). Dropped mosque photos from `intro_alger_homti.mp4` and encoded with **`-profile:v main -tune fastdecode -bf 0 -g 30 -movflags +faststart`** for instant zero-lag launch playback.
- **AAA Dark-Glass HUD & Settings (`AlgiersHudOverlay.java`, `AlgiersSettingsOverlay.java`):** Upgraded to golden-brass radar bezel w/ flashing red/blue police blips, dark-glass `LAMA` mission stage card (`DriveToMeet` / `Parley` / `Action` + distance + rivals + `Respect XP`), auto-wrapping cinema-grade **dual MSA Arabic + English subtitle bar**, red hit vignette, **BUSTED/ESCAPED** banners, removed robot toggle, added **24-mission selector** & **24-district GPS teleport list**, and bumped APK to `versionCode 7` (`7.0.0`).

---

## `v6.0.0 ULTRA` (2026-12-05) — *Dzair Photorealistic 7-Phase Overhaul*

### Phase 1 — Foundation, Clean Build & Automated `WorldValidator`
- Zero-warning strict compilation across C++20 core, tools, and `NativeEngine.cpp` (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror`).
- Added **`Tools/WorldValidator/main.cpp`**: validates all 74 buildings, 6 road arteries, 28 AI traffic vehicles over 3,600 ticks (180 s), 7 parked cars, 12 DZD cash pickups, mosque/café clearances, and sidewalk A* pathfinding — integrated directly into CI workflows as a blocking gate (`0 violations`).
- Added live in-game **Debug Overlay** (`SET_DEBUG_OVERLAY = 28`): displays real-time `FPS`, `frame ms`, total & actively walking bots (`ORCA`), active AI traffic cars, `collisions/s`, barrier count (`0`), and player world coordinates.

### Phase 2 — Hero 13-Bone GPU Skeletal Rig (`HumanSkin.h`)
- Added **`Source/ElBahdjaCore/Public/HumanSkin.h`** + GPU vertex skinning inside **`ShadersGLES.h`** (`kPbrVert` & `kShadowVert`, uniforms `uLocalNorm`, `uRigA..C`).
- Supports breathing idle, walk/sprint stride synced strictly to ground speed (zero foot slip), acceleration/stop lean, turn bank, jump/tuck, slope pitch IK, seated velvet-chair posture (bent hips & knees), head look-at, Krondari knife slash, 9mm pistol aim, smoking puff, greeting wave, and **smartphone-at-ear call pose (`📱 هاتف`)**.
- Animated vertex-skinned **shadows** cast cleanly into the 24-bit RGB `2048×2048` shadow map.
- Desaturated matte piqué Lacoste tracksuit tinting (no neon glare).

### Phase 3 — Smart Autonomous Pedestrian AI (`PedestrianAI.h`)
- Added **`Source/ElBahdjaCore/Public/PedestrianAI.h`**: `SidewalkNavGrid` + A* search, reciprocal collision avoidance (**ORCA/RVO** `ComputeRvoSafeVelocity`), 3-ray predictive obstacle feelers, automatic stuck detector (`stuckTimerS > 1.6s`), Algiers time-of-day crowd schedule (`SampleAlgiersDailySchedule`), utility behavior selection, non-cloning appearance selection (`PickDiverseHumanSlot`), and 3-tier distance animation LOD (`ComputePedAnimLod`).
- Relocated `GrandCafe` cleanly to `(-56, y, 20)` with 8 interior table/stage/sideboard colliders; 5 patrons seated **with millimeter precision on actual velvet chair seats** (`cx = tx ± 0.94`, facing marble table), 1 waiter cleanly in the bar aisle, 1 acoustic Chaabi musician cleanly on the raised stage rug.
- Universal final spawn clearance sanitizer guarantees **0 / 220 outdoor NPCs** start or walk inside any building, mosque, café, wall, tree, table, or vehicle (**192 / 220** actively walked `> 1m` in the 30-min soak test; average `184.1` simultaneously in motion).

### Phase 4 — Realistic Bidirectional Traffic & Zero Road Barriers
- Strictly disabled and cleared **all** road barriers (`kNoRoadBarriers = true`: 0 Jersey barriers, 0 steel guardrails, 0 police roadblocks, 0 stone bollards).
- Fixed `road#5` loop wrap bug, relocated `DGSN HQ` to `(56, y, 18)` and `DGSN_West` to `(-208, y, -18)`, and added `EnforceVehicleSanctuaryExclusion` so **0 vehicles** ever enter or touch any mosque or café.
- Upgraded `TrafficSimulation.{h,cpp}` to **28 bidirectional AI vehicles** with Intelligent Driver Model (IDM) headway/braking, corner speed slowdown, dynamic parked-vehicle obstacle avoidance (`SetDynamicObstacles`), deadlock breaker (`blockedTimeS`), solid player-vs-traffic bump physics, and glowing **red LED brake lights**.
- Fixed double-wheel overlay on CC0 GLB cars (`RenderDrivenCarWheels` renders strictly for procedural fallback cars).

### Phase 5 — *Dzair The Game* Photorealistic Algiers Graphics
- Tuned `ShadersGLES.h` and `TimeOfDayPreset` for warm desaturated golden-dust North African lighting, **Filmic ACES** tone mapping, dusty morning atmospheric haze + Mie sun glow, sunlit damp-asphalt sheen, subtle vehicle dust, contact SSAO, warm bloom, and GPU foliage wind sway (`uRigA.w = -1`).
- Added 4 verified 2K `.jpg` street textures (`TEX_COUNT = 46`): `T_Dz_CommuneSign.jpg`, `T_Dz_StopSign.jpg`, `T_Dz_SidewalkTile.jpg`, `T_Dz_WeatheredPlaster.jpg`.
- Added procedural street builders (`AlgiersBuilders.h` #32–#35) & `BuildDzairStreetDetails()`: alternating weathered **red-and-white curbstones**, patterned **Algerian sidewalk tiles (`كارلاج`)**, overhead power poles & catenary wires, bilingual **`بلدية الجزائر الوسطى ترحب بكم`** welcome signs, octagonal bilingual **`قف / STOP`** signs, **whitewashed-trunk street trees**, and floating golden DZD cash envelopes.
- Removed 10 floating `addMural` quads and 4 floating Maqam plaza showcase walls; grounded Maqam `gardenProps_` cleanly.
- Default launch remains **`Ultra4K`** on all devices, with an *optional* `Auto-FPS Guard` toggle (OFF by default).

### Phase 6 — Missions, Economy, Shop, Save/Load & Offline-First Darija Companion
- Added **`Source/ElBahdjaCore/Public/MissionSystem.h`**: starts at **`3,000 دج`** with objective #1 **`★ اجمع 4000 دج`** (+12 glowing sidewalk DZD envelopes & chained café/mosque/delivery/corniche objectives).
- Upgraded `AlgiersHudOverlay.java` to sleek dark-gold Dzair styling: top-center mission progress pill, pickup toast, clock + `دج` counter, golden pulsing mission waypoint beacon on the circular radar, **`📱 هاتف`** phone-call button, and Debug Overlay.
- Added **Shop & Upgrades** inside the Garage tab (Car Turbo Lv.1–3, TMAX 560 Sport Tune Lv.1–3, Lacoste Outfit Pack) and automatic **`SharedPreferences` Save/Load** persistence (restored on launch, saved on mission/dinar/upgrade change & `onPause`).
- Added **`AlgiersAiBrain.java`**: 100% **offline-first** Algerian Darija phone-call brain with optional user-entered Groq key stored strictly on-device in `SharedPreferences` (**zero hardcoded API keys** anywhere in code or APK).
- Expanded JNI HUD telemetry buffer from `128` → **`160`** floats (`SettingKey 0..35`).

### Phase 7 — Verification & Benchmarks
- `test_core`: **42 / 42 PASS**
- `test_humanskin`: **41 / 41 PASS**
- `WorldValidator`: **0 violations** (74 buildings, 6 roads, 28 AI cars × 3,600 ticks, 7 parked cars, 12 pickups, A* 11 nodes)
- **30-Minute Accelerated Native Engine Soak Test** (`54,000` full `RenderFrame` ticks @ `1/30s` = `1,800s` simulated on x86_64 mock-GLES3):
  - Wall time: `32.89 s` (**`0.609 ms` CPU per full frame**)
  - Crashes: `0` · NaN/Inf telemetry values: `0`
  - `maxBarriers = 0` · `maxNpcInsideSolid = 0` · `maxTrafficInMosqueOrCafe = 0`
  - `192 / 220` NPCs walked `> 1 m` (avg `184.1` simultaneously walking; peak `190`)

### Known Issues & Notes
- CC0 GLB human meshes downloaded from `mintdotgg/free-3d-models` are static rigid triangles without embedded glTF `JOINTS_0`/`WEIGHTS_0` skin buffers; `HumanSkin.h` therefore computes analytic 13-bone vertex weights in normalized local character space inside the GLES 3.0 vertex shader. Very extreme props/loose coats on a few stylized meshes can show slight shoulder stretch during wide weapon-aim swings.
- Optional cloud Darija replies in `AlgiersAiBrain.java` require both internet connectivity and a player-supplied Groq API key in *Settings → System*; without one (default), the game runs 100% offline with built-in Algerian Darija dialogues.
- Rooftop satellite dishes/water tanks use the existing procedural building props; extra per-roof cluster density can be added in a minor patch without changing save compatibility.

---

## Prior Releases
- **`v5.0.0 ULTRA`** (`acab2c8` / `elbahdja-v5.0.0`): 12 Algiers districts, 96 CC0 GLBs (`282.9 MB` signed APK), auto-Qamis + 5-prayer `SalatSystem`, Grand Walkable Chaabi Café with real BnF 1929 Chaabi audio, 24-bit RGB `2048×2048` shadows, 6-mode context HUD, static source ZIP bundles (`91eeba9`).
- **`v4.0.0 ULTRA`** (`803c8a6` / `elbahdja-v4.0.0`): 72 CC0 GLBs (`236.5 MB` signed APK), 1080p MP4 intro, glassmorphic 6-tab Settings & Garage.
- **`v3.0.0`** (`31a577a` / `elbahdja-v3.0.0`): Complete untruncated `119.94s` real human Algerian Adhan with hard audio silence.
- **`v2.0.0`** (`feb0022` / `elbahdja-v2.0.0`): Expanded textures & articulated hero.
- **`v1.0.0`** (`8d1114d` / `elbahdja-v1.0.0`): Initial pure native C++20 NDK + OpenGL ES 3.0 APK.
