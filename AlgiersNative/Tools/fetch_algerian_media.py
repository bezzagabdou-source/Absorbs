#!/usr/bin/env python3
"""
El Bahdja — Verified External Asset & Algerian Meme Web Fetcher
Downloads CC0 Poly Haven 4K PBR plaster/HDRIs, real OpenStreetMap Algiers roads
(Maqam Echahid / El Madania / Belouizdad / Casbah), and optional user-selected
Myinstants Algerian meme audio clips into Content/External/.

Run on any internet-enabled PC, Mac, or cloud runner:
    python3 Tools/fetch_algerian_media.py --all
    python3 Tools/fetch_algerian_media.py --osm --polyhaven
    python3 Tools/fetch_algerian_media.py --memes
"""
import argparse
import json
import re
import shutil
import subprocess
import sys
import urllib.parse
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MANIFEST_PATH = ROOT / "Data" / "algerian_memes_web_manifest.json"
EXT_DIR = ROOT / "Content" / "External"
UA = "ElBahdjaOpenWorldTool/0.1 (UE5 Native Dev; +https://github.com/bezzagabdou-source/Absorbs)"


def http_get(url: str, timeout: int = 30) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return resp.read()


def download_file(url: str, dest: Path) -> bool:
    try:
        dest.parent.mkdir(parents=True, exist_ok=True)
        print(f"  -> Downloading {url} -> {dest.relative_to(ROOT)}")
        dest.write_bytes(http_get(url, timeout=60))
        return True
    except Exception as exc:
        print(f"  [WARN] Skipped {url}: {exc}")
        return False


def fetch_polyhaven(manifest: dict) -> None:
    print("\n=== Fetching Poly Haven CC0 4K PBR Textures & HDRIs ===")
    for item in manifest.get("polyhaven_cc0_textures", []):
        try:
            info = json.loads(http_get(item["api_url"]).decode("utf-8"))
            for map_key in ("Diffuse", "nor_dx", "Rough", "AO"):
                entry = info.get(map_key, {}).get(item["resolution"], {}).get("png")
                if not entry:
                    entry = info.get(map_key, {}).get(item["resolution"], {}).get("jpg")
                if entry and "url" in entry:
                    ext = Path(urllib.parse.urlparse(entry["url"]).path).suffix or ".png"
                    download_file(entry["url"], EXT_DIR / "Textures" / f"{item['id']}_{map_key}{ext}")
        except Exception as exc:
            print(f"  [WARN] Poly Haven texture {item['id']} failed: {exc}")

    for item in manifest.get("polyhaven_cc0_hdris", []):
        try:
            info = json.loads(http_get(item["api_url"]).decode("utf-8"))
            hdr = info.get("hdri", {}).get(item["resolution"], {}).get("hdr")
            if hdr and "url" in hdr:
                download_file(hdr["url"], EXT_DIR / "HDRI" / f"{item['id']}_{item['resolution']}.hdr")
        except Exception as exc:
            print(f"  [WARN] Poly Haven HDRI {item['id']} failed: {exc}")


def fetch_osm_algiers(manifest: dict) -> None:
    print("\n=== Fetching Real OpenStreetMap Algiers Roads, Stairs & Mosques ===")
    bb = manifest["osm_overpass_algiers_bbox"]
    box = f"{bb['south']},{bb['west']},{bb['north']},{bb['east']}"
    query = f"""
    [out:json][timeout:35];
    (
      way["highway"]({box});
      way["amenity"="place_of_worship"]({box});
      node["amenity"="place_of_worship"]({box});
      node["historic"="memorial"]({box});
      way["building"]({box});
    );
    out body;
    >;
    out skel qt;
    """
    try:
        data = urllib.parse.urlencode({"data": query}).encode("utf-8")
        req = urllib.request.Request(bb["endpoint"], data=data, headers={"User-Agent": UA})
        with urllib.request.urlopen(req, timeout=45) as resp:
            out = EXT_DIR / "GIS" / "algiers_el_madania_osm.json"
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(resp.read())
            print(f"  [OK] Saved real OSM Algiers map data: {out.relative_to(ROOT)} ({out.stat().st_size // 1024} KB)")
    except Exception as exc:
        print(f"  [WARN] Overpass query failed: {exc}")


def convert_mp3_to_ue5_wav(mp3_path: Path, wav_path: Path) -> None:
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        print("  [INFO] ffmpeg not found — keep MP3 or install ffmpeg to auto-convert to 44.1kHz PCM WAV for UE5.")
        return
    subprocess.run(
        [ffmpeg, "-y", "-i", str(mp3_path), "-ac", "1", "-ar", "44100", "-sample_fmt", "s16", str(wav_path)],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=False,
    )
    if wav_path.exists():
        print(f"  [WAV] Converted -> {wav_path.relative_to(ROOT)}")


def fetch_algerian_memes(manifest: dict) -> None:
    print("\n=== Fetching Verified Algerian Meme Audio Clips (Myinstants DZ) ===")
    print("NOTE: Verify clip copyright/rights before commercial distribution.")
    meme_dir = EXT_DIR / "Memes"
    meme_dir.mkdir(parents=True, exist_ok=True)
    mp3_regex = re.compile(r'(/media/sounds/[^"\']+\.mp3)')

    for entry in manifest.get("algerian_memes_soundboard", []):
        if entry.get("trigger") == "DynamicIndex":
            continue
        cid = entry["id"]
        try:
            html = http_get(entry["page_url"], timeout=20).decode("utf-8", errors="ignore")
            match = mp3_regex.search(html)
            if not match:
                print(f"  [WARN] No direct MP3 button link found on {entry['page_url']}")
                continue
            mp3_url = "https://www.myinstants.com" + match.group(1)
            mp3_file = meme_dir / f"{cid}.mp3"
            if download_file(mp3_url, mp3_file):
                convert_mp3_to_ue5_wav(mp3_file, meme_dir / f"{cid}.wav")
        except Exception as exc:
            print(f"  [WARN] Could not fetch {cid}: {exc}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Fetch verified external media for El Bahdja UE5 project.")
    parser.add_argument("--all", action="store_true", help="Fetch Poly Haven CC0, OSM Algiers GIS & meme clips")
    parser.add_argument("--polyhaven", action="store_true", help="Fetch CC0 4K textures & HDRIs from Poly Haven")
    parser.add_argument("--osm", action="store_true", help="Fetch real Algiers roads/stairs/mosques from OpenStreetMap")
    parser.add_argument("--memes", action="store_true", help="Fetch verified Algerian meme clips from Myinstants DZ")
    args = parser.parse_args()

    if not any((args.all, args.polyhaven, args.osm, args.memes)):
        parser.print_help()
        return 0

    manifest = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))
    if args.all or args.polyhaven:
        fetch_polyhaven(manifest)
    if args.all or args.osm:
        fetch_osm_algiers(manifest)
    if args.all or args.memes:
        fetch_algerian_memes(manifest)

    print("\nDone! In Unreal Engine 5, run Tools/ue5_import_algiers.py to import everything.")
    print("Freesound CC0 Adhan links (login required on freesound.org):")
    for fs in manifest.get("freesound_field_recordings", []):
        print(f"  - [{fs['license']}] {fs['title']}: {fs['page_url']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
