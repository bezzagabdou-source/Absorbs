package com.homti.tools.audit;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.stream.Stream;

/**
 * Enforces the asset licensing rule from {@code docs/ASSETS.md}:
 *
 * <blockquote>every file that lands in {@code assets/} must have a row before
 * it is committed; only CC0 / CC-BY (and other permissive free licences) are
 * accepted; anything we generated ourselves must say so.</blockquote>
 *
 * <p>Rules enforced, per markdown table row:
 * <ol>
 *   <li>the License cell must be non-empty;</li>
 *   <li>it must name an allow-listed licence (or GENERATED / AUTHORED);</li>
 *   <li>a third-party licence must come with an {@code http} source URL in
 *       the same row;</li>
 *   <li>if a Status column exists its value must be one of the known
 *       statuses;</li>
 *   <li>every file under {@code assets/} must be mentioned somewhere in the
 *       document.</li>
 * </ol>
 *
 * Exit code: 0 clean, 1 violations, 2 usage error — so CI can call it
 * directly.
 *
 * <pre>
 *   gradle assetLicenseAuditor --args="docs/ASSETS.md assets"
 * </pre>
 */
public final class AssetLicenseAuditor {

    /** Licences we accept without further review (brief: free/legal only). */
    private static final Set<String> ALLOWED_LICENSES = Set.of(
        "cc0", "cc0-1.0", "cc-by", "cc-by-4.0", "cc-by-3.0", "cc-by-2.0",
        "cc-by-sa", "cc-by-sa-4.0", "cc-by-sa-3.0",
        "mit", "odbl", "unlicense", "public domain", "pd", "bsd", "bsd-3-clause",
        "apache-2.0", "0bsd", "zlib", "ofl", "sil ofl",
        // ours, no third-party licence applies
        "generated", "generated (ours)", "authored", "authored (ours)");

    private static final Set<String> KNOWN_STATUSES =
        Set.of("planned", "vendored", "generated", "authored");

    /** A licence that belongs to somebody else and therefore needs a URL. */
    private static final Set<String> THIRD_PARTY = Set.of(
        "cc0", "cc0-1.0", "cc-by", "cc-by-4.0", "cc-by-3.0", "cc-by-2.0",
        "cc-by-sa", "cc-by-sa-4.0", "cc-by-sa-3.0",
        "mit", "odbl", "unlicense", "public domain", "pd", "bsd", "bsd-3-clause",
        "apache-2.0", "0bsd", "zlib", "ofl", "sil ofl");

    public record Violation(int line, String message) {
        @Override
        public String toString() {
            return "line " + line + ": " + message;
        }
    }

    private AssetLicenseAuditor() {}

    // ------------------------------------------------------------------
    // audit
    // ------------------------------------------------------------------

    /**
     * Audits the markdown document. {@code referencedFileNames} is the set of
     * file names found under {@code assets/} (may be empty).
     */
    public static List<Violation> audit(String markdown, Set<String> referencedFileNames) {
        final List<Violation> violations = new ArrayList<>();
        final String[] lines = markdown.split("\n", -1);

        int licenseColumn = -1;
        int statusColumn = -1;
        int assetColumn = -1;
        int sourceColumn = -1;

        for (int i = 0; i < lines.length; i++) {
            final String line = lines[i].trim();
            final int lineNo = i + 1;

            if (line.isEmpty()) {
                continue;
            }
            if (line.startsWith("|")) {
                final String[] cells = splitRow(line);
                if (isSeparatorRow(cells)) {
                    continue;
                }
                if (licenseColumn < 0 || looksLikeHeader(cells)) {
                    licenseColumn = indexOfColumn(cells, "licen");
                    statusColumn = indexOfColumn(cells, "status");
                    assetColumn = indexOfColumn(cells, "asset");
                    sourceColumn = indexOfColumn(cells, "url");
                    if (sourceColumn < 0) {
                        sourceColumn = indexOfColumn(cells, "source");
                    }
                    continue;
                }
                if (licenseColumn >= cells.length) {
                    continue;  // short row in an unrelated table
                }

                final String license = cells[licenseColumn].trim();
                if (license.isEmpty()) {
                    violations.add(new Violation(lineNo, "empty License cell"));
                    continue;
                }
                if (!licenseMatches(license)) {
                    violations.add(new Violation(lineNo,
                        "licence '" + license + "' is not on the allow-list"));
                    continue;
                }
                if (isThirdParty(license)) {
                    // a table that declares a source/URL column must fill it;
                    // tables without one at least need a link in the row
                    final boolean hasSource =
                        sourceColumn >= 0 && sourceColumn < cells.length
                            && !cells[sourceColumn].trim().isEmpty();
                    final boolean hasLink = line.contains("http");
                    if (!hasSource && !hasLink) {
                        violations.add(new Violation(lineNo,
                            "third-party licence '" + license + "' has no source URL"));
                    }
                }
                if (statusColumn >= 0 && statusColumn < cells.length) {
                    final String status = cells[statusColumn].trim().toLowerCase(Locale.ROOT);
                    if (!status.isEmpty() && !KNOWN_STATUSES.contains(status)
                        && !status.contains("/")) {
                        violations.add(new Violation(lineNo,
                            "unknown status '" + cells[statusColumn].trim() + "'"));
                    }
                }
                continue;
            }
            if (line.startsWith("#")) {
                // a new section starts a new table: reset column mapping
                licenseColumn = -1;
                statusColumn = -1;
                assetColumn = -1;
                sourceColumn = -1;
            }
        }

        // every file in assets/ must be documented
        for (String fileName : referencedFileNames) {
            if (!markdown.contains(fileName)) {
                violations.add(new Violation(0,
                    "asset file '" + fileName + "' is not mentioned in the document"));
            }
        }

        return violations;
    }

    private static boolean licenseMatches(String license) {
        final String lower = license.toLowerCase(Locale.ROOT);
        for (String allowed : ALLOWED_LICENSES) {
            if (lower.contains(allowed)) {
                return true;
            }
        }
        // compound cells like "CC0 / GENERATED" or "CC0 base"
        final String[] parts = lower.split("[/,]");
        for (String part : parts) {
            final String trimmed = part.trim();
            if (trimmed.isEmpty()) {
                continue;
            }
            for (String allowed : ALLOWED_LICENSES) {
                if (trimmed.contains(allowed)) {
                    return true;
                }
            }
        }
        return false;
    }

    private static boolean isThirdParty(String license) {
        final String lower = license.toLowerCase(Locale.ROOT);
        for (String tp : THIRD_PARTY) {
            if (lower.contains(tp)) {
                // "GENERATED" wins over a stray CC0 mention only if both
                // appear: an entry is ours only when it says so explicitly.
                if (lower.contains("generated") || lower.contains("authored")) {
                    return false;
                }
                return true;
            }
        }
        return false;
    }

    // ------------------------------------------------------------------
    // markdown row helpers
    // ------------------------------------------------------------------

    static String[] splitRow(String line) {
        String body = line;
        if (body.startsWith("|")) {
            body = body.substring(1);
        }
        if (body.endsWith("|")) {
            body = body.substring(0, body.length() - 1);
        }
        return body.split("\\|", -1);
    }

    private static boolean isSeparatorRow(String[] cells) {
        for (String cell : cells) {
            final String trimmed = cell.trim();
            if (trimmed.isEmpty() || trimmed.replace(":", "").replace("-", "").isEmpty()) {
                continue;
            }
            return false;
        }
        return true;
    }

    private static boolean looksLikeHeader(String[] cells) {
        for (String cell : cells) {
            final String trimmed = cell.trim().toLowerCase(Locale.ROOT);
            if (trimmed.equals("asset") || trimmed.equals("license")
                || trimmed.equals("licence") || trimmed.equals("status")) {
                return true;
            }
        }
        return false;
    }

    private static int indexOfColumn(String[] cells, String needle) {
        for (int i = 0; i < cells.length; i++) {
            if (cells[i].trim().toLowerCase(Locale.ROOT).contains(needle)) {
                return i;
            }
        }
        return -1;
    }

    // ------------------------------------------------------------------
    // CLI
    // ------------------------------------------------------------------

    public static void main(String[] args) throws IOException {
        if (args.length < 1) {
            System.err.println("usage: AssetLicenseAuditor <assetsMarkdown> [assetsDir]");
            System.exit(2);
        }
        final Path markdownPath = Path.of(args[0]);
        if (!Files.isRegularFile(markdownPath)) {
            System.err.println("AssetLicenseAuditor: not a file: " + markdownPath);
            System.exit(2);
        }

        final Set<String> assetFiles = new java.util.TreeSet<>();
        if (args.length > 1) {
            final Path assetsDir = Path.of(args[1]);
            if (Files.isDirectory(assetsDir)) {
                try (Stream<Path> walk = Files.walk(assetsDir)) {
                    walk.filter(Files::isRegularFile)
                        .map(p -> assetsDir.relativize(p).toString().replace('\\', '/'))
                        .forEach(assetFiles::add);
                }
            }
        }

        final List<Violation> violations = audit(Files.readString(markdownPath), assetFiles);
        if (violations.isEmpty()) {
            System.out.printf(Locale.ROOT,
                "AssetLicenseAuditor: OK (%d asset file(s) documented)%n", assetFiles.size());
            return;
        }
        System.err.println("AssetLicenseAuditor: " + violations.size() + " violation(s):");
        for (Violation v : violations) {
            System.err.println("  - " + v);
        }
        System.exit(1);
    }
}
