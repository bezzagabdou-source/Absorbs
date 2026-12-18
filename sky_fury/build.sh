#!/usr/bin/env bash
# One-command Sky Fury content/native/Android release build.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"
export PYTHON_BIN="${PYTHON_BIN:-python3}"
DEPS="${SKY_FURY_DEPS:-$ROOT/.deps}"
mkdir -p "$DEPS" build

if [[ "${SKIP_ASSETS:-0}" != "1" ]]; then
  if ! "$PYTHON_BIN" -c 'import PIL, numpy' >/dev/null 2>&1; then
    python3 -m venv "$DEPS/venv"
    "$DEPS/venv/bin/pip" install --disable-pip-version-check -r tools/requirements.txt
    export PYTHON_BIN="$DEPS/venv/bin/python"
  fi
  if [[ "${SKY_FURY_QUICK:-0}" == "1" ]]; then
    "$PYTHON_BIN" tools/generate_assets.py --quick --output assets/generated
  else
    "$PYTHON_BIN" tools/generate_assets.py --output assets/generated
  fi
  if [[ "${SKY_FURY_QUICK:-0}" == "1" ]]; then
    "$PYTHON_BIN" tools/validate_assets.py --assets assets/generated
  else
    "$PYTHON_BIN" tools/validate_assets.py --assets assets/generated --require-full
  fi
fi
cp ../docs/ASSET_LICENSES.csv assets/credits.csv 2>/dev/null || true
cp ../docs/THIRD_PARTY_NOTICES.md assets/THIRD_PARTY_NOTICES.txt 2>/dev/null || true

if [[ "${SKIP_NATIVE:-0}" != "1" ]]; then
  GODOT_CPP_PATH="${GODOT_CPP_PATH:-$DEPS/godot-cpp}" \
    SKY_FURY_DEPS="$DEPS" BUILD_ANDROID_NATIVE="${BUILD_ANDROID_NATIVE:-0}" \
    bash tools/build_native.sh
fi

GODOT_BIN="${GODOT_BIN:-godot}"
if ! command -v "$GODOT_BIN" >/dev/null 2>&1 && [[ ! -x "$GODOT_BIN" ]]; then
  echo "Godot 4.8+ is required. Set GODOT_BIN to the editor binary." >&2
  exit 2
fi
"$GODOT_BIN" --headless --path "$ROOT" --editor --quit

if [[ "${SKIP_ANDROID:-0}" == "1" ]]; then
  echo "Desktop import complete; Android export skipped (SKIP_ANDROID=1)."
  exit 0
fi
: "${ANDROID_HOME:?Set ANDROID_HOME to the Android SDK}"
: "${ANDROID_NDK:?Set ANDROID_NDK to the Android NDK}"

# Build the Kotlin plugin AAR when engine library and Gradle are supplied.
if [[ "${SKIP_ANDROID_PLUGIN:-0}" != "1" ]]; then
  : "${GODOT_ANDROID_LIB:?Set GODOT_ANDROID_LIB to the Godot Android release AAR}"
  if command -v gradle >/dev/null 2>&1; then
    (cd android_plugin && GODOT_ANDROID_LIB="$GODOT_ANDROID_LIB" gradle assembleRelease)
  elif [[ -x android_plugin/gradlew ]]; then
    (cd android_plugin && GODOT_ANDROID_LIB="$GODOT_ANDROID_LIB" ./gradlew assembleRelease)
  else
    echo "Gradle is required for the Kotlin plugin (or set SKIP_ANDROID_PLUGIN=1)." >&2
    exit 3
  fi
  cp android_plugin/build/outputs/aar/android_plugin-release.aar android/plugins/SkyFuryAndroid.aar
fi

# A local release key is generated once and kept out of Git. CI uses secrets instead.
if [[ -z "${SKY_FURY_KEYSTORE:-}" ]]; then
  export SKY_FURY_KEYSTORE="$DEPS/sky_fury_release.jks"
  export SKY_FURY_KEYSTORE_PASSWORD="${SKY_FURY_KEYSTORE_PASSWORD:-skyfury-local-release}"
  if [[ ! -f "$SKY_FURY_KEYSTORE" ]]; then
    keytool -genkeypair -keystore "$SKY_FURY_KEYSTORE" -storepass "$SKY_FURY_KEYSTORE_PASSWORD" \
      -keypass "$SKY_FURY_KEYSTORE_PASSWORD" -alias skyfury -keyalg RSA -keysize 2048 \
      -validity 10000 -dname "CN=Sky Fury, OU=Original, O=Sky Fury, L=Algiers, ST=Algiers, C=DZ"
  fi
fi
export GODOT_ANDROID_KEYSTORE_RELEASE_PATH="$SKY_FURY_KEYSTORE"
export GODOT_ANDROID_KEYSTORE_RELEASE_PASSWORD="$SKY_FURY_KEYSTORE_PASSWORD"
export GODOT_ANDROID_KEYSTORE_RELEASE_USER="${SKY_FURY_KEY_ALIAS:-skyfury}"

"$GODOT_BIN" --headless --path "$ROOT" --export-release Android "$ROOT/build/Sky-Fury.apk"

# Normalize alignment and signature even when using Godot's Gradle signer.
BUILD_TOOLS="$(find "$ANDROID_HOME/build-tools" -mindepth 1 -maxdepth 1 -type d | sort -V | tail -1)"
"$BUILD_TOOLS/zipalign" -f 4 build/Sky-Fury.apk build/Sky-Fury-aligned.apk
mv build/Sky-Fury-aligned.apk build/Sky-Fury.apk
"$BUILD_TOOLS/apksigner" sign --ks "$SKY_FURY_KEYSTORE" \
  --ks-pass "pass:$SKY_FURY_KEYSTORE_PASSWORD" --ks-key-alias "${SKY_FURY_KEY_ALIAS:-skyfury}" \
  --key-pass "pass:$SKY_FURY_KEYSTORE_PASSWORD" build/Sky-Fury.apk
"$BUILD_TOOLS/apksigner" verify --verbose --print-certs build/Sky-Fury.apk
ls -lh build/Sky-Fury.apk
