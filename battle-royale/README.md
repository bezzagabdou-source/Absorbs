# BLACKZONE: WARFRONT — 4km² Browser 3D Battle Royale (Phase 1)

A runnable, modular AAA-style 3D Battle Royale shooter built with **Three.js `0.170.0` (WebGL2 ES modules)**, **Rapier3D WASM `@dimforge/rapier3d-compat 0.14.0`** (with deterministic SpatialHash + capsule fallback), procedural PBR canvas textures, Web Workers for terrain chunks & AI navigation, custom triplanar terrain shaders, post-processing, WebAudio 3D synthesizer, 27 procedural weapons & attachments, 14 unique POIs, and 99 intelligent AI bots.

> Note: Three.js `0.170.0` and Rapier3D `0.14.0` are pinned and vendored locally inside `./vendor/` so the game runs reliably offline and in restricted sandboxes without external CDN breakage.

## Quick Start

Serve the `battle-royale/` folder with any static HTTP server (required for ES modules and Web Workers):

```bash
cd battle-royale
python3 -m http.server 8080
```

Then open `http://localhost:8080` in a modern WebGL2 browser (Chrome, Edge, Firefox, Safari).

## Architecture Overview

- **`js/core/`** — Fixed-timestep 60 Hz accumulator loop (`GameLoop`), `WorldECS`, `EventBus`, `ObjectPool`, `InputManager` (rebindable + touch), `Storage` (auto-detected quality preset), `MathUtils` (seeded PRNG, Simplex 2D, ridged, domain warp), `Constants`.
- **`js/data/`** — `WeaponsData` (27 weapons + 7 attachment slots + learnable recoil patterns), `ItemsData` (ammo, armor, helmets, backpacks, meds, cash, keycards, Buy Station catalog), `POIData` (14 POIs + river/lake/roads/railway/bridges), `BotNames` (personalities, camo palettes, 4 difficulties), `I18n` (English + Arabic RTL).
- **`js/world/`** — `TerrainMath` (shared across main thread & workers), `ChunkManager` (128m chunks, 3 LODs with skirts, frustum culling), `WaterSystem` (animated Fresnel/foam/depth shader + swimming), `BuildingKit` (modular enterable buildings, doors, stairs, ladders, rooftops, Gulag arena), `PropsSystem` (instanced trees/rocks/bushes/wind grass/bridges/rail/vehicles/power lines), `MinimapRenderer` (minimap + full tactical map).
- **`js/rendering/`** — `TextureGenerator` (procedural PBR albedo/normal/roughness/AO), `MaterialLibrary` (wet-surface PBR + 6-layer triplanar terrain splatting shader), `SkyAndWeather` (Preetham sky, clouds, stars, moon, PMREM IBL, rain/snow), `LightingSystem` (multi-cascade shadow tracking + flash pool), `PostProcessing` (`EffectComposer`: GTAO on Ultra, Bloom, Color Grading/Vignette/Grain/Damage CA/ADS DOF/Motion Blur, SMAA/FXAA, OutputPass), `VFXSystem`, `CharacterModel`, `WeaponModels` (all weapons + visual attachments + RTT 8x sniper scope).
- **`js/physics/`** — `SpatialHash`, `PhysicsWorld` (Rapier3D WASM init + fast capsule/AABB/slope/stair/mantle/swept raycast solver), `BallisticsSystem` (hitscan <100m, ballistic projectiles ≥100m with gravity, drag, falloff, penetration, hit zones).
- **`js/weapons/`** — `WeaponSystem` (sway, bob, inertia, recoil patterns, fire modes, reloads, inspect, ADS, RTT scope), `ThrowablesSystem` (frag, smoke, flashbang, stun, molotov, knife melee, heartbeat sensor).
- **`js/loot/`** — `LootSystem` (seeded POI-tier tables, floor items, crates, lockers, cargo supply drops), `InventorySystem` (backpack capacity/weight, drag-and-drop, armor plates, healing channels, gas mask).
- **`js/ai/`** — `BehaviorTree`, `NavSystem` (async `workers/navWorker.js` A* + cover/sniper spots), `PerceptionSystem` (vision cone, light/smoke modifiers, hearing, memory), `BotManager` (99 bots / Squads of 3, staggered LOD AI).
- **`js/audio/`** — `AudioSystem` (WebAudio 3D positional synthesized gunshots, reverb, footsteps, explosions + tinnitus, bullet crack, ambience, plane drone, heartbeat).
- **`js/rules/`** — `GameRules` (100 participants, cargo plane drop, parachute, 7-phase shrinking zone, supply drops, Gulag 1v1, contracts), `PlayerController` (FPS/TPS movement suite).
- **`js/ui/`** — `HUD`, `MenuUI`, `InventoryUI`.
- **`workers/`** — `terrainWorker.js` and `navWorker.js`.

## Default Controls (Rebindable in Settings)

| Action | Key |
|---|---|
| Move | `WASD` |
| Look | `Mouse` (click canvas to lock) |
| Sprint | `Shift` |
| Jump / Deploy / Parachute / Vault | `Space` |
| Crouch / Slide (while sprinting) | `C` |
| Prone | `Ctrl` |
| Fire / ADS | `Left Click` / `Right Click` |
| Reload | `R` |
| Switch Weapon | `1` `2` `3` or Mouse Wheel |
| Fire Mode | `B` |
| Interact (Doors, Crates, Loot) | `E` |
| Armor Plate / Use Med | `4` / `5` |
| Throw Grenade | `G` |
| Melee Knife | `V` |
| Heartbeat Sensor | `H` |
| Lean Left / Right | `Q` / `X` |
| Inspect Weapon | `I` |
| Toggle 1st / 3rd Person | `P` |
| Inventory (Drag & Drop) | `Tab` |
| Full Tactical Map (Right-click Ping) | `M` |
| Buy Station | `F` |
| Debug Profiler | `F3` |
| Pause | `Esc` |
