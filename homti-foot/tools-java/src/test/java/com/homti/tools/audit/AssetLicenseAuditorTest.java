package com.homti.tools.audit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.homti.tools.audit.AssetLicenseAuditor.Violation;
import java.util.List;
import java.util.Set;
import org.junit.jupiter.api.Test;

class AssetLicenseAuditorTest {

    private static final String CLEAN_DOC = """
        # ASSETS.md

        ## 1. Third-party 3D models

        | Asset | Source URL | Author | License | Status | Notes |
        |---|---|---|---|---|---|
        | Universal Base Characters | https://quaternius.com/packs/x.html | Quaternius | CC0 | PLANNED | Base bodies. |
        | Kenney UI Pack | https://kenney.nl/assets/ui-pack | Kenney | CC0 | PLANNED | Icons. |
        | ambientCG PBR | https://ambientcg.com | ambientCG | CC0-1.0 | VENDORED | Kerb textures. |

        ## 2. Ours

        | Asset | Source | License | Status | Notes |
        |---|---|---|---|---|
        | Ball textures | `tools/texgen` | GENERATED | PLANNED | Seeded. |
        | Plates | `tools/texgen/plates.py` | GENERATED (ours) | AUTHORED | No real numbers. |
        """;

    @Test
    void acceptsADocumentThatFollowsTheRules() {
        final List<Violation> violations = AssetLicenseAuditor.audit(CLEAN_DOC, Set.of());
        assertEquals(List.of(), violations, () -> violations.toString());
    }

    @Test
    void rejectsAnEmptyLicenseCell() {
        final String doc = CLEAN_DOC.replace("| Quaternius | CC0 | PLANNED |",
            "| Quaternius |  | PLANNED |");
        final List<Violation> violations = AssetLicenseAuditor.audit(doc, Set.of());
        assertFalse(violations.isEmpty());
        assertTrue(violations.get(0).message().contains("empty License"),
            violations.get(0).message());
    }

    @Test
    void rejectsANonFreeLicence() {
        final String doc = CLEAN_DOC.replace("| Quaternius | CC0 | PLANNED |",
            "| Quaternius | All Rights Reserved | PLANNED |");
        final List<Violation> violations = AssetLicenseAuditor.audit(doc, Set.of());
        assertTrue(violations.stream().anyMatch(v -> v.message().contains("not on the allow-list")),
            () -> violations.toString());
    }

    @Test
    void rejectsAThirdPartyLicenceWithoutASource() {
        final String doc = CLEAN_DOC.replace(
            "| Universal Base Characters | https://quaternius.com/packs/x.html | Quaternius | CC0 | PLANNED | Base bodies. |",
            "| Universal Base Characters |  | Quaternius | CC0 | PLANNED | Base bodies. |");
        final List<Violation> violations = AssetLicenseAuditor.audit(doc, Set.of());
        assertTrue(violations.stream().anyMatch(v -> v.message().contains("no source URL")),
            () -> violations.toString());
    }

    @Test
    void rejectsAnUnknownStatus() {
        final String doc = CLEAN_DOC.replace("| CC0 | PLANNED |", "| CC0 | wip-ish |");
        final List<Violation> violations = AssetLicenseAuditor.audit(doc, Set.of());
        assertTrue(violations.stream().anyMatch(v -> v.message().contains("unknown status")),
            () -> violations.toString());
    }

    @Test
    void rejectsAnUndocumentedAssetFile() {
        final List<Violation> violations =
            AssetLicenseAuditor.audit(CLEAN_DOC, Set.of("textures/secret.png"));
        assertTrue(violations.stream()
            .anyMatch(v -> v.message().contains("secret.png")), () -> violations.toString());
    }

    @Test
    void acceptsADocumentedAssetFile() {
        final List<Violation> violations =
            AssetLicenseAuditor.audit(CLEAN_DOC, Set.of("Universal Base Characters"));
        assertEquals(List.of(), violations, () -> violations.toString());
    }

    @Test
    void flagsEveryViolationWithItsLineNumber() {
        final String doc = """
            # ASSETS.md

            | Asset | License | Status |
            |---|---|---|
            | ours | GENERATED | PLANNED |
            | bad | Proprietary | PLANNED |
            | noLicense |  | PLANNED |
            """;
        final List<Violation> violations = AssetLicenseAuditor.audit(doc, Set.of());
        assertEquals(2, violations.size(), () -> violations.toString());
        assertEquals(6, violations.get(0).line());
        assertEquals(7, violations.get(1).line());
    }
}
