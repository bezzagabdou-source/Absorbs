# CAMERA STRIKE 🎯

**An online AR laser-tag game for Android.** Open your phone camera, see the
real world, hold a neon sci-fi blaster at the bottom of the screen, and play
with friends in the same room — aim at a friend, pull the trigger, drain their
health on *their* phone, in real time.

> **Safety first:** play only with friends who joined your room. Never aim at
> strangers. Camera frames never leave your device — no recording, no upload,
> no streaming. Hits are energy effects and health bars, never blood.

---

## Status — milestone tracker

| # | Milestone | Status |
|---|-----------|--------|
| M1 | Project skeleton, Gradle + CMake, CI APK, camera preview, JNI bridge | ✅ delivered |
| M2 | Filament renderer, 12 glTF weapons over camera, training dummies, fire/ADS/reload + armory, gyro aim, direct APK release link | ✅ delivered |
| M3 | On-device person detection, hit-testing, effects + sound | ⬜ planned |
| M4 | Authoritative server, rooms, validated hits, two-phone play | ⬜ planned |
| M5 | Full UI, intro, HUD, settings, localization, tutorial | ⬜ planned |
| M6 | All weapons, modes, power-ups, progression, battle pass | ⬜ planned |
| M7 | Polish: effects, haptics, performance, anti-cheat, tests, store assets | ⬜ planned |

## Repository layout

```
camera-strike/
├── app/                        # Android app (Java) + native core (C++17)
│   ├── src/main/java/…         # UI, camera, permission flow, JNI bridge
│   ├── src/main/cpp/           # engine, weapon system, training range, Filament renderer
│   └── src/main/res/           # Arabic-default strings (ar/en/fr), neon theme
├── server/                     # M4: authoritative game server (C++/asio)
├── docs/                       # M5+: extra docs
├── README.md                   # this file
├── ARCHITECTURE.md             # how the pieces fit together
├── BUILD.md                    # how to build (phone-friendly guide inside)
├── DESIGN_SYSTEM.md            # UI tokens & motion rules
└── ASSET_LICENSES.md           # every asset + author + license
```

The Android project lives in this folder; GitHub Actions workflow files live
in the repository's `.github/workflows/`:

- `camera-strike-android.yml` — builds the APK/AAB on every push.
- `camera-strike-keystore.yml` — one-time release-signing key generator
  (runs entirely in the browser, no PC needed).

## Quick start (owner, no PC required)

1. Push a change (or open **Actions → Camera Strike Android → Run workflow**).
2. Wait for the green check → open the run → download the
   **CameraStrike-debug-APK** artifact.
3. Open the artifact ZIP on your phone, tap the APK, allow "install from
   unknown sources", play.

Full step-by-step (English + Arabic) is in [BUILD.md](BUILD.md).

## Design pillars

- **Real languages** — Java app layer, C++17 core (NDK + CMake), no game
  engines, no web views.
- **Privacy by construction** — the camera pipeline has no encode/save/upload
  path; detection results stay on device.
- **Healthy progression** — XP, missions, battle pass design; no pay-to-win,
  no real-money gambling mechanics.
- **Studio-grade feel** — reactive crosshair, gyro sway, procedural recoil,
  haptics, neon glassmorphism UI, full RTL (Arabic default).

---

## ملخّص بالعربية

**كاميرا سترايك** لعبة تصويب واقعية عبر الكاميرا: تفتح الكاميرا فترى
أصدقائك في الغرفة، وتسدّد عليهم شحنة طاقة — إصابتهم تُخصم من صحتهم على
هاتفهم مباشرة.

- **السلامة:** تُلعب فقط مع من انضّموا لغرفتك، ولا تُوجَّه نحو الغرباء.
  الصورة لا تغادر هاتفك أبداً.
- **التقنية:** جافا للواجهة، C++ للأداء العالي، فيليبمان (Filament) للرسومات،
  كاميرا CameraX، واكتشاف الأشخاص عبر MediaPipe داخل الجهاز.
- **البناء:** يجري تلقائياً على GitHub Actions — تحمل ملف APK من الهاتف
  مباشرة دون أي حاسوب. راجع [BUILD.md](BUILD.md).

## License

Source code: see repository license. Third-party assets: listed individually
in [ASSET_LICENSES.md](ASSET_LICENSES.md) — only CC0 / CC-BY / MIT /
Apache-2.0 assets are allowed in this project.
