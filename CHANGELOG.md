# Changelog

## 2026-12-16

### Phase 0 — Research & plan
- Read the six mandatory sources and recorded architecture, interaction, content candidates, source/license notes and UI patterns in `docs/`.
- Added the game design document, technical plan, asset plan, risk register, decision log and QA test plan.
- Documented that the GDD source repository is a resource index rather than a fill-in template, and that the environment lacks Emscripten/CMake and mobile devices.

### Phase 1 — Foundation
- Added an isolated Vite + TypeScript + Three.js game package at `homti-foot/`, retaining the repository's existing Next.js app.
- Built a generated street blockout, mobile joystick/action controls, keyboard support, fixed-step simulation, tier selector, telemetry panel and score-to-three reset loop.
- Added C++20 simulation source, typed optional WASM loader, TypeScript development fallback, C++/TypeScript tests, PWA shell and game-specific CI.
- Verified lint, five simulation tests, C++ smoke, production bundle and HTTP smoke. Physical iPhone/Android and headless browser tests remain pending.
