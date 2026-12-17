# PERF.md — performance budgets and how they are measured

Hard limits from the brief (§I). The engine must never exceed them; the quality
governor exists to keep them under thermal throttling.

## 1. Budgets

### GPU / render
| Tier | Draw calls | Triangles on screen | GPU memory | Textures | Shadows | Post-FX |
|---|---|---|---|---|---|---|
| Low | ≤ 150 | ≤ 150 k | ≤ 128 MB | ≤ 1024 px (chars 512) | blob only | tone map only |
| Medium | ≤ 250 | ≤ 300 k | ≤ 160 MB | ≤ 1024 px | 1 × 1024 shadow light | + bloom |
| High | ≤ 400 | ≤ 600 k | ≤ 256 MB | ≤ 2048 px | 1 × 2048 soft | full chain |

### CPU
| Budget | Limit |
|---|---|
| C++ simulation (fixed 60 Hz step) | ≤ 4 ms/frame on mid phone |
| AI (decision 10 Hz + steering 60 Hz) | ≤ 1 ms/frame average |
| Presentation/UI update | ≤ 2 ms/frame |
| Frame time at 30 fps target | ≤ 33.3 ms total |
| Frame time at 60 fps target | ≤ 16.6 ms total |

### Memory & load
| Budget | Limit |
|---|---|
| First interactive screen | < 3 s |
| Cold start to menu (mid phone) | < 8 s |
| Base install | small; heavy maps/cosmetics as on-demand packs |
| Peak RSS during a match (Low) | ≤ 300 MB on Android 64-bit |

## 2. What is measured where

| Metric | Where measured | Tool / method |
|---|---|---|
| Simulation step time (mean/p95/max) | every build, local + CI | `homti --bench` → `docs/PERF.md` table below, `core/profiler` |
| Frame time, FPS, draw calls, triangles, memory | every build | debug overlay (`F3`) + `homti --shot` PNG metadata line |
| Cold start to first interactive | device CI | timed logcat / Instruments markers |
| GPU frame time, GPU memory, thermals | device CI | Android GPU counters / Xcode Instruments |
| Draw-call & triangle budget compliance | render pass | counters asserted against tier budget in debug builds |

## 3. Measurement harness

- `homti --bench` runs a scripted 600-tick match scene and prints a JSON block:
  `sim_ms_mean/p95/max`, `ai_ms`, `render_ms`, `draw_calls`, `triangles`,
  `peak_rss_kb`, `ticks_dropped`. CI parses it and fails if a budget is exceeded
  for the runner class (desktop budgets are documented as *desktop-class*; phone
  budgets are enforced on the device runners).
- `homti --shot <map> [--tier low|med|high]` renders one frame and writes a PNG
  plus a stats line — the same path is used for visual regression tests.
- Every phase gate records: measured FPS per tier, memory, load time, and the
  number of dropped ticks (must be 0 in normal play).

## 4. Optimisation levers (in the governor's order of attack)
1. Dynamic resolution scale (0.6–1.0) — first, always.
2. Shadow map size / shadow pass off.
3. Post-FX off (bloom, grade, vignette, grain).
4. Particle density.
5. LOD bias + impostors.
6. Cap to 30 fps if thermal throttling is detected.

Governor: moving average of frame time; above target for 2 s → step down;
below target for 10 s → step up one step. Never oscillates more than once per 5 s.

## 5. Current measured results

### Phase 1 gate — 2026-12-17

Runner: GitHub-Actions-class Linux x86-64 container (shared CPU, no GPU).
Build: `Release`, `-O3`, single thread, CPU raster backend (the reference
backend — Phase 4 replaces it with Vulkan/Metal). Command:
`homti --bench 300 --size WxH --tier T`.

| Config | frame mean | frame max | **sim mean** | **sim p95** | render | FPS | draws | tris | dropped | tier (final) | scale | peak RSS |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1280×720 medium | 133.8 ms | 787.7 ms | 0.006 ms | 0.006 ms | 132.9 ms | 7.5 | 23 | 1 553 | **0** | low | 0.60 | 10.7 MB |
| 640×360 low | 36.4 ms | 212.5 ms | 0.003 ms | 0.003 ms | 35.7 ms | 27.5 | 23 | 1 553 | **0** | low | 0.70 | 5.9 MB |
| 480×270 low | 21.7 ms | 99.2 ms | 0.003 ms | 0.003 ms | 21.2 ms | 46.1 | 23 | 1 553 | **0** | low | 1.00 | 5.0 MB |

Reading these numbers:

- **The simulation is effectively free.** `sim_ms_p95 = 0.006 ms` against a
  4 ms budget is ~650× headroom with the Phase 1 scene (one capsule + ball).
  The budget will be re-measured in Phase 3 when 10 players, the utility AI
  and the house-rules engine are in — that is the number that matters.
- **All frame cost is the software rasteriser**, which is expected: it is a
  correctness reference for the RHI, not the shipping renderer. Cost scales
  almost exactly with shaded pixels (720p → 360p → 270p), which is why the
  governor's first lever is dynamic resolution.
- **Draw calls (23) and triangles (1 553)** are far inside the Low-tier
  budgets of ≤150 and ≤150 k.
- **0 dropped ticks** at every resolution — the fixed step never fell behind,
  even at 787 ms worst-case frame time (that frame was clamped, not repaid).
- **Peak RSS 5–11 MB**, against a 300 MB budget. The overlay reports the same
  number live (`mem` / `peak` rows).

### Textured scene A/B — 2026-12-17

Same-machine A/B on the dev sandbox: the baseline is a `git worktree` of
`e8f56e7` (pre-texture scene), the candidate is the working tree. The sandbox
CPU is roughly 40 % slower than the CI-class runner above, so only the
*ratios* transfer — the absolute numbers do not.

| Build | 640×360 low | 480×270 low | draws |
|---|---|---|---|
| baseline `e8f56e7` | 50.9 ms | 29.5 ms | 23 |
| renderer + baseline scene | 56.3 ms | 32.0 ms | 23 |
| textured scene (shipped) | **66.9 ms** | **37.7 ms** | 33 |

Where the ~16 ms at 640×360 goes:

- **Textures ≈3 ms** — measured by forcing `Material::albedoMap = -1` and
  re-running the bench (sampling, mip pick and UV interpolation).
- **Renderer changes ≈5 ms** — per-pixel distance fog, the UV-ready shaded
  vertex (44 B vs 32 B) and the texture branch in the pixel loop.
- **Street geometry ≈8 ms** — 10 extra draws and ~14 % more shaded pixels;
  trimming the ground plane to the street width removed ~8 % of that, so the
  shipped scene is now ~+5 % pixels over baseline.

Draw calls (33 ≤ 150), triangles (1.4 k ≤ 150 k) and peak RSS (7.2 MB ≤
300 MB) are unchanged in status: **pass**. The frame budget is the only thing
that moves, and it is absorbed by image quality, which is the trade the
texture upgrade was made for.

**Known gap:** `QualityGovernor::state().resolutionScale` (0.60…1.00) is
reported by the overlay and the bench JSON but is *not applied* to the
framebuffer — `RasterBackend::resize()` is only ever called with the window
size, and nothing multiplies it by the scale. Until the upscale path lands,
a device that misses the frame target can only recover by dropping tier
features, not by rendering fewer pixels. Tracked in `docs/TASKBOARD.md`
(Phase 1).

### Budget status

| Budget | Limit | Measured | Status |
|---|---|---|---|
| Simulation step (p95) | ≤ 4 ms | 0.006 ms | **pass** (Phase 1 scene) |
| Draw calls (Low) | ≤ 150 | 23 | **pass** |
| Triangles (Low) | ≤ 150 k | 1 553 | **pass** |
| Dropped ticks | 0 | 0 | **pass** |
| Peak RSS (Low) | ≤ 300 MB | 10.7 MB | **pass** |
| Frame time @30 fps | ≤ 33.3 ms | 21.7 ms @480×270 | **pass** (CPU backend) |
| Frame time @60 fps | ≤ 16.6 ms | not yet (GPU backend pending) | Phase 4 |

### Reporting rules

- Always state device/runner, tier, resolution scale, and build type (Debug/Release).
- "0 dropped ticks" and "no NaN" are pass/fail, not percentages.
- Re-run `homti --bench 300` at each phase gate and replace this table.
