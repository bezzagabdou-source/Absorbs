# Technical plan — HOMTI FOOT

## Decision

Keep the existing repository and its production Next.js app intact. Add an isolated `homti-foot/` client game package with Vite + strict TypeScript + Three.js and a C++20 simulation core. This avoids replacing unrelated repository functionality and allows a static Vercel deployment of the game subproject. The Vite shell can later be mounted/proxied by the existing app if product integration is wanted.

## Runtime architecture

- **C++20 core (authoritative simulation):** fixed-step accumulator at 60 Hz; POD state; bounded arrays; deterministic seeded RNG; movement, ball/world collision, match rules and simple tactical decisions. The interface is a narrow C ABI. Emscripten builds WebAssembly; SIMD is an optional build feature, threads are off by default because iOS Safari cross-origin isolation and memory costs make them a poor baseline.
- **Typed TypeScript bridge:** load WASM when the generated module exists and supports required exports; otherwise use a behavior-compatible JS fallback for local development and environments without Emscripten. The fallback is explicitly a compatibility path, not the shipped authoritative-core claim. It reports its active backend in diagnostics.
- **Three.js/WebGL2 shell:** camera, generated scene, UI overlays and input. One renderer, shared materials, instancing; no per-frame object allocations in core loops. WebGPU is deferred; WebGL2 is the baseline Safari-compatible path.
- **Touch and keyboard input:** pointer events captured on control surfaces, input values normalized to `[-1,1]`, browser gestures suppressed only while interacting with the game. Orientation hint and safe-area CSS.
- **PWA:** web manifest and service worker cache only same-origin static shell/build assets; network-first is not required for gameplay. Update messaging and offline fallback avoid caching API/private data.
- **Java 17 tools:** the intended tooling home is `tools-java/` for atlas/map/localization/license tools, with Android wrapper optional. JDK 17 and Gradle are not installed in this sandbox, so no Java implementation is being claimed in this delivery; it is a tracked follow-up and must be added/tested in a Java-enabled environment before the full stack requirement is considered met. Node scripts can validate the web build meanwhile; Java must not block the web build.

## Why not a full Three.js game in the Next app?

The repository already contains a large, unrelated Next.js system. A separate Vite app gives the game a minimal static deployment and isolates game dependencies, build settings, and future WASM output. The root is not rewritten. This is an integration decision, not a change to the desired web-first product.

## Build and quality

- `npm --prefix homti-foot run dev` — Vite development server.
- `npm --prefix homti-foot run build` — TypeScript check and production static bundle.
- `npm --prefix homti-foot run test` — Node tests for deterministic core math/input/state helpers.
- `emcmake cmake -S homti-foot/src/core/cpp -B homti-foot/build -DCMAKE_BUILD_TYPE=Release` — planned Emscripten CMake build when emsdk is installed.
- C++ uses C++20, warnings, safe bounds, fixed-step state, no heap allocation during a simulation tick. Release target flags include `-O3`; SIMD can be enabled only after feature detection and fallback tests.
- CI should build/test the standalone game without requiring Emscripten; a separate optional job will build WASM when the toolchain is installed.

## Performance envelope

Low defaults: one directional key, limited mesh count, no real-time shadows, 0.75–1.0 DPR under governor, no postprocessing. Medium/High opt into richer effects. The current foundation benchmark reports browser frame timings and Three.js draw/triangle counters; these are not device-certified FPS results. No claim of 30 FPS on a particular phone is valid until real hardware profiling.

## Decisions and limitations

- No models or audio are copied from reference repositories. Source projects inform systems and design only.
- Custom geometry and procedural color/materials are used first. Do not add remote runtime asset dependencies.
- Three.js WebGL2 only; WebGPU deferred for support and parity.
- Threads disabled on baseline. SharedArrayBuffer only considered after HTTPS/COOP/COEP and Safari validation.
- The environment currently lacks `emcc` and CMake (verified during setup), therefore Phase 1 will include the C++ source/build recipe and JS fallback but cannot honestly claim a compiled WASM artifact until the toolchain is available.
- Safari/iPhone hardware is not available in this sandbox; automated browser tests are useful but not a substitute for real-device verification.
