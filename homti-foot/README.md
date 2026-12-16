# Homti Foot — mobile street-football game

The standalone game package lives here so it can ship as a static PWA without changing the existing Next.js application in the repository root.

## Run locally

From repository root:

```sh
npm --prefix homti-foot install
npm --prefix homti-foot run dev
```

Open the local Vite URL in a recent browser. Use landscape orientation for the playfield. Touch the virtual stick to move, hold shoot to charge, tap pass, hold sprint, and press `F` to show performance telemetry. Keyboard: WASD/arrows move, Shift sprints, Space charges/shoots, E passes, Q skill, Escape pauses.

## Build and test

```sh
npm --prefix homti-foot run test
npm --prefix homti-foot run build
npm --prefix homti-foot run preview
```

The static build is `homti-foot/dist`. In Vercel, import this GitHub repo, set **Root Directory** to `homti-foot`, **Build Command** to `npm run build`, and **Output Directory** to `dist` (Install Command: `npm install`). The `vercel.json` integration can use these same build/output settings. For iPhone: open the deployed HTTPS URL in Safari, tap Share → **Add to Home Screen**, then launch from the new icon; rotate to landscape for the game view.

## Simulation backend

The C++20 source and C ABI are in `src/core/cpp`. The package currently uses the deterministic TypeScript fallback because this build environment has no Emscripten/CMake toolchain. See `docs/TECH.md` and `src/core/README.md`; the UI identifies this backend truthfully. To create WASM, install Emscripten and CMake and run the command documented in `docs/TECH.md`, then integrate the generated module through the typed loader before treating the WASM acceptance gate as complete.

## Compatibility and limitations

- WebGL2 is required for the 3D scene; unsupported hardware receives a visible initialization error.
- Real iPhone Safari, low-end Android FPS, offline cold-start and 30-minute soak are not verified by this sandbox build.
- Scene is a Phase 1 generated blockout. Detailed hero scene, ball/player rules, AI, maps, audio and progression belong to later phases.
- No external runtime assets or network fonts are required.
