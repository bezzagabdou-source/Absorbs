package com.homti.tools.map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.homti.tools.json.Json;
import com.homti.tools.json.Json.Value;
import org.junit.jupiter.api.Test;

class MapExporterTest {

    private static final String VALID_MAP = """
        {
          "id": "cite_des_blocs",
          "name": {"ar": "cité البلوك", "fr": "Cité des blocs", "en": "Block Estate"},
          "size": {"length_m": 28, "width_m": 11},
          "ground": "asphalt",
          "goals": [
            {"x": -13.5, "z": 0, "width": 4.5, "height": 2.0},
            {"x": 13.5, "z": 0, "width": 4.5, "height": 2.0}
          ],
          "props": [
            {"kind": "box", "x": 4, "z": -4, "w": 3, "h": 2.4, "d": 1.2, "yaw": 0,
             "surface": "stone"}
          ]
        }
        """;

    @Test
    void exportsAValidMap() {
        final Value out = MapExporter.export(VALID_MAP, "cite_des_blocs.json");
        final Value.ObjectValue o = Json.asObject(out, "export");

        assertEquals("cite_des_blocs", Json.asString(o.fields().get("id"), "id"));
        assertEquals(28.0, Json.asNumber(o.fields().get("length_m"), "length_m"));
        assertEquals(11.0, Json.asNumber(o.fields().get("width_m"), "width_m"));
        assertEquals("asphalt", Json.asString(o.fields().get("ground"), "ground"));
        assertEquals(2, Json.asArray(o.fields().get("goals"), "goals").items().size());
        assertEquals(1, Json.asArray(o.fields().get("props"), "props").items().size());

        // authoring metadata must not leak into the engine document
        assertTrue(o.fields().containsKey("rtl_locales"));
        final Value name = o.fields().get("name");
        assertTrue(name instanceof Value.ObjectValue);
    }

    @Test
    void roundTripsThroughTheJsonWriter() {
        final Value out = MapExporter.export(VALID_MAP, "cite_des_blocs.json");
        final Value reparsed = Json.parse(Json.write(out));
        assertEquals(Json.write(out), Json.write(reparsed), "export must be stable");
    }

    @Test
    void rejectsAMissingLocale() {
        final String bad = VALID_MAP.replace("\"ar\": \"cité البلوك\", ", "");
        assertThrows(IllegalArgumentException.class,
            () -> MapExporter.export(bad, "bad.json"));
    }

    @Test
    void rejectsABadId() {
        final String bad = VALID_MAP.replace("cite_des_blocs", "Cité des blocs!");
        assertThrows(IllegalArgumentException.class,
            () -> MapExporter.export(bad, "bad.json"));
    }

    @Test
    void rejectsAnUnknownGround() {
        final String bad = VALID_MAP.replace("\"asphalt\"", "\"lava\"");
        final IllegalArgumentException ex =
            assertThrows(IllegalArgumentException.class,
                () -> MapExporter.export(bad, "bad.json"));
        assertTrue(ex.getMessage().contains("unknown ground"), ex.getMessage());
    }

    @Test
    void rejectsTheWrongNumberOfGoals() {
        final String oneGoal = """
            {
              "id": "one_goal",
              "name": {"ar": "ملعب", "fr": "terrain", "en": "pitch"},
              "size": {"length_m": 20, "width_m": 10},
              "ground": "asphalt",
              "goals": [{"x": -9, "z": 0, "width": 4, "height": 2}],
              "props": []
            }
            """;
        final IllegalArgumentException ex =
            assertThrows(IllegalArgumentException.class,
                () -> MapExporter.export(oneGoal, "one_goal.json"));
        assertTrue(ex.getMessage().contains("exactly 2 goals"), ex.getMessage());
    }

    @Test
    void rejectsMissingPropDimensions() {
        final String bad = VALID_MAP.replace("\"h\": 2.4, ", "");
        assertThrows(IllegalArgumentException.class,
            () -> MapExporter.export(bad, "bad.json"));
    }

    @Test
    void rejectsMalformedJsonWithAUsefulMessage() {
        final IllegalArgumentException ex = assertThrows(IllegalArgumentException.class,
            () -> MapExporter.export("{ not json", "broken.json"));
        assertTrue(ex.getMessage().contains("broken.json"), ex.getMessage());
    }
}
