# CAMERA STRIKE — Architecture

This document describes how the pieces fit together. Written for contributors;
a short Arabic summary sits at the end.

## 1. High-level view

```
┌──────────────────────────── Android app (Java) ───────────────────────────┐
│  MainActivity ── safety notice ── permission flow ── immersive fullscreen  │
│  CameraXController ── Preview (screen) ── ImageAnalysis (15 Hz luma)       │
│  HudView (crosshair, FPS, engine state)                                   │
│  GameLoop thread ── owns NativeBridge calls (create/resize/tick/destroy)   │
└───────────────┬───────────────────────────────────────────────────────────┘
                │ JNI (opaque jlong handle)
┌───────────────▼────────────── Native core (C++17) ────────────────────────┐
│  Engine ── FixedTimestep (1/60 s logic, interpolation alpha)              │
│  M2: render/ (Filament, glTF weapon view-model, bloom)                    │
│  M3: detect/ hooks, weapon systems, FX state, Oboe audio, haptics hooks    │
│  M4: net/ client (UDP + reliability, prediction/reconciliation)           │
└───────────────┬───────────────────────────────────────────────────────────┘
                │ M4: UDP gameplay / HTTPS lobby
┌───────────────▼────────────────── Server ─────────────────────────────────┐
│  Rooms (4-letter codes), matchmaking, authoritative hit validation,       │
│  timestamps + 150 ms lag compensation, ammo/cooldown anti-cheat,          │
│  scoring. Source + Dockerfile in server/ (M4).                            │
└───────────────────────────────────────────────────────────────────────────┘
```

## 2. Module responsibilities

| Layer | Language | Responsibility |
|-------|----------|----------------|
| `app/.../ui` | Java | HUD, menus (M5), design-system widgets |
| `app/.../camera` | Java | CameraX preview + analysis; **no frame ever leaves memory** |
| `app/.../game` | Java | GameLoop thread, lifecycle glue |
| `app/.../jni` | Java | The only Java→C++ surface (`NativeBridge`) |
| `app/.../cpp/core` | C++ | Fixed-timestep engine, session state, stats |
| `app/.../cpp/render` | C++ | Filament renderer + glTF view-model (M2) |
| `app/.../cpp/audio` | C++ | Oboe mixer, 3D positional SFX (M3) |
| `app/.../cpp/net` | C++ | Game protocol client (M4) |
| `server/` | C++ | Authoritative simulation + rooms (M4) |

## 3. Threading model

1. **UI thread** — Android views, dialogs, permission results. Never blocks.
2. **Game thread** (`GameLoop`) — sole owner of the native engine; pumps
   `nativeTick` at display rate with a pacing sleep (battery/thermal care).
   Stats are marshalled to the UI at 4 Hz, not 60 Hz.
3. **CameraX analysis executor** — down-samples the Y plane to one luminance
   number every ~66 ms, then closes the frame. Synchronous, bounded work.
4. **(M3) detection executor** — MediaPipe LIVE_STREAM async callbacks.
5. **(M4) network thread** — UDP socket + timers.

The C++ engine itself runs game logic on a **fixed 1/60 s step** with an
accumulator and a max-steps clamp (no spiral of death after thermal
throttling). Rendering interpolates with `alpha()`.

## 4. JNI contract

`NativeBridge` is intentionally tiny and handle-based:

```java
long  nativeCreate(int w, int h)     // allocates cs::Engine, returns pointer
void  nativeResize(long h, int w, int h)
float nativeTick(long h, float dt)   // smoothed FPS back for the HUD
String nativeState(long h)           // "RUNNING | 12.3s sim | 740 ticks | …"
void  nativeDestroy(long h)
```

Rules: all calls happen on the game thread; every method tolerates handle 0;
no C++ exceptions cross the boundary (caught + logged in `jni_bridge.cpp`).

## 5. Privacy & safety architecture

- The camera pipeline binds **only** `Preview` + `ImageAnalysis`. There is no
  `ImageCapture`/`VideoCapture` binding anywhere in the codebase, so a frame
  *cannot* be recorded or sent — this is structural, not a policy promise.
- Detection outputs are bounding boxes + player IDs kept in RAM.
- Multiplayer packets (M4) contain gameplay events only — never image data.
- First-launch safety notice blocks the app until accepted (`SafetyNotice`).
- Report/block buttons and age-rating note land with the social layer (M5/M6).

## 6. Player identification (design, M3/M4)

Each player holds a colored marker (armband) or shows a QR/ArUco badge on
their own screen; the detector matches a person box to a player ID by color /
marker. **1v1 mode needs no marker** (only one possible target). Identity is
confirmed server-side: the client proposes a hit, the server validates
cooldown/ammo/timestamps and only then applies damage.

## 7. Toolchain & versions (verified December 2026)

| Tool | Version | Notes |
|------|---------|-------|
| Gradle | 8.13 (wrapper committed) | matches AGP 8.13 minimum |
| Android Gradle Plugin | 8.13.2 | last AGP 8.x line |
| compileSdk / targetSdk | 36 (Android 16) | latest stable at build time |
| minSdk | 26 (Android 8.0) | see MediaPipe note below |
| NDK | 27.2.12479018 (r27c) | pinned in `app/build.gradle` |
| CMake | 3.22.1 | SDK package, pinned |
| CameraX | 1.7.0 | stable, Nov 2026 |
| Filament / gltfio | 1.82.0 | from M2 |
| MediaPipe tasks-vision | latest.release | from M3 |
| Oboe | 1.11.2 | from M3 |

**MediaPipe minSdk caveat (honest note):** MediaPipe Tasks AARs declare
minSdk 28 (Android 9). The app keeps minSdk 26 as required; at M3 the
manifest will use `tools:overrideLibrary` for the MediaPipe package plus a
runtime gate — devices on Android 8–8.1 run the game without person
detection (marker/1v1 fallbacks still work). This is the cleanest trade-off
available with free tools.

## 8. Localization & RTL

- Default resources (`values/`) are **Arabic**; `values-en/` and `values-fr/`
  override for those locales. Every user-facing string lives in resources.
- `android:supportsRtl="true"`; layouts use `start/end` semantics and the
  HUD mirrors its readouts via `getLayoutDirection()`.

## 9. Milestone status

See the tracker in [README.md](README.md). Each milestone must leave the
repository compiling with a green CI build before the next begins.

## 10. ملخّص بالعربية

التطبيق مبني من ثلاث طبقات: واجهة جافا (شاشة، إذن الكاميرا، إشعار السلامة)،
ونواة C++ تعمل بخطوة ثابتة 60 إطار/ثانية عبر جسر JNI بسيط وآمن، وسيرفر
محكم (M4) يتحقق من كل إصابة قبل تطبيق الضرر. الكاميرا تُستخدم للعرض
والتحليل داخل الجهاز فقط — لا يوجد أي مسار للتسجيل أو الإرسال. الإصدارات
مثبّتة (Gradle 8.13، AGP 8.13.2، CameraX 1.7.0، Filament 1.82.0) والبناء
يجري تلقائياً على GitHub Actions.
