# Simulation core

`sim.ts` is the browser-development fallback and deterministic testable logic for movement, ball proximity, surface bounds and fixed-step accumulation. `cpp/` contains the intended C ABI engine. Both represent positions in meters (X across the street, Z along it) and simulation time in seconds. Fixed simulation delta is 1/60 s; movement axes are normalized to [-1, 1].

The TypeScript bridge currently selects JS fallback because no compiled `.wasm` module is present in this checkout. Once Emscripten is installed, build the C++ ABI target per `cpp/CMakeLists.txt` and add the generated module under `public/wasm/`. Browser code must display the selected backend honestly.
