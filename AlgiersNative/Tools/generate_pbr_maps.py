#!/usr/bin/env python3
"""
Zero-dependency PNG encoder + Official 2023 Algerian Wilaya 16 License Plate generator
+ Seamless Asphalt/Stucco PBR height/normal maps + PPM-to-PNG converter for C++20 renders.
"""
import math
import os
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TEX_DIR = ROOT / "Content" / "Textures"
RENDER_DIR = ROOT / "Content" / "Renders"


def write_png_rgb(path: Path, width: int, height: int, rgb_bytes: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack("!I", len(data)) + tag + data + struct.pack("!I", crc)

    raw = bytearray()
    stride = width * 3
    for y in range(height):
        raw.append(0)  # filter type None
        raw.extend(rgb_bytes[y * stride : (y + 1) * stride])

    ihdr = struct.pack("!IIBBBBB", width, height, 8, 2, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", ihdr)
    png += chunk(b"IDAT", zlib.compress(bytes(raw), level=6))
    png += chunk(b"IEND", b"")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def convert_ppm_renders_to_png() -> None:
    if not RENDER_DIR.exists():
        return
    for ppm in sorted(RENDER_DIR.glob("*.ppm")):
        data = ppm.read_bytes()
        assert data[:2] == b"P6", f"Unsupported PPM: {ppm}"
        idx = 2
        tokens = []
        while len(tokens) < 3:
            while data[idx : idx + 1] in b" \t\r\n":
                idx += 1
            if data[idx : idx + 1] == b"#":
                while data[idx : idx + 1] != b"\n":
                    idx += 1
                continue
            start = idx
            while data[idx : idx + 1] not in b" \t\r\n":
                idx += 1
            tokens.append(int(data[start:idx]))
        idx += 1  # single whitespace after maxval
        w, h, _ = tokens
        png_path = ppm.with_suffix(".png")
        write_png_rgb(png_path, w, h, data[idx : idx + w * h * 3])
        ppm.unlink()
        print(f"[PNG] Converted {png_path.name} ({w}x{h}, {png_path.stat().st_size // 1024} KB)")


# Crisp 5x7 bitmap glyphs for official Algerian numeric license plates (0-9, D, Z, space)
GLYPHS = {
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    "2": ["01110", "10001", "00001", "00110", "01000", "10000", "11111"],
    "3": ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    "4": ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    "5": ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
    "6": ["01110", "10000", "11110", "10001", "10001", "10001", "01110"],
    "7": ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
    "8": ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
    "9": ["01110", "10001", "10001", "01111", "00001", "00010", "01100"],
    "D": ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    "Z": ["11111", "00001", "00010", "00100", "01000", "10000", "11111"],
    " ": ["000", "000", "000", "000", "000", "000", "000"],
}


def generate_algerian_plate(path: Path, text_lines: list[str], bg_rgb: tuple[int, int, int], w: int, h: int) -> None:
    buf = bytearray(w * h * 3)
    for y in range(h):
        for x in range(w):
            # Subtle brushed aluminum metallic sheen & embossed black border
            border = x < 8 or x >= w - 8 or y < 8 or y >= h - 8
            if border:
                r, g, b = (22, 24, 28)
            elif x < int(w * 0.095):
                # Optional Algerian emerald/blue left DZ band
                r, g, b = (0, 114, 58)
            else:
                sheen = int(6 * math.sin(y * 0.08))
                r = max(0, min(255, bg_rgb[0] + sheen))
                g = max(0, min(255, bg_rgb[1] + sheen))
                b = max(0, min(255, bg_rgb[2] + sheen))
            idx = (y * w + x) * 3
            buf[idx], buf[idx + 1], buf[idx + 2] = r, g, b

    def draw_text(txt: str, cx: int, cy: int, sx: int, sy: int, fg: tuple[int, int, int]) -> None:
        total_w = sum((len(GLYPHS[c][0]) + 1) * sx for c in txt) - sx
        px = cx - total_w // 2
        py = cy - (7 * sy) // 2
        for ch in txt:
            g = GLYPHS[ch]
            for gy, row in enumerate(g):
                for gx, bit in enumerate(row):
                    if bit == "1":
                        for dy in range(sy):
                            for dx in range(sx):
                                xx, yy = px + gx * sx + dx, py + gy * sy + dy
                                if 0 <= xx < w and 0 <= yy < h:
                                    i = (yy * w + xx) * 3
                                    buf[i], buf[i + 1], buf[i + 2] = fg
            px += (len(g[0]) + 1) * sx

    dz_scale = max(2, min(w // 210, h // 48))
    draw_text("DZ", int(w * 0.048), h // 2, dz_scale, int(dz_scale * 1.4), (250, 252, 252))
    area_cx = int(w * 0.545)
    if len(text_lines) == 1:
        draw_text(text_lines[0], area_cx, h // 2, max(4, w // 86), max(8, h // 11), (16, 18, 22))
    else:
        draw_text(text_lines[0], area_cx, int(h * 0.30), max(5, w // 52), max(6, h // 22), (16, 18, 22))
        draw_text(text_lines[1], area_cx, int(h * 0.72), max(5, w // 56), max(6, h // 22), (16, 18, 22))

    write_png_rgb(path, w, h, bytes(buf))
    print(f"[TEX] Generated {path.name} ({w}x{h})")


def generate_seamless_pbr_asphalt(size: int = 512) -> None:
    albedo = bytearray(size * size * 3)
    normal = bytearray(size * size * 3)
    orm = bytearray(size * size * 3)  # R=AO, G=Roughness, B=Metallic

    heights = [0.0] * (size * size)
    for y in range(size):
        for x in range(size):
            # Deterministic tileable multi-frequency aggregate hash
            h = 0.0
            for freq, amp in ((8, 0.25), (16, 0.22), (32, 0.22), (64, 0.18), (128, 0.13)):
                ix = (x * freq // size) % freq
                iy = (y * freq // size) % freq
                hv = ((ix * 374761393 + iy * 668265263) ^ 0x5BF03635) & 0xFFFFFFFF
                hv = ((hv ^ (hv >> 13)) * 1274126177) & 0xFFFFFFFF
                h += ((hv & 0xFFFF) / 65535.0) * amp
            # Subtle tire wear track along center lane
            wear = 0.5 + 0.5 * math.cos((x / size) * 2.0 * math.pi)
            heights[y * size + x] = h
            base = int(42 + h * 34 - wear * 7)
            idx = (y * size + x) * 3
            albedo[idx] = max(20, min(255, base))
            albedo[idx + 1] = max(22, min(255, base + 2))
            albedo[idx + 2] = max(26, min(255, base + 6))

            ao = int(185 + h * 65)
            rough = int(172 + (1.0 - wear * 0.25) * 45 + (1.0 - h) * 30)
            orm[idx] = max(0, min(255, ao))
            orm[idx + 1] = max(0, min(255, rough))
            orm[idx + 2] = 0

    strength = 4.2
    for y in range(size):
        ym = (y - 1) % size
        yp = (y + 1) % size
        for x in range(size):
            xm = (x - 1) % size
            xp = (x + 1) % size
            dx = (heights[y * size + xp] - heights[y * size + xm]) * strength
            dy = (heights[yp * size + x] - heights[ym * size + x]) * strength
            nx, ny, nz = -dx, -dy, 1.0
            inv = 1.0 / math.sqrt(nx * nx + ny * ny + nz * nz)
            idx = (y * size + x) * 3
            normal[idx] = int((nx * inv * 0.5 + 0.5) * 255)
            normal[idx + 1] = int((ny * inv * 0.5 + 0.5) * 255)
            normal[idx + 2] = int((nz * inv * 0.5 + 0.5) * 255)

    write_png_rgb(TEX_DIR / "T_Algiers_Asphalt_D.png", size, size, bytes(albedo))
    write_png_rgb(TEX_DIR / "T_Algiers_Asphalt_N.png", size, size, bytes(normal))
    write_png_rgb(TEX_DIR / "T_Algiers_Asphalt_ORM.png", size, size, bytes(orm))
    print(f"[TEX] Generated seamless PBR asphalt set (D/N/ORM {size}x{size})")


def main() -> None:
    TEX_DIR.mkdir(parents=True, exist_ok=True)
    # Official 2023 Algerian Wilaya 16 license plate textures (520x110 ratio & 275x200 moto ratio)
    generate_algerian_plate(TEX_DIR / "T_Plate_DZ16_Front_White.png", ["04218 125 16"], (246, 248, 250), 1040, 220)
    generate_algerian_plate(TEX_DIR / "T_Plate_DZ16_Rear_Yellow.png", ["04218 125 16"], (250, 206, 22), 1040, 220)
    generate_algerian_plate(TEX_DIR / "T_Plate_TMAX_DZ16_Yellow.png", ["01656", "926 16"], (250, 206, 22), 550, 400)
    generate_seamless_pbr_asphalt(512)
    convert_ppm_renders_to_png()


if __name__ == "__main__":
    main()
