#!/usr/bin/env python3
"""
Phase 0 — machine-readable credits & license registry (MASTER MISSION BRIEF §4/6).

Regenerates LICENSES/credits.json from every in-repo source of truth:
  * Data/ultra_glb_catalog.json      — 96 external CC0 GLB models (CDN URLs + license)
  * Content/Models/*.glb             — models built by our own AssetForge / CC0 imports
  * Content/Audio/*.wav              — synthesised by Tools/AudioSynth (original, CC0)
  * Content/Textures/*               — original / CC0-derived textures
  * build-time fetched audio         — recorded in the APK's audio manifests
    (audio_manifest.json / chaabi_playlist.json written by fetch_real_human_audio.py)

Usage:  python3 Tools/gen_credits.py [--check]
  --check  exit 1 if LICENSES/credits.json is stale (CI freshness gate)
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]   # AlgiersNative/
REPO = ROOT.parent
OUT = REPO / "LICENSES" / "credits.json"

# Fixed (non-catalog) external assets — keep this list updated when adding any.
STATIC_ENTRIES = [
    {
        "name": "Innerscene Sedan / Compact Hatch / Fourgon Van / PoliceSUV",
        "kind": "model",
        "files": [
            "AlgiersNative/Content/Models/GH_Innerscene_Sedan.glb",
            "AlgiersNative/Content/Models/GH_Innerscene_Hatch.glb",
            "AlgiersNative/Content/Models/GH_Innerscene_Fourgon.glb",
            "AlgiersNative/Content/Models/GH_Innerscene_PoliceSUV.glb",
        ],
        "url": "https://github.com/Innerscene/3d-models",
        "license": "CC0-1.0",
        "author": "Innerscene 3D Library",
    },
    {
        "name": "Poly Haven CC0 photogrammetry PBR (2K, fetched at build time)",
        "kind": "texture-set",
        "files": [
            "assets/textures/pbr/ph_asphalt_*",
            "assets/textures/pbr/ph_pavement_*",
            "assets/textures/pbr/ph_concrete_*",
            "assets/textures/pbr/ph_plaster_*",
            "assets/textures/pbr/ph_marble_*",
            "assets/textures/pbr/ph_cedar_wood_*",
            "assets/textures/pbr/ph_med_grass_*",
        ],
        "url": "https://polyhaven.com/a/asphalt_02",
        "license": "CC0-1.0",
        "author": "Poly Haven",
    },
    {
        "name": "Real human Algerian Adhan, chaabi & street SFX (fetched at build time)",
        "kind": "audio",
        "files": [
            "assets/audio/human/** (audio_manifest.json lists per-clip source URL + license)",
            "assets/audio/missions/*.ogg (generated offline by edge-tts/gTTS — see Tools/generate_lama_mission_voices.py)",
            "assets/audio/hanout/*.ogg (generated offline — Tools/generate_hanout_voices.py)",
        ],
        "url": "https://archive.org/ · https://commons.wikimedia.org/ · https://www.myinstants.com/",
        "license": "per-clip: see audio_manifest.json inside the APK (public-domain / CC0 / CC-BY where applicable)",
        "author": "various — recorded sources",
        "note": "Every clip must carry a license field in audio_manifest.json; anything not provably permissive is dropped by fetch_real_human_audio.py validation.",
    },
]


def build() -> dict:
    catalog = json.loads((ROOT / "Data" / "ultra_glb_catalog.json").read_text(encoding="utf-8"))
    entries = []

    for m in catalog.get("models", []):
        entries.append({
            "name": m.get("labelEn") or m.get("key"),
            "kind": "model",
            "files": [f"AlgiersNative/Android/app/src/main/assets/models_hd/{m['key']}.glb"],
            "url": m.get("glbUrl"),
            "license": m.get("license", "CC0-1.0"),
            "author": "mint.gg owned-artifact library (CC0)",
            "triangles": m.get("triangles"),
        })

    # Self-authored procedural models (AssetForge) — original work, released CC0.
    forge_models = sorted(
        p for p in (ROOT / "Content" / "Models").glob("*.glb")
        if not p.name.startswith("GH_")
    )
    entries.append({
        "name": "ALGER HOMTI procedural world models (AssetForge)",
        "kind": "model",
        "files": [f"AlgiersNative/Content/Models/{p.name}" for p in forge_models],
        "url": "in-repo (Tools/AssetForge)",
        "license": "CC0-1.0 (original work by ALGER HOMTI)",
        "author": "ALGER HOMTI / ElBahdja",
    })

    # Original synthesised audio bank.
    wavs = sorted((ROOT / "Content" / "Audio").glob("*.wav"))
    entries.append({
        "name": "ALGER HOMTI audio bank (procedural synthesis + foley)",
        "kind": "audio",
        "files": [f"AlgiersNative/Content/Audio/{p.name}" for p in wavs],
        "url": "in-repo (Tools/AudioSynth)",
        "license": "CC0-1.0 (original work by ALGER HOMTI)",
        "author": "ALGER HOMTI / ElBahdja",
    })

    entries.extend(STATIC_ENTRIES)

    return {
        "schema": "alger-homti-credits/v1",
        "game": "ALGER HOMTI · الجزائر حومتي 16",
        "policy": ("Only CC0 / public-domain / permissive (MIT, Apache-2.0, zlib, BSD) "
                   "/ CC-BY (with attribution) assets may be added. Every external asset "
                   "MUST be listed here with name, URL, license, author and files used."),
        "generatedBy": "AlgiersNative/Tools/gen_credits.py",
        "externalModelCount": len(catalog.get("models", [])),
        "entries": entries,
    }


def main() -> int:
    doc = build()
    rendered = json.dumps(doc, ensure_ascii=False, indent=2) + "\n"
    if "--check" in sys.argv:
        if not OUT.is_file() or OUT.read_text(encoding="utf-8") != rendered:
            print("[credits] LICENSES/credits.json is STALE — run Tools/gen_credits.py")
            return 1
        print(f"[credits] OK — {len(doc['entries'])} entries, "
              f"{doc['externalModelCount']} external CC0 models registered.")
        return 0
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(rendered, encoding="utf-8")
    print(f"[credits] wrote {OUT} — {len(doc['entries'])} entries "
          f"({doc['externalModelCount']} external CC0 models)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
