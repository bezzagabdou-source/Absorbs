# HOMTI credits and licence notices

## Game and runtime

- **HOMTI game code** — original fixed-step football, AI, input, UI and Android shell code in this repository.
- **Three.js r187** — MIT; see `LICENSES/Three-MIT.txt`. The browser bundle contains Three.js.
- **Cairo font** — SIL Open Font License 1.1; see `LICENSES/Cairo-OFL.txt` and the font files' bundled `OFL.txt`.
- **Kenney Animated Characters Protagonists (bundled licence: 1.1)** — CC0 1.0. The real FBX character, Idle/Run/Jump FBX clips and character textures are not procedural or generated stand-ins. See `LICENSES/Kenney-Animated-Characters-CC0.txt` and `assets/docs/Kenney-Animated-Characters-License.txt`.
- **Kenney environment packs** — Retro Urban Kit, Car Kit, City Kit Roads, Minigolf Kit, Modular Buildings and Space Kit; CC0 1.0. See `LICENSES/Kenney-Environment-CC0.txt`.

Kenney's official pack pages are listed in `ASSETS_REPORT.md`. CC0 legal text:
https://creativecommons.org/publicdomain/zero/1.0/ . Attribution is appreciated;
Kenney does not require it for these packs.

## Build and test tools (not gameplay art)

- **esbuild** — MIT; `LICENSES/esbuild-MIT.txt`.
- **Playwright** — Apache License 2.0; `LICENSES/Playwright-Apache-2.0.txt`.
- **@sparticuz/chromium** — MIT; `LICENSES/Chromium-MIT.txt`. Chromium is used only for local/CI browser validation and is not shipped as a game asset.

## Audio

Sound effects and crowd noise are original Web Audio synthesis. Commentary is
optional on-device speech synthesis using the phrases in `src/AudioManager.js`;
it is not a prerecorded pundit pack. No third-party recorded commentary or
music is bundled. The current prototype does **not** claim a 25-voice,
300-lines-per-event commentary library or three-reviewer listening QA.

## Excluded assets

No Quaternius assets are included because their licence wording was ambiguous
during the asset review. No remote asset URL is required at runtime.
