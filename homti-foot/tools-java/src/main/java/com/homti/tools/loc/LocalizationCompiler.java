package com.homti.tools.loc;

import com.homti.tools.json.Json;
import com.homti.tools.json.Json.Value;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.regex.Pattern;

/**
 * Compiles the translation CSV into per-locale string tables for the engine.
 *
 * <p>Input (UTF-8, RFC-4180 quoting, one header row):
 *
 * <pre>
 * key,ar,fr,en
 * menu.start,"ابدأ",Jouer,Play
 * hud.score,"النتيجة",Score,Score
 * </pre>
 *
 * <p>Output:
 * <ul>
 *   <li>{@code <out>/ar.json}, {@code fr.json}, {@code en.json} — flat
 *       key/value tables;</li>
 *   <li>{@code <out>/index.json} — key order, locale list and the RTL locale
 *       set (Arabic mirrors the HUD, brief §R).</li>
 * </ul>
 *
 * <p>The compiler is strict: a missing translation, a duplicate key or a
 * malformed key fails the build rather than shipping a hole in the UI.
 *
 * <pre>
 *   gradle localizationCompiler --args="localization/strings.csv out/loc"
 * </pre>
 */
public final class LocalizationCompiler {

    private static final Pattern KEY_PATTERN =
        Pattern.compile("[a-z0-9_]+(\\.[a-z0-9_]+)*");
    private static final Set<String> REQUIRED_LOCALES = Set.of("ar", "fr", "en");
    private static final Set<String> RTL_LOCALES = Set.of("ar", "he", "fa", "ur");

    private LocalizationCompiler() {}

    /** One compiled locale: locale tag -> flat key/value map. */
    public record Compiled(Map<String, Map<String, String>> tables,
                           List<String> keys,
                           List<String> locales,
                           List<String> rtlLocales) {}

    // ------------------------------------------------------------------
    // compile
    // ------------------------------------------------------------------

    public static Compiled compile(String csv, String sourceName) {
        final List<String[]> rows = parseCsv(csv, sourceName);
        if (rows.isEmpty()) {
            throw new IllegalArgumentException(sourceName + ": empty file");
        }

        final String[] header = rows.get(0);
        if (header.length < 2) {
            throw new IllegalArgumentException(sourceName + ": header needs at least key + locale");
        }
        final String first = header[0].trim();
        if (!first.equalsIgnoreCase("key")) {
            throw new IllegalArgumentException(
                sourceName + ": first column must be 'key', got '" + first + "'");
        }

        final List<String> locales = new ArrayList<>();
        for (int i = 1; i < header.length; i++) {
            final String locale = header[i].trim().toLowerCase(Locale.ROOT);
            if (locale.isEmpty()) {
                throw new IllegalArgumentException(sourceName + ": empty locale column");
            }
            if (locales.contains(locale)) {
                throw new IllegalArgumentException(sourceName + ": duplicate locale '" + locale + "'");
            }
            locales.add(locale);
        }
        for (String required : REQUIRED_LOCALES) {
            if (!locales.contains(required)) {
                throw new IllegalArgumentException(
                    sourceName + ": missing required locale '" + required + "'");
            }
        }

        final Map<String, Map<String, String>> tables = new LinkedHashMap<>();
        for (String locale : locales) {
            tables.put(locale, new LinkedHashMap<>());
        }
        final List<String> keys = new ArrayList<>();
        final Set<String> seen = new LinkedHashSet<>();

        for (int r = 1; r < rows.size(); r++) {
            final String[] row = rows.get(r);
            final int lineNo = r + 1;  // header is line 1
            if (row.length == 1 && row[0].trim().isEmpty()) {
                continue;  // trailing blank line
            }
            if (row.length != header.length) {
                throw new IllegalArgumentException(sourceName + " line " + lineNo + ": expected "
                    + header.length + " columns, got " + row.length);
            }
            final String key = row[0].trim();
            if (!KEY_PATTERN.matcher(key).matches()) {
                throw new IllegalArgumentException(sourceName + " line " + lineNo
                    + ": bad key '" + key + "' (expected dotted lower_snake)");
            }
            if (!seen.add(key)) {
                throw new IllegalArgumentException(
                    sourceName + " line " + lineNo + ": duplicate key '" + key + "'");
            }
            keys.add(key);

            for (int c = 1; c < header.length; c++) {
                final String locale = locales.get(c - 1);
                final String value = row[c];
                if (value == null || value.isBlank()) {
                    throw new IllegalArgumentException(sourceName + " line " + lineNo
                        + ": missing " + locale + " translation for '" + key + "'");
                }
                tables.get(locale).put(key, value);
            }
        }
        if (keys.isEmpty()) {
            throw new IllegalArgumentException(sourceName + ": no entries");
        }

        final List<String> rtl = locales.stream().filter(RTL_LOCALES::contains).toList();
        return new Compiled(tables, keys, locales, rtl);
    }

    // ------------------------------------------------------------------
    // output documents
    // ------------------------------------------------------------------

    public static String localeJson(Compiled compiled, String locale) {
        final Map<String, Value> out = new LinkedHashMap<>();
        for (String key : compiled.keys()) {
            out.put(key, Json.str(compiled.tables().get(locale).get(key)));
        }
        return Json.writePretty(new Value.ObjectValue(out));
    }

    public static String indexJson(Compiled compiled) {
        final Map<String, Value> out = new LinkedHashMap<>();
        out.put("keys", Json.arr(compiled.keys().stream().map(Json::str).toList()));
        out.put("locales", Json.arr(compiled.locales().stream().map(Json::str).toList()));
        out.put("rtl", Json.arr(compiled.rtlLocales().stream().map(Json::str).toList()));
        out.put("entry_count", Json.num(compiled.keys().size()));
        return Json.writePretty(new Value.ObjectValue(out));
    }

    // ------------------------------------------------------------------
    // CSV
    // ------------------------------------------------------------------

    static List<String[]> parseCsv(String csv, String sourceName) {
        final List<String[]> rows = new ArrayList<>();
        final List<String> current = new ArrayList<>();
        final StringBuilder field = new StringBuilder();
        boolean inQuotes = false;
        boolean fieldWasQuoted = false;

        for (int i = 0; i < csv.length(); i++) {
            final char c = csv.charAt(i);
            if (inQuotes) {
                if (c == '"') {
                    if (i + 1 < csv.length() && csv.charAt(i + 1) == '"') {
                        field.append('"');
                        i++;
                    } else {
                        inQuotes = false;
                    }
                } else {
                    field.append(c);
                }
            } else if (c == '"' && field.length() == 0) {
                inQuotes = true;
                fieldWasQuoted = true;
            } else if (c == ',') {
                current.add(field.toString());
                field.setLength(0);
                fieldWasQuoted = false;
            } else if (c == '\n') {
                current.add(field.toString());
                field.setLength(0);
                rows.add(current.toArray(new String[0]));
                current.clear();
                fieldWasQuoted = false;
            } else if (c == '\r') {
                // swallow; \r\n handled by the \n branch
            } else {
                field.append(c);
            }
        }
        if (inQuotes) {
            throw new IllegalArgumentException(sourceName + ": unterminated quoted field");
        }
        if (field.length() > 0 || !current.isEmpty() || fieldWasQuoted) {
            current.add(field.toString());
            rows.add(current.toArray(new String[0]));
        }
        return rows;
    }

    // ------------------------------------------------------------------
    // CLI
    // ------------------------------------------------------------------

    public static void main(String[] args) throws IOException {
        if (args.length < 2) {
            System.err.println("usage: LocalizationCompiler <strings.csv> <outDir>");
            System.exit(2);
        }
        final Path csvPath = Path.of(args[0]);
        final Path outDir = Path.of(args[1]);

        final Compiled compiled = compile(Files.readString(csvPath),
            csvPath.getFileName().toString());
        Files.createDirectories(outDir);
        for (String locale : compiled.locales()) {
            final Path target = outDir.resolve(locale + ".json");
            Files.writeString(target, localeJson(compiled, locale));
            System.out.println("locale ok: " + target.getFileName() + " ("
                + compiled.tables().get(locale).size() + " keys)");
        }
        Files.writeString(outDir.resolve("index.json"), indexJson(compiled));
        System.out.printf(Locale.ROOT, "LocalizationCompiler: %d keys, %d locale(s), RTL=%s%n",
            compiled.keys().size(), compiled.locales().size(), compiled.rtlLocales());
    }
}
