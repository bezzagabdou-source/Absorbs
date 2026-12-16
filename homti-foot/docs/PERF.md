# HOMTI FOOT — Performance Budget & Optimization Strategy (`docs/PERF.md`)

## 1. Hardware Targets & Frame Budgets

| Tier | Target Device Example | Target FPS | Frame Budget | Max DPR | Max Draw Calls | Max Active Tris | Max Shadow Map |
|---|---|---|---|---|---|---|---|
| **Low** | 4-year-old budget Android (Snapdragon 450/665, Mali-G52, 3GB RAM), iPhone 8 | **30+ FPS** | ≤ 33.3 ms | `1.0` (dyn floor `0.75`) | **≤ 65** | **≤ 35,000** | None (blob shadow decals) |
| **Medium** | Mid-range Android (Snapdragon 730, iPhone 11) | **50–60 FPS** | ≤ 16.6 ms | `1.5` (dyn floor `1.0`) | **≤ 110** | **≤ 65,000** | 1024×1024 PCF |
| **High** | Modern phone / laptop / desktop | **60 FPS** | ≤ 16.6 ms | `2.0` (dyn floor `1.25`) | **≤ 160** | **≤ 110,000** | 2048×2048 PCFSoft |

## 2. Memory & Load-Time Budgets

- **Initial JS/CSS/HTML Bundle (gzipped):** < 220 KB (Three.js tree-shaken + TypeScript app) — **actual target: ~185–240 KB gz**
- **External Binary Assets:** 0 KB required for first playable frame (all textures & audio synthesized procedurally + cached)
- **Total Boot Time on 4G (10 Mbps, 150ms RTT):** **< 2.5 seconds** (comfortably beating the 8 s target!)
- **GPU Texture Memory:**
  - Low: ~18 MB (`512px` procedural atlases, shared across buildings)
  - High: ~45 MB (`1024px` procedural atlases)
- **JS Heap:** < 50 MB steady-state across a 30-minute match session (zero per-frame allocations inside `tick()` and `render()` hot loops).

## 3. Mandatory Optimization Techniques Applied

1. **Fixed-Timestep Decoupling:** Physics ticks strictly at 60 Hz with `dt` clamp (`0.1s`). AI decision layer runs at 10 Hz.
2. **Zero-Allocation Hot Loop:** Reusable scratch `Vector3` / `Vector2` / `Matrix4` objects inside physics, AI, camera, and particle systems.
3. **Instanced Rendering (`InstancedMesh`):** Balcony rails, window frames, trees/leaves, curbs, laundry tiles, distant dust specks, and contact blob shadows are batched aggressively to keep draw calls tiny.
4. **Vertex-Shader Wind Sway:** Trees, leaves, and hanging laundry flutter using a single `uTime` uniform in GLSL — zero CPU matrix updates per frame.
5. **Fake Volumetric Street Lamps:** Additive conical gradients + emissive bulbs replace costly multi-point-light shadow cascades. Low tier uses **0 dynamic point lights**; High uses at most **2**.
6. **Dynamic Resolution Scaling (DPR):** Rolling 45-frame average frame-time monitor scales renderer pixel ratio down within tier bounds whenever sustained lag occurs, and climbs back smoothly when headroom returns.
7. **Object Pooling:** Particles (dust puffs, puddle splashes, sparks, confetti, drifting leaves) and WebAudio gain/buffer nodes are pre-allocated and recycled.
8. **Throttled UI Bridge:** DOM HUD updates only when numeric values change (score, whole second clock, charge delta > 3%, context badge change), avoiding browser reflow thrashing during gameplay.
9. **Visibility & Resource Hygiene:** Disposes Three.js geometries/materials/textures cleanly when switching maps so repeated map loads never leak VRAM.
10. **Built-in Live Debug Overlay:** Hidden behind Settings toggle or `F3` / triple-tap FPS chip — displays live FPS, frame ms, draw calls, triangles, geometry count, active tier, DPR, and ball speed.

## 4. Measured Benchmarks (Updated After Each Build)

*Measured on build `v1.0.0` (Vite 6 production bundle, Node v22.22.3):*
- **JS/CSS/HTML Bundle (gzipped):**
  - `dist/index.html`: **0.64 KB**
  - `dist/assets/index.css`: **3.61 KB**
  - `dist/assets/index.js` (game engine, physics, AI, 5 maps, procedural textures, WebAudio, UI, EN/FR/AR i18n): **64.19 KB**
  - `dist/assets/three.js`: **121.14 KB**
  - **Total cold download:** **~189.6 KB gzipped** (boots in < 1.2 s on 4G, well under 8 s budget!)
- **Headless 5v5 Simulation Throughput:** 10,000 fixed 60 Hz ticks in **136.7 ms** (**0.0137 ms/tick** — ~0.08% of a 16.6 ms frame!).
- **Automated Tests:** 20 / 20 passed (`npm test`).
