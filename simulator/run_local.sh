#!/usr/bin/env bash
# Run the ALGER HOMTI host player on a local port (default 8080).
# Usage: simulator/run_local.sh [--port N] [--width W] [--height H]
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HOST="$ROOT/AlgiersNative/build/host"
FFMPEG="$(ls "$ROOT"/AlgiersNative/.venv/lib/python*/site-packages/imageio_ffmpeg/binaries/ffmpeg-linux-x86_64-* 2>/dev/null | head -1 || true)"

[ -x "$HOST/algiers_host" ] || { echo "player missing — run simulator/build.sh first" >&2; exit 1; }
[ -f "$ROOT/simulator/assets/tex_low.bin" ] || { echo "texture pack missing — run: AlgiersNative/.venv/bin/python simulator/prepare_textures.py" >&2; exit 1; }

export VK_ICD_FILENAMES="$HOST/lib/vk_swiftshader_icd.json"
export LD_LIBRARY_PATH="$HOST/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
[ -n "$FFMPEG" ] && export ALGIERS_FFMPEG="$FFMPEG"

exec "$HOST/algiers_host" --port 8080 --width 400 --height 225 "$ROOT/simulator/assets/tex_low.bin" "$@"
