#!/usr/bin/env python3
"""Validate Sky Fury's generated content without treating quick mode as a release."""
from __future__ import annotations

import argparse
import json
import wave
from pathlib import Path

from PIL import Image


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--assets", default=str(Path(__file__).resolve().parents[1] / "assets" / "generated"))
    parser.add_argument("--require-full", action="store_true")
    args = parser.parse_args()
    root = Path(args.assets)
    errors: list[str] = []
    manifest_path = root / "manifest.json"
    if not manifest_path.is_file():
        raise SystemExit(f"Missing manifest: {manifest_path}")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    payload = [p for p in root.rglob("*") if p.is_file() and p.name != "manifest.json"]
    total = sum(p.stat().st_size for p in payload)
    if manifest.get("files") != len(payload):
        errors.append(f"Manifest file count {manifest.get('files')} does not match payload {len(payload)}")
    if manifest.get("bytes") != total:
        errors.append(f"Manifest byte count {manifest.get('bytes')} does not match payload {total}")
    if args.require_full and manifest.get("quick") is not False:
        errors.append("Release assets must not be marked quick")
    if args.require_full and total < 300_000_000:
        errors.append(f"Full content is only {total} bytes; 300000000 required")
    fighters_path = root / "fighters.json"
    fighters = json.loads(fighters_path.read_text(encoding="utf-8"))["fighters"]
    if len(fighters) != 6:
        errors.append(f"Expected six fighters, found {len(fighters)}")
    for fighter in fighters:
        if len(fighter.get("forms", [])) != 4:
            errors.append(f"{fighter.get('id')}: expected four forms")
        if len(fighter.get("combo", [])) != 8:
            errors.append(f"{fighter.get('id')}: expected eight combo steps")
    png_count = 0
    for path in root.rglob("*.png"):
        try:
            with Image.open(path) as image:
                image.verify()
            png_count += 1
        except Exception as exc:  # Pillow includes format-specific exceptions.
            errors.append(f"Invalid PNG {path.relative_to(root)}: {exc}")
    wav_count = 0
    for path in root.rglob("*.wav"):
        try:
            with wave.open(str(path), "rb") as audio:
                if audio.getnframes() <= 0 or audio.getframerate() <= 0:
                    errors.append(f"Empty/invalid WAV {path.relative_to(root)}")
                audio.readframes(min(16, audio.getnframes()))
            wav_count += 1
        except Exception as exc:
            errors.append(f"Invalid WAV {path.relative_to(root)}: {exc}")
    if png_count == 0 or wav_count == 0:
        errors.append("No PNG or WAV content found")
    if args.require_full:
        expected = {"payload_files": 161, "png_files": 139, "wav_files": 20}
        actual = {"payload_files": len(payload), "png_files": png_count, "wav_files": wav_count}
        for key, expected_count in expected.items():
            if actual[key] != expected_count:
                errors.append(f"Full asset {key} is {actual[key]}, expected {expected_count}")
    report = {
        "passed": not errors,
        "quick": manifest.get("quick"),
        "payload_files": len(payload),
        "payload_bytes": total,
        "fighters": len(fighters),
        "png_files": png_count,
        "wav_files": wav_count,
        "errors": errors,
    }
    print(json.dumps(report, indent=2))
    if errors:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
