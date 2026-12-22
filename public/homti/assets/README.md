# HOMTI — Street Football

Offline-oriented 5v5 Algerian street-football prototype with a real Three.js
WebGL scene, default Microsoft Rocketbox GLB characters (Kenney FBX fallback via
`?character=kenney`), a licensed PBR football, touch/keyboard controls, Arabic
RTL and French/English LTR UI, celebrations, a local profile/store and an
Android WebView shell.

## Run locally

```sh
npm ci
npm run homti:build
npm run homti:dev
```

The preview server binds to `0.0.0.0`; use the Arena live preview or the URL
printed by `scripts/serve-homti.mjs`. The deployable web build is written to
`public/homti/`; Android web assets are generated under
`homti/app/src/main/assets/www/` (ignored by Git).

For the explicitly experimental visual Jump preview, open `/?jump=1` and tap
**Test Jump**. `/?jump=0` or omitting the flag keeps the default Idle/Walk/Run
path and does not request the optional clip. This overlay has no physics or
scoring effect and retains the measured limitations in
`assets/docs/Rocketbox-Jump-Experimental.txt`.

## Controls

- **Move:** WASD / arrow keys or the touch joystick. Directions are screen-relative for either user team in close and broadcast cameras; normal and jockey movement share the same conversion.
- **Sprint:** Shift or the sprint button.
- **Shoot:** hold and release Space or the shoot button; hold longer for power. Stick aim and curve follow the same screen directions as movement.
- **Pass:** E or the pass button. Direction is latched when the button is pressed. A pass never changes the selected player; choose the receiver yourself from the squad bar or with SWITCH.
- **Chip:** L or the chip button.
- **Feint:** F (keyboard); it produces a bounded sidestep and a short close-control grace window.
- **Tackle:** Q or the tackle button.
- **Manual-only control:** one player is user-driven and the other four are AI. Passing, possession, proximity, restarts and AI utility never change `controlledId`.
- **Direct selection:** tap any button in the HUD squad bar, or press number keys 1–5. Large button labels show squad/key order; small labels retain the real shirt number and role. Every member of the five-player squad, including GK, can be selected explicitly.
- **Switch player:** C or the switch button cycles in fixed squad-button order (1 → 2 → 3 → 4 → 5 → 1), including GK and temporarily fallen players. A switch consumes that input frame so the old player cannot also pass or shoot.
- **Camera:** choose close/broadcast and adjust the live zoom slider in Settings. Countdown and restarts use the same stable playable camera.
- **Pause:** Escape / P or the pause button. Android back opens pause during a
  match and navigates back through menus.
- **Tactical debug:** F3 / Backquote or the HUD debug button. It shows control
  circles, foot–ball distance, possession, zones, passing lanes, predicted ball
  path, and both goalkeepers' reachability.
- **Experimental Jump (opt-in only):** add `?jump=1` to the URL, then tap the
  visible **Test Jump** button. It is a 3.95 s visual overlay with 120 ms fades,
  not an authoritative jump mechanic. Default/`?jump=0` play is unchanged.

See [TUNING.md](./TUNING.md) for the configuration map, native/fallback CCD
semantics, deterministic measurement protocol, and evidence limits.

## Simulation and rendering

- `Match.js` owns the authoritative 120 Hz simulation; `RenderInterpolator.js`
  samples pooled previous/current transforms for display without writing match
  state. The frame accumulator is bounded at ten fixed steps.
- `AI.js` provides role-weighted carrier decisions, support/marking, high forward
  containment, autonomous pressing and tackle starts. `Shooting.js` owns kick
  contact; `Match.js` resolves tackle capsule contact once, including clean
  tackle/foul and delayed free kicks.
- `BallPhysics.js` includes drag, gravity, spin/Magnus force, swept goal-frame
  collision and whole-ball boundary crossings. The 50 × 80 m pitch has distinct
  throw-in, corner and goal-kick restarts that preserve the live tactical shape. Its production path is the
  original C++17 core in `native/ball_physics.cpp`, compiled to WebAssembly and
  embedded locally; the JavaScript path is an explicitly labelled compatibility
  fallback, not a silent substitute.
- `Goalkeeper.js` predicts incoming balls, uses bounded dives and rolls one save
  attempt per threat. Fast incoming balls cannot be captured by generic
  possession logic.
- `Street.js` instances the real environment GLBs and the reviewed 32-panel PBR
  football, with embedded leather maps and a bundled Meshopt decoder. Its visual
  diameter is 1.18× the unchanged 0.22 m physics diameter for phone readability.
  Turf, markings, goals and street dressing derive from the same field bounds;
  road-tile footprints are excluded from the pitch. The scene also adds instanced
  shutters, roof water tanks, Arabic/French shop signs, awnings, laundry, wires,
  corner flags and an enlarged Algerian neighbourhood street. `AssetLoader.js`,
  `Skeleton.js` and `PlayerView.js` load and animate the selected real Rocketbox
  GLB or Kenney FBX character profile.

## Validation

```sh
npm run homti:verify-assets   # local SHA-256 manifest
npm run homti:test            # Node simulation/asset/UI/profile tests
npm run homti:stress          # manual-control/control/reception/shot/save/full-match/replay JSON gate
npm run homti:native          # reproducible C++17 -> Wasm (after native edits)
npm run homti:build           # web/PWA + Android assets + adaptive icons
npm run homti:smoke           # real Chromium WebGL/browser flow, Jump off
npm run homti:smoke-jump      # mobile-context opt-in Jump/touch/retrigger flow
npm run homti:offline         # settings, default offline match + on-demand Jump offline
npm run homti:verify-mirrors  # optional public-mirror byte comparison; needs gh
```

The full-match regressions in `tests/match-flow.test.js` run both an idle-user
set of quick matches and genuine AI-vs-AI matches; they are not forced-goal
smoke tests. The manual-control suite also plays live-AI matches for both user
teams and rejects any selection change through open play, goals and restarts.
`tests/direction-control.test.js` checks both teams against real camera bases,
all four stick directions, jockey movement, bounded 180° reversals, pass/shot
aim and charged-shot curve. Chromium also measures real joystick displacement
against the live camera and records model-root yaw during reversals.
`npm run homti:stress` additionally runs the isolated 1.5 m
close-control fixture, both-team manual-control matrix (real input/update/pass
possession path and fixed-order/direct selection), 100 reception/shot/save
scenarios, eight formation matches, and a repeated-seed replay pair; see
`TUNING.md` for metric definitions.
Browser screenshots and `browser-report.json` are written to the ignored
`homti/test-results/` directory. The offline browser test disables the network,
reloads the complete game from its service-worker cache, and starts a real match.
It also verifies that a first enabled online visit caches the optional Jump GLB
on demand and that the same enabled URL reloads offline; its report is
`offline-report.json`.

## Android

`homti/` contains the Gradle wrapper and an offline landscape WebView shell
(AGP/SDK configuration is in the Gradle files). `MainActivity.java` serves the
bundled files through `WebViewAssetLoader` at
`https://appassets.androidplatform.net/assets/www/index.html`. Service-worker
registration is deliberately disabled on that origin; the APK already contains
its assets offline. Adaptive launcher resources are generated for API 26+ and
legacy mipmap densities remain available.

Build on a machine with Java 17 and Android SDK 36:

```sh
npm run homti:android
```

Current release identity is **versionName 0.3.0 / versionCode 4**. Use the
existing `.github/workflows/homti-fixed-android.yml` workflow, which runs native
compilation, Node tests, build, Chromium smoke (including real CDP multi-touch,
screen-direction, pass/no-switch, direct-selection, football-material and
pitch-clearance checks), offline reload/play and `assembleDebug`, then uploads
the debug APK and screenshots. It publishes the separate tag
`homti-0-3-0-close-control` and asset `homti-0.3.0-close-control.apk`, so this
close-control/pitch release is not confused with the older `versionCode 3`
direction fix, `versionCode 2` manual-control build or `versionCode 1` rolling
build. An APK is not claimed until that workflow (or a local Android build)
actually succeeds and its actual aapt2 identity and packaged bytes are checked.

## Honest prototype limits

- Browser validation uses SwiftShader in the test environment; it is not a
  physical Android device performance or battery benchmark.
- The fifteen celebrations have selection/root-motion tests, but every
  celebration has not been visually reviewed on a device.
- Rig/clip loading is tested; universal shared-rig/mocap compliance is not
  independently certified.
- The opt-in experimental Jump still has up to 2.18 mm measured landing
  penetration and 35.90 m/s² measured 60 Hz runtime root acceleration. It is a
  visual-only preview, not production animation or gameplay acceptance; iPhone
  transition/performance review is still required.
- Audio uses synthesized effects and optional device speech. A prerecorded
  25-voice/300-lines-per-event commentary package, repeat/latency specification
  and three-reviewer listening QA are not complete.
- See `CREDITS.md` and `ASSETS_REPORT.md` for licences, exact mirror provenance
  and the limits of the official-ZIP comparison.
