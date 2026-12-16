# Risk register

| Risk | Likelihood / impact | Mitigation | Status |
|---|---|---|---|
| Scope exceeds one iteration | High / High | Phase gates; ship a working smallest slice without claiming unfinished systems. | Active |
| Emscripten/CMake absent in environment | High / High | Add real C++ source and reproducible CMake/emsdk recipe; JS fallback for browser; validate WASM in CI/toolchain-enabled environment. | Confirmed environment limitation |
| iPhone Safari not available for physical QA | High / High | Keep WebGL2 baseline and conservative memory; record real-device test as pending. | Pending |
| Existing repository is unrelated, large Next.js app | Medium / High | Isolate game in `homti-foot/`; preserve existing routes/configuration; package-level CI. | Mitigated by plan |
| Exact Algerian vehicle and architecture assets unavailable under suitable license | Medium / Medium | Procedural/kitbash, generic silhouette, generated wilaya-like non-real plates; audit every imported asset. | Active |
| WebGL2/GPU feature differences and thermal throttling | Medium / High | Tier governor, resolution scaling, no shadows in Low, graceful unsupported fallback. | Active |
| Threads/SIMD inconsistent on mobile web | Medium / Medium | Threads off baseline; feature detection for SIMD; scalar fallback. | Active |
| Audio autoplay restrictions on iOS | Medium / Medium | Explicit first-touch unlock and resume after visibility/interruption events. | Planned |
| Licensing/attribution mistakes | Low / High | No third-party assets in initial slice; maintain asset manifest and verify archives before commit. | Mitigated |
| Game fails offline or over 4G budget | Medium / High | Same-origin static build, minimal critical shell, PWA cache and measured bundle limits. | Planned |
