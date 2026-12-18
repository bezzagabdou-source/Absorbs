# Sky Fury — QA record

## Automated checks
- GDScript parser (`gdtoolkit gdparse`): all gameplay and test scripts passed after the latest edits.
- Full original asset generation: passed; 162 files total / 493,536,972 bytes including manifest, or 161 payload files / 493,536,603 bytes excluding it. The validated full payload is present in the ignored project `assets/generated/` directory. See `FULL_ASSET_MANIFEST.json`.
- Native Linux GDExtension: compiled and linked successfully; `sky_fury_init` symbol is present. Editor/debug target separation is now in the build manifest, but runtime loading is still pending.
- GDScript parser: passed after the latest combat, touch, UI, and test edits. This is syntax validation only.
- Pending first Godot import/parser run, native runtime test, and AI-vs-AI full-fight selftest.

## Android/emulator checks
Pending Android SDK/emulator availability. No installation, launch, full-fight, screenshot, video, or soak result is claimed yet.

## Release verification
Pending CI APK artifact. Record APK SHA-256, signature certificate, ABI contents, asset size, and install result here when available.
