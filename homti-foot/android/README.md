# HOMTI FOOT — Android shell

Java 17 + JNI over the engine's stable C ABI (`src/bindings/c_api.h`).
**No web stack, no game engine SDK** — the C++ engine is compiled straight
through the NDK and driven from Java.

```
android/
├── build.gradle                     AGP plugin pin
├── settings.gradle                  module map
├── gradle.properties
└── app/
    ├── build.gradle                 compileSdk 34, minSdk 24, NDK 26.3
    └── src/main/
        ├── AndroidManifest.xml      landscape, immersive, offline (no network permission)
        ├── java/com/homti/foot/
        │   ├── GameActivity.java    lifecycle + system UI + back handling
        │   ├── GameView.java        render loop, touch, present (Bitmap blit)
        │   ├── EngineBridge.java    the only class that touches JNI
        │   └── KeyMap.java          Android KeyEvent → engine key code
        ├── cpp/
        │   ├── CMakeLists.txt       embeds the engine as a CMake sub-project
        │   └── homti_jni.cpp        thin marshalling layer (14 natives)
        └── res/                     vector launcher icon, dusk theme, strings
```

## Build

```sh
cd homti-foot/android
gradle :app:assembleDebug       # APK at app/build/outputs/apk/debug/
gradle :app:assembleRelease
```

Requirements: JDK 17, Android SDK 34, NDK `26.3.11579264`,
CMake `3.22.1` (all installed by the CI job, see
`.github/workflows/homti-ci.yml`).

The Gradle wrapper JAR is intentionally not committed (binary blob); CI pins
the Gradle version with `gradle/actions/setup-gradle`. Locally any Gradle
≥ 8.7 works.

## How a frame flows

```
GameActivity
  └─ GameView (SurfaceView)
       ├─ render thread: engine_step(dt) → engine_read_pixels() → Bitmap → Canvas
       ├─ onTouchEvent → engine_touch_down/move/up   (one id per pointer)
       └─ handleKey    → engine_key_down/up          (via KeyMap)
```

The engine owns 100 % of game state; the Java layer never keeps a copy. The
debug overlay (FPS, frame/sim/render ms, draw calls, triangles, entities,
memory, state hash) is drawn **inside** the native framebuffer, so the HUD is
identical on every platform.

## Swapping in the GPU backend (Phase 4)

Only `GameView.present()` changes: the CPU path copies the framebuffer out
with `engine_read_pixels`, the GPU path will attach a `SurfaceTexture` /
EGL surface to the same `SurfaceHolder`. The thread, the input plumbing and
the JNI surface stay untouched.
