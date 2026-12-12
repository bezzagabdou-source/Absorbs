#!/usr/bin/env python3
"""Build the host texture pack that mirrors the 57 texture slots the Android
`GlbStreamLoader`/`AlgiersGLSurfaceView` upload to the native engine.

Stage 1 runs the project's own pipeline (Tools/fetch_ultra_assets.py generation
half — no network needed) to derive the staged 2K JPGs/PNGs that the APK ships
(T_Algiers_PlazaGranite_D, T_Lama_Lacoste_Back, crops, splash, icons...).
Stage 2 pulls the slot names straight from the Android source, so any texture
slot added later is picked up automatically.
Stage 3 writes `simulator/assets/tex.bin` (max 768 px) and `tex_low.bin`
(max 256 px, small enough for the workspace snapshot) as a flat RGBA stream:
per slot  int32 width, int32 height, width*height*4 bytes RGBA.
"""
from __future__ import annotations

import re
import struct
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "AlgiersNative"
ASSETS = ROOT / "simulator" / "assets"


def staged_pipeline_textures() -> Path:
    sys.path.insert(0, str(GAME / "Tools"))
    import fetch_ultra_assets as upstream  # noqa: E402

    upstream.ANDROID_RES_DIR = GAME / "build" / "host" / "mock-res"
    upstream.ANDROID_RES_DIR.mkdir(parents=True, exist_ok=True)
    out = GAME / "build" / "host" / "textures"
    out.mkdir(parents=True, exist_ok=True)
    upstream.process_and_generate_2k_textures(out)
    return out


def slot_names() -> list[str]:
    view = (GAME / "Android/app/src/main/java/dz/elbahdja/algiers/AlgiersGLSurfaceView.java").read_text(encoding="utf-8")
    names = re.findall(r'"textures/(T_[^"]+)"', view)
    if not names:
        raise SystemExit("no texture slots found in AlgiersGLSurfaceView.java")
    return names


def resolve(name: str, staged: Path) -> Path | None:
    for folder in (staged, GAME / "Content" / "Textures"):
        # .webp is what the handover archive ships (LOSSLESS, identical pixels)
        for ext in (".jpg", ".png", ".webp"):
            candidate = folder / (name + ext)
            if candidate.is_file():
                return candidate
    return None


def encode(names: list[str], staged: Path, limit: int, out: Path) -> None:
    written = 0
    with out.open("wb") as fh:
        for name in names:
            path = resolve(name, staged)
            if path is None:
                print(f"  [warn] missing texture {name}")
                fh.write(struct.pack("ii", 0, 0))
                continue
            img = Image.open(path)
            img.thumbnail((limit, limit), Image.LANCZOS)
            fh.write(struct.pack("ii", img.width, img.height))
            fh.write(img.convert("RGBA").tobytes())
            written += 1
    print(f"[textures] {written}/{len(names)} slots -> {out.relative_to(ROOT)} ({out.stat().st_size / 1e6:.1f} MB, max {limit}px)")


def main() -> int:
    ASSETS.mkdir(parents=True, exist_ok=True)
    staged = staged_pipeline_textures()
    names = slot_names()
    encode(names, staged, 768, ASSETS / "tex.bin")
    encode(names, staged, 256, ASSETS / "tex_low.bin")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
