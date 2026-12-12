#!/usr/bin/env python3
"""
build_ambience.py — produce the long-form ambient beds the engine loops.

`AlgiersAudioManager.initAmbientAndAdhanPlayers()` prefers

    audio/human/amb_city_real.ogg        (looping coastal-city bed)
    audio/human/amb_mosque_serenity.ogg  (looping mosque courtyard bed)

and falls back to the 4-second `audio/amb_*.wav` sketches. A 4 s loop is
audibly a loop, so this builder stretches the in-repo sketches into seamless
60-second beds:

  1. decode the short WAV (stdlib `wave`, no ffmpeg needed to read)
  2. crossfade the tail into the head so the loop point is inaudible
  3. layer several detuned/offset copies at decreasing gain — this is what
     turns a narrowband synth sketch into a wide "many sources" bed, and it
     is also what hides the loop seam
  4. write OGG/Vorbis via ffmpeg (from imageio-ffmpeg when ffmpeg is absent)

Honest labelling: these are *synthesised* beds, not field recordings — the
manifest records `"origin": "synthesized-from-inrepo-dsp"` so nothing
downstream claims a microphone captured them.
"""

from __future__ import annotations

import array
import json
import shutil
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "Content" / "Audio"
OUT_SECONDS = 60.0
CROSSFADE_SECONDS = 0.75


def ffmpeg_binary() -> str | None:
    exe = shutil.which("ffmpeg")
    if exe:
        return exe
    try:
        import imageio_ffmpeg  # type: ignore
        return imageio_ffmpeg.get_ffmpeg_exe()
    except Exception:
        return None


def read_mono(path: Path) -> tuple[list[float], int]:
    with wave.open(str(path), "rb") as w:
        if w.getnchannels() != 1 or w.getsampwidth() != 2:
            raise SystemExit(f"{path}: expected mono s16, got {w.getnchannels()}ch/{w.getsampwidth()*8}bit")
        sr = w.getframerate()
        raw = w.readframes(w.getnframes())
    data = array.array("h")
    data.frombytes(raw)
    return [s / 32768.0 for s in data], sr


def crossfade_loop(samples: list[float], fade_n: int) -> list[float]:
    """Move the tail in front of the head with an equal-power crossfade, so the
    buffer can be concatenated with itself and the seam cancels out."""
    if fade_n * 2 >= len(samples):
        return samples
    tail = samples[-fade_n:]
    head = samples[:fade_n]
    body = samples[fade_n:-fade_n]
    seam = []
    for i in range(fade_n):
        t = i / fade_n
        a = (1.0 - t) ** 0.5      # equal-power, keeps perceived loudness flat
        b = t ** 0.5
        seam.append(tail[i] * a + head[i] * b)
    return seam + body + seam[:0]   # seam first, then the untouched middle


def layer(samples: list[float], sr: int, target_n: int) -> list[float]:
    """Sum a few decorrelated, gain-tapered copies to widen a narrowband bed."""
    out = [0.0] * target_n
    layers = [
        (0,     1.00),
        (int(0.37 * sr), 0.55),
        (int(1.11 * sr), 0.38),
        (int(2.53 * sr), 0.26),
        (int(4.07 * sr), 0.18),
    ]
    for offset, gain in layers:
        rot = samples[offset:] + samples[:offset]
        for i in range(target_n):
            out[i] += rot[i % len(rot)] * gain
    peak = max(abs(v) for v in out) or 1.0
    scale = 0.72 / peak          # leave headroom, never clip
    return [v * scale for v in out]


def write_wav(path: Path, samples: list[float], sr: int) -> None:
    data = array.array("h", (max(-32768, min(32767, int(v * 32767))) for v in samples))
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(data.tobytes())


def encode_ogg(ff: str, src_wav: Path, dst_ogg: Path) -> bool:
    cmd = [ff, "-v", "error", "-y", "-i", str(src_wav),
           "-c:a", "libvorbis", "-q:a", "4", "-ar", "44100", "-ac", "1", str(dst_ogg)]
    try:
        subprocess.run(cmd, check=True, capture_output=True, timeout=300)
        return dst_ogg.exists() and dst_ogg.stat().st_size > 10_000
    except Exception as exc:                      # pragma: no cover
        print(f"  [WARN] ogg encode failed for {dst_ogg.name}: {exc}", file=sys.stderr)
        return False


def build_one(ff: str, src: Path, dst: Path, tmp: Path) -> dict | None:
    samples, sr = read_mono(src)
    fade_n = int(CROSSFADE_SECONDS * sr)
    loop = crossfade_loop(samples, fade_n)
    target_n = int(OUT_SECONDS * sr)
    bed = layer(loop, sr, target_n)
    wav = tmp / (dst.stem + ".wav")
    write_wav(wav, bed, sr)
    if not encode_ogg(ff, wav, dst):
        # keep the WAV rather than shipping nothing — the scanner accepts .wav too
        shutil.copy2(wav, dst.with_suffix(".wav"))
        return {"file": dst.with_suffix(".wav").name, "seconds": round(len(bed) / sr, 1),
                "bytes": dst.with_suffix(".wav").stat().st_size, "container": "wav"}
    return {"file": dst.name, "seconds": round(len(bed) / sr, 1),
            "bytes": dst.stat().st_size, "container": "ogg", "sampleRate": sr}


def main(argv: list[str]) -> int:
    if len(argv) < 2:
        print("usage: build_ambience.py <assets_dir>", file=sys.stderr)
        return 2
    assets = Path(argv[1])
    human = assets / "audio" / "human"
    human.mkdir(parents=True, exist_ok=True)

    ff = ffmpeg_binary()
    if not ff:
        print("  [WARN] no ffmpeg -> keeping the short WAV beds", file=sys.stderr)
        return 0

    jobs = [
        (SRC / "amb_algiers_city.wav",   human / "amb_city_real.ogg"),
        (SRC / "amb_mosque_serenity.wav", human / "amb_mosque_serenity.ogg"),
    ]
    built = []
    with tempfile.TemporaryDirectory(prefix="elbahdja_amb_") as td:
        tmp = Path(td)
        for src, dst in jobs:
            if not src.exists():
                print(f"  [WARN] missing source sketch {src.name}", file=sys.stderr)
                continue
            info = build_one(ff, src, dst, tmp)
            if info:
                info.update({"origin": "synthesized-from-inrepo-dsp",
                             "note": "in-repo DSP sketch stretched+widened into a seamless bed; not a field recording"})
                built.append(info)
                print(f"  [OK] {info['file']:<28} {info['seconds']:>5}s  {info['bytes']//1024:>5} KB")

    if built:
        man = human / "ambience_manifest.json"
        man.write_text(json.dumps({"beds": built, "loopSeconds": OUT_SECONDS}, indent=2,
                                  ensure_ascii=False), encoding="utf-8")
    print(f"[ambience] {len(built)} beds built", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
