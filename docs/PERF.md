# Performance budgets and measurement

## Budgets

| Metric | Low | Medium | High |
|---|---:|---:|---:|
| Draw calls | ≤150 | ≤250 | ≤400 |
| Visible triangles | ≤150k | ≤300k | ≤600k |
| GPU memory | ≤128 MB | profile | profile |
| Typical texture maximum | 1024 px (characters 512) | 1024 px | 2048 px static atlas |
| Realtime shadows | none (blob/contact only) | one reduced map | one fitted map |
| Simulation target | ≤4 ms/frame on mid phone | same | same |
| AI budget | ≤1 ms average, decisions at 10 Hz | same | same |
| JS work target | ≤4 ms/frame | same | same |

## Foundation baseline

Phase 1 boot uses generated geometry; it does not yet represent a full hero street or full match. The runtime debug panel displays frame time/FPS, tier, renderer draw calls/triangles, and simulation backend. Results in this sandbox are development smoke measurements only. No iPhone or budget Android physical device is available here; do not state device FPS until manually measured.

## Optimization policy

1. Lower render resolution/DPR first when frame budget is missed for 2 seconds.
2. Then disable/trim shadow, post effect and particle features; restore one tier only after 10 seconds comfortably below target.
3. Reuse vectors and typed arrays in steady-state simulation; pool transient events.
4. Merge static geometry by material/chunk; use instancing for repeated street props.
5. Keep first screen critical path local, avoid runtime external asset calls.
6. Measure low-end devices and thermal behavior before asserting acceptance.

## Measurement record

| Build | Environment | Frame sample | Result |
|---|---|---|---|
| Phase 1 build | Vite production build, Node 22 | ~0.54 MB total dist folder; entry JS 19.32 KB (8.12 KB gzip), Three vendor 489.25 KB (122.90 KB gzip), CSS 12.02 KB (3.69 KB gzip); HTML gzip 1.84 KB | Build completed in 1.70 s in sandbox. Approx. initial HTML/CSS/JS gzip transfer 136.55 KB plus manifest/icons; excludes HTTP overhead. Browser first-interactive and FPS not measured (no headless browser or physical phone available). |
