package com.homti.tools.loc;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.homti.tools.json.Json;
import com.homti.tools.json.Json.Value;
import com.homti.tools.loc.LocalizationCompiler.Compiled;
import org.junit.jupiter.api.Test;

class LocalizationCompilerTest {

    private static final String VALID_CSV = """
        key,ar,fr,en
        menu.start,"ابدأ",Jouer,Play
        hud.score,"النتيجة",Score,Score
        pause.resume,"استئناف",Reprendre,Resume
        """;

    @Test
    void compilesAllThreeLocales() {
        final Compiled c = LocalizationCompiler.compile(VALID_CSV, "strings.csv");

        assertEquals(3, c.keys().size());
        assertEquals(3, c.locales().size());
        assertEquals("ابدأ", c.tables().get("ar").get("menu.start"));
        assertEquals("Jouer", c.tables().get("fr").get("menu.start"));
        assertEquals("Play", c.tables().get("en").get("menu.start"));
    }

    @Test
    void marksArabicAsRtl() {
        final Compiled c = LocalizationCompiler.compile(VALID_CSV, "strings.csv");
        assertEquals(java.util.List.of("ar"), c.rtlLocales());
    }

    @Test
    void emitsOneJsonPerLocalePlusAnIndex() {
        final Compiled c = LocalizationCompiler.compile(VALID_CSV, "strings.csv");

        final Value ar = Json.parse(LocalizationCompiler.localeJson(c, "ar"));
        assertEquals("ابدأ",
            Json.asString(Json.asObject(ar, "ar").fields().get("menu.start"), "menu.start"));

        final Value index = Json.parse(LocalizationCompiler.indexJson(c));
        final Value.ObjectValue idx = Json.asObject(index, "index");
        assertEquals(3, Json.asNumber(idx.fields().get("entry_count"), "entry_count"));
        assertEquals(1, Json.asArray(idx.fields().get("rtl"), "rtl").items().size());
        assertTrue(idx.fields().containsKey("keys"));
        assertTrue(idx.fields().containsKey("locales"));
    }

    @Test
    void rejectsAMissingTranslation() {
        final String bad = "key,ar,fr,en\nmenu.start,\"ابدأ\",Jouer,\n";
        final IllegalArgumentException ex = assertThrows(IllegalArgumentException.class,
            () -> LocalizationCompiler.compile(bad, "strings.csv"));
        assertTrue(ex.getMessage().contains("missing en translation"), ex.getMessage());
    }

    @Test
    void rejectsADuplicateKey() {
        final String bad = VALID_CSV + "menu.start,ب,ب,ب\n";
        final IllegalArgumentException ex = assertThrows(IllegalArgumentException.class,
            () -> LocalizationCompiler.compile(bad, "strings.csv"));
        assertTrue(ex.getMessage().contains("duplicate key"), ex.getMessage());
    }

    @Test
    void rejectsAMissingRequiredLocale() {
        final String bad = "key,fr,en\nmenu.start,Jouer,Play\n";
        final IllegalArgumentException ex = assertThrows(IllegalArgumentException.class,
            () -> LocalizationCompiler.compile(bad, "strings.csv"));
        assertTrue(ex.getMessage().contains("'ar'"), ex.getMessage());
    }

    @Test
    void rejectsAMalformedKey() {
        final String bad = "key,ar,fr,en\n\"Menu Start\",x,y,z\n";
        final IllegalArgumentException ex = assertThrows(IllegalArgumentException.class,
            () -> LocalizationCompiler.compile(bad, "strings.csv"));
        assertTrue(ex.getMessage().contains("bad key"), ex.getMessage());
    }

    @Test
    void handlesQuotedFieldsWithCommasAndEscapedQuotes() {
        final String csv = "key,ar,fr,en\n"
            + "line.quote,\"قال: \\\"مرحبا\\\"\",a,b\n"
            + "line.comma,\"واحد, اثنان\",c,d\n";
        final Compiled c = LocalizationCompiler.compile(csv, "strings.csv");
        assertEquals("قال: \"مرحبا\"", c.tables().get("ar").get("line.quote"));
        assertEquals("واحد, اثنان", c.tables().get("ar").get("line.comma"));
    }

    @Test
    void rejectsUnterminatedQuotes() {
        assertThrows(IllegalArgumentException.class,
            () -> LocalizationCompiler.parseCsv("a,\"unterminated", "x.csv"));
    }
}
