#!/usr/bin/env python3
"""ALGER HOMTI Phase 2 — APK texture budget optimizer.

Applies to a staged assets tree (run BEFORE asset_integrity record/checksum):

  * any image whose max dimension > 1024 is downscaled (Lanczos) to 1024
  * opaque PNGs are re-encoded as progressive JPEG (quality 82) — the Android
    loader tries `<base>.png` first then falls back to `<base>.jpg`
    (AlgiersGLSurfaceView.decodeAssetBitmap), so filenames stay resolvable.
  * PNGs that actually use alpha stay PNG (optimize=True), just downscaled.
  * existing JPEGs are re-encoded at quality 85 when they were resized, and
    light-recompressed (q88) when already <= 1024 to strip metadata.

Never upscales, never renames except the safe png->jpg swap above, never
touches files it cannot parse (they are reported and left alone so the
integrity gate still sees them).

Usage:  optimize_textures.py <assets_textures_dir> [more_dirs...]
Exit:   0 always (report on stdout); failures are non-fatal by design.
"""
from __future__ import annotations

import os
import sys

from PIL import Image

MAX_DIM = 1024
JPEG_Q_OUT = 82   # png -> jpg
JPEG_Q_KEEP = 85  # already-jpg that were resized
JPEG_Q_REPACK = 88  # already-jpg, no resize, strip metadata


def _has_real_alpha(im: Image.Image) -> bool:
    if im.mode in ("RGBA", "LA"):
        return im.getchannel("A").getextrema()[0] < 255
    if im.mode == "P" and "transparency" in im.info:
        rgba = im.convert("RGBA")
        return rgba.getchannel("A").getextrema()[0] < 255
    return False


def optimize_file(path: str) -> tuple[str, int, int]:
    """Returns (action, bytes_before, bytes_after)."""
    before = os.path.getsize(path)
    try:
        im = Image.open(path)
        im.load()
    except Exception as exc:  # noqa: BLE001 — report & keep original
        return f"skip({exc.__class__.__name__})", before, before

    w, h = im.size
    resized = False
    if max(w, h) > MAX_DIM:
        scale = MAX_DIM / float(max(w, h))
        im = im.resize((max(1, int(w * scale)), max(1, int(h * scale))), Image.LANCZOS)
        resized = True

    ext = os.path.splitext(path)[1].lower()
    try:
        if ext == ".png":
            if _has_real_alpha(im):
                if im.mode not in ("RGBA", "LA", "P"):
                    im = im.convert("RGBA")
                im.save(path, "PNG", optimize=True)
                return ("png-alpha" + ("+down" if resized else ""), before, os.path.getsize(path))
            rgb = im.convert("RGB")
            jpg = os.path.splitext(path)[0] + ".jpg"
            rgb.save(jpg, "JPEG", quality=JPEG_Q_OUT, optimize=True, progressive=True)
            os.remove(path)
            return ("png->jpg" + ("+down" if resized else ""), before, os.path.getsize(jpg))
        if ext in (".jpg", ".jpeg"):
            if im.mode not in ("RGB", "L"):
                im = im.convert("RGB")
            if not resized and before <= 400 * 1024:
                # Already small & <=1024: repacking would only chain-loss quality
                # across cached builds for no size win.
                return ("keep-small", before, before)
            q = JPEG_Q_KEEP if resized else JPEG_Q_REPACK
            im.save(path, "JPEG", quality=q, optimize=True, progressive=True)
            return ("jpg" + ("+down" if resized else ""), before, os.path.getsize(path))
    except Exception as exc:  # noqa: BLE001
        return f"keep({exc.__class__.__name__})", before, before
    return "keep", before, before


def main(argv: list[str]) -> int:
    if len(argv) < 2:
        print(__doc__)
        return 2
    total_before = total_after = 0
    changed = 0
    for root in argv[1:]:
        if not os.path.isdir(root):
            print(f"[TEXOPT] not a dir, skipping: {root}")
            continue
        for dirpath, _dirs, files in os.walk(root):
            for fn in sorted(files):
                if not fn.lower().endswith((".png", ".jpg", ".jpeg")):
                    continue
                p = os.path.join(dirpath, fn)
                action, b, a = optimize_file(p)
                total_before += b
                total_after += a
                if action != "keep" or b != a:
                    changed += 1
                    print(f"[TEXOPT] {action:16s} {os.path.relpath(p, root):60s} {b//1024}KB -> {a//1024}KB")
    saved = total_before - total_after
    print(
        f"[TEXOPT] DONE files_touched={changed} total={total_before//1048576}MB "
        f"-> {total_after//1048576}MB (saved {saved//1048576}MB, "
        f"{(100.0 * saved / total_before) if total_before else 0:.1f}%)"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
