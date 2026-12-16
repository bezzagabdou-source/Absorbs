# Phase 1 smoke report — 2026-12-16

## Automated checks

| Check | Result | Evidence |
|---|---|---|
| ESLint | PASS | `npm --prefix homti-foot run lint` exit 0 |
| TypeScript production build | PASS | `npm --prefix homti-foot run build` exit 0 |
| Simulation unit tests | PASS, 6/6 | fixed bounds, far-goal vertical mapping, sprint diagonal, shot clamp, catch-up guard, idle finite state |
| C++20 core smoke | PASS | `g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror ...` compile + execute; reset/movement/kick checks |
| Diff whitespace | PASS | `git diff --check` exit 0 |
| Dev server startup | PASS | Vite ready on `0.0.0.0:5173` |
| Preview-host request | PASS | HTTP 200 using a non-local Host header; Vite allowed-host configuration accepted it |
| HTML/manifest/module endpoints | PASS | `index.html`, manifest and transformed `src/main.ts` served successfully by curl |
| Production offline bundle | PARTIAL | PWA worker builds; it precaches root HTML and referenced same-origin JS/CSS on install. Actual offline browser execution is not verified. |
| Headless browser screenshot / console | BLOCKED | No Chromium, Firefox, Playwright or Puppeteer executable/package is installed in this sandbox. |
| Physical Safari / Android FPS | PENDING | No physical mobile device is available to the sandbox. |
| Compiled WebAssembly artifact | PENDING | `emcc` and CMake are unavailable. C++ native smoke passes; JS fallback is the active browser backend. |

## Performance and download notes

Vite production output is ~544 KB on disk. Initial HTML + CSS + JS are approximately 136.55 KB gzip before small manifest/icon/request overhead. First-interactive, WebGL frame time and tier FPS are not reported as measured because the environment has no browser automation runtime. The dev preview is available for interactive user review.

## Issues found/fixed during this phase

- Catch-up test exposed floating-point boundary behavior at one fixed tick; the accumulator guard now tolerates a 1e-9 step epsilon and the regression test passes.
- Initial bundle triggered Vite's default >500 KB warning. Three.js was separated as a vendor chunk; build now emits no warnings and the vendor chunk is 122.90 KB gzip.
- Removed an unused TypeScript variable flagged by strict type checking.

No critical bugs are known in the tested simulation helpers/build path. Full interaction and rendering console QA remains unverified without a browser.
