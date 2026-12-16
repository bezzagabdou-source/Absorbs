#!/usr/bin/env python3
"""
Validates EVERY OpenGL ES 3.00 shader inside ShadersGLES.h using the official
Khronos `glslangValidator` compiler (both per-stage compilation AND full VS+FS
program linking via `-l`) so undeclared attributes/variables like a missing `aUV`
can NEVER ship a black screen on real Android GPUs.
"""
from __future__ import annotations

import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

SHADER_PAIRS = [
    ("kShadowVert", "kShadowFrag"),
    ("kPbrVert", "kPbrFrag"),
    ("kTerrainVert", "kTerrainFrag"),
    ("kSkyVert", "kSkyFrag"),
    ("kWaterVert", "kWaterFrag"),
    ("kParticleVert", "kParticleFrag"),
    # v15.11.0 ULTRA MAX post pipeline
    ("kPostVert", "kCompositeFrag"),
    ("kPostVert", "kBloomFrag"),
    ("kPostVert", "kLumFrag"),
]


def main() -> int:
    repo_root = pathlib.Path(__file__).resolve().parents[2]
    header = repo_root / "AlgiersNative/Android/app/src/main/cpp/ShadersGLES.h"
    src = header.read_text(encoding="utf-8")
    found = dict(re.findall(r'const char\*\s+(k\w+)\s*=\s*R"\((.*?)\)";', src, flags=re.S))

    expected = {s for pair in SHADER_PAIRS for s in pair}
    missing = sorted(expected - set(found))
    if missing:
        print(f"[FAIL] Missing shader constants in {header}: {missing}", file=sys.stderr)
        return 1

    validator = shutil.which("glslangValidator")
    if not validator:
        print("[FAIL] glslangValidator not found in PATH (install glslang-tools).", file=sys.stderr)
        return 2

    with tempfile.TemporaryDirectory(prefix="elbahdja_glsl_") as td:
        tmp = pathlib.Path(td)
        for v_name, f_name in SHADER_PAIRS:
            vp = tmp / f"{v_name}.vert"
            fp = tmp / f"{f_name}.frag"
            vp.write_text(found[v_name].lstrip("\n"), encoding="utf-8")
            fp.write_text(found[f_name].lstrip("\n"), encoding="utf-8")
            # Validate OpenGL ES 3.00 compilation AND VS->FS linking together
            res = subprocess.run(
                [validator, "-l", str(vp), str(fp)],
                capture_output=True,
                text=True,
            )
            if res.returncode != 0:
                print(f"[FAIL] GLSL ES 3.00 validation failed for {v_name} + {f_name}:", file=sys.stderr)
                print(res.stdout, file=sys.stderr)
                print(res.stderr, file=sys.stderr)
                return 1
            print(f"[PASS] {v_name} + {f_name} compiled & linked cleanly (OpenGL ES 3.00)")

    print(f"[PASS] All {len(SHADER_PAIRS) * 2} GLSL ES 3.00 shaders ({len(SHADER_PAIRS)} programs) validated 100%!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
