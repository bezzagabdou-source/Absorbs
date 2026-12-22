# HOMTI credits and licence notices

## Game and runtime

- **HOMTI game code** — original fixed-step football, AI, input, UI and Android shell code in this repository.
- **HOMTI native physics** — original C++17 swept-ball core in `native/ball_physics.cpp`, compiled to the small bundled WebAssembly module. The compiler is a build-time tool only and is not shipped in the game.
- **HOMTI key art** — `static/images/homti-crest.webp` and `static/images/algiers-stadium.webp` are original project key art, optimized locally as WebP; they are not Kenney assets or remote stock photos.
- **Three.js r187** — MIT; see `LICENSES/Three-MIT.txt`. The browser bundle contains Three.js.
- **Cairo font** — SIL Open Font License 1.1; see `LICENSES/Cairo-OFL.txt` and the font files' bundled `OFL.txt`.
- **Kenney Animated Characters Protagonists (bundled licence: 1.1)** — CC0 1.0. The real FBX character, Idle/Run/Jump FBX clips and character textures remain available through `?character=kenney`; they are not procedural or generated stand-ins. See `LICENSES/Kenney-Animated-Characters-CC0.txt` and `assets/docs/Kenney-Animated-Characters-License.txt`.
- **Microsoft Rocketbox male01 (default character)** — MIT; character mesh and Idle/Walk/Run animation. See `LICENSES/Rocketbox-MIT.txt` and `assets/docs/Rocketbox-Source.txt` for the pinned upstream commit and local hybrid hash.
- **Quaternius Universal Animation Library (optional experimental Jump only)** — Jump_Start/Jump_Land by @Quaternius, CC0 1.0, with a custom HOMTI Rocketbox retarget. It is loaded only with `?jump=1`, is visual-only, and retains documented contact/acceleration limitations. See `LICENSES/Quaternius-CC0.txt` and `assets/docs/Rocketbox-Jump-Experimental.txt`.
- **Kenney environment packs** — Retro Urban Kit, Car Kit, City Kit Roads, Minigolf Kit, Modular Buildings and Space Kit; CC0 1.0. See `LICENSES/Kenney-Environment-CC0.txt`.
- **32-panel PBR football** — unchanged `soccer-ball-hd.glb` bytes from `zotoio/zoto-viz` commit `cca3418db74edfde04de99a808eaf5dd1b52443d`, renamed locally to `assets/models/props/football/soccer-ball.glb`. See `assets/docs/Football-Source.txt`, `LICENSES/Zoto-Viz-MIT.txt`, the upstream asset notice and `LICENSES/Poly-Haven-Leather-White-CC0.txt` for the original-model and Leather White provenance. The bundled Meshopt decoder is MIT; see `LICENSES/Meshopt-MIT.txt`.

Kenney's official pack pages are listed in `ASSETS_REPORT.md`. CC0 legal text:
https://creativecommons.org/publicdomain/zero/1.0/ . Attribution is appreciated;
Kenney does not require it for these packs.

## Build and test tools (not gameplay art)

- **esbuild** — MIT; `LICENSES/esbuild-MIT.txt`.
- **Playwright** — Apache License 2.0; `LICENSES/Playwright-Apache-2.0.txt`.
- **@sparticuz/chromium** — MIT; `LICENSES/Chromium-MIT.txt`. Chromium is used only for local/CI browser validation and is not shipped as a game asset.
- **@live-codes/clang-wasm 0.3.0** — MIT; `LICENSES/Clang-wasm-MIT.txt` and `LICENSES/Clang-wasm-THIRD-PARTY-NOTICES.md`. Used only to reproduce the native physics binary during development/CI.

## Audio

Sound effects and crowd noise are original Web Audio synthesis. Commentary is
optional on-device speech synthesis using the phrases in `src/AudioManager.js`;
it is not a prerecorded pundit pack. No third-party recorded commentary or
music is bundled. The current prototype does **not** claim a 25-voice,
300-lines-per-event commentary library or three-reviewer listening QA.

## Excluded assets and runtime dependencies

No CMU motion-capture asset is included. Quaternius material is limited to the
explicitly opt-in experimental Jump and its bundled CC0 notice; it is not part
of the default character animation set. No remote asset URL is required at
runtime.
