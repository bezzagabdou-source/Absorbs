# Asset inventory and acquisition plan

No third-party model, texture, sound, font, or screenshot assets are bundled in Phase 0/1. The initial foundation uses programmatic Three.js geometry, CSS, and WebAudio synthesis. This avoids unverified licenses and keeps the initial payload small.

| Asset / category | Current status | Candidate source / license | Planned use / notes |
|---|---|---|---|
| Street/building pieces | Not downloaded | [Quaternius Downtown City MegaKit](https://quaternius.com/packs/downtowncitymegakit.html) (315 models, CC0 page), [Modular Streets Pack](https://quaternius.com/packs/modularstreets.html) (25 models, CC0 page) | Evaluate modular pieces for blockout. Recolor and rework to avoid generic US-city look. Verify archive license file before import. |
| Vehicles | Not downloaded | [Quaternius Cars Pack](https://quaternius.com/packs/cars.html) (8 models, CC0 page) | Candidate generic silhouettes only; recolor and adapt to Algerian traffic. Does not provide exact listed local fleet. Verify included license. |
| Trees/foliage | Not downloaded | [Quaternius Stylized Tree Pack](https://quaternius.com/packs/stylizedtree.html) (45 models, CC0 page) | Evaluate low-poly models as a base, with leaf tone/shape adjustments to fit the street; test instancing/LOD and verify archive license. |
| Base characters/hair | Not downloaded | [Quaternius Universal Base Characters](https://quaternius.com/packs/universalbasecharacters.html), page states CC0 | Candidate for later rigged prototype, then check mobile triangle/texture budgets and validate model archive provenance. |
| Humanoid animations | Not downloaded | [Quaternius Universal Animation Library](https://quaternius.com/packs/universalanimationlibrary.html), license to verify per pack | Evaluate only after Phase 3; retarget and document source/author/license. |
| Hero scene surfaces | Procedural blockout | Generate locally in `tools/texgen` when needed | Asphalt cracks/patches, stained plaster, worn curb; reproducible scripts preferable to stock textures. |
| Ball, stone goals, clothes | Procedural geometry/materials | Original code-generated geometry | No external asset. Keep low-poly and readable; customize colors per player/team. |
| UI icons and typography | Original SVG icon and PNG Apple touch icon generated in `homti-foot/public/`; CSS/system fonts | No third-party imagery or font fetch. Lucide icons available at repo level are not copied into the game package. | Keep icon source in `homti-foot/public/icon.svg`; PNG is a rasterized original geometric mark. Check Arabic shaping before language UI ships. |
| Audio | Synthesized WebAudio effects | Original synthesis | Ambient recordings/voice assets deferred until individual licenses and consent/provenance are checked. Darija text can be shown as subtitles without recordings. |
| UI screenshots | None reused | Game UI Database is research reference only | Copyrighted screenshots are not bundled; see `docs/UI_REFERENCES.md`. |

## Asset intake checklist

For each later asset, add one row with filename, description, creator/author, source URL, license name and URL, date obtained, modifications, and attribution requirement. Do not import assets with unclear terms. Compress and size to the active quality tier; do not commit large source archives.
