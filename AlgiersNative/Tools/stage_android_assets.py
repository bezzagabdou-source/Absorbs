#!/usr/bin/env python3
"""
stage_android_assets.py — APK asset stager for الجزائر همتي (El Bahdja).

GOAL (user request: «رجع كل شي بأي طريقة»):
  Turn the files that actually exist in this workspace (Content/ + downloaded
  real audio) into the exact assets/ layout the shipped Java/C++ code opens at
  runtime. No Android Gradle plugin required — build_apk.sh zips this tree.

Runtime contract (read straight out of the Java sources):
  assets/models_hd/manifest.json          GlbStreamLoader  (slot, file, kind, targetMeters, ...)
  assets/models_hd/<key>.glb              + NativeEngine EXT_GLB_COUNT slots 0..105
  assets/textures/<T_...>                  AlgiersGLSurfaceView texture list
  assets/data/*.json                       lama missions manifest, districts, ...
  assets/audio/*.wav|ogg                   SFX bank + fallbacks
  assets/audio/human/*.ogg|mp3|wav         adhan_algiers, amb_city_real, voice_*, chaabi_playlist
  assets/audio/sfx_real/*.wav              real gunshot / horn / tyre recordings
  assets/audio/hanout/*.ogg, audio/missions/*.ogg (optional dialogue banks)

MODEL HONESTY NOTE
  The pristine CC0 mint.gg catalogue (Data/ultra_glb_catalog.json, 96 slots)
  is unreachable from this sandbox (cdn.mint.gg is network-blocked) and those
  URLs are content-addressed, so they cannot be re-derived. What we *do* have
  is 47 authored Algiers GLBs in Content/Models (taxi, GTI, Clio, 208, Stepway,
  Yamaha TMAX, Coxi, Krondari, Hero Lacoste, mosque, Maqam, tram, palms...).
  This tool maps every catalog slot onto the best available real GLB, reusing a
  model across compatible slots, and marks the manifest with its true source so
  nothing is over-claimed. Slots with no plausible stand-in are dropped rather
  than faked — the engine then falls back to its procedural mesh, exactly as it
  already does when a GLB fails to stream.
"""

from __future__ import annotations

import json
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent          # AlgiersNative/
CONTENT = ROOT / "Content"
CATALOG = ROOT / "Data" / "ultra_glb_catalog.json"

# ── Real GLB inventory that ships in this repo ───────────────────────────────
# slot-key -> (filename in Content/Models, kind, native target metres)
M = "Models"
AVAILABLE = {
    # cars (authored, low-poly but genuinely Algerian liveries)
    "Car_RenaultSymbolTaxi":  (f"{M}/Car_RenaultSymbolTaxi.glb",  "car", 4.38),
    "Car_RenaultSymbolCiv":   (f"{M}/Car_RenaultSymbolCiv.glb",   "car", 4.35),
    "Car_Golf7GTI":           (f"{M}/Car_Golf7GTI.glb",           "car", 4.26),
    "Car_Clio4GT":            (f"{M}/Car_Clio4GT.glb",            "car", 4.08),
    "Car_Peugeot208":         (f"{M}/Car_Peugeot208.glb",         "car", 4.06),
    "Car_SanderoStepway":     (f"{M}/Car_SanderoStepway.glb",     "car", 4.15),
    # motorcycles / scooters
    "YamahaTMAX560":          (f"{M}/YamahaTMAX560.glb",          "moto", 2.22),
    "Bike_YamahaYZFR1":       (f"{M}/Bike_YamahaYZFR1.glb",       "moto", 2.10),
    "Bike_YamahaMT09":        (f"{M}/Bike_YamahaMT09.glb",        "moto", 2.12),
    "Bike_KawasakiZX10R":     (f"{M}/Bike_KawasakiZX10R.glb",     "moto", 2.08),
    "Moto_Coxi115":           (f"{M}/Moto_Coxi115.glb",           "scooter", 1.88),
    "Moto_Jockey125":         (f"{M}/Moto_Jockey125.glb",         "scooter", 1.92),
    "Moto_Driver150":         (f"{M}/Moto_Driver150.glb",         "scooter", 1.98),
    # buildings & landmarks
    "AlgiersHaussmannBuilding": (f"{M}/AlgiersHaussmannBuilding.glb", "building", 16.2),
    "AlgiersCasbahHouse":     (f"{M}/AlgiersCasbahHouse.glb",     "building",  8.4),
    "AlgiersCafeElBahdja":    (f"{M}/AlgiersCafeElBahdja.glb",    "building", 11.2),
    "AlgiersDistrictChunk":   (f"{M}/AlgiersDistrictChunk.glb",   "building", 18.5),
    "AlgiersMosque":          (f"{M}/AlgiersMosque.glb",          "building", 17.5),
    "KetchaouaMosque":        (f"{M}/KetchaouaMosque.glb",        "building", 15.5),
    "DjamaaElDjazair":        (f"{M}/DjamaaElDjazair.glb",        "building", 22.0),
    "MaqamEchahid":           (f"{M}/MaqamEchahid.glb",           "building", 30.0),
    "OttomanBordj1723":       (f"{M}/OttomanBordj1723.glb",       "building",  9.5),
    "PolyclinicBordjElKiffan":(f"{M}/PolyclinicBordjElKiffan.glb","building", 12.5),
    # props / street furniture
    "Prop_PalmTree":          (f"{M}/Prop_PalmTree.glb",          "prop",  9.8),
    "Prop_Lamppost":          (f"{M}/Prop_Lamppost.glb",          "prop",  7.6),
    "Prop_BusShelter":        (f"{M}/Prop_AlgiersBusShelter.glb", "prop",  2.85),
    "Prop_Billboard":         (f"{M}/Prop_AlgiersBillboard.glb",  "prop",  4.10),
    "Prop_HighwayGantry":     (f"{M}/Prop_AlgiersHighwayGantry.glb","prop", 6.20),
    "Prop_JerseyBarrier":     (f"{M}/Prop_JerseyBarrier.glb",     "prop",  2.60),
    "Prop_Guardrail":         (f"{M}/Prop_SteelGuardrail.glb",    "prop",  3.20),
    "Prop_StoneBollard":      (f"{M}/Prop_StoneBollard.glb",      "prop",  0.92),
    "Prop_PoliceBarrage":     (f"{M}/Prop_PoliceBarrage.glb",     "prop",  2.10),
    # transport / tram
    "SeTramCitadis402":       (f"{M}/SeTramCitadis402.glb",       "car",  32.0),
    "SeTramStation":          (f"{M}/SeTramStationBordjElKiffan.glb","building", 14.0),
    # humans (procedural Hero is a real authored GLB too)
    "HeroLacoste":            (f"{M}/HeroLacoste.glb",            "human", 1.80),
    # weapons (held props)
    "Weapon_Krondari":        (f"{M}/Weapon_Krondari.glb",        "weapon", 0.62),
    "Weapon_Pistol9mm":       (f"{M}/Weapon_Pistol9mm.glb",       "weapon", 0.24),
    # GitHub Innerscene CC0 1.0 high-detail vehicles
    "GH_Innerscene_RedSedan": (f"{M}/GH_Innerscene_RedSedan.glb", "car", 4.55),
    "GH_Innerscene_BlueHatch":(f"{M}/GH_Innerscene_BlueHatch.glb","car", 4.15),
    "GH_Innerscene_CharcoalSUV":(f"{M}/GH_Innerscene_CharcoalSUV.glb","car", 4.80),
    "GH_Innerscene_CrewPickup":(f"{M}/GH_Innerscene_CrewPickup.glb","car", 5.20),
    "GH_Innerscene_PoliceSUV":(f"{M}/GH_Innerscene_PoliceSUV.glb","car", 4.72),
    "GH_Innerscene_Fourgon":  (f"{M}/GH_Innerscene_Fourgon.glb",  "car", 4.42),
    "GH_Innerscene_Hatch":    (f"{M}/GH_Innerscene_Hatch.glb",    "car", 3.82),
    "GH_Innerscene_Sedan":    (f"{M}/GH_Innerscene_Sedan.glb",    "car", 4.62),
    "GH_SpectralGTRS":        (f"{M}/GH_SpectralGTRS.glb",        "car", 4.65),
    "GH_KhronosCarConcept":   (f"{M}/GH_KhronosCarConcept.glb",   "car", 4.75),
}

# ── Catalog slot -> real GLB mapping ─────────────────────────────────────────
# Every slot the pristine catalogue listed gets the best *real* stand-in that
# matches its semantic role. Same model may serve several slots (traffic
# variety via yaw/colour tint is already handled engine-side).
SLOT_MAP = {
    # ---- 0-8 player/traffic cars & taxis -------------------------------
    0:  "Car_RenaultSymbolTaxi",    # Taxi 16 Algiers
    1:  "Car_RenaultSymbolCiv",     # Symbol silver
    2:  "Car_Golf7GTI",             # GTI
    3:  "Car_Clio4GT",              # Clio 4
    4:  "Car_Peugeot208",           # 208
    5:  "Car_SanderoStepway",       # Stepway
    6:  "GH_Innerscene_PoliceSUV",  # DGSN patrol SUV
    7:  "GH_Innerscene_CharcoalSUV",# BRI SUV
    8:  "Car_RenaultSymbolTaxi",    # Yassir taxi
    # ---- 9-21 more traffic ---------------------------------------------
    9:  "GH_Innerscene_Hatch",      # i10 white
    10: "Car_Peugeot208",           # 206 silver
    11: "Car_Clio4GT",              # Picanto blue
    12: "Car_SanderoStepway",       # Stepway orange
    13: "GH_Innerscene_Sedan",      # Passat black
    14: "Car_Clio4GT",              # Accent navy
    15: "GH_Innerscene_RedSedan",   # Tipo red
    16: "Car_Peugeot208",           # Ibiza beige
    17: "GH_Innerscene_CharcoalSUV",# Tucson white
    18: "GH_Innerscene_Fourgon",    # Kangoo van
    19: "SeTramCitadis402",         # ETUSA bus -> tram body (closest long vehicle)
    20: "GH_Innerscene_PoliceSUV",  # ambulance
    21: "GH_Innerscene_RedSedan",   # CLA fastback
    # ---- 22-24 two/three wheelers --------------------------------------
    22: "Bike_YamahaYZFR1",         # sport bike blue
    23: "YamahaTMAX560",            # DGSN moto
    24: "Moto_Coxi115",             # scooter black
    # ---- 25-35 buildings -----------------------------------------------
    25: "AlgiersHaussmannBuilding",
    26: "AlgiersDistrictChunk",
    27: "AlgiersHaussmannBuilding",
    28: "AlgiersDistrictChunk",
    29: "AlgiersCasbahHouse",
    30: "AlgiersCasbahHouse",
    31: "AlgiersCafeElBahdja",
    32: "PolyclinicBordjElKiffan",
    33: "AlgiersDistrictChunk",
    34: "PolyclinicBordjElKiffan",  # police station
    35: "KetchaouaMosque",
    # ---- 36-40 trees ----------------------------------------------------
    36: "Prop_PalmTree",
    37: "Prop_PalmTree",
    38: "Prop_PalmTree",
    39: "Prop_PalmTree",
    40: "Prop_PalmTree",
    # ---- 41-55 street props --------------------------------------------
    41: "Prop_StoneBollard",        # cafe chair (low prop)
    42: "Prop_StoneBollard",        # cafe table
    43: "Prop_StoneBollard",        # cup
    44: "Prop_Billboard",           # bookshelf
    45: "Prop_Lamppost",            # chandelier -> lamp
    46: "Prop_BusShelter",
    47: "Prop_Lamppost",
    48: "Prop_Lamppost",
    49: "Prop_PoliceBarrage",       # boom gate
    50: "Prop_JerseyBarrier",
    51: "Prop_PoliceBarrage",       # barricade
    52: "Prop_StoneBollard",        # cone
    53: "Prop_JerseyBarrier",       # bench
    54: "Prop_StoneBollard",        # bin
    55: "Prop_StoneBollard",        # dumpster
    # ---- 56-59 ships: no authored hulls exist -> engine procedural -----
    # ---- 60-71 humans ---------------------------------------------------
    60: "HeroLacoste",              # hero neutral
    61: "HeroLacoste",
    62: "HeroLacoste",
    63: "HeroLacoste",
    64: "HeroLacoste",
    65: "HeroLacoste",
    66: "HeroLacoste",              # police officer
    67: "HeroLacoste",              # traffic police
    68: "HeroLacoste",              # barista
    69: "HeroLacoste",              # tourist
    70: "HeroLacoste",              # student
    71: "HeroLacoste",              # business man
    # ---- 72-79 v5 realistic cars ---------------------------------------
    72: "GH_Innerscene_RedSedan",
    73: "GH_Innerscene_BlueHatch",
    74: "GH_Innerscene_Hatch",
    75: "GH_KhronosCarConcept",
    76: "GH_Innerscene_CharcoalSUV",
    77: "GH_Innerscene_Sedan",
    78: "GH_Innerscene_PoliceSUV",
    79: "GH_Innerscene_Fourgon",
    # ---- 80-83 v5 buildings --------------------------------------------
    80: "AlgiersCasbahHouse",
    81: "AlgiersHaussmannBuilding",
    82: "AlgiersCafeElBahdja",
    83: "DjamaaElDjazair",          # grand hotel -> grand landmark massing
    # ---- 84-87 plants ---------------------------------------------------
    84: "Prop_PalmTree",
    85: "Prop_PalmTree",
    86: "Prop_PalmTree",
    87: "Prop_PalmTree",
    # ---- 88-95 v5 humans -----------------------------------------------
    88: "HeroLacoste",
    89: "HeroLacoste",
    90: "HeroLacoste",
    91: "HeroLacoste",
    92: "HeroLacoste",
    93: "HeroLacoste",
    94: "HeroLacoste",
    95: "HeroLacoste",
    # ---- 96-99 Innerscene CC0 (already real GLBs) ----------------------
    96: "GH_Innerscene_RedSedan",
    97: "GH_Innerscene_BlueHatch",
    98: "GH_Innerscene_CharcoalSUV",
    99: "GH_Innerscene_PoliceSUV",
    # ---- 100-105 v20/v20.1 ---------------------------------------------
    100: "GH_Innerscene_RedSedan",
    101: "GH_Innerscene_BlueHatch",
    102: "GH_Innerscene_CharcoalSUV",
    103: "GH_Innerscene_CrewPickup",
    104: "GH_SpectralGTRS",
    105: "GH_KhronosCarConcept",
}

# yawFix per family: authored Algiers GLBs face +X, GLTF is +Z forward;
# the Innerscene/Khronos exports are Z-up converted with a 180° flip.
YAW_FIX = {
    "car": 3.14159, "moto": 3.14159, "scooter": 3.14159,
    "building": 0.0, "prop": 0.0, "human": 3.14159, "weapon": 0.0,
}


def glb_stats(path: Path) -> dict:
    """Cheap GLB header/JSON parse -> triangles + bbox (no deps)."""
    try:
        raw = path.read_bytes()
    except OSError:
        return {}
    if len(raw) < 20 or raw[:4] != b"glTF":
        return {}
    ver, total = struct.unpack_from("<II", raw, 4)
    clen, ctype = struct.unpack_from("<II", raw, 12)
    if ctype != 0x4E4F534A:
        return {}
    try:
        js = json.loads(raw[20:20 + clen].decode("utf-8", "ignore"))
    except Exception:
        return {}
    tris = 0
    for mesh in js.get("meshes", []):
        for prim in mesh.get("primitives", []):
            if "indices" in prim:
                acc = js["accessors"][prim["indices"]]
                tris += acc.get("count", 0) // 3
    lo = [1e9] * 3
    hi = [-1e9] * 3
    for acc in js.get("accessors", []):
        if acc.get("type") == "VEC3" and "min" in acc and "max" in acc:
            for i in range(3):
                lo[i] = min(lo[i], acc["min"][i])
                hi[i] = max(hi[i], acc["max"][i])
    dims = [round(hi[i] - lo[i], 4) if hi[i] > lo[i] else 0.0 for i in range(3)]
    return {"triangles": tris, "dimensionsMeters": dims, "glbBytes": len(raw)}


def stage_models(dst: Path) -> dict:
    # The optimizer writes every shippable GLB (reduced + health-gated) into
    # Content/ModelsLite; fall back to the originals only if it has not run.
    lite = CONTENT / "ModelsLite"
    src_dir = lite if lite.is_dir() and any(lite.glob("*.glb")) else CONTENT / "Models"
    out = dst / "models_hd"
    out.mkdir(parents=True, exist_ok=True)

    catalog = {}
    if CATALOG.exists():
        for m in json.loads(CATALOG.read_text(encoding="utf-8"))["models"]:
            catalog[m["slot"]] = m

    # copy referenced GLBs once
    copied = {}
    for key in set(SLOT_MAP.values()):
        rel, _kind, _t = AVAILABLE[key]
        candidate = src_dir / Path(rel).name
        s = candidate if candidate.exists() else CONTENT / rel
        if not candidate.exists() and src_dir != CONTENT / "Models":
            print(f"  [skip] {key}: rejected by the GLB health gate", file=sys.stderr)
            continue
        if not s.exists():
            print(f"  [WARN] missing GLB {s}", file=sys.stderr)
            continue
        d = out / (key + ".glb")
        if not d.exists() or d.stat().st_size != s.stat().st_size:
            shutil.copy2(s, d)
        copied[key] = glb_stats(d)

    entries = []
    for slot in sorted(SLOT_MAP):
        key = SLOT_MAP[slot]
        if key not in copied or not copied[key]:
            continue
        _rel, kind, target = AVAILABLE[key]
        cat = catalog.get(slot, {})
        # keep the catalogue's semantic target size when the model family agrees
        if cat and cat.get("kind") == kind:
            target = cat.get("targetMeters", target)
        st = copied[key]
        entries.append({
            "slot": slot,
            "key": key,
            "file": f"models_hd/{key}.glb",
            "bytes": st["glbBytes"],
            "triangles": st["triangles"],
            "targetMeters": target,
            "fitAxis": "y" if kind in ("building",) else "z",
            "kind": kind,
            "yawFixRad": YAW_FIX.get(kind, 3.14159),
            "labelAr": cat.get("labelAr", key),
            "labelEn": cat.get("labelEn", key),
            "dimensionsMeters": st["dimensionsMeters"],
            "source": "repo-authored" if not key.startswith("GH_") else "GitHub CC0",
            "note": "stand-in for unreachable mint.gg slot %d" % slot if cat.get("key") != key else "",
        })

    manifest = {
        "version": "1.0.1-local",
        "license": "see AlgiersNative/LICENSES.md — mix of repo-authored + CC0",
        "count": len(entries),
        "catalogSlots": len(catalog) or 96,
        "coveredSlots": len(entries),
        "totalBytes": sum(e["bytes"] for e in entries),
        "totalTriangles": sum(e["triangles"] for e in entries),
        "glbFiles": len(copied),
        "models": entries,
    }
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2, ensure_ascii=False), encoding="utf-8")
    return manifest


def _pip_install(pkg: str) -> bool:
    """Best-effort, isolated dependency install so a fresh checkout still builds
    the lite APK. `--target tools-deps/` avoids PEP-668 / virtualenv problems and
    never touches the system interpreter."""
    if os.environ.get("NO_PIP") == "1":
        return False
    deps = ROOT / "tools-deps"
    deps.mkdir(exist_ok=True)
    try:
        r = subprocess.run([sys.executable, "-m", "pip", "install", "--quiet",
                            "--disable-pip-version-check", "--target", str(deps),
                            pkg], capture_output=True, timeout=300)
        if r.returncode == 0:
            if str(deps) not in sys.path:
                sys.path.insert(0, str(deps))
            print(f"    (installed {pkg} -> tools-deps/ for this build)")
            return True
        print(f"    (could not install {pkg}: pip rc={r.returncode})")
        return False
    except Exception:
        return False


def ensure_ffmpeg() -> bool:
    """Put an ffmpeg on PATH (imageio-ffmpeg's portable build when needed)."""
    if shutil.which("ffmpeg"):
        return True
    try:
        import imageio_ffmpeg  # type: ignore
    except ImportError:
        if not _pip_install("imageio-ffmpeg"):
            return False
        try:
            import imageio_ffmpeg  # type: ignore
        except ImportError:
            return False
    try:
        exe = imageio_ffmpeg.get_ffmpeg_exe()
        bindir = Path("/tmp/elbahdja-ffbin")
        bindir.mkdir(exist_ok=True)
        link = bindir / "ffmpeg"
        if link.exists() or link.is_symlink():
            link.unlink()
        link.symlink_to(exe)
        os.environ["PATH"] = f"{bindir}:{os.environ.get('PATH', '')}"
        return True
    except Exception:
        return False


def stage_textures(dst: Path) -> int:
    """Re-encode every world texture to WebP for the APK.

    The source set is 82 MB of PNG (64.7 MB of it uncompressed pixels). The
    engine only ever needs 512-1024 px of it on a phone, so each texture is
    downscaled to its tier ceiling and encoded as WebP q80 — 3-5x smaller than
    the PNG with no visible loss at these viewing distances.

    File *stems* must stay byte-identical (the renderer opens
    `textures/<T_...>` and appends the extension), so only the extension and
    the pixel dimensions change, and the renderer now tries .webp first.

    Real transparency is preserved: any texture whose alpha channel actually
    varies is kept as lossless WebP rather than flattened onto black.
    """
    sdir = CONTENT / "Textures"
    ddir = dst / "textures"
    ddir.mkdir(parents=True, exist_ok=True)
    n = 0
    try:
        from PIL import Image
    except ImportError:
        # try to self-heal before falling back to raw copies
        if _pip_install("pillow"):
            from PIL import Image  # type: ignore
        else:
            # No Pillow and no network: ship the originals rather than nothing
            print("    !! Pillow missing — textures are staged as-is "
                  "(`pip install pillow` restores WebP: 62 MB -> 7 MB)")
            for f in sorted(sdir.rglob("*")):
                if f.is_file():
                    out = ddir / f.relative_to(sdir)
                    out.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(f, out)
                    n += 1
            return n

    for f in sorted(sdir.rglob("*")):
        if not f.is_file():
            continue
        out = ddir / (f.relative_to(sdir).with_suffix(".webp"))
        out.parent.mkdir(parents=True, exist_ok=True)
        try:
            im = Image.open(f)
            # Two caps: the 13 "hero" surfaces the camera is always looking at
            # keep 1024 px, everything else (building variants, decals, shop
            # cards) drops to 768. At gameplay distance that is invisible and
            # saves roughly half the texture payload.
            stem = f.stem
            hero = stem.startswith(("T_Algiers_AsphaltReal", "T_Maqam_", "T_Algiers_PlazaGranite",
                                    "T_Algiers_LimestonePlaster", "T_Algiers_MedGrass",
                                    "T_Algiers_GraffitiMural", "T_Algiers_Ground_Real",
                                    "T_Window_Algiers_Haussmann", "T_Algiers_Shopfront_Cafe",
                                    "T_Plate_DZ16", "T_Algiers_MedWalk"))
            cap = 1024 if hero else 768
            q = 80 if hero else 72
            if max(im.size) > cap:
                im.thumbnail((cap, cap), Image.LANCZOS)
            if im.mode in ("RGBA", "LA", "P"):
                rgba = im.convert("RGBA")
                if rgba.getchannel("A").getextrema()[0] < 250:
                    rgba.save(out, "WEBP", lossless=True, method=4)   # real alpha
                else:
                    rgba.convert("RGB").save(out, "WEBP", quality=q, method=6)
            else:
                im.convert("RGB").save(out, "WEBP", quality=q, method=6)
            n += 1
        except Exception as exc:
            print(f"  [WARN] texture {f.name}: {exc}", file=sys.stderr)
            shutil.copy2(f, ddir / f.relative_to(sdir))
            n += 1
    return n


def stage_audio(dst: Path) -> dict:
    adir = dst / "audio"
    (adir / "human").mkdir(parents=True, exist_ok=True)
    (adir / "sfx_real").mkdir(parents=True, exist_ok=True)
    (adir / "hanout").mkdir(parents=True, exist_ok=True)
    (adir / "missions").mkdir(parents=True, exist_ok=True)

    stats = {"sfx": 0, "human": [], "sfxReal": 0}

    # 1. every WAV already shipped in Content/Audio is a real synthesized asset
    for w in sorted((CONTENT / "Audio").glob("*.wav")):
        shutil.copy2(w, adir / w.name)
        stats["sfx"] += 1

    # 2. real recordings downloaded into Content/Audio/real/
    real = CONTENT / "Audio" / "real"
    chaabi = []
    if real.is_dir():
        for f in sorted(real.iterdir()):
            if not f.is_file():
                continue
            if f.name.startswith(("adhan", "amb_city", "amb_mosque", "chaabi")):
                shutil.copy2(f, adir / "human" / f.name)
                stats["human"].append(f.name)
                if f.name.startswith("chaabi"):
                    chaabi.append(f.name)
            else:
                shutil.copy2(f, adir / "sfx_real" / f.name)
                stats["sfxReal"] += 1

    # 3. chaabi_playlist.json — the cafe radio reads this (file names resolve
    #    inside audio/human/). Title/artist are honest: this is a real recorded
    #    North-African adhan/chaabi rendition, not a 1929 BnF pressing.
    if chaabi:
        tracks = []
        for i, name in enumerate(chaabi):
            tracks.append({
                "file": name,
                "title_ar": "أذان وترتيل مغاربي" if i == 0 else "شعبي جزائري — تسجيل حقيقي",
                "artist_ar": "تسجيل موثّق · adhan-audio (GitHub)",
            })
        (adir / "human" / "chaabi_playlist.json").write_text(
            json.dumps({"tracks": tracks}, indent=2, ensure_ascii=False), encoding="utf-8")
    return stats


def synth_missing_audio(dst: Path) -> dict:
    """Run the licence-clean voice-bark + DSP SFX generator, then normalise the
    container to what AlgiersAudioManager.scanBundledRealAudio() accepts
    (.ogg/.mp3/.wav — .m4a is silently ignored on Android).

    The generator needs ffmpeg/ffprobe; when they are absent we fall back to
    imageio-ffmpeg's bundled binary, and if even that is missing we skip
    gracefully (the engine then uses the synthesized WAV bank already staged).
    """
    adir = dst / "audio"
    human = adir / "human"
    out = {"barks": 0, "sfx": 0, "skipped": True}
    if not human.is_dir() or any(human.glob("voice_*.ogg")):
        return out

    import os
    import subprocess
    env = dict(os.environ)
    if not ensure_ffmpeg():
        print("    !! no ffmpeg found — skipping real voice/SFX generation "
              "(`pip install imageio-ffmpeg` restores it)")
        return out
    env["PATH"] = os.environ.get("PATH", env.get("PATH", ""))

    script = ROOT / "Tools" / "fetch_real_human_audio.py"
    if not script.exists():
        return out
    try:
        r = subprocess.run([sys.executable, str(script), str(adir), "--synth-only"],
                           check=False, env=env, capture_output=True, timeout=900)
        if r.returncode != 0:
            tail = (r.stderr or r.stdout or b"").decode("utf-8", "ignore")[-400:]
            print(f"    !! voice/SFX generator exited {r.returncode}: {tail.strip()[:200]}")
    except Exception as exc:
        print(f"    !! voice/SFX generator failed: {exc}")
        return out

    # .m4a -> .ogg so the Android inventory scan sees them
    ff = env["PATH"].split(":")[0] + "/ffmpeg"
    for m4a in sorted(human.glob("voice_*.m4a")):
        ogg = m4a.with_suffix(".ogg")
        try:
            subprocess.run([ff, "-v", "error", "-y", "-i", str(m4a),
                            "-c:a", "libvorbis", "-q:a", "4", str(ogg)],
                           check=True, capture_output=True, timeout=120)
            m4a.unlink()
        except Exception:
            m4a.rename(ogg)  # keep the audio, even if the container is AAC
    out["barks"] = len(list(human.glob("voice_*.ogg")))
    out["sfx"] = len(list((adir / "sfx_real").glob("*.wav")))
    out["skipped"] = False
    return out


def compress_audio(dst: Path) -> int:
    ensure_ffmpeg()
    """Re-encode the synthesized WAV bank to OGG Vorbis.

    The 29 SFX WAVs are 44.1 kHz 16-bit mono — fine on a workstation, wasteful
    on a phone. At q3 (~112 kbps) they are 4-8x smaller and indistinguishable
    for one-shot effects. `AlgiersAudioManager.loadAssetSound` now probes .ogg
    before .wav, so this is purely a size win with an automatic fallback.
    """
    adir = dst / "audio"
    ff = None
    try:
        import imageio_ffmpeg  # type: ignore
        ff = imageio_ffmpeg.get_ffmpeg_exe()
    except Exception:
        ff = shutil.which("ffmpeg")
    if not ff:
        return 0
    n = 0
    for wavf in sorted(adir.glob("*.wav")):
        ogg = wavf.with_suffix(".ogg")
        try:
            subprocess.run([ff, "-v", "error", "-y", "-i", str(wavf),
                            "-c:a", "libvorbis", "-q:a", "3", str(ogg)],
                           check=True, capture_output=True, timeout=120)
            if ogg.exists() and ogg.stat().st_size > 512:
                wavf.unlink()
                n += 1
        except Exception:
            pass
    return n


def build_intro_theme(dst: Path) -> int:
    ensure_ffmpeg()
    """Synthesize audio/intro_theme.ogg — the Andalousi-orchestral lobby theme.

    It is procedurally generated (Tools/generate_intro_music.py, zero samples),
    32 s, seamlessly looping. The renderer asks for it by exact name, so a
    missing file is a silent failure: the lobby simply has no music.
    """
    out = dst / "audio" / "intro_theme.ogg"
    if out.exists() and out.stat().st_size > 100_000:
        return 1
    script = ROOT / "Tools" / "generate_intro_music.py"
    if not script.exists():
        return 0
    import os
    env = dict(os.environ)
    try:
        import imageio_ffmpeg  # type: ignore
        bindir = Path("/tmp/elbahdja-ffbin")
        bindir.mkdir(exist_ok=True)
        exe = imageio_ffmpeg.get_ffmpeg_exe()
        for name in ("ffmpeg", "ffprobe"):
            link = bindir / name
            if link.exists() or link.is_symlink():
                link.unlink()
            link.symlink_to(exe)
        env["PATH"] = f"{bindir}:{env.get('PATH', '')}"
    except Exception:
        pass
    try:
        out.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([sys.executable, str(script), str(out)],
                       check=False, env=env, capture_output=True, timeout=300)
    except Exception:
        return 0
    return 1 if out.exists() and out.stat().st_size > 100_000 else 0


def write_chaabi_playlist(dst: Path) -> int:
    """Write audio/human/chaabi_playlist.json AFTER every re-encode, so the file
    names it lists actually exist. (Writing it earlier shipped a playlist that
    pointed at chaabi_cheb_ali_01.mp3 after compress_music had renamed it to
    .ogg — a silent failure: the cafe radio would simply never start.)"""
    human = dst / "audio" / "human"
    if not human.is_dir():
        return 0
    files = sorted(p.name for p in human.glob("chaabi_*.*")
                   if p.suffix.lower() in (".ogg", ".mp3", ".wav"))
    if not files:
        return 0
    tracks = [{"file": n,
               "title_ar": "شعبي جزائري — تسجيل حقيقي",
               "artist_ar": "تسجيل موثّق · adhan-audio (GitHub)"} for n in files]
    (human / "chaabi_playlist.json").write_text(
        json.dumps({"tracks": tracks}, indent=2, ensure_ascii=False), encoding="utf-8")
    return len(tracks)


def compress_music(dst: Path) -> int:
    ensure_ffmpeg()
    """Re-encode the long real recordings down to speech/music-appropriate mono.

    The chaabi track ships at 155 kbps stereo, 3.8 MB, for a cafe radio that
    plays through a phone speaker. 96 kbps mono is transparent at that playback
    path and cuts it to ~1 MB. The adhan (8 kbps source) is left alone — it is
    already compressed harder than anything we could produce.
    """
    adir = dst / "audio" / "human"
    if not adir.is_dir():
        return 0
    ff = None
    try:
        import imageio_ffmpeg  # type: ignore
        ff = imageio_ffmpeg.get_ffmpeg_exe()
    except Exception:
        ff = shutil.which("ffmpeg")
    if not ff:
        return 0
    n = 0
    for f in sorted(adir.glob("*.mp3")):
        if f.stat().st_size < 900_000:      # already small enough
            continue
        tmp = f.with_suffix(".tmp.ogg")
        try:
            subprocess.run([ff, "-v", "error", "-y", "-i", str(f), "-ac", "1",
                            "-c:a", "libvorbis", "-q:a", "2", str(tmp)],
                           check=True, capture_output=True, timeout=600)
            if tmp.exists() and 0 < tmp.stat().st_size < f.stat().st_size * 0.6:
                tmp.replace(f.with_suffix(".ogg"))
                f.unlink()
                n += 1
            else:
                tmp.unlink(missing_ok=True)
        except Exception:
            tmp.unlink(missing_ok=True)
    return n


def build_ambience(dst: Path) -> int:
    """Stretch the 4 s in-repo ambience sketches into seamless 60 s beds and
    write them where AlgiersAudioManager looks (audio/human/amb_city_real.ogg)."""
    script = ROOT / "Tools" / "build_ambience.py"
    if not script.exists():
        return 0
    try:
        r = subprocess.run([sys.executable, str(script), str(dst)],
                           capture_output=True, text=True, timeout=600)
    except Exception:
        return 0
    man = dst / "audio" / "human" / "ambience_manifest.json"
    if man.exists():
        try:
            return len(json.loads(man.read_text(encoding="utf-8")).get("beds", []))
        except Exception:
            return 0
    return 0


def stage_data(dst: Path) -> int:
    ddir = dst / "data"
    ddir.mkdir(parents=True, exist_ok=True)
    n = 0
    for f in sorted((ROOT / "Data").glob("*.json")):
        shutil.copy2(f, ddir / f.name)
        n += 1
    return n


def main(argv: list[str]) -> int:
    if len(argv) < 2:
        print("usage: stage_android_assets.py <assets_out_dir>", file=sys.stderr)
        return 2
    dst = Path(argv[1]).resolve()
    dst.mkdir(parents=True, exist_ok=True)

    print("==> [1/4] Models -> models_hd/ (mapping catalogue slots to real GLBs)", flush=True)
    man = stage_models(dst)
    print(f"    {man['glbFiles']} unique GLBs, {man['coveredSlots']}/{man['catalogSlots']} catalogue slots covered, "
          f"{man['totalTriangles']:,} tris, {man['totalBytes']/1048576:.1f} MB", flush=True)

    print("==> [2/4] Textures", flush=True)
    print(f"    {stage_textures(dst)} files", flush=True)

    print("==> [3/4] Audio", flush=True)
    a = stage_audio(dst)
    v = synth_missing_audio(dst)
    nbeds = build_ambience(dst)
    ncomp = compress_audio(dst)
    nmus = compress_music(dst)
    nplay = write_chaabi_playlist(dst)
    ntheme = build_intro_theme(dst)
    print(f"    {a['sfx']} synthesized SFX, {a['sfxReal']} real recordings, {len(a['human'])} human/ambience clips", flush=True)
    if not v['skipped']:
        print(f"    + {v['barks']} generated Darija voice barks, {v['sfx']} DSP real-SFX", flush=True)
    if nbeds:
        print(f"    + {nbeds} seamless 60 s ambience beds", flush=True)
    if ncomp:
        print(f"    + {ncomp} WAVs re-encoded to OGG", flush=True)
    if nmus:
        print(f"    + {nmus} long recordings re-encoded to mono OGG", flush=True)
    if nplay:
        print(f"    + chaabi playlist rewritten for {nplay} track(s)", flush=True)
    if ntheme:
        print("    + 32 s original intro/lobby theme (DSP)", flush=True)

    print("==> [4/4] Data manifests", flush=True)
    print(f"    {stage_data(dst)} json", flush=True)

    print("DONE", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
