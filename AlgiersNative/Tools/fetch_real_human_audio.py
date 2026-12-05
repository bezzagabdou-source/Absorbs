#!/usr/bin/env python3
"""
El Bahdja v2.0.0 — Verified Real Human Algerian Audio & Internet SFX Fetcher.

STRICTLY NO Google TTS / NO robotic speech synthesis.
Downloads real recorded human Algerian voice & meme clips, authentic human
Algerian Adhan, real Mediterranean coastal city street ambience, and real
recorded SFX; validates every clip with ffprobe; normalizes loudness with
ffmpeg; encodes compact crisp OGG Vorbis / WAV assets for native Android APK.
"""

from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
from typing import Dict, List, Optional, Tuple

UA = (
    "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/126.0.0.0 Safari/537.36 "
    "ElBahdjaNativeGameBuilder/2.0"
)

# Verified clean (non-profane) real human Algerian voice & meme clips on Myinstants
HUMAN_VOICE_SPECS: List[Tuple[str, List[str], str]] = [
    ("voice_greet.ogg",     ["lslm-lykm-b-d-hy-lwl-22909", "salamaleico-salam-alaikum-meme-41869"], "السلام عليكم بعدا هي لولة"),
    ("voice_marhba.ogg",    ["mrhb-byk-26195", "l-n-amwn-lykm-17930"],                               "مرحبا بيك في البهجة"),
    ("voice_salam.ogg",     ["salamaleico-salam-alaikum-meme-41869", "lslm-lykm-b-d-hy-lwl-22909"], "سلام عليكم"),
    ("voice_ahrab.ogg",     ["hrb-thr-20949"],                                                       "أهرب أطاهر"),
    ("voice_samir.ogg",     ["y-smyr-yhdyk-rby-79514", "samir-you-are-breaking-the-car-28564"],      "يا سامير يهديك ربي"),
    ("voice_samir_car.ogg", ["samir-you-are-breaking-the-car-28564", "y-smyr-yhdyk-rby-79514"],      "Samir you're breaking the car"),
    ("voice_yahah.ogg",     ["yhh-20096"],                                                           "ياهاه"),
    ("voice_chakedir.ogg",  ["shkdyr-shkdyr-31595"],                                                 "شاكدير شاكدير"),
    ("voice_okhroj.ogg",    ["khrj-khrj-62154"],                                                     "اخرج اخرج"),
    ("voice_qiw.ogg",       ["9iw-qyw-59361"],                                                       "قيو 9iw"),
    ("voice_reebok.ogg",    ["stynqw-lrybwk-21951"],                                                 "ستينقو الريبوك"),
    ("voice_malo.ogg",      ["hdh-mlw-hdh-4374"],                                                    "هذا مالو هذا"),
    ("voice_group.ogg",     ["t-shkwn-dkhlny-lhd-lqrwb-47256"],                                      "تا شكون دخلني لهاد لقروب"),
    ("voice_lailaha.ogg",   ["rykshn-l-lh-l-llh-27422"],                                             "لا إله إلا الله"),
    ("voice_darba.ogg",     ["ldrb-lmgms-fy-lzyt-55219"],                                            "الضربة المغمسة في الزيت"),
    ("voice_ayayay.ogg",    ["yyy-32027"],                                                           "أياياي"),
    ("voice_maqritich.ogg", ["lsh-mqrytysh-37679"],                                                  "علاش ماقريتيش"),
    ("voice_mentir.ogg",    ["arrete-mentir-7474"],                                                  "Arrête mentir"),
    ("voice_l3ab.ogg",      ["l3ab-li-bih-77850"],                                                   "العب لي بيه"),
    ("voice_didine.ogg",    ["didine-72054"],                                                        "ديدين"),
    ("voice_cigs.ogg",      ["500-cigarettes-tiktok-version-54797"],                                 "500 Cigarettes"),
]

REAL_SFX_SPECS: List[Tuple[str, List[str], Optional[str], float]] = [
    ("pistol_shot_real.wav", ["real-gunshot", "gun-shot-6178", "glock-19-shoot-sound-effect-99794"], None, 2.2),
    ("tire_drift_real.wav",  ["drift-43958", "car-drift-32404", "tire-screech-14161"],               None, 3.0),
    ("horn_dz_real.wav",     ["klaxon-alarm-54254", "car-horn-69373"],                               "File:Car_Horn.wav", 2.0),
]

ADHAN_WIKI_FILES = [
    "File:Beautiful_adhan.ogg",
    "File:Azan.ogg",
    "File:The_Adhan_-_Muslim_Call_to_Prayer.mp3",
]

AMBIENCE_WIKI_FILES = [
    "File:Sunday_in_the_city_street_noise2.ogg",
    "File:City_street_ambience.ogg",
]

PROFANE_BLOCKLIST = (
    "zbi", "zabi", "kawed", "bite", "nik", "kahb", "qahb", "gay", "fart", "fuck",
    "shit", "putain", "nique", "salope", "merde", "porn", "sex", "moan", "hentai",
    "ninho-ilyes-tmax", "pd-", "batard",
)


def http_get_bytes(url: str, timeout: int = 25, retries: int = 3) -> Optional[bytes]:
    last_err = None
    for attempt in range(retries):
        try:
            req = urllib.request.Request(
                url,
                headers={
                    "User-Agent": UA,
                    "Accept": "*/*",
                    "Accept-Language": "ar,fr,en;q=0.9",
                    "Referer": "https://www.myinstants.com/" if "myinstants.com" in url else "https://commons.wikimedia.org/",
                },
            )
            with urllib.request.urlopen(req, timeout=timeout) as resp:
                if resp.status == 200:
                    data = resp.read()
                    if data and len(data) > 512:
                        return data
        except Exception as exc:
            last_err = exc
            time.sleep(0.7 * (attempt + 1))
    print(f"  [warn] GET failed ({url}): {last_err}", flush=True)
    return None


def resolve_myinstants_mp3(slug: str) -> Optional[str]:
    page_url = f"https://www.myinstants.com/en/instant/{slug}/"
    raw = http_get_bytes(page_url, timeout=18, retries=2)
    if not raw:
        return None
    html = raw.decode("utf-8", errors="ignore")
    patterns = [
        r"""play\(\s*['"](/media/sounds/[^'"]+\.(?:mp3|ogg|wav|m4a))['"]""",
        r"""href=['"](/media/sounds/[^'"]+\.(?:mp3|ogg|wav|m4a))['"]""",
        r"""content=['"](https?://[^'"]*/media/sounds/[^'"]+\.(?:mp3|ogg|wav|m4a))['"]""",
        r"""(/media/sounds/[A-Za-z0-9._%\-]+\.(?:mp3|ogg|wav|m4a))""",
    ]
    for pat in patterns:
        m = re.search(pat, html)
        if m:
            found = m.group(1)
            if found.startswith("http"):
                return found
            return "https://www.myinstants.com" + found
    return None


def scrape_clean_dz_pool() -> List[str]:
    """Backup pool of clean real human Algerian MP3 URLs from Myinstants DZ chart."""
    urls: List[str] = []
    seen = set()
    for page in [
        "https://www.myinstants.com/en/index/dz/",
        "https://www.myinstants.com/en/search/?name=algerie",
        "https://www.myinstants.com/en/search/?name=salam",
    ]:
        raw = http_get_bytes(page, timeout=20, retries=2)
        if not raw:
            continue
        html = raw.decode("utf-8", errors="ignore")
        for m in re.finditer(r"""(/media/sounds/[A-Za-z0-9._%\-]+\.mp3)""", html):
            path = m.group(1)
            low = path.lower()
            if any(bad in low for bad in PROFANE_BLOCKLIST):
                continue
            full = "https://www.myinstants.com" + path
            if full not in seen:
                seen.add(full)
                urls.append(full)
    return urls


def resolve_wikimedia_url(file_title: str) -> Optional[str]:
    api = (
        "https://commons.wikimedia.org/w/api.php?action=query&format=json&prop=imageinfo&iiprop=url&titles="
        + urllib.parse.quote(file_title)
    )
    raw = http_get_bytes(api, timeout=20, retries=2)
    if not raw:
        return None
    try:
        data = json.loads(raw.decode("utf-8"))
        pages = data.get("query", {}).get("pages", {})
        for p in pages.values():
            infos = p.get("imageinfo")
            if infos and infos[0].get("url"):
                return infos[0]["url"]
    except Exception:
        pass
    return None


def resolve_archive_adhan() -> Optional[str]:
    meta_url = "https://archive.org/metadata/20200117_20200117_0734"
    raw = http_get_bytes(meta_url, timeout=20, retries=2)
    if not raw:
        return None
    try:
        data = json.loads(raw.decode("utf-8"))
        files = data.get("files", [])
        for ext in (".ogg", ".mp3", ".m4a", ".wav"):
            for f in files:
                name = f.get("name", "")
                if name.lower().endswith(ext) and "sample" not in name.lower():
                    return "https://archive.org/download/20200117_20200117_0734/" + urllib.parse.quote(name)
    except Exception:
        pass
    return None


def probe_duration(path: Path) -> float:
    try:
        out = subprocess.check_output(
            [
                "ffprobe", "-v", "error", "-select_streams", "a:0",
                "-show_entries", "format=duration",
                "-of", "default=noprint_wrappers=1:nokey=1",
                str(path),
            ],
            stderr=subprocess.DEVNULL,
            timeout=20,
        ).decode().strip()
        return float(out)
    except Exception:
        return 0.0


def transcode_audio(
    src: Path,
    dst: Path,
    *,
    is_wav: bool = False,
    max_sec: float = 12.0,
    fade_out_sec: float = 0.08,
    fade_in_sec: float = 0.02,
    sample_rate: int = 44100,
    vorbis_q: str = "3",
    loudnorm: bool = True,
) -> Tuple[bool, float]:
    dur = probe_duration(src)
    if dur < 0.25:
        return False, 0.0

    use_dur = min(dur, max_sec)
    filters = [
        "silenceremove=start_periods=1:start_threshold=-46dB:start_silence=0.04",
    ]
    if loudnorm and use_dur >= 0.45:
        filters.append("loudnorm=I=-15:TP=-1.5:LRA=11")
    if fade_in_sec > 0.0:
        filters.append(f"afade=t=in:st=0:d={fade_in_sec:.2f}")
    if fade_out_sec > 0.0 and use_dur > fade_out_sec + 0.15:
        st = max(0.0, use_dur - fade_out_sec)
        filters.append(f"afade=t=out:st={st:.2f}:d={fade_out_sec:.2f}")

    cmd = [
        "ffmpeg", "-y", "-v", "error",
        "-i", str(src),
        "-t", f"{use_dur:.2f}",
        "-vn", "-ac", "1", "-ar", str(sample_rate),
        "-af", ",".join(filters),
    ]
    if is_wav:
        cmd += ["-c:a", "pcm_s16le", str(dst)]
    else:
        cmd += ["-c:a", "libvorbis", "-q:a", vorbis_q, str(dst)]

    try:
        subprocess.run(cmd, check=True, timeout=60, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except Exception:
        # Retry simpler without loudnorm in case of super-short clip
        simple = [
            "ffmpeg", "-y", "-v", "error",
            "-i", str(src), "-t", f"{use_dur:.2f}",
            "-vn", "-ac", "1", "-ar", str(sample_rate),
        ]
        simple += ["-c:a", "pcm_s16le", str(dst)] if is_wav else ["-c:a", "libvorbis", "-q:a", vorbis_q, str(dst)]
        try:
            subprocess.run(simple, check=True, timeout=60, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        except Exception:
            return False, 0.0

    out_dur = probe_duration(dst)
    if out_dur < 0.22 or not dst.exists() or dst.stat().st_size < 1200:
        dst.unlink(missing_ok=True)
        return False, 0.0
    return True, out_dur


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: fetch_real_human_audio.py <android_assets_audio_dir>")
        return 2

    if not shutil.which("ffmpeg") or not shutil.which("ffprobe"):
        print("[ERROR] ffmpeg and ffprobe are required!")
        return 1

    base_dir = Path(sys.argv[1])
    human_dir = base_dir / "human"
    sfx_dir = base_dir / "sfx_real"
    human_dir.mkdir(parents=True, exist_ok=True)
    sfx_dir.mkdir(parents=True, exist_ok=True)

    manifest: Dict[str, object] = {
        "engine": "ElBahdja v2.0.0 Real Human Audio Bank (ZERO Google TTS)",
        "voices": [],
        "adhan": None,
        "ambience": None,
        "real_sfx": [],
    }

    with tempfile.TemporaryDirectory(prefix="elbahdja_audio_") as tmp:
        tmp_path = Path(tmp)

        # 1. Fetch all 21 curated clean real human Algerian voice & meme clips in parallel
        def fetch_one_voice(spec: Tuple[str, List[str], str]) -> Tuple[str, Optional[dict]]:
            fname, slugs, label = spec
            for slug in slugs:
                mp3_url = resolve_myinstants_mp3(slug)
                if not mp3_url:
                    continue
                data = http_get_bytes(mp3_url, timeout=22, retries=2)
                if not data:
                    continue
                raw_file = tmp_path / f"raw_{fname}.bin"
                raw_file.write_bytes(data)
                out_file = human_dir / fname
                ok, dur = transcode_audio(raw_file, out_file, max_sec=8.5, fade_out_sec=0.06, vorbis_q="3")
                if ok:
                    return fname, {
                        "file": fname,
                        "label": label,
                        "source": mp3_url,
                        "duration_s": round(dur, 2),
                        "bytes": out_file.stat().st_size,
                    }
            return fname, None

        voices_ok: List[dict] = []
        missing_specs: List[Tuple[str, List[str], str]] = []
        print(f"==> Downloading {len(HUMAN_VOICE_SPECS)} clean real human Algerian voice/meme clips...", flush=True)
        with ThreadPoolExecutor(max_workers=6) as pool:
            futs = {pool.submit(fetch_one_voice, sp): sp for sp in HUMAN_VOICE_SPECS}
            for fut in as_completed(futs):
                sp = futs[fut]
                fname, info = fut.result()
                if info:
                    voices_ok.append(info)
                    print(f"  [OK] {fname:22s} | {info['duration_s']:4.2f}s | {info['bytes']//1024:3d} KB | {sp[2]}", flush=True)
                else:
                    missing_specs.append(sp)
                    print(f"  [MISS] {fname:20s} ({sp[1]})", flush=True)

        # If any clip missed, backfill strictly from verified clean live Myinstants DZ pool (still 100% real human!)
        if missing_specs:
            print(f"==> Backfilling {len(missing_specs)} missed clip(s) from clean live Myinstants DZ chart...", flush=True)
            used_urls = {v["source"] for v in voices_ok}
            pool_urls = [u for u in scrape_clean_dz_pool() if u not in used_urls]
            pi = 0
            for fname, _slugs, label in missing_specs:
                while pi < len(pool_urls):
                    u = pool_urls[pi]
                    pi += 1
                    data = http_get_bytes(u, timeout=18, retries=1)
                    if not data:
                        continue
                    raw_file = tmp_path / f"bf_{fname}.bin"
                    raw_file.write_bytes(data)
                    out_file = human_dir / fname
                    ok, dur = transcode_audio(raw_file, out_file, max_sec=7.5, fade_out_sec=0.06, vorbis_q="3")
                    if ok:
                        info = {
                            "file": fname,
                            "label": label,
                            "source": u,
                            "duration_s": round(dur, 2),
                            "bytes": out_file.stat().st_size,
                        }
                        voices_ok.append(info)
                        print(f"  [BACKFILL OK] {fname:22s} | {info['duration_s']:4.2f}s | {u}", flush=True)
                        break

        manifest["voices"] = sorted(voices_ok, key=lambda x: x["file"])

        # 2. Fetch REAL HUMAN ALGERIAN ADHAN (Public Domain Adlane Fergani -> Wikimedia CC0 fallback!)
        print("==> Downloading REAL human Algerian Adhan...", flush=True)
        adhan_candidates: List[str] = []
        arch = resolve_archive_adhan()
        if arch:
            adhan_candidates.append(arch)
        for wt in ADHAN_WIKI_FILES:
            u = resolve_wikimedia_url(wt)
            if u:
                adhan_candidates.append(u)

        adhan_info = None
        for u in adhan_candidates:
            data = http_get_bytes(u, timeout=45, retries=2)
            if not data:
                continue
            raw_file = tmp_path / "raw_adhan.bin"
            raw_file.write_bytes(data)
            out_file = human_dir / "adhan_algiers.ogg"
            ok, dur = transcode_audio(
                raw_file, out_file,
                max_sec=72.0, fade_in_sec=1.2, fade_out_sec=2.5,
                sample_rate=44100, vorbis_q="2", loudnorm=True,
            )
            if ok and dur >= 10.0:
                adhan_info = {
                    "file": "adhan_algiers.ogg",
                    "source": u,
                    "duration_s": round(dur, 2),
                    "bytes": out_file.stat().st_size,
                }
                print(f"  [OK] adhan_algiers.ogg     | {dur:5.1f}s | {out_file.stat().st_size//1024:4d} KB | {u}", flush=True)
                break
        manifest["adhan"] = adhan_info

        # 3. Fetch REAL recorded Mediterranean coastal city street ambience (PD Wikimedia!)
        print("==> Downloading REAL city street ambience...", flush=True)
        amb_info = None
        for wt in AMBIENCE_WIKI_FILES:
            u = resolve_wikimedia_url(wt)
            if not u:
                continue
            data = http_get_bytes(u, timeout=45, retries=2)
            if not data:
                continue
            raw_file = tmp_path / "raw_amb.bin"
            raw_file.write_bytes(data)
            out_file = human_dir / "amb_city_real.ogg"
            ok, dur = transcode_audio(
                raw_file, out_file,
                max_sec=36.0, fade_in_sec=1.5, fade_out_sec=1.5,
                sample_rate=32000, vorbis_q="2", loudnorm=True,
            )
            if ok and dur >= 8.0:
                amb_info = {
                    "file": "amb_city_real.ogg",
                    "source": u,
                    "duration_s": round(dur, 2),
                    "bytes": out_file.stat().st_size,
                }
                print(f"  [OK] amb_city_real.ogg     | {dur:5.1f}s | {out_file.stat().st_size//1024:4d} KB | {u}", flush=True)
                break
        manifest["ambience"] = amb_info

        # 4. Fetch REAL recorded internet SFX (gunshot, drift screech, car horn)
        print("==> Downloading REAL recorded internet SFX (gunshot, drift, horn)...", flush=True)
        sfx_ok: List[dict] = []
        for fname, slugs, wiki_title, max_s in REAL_SFX_SPECS:
            cand_urls: List[str] = []
            if wiki_title:
                wu = resolve_wikimedia_url(wiki_title)
                if wu:
                    cand_urls.append(wu)
            for sl in slugs:
                mu = resolve_myinstants_mp3(sl)
                if mu:
                    cand_urls.append(mu)
            for u in cand_urls:
                data = http_get_bytes(u, timeout=22, retries=2)
                if not data:
                    continue
                raw_file = tmp_path / f"raw_{fname}.bin"
                raw_file.write_bytes(data)
                out_file = sfx_dir / fname
                ok, dur = transcode_audio(
                    raw_file, out_file, is_wav=True,
                    max_sec=max_s, fade_in_sec=0.005, fade_out_sec=0.06,
                    sample_rate=44100, loudnorm=False,
                )
                if ok:
                    info = {
                        "file": fname,
                        "source": u,
                        "duration_s": round(dur, 2),
                        "bytes": out_file.stat().st_size,
                    }
                    sfx_ok.append(info)
                    print(f"  [OK] {fname:22s} | {dur:4.2f}s | {out_file.stat().st_size//1024:3d} KB | {u}", flush=True)
                    break
        manifest["real_sfx"] = sfx_ok

    (human_dir / "audio_manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2), encoding="utf-8"
    )

    total_real_voice = len(manifest["voices"])
    print(f"\n==> SUMMARY: {total_real_voice} real human voice/meme clips | "
          f"Adhan={'YES' if adhan_info else 'NO'} | "
          f"Ambience={'YES' if amb_info else 'NO'} | "
          f"RealSFX={len(manifest['real_sfx'])}", flush=True)

    # Strict gate: fail build if fewer than 12 real human voice clips succeeded or Adhan missing!
    if total_real_voice < 12:
        print(f"[FAIL] Only {total_real_voice} real human voice clips downloaded (minimum required: 12)!", flush=True)
        return 1
    if adhan_info is None:
        print("[FAIL] Could not download real human Algerian Adhan!", flush=True)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
