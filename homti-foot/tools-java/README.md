# tools-java — build-time tools for HOMTI FOOT

Four small, dependency-free CLI tools that run at **build time**, not in the
game. They are plain Java 17 (JDK only — the game never ships a JVM) so they
run identically on Windows, macOS, Linux and the CI runners.

| Tool | Input | Output |
|---|---|---|
| `atlasPacker` | PNG sprites in a folder | sprite atlas PNG + `.atlas.json` |
| `mapExporter` | authored map JSON (AR/FR/EN) | engine map JSON |
| `localizationCompiler` | translation CSV | `ar.json`, `fr.json`, `en.json`, `index.json` |
| `assetLicenseAuditor` | `docs/ASSETS.md` (+ `assets/`) | report on stdout, exit code |

## Running

From `homti-foot/tools-java` (Gradle 8.x, any JDK ≥ 17):

```sh
gradle test                                   # unit tests
gradle atlasPacker        --args="../art src/map/out/256"
gradle mapExporter        --args="../data/maps/source.json ../data/maps/out.json"
gradle localizationCompiler --args="../localization/strings.csv ../data/loc"
gradle assetLicenseAuditor --args="../docs/ASSETS.md ../assets"
```

Each task's working directory is the **game root** (`homti-foot/`), so the
`../` prefixes above are only needed when you invoke the tools with paths
relative to `tools-java/`. `gradle run --args="..."` is not used — every tool
declares its own `JavaExec` task.

## Contracts

**`atlasPacker`** packs shelf-wise: sprites are sorted by height (then name)
and placed left→right on a shelf, growing the shelf height when the row is
full. Width is capped at `maxWidth`; a sprite wider than that fails the build.
The result is deterministic — the same inputs always produce byte-identical
PNG and JSON — so it can be committed or regenerated freely. `trim: true`
grows the atlas to the next power of two. Sprites larger than the atlas fail;
a duplicate sprite name fails.

**`mapExporter`** validates the authored map before anything reaches the
engine: unique `id` (`lower_snake`), the three locales for `name` (`ar` is the
canonical wording — brief §L), `size`, `ground`, exactly two `goals`, and
dimensioned props with optional `surface`. It emits `source`, `rtl_locales`
and `notes` for the runtime and drops `notes`/`author`.

**`localizationCompiler`** is strict on purpose: a missing translation, a
duplicate key or a malformed key (`dotted lower_snake`) fails the build rather
than shipping a hole in the UI. It writes one flat table per locale plus
`index.json` (key order, locale list, RTL set — Arabic mirrors the HUD, brief
§R).

**`assetLicenseAuditor`** enforces brief §M for third-party assets: every
licensing cell must be on the free allow-list, third-party rows must carry a
source (a `Source`/`Source URL` column or a link in the row), and every file
under `assets/` must be mentioned in `docs/ASSETS.md`. Statuses are
`PLANNED`, `VENDORED`, `GENERATED`, `AUTHORED`, or `path@status`.
Exit codes: `0` clean, `1` violations, `2` usage error.

## Tests

`gradle test` runs four JUnit 5 classes covering packing geometry
(no overlap, deterministic output, JSON escaping), map validation, CSV
compiling (quoting, RTL, missing/duplicate keys) and every auditor rule.
CI runs the tests **and** audits the real `docs/ASSETS.md`, so a new asset
table with a bad licence fails the pipeline.
