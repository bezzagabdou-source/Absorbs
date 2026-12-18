# Sky Fury — engineering decisions and limitations log

## Delivery and scope
- The game is isolated in `sky_fury/`; unrelated repository projects were not modified.
- No HTML5, WebGL, browser build, PWA, or web version is produced.
- The intended delivery is a native Godot 4.8 Android APK for arm64-v8a, minimum API 26 (Android 8.0), with CI release hosting.
- The repository does not commit generated multi-hundred-megabyte assets. `tools/generate_assets.py` deterministically creates real PBR maps, terrain data, rig/animation data, icons, and PCM audio during the release build. Quick mode is explicitly developer-only.

## Environment constraints (initial sandbox)
- The initial checkout had no Godot, JDK, Android SDK/NDK, Gradle, emulator, or `adb` installation.
- Outbound access to GitHub release-binary redirect hosts and Google download hosts was unavailable in the sandbox. GitHub source archives, API metadata, npm, and PyPI were reachable.
- A headless Godot 4.8 editor was therefore built from the official source archive for local import/tests. Android binary production is delegated to GitHub Actions, which has the required SDK/JDK/template tooling.
- No local emulator installation, launch, full-fight capture, or 30-minute soak is claimed unless a later test record proves it.

## Engine and native code
- Godot 4.8 uses the Mobile renderer (Vulkan on Android), as required by the delivery scope. Quality tiers reduce effects that are expensive on mobile GPUs; no OpenGL/Web compatibility build is produced.
- C++ GDExtension implements segment/sphere hit tests, hit resolution, projectile integration, deterministic fracture chunks, AI steering, and flight integration. GDScript exposes the same API for headless fallback testing.
- The extension uses a minimal `godot-cpp` build profile (`RefCounted` and required parents) to avoid compiling thousands of unused bindings.
- Jolt is not bundled. Godot Physics is used with custom collision layers, rigid-body debris, and pooled sleeping fragments. This is a deliberate mobile-scope decision, not a claim of Jolt integration.

## Art, animation, and content
- All characters and environment content are original procedural designs. There are no ripped/fan assets and no copyrighted names or music.
- Six fighters have four data-driven forms and eight-step combo definitions. Body parts are attached to a real `Skeleton3D` hierarchy with procedural bone animation, secondary hair/cloth motion, and analytic IK approximations.
- Full release textures target 2K fighter maps and 1K environment maps. Quick assets are smaller and must not be used for the final release.
- Mobile quality tiers reduce terrain resolution, city/tree counts, particles, debris caps, shadows/post effects, and render scale. Realism is subordinated to stable playability.

## Android and CI
- Godot 4.8's current `.gdap` Android plugin format is used, with manifest metadata and a Kotlin `GodotPlugin` implementation.
- The Kotlin plugin supplies haptics, immersive mode, screen-always-on, back signaling, power-save state, and performance hints. Desktop uses a safe no-op bridge.
- CI installs JDK 17, Android SDK 36, NDK 29, Gradle 8.14.5, Godot editor/templates, builds native libraries and the plugin AAR, exports, zipaligns, signs, verifies, and uploads `Sky-Fury.apk` to the `sky-fury-latest` release.
- Signing keys must be stored in repository secrets for stable updates. The workflow's generated key is explicitly ephemeral and is only a fallback for a first CI build.

## Honest scope boundaries
- Procedural animation/IK and mobile LOD are implemented approximations, not a claim of AAA mocap, full cloth simulation, GPU grass flattening on every device, or console-identical visuals.
- Advanced features not yet proven by a device test are listed as partial/missing in `STATUS.md`; they are never represented as completed merely because source exists.
