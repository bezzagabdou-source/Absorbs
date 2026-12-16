# Decision log

## 2026-12-16 — Isolate game from existing application

The repository already hosts a large Next.js product, not an empty game starter. Adding the game as an isolated Vite/Three.js package preserves existing behavior and produces a static deployment target. No root project replacement.

## 2026-12-16 — No borrowed assets in foundation

Procedural geometry/materials and generated audio are the quickest auditable route. Quaternius CC0 packs are candidates, not imported assets, until the exact archive/license is checked.

## 2026-12-16 — Browser-safe initial simulation path

The requested C++/WASM core remains the target architecture. Since emcc and CMake are not installed here, build the typed shell with a JS fallback and keep C++/CMake source ready. Do not imply a WASM binary was compiled when it was not.

## 2026-12-16 — Reference database interpretation

The requested design-document repository provides curated resources rather than a blank GDD template. The GDD uses a useful studio outline and documents this difference. Game UI Database is documented by categorized reference patterns rather than copying its copyrighted screenshots.
