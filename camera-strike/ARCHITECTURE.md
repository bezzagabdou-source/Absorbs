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
| `app/.../ui` | Java | HudView (crosshair/beam/markers/ammo), ArmoryView, EngineTextureView, design-system widgets |
| `app/.../camera` | Java | CameraX preview + analysis, SensorAimController (rotation-vector aim); **no frame ever leaves memory** |
| `app/.../game` | Java | GameLoop thread (surface/asset queues, per-frame HUD delivery), lifecycle glue |
| `app/.../jni` | Java | The only Java→C++ surface (`NativeBridge`, 21 natives) |
| `app/.../cpp/core` | C++ | Engine: gyro aim smoothing, recoil spring, hitscan/pierce/splash, FX state, HUD/FX composition |
| `app/.../cpp/game` | C++ | `weapons.h` balance table, `weapon_system` (ammo/reload/burst/charge/spin-up/ADS/pose), `training_range` (AABB raycast, scoring) |
| `app/.../cpp/render` | C++ | Filament renderer behind a pimpl: transparent swapchain over the camera feed, gltfio models, luma-driven lights |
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

`NativeBridge` is handle-based; the M2 surface:

```java
// lifecycle / frame (game thread)
long   nativeCreate(int w, int h)          float nativeTick(long, float dt)
void   nativeDestroy(long)                 String nativeState(long)
void   nativeResize(long, int w, int h)
// surface (UI thread; queued until the game thread picks it up)
void   nativeSurfaceCreated(long, Surface) void nativeSurfaceChanged(long, Surface, int, int)
void   nativeSurfaceDestroyed(long)
// input (UI / sensor threads → atomics)
void   nativeSetSensor(long, float yaw, float pitch)
void   nativeSetTrigger(long, boolean)     void nativeSetAds(long, boolean)
void   nativeReload(long)                  void nativeSelectWeapon(long, int)
void   nativeSetAmbient(long, float luma01)
// assets (any thread → byte queue → renderer on the game thread)
void   nativeQueueWeapon(long, int index, byte[] glb)
void   nativeQueueTarget(long, byte[] glb)
// snapshots (game thread composes, UI reads copies)
int    nativeConsumeHud(long, int[12])     int nativeConsumeFx(long, float[12])
// armory stats (static)
int nativeWeaponCount()  String nativeWeaponId(int)  float[] nativeWeaponStats(int)
```

Rules: create/tick/destroy only on the game thread; every method tolerates
handle 0; no C++ exceptions cross the boundary (caught + logged in
`jni_bridge.cpp`). Surface and asset calls arriving before `nativeCreate`
finishes are buffered inside `GameLoop` and replayed.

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
| NDK | 30.0.16248370 (r30) | pinned in `app/build.gradle`; matches the Filament android-native archives |
| CMake | 3.22.1 | SDK package, pinned |
| CameraX | 1.7.0 | stable, Nov 2026 |
| Filament / gltfio | 1.82.0 | static C++ link — `android-native` tarball fetched by CMake into `.filament-sdk/` (CI-cached); **no** filament/gltfio Java AAR (two Engine singletons would clash); materials via `createUbershaderProvider` + embedded `uberarchive` because Filament does not build the JIT provider target on Android |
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
