#!/usr/bin/env bash
# Build the ALGER HOMTI Linux host player (software GLES3 through ANGLE/SwiftShader).
# Everything is fetched into AlgiersNative/build/host (git-ignored) except the player
# source (simulator/) and the texture pack (simulator/assets, git-ignored).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GAME="$ROOT/AlgiersNative"
HOST="$GAME/build/host"
PY="$GAME/.venv/bin/python"

mkdir -p "$HOST/bin" "$HOST/lib" "$HOST/include"

# --- 1. Python toolchain: cmake/ninja/JDK17/ffmpeg/Pillow/zstandard -------------
if [ ! -x "$PY" ]; then
  python3 -m venv "$GAME/.venv"
fi
"$GAME/.venv/bin/pip" install -q --disable-pip-version-check --only-binary=:all: \
  'cmake==3.22.1' 'ninja>=1.11,<2' 'jdk4py==17.0.9.2' 'pillow>=11' 'numpy>=2' \
  'imageio-ffmpeg>=0.6' 'zstandard>=0.23' 'aapt2' 'adbutils' 'certifi'

# --- 2. Khronos GLES3/EGL headers (pinned commits) -----------------------------
if [ ! -f "$HOST/include/GLES3/gl3.h" ]; then
  ( cd "$HOST/include" && "$PY" - <<'PY'
from pathlib import Path
import base64, json, urllib.request, concurrent.futures as cf
repos = {
    "OpenGL-Registry": ("6af574a14089ccfee87efe230ebcdd8742859813", ["GLES3/gl3.h", "GLES3/gl3platform.h"]),
    "EGL-Registry": ("aa39a34729e6d20b0b982e279c351976a5c91075", ["EGL/egl.h", "EGL/eglplatform.h", "EGL/eglext.h", "KHR/khrplatform.h"]),
}
def get(args):
    repo, ref, path = args
    with urllib.request.urlopen(f"https://api.github.com/repos/KhronosGroup/{repo}/contents/api/{path}?ref={ref}", timeout=20) as f:
        data = base64.b64decode(json.load(f)["content"])
    dst = Path(path); dst.parent.mkdir(exist_ok=True); dst.write_bytes(data)
with cf.ThreadPoolExecutor(max_workers=3) as ex:
    list(ex.map(get, [(k, r, p) for k, (r, files) in repos.items() for p in files]))
PY
  )
fi

# --- 3. glslangValidator (shader gate) -----------------------------------------
if [ ! -x "$HOST/bin/glslangValidator" ]; then
  ( cd "$HOST" && npm install -q --ignore-scripts --no-audit --no-fund --no-save --no-package-lock \
      glslang-validator-prebuilt-predownloaded@0.0.2 >/dev/null
    install -m755 node_modules/glslang-validator-prebuilt-predownloaded/bin/glslangValidator.linux bin/glslangValidator )
fi

# --- 4. ANGLE + SwiftShader (software EGL/GLES3, no GPU needed) ----------------
if [ ! -f "$HOST/lib/libEGL.so" ]; then
  ( cd "$HOST" && npm install -q --ignore-scripts --no-audit --no-fund --no-save --no-package-lock \
      @sparticuz/chromium@131.0.1 >/dev/null
    "$PY" - <<'PY'
import zlib, tarfile, io, pathlib
src = pathlib.Path("node_modules/@sparticuz/chromium/bin/swiftshader.tar.br").read_bytes()
tarfile.open(fileobj=io.BytesIO(zlib.brotli.decompress(src))).extractall("lib")
PY
  )
fi

# --- 5. Shared C++20 core, engine + player -------------------------------------
make -C "$GAME" -j2 core >/dev/null
CXXFLAGS="-std=c++20 -O2 -Wall -Wextra -I$HOST/include -I$GAME/Android/app/src/main/cpp -I$GAME/Source/ElBahdjaCore/Public -I$GAME/Tools/AssetForge"
for src in NativeEngine NativeShield; do
  g++ $CXXFLAGS -c "$GAME/Android/app/src/main/cpp/$src.cpp" -o "$HOST/$src.o"
done
g++ $CXXFLAGS "$ROOT/simulator/host_player.cpp" "$HOST/NativeEngine.o" "$HOST/NativeShield.o" \
  "$GAME/build/libElBahdjaCore.a" -L"$HOST/lib" -lEGL -lGLESv2 -lpthread \
  -Wl,-rpath,'$ORIGIN/lib' -o "$HOST/algiers_host"

# --- 6. Texture pack (RGBA blobs, re-encoded from the tracked Content/Textures) --
if [ ! -f "$ROOT/simulator/assets/tex_low.bin" ]; then
  "$PY" "$ROOT/simulator/prepare_textures.py"
fi

echo "[build] OK -> $HOST/algiers_host  (run: simulator/run_local.sh)"
