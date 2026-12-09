# OVERHAUL AUDIT & ARCHITECTURE PLAN — v20.0.0 «FATAKA»
**Date:** 2026-12-05 · **Branch:** `arena/c7db1089-absorbs` · **Scope:** Total ground-up overhaul of the ALGER HOMTI / El Bahdja iOS app (Android GLES path retained as legacy reference).
**Status legend:** ✅ verified this audit · ⚠️ suspected/needs runtime profiling · 🔬 cannot verify in this sandbox (no GPU / no Xcode / no network to asset CDNs)

---

## 1. Repository & build topology

| Layer | Path | LOC | Notes |
|---|---|---|---|
| Engine monolith | `AlgiersNative/Android/app/src/main/cpp/NativeEngine.cpp` | 11,720 | One class, every system interlocked; GLES3 draw calls inline |
| Engine header | `…/cpp/NativeEngine.h` | 1,205 | `GraphicsQuality` now FATAKA-only |
| Shaders (inline GLSL ES 3.0) | `…/cpp/ShadersGLES.h` | 1,588 | 12 shader pairs (shadow, PBR, terrain, sky, water, particle) |
| Graphics config | `…/cpp/GraphicsConfig.h` | ~90 | ✅ Collapsed to single `kFatakaProfile` (2048 CSM ×2, 360 m, 8× aniso) |
| Anti-cheat | `NativeShield.cpp`, `Source/ElBahdjaCore/Public/DzairShield.h` | 508 + 1,473 | Signed telemetry + RAM-integrity; wired into hot paths |
| Portable core | `Source/ElBahdjaCore` (HumanSkin 1,523 · DzairShield · SalatSystem · MissionSystem · PedestrianAI · …) | ~9,600 | ✅ 42/42 + 104/104 + 60/60 unit tests, Werror-clean |
| AssetForge (procedural GLB writer) | `Tools/AssetForge` | ~7,300 | All meshes generated from ~818 primitive calls |
| Android shell | `AlgiersNative/Android/…/java` | ~9,000 | HUD/settings/audio/showroom; GlbStreamLoader worker thread |
| iOS shell | `AlgiersNative/iOS/Sources` | ~3,600 | GLKit (GLES3) + `EngineBridgeIOS.cpp` |
| Build/CI | `.github/workflows/build-ipa.yml` (unsigned IPA, macos runner, XcodeGen) · `elbahdja-android-apk.yml` | — | Assets pulled from prior APK at CI time (outside repo) |

**Headline:** the app is a *single-thread immediate-mode GLES3 engine* written as one 11,720-line class, rendering **procedurally-generated primitives**, with **no GPU-driven rendering, no IBL/GTAO/TAA-class post pipeline, no occlusion, no HLOD**, and a **RAM-tiered quality ladder that never reached photorealism** — now collapsed to one FATAKA mode (done, commit `2a7ece6`).

## 2. Architecture map (as-built)

```
Touch/Gamepad → Java/ObjC shell (HUD, settings, audio) → JNI / C bridge
      ↓
NativeEngine (god-object)
  ├─ Render: GLES3 immediate mode, 1 program per stage, CPU culling by distance caps
  │    (34 NPC / 24 traffic / 360 m), CSM 2048×2, IBL-ish cubemap (partial), no MSAA resolve path beyond GLKView 4X
  ├─ World: static Algiers layout baked in AlgiersWorldData.cpp (142 buildings / 12 roads / 24 districts)
  ├─ Assets: 96 GLBs (CC0-claimed) streamed by GlbStreamLoader (768px tex) + 57 GLOBAL texture slots (2K)
  ├─ Vehicles: custom VehiclePhysics (suspension/steering) + UltraCarFleet procedural bodies
  ├─ Characters: HumanSkin.h (stride sync, clamped ±15 cm slope foot lift — NOT two-bone IK), GPU skinning in PBR shader
  ├─ AI: PedestrianAI (A*), TrafficSimulation, MissionSystem, SalatSystem (Islamic prayer state machine)
  ├─ Audio: AlgerianAudioBank + procedural WAVs + scraped MP3s (see LICENSES.md §2.4) + GameAudioIOS (positional hooks)
  ├─ Save: HMAC-signed blobs (AntiCheatCrypto) keyed to device
  └─ Anti-cheat: per-frame DzairShield integrity checks on input/telemetry
```

**Networking:** none (offline). **Save:** signed local blob only; no cloud. **Telemetry:** none off-device.

## 3. Findings — defects, risks, bottlenecks

### 3.1 Renderer (fatal for the realism mandate)
1. ⚠️→✅ **Quality tiers everywhere** — *fixed in `2a7ece6`* (4→1 mode; auto-FPS guard now breathes draw distance only).
2. **GLES3 / GLKit on iOS is a dead end** — GLKit deprecated iOS 12+; no bindless, no indirect draws, no compute, no TBDR-friendly tiler patterns. ❌ Cannot hit "Metal-class" quality on Apple silicon.
3. **No post stack**: ✅ verified absent — SSAO/GTAO, SSR, TAA, motion blur, DOF, bloom (selective/ HDR), filmic tonemap (ACES), color grading. Only a 2-tap "volumetric" cloud march in the sky shader and particle billboards exist.
4. **No occlusion culling / HLOD / instancing / indirect draw** — CPU-side per-mesh draw with distance caps; pop-in guaranteed on foliage, traffic, crowds.
5. **57-slot global texture atlas** — the entire world (facades, terrain, signage, interiors) must fit 57 texture slots; forces atlasing compromise, kills unique per-material normal/roughness/AO maps; 2K × 57 × RGBA8 ≈ **912 MB** worst-case GPU residency.
6. **GLB materials are flat** — AssetForge `PbrMaterial` = baseColor/metallic/roughness/emissive only; **no ORM/normal/AO maps embedded**; GLB texture realism entirely depends on external slots.
7. **CSM 2048/2 cascades** — OK but no PCSS/contact hardening; cascade boundary shimmering likely (🔬 visual check pending).
8. **No TAA ⇒ specular shimmer** on balcony wrought-iron/glass at distance; no FSR/DLSS-class upscaling path (irrelevant pre-Metal).
9. **IBL "approx"** — cubemap baked from 3 env shots; not GGX-split-sum with proper mip prefiltering verified in code; 🔬 validate.

### 3.2 Assets (the single largest gap vs. "real photographed Algiers")
10. **100% procedural primitives** — Maqam Echahid, Ketchaoua/Djamaa El Djazair mosques, Haussmann blocks, Casbah houses, police station, café, cars, humans: ALL built from boxes/cylinders/cones/spheres (818 `Add*` calls). No mesh has a scanned normal-mapped surface. **This cannot produce photographic realism, period.**
11. **Corrective comments admit it** — e.g. NativeEngine.cpp:7020 "…instead of swapping in low-poly cartoon GLB toy buildings" — the team already knew; the *pipeline* never got real assets.
12. **Fetch pipeline points at live CDNs at build time** — `fetch_ultra_assets.py` pulls from `cdn.mint.gg` + `api.polyhaven.com` (✅ current models CC0-claimed; ❌ no sha256 pinning, no OFL/CC-BY attribution table emitted).
13. **myinstants.com scraped MP3s in audio pipeline** — ❌ license-unclear, must not ship (see LICENSES.md §2.4). 24+ filename refs identified.
14. **No LODs anywhere** — every GLB renders at authored ~19–37 k tri; 96 models ≈ 2–3 M tri scene with no fallback ladder; mobile GPU will drown.

### 3.3 Characters / animation
15. **"Slope Foot IK" is not IK** — `HumanSkin.h` applies a clamped Y-lift to the whole foot (`±0.14–0.16 m`), not two-bone solve; feet will float/penetrate on stairs & rubble (Casbah alleys!).
16. **No head look-at solving** (a "look-at" weight exists, but no constraint solver against gaze targets).
17. **No motion matching / mocap clips** — locomotion = parametric stride sync (phase accumulator) + procedural arm swing; no captured gait library, no jebba/hijab cloth sim, no hit-reaction/ragdoll for combat victims (🔬 combat ragdoll presence: none found in ElBahdjaCore).
18. **Crowd AI = A* + radii steering** — no daily routines, no conversation staging, no reaction events beyond salat/coffee props; "believable reactions" not evidenced in code.

### 3.4 Vehicles
19. Custom suspension is simplified (spring/damper per wheel, class-limited accel) — not a tire-friction/grip model; no damage model persists visual deformation; lights/indicator emissives exist but **no working brake light / turn-signal logic verified** 🔬.
20. Cars common in Algeria are present by catalog (Symbol, Logan, Golf, Accent, i10, 207, Hilux, TMAX) ✅ — but bodies are procedural; glass/paint PBR response unverified under real IBL.

### 3.5 Performance / threading
21. **Zero SIMD/NEON** in engine hot paths — skinning/culling/math are scalar.
22. **Draw budget**: 34 NPC + 24 traffic + 57 texture slots; physics stepped on render thread; `StepSimulation` runs synchronously — frame spikes from mission/A* bursts are plausible ⚠️.
23. **Allocation discipline unknown** — grep shows no raw `new/delete` in NativeEngine.cpp (good); STL vectors reallocate in per-frame paths ⚠️ (needs `perf trace` — 🔬).
24. **GlbStreamLoader** — worker thread + 2-deep ready queue, time-budgeted uploads ✅ solid; but decodes RGBA8 → no ASTC/basis; memory peak ≈ full 2048² RGBA per slot before downscale.
25. **Anti-cheat on the hot path** — DzairShield per-frame integrity hashes; cost ⚠️ 🔬 (profile before keeping at 60 FPS).

### 3.6 UI / controls / platform
26. **GLKit deprecated** (iOS 12+); iOS deployment target 15 ✓ but GLES APIs are frozen — zero future driver fixes.
27. **Arabic-first HUD exists** (RTL strings, Arabic labels) ✅ but layout is manual canvas coordinates — no RTL-aware layout system; mirroring bugs likely on iPad (🔬).
28. **Touch controls** — virtual stick + buttons; camera collision handling exists? (`_btnCam`/auto-cam) ⚠️ 🔬.

### 3.7 Build / release / repo hygiene
29. **Assets are NOT in the repo** (≤500 MB app budget enforced at CI by APK re-extraction) — reproducibility depends on release artifacts; no content-addressable asset cache; ❌ unacceptable for a "production-grade" pipeline.
30. **No `LICENSES.md`** — created this audit (`LICENSES.md`).
31. **22 MB `Holoul-motion.tar.xz`** — unrelated Remotion video toolkit in repo root; flagged to owner for removal (not deleted — owner decision).
32. **No crash SDK / symbolication** — "zero glitches" mandate requires crash telemetry (MetricKit at minimum — no network egress required).
33. **CI never runs the game** — only unit tests + WorldValidator (CPU); no on-device GPU smoke test, no screenshot regression, no NaN/assert scan at runtime.

### 3.8 World content
34. **Static baked city** — no streaming/chunking/occlusion/HLOD; draw distance 360 m with hard caps → visible pop, no HLOD ring beyond.
35. **Authentic markers exist** (Maqam, casbah stairs, Bab El Oued, Kheda/ Djamaa, hanout signage, club murals, flags, zellige textures) but all are *procedural approximations* — the mandate "must look like a real photographed Algerian city" is unmet by construction.

## 4. What CANNOT be fixed by patching → replace/rewrite list
- Renderer → **replace with Metal (MSL) backend** behind a `RenderDevice` abstraction; keep GLES3 as Android-legacy fallback implementing the same interface.
- Asset pipeline → **replace procedural shipping assets with licensed scanned/photogrammetry assets** (Poly Haven/ambientCG/Sketchfab XC0…-license-verified), cooked at build time into **ASTC** with **LODs + HLOD**, recorded in LICENSES.md.
- Locomotion → **replace stride-phase sync with blend tree + two-bone foot IK + head look-at**; add **motion matching** only if perf permits (fallback: inertialization).
- Post pipeline → **write Metal post stack**: ACES filmic, TAA, GTAO, bloom, DOF (bokeh), motion blur, Mediterranean grade LUT.
- World → **chunked streaming + HLOD + HZB occlusion** (GPU-driven indirect).
- Anti-cheat → keep, but move off the frame hot path (job system) and gate by license-safe scope.

## 5. Target architecture (v20)

```
┌──────────────────────── iOS app (Swift-free, ObjC++ glue) ─────────────────────────┐
│  GameViewController (touch/HUD/RTL)  ⇄  Engine                                     │
│  ┌──────────────────────────────────────────────────────────────────────────────┐  │
│  │  Engine (C++20)                                                              │  │
│  │   ├─ Platform: iOS15+ (UIKit/CADisplayLink) · Android (GLES3 legacy)          │  │
│  │   ├─ Jobs: fiber-lite job system (render, streaming, audio, physics LODs)     │  │
│  │   ├─ ECS-lite: sparse-set entities for props/crowd/vehicles (archetype-free)  │  │
│  │   ├─ World: chunked cells (64×64 m) + HLOD ring + HZB occlusion + instancing  │  │
│  │   ├─ Render: IRenderDevice                                                    │  │
│  │   │    ├─ MetalRenderer (MSL): PBR GGX IBL · CSM 2048–4096 · GTAO · TAA ·     │  │
│  │   │    │   bloom · DOF · motion blur · volumetric fog · ACES + DZ LUT         │  │
│  │   │    │   ASTC texture arrays · argument buffers · indirect draw ·           │  │
│  │   │    │   tile-memoryless targets (TBDR!) · GPU culling                      │  │
│  │   │    └─ Gles3Renderer (Android legacy, frozen feature set)                  │  │
│  │   ├─ Physics: keep custom VehiclePhysics (validated) + character capsule;     │  │
│  │   │   add tire grip curve & persistent damage states                          │  │
│  │   ├─ Characters: skinned mesh + 2-bone IK + blend tree + head look-at +       │  │
│  │   │   cloth pins (jebba/hijab) via compute (Metal) / skinning in vertex       │  │
│  │   ├─ Audio: AVAudioEngine 3D positional + OCW (one-shot-voice) mixer;         │  │
│  │   │   CC0/PD library only (see LICENSES.md)                                   │  │
│  │   └─ Save: keep HMAC-signed blob; version-bump schema; migrate old saves      │  │
│  └──────────────────────────────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────────────────────────────┘
```
**Why Metal:** (a) only first-class API for Apple GPUs (TBDR) — tile memory, explicit barriers-free render passes; (b) required for indirect/argument-buffer GPU-driven rendering; (c) removes 12 years of GLES driver debt; (d) the task's 60 FPS mandate on modern iPhones is only honestly achievable here. **Why keep C++ core:** 9,600 tested LOC (world/traffic/missions/salat/anticheat) are portable and passing — rewriting them adds risk, not quality. **Why not Unity/Unreal:** license/size/engine-mandate (custom Metal allowed and preferred here; also keeps ≤500 MB budget sane — Unreal templates alone exceed it).

## 6. Phased implementation plan (commit per system, CI green at each step)

| # | System | Deliverable | Exit gate |
|---|---|---|---|
| S1 | `RenderDevice` abstraction + GLES3 backend wraps existing engine | Zero behavior change; Werror tests green | 42/104/60 pass |
| S2 | **Metal backend** — device/swapchain/PSO/ASTC textures/mesh+IBO; port the 12 shaders to MSL | IPA builds on macOS CI; renders Maqam scene | `build-ipa.yml` green |
| S3 | Post stack in MSL: ACES + Mediterranean LUT, TAA, bloom, GTAO, DOF, motion blur, volumetric fog | 60 FPS @ 1290×2796 (iPhone 15) 🔬 on-device | GPU frame ≤ 16.6 ms |
| S4 | World streaming: 64 m chunks, HLOD, HZB occlusion, instanced props (palms, lampposts, HLM dishes, laundry) | No pop-in ≥ 60 m; ≥ 1500 draw calls → < 150 | Metal frame capture |
| S5 | Assets: replace procedural ships/vehicles/landmarks with licensed scanned PBR GLBs (ASTC, LOD0–LOD3) | LICENSES.md complete; visual audit pass | Asset manifest + CI license check |
| S6 | Characters: real skinned meshes + blend tree + foot IK + head look-at + jebba/hijab cloth | 104/104 humanskin green + new mocap-gait tests | WorldValidator ≥ baseline |
| S7 | Vehicles: keep catalog, rebase on real GLBs; tire grip curve; brake lights; damage meshes (dent states) | Traffic AI unchanged; 60 FPS with 24 cars | VehiclePhysics tests green |
| S8 | Audio: purge myinstants; CC0/PD chaabi/adhan/ambience; AVAudioEngine positional | License gate green | Splice reviewed |
| S9 | UI/HUD: RTL layout system (constraint-based), haptics, camera collision polish | iPad + iPhone layouts pass | Screenshot diff |
| S10 | QA: runtime NaN/clipping/frame-drop detector baked into DEBUG builds; MetricKit crash hook; CI asset/license gate | Zero critical glitches across 3 playthroughs | Release checklist |

**Sandbox reality (must be explicit):** this environment has no GPU and no Xcode; Metal compiles/runs only via `build-ipa.yml` (macOS runner). Network egress is limited to GitHub/npm/PyPI hosts — **polyhaven.com & cdn.mint.gg are unreachable here**, so S5/S8 asset pulls must run in CI or with user-supplied archives; every external fetch gets sha256 + LICENSES.md row before merge. All CPU-verifiable work (core tests, WorldValidator, license gate, NANs in sim) is verified locally per commit.

## 7. Test & quality gates (kept green at every commit)
- `make CXXFLAGS="-std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElBahdjaCore/Public" all` → **42/42 · 104/104 · 60/60 · WorldValidator PASS** (current baseline ✅).
- New: Metal compile gate in `build-ipa.yml` (fail on any MSL error), asset-manifest license gate, and (S10) headless sim-NaN soak (3600 ticks → 36,000).

## 8. Commits in this overhaul so far
- `2a7ece6` — **FATAKA single quality mode** (deletes 4-tier ladder, quality UI, RAM-tier decode paths). Tests green.
- `b3eeec5` — Phase-0 audit report + architecture plan + LICENSES.md (license inventory incl. myinstants quarantine).
- `7763967` — S1a RenderDevice contract + NullRenderDevice CPU reference backend (28 unit tests, full suite green).
- `66582e4` — S2a FATAKA PBR pipeline ported to MSL (`FatakaShaders.metal`, v20.0.0/build 23); Metal.framework linked. NOT compile-verified locally (no Metal toolchain in sandbox) — gate = `build-ipa.yml`.
- `7e69b79` — IPA CI: `xcodebuild -downloadComponent MetalToolchain` (Xcode 16 ships metal as on-demand component) + step 3b purge of legacy myinstants barks/SFX + `--synth-only` regeneration path + LICENSES.md updates.
- `b475a41` — step 3b fix: synth-only transcodes barks to AAC `.m4a` (iOS inventory scan ignores `.ogg`) and verifies `.m4a` presence (was failing on `.ogg` ls).
- `41d566b` — step 3b hardening: neural TTS (edge-tts→gTTS) → deterministic in-repo formant placeholder fallback (seeded, stdlib+ffmpeg only, license-free, honestly labeled `formant-fallback`); `probe_duration` parses ffmpeg stderr when ffprobe is broken/missing. Verified end-to-end offline: 21 barks → `.m4a` exit 0.
- `647eef6` — chore: drop stray `__pycache__` bytecode from repo; ignore `__pycache__/`.
- `0fb372a` — S2b MetalRenderer: `FatakaMetalUniforms.h` (static_assert'd 432/1152/32/48B ABI vs MSL), `FatakaMetalRenderer.h/.mm` (full IRenderDevice Metal backend: ASTC/sRGB/depth textures, MSAA TBDR resolve, depth-only pass extension, device dummy LBS buffer, per-mesh LBS upload, attachment-usage guards), `fataka_shadow_fragment` in MSL. NOT WIRED into engine yet (S2c).
- `00deb30` — docs: record S1a/S2a/S2b in this log.
- `6347417` — IPA step 3b hardened: pip TTS install best-effort (formant fallback needs no network); failures surface as `::error::` annotations.
- `df7b67b` — barks emitted directly as AAC `.m4a` (root-caused IPA 3b "0 voice barks": bark path encoded via libvorbis, not guaranteed in Homebrew ffmpeg; SFX used PCM and passed). Verified offline 21/21.
- `a2a21b3` — IPA workflow triggers on the bark-synth tool path too (dispatch is 403 for this token; path filter is the trigger).
- `3f4e178` — **regression fix (df7b67b):** bark container now mode-aware — `.ogg`/Vorbis for Android full bank (its verify gate greps `voice_*.ogg`), `.m4a`/AAC for iOS synth-only. Both modes verified offline 21/21. Android APK green again.
- `27cbc3f` — Metal iOS compile fixes from real toolchain: `MTLPixelFormatDepth32Float_Stencil8` (no 24D+S on iOS); free helpers friended into MetalRenderer for `impl_` access.
- `6727456` — **iOS IPA BUILD GREEN (run 48255016488, all 11 steps incl. step 6 Metal compile + step 9 release publish). Android APK green (48255016460). C++20 CI green (48255016538).** S2a/S2b compile-verified on real Metal toolchain. On-device rendering NOT yet validated (S2c scope).
- `40ea0fd` — **Sky dome + terrain ported to MSL; wired into the Metal frame path.** `fataka_sky_vertex/fragment` (Rayleigh+Mie, marine band, sunset arc, cumulus/cirrus FBM, moon/stars, filmic rolloff) + `fataka_terrain_fragment` (4-texture splat, Maqam esplanade ring, cliff rock reveal, dust, damp puddle IBL, CSM PCF, filmic grade). New `FatakaSkyUniforms` (144 B, buffer(4)) + `MetalRendererSetSkyUniforms`. Sky PSO = depth-off MSAA-4X fullscreen (drawn first); terrain PSO = depth LessEqual+write, no cull. `MetalPushFrameUniforms` now runs before sky/terrain. **All three CI lanes green on `40ea0fd`** (IPA `48269513889` 5m29s, Android `48269513828`, C++ `48269513838`). Still unported: water, particles, flags (no MSL entry points — remain inert in Metal mode).
- `0dd8d50` — **S2c: NativeEngine Metal backend wiring + CAMetalLayer shell.** Engine gains `InitMetal`/`SetMetalLayer`/`MetalDevicePtr`/`SetMetalEnabled`; `gMetalBatchSink` mirrors every `UploadRawBatch` into an `IRenderDevice` mesh; `RenderExternalGlb(Vehicle)`/`RenderBatch`/`RenderPbrMesh`/`RenderHumanMeshTinted` dispatch Metal draws; shadow pass is depth-only single-cascade (1x MSAA PSO + depth bias) reusing the GLES caster list; main pass resolves 4X MSAA into the CAMetalLayer drawable; procedural IBL cubemap baked straight into Metal (all 5 mips); world textures uploaded with blit-generated mips; iOS shell is GLKView-free (`FatakaMetalView`, BGRA8Unorm, maxDrawableCount=3), keeps an incomplete-FBO EAGLContext so legacy GLES calls stay inert; `RenderDevice.cpp` added to the iOS target (validators). First two attempts failed CI: namespace confusion (`ElBahdja::Render` vs `::Metal`) + missing `RenderDevice.cpp` in the target; fixed in `1089548`/`2ab555b`.

**CI health 2026-12-10:** all three lanes green on `2ab555b` (IPA `48265677828`, Android `48265677925`, C++ `48265677674`). S2c is **build-green, not device-validated**: (a) no GPU here, (b) the MSL sky dome / terrain / water / particles / flags have no entry points yet (they no-op in Metal mode — the clear color shows through), (c) far CSM cascade unported (single 2048² cascade), (d) GLES GLB humans bind LBS-14; wheel rig binds its raw 8-float clusters. Remaining S2 gate item: **"renders Maqam scene" — needs a physical device with the IPA installed.** Install path: unsigned IPA sideload (Sideloadly/AltStore/`ios-deploy`); expect a scene with buildings/Maqam/NPCs/vehicles over the fog clear color, no sky/terrain/particles yet.

## 9. Open risks & owner decisions needed
1. **Mint.gg CC0 re-verification** (LICENSES.md §2.1) — if unverified, swap 96 GLBs (CI job, not this sandbox).
2. **Removing `Holoul-motion.tar.xz`** from repo root (22 MB, unrelated Remotion toolkit) — owner approval required.
3. **Asset CDN reachability** — asset fetching must happen in CI or from user-provided offline packs.
4. **App size ≤ 500 MB** — ASTC 6×6/4×4 + selective 4K on hero assets only (Maqam, monuments, hero car interiors).
5. **Crash telemetry budget** — MetricKit (on-device, no network) recommended; adding a network crash SDK changes privacy posture → owner decision.

---

## 10. Addendum — v20.0.0 batch 3 (commits `6ccf664` … `4df639e` + current), Dec 2026

**Commits recorded (all on `arena/c7db1089-absorbs`, CI green where noted):**
- `6ccf664`, `a6fdeb7` — iOS launch crash root-cause & fix (Metal `CreateMesh` vs `ValidateMeshDesc` unresolved symbol at app start) — RELEASED to the public v19.0.0 IPA.
- `ce8806e` — Metal std::max type mismatch (iOS lane compile). **v19.0.0 IPA republished** (`Game.ipa`, 268,792,335 B, in `elbahdja-v19.0.0` release, auto-published by `build-ipa.yml`).
- `371fa4d` — **External-GLB Metal invisibility root cause** (`RenderExternalGlb` required a GLES VAO; on iOS `glReady_ == false` ⇒ hero/NPCs/cars/ships/buildings ALL returned silently — "شخصيات اختفى"). Metal-aware guard, LBS NaN/Inf audit → rigid bind-pose fallback, procedural smooth-shaded anatomical human fallback for hero AND NPCs (6-tone realistic skin palette + full outfit), 24 m Maqam "floodlight aura" billboard removed (Metal + GL), GLB decode cap 768→1536 (both platforms), world non-hero texture cap 1024→1536, `anisoCap 16`, env cube 64²/6 mips, vibrance (saturation) +0.10–0.16 on all 4 time-of-day palettes, missing-texture slots marked uploaded **only on success** (permanent 1×1 dark placeholder = the giant sky square, incl. flag slot 47), `MockGLES3.h` host syntax-check harness (passes warning-clean on Linux).
- `022d83f` — ObjC ivar default-member-initializer fix (native build failure) — **CI iOS/Android/C++ all green; v19.0.0 IPA + APK republished automatically.**
- `4df639e` — **5 new realistic CC0 cars** baked to single-prim GLBs (`Tools/merge_glb_single_prim.py`): Innerscene Red Sedan / Blue Hatch / Charcoal SUV / Crew Pickup (CC0, via `Wenhuaren5/car-dna`) + Spectral GT-RS (CC0, via `JaronKBragg7337/spectral-gt-rs`). Slots **100–104**.

**Current uncommitted-delta (this batch, committed with this addendum):**
- `EXT_GLB_COUNT`/`DZ_EXT_GLB_COUNT` 100→**105**; stream caps raised to **160,000 verts / 520,000 indices** (loaders Java+iOS, DzairShield `kMaxVerts/kMaxIndices`).
- **UltraCarFleet procedural loft renderer RETIRED from every draw path** (`RenderUltraCar` → realistic CC0 GLB substitute via `kShowcaseGlbSlots`/`kShowcaseGlbNamesAr/En`; names in HUD are the substitute car's name). Traffic, showroom 41..96, carjack swaps, shadow pass all render realistic CC0 cars. Mesh-car placeholder in airports/police/cruisers now substitutes slot 0/1 before falling back to `meshCars_`.
- AI traffic **28 → 36** live cars (spawn + draw cap + settings clamp).
- iOS workflow injects the 5 new GLBs into the frozen v18 APK asset tree + manifest (→ **105/105 GLBs**); Android APK stages the same 5 (→ 105); `build-ipa.yml`/`elbahdja-android-apk.yml` assertions updated to 105; integrity manifest hashes the new cars; CREDITS.md §5.1 records sources & licenses (CC0 1.0).

**Known gaps / open items (carried, not fixed in this batch):**
- `maxAniso_` runtime clamp still 1–8 (anisoCap=16 has no effect until clamp raised).
- `kEnvCubeMipCount` (6) vs hardcoded mip-5 sites — unverified on Metal.
- GLB humans have NO per-instance skin-tone tint path; variety comes from the procedural fallback + catalog skin spread. Full LUT-based skin variety = needs skinned-shader work.
- Driving-physics repos (Pacejka/tire-friction-circle from open-source physics repos) NOT yet integrated — roadmap: stage 1 current fix review, stage 2 Guo/`Car Physics for Games`-class tire model port, stage 3 suspension/damage. **Requires user review of which repo to adopt (license).**
- Buildings: GLB albedo cap 1536 (2×) done; geometry-level multi-fold detail = S5 asset phase (scanned PBR GLBs), not reachable in this sandbox (network-limited).
- On-device validation of this whole batch is outstanding (no GPU in sandbox); gate = 3 CI lanes + S2 device test.

---

## 11. Addendum — v20.1.0 batch (CarConcept halo, friction-ellipse physics, building detail ×1.8)

- `GH_KhronosCarConcept.glb` slot 105: Khronos glTF-Sample-Assets "Car Concept" (Unity Fan, Sketchfab CC0). Merged 162,766 verts / 213,347 tris / 640,041 idx → single prim, 7.9 MB baked atlas. Decode caps now **192,000 / 704,000** (Java + iOS + `DzairShield.h` + merge tool). Showroom halo; NOT in AI traffic rotation (frame budget). `EXT_GLB_COUNT` = 106.
- Physics: longitudinal weight transfer + combined-slip friction ellipse (`CarSimulator::Substep`); ESP intact; 42/42 core tests green; WorldValidator unaffected (traffic sim does not use `CarSimulator`).
- Buildings (live `AlgiersBuilders.h` + re-baked `AlgiersHaussmannBuilding/CafeElBahdja/CasbahHouse/DistrictChunk.glb`): vivid shutter cycle (cobalt/teal/green/ochre), bougainvillea (facade flower boxes + balcony cascades + Casbah doorway), geranium boxes, 2 laundry lines with vivid cloth per facade, coral+gold signage band, plaster cracks, TV yagi antennas (rook), rooftop bougainvillea urn, terracotta re-saturated. Regenerated GLBs committed.
- iOS/Android workflows stage slots 96..105 idempotently; both lanes assert **106/106**; native-ci asserts **40 GLBs**; integrity manifest hashes `GH_KhronosCarConcept.glb`; CREDITS §5.1 + CHANGELOG v20.1.0.
- STILL OPEN: on-device gate (S2); building geometry *scan-level* detail = S5 (network/CI-fetch); GLB-human skin-tone tint; mint.gg CDN re-verification; building saturation is material-level (vibrance) + baked palette — no PBR texture work this batch.
