# CAMERA STRIKE — Asset Licenses

**Policy:** only assets that are **CC0, CC-BY (with attribution), MIT, or
Apache-2.0** may enter this repository. No ripped game assets, no brand-name
firearms, no stock photos without a license. Every file downloaded into
`app/src/main/assets/` or `server/` must be registered in the inventory
below *in the same commit*.

Each entry must state: asset name, author, source URL, license, and what it
is used for.

---

## Inventory

| Asset | Author | Source | License | Used in | Added |
|-------|--------|--------|---------|---------|-------|
| *(none yet — Milestone 1 ships zero third-party assets)* | — | — | — | — | — |

Milestone 1 contains only original vector art created for this project
(`ic_launcher_foreground.xml`, neon drawables) — authored in-repo, all rights
belong to the project owner.

---

## Planned sources (not yet downloaded)

These are the vetted libraries the later milestones will pull from. Each
download is recorded in the inventory above when it happens.

| Milestone | Asset | Source | Expected license |
|-----------|-------|--------|------------------|
| M2 | Sci-fi weapon models (glTF/GLB) | [Kenney.nl](https://kenney.nl) | CC0 |
| M2 | Sci-fi weapon models | [Quaternius](https://quaternius.com) | CC0 |
| M2 | Sci-fi weapon models | [Poly Pizza](https://poly.pizza) (CC0 filter) | CC0 |
| M2 | Extra models | [OpenGameArt](https://opengameart.org) (CC0/CC-BY sections) | CC0 / CC-BY |
| M2 | Extra models | Sketchfab (downloadable, license filter = CC0/CC-BY) | CC0 / CC-BY |
| M3 | Laser/impact sounds | [Kenney Audio](https://kenney.nl/assets) | CC0 |
| M3 | Weapon layers | freesound.org (CC0 search filter) | CC0 |
| M3 | UI sounds | OpenGameArt CC0 | CC0 |
| M5 | UI font (Latin) | Google Fonts (OFL) | OFL |
| M5 | UI font (Arabic) | Google Fonts Arabic family (OFL) | OFL |
| M5 | Icons | Material Symbols / Lucide (permissive) | Apache-2.0 / MIT |

## Optimization policy (M2+)

- Models are decimated to ≤ 30k triangles per weapon; textures are resized
  to ≤ 1024², converted to KTX2/ETC2 where Filament benefits.
- All conversions are done with open tools (`gltf-transform`, Filament's
  `cmgen`/`matc` from the same release as the runtime).

## Attribution rendering

CC-BY assets are credited in-app on an **About / Credits** screen (M5) and
in this file. CC0 assets are still listed here as good practice.
