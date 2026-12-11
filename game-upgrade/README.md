# ALGER HOMTI mobile preview

The active repository branch stores a reviewable C++ patch rather than another copy of the 165 MB game tree. The build materializes the `AlgiersNative/` tree of the exact commit behind `elbahdja-v24.2.0-preview.1`. That release publishes an IPA only. The newest release with an attached FullSource ZIP was `elbahdja-v22.0.0`; downloading the ZIP redirected to a host unavailable from the development sandbox. The checked-in v23 CodeOnly ZIP was extracted for comparison, not used as the build baseline.

## Audit and scope

- Shared C++20 world, vehicle, pedestrian and character simulation: `AlgiersNative/Source/ElBahdjaCore`.
- Android JNI/GLES, menus and HUD: `AlgiersNative/Android/app/src/main`. iOS bridge and Metal shaders: `AlgiersNative/iOS/Sources`. Unreal shader files under `Shaders/` are not the mobile shader path.
- District and mission data: `Data/`; procedural city, road meshes, weather particles, harbor craft and articulated people are also defined in the shared `NativeEngine.cpp`. Assets and attribution are in `Content/` and `CREDITS.md`.
- The patch retunes the shared Fajr dawn palette for warmer light, gentler haze and richer color, adds blended rain, delayed drying, wind variation, shared asphalt darkening and roughness changes on both render backends, matched wet grip for cars/scooters/bikes, and rejects non-finite vehicle time steps. There is no additional reflection pass. Existing morning palettes, shoreline, ships, districts and articulated characters are baseline features, not new content. No new districts, swimming, authored facial assets, puddle/splash simulation, or skeletal redesign are claimed.

## Build and verify

Use a clean checkout of the work branch. Run `bash game-upgrade/prepare-source.sh`, then `make -C AlgiersNative -j4 test`. The setup script refuses to overwrite an existing source tree. For an Android/GLES host syntax check:

```bash
g++ -std=c++20 -fsyntax-only -DELBAHDJA_HOST_SYNTAX_CHECK \
  -IAlgiersNative/Source/ElBahdjaCore/Public -IAlgiersNative/Tools/AssetForge \
  AlgiersNative/Android/app/src/main/cpp/NativeEngine.cpp
```

## Actions, release downloads and signing

[Workflow runs](https://github.com/bezzagabdou-source/Absorbs/actions/workflows/homti-mobile.yml). Pushes on the Arena branch build artifacts with 30-day retention and automatically publish a prerelease if both builds succeed. Open the individual successful run and download `Alger-Homti-Android-APK` or `Alger-Homti-iOS-Unsigned-IPA` from **Artifacts** (GitHub login required). For a release, use **Run workflow** on `arena/ac0ab953-absorbs` and enable `publish`; GitHub requires the workflow file on the default branch before it exposes manual dispatch. No branch merge is performed by this setup. Published URLs are printed in the run summary:

- `https://github.com/bezzagabdou-source/Absorbs/releases/download/homti-mobile-<RUN_ID>-<ATTEMPT>/Alger-Homti.apk`
- `https://github.com/bezzagabdou-source/Absorbs/releases/download/homti-mobile-<RUN_ID>-<ATTEMPT>/Alger-Homti-unsigned.ipa`

Android builds without secrets use a fresh preview key, so one run's APK cannot update another run's APK in place. To use your existing key, configure Actions secrets `ELBAHDJA_KEYSTORE_B64`, `ELBAHDJA_KS_PASS`, `ELBAHDJA_KEY_PASS`, plus the Actions variable `ELBAHDJA_KEY_ALIAS`.

The IPA is a build artifact, not installable as generated. To produce a signed iPhone build, use a Mac with Xcode, the Metal Toolchain, XcodeGen, and the staged iOS assets (see the workflow's iOS steps). From `AlgiersNative/iOS`, run `xcodegen generate --spec project.yml`, open `AlgerHomti.xcodeproj`, select the Game target, and configure Signing & Capabilities with your Apple developer team and an app identifier your team controls. For on-device development choose your iPhone and run; for TestFlight or an Ad Hoc IPA select a generic iOS device, use **Product → Archive**, then **Distribute App** with the appropriate method. Ad Hoc distribution also requires the device to be registered in the provisioning profile. If the hosted macOS runner cannot build, run those same staging and Xcode steps on your Mac; Linux cannot substitute for the iPhone SDK.

## Golden Bay update

Both native lobby screens load the original AI-generated `art/algiers-golden-bay.jpg` (with the previous image as a fallback), use the same Golden Bay tagline, and retain the existing Play and intro actions. The mobile jobs stage the art before bundling; the Android integrity manifest covers it. The Android GLES and iOS Metal water shaders now use derivatives of the existing five waves, distance-faded wind ripples, and two moving foam bands on the existing coastline. This adds no water render pass or textures to the 3D scene. [Three.js Water](https://github.com/mrdoob/three.js/blob/dev/examples/jsm/objects/Water.js) was consulted as a visual technique reference; no Three.js code or external assets are bundled. This is a rendering update, not an expansion of the map or swimming physics.

## Coastal driving pass

Selected RN11 coastal sections and the Bordj El Kiffan corniche are 1.6 meters wider in total. The shared road spline drives both rendering and world queries; the road network count is unchanged. Car drive force no longer exceeds the traction limit when wheels spin, and aerodynamic downforce is assigned once per axle rather than counted twice in lateral loads. Both water shaders use a darker offshore blue, warmer turquoise near the coast, and retain surface ripples slightly farther into the distance. The Linux core and world-validation tests passed; this is not a device performance or exhaustive collision certification.
