#!/usr/bin/env python3
"""Embed the vendored .glb props as base64 C++ so every platform can load
them without a filesystem (the Android APK has no mounted asset root).

    python3 scripts/embed_models.py

Reads assets/models/<name>.glb and rewrites src/render/models_data.{hpp,cpp}.
Regenerate after replacing a model file; never edit the output by hand.

The payload is split into array elements of at most 64 kB: the C++ standard
only guarantees support for 65,536-character string literals, clang warns
(-Woverlength-strings) and MSVC refuses longer ones outright.
"""

from __future__ import annotations

import base64
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
MODELS = ROOT / "assets" / "models"
OUT_HPP = ROOT / "src" / "render" / "models_data.hpp"
OUT_CPP = ROOT / "src" / "render" / "models_data.cpp"

# (file stem, C++ symbol base) — keep in sync with the callers in game.cpp.
MODELS_EMBEDDED = (("sedan", "Sedan"), ("suv", "Suv"))

LINE = 96          # source line width inside one element
ELEMENT = 64_000   # characters per array element (limit is 65,536)


def elements(payload: str, width: int = ELEMENT):
    for i in range(0, len(payload), width):
        yield payload[i : i + width]


def emit_element(text: str, indent: str = "    ") -> list[str]:
    lines = []
    for i in range(0, len(text), LINE):
        lines.append(f'{indent}"{text[i : i + LINE]}"')
    lines[-1] += ","
    return lines


def main() -> int:
    entries = []
    for stem, base in MODELS_EMBEDDED:
        src = MODELS / f"{stem}.glb"
        if not src.is_file():
            print(f"missing {src}", file=sys.stderr)
            return 1
        payload = base64.b64encode(src.read_bytes()).decode("ascii")
        entries.append((stem, base, payload, src.stat().st_size))

    hpp = [
        "// GENERATED FILE — do not edit.",
        "// Produced by scripts/embed_models.py from assets/models/*.glb.",
        "// The bytes are Kenney's CC0 car meshes; see docs/ASSETS.md.",
        "#pragma once",
        "",
        "#include <string>",
        "",
        "namespace homti::render {",
        "",
    ]
    for _, base, _, size in entries:
        hpp += [
            f"/// Base64 of the vendored {base.lower()} mesh ({size} bytes of glTF",
            "/// binary). Joined on first use so every literal stays under the",
            "/// 65,536-character limit standard-conforming compilers guarantee.",
            f"const std::string& {base[0].lower() + base[1:]}GlbBase64();",
            "",
        ]
    hpp += ["} // namespace homti::render", ""]

    cpp = [
        "// GENERATED FILE — do not edit.",
        "// Produced by scripts/embed_models.py from assets/models/*.glb.",
        "// The bytes are Kenney's CC0 car meshes; see docs/ASSETS.md.",
        '#include "render/models_data.hpp"',
        "",
        "#include <cstddef>",
        "",
        "// clang-format off",
        "namespace homti::render {",
        "namespace {",
        "",
    ]
    for _, base, payload, size in entries:
        parts = list(elements(payload))
        cpp.append(f"// {base}: {size} bytes of glTF binary, base64 encoded "
                   f"in {len(parts)} element(s).")
        cpp.append(f"const char* const k{base}Parts[] = {{")
        for chunk in parts:
            cpp += emit_element(chunk)
        cpp.append("};")
        cpp.append("")

    cpp += [
        "std::string join(const char* const* parts, std::size_t count) {",
        "    std::string out;",
        "    for (std::size_t i = 0; i < count; ++i)",
        "        out += parts[i];",
        "    return out;",
        "}",
        "",
        "} // namespace",
        "",
    ]
    for _, base, _, _ in entries:
        cpp += [
            f"const std::string& {base[0].lower() + base[1:]}GlbBase64() {{",
            f"    static const std::string joined =",
            f"        join(k{base}Parts, sizeof(k{base}Parts) / sizeof(k{base}Parts[0]));",
            "    return joined;",
            "}",
            "",
        ]
    cpp += ["} // namespace homti::render", "// clang-format on", ""]

    OUT_HPP.write_text("\n".join(hpp) + "\n", encoding="utf-8")
    OUT_CPP.write_text("\n".join(cpp) + "\n", encoding="utf-8")
    for stem, base, payload, size in entries:
        n = len(list(elements(payload)))
        print(f"{stem}.glb -> {base}GlbBase64 ({size} bytes, {n} element(s))")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
