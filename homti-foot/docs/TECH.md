# HOMTI FOOT — Technical Architecture (`docs/TECH.md`)

## 1. Core Tech Stack & Justifications

| Layer | Choice | Justification |
|---|---|---|
| **Renderer** | **Three.js (WebGL2)** | Mature, battle-tested mobile Safari/Chrome WebGL2 coverage; lightweight tree-shaken ES build; supports `InstancedMesh`, custom GLSL shaders (sky, wind sway, water puddle, sweat/dirt mask), ACES Filmic tone mapping, and graceful WebGL context-loss handling. Optional WebGPU detection hook logs support readiness without breaking budget phones. |
| **Build & Language** | **Vite 6 + TypeScript (strict)** | Fast ESM bundling, native tree-shaking, code-splitting, strict null/type safety, tiny runtime overhead, static output ready for Vercel or GitHub Pages. |
| **Physics** | **Custom Deterministic Fixed-Timestep 60 Hz CCD Engine (TypeScript)** | Explicitly evaluated against **Rapier WASM** (~900 KB gz WASM + async init latency) and **cannon-es** (~130 KB gz, heavier GC allocations). Pure-TS sub-stepped CCD physics (inspired by `OpenPitchbox` `SimBall`) delivers **0 KB external WASM**, instant boot on 4G, zero tunneling (`MAX_STEP = 0.08m`), exact arcade-realistic Magnus curl, 100% deterministic replays, zero per-tick allocations, and instant headless Node testing. |
| **Architecture** | **Decoupled Headless Simulation + ECS-Style Entities + Renderer + Thin UI Overlay** | Game engine runs purely outside DOM/UI frameworks (`requestAnimationFrame` + fixed 60 Hz accumulator). UI receives throttled HUD snapshots (~15–20 Hz or on discrete events) ensuring zero layout thrash on weak Android WebViews. |
| **Assets & Compression** | **Procedural PBR CanvasTexture Atlases + Instanced/Merged Low-Poly Geometry** | Zero blocking 15–30 MB glTF downloads. Procedural diffuse/roughness/bump/emissive atlases generated synchronously on worker/offscreen canvas in < 250 ms (`512x512` Low, `1024x1024` High) with mipmaps and anisotropy adapted per tier. Asset loader supports glTF/GLB + Draco/KTX2 extension hooks for future drop-in packs. |
| **Audio** | **WebAudio API Procedural Engine + Spatial Bus + Voice Pooling** | Zero-KB download, instant low-latency playback, surface-dependent ball/footstep synthesis, Algerian darbouka/mandole loop sequencer, spatial panner/attenuation, ducking during goals, and Web Speech / formant fallback for short Darija shouts. |
| **UI Layer** | **Lightweight Vanilla TypeScript + CSS Custom Properties (Zero Heavy Runtime Framework)** | Cuts ~45 KB+ gz React/framework overhead, gives instantaneous DOM mount, razor-sharp 60 FPS CSS transforms for virtual joystick/banners/wipes, full RTL (`dir="rtl"`) support via logical CSS properties, and notch `env(safe-area-inset-*)` support. |
| **Storage** | **IndexedDB + localStorage fallback** | Persists profile, settings, career, tournament progress, shop unlocks, daily streak, best times, and custom controls completely offline with zero backend required. |
| **Backend (Optional)** | **Feature Flag (`VITE_ENABLE_FIREBASE`, default `false`)** | Optional leaderboard interface stub behind strict flag so app runs 100% offline cleanly with zero failed network calls. |
| **PWA** | **Web App Manifest + Service Worker (`public/sw.js`)** | Installable fullscreen landscape mobile web app, offline cache-first static asset strategy (registered in production builds only). |

## 2. Directory Structure

```
homti-foot/
├── docs/              # GDD, TECH, SOURCES, ASSETS, PERF, TESTPLAN
├── public/            # manifest.webmanifest, sw.js, icons/
├── src/
│   ├── main.ts        # Boot entry, error boundary, PWA register, resize/orientation lock
│   ├── core/          # Loop, FixedTimestep, EventBus, Math, Ratings, Storage, QualityTier, Benchmark, I18n, AssetLoader, FeatureFlags, Types, Constants
│   ├── physics/       # BallPhysics (CCD + Magnus + Surfaces), PlayerPhysics (kinematic slide/momentum), Collisions (walls, cars, stones, curbs)
│   ├── ai/            # TeamAI, GoalkeeperAI, Steering, Personalities, TrafficAI
│   ├── entities/      # PlayerEntity, BallEntity, VehicleEntity, ParticlePool
│   ├── gameplay/      # MatchSim, Rules, Modes (Quick, Tournament, Career, Skills, Penalties), ReplayRecorder, Progression, DailySystem
│   ├── render/        # SceneManager, SkyShader, LightingRig, PlayerRig (skeleton + animations + IK), VehicleFactory, TextureAtlas, StreetRenderer, CameraRig, PostFX, DustFX, ReplayClipExporter
│   ├── audio/         # SoundEngine, AmbienceSystem, MusicSequencer, DarijaVoices
│   ├── maps/          # MapDefinitions (5 streets), CiteDesBlocs, Casbah, ToitsRouges, PlaceDeLaCite, RueDeVillage
│   ├── data/          # Players, Teams, Cosmetics, Localization (en/fr/ar), Wilayas, Challenges, CareerStory
│   └── ui/            # UIManager, Screens (Menu, Setup, Career, Tournament, Skills, Shop, Daily, Settings, Pause, Results, Tutorial), HUD, TouchControls, DebugOverlay, GoalBanner
├── tests/             # Automated Node/Vitest-style verification suite (physics, AI, storage, input, perf smoke)
├── tools/             # Build/check utilities & zip packager script
├── index.html
├── vite.config.ts
├── tsconfig.json
└── package.json
```

## 3. Coordinate System & Units

- **Units:** Metres (`m`), seconds (`s`), kilograms (`kg`), radians (`rad`).
- **Axes:** Right-handed Y-up (Three.js standard):
  - `x`: Pitch length (goal-to-goal), centered at `0`. Home attacks `+x`, Away attacks `-x`.
  - `z`: Pitch width (across the street between the apartment block at `-z` and shops at `+z`).
  - `y`: Height up from asphalt (`0.0 = street surface`, sidewalk curb `+0.16m`).

## 4. Quality Tiers & Auto-Benchmark

On first launch, a lightweight 3-second micro-benchmark (rendering 60–180 off-HUD warmup frames of the hero scene with instanced cubes/lights) computes average frame ms and assigns:

| Setting | **Low** (Budget 4yr Android) | **Medium** (Mid phone) | **High** (Flagship / Desktop) |
|---|---|---|---|
| **DPR Cap** | `1.0` (dynamic floor `0.75`) | `1.5` (dynamic floor `1.0`) | `2.0` (dynamic floor `1.25`) |
| **Shadows** | Blob/contact shadow decals only | 1024px PCF directional shadow | 2048px PCFSoft directional shadow |
| **Player Mesh LOD** | ~1.0k tris | ~1.7k tris | ~2.2k tris |
| **Street Lights** | Emissive bulbs + fake cone meshes (0 extra point lights) | 1 warm point light + cones | 2 warm point lights + cones + rim fill |
| **Puddle Gloss** | Flat wet tint | Specular roughness map | Animated planar-style reflection tint + sheen |
| **Particles** | 40 dust/leaf pool | 110 dust/leaf/spark pool | 220 dust/leaf/spark/insect pool |
| **Post FX** | ACES tone mapping (native WebGL) | ACES + vignette/color grade CSS | ACES + additive sun bloom halo + film grain/vignette |
| **Texture Atlas** | 512px | 512px–1024px | 1024px |

Users can override manually at any time in **Settings → Graphics**. Dynamic DPR scaling adjusts resolution down smoothly if frame times stay above `34 ms` (targeting steady 30+ fps on Low and 60 fps on Medium/High).

## 5. Error Handling & Resilience

- Global `window.onerror` and `unhandledrejection` boundary displays a friendly bilingual recovery overlay with Reset/Reload button.
- WebGL2 probe checks availability; if WebGL is unavailable, renders a clear friendly fallback message explaining hardware acceleration requirements.
- `webglcontextlost` / `webglcontextrestored` listeners pause simulation safely and recover materials.
- Safe `localStorage`/`IndexedDB` wrapper handles quota errors and private browsing mode seamlessly in memory.
- Loading screen features Darija football tips, progress bar, and retry handler if any async step fails.

## 6. Deployment Strategy

- Static production build in `dist/` via `npm run build` (`vite build`).
- Base path relative (`./`) so the same bundle deploys cleanly to **Vercel**, **Netlify**, **GitHub Pages**, or any subdirectory/ZIP host.
