package com.homti.tools.atlas;

import java.awt.image.BufferedImage;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.List;
import javax.imageio.ImageIO;

/**
 * Shelf-packs a directory of PNG sprites into one atlas PNG plus a JSON
 * index.
 *
 * <p>Deliberately dependency-free (java.awt + javax.imageio only) and fully
 * deterministic: sprites are sorted by name, then by height, so the same
 * input always produces byte-identical output. That matters because the
 * atlas is a build artifact checked into the pipeline, not a runtime
 * download.
 *
 * <pre>
 *   gradle atlasPacker --args="assets/sprites out/atlas.png out/atlas.json 1024"
 * </pre>
 */
public final class AtlasPacker {

    /** An input sprite before packing. */
    public record Sprite(String name, int width, int height) {}

    /** A sprite after packing: its rectangle in atlas space. */
    public record Placed(String name, int x, int y, int width, int height) {}

    /** The whole packing result. */
    public record Layout(int width, int height, List<Placed> sprites) {}

    private AtlasPacker() {}

    // ------------------------------------------------------------------
    // packing
    // ------------------------------------------------------------------

    /**
     * Shelf packing: fill a row left to right, wrap to a new shelf when the
     * sprite does not fit. O(n log n) for the sort, O(n) for the placement.
     *
     * @param maxWidth maximum atlas width; every sprite must fit inside it
     * @throws IllegalArgumentException if a sprite is wider than maxWidth
     *         or the list is empty
     */
    public static Layout pack(List<Sprite> sprites, int maxWidth) {
        if (sprites == null || sprites.isEmpty()) {
            throw new IllegalArgumentException("no sprites to pack");
        }
        if (maxWidth <= 0) {
            throw new IllegalArgumentException("maxWidth must be positive");
        }
        for (Sprite s : sprites) {
            if (s.width() <= 0 || s.height() <= 0) {
                throw new IllegalArgumentException("sprite '" + s.name() + "' has no pixels");
            }
            if (s.width() > maxWidth) {
                throw new IllegalArgumentException(
                    "sprite '" + s.name() + "' (" + s.width() + "px) is wider than the atlas ("
                        + maxWidth + "px)");
            }
        }

        final List<Sprite> ordered = new ArrayList<>(sprites);
        ordered.sort(Comparator.comparingInt(Sprite::height)
            .reversed()
            .thenComparing(Sprite::name));

        final List<Placed> placed = new ArrayList<>(ordered.size());
        int shelfY = 0;
        int shelfHeight = 0;
        int cursorX = 0;
        int atlasWidth = 0;

        for (Sprite s : ordered) {
            if (cursorX + s.width() > maxWidth) {
                // new shelf
                shelfY += shelfHeight;
                shelfHeight = 0;
                cursorX = 0;
            }
            placed.add(new Placed(s.name(), cursorX, shelfY, s.width(), s.height()));
            cursorX += s.width();
            shelfHeight = Math.max(shelfHeight, s.height());
            atlasWidth = Math.max(atlasWidth, cursorX);
        }

        return new Layout(Math.max(atlasWidth, 1), Math.max(shelfY + shelfHeight, 1), placed);
    }

    // ------------------------------------------------------------------
    // I/O
    // ------------------------------------------------------------------

    /** Reads every {@code *.png} in {@code inputDir}, sorted by name. */
    public static List<Sprite> loadSprites(Path inputDir) throws IOException {
        if (!Files.isDirectory(inputDir)) {
            throw new IOException("not a directory: " + inputDir);
        }
        final List<Path> files = new ArrayList<>();
        try (var stream = Files.list(inputDir)) {
            stream.filter(p -> p.getFileName().toString().toLowerCase().endsWith(".png"))
                .sorted()
                .forEach(files::add);
        }
        if (files.isEmpty()) {
            throw new IOException("no .png files in " + inputDir);
        }

        final List<Sprite> sprites = new ArrayList<>(files.size());
        for (Path f : files) {
            final BufferedImage img = ImageIO.read(f.toFile());
            if (img == null) {
                throw new IOException("unreadable png: " + f);
            }
            final String name = f.getFileName().toString();
            sprites.add(new Sprite(name, img.getWidth(), img.getHeight()));
        }
        return sprites;
    }

    /** Draws the packed sprites into a new RGBA atlas image. */
    public static BufferedImage render(Path inputDir, Layout layout) throws IOException {
        final BufferedImage atlas =
            new BufferedImage(layout.width(), layout.height(), BufferedImage.TYPE_INT_ARGB);
        // transparent background is the default; paint each sprite in place
        for (Placed p : layout.sprites()) {
            final BufferedImage src = ImageIO.read(inputDir.resolve(p.name()).toFile());
            if (src == null) {
                throw new IOException("unreadable png: " + p.name());
            }
            atlas.createGraphics().drawImage(src, p.x(), p.y(), null);
        }
        return atlas;
    }

    /** Serialises the layout as the engine's atlas JSON. */
    public static String toJson(String imageName, Layout layout) {
        final StringBuilder sb = new StringBuilder(256);
        sb.append("{\n");
        sb.append("  \"image\": \"").append(escape(imageName)).append("\",\n");
        sb.append("  \"width\": ").append(layout.width()).append(",\n");
        sb.append("  \"height\": ").append(layout.height()).append(",\n");
        sb.append("  \"sprites\": [\n");
        for (int i = 0; i < layout.sprites().size(); i++) {
            final Placed p = layout.sprites().get(i);
            sb.append("    {\"name\": \"").append(escape(p.name()))
                .append("\", \"x\": ").append(p.x())
                .append(", \"y\": ").append(p.y())
                .append(", \"w\": ").append(p.width())
                .append(", \"h\": ").append(p.height())
                .append("}");
            sb.append(i + 1 < layout.sprites().size() ? ",\n" : "\n");
        }
        sb.append("  ]\n}\n");
        return sb.toString();
    }

    static String escape(String s) {
        final StringBuilder sb = new StringBuilder(s.length() + 8);
        for (int i = 0; i < s.length(); i++) {
            final char c = s.charAt(i);
            switch (c) {
                case '"' -> sb.append("\\\"");
                case '\\' -> sb.append("\\\\");
                case '\n' -> sb.append("\\n");
                case '\r' -> sb.append("\\r");
                case '\t' -> sb.append("\\t");
                default -> {
                    if (c < 0x20) {
                        sb.append(String.format("\\u%04x", (int) c));
                    } else {
                        sb.append(c);
                    }
                }
            }
        }
        return sb.toString();
    }

    // ------------------------------------------------------------------
    // CLI
    // ------------------------------------------------------------------

    public static void main(String[] args) throws Exception {
        if (args.length < 3) {
            System.err.println(
                "usage: AtlasPacker <inputDir> <outAtlasPng> <outJson> [maxWidth=1024]");
            System.exit(2);
        }
        final Path inputDir = Path.of(args[0]);
        final Path outPng = Path.of(args[1]);
        final Path outJson = Path.of(args[2]);
        final int maxWidth = args.length > 3 ? Integer.parseInt(args[3]) : 1024;

        final List<Sprite> sprites = loadSprites(inputDir);
        final Layout layout = pack(sprites, maxWidth);

        if (outPng.getParent() != null) {
            Files.createDirectories(outPng.getParent());
        }
        if (outJson.getParent() != null) {
            Files.createDirectories(outJson.getParent());
        }
        ImageIO.write(render(inputDir, layout), "png", outPng.toFile());
        Files.writeString(outJson, toJson(outPng.getFileName().toString(), layout));

        System.out.printf("atlas: %d sprites -> %dx%d -> %s%n",
            layout.sprites().size(), layout.width(), layout.height(), outPng);
    }
}
