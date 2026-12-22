# HOMTI asset provenance report

Review date: **2026-12-18**.

## What is bundled

| Category | Local source | Upstream/mirror used during development | Licence evidence |
| --- | --- | --- | --- |
| Default Rocketbox character | `assets/models/characters/rocketboxHybrid.glb` | Microsoft Rocketbox `0943055db6ec570bcef9f2c8b41c9e5467c808f9`; custom local hybrid | MIT; pinned bytes and derivative notes in `assets/docs/Rocketbox-Source.txt` |
| Experimental Rocketbox Jump | `assets/models/characters/rocketboxJumpExperimental.glb` | Quaternius UAL `e24c23cf2a1323488a3faa226ea7ea21f644b73e`; custom HOMTI retarget | CC0 1.0; opt-in `?jump=1`, known limitations in `assets/docs/Rocketbox-Jump-Experimental.txt` |
| Kenney fallback model | `assets/models/characters/characterMedium.fbx` | `Harik35/Harik35.github.io`, `public/world-assets/kenney/Model/characterMedium.fbx` | Bundled Kenney Animated Characters Protagonists 1.1 notice; CC0 1.0 |
| Kenney fallback animation | `assets/animations/kenney/{idle,run,jump}.fbx` | Same mirror, `public/world-assets/kenney/Animations/` | Same protagonist notice |
| Kenney fallback textures | `assets/textures/characters/` | Same mirror, `public/world-assets/kenney/Skins/` | Same protagonist notice |
| Environment GLBs/textures | `assets/models/props/` except `football/` | `shorepine/kenney`, `3d/` | Official Kenney pack pages identify the packs as CC0; see below |
| Football | `assets/models/props/football/soccer-ball.glb` | `zotoio/zoto-viz@cca3418`, `plugins/src/rocket-car-soccer/assets/soccer-ball-hd.glb` | Repository MIT notice for the original design/code; Poly Haven Leather White texture CC0 1.0; decoder MIT notice |

Mirror URLs:
- https://github.com/Harik35/Harik35.github.io/tree/main/public/world-assets/kenney
- https://github.com/shorepine/kenney/tree/main/3d
- https://github.com/zotoio/zoto-viz/tree/cca3418db74edfde04de99a808eaf5dd1b52443d/plugins/src/rocket-car-soccer/assets
- https://github.com/microsoft/Microsoft-Rocketbox/tree/0943055db6ec570bcef9f2c8b41c9e5467c808f9
- https://github.com/J-Ponzo/gltf-universal-animation-library/tree/e24c23cf2a1323488a3faa226ea7ea21f644b73e

The Rocketbox URLs pin source/provenance review; the two custom local GLBs are
not claimed to be byte-for-byte upstream mirror files. Their exact derivative
hashes and transformation/QA limits are recorded in the local provenance docs.

The football's exact source commit, upstream Git blob, byte length and SHA-256
are recorded in `assets/docs/Football-Source.txt`. Its upstream asset notice and
the repository, Poly Haven and Meshopt licence notices are bundled locally.

Official Kenney pack/licence pages checked during the review:
- https://kenney.nl/assets/animated-characters-protagonists
- https://kenney.nl/assets/retro-urban-kit
- https://kenney.nl/assets/car-kit
- https://kenney.nl/assets/city-kit-roads
- https://kenney.nl/assets/minigolf-kit
- https://kenney.nl/assets/modular-buildings
- https://kenney.nl/assets/space-kit
- https://kenney.nl/support

The official pages can describe a newer pack release than the mirrored files.
This report does **not** claim a byte-for-byte comparison with Kenney's official
ZIP downloads. It records exactly which public mirrors supplied the bytes and
which official pages supplied the licence evidence.

## Reproducible integrity check

`ASSET_SHA256SUMS.txt` contains a SHA-256 for every one of the 63 source files
under `assets/`, including the licence, provenance and preview files. Run:

```sh
npm run homti:verify-assets
```

To repeat the public-mirror comparison (requires the configured `gh` login and
network access):

```sh
npm run homti:verify-mirrors
```

On 2026-12-18 the mirror check compared local Git blob SHA-1 and byte length
with the current `main` trees of the Kenney mirrors and the football's pinned
`zoto-viz` commit: **58/58 mirrored files matched; zero missing; zero
mismatches**. Five files are explicit local/custom provenance records rather
than upstream mirror claims: the football source note, two Rocketbox provenance
notes, and the two custom Rocketbox GLBs. This verifies the
mirror-to-workspace bytes, not the unperformed official-ZIP comparison. If a
mirror changes, the check can fail; the SHA-256 manifest remains the stable
record of the reviewed local bytes.

After an intentional asset change, regenerate the manifest with:

```sh
npm run homti:verify-assets -- --write
```

## Runtime packaging notes

- Every GLB is glTF 2.0. External image URIs are relative and resolve to local
  files; there are no runtime HTTP asset dependencies.
- The build excludes preview images and unused Kenney character texture variants;
  `skaterMaleA.png` is copied for the Kenney fallback. Default Rocketbox textures
  are embedded in its GLB. The optional experimental Jump GLB is deployed but
  excluded from the default service-worker precache and requested only by
  `?jump=1`; the fetch handler can cache it on demand.
- The source manifest covers all source assets, while the build manifest in
  `public/homti/build-info.json` covers the filtered deployable bundle and
  records the optional Jump hash/precache policy.
- The selected-profile rig/animation names and browser skinning are tested, but
  a universal shared-rig requirement and the visual quality of every celebration
  are not claimed as independently certified. Experimental Jump has explicit
  residual contact/acceleration limits and is not production accepted.
- `static/images/` contains two original, optimized WebP key-art images (crest
  and Algiers street/stadium concept). They are separate from the 63-file source
  manifest and are included in the offline web/APK bundle.
- `native/ball_physics.cpp` is original C++17 source. Its generated Wasm and
  SHA-256 metadata are bundled locally; `@live-codes/clang-wasm` is only a
  development/CI compiler and its notices are under `LICENSES/`.
