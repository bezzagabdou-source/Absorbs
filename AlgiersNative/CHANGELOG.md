# CHANGELOG — ALGER HOMTI · الجزائر حومتي 16

All notable changes to the pure native **C++20 NDK + OpenGL ES 3.0 + Java/JNI** project inside `AlgiersNative/`.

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
