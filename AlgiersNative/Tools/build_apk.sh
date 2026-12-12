#!/usr/bin/env bash
# =============================================================================
#  build_apk.sh — El Bahdja / الجزائر حومتي native APK builder (no Gradle)
# =============================================================================
#  Builds a signed, installable APK from source using only
#    * a Clang 18 + NDK-r23 sysroot  (see TOOLCHAIN below)
#    * JDK 17, aapt2, d8, apksigner, zipalign
#  Everything is driven by the sources in this repo — no Android Studio, no
#  Gradle, no internet at build time (except the optional audio fetch step).
#
#  Usage:   cd AlgiersNative && ./Tools/build_apk.sh [--skip-native]
#
#  Environment overrides:
#    TOOLCHAIN   dir holding clang/, ndk/, jdk17/, sdk/   (default: ../build/host-toolchain)
#    OUT         output dir                              (default: build/apk)
#    KS_PASS     keystore password                       (default: elbahdja16dz)
# =============================================================================
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"   # AlgiersNative/
cd "$HERE"

# Portable discovery: $TOOLCHAIN override, then a toolchain checked out beside
# the project, then the repo-level build cache used during authoring.
if [[ -z "${TOOLCHAIN:-}" ]]; then
  for cand in "$HERE/../build/host-toolchain" "$HERE/build/host-toolchain" \
              /home/user/Absorbs/build/host-toolchain; do
    [[ -d "$cand" ]] && { TOOLCHAIN="$cand"; break; }
  done
fi
TOOLCHAIN="${TOOLCHAIN:-$HERE/../build/host-toolchain}"
OUT="${OUT:-build/apk}"
KS_PASS="${KS_PASS:-elbahdja16dz}"
KS_ALIAS="elbahdja16"
PKG="dz.elbahdja.algiers"
VERSION_CODE=28
VERSION_NAME="24.3.0"

CH="$TOOLCHAIN/clang/clang-r522817"
NDK="$TOOLCHAIN/ndk-mirror/toolchains/llvm/prebuilt/linux-x86_64"
SYSROOT="$NDK/sysroot"
JDK="${JDK:-$TOOLCHAIN/jdk17/linux-x86}"
SDK="$TOOLCHAIN/sdk"
AAPT2="$SDK/tools/linux/bin/aapt2"
ZIPALIGN="$SDK/tools/linux/bin/zipalign"
ANDROID_JAR="$SDK/34/public/android.jar"
D8_JAR="$SDK/tools/lib/d8.jar"
APKSIGNER_JAR="$SDK/tools/linux/lib/apksigner.jar"
COMPAT="$HERE/build/toolchain/compat"

CXX="$CH/bin/clang++"
GEN=Android/app/src/main
SKIP_NATIVE=0
[[ "${1:-}" == "--skip-native" ]] && SKIP_NATIVE=1

for f in "$CXX" "$ANDROID_JAR" "$D8_JAR" "$APKSIGNER_JAR" "$ZIPALIGN" "$AAPT2" \
         "$JDK/bin/javac" "$JDK/bin/java"; do
  [[ -e "$f" ]] || { echo "MISSING TOOL: $f" >&2; exit 1; }
done
[[ -d "$SYSROOT/usr/include/c++/v1" ]] || { echo "MISSING NDK sysroot C++ headers" >&2; exit 1; }
if [[ ! -e "$COMPAT/numbers" ]]; then
  mkdir -p "$COMPAT"
  # libc++ in this NDK ships <numbers> only for C++20+; a one-line shim keeps the
  # r23 headers usable from the r522817 clang driver.
  printf '#pragma once\n#include <limits>\n' > "$COMPAT/numbers"
fi

if [[ -z "${PY:-}" ]]; then
  for cand in "$HERE/../.venv/bin/python" "$HERE/.venv/bin/python" \
              "$(command -v python3)"; do
    [[ -n "$cand" && -x "$cand" ]] && { PY="$cand"; break; }
  done
fi
[[ -n "$PY" ]] || { echo "no python3 available (needed for asset staging)" >&2; exit 1; }

step() { printf '\n\033[1;36m==> %s\033[0m\n' "$*"; }
ok()   { printf '    \033[32m✓\033[0m %s\n' "$*"; }

# ─────────────────────────────────────────────────────────────────────────────
step "0/7  Clean"
rm -rf "$OUT"
mkdir -p "$OUT"/{assets,classes,dex,lib/arm64-v8a,lib/armeabi-v7a,res,keystore,manifest}

# ─────────────────────────────────────────────────────────────────────────────
step "0b/7 Reduce GLB geometry (per-model triangle budget + health gate)"
if [[ "${SKIP_GLB_OPT:-0}" != "1" ]]; then
  GLB_BUDGET="${GLB_BUDGET:-1400}"
  "$PY" Tools/glb_optimize.py Content/Models Content/ModelsLite --budget-tris "$GLB_BUDGET" \
      2>&1 | tail -6
  ok "Content/ModelsLite: $(du -sh Content/ModelsLite 2>/dev/null | cut -f1)"
fi

# ─────────────────────────────────────────────────────────────────────────────
step "1/7  Stage runtime assets (models_hd / textures / audio / data)"
"$PY" Tools/stage_android_assets.py "$OUT/assets" || {
  echo "    (asset staging failed — building without assets)" >&2
}
ASSET_MB=$(du -sm "$OUT/assets" | cut -f1)
ok "assets: ${ASSET_MB} MB"

# ─────────────────────────────────────────────────────────────────────────────
step "2/7  Compile native library (arm64-v8a + armeabi-v7a)"
if [[ $SKIP_NATIVE -eq 0 ]]; then
  CORE_SRC=(
    Source/ElBahdjaCore/Private/AlgiersWorldData.cpp
    Source/ElBahdjaCore/Private/VehiclePhysics.cpp
    Source/ElBahdjaCore/Private/CharacterMechanics.cpp
    Source/ElBahdjaCore/Private/TrafficSimulation.cpp
    Source/ElBahdjaCore/Private/AlgerianAudioBank.cpp
    Source/ElBahdjaCore/Private/RenderDevice.cpp
    Android/app/src/main/cpp/NativeShield.cpp
    Android/app/src/main/cpp/NativeEngine.cpp
    Android/app/src/main/cpp/JniBridge.cpp
  )
  build_abi() {
    local ABI="$1"
    local TARGET="$2"
    local LIBDIR="$3"
    local LIBARCH="$4"
    local OBJDIR="build/ndk-out/$ABI"
    rm -rf "$OBJDIR"
    mkdir -p "$OBJDIR"
    echo "    [$ABI] compiling ${#CORE_SRC[@]} translation units…"
    local pids=()
    for src in "${CORE_SRC[@]}"; do
      local obj="$OBJDIR/$(basename "${src%.cpp}").o"
      "$CXX" --target="$TARGET" --sysroot="$SYSROOT" \
             -resource-dir "$CH/lib/clang/18" -isystem "$COMPAT" \
             -O2 -std=c++20 -fPIC -fvisibility=hidden \
             -I Android/app/src/main/cpp -I Source/ElBahdjaCore/Public -I Tools/AssetForge \
             -c "$src" -o "$obj" 2>"$obj.log" &
      pids+=($!)
    done
    local fail=0
    for p in "${pids[@]}"; do wait "$p" || fail=1; done
    if [[ $fail -ne 0 ]]; then
      grep -h 'error' "$OBJDIR"/*.log | head -20 >&2
      return 1
    fi
    echo "    [$ABI] linking libelbahdja_native.so…"
    # -static-libstdc++ stops the driver from adding a phantom
    # DT_NEEDED libc++_shared.so when we link the static runtime explicitly.
    "$CXX" --target="$TARGET" --sysroot="$SYSROOT" -resource-dir "$CH/lib/clang/18" \
           -static-libstdc++ \
           -fPIC -shared -o "$OUT/lib/$ABI/libelbahdja_native.so" "$OBJDIR"/*.o \
           -Wl,--no-undefined -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack \
           -Wl,--gc-sections -Wl,--exclude-libs,ALL \
           -L"$SYSROOT/usr/lib/$LIBDIR/24" -L"$SYSROOT/usr/lib/$LIBDIR" \
           -L"$CH/lib/clang/18/lib/linux" -L"$CH/lib/clang/18/lib/linux/$LIBARCH" \
           -lc++_static -lc++abi -landroid -llog -lEGL -lGLESv3 -lm -ldl -lz -lc
    "$CH/bin/llvm-strip" --strip-unneeded "$OUT/lib/$ABI/libelbahdja_native.so"
    ok "[$ABI] $(du -h "$OUT/lib/$ABI/libelbahdja_native.so" | cut -f1)"
  }
  build_abi arm64-v8a aarch64-linux-android24 aarch64-linux-android aarch64
  build_abi armeabi-v7a armv7a-linux-androideabi24 arm-linux-androideabi arm
else
  for ABI in arm64-v8a armeabi-v7a; do
    cp -f "build/ndk-out/$ABI/libelbahdja_native.so" "$OUT/lib/$ABI/"
  done
  ok "reused prebuilt native libs"
fi

# ─────────────────────────────────────────────────────────────────────────────
step "3/7  Compile Java -> dex"
PKG_PATH="${PKG//.//}"
mkdir -p "$OUT/gen/$PKG_PATH"
cat > "$OUT/gen/$PKG_PATH/BuildConfig.java" <<EOF
package $PKG;
public final class BuildConfig {
    public static final boolean DEBUG = false;
    public static final String APPLICATION_ID = "$PKG";
    public static final String BUILD_TYPE = "release";
    public static final int VERSION_CODE = $VERSION_CODE;
    public static final String VERSION_NAME = "$VERSION_NAME";
    public static final String RELEASE_CERT_SHA256 = "";
    public static final String SHIELD_BUILD_ID = "local-build";
}
EOF
mapfile -t JAVA_SRC < <(find Android/app/src/main/java -name '*.java')
rm -rf "$OUT/dex"
mkdir -p "$OUT/dex"
"$JDK/bin/javac" --release 8 -nowarn -encoding UTF-8 \
    -classpath "$ANDROID_JAR" -d "$OUT/classes" \
    "$OUT/gen/$PKG_PATH/BuildConfig.java" "${JAVA_SRC[@]}" 2>"$OUT/javac.log" || {
      grep -E 'error' "$OUT/javac.log" | head -20 >&2; exit 1; }
( cd "$OUT/classes" && zip -q -r ../app-classes.jar . )
"$JDK/bin/java" -XX:ActiveProcessorCount=2 -cp "$D8_JAR" com.android.tools.r8.D8 \
    --release --min-sdk-version 24 --output "$OUT/dex" "$OUT/app-classes.jar" \
    2>"$OUT/d8.log" || { tail -20 "$OUT/d8.log" >&2; exit 1; }
ok "$(find "$OUT/classes" -name '*.class' | wc -l) classes -> $(du -h "$OUT/dex/classes.dex" | cut -f1) dex"

# ─────────────────────────────────────────────────────────────────────────────
step "4/7  Compile + link resources and manifest"
"$AAPT2" compile --dir Android/app/src/main/res -o "$OUT/res/res.zip"
# aapt2 requires an explicit package attribute; Gradle injects it from namespace
sed 's|<manifest xmlns:android="http://schemas.android.com/apk/res/android"|&\n    package="'"$PKG"'"|' \
    Android/app/src/main/AndroidManifest.xml > "$OUT/manifest/AndroidManifest.xml"
"$AAPT2" link -o "$OUT/base.apk" -I "$ANDROID_JAR" \
    --manifest "$OUT/manifest/AndroidManifest.xml" -R "$OUT/res/res.zip" \
    --min-sdk-version 24 --target-sdk-version 34 \
    --version-code "$VERSION_CODE" --version-name "$VERSION_NAME" \
    --auto-add-overlay -A "$OUT/assets"
ok "base.apk (res + manifest + assets)"

# ─────────────────────────────────────────────────────────────────────────────
step "5/7  Package payload (dex + native libs) & align"
cp -f "$OUT/base.apk" "$OUT/app.apk"
cp -f "$OUT/dex/classes.dex" "$OUT/classes.dex"
( cd "$OUT" && zip -q -r app.apk classes.dex lib )
"$ZIPALIGN" -f -p 4 "$OUT/app.apk" "$OUT/app-aligned.apk"
ok "aligned"

# ─────────────────────────────────────────────────────────────────────────────
step "6/7  Sign"
# A pre-made keystore can be supplied (CI: decode a repository secret).
KS="${KS:-$OUT/keystore/elbahdja.jks}"
mkdir -p "$(dirname "$KS")"
if [[ ! -f "$KS" ]]; then
  "$JDK/bin/keytool" -genkeypair -keystore "$KS" -storepass "$KS_PASS" -keypass "$KS_PASS" \
      -alias "$KS_ALIAS" -keyalg RSA -keysize 2048 -validity 10000 \
      -dname "CN=ElBahdja, OU=AlgerHomti, O=ElBahdja, L=Algiers, C=DZ" 2>/dev/null
  ok "generated keystore"
fi
"$JDK/bin/java" -jar "$APKSIGNER_JAR" sign \
    --ks "$KS" --ks-pass "pass:$KS_PASS" --key-pass "pass:$KS_PASS" --ks-key-alias "$KS_ALIAS" \
    --v1-signing-enabled true --v2-signing-enabled true --v3-signing-enabled true \
    --min-sdk-version 24 --out "$OUT/app-signed.apk" "$OUT/app-aligned.apk"
ok "signed"

# ─────────────────────────────────────────────────────────────────────────────
step "7/7  Verify"
"$JDK/bin/java" -jar "$APKSIGNER_JAR" verify --min-sdk-version 24 "$OUT/app-signed.apk" \
  && ok "signature verified"
FINAL="build/Alger-Homti-v${VERSION_NAME}-lite.apk"
cp -f "$OUT/app-signed.apk" "$FINAL"
printf '\n\033[1;32mBUILD OK\033[0m  %s  (%s)\n' "$FINAL" "$(du -h "$FINAL" | cut -f1)"
echo "    install with:  adb install -r $(basename "$FINAL")"
