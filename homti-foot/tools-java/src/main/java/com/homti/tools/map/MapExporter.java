package com.homti.tools.map;

import com.homti.tools.json.Json;
import com.homti.tools.json.Json.Value;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.regex.Pattern;

/**
 * Validates a human-authored map source and exports the compact JSON the
 * engine loads at runtime.
 *
 * <p>Source format (one file per map, e.g. {@code data/maps/cite_des_blocs.json}):
 *
 * <pre>
 * {
 *   "id": "cite_des_blocs",
 *   "name": {"ar": "cité البلوك", "fr": "Cité des blocs", "en": "Block Estate"},
 *   "size": {"length_m": 28, "width_m": 11},
 *   "ground": "asphalt",
 *   "goals": [{"x": -13.5, "z": 0, "width": 4.5, "height": 2.0}],
 *   "props": [{"kind": "box", "x": 4, "z": -4, "w": 3, "h": 2.4, "d": 1.2,
 *              "yaw": 0, "surface": "stone"}]
 * }
 * </pre>
 *
 * <p>Exported output keeps only what the engine reads, drops authoring-only
 * notes, and is written as a single deterministic document so the diff of a
 * map edit stays readable.
 *
 * <pre>
 *   gradle mapExporter --args="data/maps out/maps"
 * </pre>
 */
public final class MapExporter {

    private static final Pattern ID_PATTERN = Pattern.compile("[a-z0-9_]+");
    private static final List<String> LOCALES = List.of("ar", "fr", "en");
    private static final List<String> GROUNDS =
        List.of("asphalt", "dirt", "concrete", "grass", "stone", "wood", "metal_car", "glass",
            "puddle");
    private static final List<String> PROP_KINDS =
        List.of("box", "cylinder", "car", "lamp", "tree", "wall", "crate");

    private MapExporter() {}

    // ------------------------------------------------------------------
    // validation + export
    // ------------------------------------------------------------------

    /** Parses and validates one source document, returning the export. */
    public static Value export(String sourceJson, String sourceName) {
        final Value root;
        try {
            root = Json.parse(sourceJson);
        } catch (RuntimeException ex) {
            throw new IllegalArgumentException(sourceName + ": " + ex.getMessage(), ex);
        }

        final Value.ObjectValue o = Json.asObject(root, sourceName);
        final Map<String, Value> fields = o.fields();

        final String id = requireString(fields, "id", sourceName);
        if (!ID_PATTERN.matcher(id).matches()) {
            throw new IllegalArgumentException(
                sourceName + ": id '" + id + "' must match [a-z0-9_]+");
        }

        // --- localised name: ar/fr/en all required (brief §R: AR/FR/EN+RTL)
        final Value.ObjectValue name = Json.asObject(require(fields, "name", sourceName),
            sourceName + ".name");
        for (String locale : LOCALES) {
            final Value v = name.fields().get(locale);
            if (v == null) {
                throw new IllegalArgumentException(
                    sourceName + ": name." + locale + " is required (AR/FR/EN)");
            }
            final String text = Json.asString(v, sourceName + ".name." + locale);
            if (text.isBlank()) {
                throw new IllegalArgumentException(
                    sourceName + ": name." + locale + " must not be blank");
            }
        }

        // --- size
        final Value.ObjectValue size =
            Json.asObject(require(fields, "size", sourceName), sourceName + ".size");
        final double length = Json.asNumber(require(size.fields(), "length_m", sourceName),
            sourceName + ".size.length_m");
        final double width =
            Json.asNumber(require(size.fields(), "width_m", sourceName), sourceName + ".size.width_m");
        if (!(length > 0) || !(width > 0)) {
            throw new IllegalArgumentException(sourceName + ": size must be positive");
        }
        if (length <= width) {
            throw new IllegalArgumentException(
                sourceName + ": length_m (" + length + ") must exceed width_m (" + width + ")");
        }

        // --- ground surface
        final String ground = Json.asString(require(fields, "ground", sourceName),
            sourceName + ".ground");
        if (!GROUNDS.contains(ground)) {
            throw new IllegalArgumentException(sourceName + ": unknown ground '" + ground
                + "' (expected one of " + GROUNDS + ")");
        }

        // --- goals
        final Value.ArrayValue goals =
            Json.asArray(require(fields, "goals", sourceName), sourceName + ".goals");
        if (goals.items().size() != 2) {
            throw new IllegalArgumentException(
                sourceName + ": exactly 2 goals are required, got " + goals.items().size());
        }
        final List<Value> exportedGoals = new ArrayList<>(goals.items().size());
        for (int i = 0; i < goals.items().size(); i++) {
            final String where = sourceName + ".goals[" + i + "]";
            final Value.ObjectValue g = Json.asObject(goals.items().get(i), where);
            checkFinite(g.fields(), List.of("x", "z", "width", "height"), where);
            final double gw = Json.asNumber(g.fields().get("width"), where + ".width");
            final double gh = Json.asNumber(g.fields().get("height"), where + ".height");
            if (!(gw > 0) || !(gh > 0)) {
                throw new IllegalArgumentException(where + ": goal size must be positive");
            }
            exportedGoals.add(g);
        }

        // --- props
        final Value.ArrayValue props =
            Json.asArray(require(fields, "props", sourceName), sourceName + ".props");
        final List<Value> exportedProps = new ArrayList<>(props.items().size());
        for (int i = 0; i < props.items().size(); i++) {
            final String where = sourceName + ".props[" + i + "]";
            final Value.ObjectValue p = Json.asObject(props.items().get(i), where);
            final String kind = Json.asString(require(p.fields(), "kind", where), where + ".kind");
            if (!PROP_KINDS.contains(kind)) {
                throw new IllegalArgumentException(where + ": unknown prop kind '" + kind
                    + "' (expected one of " + PROP_KINDS + ")");
            }
            checkFinite(p.fields(),
                List.of("x", "z", "w", "h", "d", "yaw"), where);
            final double h = Json.asNumber(p.fields().get("h"), where + ".h");
            if (h <= 0) {
                throw new IllegalArgumentException(where + ": height must be positive");
            }
            exportedProps.add(p);
        }

        // --- assemble the engine-facing document
        final Map<String, Value> out = new LinkedHashMap<>();
        out.put("id", Json.str(id));
        out.put("name", name);
        out.put("length_m", Json.num(length));
        out.put("width_m", Json.num(width));
        out.put("ground", Json.str(ground));
        out.put("goals", Json.arr(exportedGoals));
        out.put("props", Json.arr(exportedProps));
        out.put("rtl_locales", Json.arr(List.of(Json.str("ar"))));
        return new Value.ObjectValue(out);
    }

    private static void checkFinite(Map<String, Value> fields, List<String> keys, String where) {
        for (String key : keys) {
            final Value v = fields.get(key);
            if (v == null) {
                throw new IllegalArgumentException(where + ": '" + key + "' is required");
            }
            final double d = Json.asNumber(v, where + "." + key);
            if (Double.isNaN(d) || Double.isInfinite(d)) {
                throw new IllegalArgumentException(where + ": '" + key + "' must be finite");
            }
        }
    }

    private static Value require(Map<String, Value> fields, String key, String where) {
        final Value v = fields.get(key);
        if (v == null || v instanceof Value.NullValue) {
            throw new IllegalArgumentException(where + ": missing required field '" + key + "'");
        }
        return v;
    }

    private static String requireString(Map<String, Value> fields, String key, String where) {
        return Json.asString(require(fields, key, where), where + "." + key);
    }

    // ------------------------------------------------------------------
    // CLI
    // ------------------------------------------------------------------

    public static void main(String[] args) throws IOException {
        if (args.length < 2) {
            System.err.println("usage: MapExporter <sourceDir> <outDir>");
            System.exit(2);
        }
        final Path sourceDir = Path.of(args[0]);
        final Path outDir = Path.of(args[1]);

        final List<Path> sources = new ArrayList<>();
        try (var stream = Files.list(sourceDir)) {
            stream.filter(p -> p.getFileName().toString().endsWith(".json"))
                .sorted()
                .forEach(sources::add);
        }
        if (sources.isEmpty()) {
            System.err.println("MapExporter: no .json maps in " + sourceDir);
            System.exit(1);
        }

        Files.createDirectories(outDir);
        int exported = 0;
        for (Path src : sources) {
            final String fileName = src.getFileName().toString();
            final Value out = export(Files.readString(src), fileName);
            final Path target = outDir.resolve(fileName);
            Files.writeString(target, Json.writePretty(out));
            exported++;
            System.out.println("map ok: " + fileName);
        }
        System.out.printf(Locale.ROOT, "MapExporter: %d map(s) -> %s%n", exported, outDir);
    }
}
