#!/usr/bin/env python3
"""Embed the vendored .glb props as base64 C++ so every platform can load
them without a filesystem (the Android APK has no mounted asset root).

    python3 scripts/embed_models.py

Reads assets/models/<name>.glb and rewrites src/render/models_data.{hpp,cpp}.
Regenerate after replacing a model file; never edit the output by hand.
"""

from __future__ import annotations

import base64
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
MODELS = ROOT / "assets" / "models"
OUT_HPP = ROOT / "src" / "render" / "models_data.hpp"
OUT_CPP = ROOT / "src" / "render" / "models_data.cpp"

# (file stem, C++ symbol) — keep in sync with the callers in game.cpp.
MODELS_EMBEDDED = (("sedan", "kSedanGlbBase64"), ("suv", "kSuvGlbBase64"))

LINE = 96


def chunks(text: str, width: int):
    for i in range(0, len(text), width):
        yield text[i : i + width]


def main() -> int:
    entries = []
    for stem, symbol in MODELS_EMBEDDED:
        src = MODELS / f"{stem}.glb"
        if not src.is_file():
            print(f"missing {src}", file=sys.stderr)
            return 1
        payload = base64.b64encode(src.read_bytes()).decode("ascii")
        entries.append((stem, symbol, payload, src.stat().st_size))

    hpp = [
        "// GENERATED FILE — do not edit.",
        "// Produced by scripts/embed_models.py from assets/models/*.glb.",
        "// The bytes are Kenney's CC0 car meshes; see docs/ASSETS.md.",
        "#pragma once",
        "",
        "namespace homti::render {",
    ]
    for _, symbol, _, _ in entries:
        hpp.append(f"extern const char {symbol}[];")
    hpp += ["} // namespace homti::render", ""]

    cpp = [
        "// GENERATED FILE — do not edit.",
        "// Produced by scripts/embed_models.py from assets/models/*.glb.",
        "// The bytes are Kenney's CC0 car meshes; see docs/ASSETS.md.",
        '#include "render/models_data.hpp"',
        "",
        "// clang-format off",
        "namespace homti::render {",
        "",
    ]
    for _, symbol, payload, size in entries:
        cpp.append(f"// {symbol}: {size} bytes of glTF binary, base64 encoded.")
        cpp.append(f"const char {symbol}[] =")
        for line in chunks(payload, LINE):
            cpp.append(f'    "{line}"')
        cpp.append(";")
        cpp.append("")
    cpp += ["} // namespace homti::render", "// clang-format on", ""]

    OUT_HPP.write_text("\n".join(hpp), encoding="utf-8")
    OUT_CPP.write_text("\n".join(cpp), encoding="utf-8")
    for stem, symbol, payload, size in entries:
        print(f"{stem}.glb -> {symbol} ({size} bytes -> {len(payload)} base64 chars)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
