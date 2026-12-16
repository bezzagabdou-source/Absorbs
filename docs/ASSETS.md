# Asset inventory and acquisition plan

No third-party model, texture, sound, font, or screenshot assets are bundled in Phase 0/1. The initial foundation uses programmatic Three.js geometry, CSS, and WebAudio synthesis. This avoids unverified licenses and keeps the initial payload small.

| Asset / category | Current status | Candidate source / license | Planned use / notes |
|---|---|---|---|
| Street props, low-poly city pieces | Not downloaded | [Quaternius Downtown City MegaKit](https://quaternius.com/packs/downtowncitymegakit.html), page states CC0 | Evaluate modular pieces for blockout. Recolor and rework to avoid generic US-city look. Verify archive license file before import. |
| Base characters/hair | Not downloaded | [Quaternius Universal Base Characters](https://quaternius.com/packs/universalbasecharacters.html), page states CC0 | Candidate for later rigged prototype, then check mobile triangle/texture budgets and validate model archive provenance. |
| Humanoid animations | Not downloaded | [Quaternius Universal Animation Library](https://quaternius.com/packs/universalanimationlibrary.html), license to verify per pack | Evaluate only after Phase 3; retarget and document source/author/license. |
| Hero scene surfaces | Procedural blockout | Generate locally in `tools/texgen` when needed | Asphalt cracks/patches, stained plaster, worn curb; reproducible scripts preferable to stock textures. |
| Ball, stone goals, clothes | Procedural geometry/materials | Original code-generated geometry | No external asset. Keep low-poly and readable; customize colors per player/team. |
| UI icons and typography | Existing system fonts / SVG/CSS | Lucide icons already present at repo level; new game package should avoid an external icon image set. Arabic font bundled in existing app, not copied into game package without need. | Check Arabic shaping, licensing and subset size before bundling fonts. |
| Audio | Synthesized WebAudio effects | Original synthesis | Ambient recordings/voice assets deferred until individual licenses and consent/provenance are checked. Darija text can be shown as subtitles without recordings. |
| UI screenshots | None reused | Game UI Database is research reference only | Copyrighted screenshots are not bundled; see `docs/UI_REFERENCES.md`. |

## Asset intake checklist

For each later asset, add one row with filename, description, creator/author, source URL, license name and URL, date obtained, modifications, and attribution requirement. Do not import assets with unclear terms. Compress and size to the active quality tier; do not commit large source archives.
