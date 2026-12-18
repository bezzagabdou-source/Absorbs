# Sky Fury — build and signing

## Prerequisites
- Godot 4.8 editor (`GODOT_BIN`)
- JDK 17
- Android SDK 36, NDK 29, Gradle 8.14.5, `zipalign`, `apksigner`, `keytool`
- Python 3.11 with Pillow and NumPy (the build script can create a venv)
- CMake and a C++17 compiler

## One command

```bash
cd sky_fury
export GODOT_BIN=/path/to/godot
export ANDROID_HOME=/path/to/android-sdk
export ANDROID_NDK=/path/to/android-sdk/ndk/29.0.14206865
export GODOT_ANDROID_LIB=/path/to/godot-lib.4.8.stable.template_release.aar
./build.sh
```

The script generates full original content, builds the C++ extension for Linux editor/debug and Android arm64/x86_64 when requested, builds the Kotlin AAR, imports the Godot project, exports `build/Sky-Fury.apk`, zipaligns it, signs it, and verifies the signature. Generated assets and native binaries are ignored by Git; CI regenerates them from source.

For a quick desktop-only import/test:

```bash
SKIP_ANDROID=1 SKIP_NATIVE=1 SKY_FURY_QUICK=1 ./build.sh
```

Quick assets are not release assets. To build only native libraries:

```bash
BUILD_ANDROID_NATIVE=1 bash tools/build_native.sh
```

## Signing

Set `SKY_FURY_KEYSTORE`, `SKY_FURY_KEYSTORE_PASSWORD`, and optionally `SKY_FURY_KEY_ALIAS`, or let the script generate a local keystore under `.deps/` (ignored by Git). CI uses `ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_PASSWORD`, and `ANDROID_KEY_ALIAS` secrets. Do not commit a keystore or password. A CI run without those secrets creates an ephemeral verification key and uploads only a workflow artifact; it does not overwrite the stable release.

## CI release

`.github/workflows/android.yml` installs the toolchain, builds and tests the project, signs the APK, and verifies its signature. It uploads a run-specific CI artifact for every successful verification build. Only a run with the signing secrets configured can publish or update `sky-fury-latest`; the release link below is valid only after that step has succeeded:

`https://github.com/bezzagabdou-source/Absorbs/releases/download/sky-fury-latest/Sky-Fury.apk`

No release or direct download is claimed until the workflow actually publishes and verifies it.
