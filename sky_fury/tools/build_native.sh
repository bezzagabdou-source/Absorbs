#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEPS="${SKY_FURY_DEPS:-$ROOT/.deps}"
GODOT_CPP_PATH="${GODOT_CPP_PATH:-$DEPS/godot-cpp}"
CMAKE_BIN="${CMAKE_BIN:-cmake}"
mkdir -p "$DEPS"
GODOT_CPP_REF="${GODOT_CPP_REF:-7d69bf214ce5f4bd2a75ce9047f606bdd536e679}"
if [[ ! -d "$GODOT_CPP_PATH/.git" ]]; then
  git clone https://github.com/godotengine/godot-cpp.git "$GODOT_CPP_PATH"
fi
if [[ -n "$GODOT_CPP_REF" ]] && [[ "$(git -C "$GODOT_CPP_PATH" rev-parse HEAD)" != "$GODOT_CPP_REF" ]]; then
  git -C "$GODOT_CPP_PATH" fetch --depth 1 origin "$GODOT_CPP_REF"
  git -C "$GODOT_CPP_PATH" checkout --detach FETCH_HEAD
fi
if [[ "${SKIP_HOST_NATIVE:-0}" != "1" ]]; then
  mkdir -p "$ROOT/src/bin/linux"
  for target in editor template_debug; do
    "$CMAKE_BIN" -S "$ROOT/src" -B "$DEPS/native-linux-$target" \
      -DGODOT_CPP_PATH="$GODOT_CPP_PATH" -DGODOTCPP_API_VERSION=4.8 \
      -DGODOTCPP_TARGET="$target" -DCMAKE_BUILD_TYPE=Debug
    "$CMAKE_BIN" --build "$DEPS/native-linux-$target" -j "${BUILD_JOBS:-2}"
    cp "$DEPS/native-linux-$target/libsky_fury_core.so" \
      "$ROOT/src/bin/linux/libsky_fury_core.linux.$target.x86_64.so"
  done
fi

if [[ "${BUILD_ANDROID_NATIVE:-0}" == "1" ]]; then
  : "${ANDROID_NDK:?Set ANDROID_NDK for Android native build}"
  for abi in arm64-v8a x86_64; do
    case "$abi" in arm64-v8a) arch=arm64;; x86_64) arch=x86_64;; esac
    out="$ROOT/src/bin/android/$arch"
    mkdir -p "$out"
    "$CMAKE_BIN" -S "$ROOT/src" -B "$DEPS/native-android-$arch" \
      -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
      -DANDROID_ABI="$abi" -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_shared \
      -DGODOT_CPP_PATH="$GODOT_CPP_PATH" -DGODOTCPP_API_VERSION=4.8 \
      -DGODOTCPP_TARGET=template_release -DCMAKE_BUILD_TYPE=Release
    "$CMAKE_BIN" --build "$DEPS/native-android-$arch" -j "${BUILD_JOBS:-2}"
    cp "$DEPS/native-android-$arch/libsky_fury_core.so" "$out/libsky_fury_core.so"
  done
fi
