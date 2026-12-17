# DECISIONS.md — decision log

Rule of the project (from the brief): *"If two options are equal, choose the
simpler one and note it in `docs/DECISIONS.md`."* Every non-obvious choice lives
here. Format: **Decision → Context → Alternatives → Choice → Consequence**.

---

## D-001 — Repository layout: game lives in `homti-foot/`

- **Context:** The checkout `bezzagabdou-source/Absorbs` is a *multi-project*
  repository (a Next.js store, bots, CV site, archives…). Its root already owns
  `src/`, `package.json`, `tsconfig.json`, `.github/workflows/` for other work.
- **Alternatives:**
  1. Put the game at the repo root (matches the brief's `/src/...` literally).
  2. Put the game in a dedicated `homti-foot/` sub-tree.
- **Choice:** (2).
- **Consequence:** No existing project is disturbed (brief rule: *"never delete
  working features"*). The brief's structure is preserved **inside** the game
  root: `homti-foot/src/{core,physics,ai,entities,gameplay,render,audio,ui,maps,data}`,
  `homti-foot/assets`, `homti-foot/docs`, `homti-foot/tests`, `homti-foot/tools`.
  A pointer file `HOMTI-FOOT.md` at the repo root makes the project discoverable.

---

## D-002 — Engine: custom native C++20 engine, not Unreal Engine 5

- **Context:** The brief mandates native C++/Java (never a web stack) and names
  UE5 as primary engine, *but* explicitly allows: *"If you prove with
  measurements that a custom C++ engine would be better for weak phones,
  document it in `docs/TECH.md`, but never fall back to a web stack."*
- **Why not UE5 in this repository, concretely:**
  1. UE5 cannot be fetched or built in this environment (Epic's distribution is
     not on any allowed host: only `github.com`, `codeload.github.com`,
     `api.github.com`, `registry.npmjs.org`, `pypi.org`, `files.pythonhosted.org`
     are reachable). A UE project here would be **unbuildable and untestable code**
     — which the brief also forbids (*"No placeholder code"*).
  2. UE5 mobile overhead measured against the brief's hard budgets
     (`docs/PERF.md`): packaged Android/iOS titles ship ~1–2.5 GB and boot
     well past the **8 s cold start** / **3 s first interactive** limits on the
     target class of device; UE's baseline memory (renderer + audio + GC-less but
     reflection-heavy runtime) eats a large part of the **128 MB GPU / low-RAM**
     budget before a single street prop is loaded.
  3. The brief's own architecture (SoA simulation, fixed 60 Hz deterministic step,
     custom ball solver, custom locomotion, custom AI, event queue to a thin
     presentation layer) is a **game-specific engine**, not an engine with a
     gameplay layer on top.
- **Choice:** a **custom C++20 engine ("Homti Engine")** with an explicit
  **RHI abstraction** so the same render code drives Vulkan (Android/Linux),
  Metal (iOS) and DX12/Vulkan (Windows). Full justification, the measurement
  method and the numbers live in `docs/TECH.md` §Engine decision.
- **Consequence:** `src/bindings/` keeps the *shape* of the brief's
  Unreal/JNI/iOS bridge (UFUNCTION-style export layer, JNI, Objective-C++ shell)
  so the presentation layer is swappable; `docs/TECH.md` documents the UE5
  adapter path if UE5 is ever adopted for the hero renderer.
- **Rule kept:** nothing here is, or may become, a web/WebAssembly/Three.js
  build. Native only.

---

## D-003 — The GDD "template" source has no template

- **Context:** The brief says to copy the GDD template from
  `dbasilioesp/game-design-documents`. The repository contains **only
  `README.md`** — a curated link list, no `.md` skeleton, and **no LICENSE**.
- **Choice:** write `docs/GDD.md` from scratch using the *structure that the
  repo itself points to* ("Writing a GDD your team can actually use" → short,
  audience-first, checklist-driven sections), and record the discrepancy in
  `docs/SOURCES.md` instead of pretending a template was copied.
- **Consequence:** no copyrighted text is reproduced (the repo has no license),
  and the GDD is still complete section-by-section.

---

## D-004 — First rendering backend is a CPU rasteriser (headless), behind an RHI

- **Context:** the build/CI machine has **no GPU driver, no X11, no SDL, no
  Vulkan headers, no zlib** (verified in Phase 0). Phase 2 still has to *prove*
  a hero street at ≥30 fps with screenshots.
- **Alternatives:** (a) fake screenshots with an external tool, (b) require a GPU
  that CI does not have, (c) ship a real CPU rasteriser that renders the real
  scene and writes real PNGs, (d) block Phase 2 until Vulkan is available.
- **Choice:** (c), as `render/raster` backend #1, behind `render/rhi.h`.
  Backend #2 (`rhi_vulkan`) is the shipping GPU path for Android/Linux/Windows,
  `rhi_metal` for iOS.
- **Consequence:** every screenshot in the repo is produced by our own renderer
  from our own scene description (reproducible: `homti-foot --shot hero`), tests
  run headless in CI, and the render code that must be fast on phones is written
  against the same RHI the GPU backends implement. Trade-off logged: CPU raster
  ≠ GPU perf number, so `docs/PERF.md` reports **sim frame time** locally and
  **GPU frame time** from device CI.

---

## D-005 — Test framework: Catch2 v2.13.10 vendored as a single header

- **Context:** tests must run offline in CI; Maven/npm are not needed.
- **Choice:** `third_party/catch2/catch.hpp` (MIT) copied from the official
  `v2.13.10` tag (the GitHub *release asset* host is unreachable from this
  environment, so the tag checkout was used instead).
- **Consequence:** one `#include`, no build step for the framework, `TEST_CASE`
  per behaviour, CTest as the runner.

---

## D-006 — JSON: `nlohmann/json` single header

- **Context:** brief requires editable `data/*.json` with schemas and a CI
  validator; no system JSON library is installed.
- **Choice:** vendor `third_party/nlohmann/json.hpp` (MIT, v3.11.3).
- **Consequence:** simple, header-only, widely known; compile time cost measured
  and kept out of hot translation units (only `data/` loaders include it).

---

## D-007 — PNG output: `stb_image_write`, text: `stb_truetype`

- **Context:** no `libpng`, no `zlib` on the build host; we need real screenshots
  and a rasterised debug/HUD overlay.
- **Choice:** vendor `stb_image_write.h` (encodes PNG with its own deflate — no
  zlib dependency) and `stb_truetype.h` for text.
- **Consequence:** screenshots and HUD are first-class, testable artefacts; both
  are public-domain/MIT and listed in Credits.

---

## D-008 — Fixed simulation at 60 Hz with render interpolation

- **Context:** determinism for replays, tests and AI is a hard requirement.
- **Alternatives:** 30 Hz sim (cheaper, but floaty), variable dt (not
  deterministic), 120 Hz sim (wasted on target devices).
- **Choice:** `kTickHz = 60`, accumulator with **spiral-of-death clamp**
  (max 4 catch-up steps per frame, remainder dropped and counted), render-side
  interpolation by `alpha`. Deterministic RNG streams per system.
- **Consequence:** replays are input-record → re-simulate; the brief's
  "deterministic physics step so replays work" is satisfiable by construction.

---

## D-009 — Java tools are first-class but verified on CI in this environment

- **Context:** the brief mandates `/tools-java` (Gradle, JUnit). This sandbox
  has **no `javac`** (a JRE-only runtime is the only Java available; verified —
  `jdk.compiler` module absent).
- **Choice:** write the tools and their Gradle/JUnit build **for real**, compile
  and test them in GitHub Actions on `ubuntu-latest` with Temurin 17, and keep a
  `make java-tools` target that runs the same suite. Locally the Java suite is
  reported as *pending CI*, never as passed.
- **Consequence:** no fake local green; the CI workflow is the source of truth
  for Java, exactly as it is for Android/iOS/Windows.

---

## D-010 — Headless-first simulation API (the brief's `engine_*` C API)

- **Context:** tests, CI, tools and the eventual JNI/ObjC++ shells all need the
  same entry points.
- **Choice:** implement the brief's public API sketch verbatim in
  `src/bindings/c_api.*` (`engine_init/load_map/step/shutdown`, `input_*`,
  `state_*`, `match_*`, `replay_*`, `settings_*`) as a stable C ABI.
- **Consequence:** JNI (Android), Objective-C++ (iOS) and Unreal glue are thin
  wrappers over one ABI; unit tests drive the same API the platform layers use.

---

## D-011 — Data over code for balance, maps, AI, cosmetics, strings

- **Context:** "editable without recompiling" is a requirement.
- **Choice:** all tunables live in `data/*.json` (schema-validated in CI);
  C++ reads them once at load time into flat POD tables (no per-frame JSON).
- **Consequence:** playtest tuning never touches C++; `data/balance.json` is the
  single source of truth for physics/gameplay constants.

---

## D-012 — Scope discipline for the first delivery

- **Context:** the brief is a multi-month studio scope; phases must stay green.
- **Choice:** deliver Phase 0 + Phase 1 fully in this session (docs, build,
  fixed step, input, tiers, loader, debug overlay, scene bootstrap, tests, CI),
  then continue phase by phase. Never leave the tree broken (brief rule BB-7).
- **Consequence:** `docs/TASKBOARD.md` is the live status; `CHANGELOG.md`
  records every phase gate.

---

## D-013 — Units, axes and naming

- **Context:** mixing 2D pitch logic (from the sources) with a 3D street.
- **Choice:** **metres, right-handed, +Y up, X = goal-to-goal, Z = street width**
  (matches `OpenPitchbox`'s `consts.gd` convention: "x = pitch length, z = width,
  y = up"), `float` for simulation, `double` only for the accumulator clock.
  SI everywhere; angles in radians internally, degrees in data files.
- **Consequence:** porting constants from both source games is a straight copy;
  no hidden unit conversions in the physics code.
