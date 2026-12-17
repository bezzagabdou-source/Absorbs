package com.homti.tools.atlas;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.homti.tools.atlas.AtlasPacker.Layout;
import com.homti.tools.atlas.AtlasPacker.Placed;
import com.homti.tools.atlas.AtlasPacker.Sprite;
import java.util.List;
import org.junit.jupiter.api.Test;

class AtlasPackerTest {

    private static List<Sprite> sampleSprites() {
        return List.of(
            new Sprite("ball.png", 64, 64),
            new Sprite("icon_pass.png", 48, 48),
            new Sprite("icon_shoot.png", 48, 48),
            new Sprite("wide_strip.png", 300, 32),
            new Sprite("tall_thing.png", 24, 128));
    }

    @Test
    void packsEverySpriteInsideTheAtlas() {
        final Layout layout = AtlasPacker.pack(sampleSprites(), 256);

        assertEquals(5, layout.sprites().size());
        for (Placed p : layout.sprites()) {
            assertTrue(p.x() >= 0, p.name() + " x");
            assertTrue(p.y() >= 0, p.name() + " y");
            assertTrue(p.x() + p.width() <= layout.width(), p.name() + " right edge");
            assertTrue(p.y() + p.height() <= layout.height(), p.name() + " bottom edge");
        }
    }

    @Test
    void rectanglesNeverOverlap() {
        final Layout layout = AtlasPacker.pack(sampleSprites(), 256);
        final List<Placed> placed = layout.sprites();

        for (int i = 0; i < placed.size(); i++) {
            for (int j = i + 1; j < placed.size(); j++) {
                final Placed a = placed.get(i);
                final Placed b = placed.get(j);
                final boolean disjoint =
                    a.x() + a.width() <= b.x() || b.x() + b.width() <= a.x()
                        || a.y() + a.height() <= b.y() || b.y() + b.height() <= a.y();
                assertFalse(!disjoint, a.name() + " overlaps " + b.name());
            }
        }
    }

    @Test
    void isDeterministicForTheSameInput() {
        final Layout first = AtlasPacker.pack(sampleSprites(), 256);
        final Layout second = AtlasPacker.pack(sampleSprites(), 256);
        assertEquals(first.width(), second.width());
        assertEquals(first.height(), second.height());
        assertEquals(first.sprites(), second.sprites());
    }

    @Test
    void rejectsASpriteWiderThanTheAtlas() {
        assertThrows(IllegalArgumentException.class,
            () -> AtlasPacker.pack(List.of(new Sprite("huge.png", 4096, 4)), 1024));
    }

    @Test
    void rejectsAnEmptyInput() {
        assertThrows(IllegalArgumentException.class,
            () -> AtlasPacker.pack(List.of(), 1024));
    }

    @Test
    void jsonEscapesQuotesAndControlCharacters() {
        final Layout layout = AtlasPacker.pack(List.of(new Sprite("we\"ird\n.png", 8, 8)), 64);
        final String json = AtlasPacker.toJson("atlas.png", layout);
        assertTrue(json.contains("we\\\"ird\\n.png"), json);
        assertTrue(json.contains("\"image\": \"atlas.png\""), json);
        assertTrue(json.contains("\"w\": 8"), json);
    }

    @Test
    void shelfWrapsToANewRowWhenTheRowIsFull() {
        // three 100px sprites into a 250px atlas: two fit, the third wraps
        final Layout layout = AtlasPacker.pack(
            List.of(new Sprite("a.png", 100, 10), new Sprite("b.png", 100, 10),
                new Sprite("c.png", 100, 10)),
            250);
        // two 100px sprites fill 200px of the first shelf, the third wraps
        assertEquals(200, layout.width());
        assertEquals(20, layout.height());
    }
}
