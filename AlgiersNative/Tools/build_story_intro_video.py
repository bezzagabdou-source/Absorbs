#!/usr/bin/env python3
"""
ALGER HOMTI v10.0.0 — "LAMA: RISE OF ALGIERS"
62-Second Full-HD (1920x1080 @ 24fps, fastdecode H.264 + AAC 192kbps Stereo)
First-Launch GTA 6-Style Cinematic Story Intro Film Generator.

Story arc (exact user specification):
  1. [0.0 - 6.8s]   Algiers twilight alley — LAMA (iconic white/cobalt/black Lacoste tracksuit) checks 9mm
  2. [6.8 - 13.4s]  Black sedans screech in — Ammar's rival armed gang ambushes the alley
  3. [13.4 - 20.6s] Tactical pro gunfight — LAMA leans from stone pillar returning fire with muzzle flashes & sparks
  4. [20.6 - 27.4s] Intense slow-motion rain crossfire — two-handed 9mm combat & shattering glass
  5. [27.4 - 32.8s] Out of ammo (click-click) — ambushed & shot down in dramatic slow motion
  6. [32.8 - 38.6s] Wounded LAMA lying on wet cracked asphalt (light blood scuffs), panting heavily
  7. [38.6 - 44.4s] Gang boss AMMAR strides through smoke with a glowing lit cigar in his mouth
  8. [44.4 - 53.0s] AMMAR crouches over bleeding LAMA, blowing cigar smoke & insulting him in clear Algerian Darija
  9. [53.0 - 62.0s] Gang flees; bruised LAMA rises in agony & unleashes an epic scream of rage as Algiers dawn
                    erupts behind Maqam Echahid -> smooth cinematic flash/letterbox open into live 3D gameplay!

Voice acting: 100% offline bundled neural Arabic/Algerian Darija (edge-tts -> gTTS fallback, zero Google Android TTS).
Subtitles: written to JSON for crisp HarfBuzz native Android RTL rendering synced to playback clock!
"""
import asyncio
import json
import math
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
STORY_DIR = REPO_ROOT / "Content" / "Textures" / "story"

W, H = 1920, 1080
FPS = 24
SR = 44100
TOTAL_DUR = 62.0

# 9 verified 16:9 master keyframe plates (1376x768 -> Lanczos upscale inside ffmpeg)
SHOTS = [
    # id, file, start, dur, motion_mode, grade, extra
    ("s01", "s01_algiers_night.jpg",         0.0,  6.8, "zoom_in_right",   "blue_hour",  "rain"),
    ("s02", "s02_gang_ambush.jpg",           6.8,  6.6, "push_center",     "noir_amber", "rain_flare"),
    ("s03", "s03_lama_gunfight_cover.jpg",  13.4,  7.2, "action_shake_l",  "fire_teal",  "gunfight1"),
    ("s04", "s04_lama_crossfire_action.jpg",20.6,  6.8, "action_pan_r",    "fire_teal",  "gunfight2"),
    ("s05", "s05_lama_shot_down.jpg",       27.4,  5.4, "hit_drop_slow",   "hit_crimson","impact"),
    ("s06", "s06_lama_bleeding_ground.jpg", 32.8,  5.8, "breathe_close",   "wound_warm", "heartbeat"),
    ("s07", "s07_ammar_cigar_walk.jpg",     38.6,  5.8, "ammar_crop_push", "amber_smoke","cigar1"),
    ("s08", "s08_ammar_insult_close.jpg",   44.4,  8.6, "confront_drift",  "amber_smoke","cigar2"),
    ("s09", "s09_lama_rise_scream.jpg",     53.0,  9.0, "rise_epic_zoom",  "dawn_gold",  "climax"),
]

# Crystal-clear Algerian Darija voice lines (native ar-DZ-IsmaelNeural for LAMA, deep ar-TN-HediNeural for AMMAR)
VOICE_LINES = [
    {
        "id": "v01_lama_intro",
        "start_s": 0.9,
        "end_s": 6.2,
        "speaker": "LAMA",
        "speaker_ar": "لاما · LAMA",
        "voice": "ar-DZ-IsmaelNeural",
        "fallback": "ar-TN-HediNeural",
        "rate": "-4%",
        "pitch": "+0Hz",
        "gain": 1.18,
        "reverb": False,
        "spoken": "الليل في العاصمة ما يرحمش... بصح أنا لاما، وليد الحومة، وعمري ما نركع لعصابة عمار.",
        "sub_ar": "«الليل في العاصمة ما يرحمش... بَصح أنا لاما، وليد الحومة، وعمري ما نركع لعصابة عمّار!»",
        "sub_en": "Nights in Algiers show no mercy... but I'm LAMA, born in this hood — I'll never kneel to Ammar's gang!",
    },
    {
        "id": "v02_gang_ambush",
        "start_s": 7.7,
        "end_s": 12.6,
        "speaker": "GANG",
        "speaker_ar": "عصابة عمّار · GANG",
        "voice": "ar-MA-JamalNeural",
        "fallback": "ar-DZ-IsmaelNeural",
        "rate": "+4%",
        "pitch": "-4Hz",
        "gain": 1.15,
        "reverb": True,
        "spoken": "حبّس تمّ يا لاما! الطريق راه مغلوق، اليوم ما تخرجش من هاد الزنقة!",
        "sub_ar": "«حبّس تمّ يا لاما! الطريق راه مغلوق... اليوم ما تخرجش من هاد الزنقة!»",
        "sub_en": "Freeze right there, Lama! The street's blocked — you're not walking out of this alley tonight!",
    },
    {
        "id": "v03_lama_fight1",
        "start_s": 14.9,
        "end_s": 19.6,
        "speaker": "LAMA",
        "speaker_ar": "لاما · LAMA",
        "voice": "ar-DZ-IsmaelNeural",
        "fallback": "ar-TN-HediNeural",
        "rate": "+7%",
        "pitch": "+2Hz",
        "gain": 1.24,
        "reverb": True,
        "spoken": "أرواحو! واحد واحد يا خوافين! تحسبو روحكم رجال كي جيتو عشرة على واحد؟",
        "sub_ar": "«أرواحو واحد واحد يا خوّافين! تحسبو روحكم رجال كي جيتو عشرة على واحد؟!»",
        "sub_en": "Come on, one by one you cowards! Think you're tough jumping me ten to one?!",
    },
    {
        "id": "v04_lama_fight2",
        "start_s": 21.8,
        "end_s": 26.4,
        "speaker": "LAMA",
        "speaker_ar": "لاما · LAMA",
        "voice": "ar-DZ-IsmaelNeural",
        "fallback": "ar-TN-HediNeural",
        "rate": "+6%",
        "pitch": "+2Hz",
        "gain": 1.24,
        "reverb": True,
        "spoken": "خوذ هادي! وهادي لعمار تاعكم! العاصمة ماشي تاع الغدرة!",
        "sub_ar": "«خوذ هادي! وهادي لعمّار تاعكم! العاصمة ماشي تاع الغدرة!»",
        "sub_en": "Take that! And save this one for your boss Ammar! Algiers doesn't belong to traitors!",
    },
    {
        "id": "v05_lama_hit",
        "start_s": 29.2,
        "end_s": 33.2,
        "speaker": "LAMA",
        "speaker_ar": "لاما · LAMA (مصاب)",
        "voice": "ar-DZ-IsmaelNeural",
        "fallback": "ar-TN-HediNeural",
        "rate": "-12%",
        "pitch": "-2Hz",
        "gain": 1.22,
        "reverb": False,
        "spoken": "آه! خلاص الرصاص... غدرتوني من اللّور... آه...",
        "sub_ar": "«آآه!... خلاص الرصاص... غدرتوني من اللّور... آآه...»",
        "sub_en": "Aagh!... Out of ammo... shot me from behind... aagh...",
    },
    {
        "id": "v06_ammar_enter",
        "start_s": 39.2,
        "end_s": 44.0,
        "speaker": "AMMAR",
        "speaker_ar": "الزعيم عمّار · AMMAR 🚬",
        "voice": "ar-TN-HediNeural",
        "fallback": "ar-DZ-IsmaelNeural",
        "rate": "-10%",
        "pitch": "-6Hz",
        "gain": 1.30,
        "reverb": False,
        "spoken": "شوف شوف... هادا هو لاما، اللي كان داير روحو سبع في الحومة؟",
        "sub_ar": "«شوف شوف... هادا هو لاما اللي كان داير روحو سبع في الحومة؟»",
        "sub_en": "Look, look... is THIS the big Lama who played the lion in the hood?",
    },
    {
        "id": "v07_ammar_insult",
        "start_s": 44.6,
        "end_s": 50.4,
        "speaker": "AMMAR",
        "speaker_ar": "الزعيم عمّار · AMMAR 🚬",
        "voice": "ar-TN-HediNeural",
        "fallback": "ar-DZ-IsmaelNeural",
        "rate": "-8%",
        "pitch": "-6Hz",
        "gain": 1.32,
        "reverb": False,
        "spoken": "راك طايح في القاع وسط الدم، ما تسوى والو قدّامي! الدزاير هادي تاعي أنا، عمّار! ابقى تمّ في التراب، يا صغيّر!",
        "sub_ar": "«راك طايح في القاع وسط الدم، ما تسوى والو قدّامي! الدزاير هادي تاعي أنا، عمّار! ابقى تمّ في التراب... يا صغيّر!»",
        "sub_en": "Flat on the asphalt in your own blood — you're NOTHING to me! Algiers is MINE, Ammar's! Stay in the dirt... kid!",
    },
    {
        "id": "v08_lama_vow",
        "start_s": 50.7,
        "end_s": 53.6,
        "speaker": "LAMA",
        "speaker_ar": "لاما · LAMA",
        "voice": "ar-DZ-IsmaelNeural",
        "fallback": "ar-TN-HediNeural",
        "rate": "-14%",
        "pitch": "-3Hz",
        "gain": 1.20,
        "reverb": False,
        "spoken": "والله... ما نسمحلك يا عمّار... راها جاية دالتك...",
        "sub_ar": "«والله... ما نسمحلك يا عمّار... راها جاية دالتك...»",
        "sub_en": "I swear... I'll never forgive you, Ammar... your turn is coming...",
    },
    {
        "id": "v09_lama_scream",
        "start_s": 55.3,
        "end_s": 60.4,
        "speaker": "LAMA",
        "speaker_ar": "لاما · LAMA 🔥",
        "voice": "ar-DZ-IsmaelNeural",
        "fallback": "ar-TN-HediNeural",
        "rate": "+6%",
        "pitch": "+3Hz",
        "gain": 1.42,
        "reverb": True,
        "scream": True,
        "spoken": "آآه! لا! يا عمّار! قسماً بالله نرجّعها لك! العاصمة راجعة ليا!",
        "sub_ar": "«آآآآآآآه! عمّااااار!! قسماً بالله نرجّعها لك... العاصمة راجعة ليا!»",
        "sub_en": "AAAAAAAH!! AMMAAAR!! I swear I'm paying you back — ALGIERS IS MINE!",
    },
]

# Gunshot timestamps (seconds) used for BOTH sound design AND synchronized visual muzzle flashes + shake!
GUNSHOTS_S03 = [13.95, 14.32, 14.70, 15.85, 16.20, 17.55, 17.88, 18.25, 19.40, 19.78]
GUNSHOTS_S04 = [21.10, 21.46, 22.95, 23.32, 23.68, 24.90, 25.30, 26.25, 26.62]
GUNSHOTS_AMBUSH = [28.32, 28.56, 28.82]
DRY_CLICKS = [27.58, 27.92]


# -----------------------------------------------------------------------------
# 1) Neural Arabic / Algerian Darija Voice Synthesis (edge-tts -> gTTS fallback)
# -----------------------------------------------------------------------------
async def synth_edge_one(text: str, voice: str, rate: str, pitch: str, dst_mp3: Path) -> bool:
    try:
        import edge_tts
        comm = edge_tts.Communicate(text=text, voice=voice, rate=rate, pitch=pitch)
        await comm.save(str(dst_mp3))
        return dst_mp3.exists() and dst_mp3.stat().st_size > 2000
    except Exception as e:
        print(f"  [WARN] edge-tts ({voice}) failed: {e}", flush=True)
        return False


def synth_gtts_one(text: str, dst_mp3: Path) -> bool:
    try:
        from gtts import gTTS
        tts = gTTS(text=text, lang="ar", slow=False)
        tts.save(str(dst_mp3))
        return dst_mp3.exists() and dst_mp3.stat().st_size > 1500
    except Exception as e:
        print(f"  [WARN] gTTS fallback failed: {e}", flush=True)
        return False


def synth_voice_to_wav(item: dict, tmp_dir: Path) -> Path | None:
    mp3 = tmp_dir / f"{item['id']}.mp3"
    wav = tmp_dir / f"{item['id']}.wav"
    ok = asyncio.run(synth_edge_one(item["spoken"], item["voice"], item["rate"], item["pitch"], mp3))
    if not ok:
        ok = asyncio.run(synth_edge_one(item["spoken"], item["fallback"], item["rate"], item["pitch"], mp3))
    if not ok:
        ok = asyncio.run(synth_edge_one(item["spoken"], "ar-EG-ShakirNeural", item["rate"], item["pitch"], mp3))
    if not ok:
        ok = synth_gtts_one(item["spoken"], mp3)
    if not ok:
        return None

    # Voice-specific cinema EQ, clarity presence boost, loudnorm (-14 LUFS) & optional canyon alley echo
    af_parts = [
        "silenceremove=start_periods=1:start_threshold=-42dB:start_silence=0.05",
        "highpass=f=95",
        "equalizer=f=2800:width_type=q:width=1.4:g=3.2",
        "acompressor=threshold=-18dB:ratio=3.2:attack=8:release=90:makeup=2",
    ]
    if item["speaker"] == "AMMAR":
        # Rich commanding deep boss warmth + gravelly authority
        af_parts.append("equalizer=f=155:width_type=q:width=1.2:g=4.5")
    if item.get("scream"):
        # Fierce dramatic climactic alley echo & emotional grit!
        af_parts.append("equalizer=f=1400:width_type=q:width=1.1:g=4.0")
        af_parts.append("aecho=0.85:0.72:95|210|380:0.42|0.28|0.16")
    elif item.get("reverb"):
        af_parts.append("aecho=0.90:0.80:62|140:0.22|0.12")
    af_parts.append("loudnorm=I=-14:TP=-1.2:LRA=8")
    af_parts.append("afade=t=in:st=0:d=0.025")

    max_dur = max(2.2, item["end_s"] - item["start_s"] + 0.35)
    cmd = [
        "ffmpeg", "-y", "-v", "error", "-i", str(mp3),
        "-t", f"{max_dur:.2f}",
        "-ac", "1", "-ar", str(SR),
        "-af", ",".join(af_parts),
        "-sample_fmt", "s16",
        str(wav),
    ]
    res = subprocess.run(cmd, capture_output=True)
    if res.returncode != 0 or not wav.exists():
        return None
    return wav


# -----------------------------------------------------------------------------
# 2) Cinema Stereo Soundtrack & Foley Synthesizer (numpy fast path)
# -----------------------------------------------------------------------------
def build_cinema_soundtrack(voice_wavs: list[tuple[dict, Path]], out_wav: Path):
    import numpy as np

    rng = np.random.default_rng(162026)
    n_tot = int(TOTAL_DUR * SR)
    t = np.arange(n_tot, dtype=np.float32) / SR
    mix_l = np.zeros(n_tot, dtype=np.float32)
    mix_r = np.zeros(n_tot, dtype=np.float32)

    def add_mono(start_s: float, sig: np.ndarray, gain: float = 1.0, pan: float = 0.0):
        i0 = int(start_s * SR)
        if i0 >= n_tot or len(sig) == 0:
            return
        i1 = min(n_tot, i0 + len(sig))
        seg = sig[: i1 - i0].astype(np.float32) * gain
        gl = math.sqrt(0.5 * (1.0 - max(-1.0, min(1.0, pan))))
        gr = math.sqrt(0.5 * (1.0 + max(-1.0, min(1.0, pan))))
        mix_l[i0:i1] += seg * gl
        mix_r[i0:i1] += seg * gr

    # A) Continuous atmospheric Algiers night rain (soft dual-channel filtered pink-ish noise)
    raw_l = rng.standard_normal(n_tot).astype(np.float32)
    raw_r = rng.standard_normal(n_tot).astype(np.float32)
    # Fast moving-average high-cut / rain hiss
    k = np.array([0.22, 0.36, 0.28, 0.14], dtype=np.float32)
    rain_l = np.convolve(raw_l, k, mode="same")
    rain_r = np.convolve(raw_r, k, mode="same")
    rain_env = np.where(t < 53.0, 0.048, np.maximum(0.015, 0.048 * (1.0 - (t - 53.0) / 10.0)))
    mix_l += rain_l * rain_env
    mix_r += rain_r * rain_env

    # B) Dark GTA-6 / Hans-Zimmer style orchestral minor-key score (D minor -> dawn epic fifth!)
    # Scene harmonic roots (Hz): D1=36.71, Bb0=29.14, C1=32.70, A0=27.50, F1=43.65, D2=73.42
    score = np.zeros(n_tot, dtype=np.float32)
    chords = [
        (0.0,  6.8, [73.42, 110.0, 146.83, 174.61], 0.14),  # Dm moody twilight
        (6.8,  6.6, [58.27, 87.31, 138.59, 174.61], 0.18),  # Bb tension ambush
        (13.4, 7.2, [73.42, 110.0, 146.83, 220.00], 0.20),  # Dm5 adrenaline gunfight
        (20.6, 6.8, [65.41, 98.00, 155.56, 196.00], 0.21),  # Cm heroic crossfire
        (27.4, 5.4, [55.00, 82.41, 110.00, 164.81], 0.17),  # A low tragic drop
        (32.8, 5.8, [58.27, 87.31, 130.81],         0.13),  # Sparse wounded pad
        (38.6, 14.4,[48.99, 73.42, 110.00, 116.54], 0.15),  # Sinister Ammar boss cello drone (Gm/D)
        (53.0, 9.0, [73.42, 110.0, 146.83, 220.00, 293.66], 0.29),  # EPIC GOLDEN DAWN RISE!
    ]
    for s0, dur, freqs, amp in chords:
        i0, i1 = int(s0 * SR), min(n_tot, int((s0 + dur) * SR))
        lt = np.arange(i1 - i0, dtype=np.float32) / SR
        env = np.minimum(1.0, lt / 0.55) * np.minimum(1.0, (dur - lt) / 0.65)
        pad = np.zeros(i1 - i0, dtype=np.float32)
        for fi, f in enumerate(freqs):
            det = 1.0 + 0.0028 * (fi - 1.5)
            pad += np.sin(2.0 * math.pi * f * lt) * 0.45
            pad += np.sin(2.0 * math.pi * f * det * 2.0 * lt) * 0.16
            if s0 >= 53.0:
                # Warm rising brass swell right at LAMA's scream (55.3s -> 60.5s)!
                swell = np.clip((lt - 1.6) / 2.2, 0.15, 1.45)
                pad += np.tanh(np.sin(2.0 * math.pi * f * 1.0 * lt) * 2.1) * 0.18 * swell
        score[i0:i1] += pad * env * amp / max(1.0, len(freqs) * 0.48)

    # Action tension sub-pulse during gunfight (6.8s .. 27.4s)
    beat_t = 7.0
    while beat_t < 27.2:
        step = 0.50 if beat_t < 13.4 else 0.375
        nd = int(0.24 * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        kick = np.sin(2.0 * math.pi * (42.0 + 78.0 * np.exp(-lt * 26.0)) * lt) * np.exp(-lt * 13.0)
        add_mono(beat_t, kick, 0.28 if beat_t < 13.4 else 0.36, 0.0)
        beat_t += step

    mix_l += score * 0.88
    mix_r += score * 0.92

    # C) Helper Foley generators
    def make_gunshot(pitch_scale: float = 1.0) -> np.ndarray:
        nd = int(0.62 * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        w = rng.standard_normal(nd).astype(np.float32)
        crack = w * np.exp(-lt * 52.0) * 1.15
        boom = np.sin(2.0 * math.pi * (62.0 * pitch_scale + 190.0 * np.exp(-lt * 45.0)) * lt) * np.exp(-lt * 21.0) * 0.92
        tail = np.convolve(w * np.exp(-lt * 6.8), np.ones(12, dtype=np.float32) / 12.0, mode="same") * 0.42
        return np.tanh((crack + boom + tail) * 1.85) * 0.82

    def make_casing() -> np.ndarray:
        nd = int(0.14 * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        return (np.sin(2.0 * math.pi * 4320.0 * lt) * 0.5 + np.sin(2.0 * math.pi * 6850.0 * lt) * 0.3) * np.exp(-lt * 34.0) * 0.14

    def make_ricochet() -> np.ndarray:
        nd = int(0.26 * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        f = 2400.0 * np.exp(-lt * 5.5) + 420.0
        ph = np.cumsum(f) / SR
        return np.sin(2.0 * math.pi * ph) * np.exp(-lt * 14.0) * 0.22

    def make_tire_screech(dur: float) -> np.ndarray:
        nd = int(dur * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        env = np.minimum(1.0, lt / 0.12) * np.exp(-np.maximum(0.0, lt - dur * 0.45) * 3.8)
        f = 1120.0 + 180.0 * np.sin(2.0 * math.pi * 5.2 * lt)
        ph = np.cumsum(f) / SR
        s = np.sin(2.0 * math.pi * ph) * 0.35 + np.sin(2.0 * math.pi * ph * 1.49) * 0.25 + rng.standard_normal(nd).astype(np.float32) * 0.18
        return np.tanh(s * 1.5) * env * 0.26

    def make_bass_drop(dur: float = 2.1, amp: float = 0.85) -> np.ndarray:
        nd = int(dur * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        f = 92.0 * np.exp(-lt * 1.65) + 28.0
        ph = np.cumsum(f) / SR
        w = rng.standard_normal(nd).astype(np.float32) * np.exp(-lt * 18.0) * 0.35
        return np.tanh((np.sin(2.0 * math.pi * ph) * 1.2 + w) * np.exp(-lt * 1.4)) * amp

    def make_heartbeat() -> np.ndarray:
        nd = int(0.42 * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        lub = np.sin(2.0 * math.pi * 52.0 * lt) * np.exp(-((lt - 0.055) / 0.028) ** 2)
        dub = np.sin(2.0 * math.pi * 44.0 * lt) * np.exp(-((lt - 0.225) / 0.032) ** 2) * 0.78
        return (lub + dub) * 0.56

    def make_pant_breath(dur: float = 0.68) -> np.ndarray:
        nd = int(dur * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        w = rng.standard_normal(nd).astype(np.float32)
        # Dual soft lowpass bandpass shaping -> authentic human strained breathing!
        lp = np.convolve(w, np.ones(22, dtype=np.float32) / 22.0, mode="same")
        hp = lp - np.convolve(lp, np.ones(70, dtype=np.float32) / 70.0, mode="same")
        inhale = np.exp(-((lt - dur * 0.28) / (dur * 0.14)) ** 2) * 0.72
        exhale = np.exp(-((lt - dur * 0.72) / (dur * 0.18)) ** 2) * 1.00
        tone = np.sin(2.0 * math.pi * 195.0 * lt) * exhale * 0.05
        return (hp * (inhale + exhale) * 1.8 + tone) * 0.32

    def make_boot_step() -> np.ndarray:
        nd = int(0.16 * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        heel = np.sin(2.0 * math.pi * (120.0 * np.exp(-lt * 38.0) + 46.0) * lt) * np.exp(-lt * 34.0) * 0.48
        grit = rng.standard_normal(nd).astype(np.float32) * np.exp(-lt * 28.0) * 0.20
        return heel + grit

    def make_dry_click() -> np.ndarray:
        nd = int(0.08 * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        return (np.sin(2.0 * math.pi * 2450.0 * lt) + rng.standard_normal(nd).astype(np.float32) * 0.45) * np.exp(-lt * 95.0) * 0.42

    def make_cigar_puff() -> np.ndarray:
        nd = int(0.55 * SR)
        lt = np.arange(nd, dtype=np.float32) / SR
        w = rng.standard_normal(nd).astype(np.float32)
        crackle = np.where(np.abs(w) > 2.35, w * 0.45, 0.0)
        soft = np.convolve(w, np.ones(16, dtype=np.float32) / 16.0, mode="same") * 0.22
        env = np.sin(np.clip(lt / 0.55, 0.0, 1.0) * math.pi)
        return (crackle + soft) * env * 0.26

    # Place Foley hits across the 62s timeline!
    add_mono(6.85, make_tire_screech(1.15), 0.72, -0.25)
    add_mono(7.15, make_tire_screech(0.95), 0.55, 0.30)

    for idx, gs in enumerate(GUNSHOTS_S03):
        pan = -0.35 if idx % 2 == 0 else 0.42
        add_mono(gs, make_gunshot(0.94 + (idx % 3) * 0.06), 0.54, pan)
        add_mono(gs + 0.19, make_casing(), 0.70, pan * 0.8)
        if idx in (2, 5, 8):
            add_mono(gs + 0.09, make_ricochet(), 0.55, -pan)

    for idx, gs in enumerate(GUNSHOTS_S04):
        pan = -0.25 if idx % 2 == 0 else 0.38
        add_mono(gs, make_gunshot(1.02 - (idx % 3) * 0.05), 0.56, pan)
        add_mono(gs + 0.21, make_casing(), 0.65, pan)
        if idx in (1, 4, 7):
            add_mono(gs + 0.08, make_ricochet(), 0.60, -pan)

    # Empty pistol click-click -> ambush burst -> slow-mo bass drop!
    for dc in DRY_CLICKS:
        add_mono(dc, make_dry_click(), 0.90, -0.1)
    for idx, gs in enumerate(GUNSHOTS_AMBUSH):
        add_mono(gs, make_gunshot(0.86), 0.78, 0.20 * (idx - 1))
    add_mono(28.50, make_bass_drop(2.5, 0.86), 0.90, 0.0)

    # Heavy heartbeat during shot-down & bleeding ground (29.2s .. 39.2s)
    hb = 29.4
    while hb < 39.2:
        add_mono(hb, make_heartbeat(), 0.58 if hb < 36.0 else 0.38, 0.0)
        hb += 0.92 if hb < 35.0 else 1.05

    # Realistic labored panting while wounded LAMA lies on wet asphalt (33.1s .. 43.2s)
    pt = 33.15
    while pt < 39.0:
        add_mono(pt, make_pant_breath(0.76), 0.78, -0.15)
        pt += 1.02
    add_mono(43.4, make_pant_breath(0.68), 0.42, -0.25)

    # AMMAR's menacing slow leather boot steps & glowing cigar inhales!
    for st_t in [38.75, 39.58, 40.42, 41.25, 42.10, 42.95, 43.78]:
        add_mono(st_t, make_boot_step(), 0.62, 0.12)
    for cp_t in [41.7, 44.3, 47.6, 49.9]:
        add_mono(cp_t, make_cigar_puff(), 0.82, 0.28)

    # Gang leaves — rapid footsteps & getaway screech!
    add_mono(52.35, make_tire_screech(1.35), 0.68, 0.35)

    # CLIMACTIC DAWN SCREAM IMPACT BOOM (55.25s) + epic transition whoosh (60.2s)!
    add_mono(55.22, make_bass_drop(3.2, 0.95), 0.95, 0.0)
    nd_w = int(1.6 * SR)
    lt_w = np.arange(nd_w, dtype=np.float32) / SR
    whoosh = np.convolve(rng.standard_normal(nd_w).astype(np.float32), np.ones(18, dtype=np.float32) / 18.0, mode="same")
    whoosh *= np.sin(lt_w / 1.6 * math.pi) ** 2 * 0.42
    add_mono(60.15, whoosh, 0.85, 0.0)

    # D) Build smooth sidechain ducking envelope wherever LAMA/AMMAR/GANG speaks so Darija is 100% CRYSTAL CLEAR!
    duck = np.ones(n_tot, dtype=np.float32)
    loaded_voices = []
    for item, wp in voice_wavs:
        with wave.open(str(wp), "rb") as wf:
            frames = wf.readframes(wf.getnframes())
        arr = np.frombuffer(frames, dtype=np.int16).astype(np.float32) / 32768.0
        i0 = int(item["start_s"] * SR)
        i1 = min(n_tot, i0 + len(arr))
        if i1 > i0:
            loaded_voices.append((item, i0, arr[: i1 - i0]))
            pad_s = int(0.18 * SR)
            d0, d1 = max(0, i0 - pad_s), min(n_tot, i1 + pad_s)
            duck[d0:d1] = np.minimum(duck[d0:d1], 0.34)

    # Smooth duck envelope slightly
    sm_k = np.ones(int(0.06 * SR), dtype=np.float32) / int(0.06 * SR)
    duck = np.convolve(duck, sm_k, mode="same")
    mix_l *= duck
    mix_r *= duck

    # Mix crystal-clear dialogue on top!
    for item, i0, arr in loaded_voices:
        pan = -0.08 if item["speaker"] == "LAMA" else (0.12 if item["speaker"] == "AMMAR" else 0.0)
        gl = math.sqrt(0.5 * (1.0 - pan))
        gr = math.sqrt(0.5 * (1.0 + pan))
        g = item["gain"]
        mix_l[i0 : i0 + len(arr)] += arr * g * gl
        mix_r[i0 : i0 + len(arr)] += arr * g * gr

    # Smooth global fade-in (0.4s) & fade-out (0.7s) + soft cinematic master limiter
    fi = int(0.40 * SR)
    fo = int(0.70 * SR)
    mix_l[:fi] *= np.linspace(0.0, 1.0, fi, dtype=np.float32)
    mix_r[:fi] *= np.linspace(0.0, 1.0, fi, dtype=np.float32)
    mix_l[-fo:] *= np.linspace(1.0, 0.0, fo, dtype=np.float32)
    mix_r[-fo:] *= np.linspace(1.0, 0.0, fo, dtype=np.float32)

    mix_l = np.tanh(mix_l * 1.12) * 0.93
    mix_r = np.tanh(mix_r * 1.12) * 0.93

    stereo = np.empty(n_tot * 2, dtype=np.int16)
    stereo[0::2] = np.clip(mix_l * 32767.0, -32767, 32767).astype(np.int16)
    stereo[1::2] = np.clip(mix_r * 32767.0, -32767, 32767).astype(np.int16)

    with wave.open(str(out_wav), "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(stereo.tobytes())


# -----------------------------------------------------------------------------
# 3) Fast Pre-Rendered Procedural VFX Overlay Layers (Rain, Embers, Smoke, Vignette)
# -----------------------------------------------------------------------------
def generate_vfx_overlays(tmp_dir: Path):
    from PIL import Image, ImageDraw, ImageFilter

    rng = random.Random(1616)

    # Tall tileable diagonal night rain streaks (1920 x 2160 RGBA)
    rain = Image.new("RGBA", (W, H * 2), (0, 0, 0, 0))
    rd = ImageDraw.Draw(rain)
    for _ in range(950):
        x = rng.randint(0, W)
        y = rng.randint(0, H * 2 - 80)
        length = rng.randint(26, 72)
        alpha = rng.randint(28, 86)
        rd.line([(x, y), (x - length // 6, y + length)], fill=(195, 222, 248, alpha), width=1)
    rain_p = tmp_dir / "vfx_rain.png"
    rain.save(rain_p)

    # Glowing golden rising embers & battle sparks (1920 x 2160 RGBA)
    emb = Image.new("RGBA", (W, H * 2), (0, 0, 0, 0))
    ed = ImageDraw.Draw(emb)
    for _ in range(240):
        x = rng.randint(0, W)
        y = rng.randint(0, H * 2)
        r = rng.randint(2, 6)
        a = rng.randint(90, 215)
        ed.ellipse([x - r * 2, y - r * 2, x + r * 2, y + r * 2], fill=(255, 130, 25, a // 3))
        ed.ellipse([x - r, y - r, x + r, y + r], fill=(255, 220, 120, a))
    emb = emb.filter(ImageFilter.GaussianBlur(radius=1.1))
    emb_p = tmp_dir / "vfx_embers.png"
    emb.save(emb_p)

    # Translucent drifting cigar smoke cloud strip (1920 x 1400 RGBA)
    smk = Image.new("RGBA", (W, 1400), (0, 0, 0, 0))
    sd = ImageDraw.Draw(smk)
    for _ in range(55):
        cx = rng.randint(int(W * 0.25), int(W * 0.85))
        cy = rng.randint(150, 1250)
        rx = rng.randint(70, 210)
        ry = rng.randint(50, 140)
        a = rng.randint(14, 34)
        sd.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=(228, 218, 205, a))
    smk = smk.filter(ImageFilter.GaussianBlur(radius=42))
    smk_p = tmp_dir / "vfx_smoke.png"
    smk.save(smk_p)

    # Soft crimson pulse vignette (for wounded LAMA shots s05 & s06)
    cv = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    cd = ImageDraw.Draw(cv)
    for step in range(42):
        frac = step / 42.0
        a = int((1.0 - frac) ** 2.3 * 135)
        pad_x = int(frac * W * 0.28)
        pad_y = int(frac * H * 0.28)
        cd.rectangle([pad_x, pad_y, W - pad_x, H - pad_y], outline=(165, 12, 18, a), width=12)
    cv = cv.filter(ImageFilter.GaussianBlur(radius=28))
    cv_p = tmp_dir / "vfx_crimson.png"
    cv.save(cv_p)

    # Solid black anamorphic cinema bar (1920 x 92 RGB) for smooth letterbox opening
    bar = Image.new("RGB", (W, 92), (0, 0, 0))
    bar_p = tmp_dir / "vfx_bar.png"
    bar.save(bar_p)

    return rain_p, emb_p, smk_p, cv_p, bar_p


def prep_overscan_plate(src: Path, dst: Path, grade: str):
    from PIL import Image, ImageEnhance, ImageOps

    im = Image.open(src).convert("RGB")
    im = ImageOps.exif_transpose(im)
    # Upscale cleanly to 2304x1296 (1.2x 1080p headroom for buttery Ken Burns & recoil shake!)
    tw, th = 2304, 1296
    sw, sh = im.size
    sc = max(tw / sw, th / sh)
    nw, nh = int(sw * sc + 0.5), int(sh * sc + 0.5)
    im = im.resize((nw, nh), Image.Resampling.LANCZOS)
    ox, oy = (nw - tw) // 2, (nh - th) // 2
    im = im.crop((ox, oy, ox + tw, oy + th))

    if grade == "blue_hour":
        im = ImageEnhance.Contrast(im).enhance(1.14)
        im = ImageEnhance.Color(im).enhance(1.12)
    elif grade == "noir_amber":
        im = ImageEnhance.Contrast(im).enhance(1.20)
        im = ImageEnhance.Color(im).enhance(1.10)
    elif grade == "fire_teal":
        im = ImageEnhance.Contrast(im).enhance(1.22)
        im = ImageEnhance.Color(im).enhance(1.22)
    elif grade == "hit_crimson":
        im = ImageEnhance.Contrast(im).enhance(1.24)
        im = ImageEnhance.Brightness(im).enhance(0.92)
    elif grade == "wound_warm":
        im = ImageEnhance.Contrast(im).enhance(1.18)
        im = ImageEnhance.Color(im).enhance(1.06)
    elif grade == "amber_smoke":
        im = ImageEnhance.Contrast(im).enhance(1.18)
        im = ImageEnhance.Color(im).enhance(1.14)
    elif grade == "dawn_gold":
        im = ImageEnhance.Contrast(im).enhance(1.18)
        im = ImageEnhance.Color(im).enhance(1.26)
        im = ImageEnhance.Brightness(im).enhance(1.03)

    im.save(dst, "JPEG", quality=93)


# -----------------------------------------------------------------------------
# 4) Render Each 1080p Shot Clip with Smooth Camera Motion, Shake & VFX
# -----------------------------------------------------------------------------
def build_flash_expr(rel_times: list[float], strength: float = 0.24, width_s: float = 0.09) -> str:
    if not rel_times:
        return "0"
    terms = [f"{strength:.3f}*exp(-pow((t-{rt:.3f})/{width_s:.3f},2))" for rt in rel_times]
    return "+".join(terms)


def render_shot_clip(
    shot: tuple,
    plate: Path,
    rain_p: Path,
    emb_p: Path,
    smk_p: Path,
    cv_p: Path,
    bar_p: Path,
    out_mp4: Path,
):
    sid, _, start_s, dur, motion, _, extra = shot
    n_frames = int(round(dur * FPS))

    # Motion crop/zoompan on 2304x1296 plate -> 1920x1080 @ 24fps
    if motion == "zoom_in_right":
        zp = f"zoompan=z='1.02+0.12*on/{n_frames}':x='(iw-iw/zoom)*0.68':y='(ih-ih/zoom)*0.42':d={n_frames}:s={W}x{H}:fps={FPS}"
    elif motion == "push_center":
        zp = f"zoompan=z='1.02+0.15*on/{n_frames}':x='(iw-iw/zoom)*0.50':y='(ih-ih/zoom)*0.48':d={n_frames}:s={W}x{H}:fps={FPS}"
    elif motion == "action_shake_l":
        zp = (
            f"zoompan=z='1.06+0.11*on/{n_frames}+0.014*abs(sin(on*1.35))':"
            f"x='(iw-iw/zoom)*(0.38+0.10*on/{n_frames})+10*sin(on*2.9)':"
            f"y='(ih-ih/zoom)*0.45+7*cos(on*3.7)':d={n_frames}:s={W}x{H}:fps={FPS}"
        )
    elif motion == "action_pan_r":
        zp = (
            f"zoompan=z='1.08+0.10*on/{n_frames}+0.012*abs(sin(on*1.15))':"
            f"x='(iw-iw/zoom)*(0.34+0.26*on/{n_frames})+8*sin(on*2.4)':"
            f"y='(ih-ih/zoom)*0.42+6*cos(on*3.1)':d={n_frames}:s={W}x{H}:fps={FPS}"
        )
    elif motion == "hit_drop_slow":
        # Sudden shock zoom & shake right at ambush burst (~1.0s into shot), then tragic slow pull back
        zp = (
            f"zoompan=z='if(lt(on,22),1.05,1.18-0.11*(on-22)/{max(1, n_frames - 22)})':"
            f"x='(iw-iw/zoom)*0.44+if(between(on,22,42),18*sin(on*4.5)*exp(-(on-22)*0.12),0)':"
            f"y='(ih-ih/zoom)*(0.38+0.18*on/{n_frames})+if(between(on,22,42),14*cos(on*5.1)*exp(-(on-22)*0.12),0)':"
            f"d={n_frames}:s={W}x{H}:fps={FPS}"
        )
    elif motion == "breathe_close":
        # Ground-level slow push with gentle labored breathing camera rise/fall!
        zp = (
            f"zoompan=z='1.04+0.13*on/{n_frames}+0.008*sin(on*0.26)':"
            f"x='(iw-iw/zoom)*0.48':"
            f"y='(ih-ih/zoom)*0.46+4*sin(on*0.26)':d={n_frames}:s={W}x{H}:fps={FPS}"
        )
    elif motion == "ammar_crop_push":
        # Cleanly centers onto menacing AMMAR & his glowing cigar (cropping far upper-left edge cleanly!)
        zp = (
            f"zoompan=z='1.18+0.16*on/{n_frames}':"
            f"x='(iw-iw/zoom)*0.66':"
            f"y='(ih-ih/zoom)*0.44':d={n_frames}:s={W}x{H}:fps={FPS}"
        )
    elif motion == "confront_drift":
        # Dramatic two-shot slow oscillating drift between Ammar's cigar & wounded glaring Lama
        zp = (
            f"zoompan=z='1.06+0.11*on/{n_frames}':"
            f"x='(iw-iw/zoom)*(0.58-0.20*sin(on*0.022))':"
            f"y='(ih-ih/zoom)*0.44':d={n_frames}:s={W}x{H}:fps={FPS}"
        )
    else:  # rise_epic_zoom
        # Trembling slow build -> explosive dawn push-in right when LAMA unleashes his scream (~2.2s in)!
        zp = (
            f"zoompan=z='if(lt(on,52),1.03+0.04*on/52,1.07+0.20*(on-52)/{max(1, n_frames - 52)})':"
            f"x='(iw-iw/zoom)*0.50+if(between(on,54,132),7*sin(on*3.8),0)':"
            f"y='(ih-ih/zoom)*(0.56-0.20*on/{n_frames})+if(between(on,54,132),5*cos(on*4.3),0)':"
            f"d={n_frames}:s={W}x{H}:fps={FPS}"
        )

    inputs = ["-i", str(plate)]
    fc = [f"[0:v]{zp},setpts=PTS-STARTPTS,format=rgba[base]"]
    cur = "base"
    in_idx = 1

    # Add animated diagonal falling rain on night scenes (y in [-H, 0) continuously downward!)
    if extra in ("rain", "rain_flare", "gunfight1", "gunfight2", "impact", "heartbeat", "cigar1", "cigar2"):
        inputs += ["-loop", "1", "-framerate", str(FPS), "-t", f"{dur:.3f}", "-i", str(rain_p)]
        fc.append(
            f"[{cur}][{in_idx}:v]overlay=x='0':y='mod(t*880,{H})-{H}':shortest=1:format=auto[v_rain]"
        )
        cur = "v_rain"
        in_idx += 1

    # Add rising glowing golden battle embers & dawn sparks!
    if extra in ("gunfight1", "gunfight2", "climax"):
        inputs += ["-loop", "1", "-framerate", str(FPS), "-t", f"{dur:.3f}", "-i", str(emb_p)]
        spd = 175 if extra == "climax" else 260
        fc.append(
            f"[{cur}][{in_idx}:v]overlay=x='18*sin(t*1.7)':y='-mod(t*{spd},{H})':shortest=1:format=auto[v_emb]"
        )
        cur = "v_emb"
        in_idx += 1

    # Add slowly rising translucent cigar smoke wisps on AMMAR's scenes!
    if extra in ("cigar1", "cigar2"):
        inputs += ["-loop", "1", "-framerate", str(FPS), "-t", f"{dur:.3f}", "-i", str(smk_p)]
        fc.append(
            f"[{cur}][{in_idx}:v]overlay=x='-35*sin(t*0.55)':y='120-t*34':shortest=1:format=auto[v_smk]"
        )
        cur = "v_smk"
        in_idx += 1

    # Add pulsing crimson wounded vignette on s05 & s06!
    if extra in ("impact", "heartbeat"):
        inputs += ["-loop", "1", "-framerate", str(FPS), "-t", f"{dur:.3f}", "-i", str(cv_p)]
        fc.append(f"[{in_idx}:v]colorchannelmixer=aa=0.72[cv_a]")
        fc.append(f"[{cur}][cv_a]overlay=0:0:shortest=1:format=auto[v_cv]")
        cur = "v_cv"
        in_idx += 1

    # Convert to yuv420p-safe pipeline + synchronized muzzle flash brightness spikes + cinema vignette
    post = ["format=yuv420p", "vignette=angle=PI/4.6"]
    if extra == "gunfight1":
        rels = [g - start_s for g in GUNSHOTS_S03 if 0.0 < g - start_s < dur]
        bexpr = build_flash_expr(rels, 0.22, 0.075)
        post.append(f"eq=brightness='{bexpr}':eval=frame")
    elif extra == "gunfight2":
        rels = [g - start_s for g in GUNSHOTS_S04 if 0.0 < g - start_s < dur]
        bexpr = build_flash_expr(rels, 0.24, 0.075)
        post.append(f"eq=brightness='{bexpr}':eval=frame")
    elif extra == "impact":
        rels = [g - start_s for g in GUNSHOTS_AMBUSH if 0.0 < g - start_s < dur]
        bexpr = build_flash_expr(rels, 0.36, 0.11)
        post.append(f"eq=brightness='{bexpr}':eval=frame")
    elif extra == "climax":
        # Golden dawn shockwave brightness pulse right at LAMA's scream (2.3s) + seamless bright transition at end!
        post.append(
            f"eq=brightness='0.24*exp(-pow((t-2.30)/0.38,2))+0.65*if(gt(t,{dur - 1.35:.2f}),pow((t-{dur - 1.35:.2f})/1.35,2.2),0)':eval=frame"
        )

    # Subtle fade in on very first shot, brief dramatic dip into s09
    if sid == "s01":
        post.append("fade=t=in:st=0:d=0.85")
    elif sid != "s09":
        post.append("fade=t=in:st=0:d=0.12")
    if sid == "s08":
        post.append(f"fade=t=out:st={dur - 0.55:.2f}:d=0.55")
    elif sid != "s09":
        post.append(f"fade=t=out:st={dur - 0.12:.2f}:d=0.12")

    # Anamorphic 2.39:1 cinema letterbox bars (92px top & bottom)
    if extra != "climax":
        post.append("drawbox=x=0:y=0:w=iw:h=92:color=black:t=fill")
        post.append("drawbox=x=0:y=ih-92:w=iw:h=92:color=black:t=fill")
        fc.append(f"[{cur}]{','.join(post)}[vout]")
    else:
        # On climactic s09: bars GLIDE OPEN via universal overlay expression -> seamless flash into live 3D game!
        post.append("fade=t=in:st=0:d=0.45")
        fc.append(f"[{cur}]{','.join(post)}[v_prebar]")
        inputs += ["-loop", "1", "-framerate", str(FPS), "-t", f"{dur:.3f}", "-i", str(bar_p)]
        bi = in_idx
        bar_open = dur - 1.85
        fc.append(f"[{bi}:v]split[bt][bb]")
        fc.append(
            f"[v_prebar][bt]overlay=x=0:y='if(lt(t,{bar_open:.2f}),0,-min(94,(t-{bar_open:.2f})*70))':shortest=1[v_b1]"
        )
        fc.append(
            f"[v_b1][bb]overlay=x=0:y='if(lt(t,{bar_open:.2f}),{H - 92},{H - 92}+min(94,(t-{bar_open:.2f})*70))':shortest=1,"
            f"fade=t=out:st={dur - 0.45:.2f}:d=0.45:color=white[vout]"
        )

    cmd = [
        "ffmpeg", "-y", "-v", "error",
        *inputs,
        "-filter_complex", ";".join(fc),
        "-map", "[vout]",
        "-r", str(FPS),
        "-t", f"{dur:.3f}",
        "-c:v", "libx264", "-preset", "veryfast", "-crf", "20",
        "-pix_fmt", "yuv420p",
        str(out_mp4),
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(f"ffmpeg failed on {sid}:\n{res.stderr}")


def write_subtitles_json(dst_json: Path):
    cues = [
        {
            "startMs": 150,
            "endMs": 2800,
            "speaker": "TITLE",
            "speakerAr": "الجزائر العاصمة · باب الوادي — 01:16 ليلاً",
            "ar": "ALGER HOMTI 16 · الفصل الأول: الخيانة",
            "en": "ALGIERS — BAB EL OUED · CHAPTER I: THE BETRAYAL",
        }
    ]
    for v in VOICE_LINES:
        cues.append({
            "startMs": int(round(v["start_s"] * 1000)),
            "endMs": int(round(v["end_s"] * 1000)),
            "speaker": v["speaker"],
            "speakerAr": v["speaker_ar"],
            "ar": v["sub_ar"],
            "en": v["sub_en"],
        })
    cues.append({
        "startMs": 59900,
        "endMs": 62000,
        "speaker": "TITLE",
        "speakerAr": "الجزائر حومتي 16",
        "ar": "الإنتقام يبدأ الآن...",
        "en": "THE COMEBACK BEGINS...",
    })
    dst_json.parent.mkdir(parents=True, exist_ok=True)
    dst_json.write_text(json.dumps({"durationMs": int(TOTAL_DUR * 1000), "cues": cues}, ensure_ascii=False, indent=2), encoding="utf-8")


def main():
    if len(sys.argv) < 3:
        print("Usage: build_story_intro_video.py <out_mp4> <out_subtitles_json>")
        sys.exit(1)

    out_mp4 = Path(sys.argv[1])
    out_json = Path(sys.argv[2])
    out_mp4.parent.mkdir(parents=True, exist_ok=True)
    out_json.parent.mkdir(parents=True, exist_ok=True)

    # Verify all 9 master story plates exist
    for sid, fn, *_ in SHOTS:
        p = STORY_DIR / fn
        if not p.is_file():
            raise FileNotFoundError(f"Missing story frame plate {sid}: {p}")

    with tempfile.TemporaryDirectory(prefix="alger_story_v10_") as td:
        tmp = Path(td)
        print("[1/5] Synthesizing 9 crystal-clear Algerian Darija voice lines (LAMA & AMMAR)...", flush=True)
        voice_wavs: list[tuple[dict, Path]] = []
        for item in VOICE_LINES:
            wp = synth_voice_to_wav(item, tmp)
            if wp:
                voice_wavs.append((item, wp))
                print(f"  [OK] {item['id']} ({item['speaker']}) -> {wp.stat().st_size // 1024} KB", flush=True)
            else:
                print(f"  [WARN] {item['id']} unavailable (continuing with Foley + subtitle)", flush=True)
        print(f"  => Synthesized {len(voice_wavs)}/{len(VOICE_LINES)} neural Darija voice clips.", flush=True)

        print("[2/5] Composing 62.0s stereo cinematic score, gunfire, heartbeat, panting & cigar Foley...", flush=True)
        audio_wav = tmp / "story_soundtrack.wav"
        build_cinema_soundtrack(voice_wavs, audio_wav)
        print(f"  [OK] Soundtrack WAV = {audio_wav.stat().st_size / 1048576:.2f} MB", flush=True)

        print("[3/5] Generating procedural VFX overlay layers (rain, embers, cigar smoke, crimson vignette)...", flush=True)
        rain_p, emb_p, smk_p, cv_p, bar_p = generate_vfx_overlays(tmp)

        print("[4/5] Rendering 9 Full-HD 1920x1080 @ 24fps animated story shots...", flush=True)
        clip_paths = []
        for shot in SHOTS:
            sid, fn, _, dur, _, grade, _ = shot
            plate = tmp / f"{sid}_plate.jpg"
            prep_overscan_plate(STORY_DIR / fn, plate, grade)
            c_mp4 = tmp / f"{sid}.mp4"
            render_shot_clip(shot, plate, rain_p, emb_p, smk_p, cv_p, bar_p, c_mp4)
            clip_paths.append(c_mp4)
            print(f"  [OK] {sid} ({dur:.1f}s) -> {c_mp4.stat().st_size // 1024} KB", flush=True)

        print("[5/5] Concatenating & encoding fastdecode Android MP4 (H.264 + AAC 192kbps stereo)...", flush=True)
        concat_txt = tmp / "concat.txt"
        concat_txt.write_text("\n".join(f"file '{p}'" for p in clip_paths) + "\n", encoding="utf-8")

        cmd = [
            "ffmpeg", "-y", "-v", "error",
            "-f", "concat", "-safe", "0", "-i", str(concat_txt),
            "-i", str(audio_wav),
            "-map", "0:v:0", "-map", "1:a:0",
            "-t", f"{TOTAL_DUR:.2f}",
            "-c:v", "libx264", "-profile:v", "main", "-level", "4.1",
            "-preset", "fast", "-tune", "fastdecode", "-crf", "23",
            "-pix_fmt", "yuv420p", "-g", "48",
            "-c:a", "aac", "-b:a", "192k", "-ar", "44100", "-ac", "2",
            "-movflags", "+faststart",
            str(out_mp4),
        ]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode != 0:
            raise RuntimeError(f"Final MP4 mux failed:\n{res.stderr}")

        write_subtitles_json(out_json)
        sz_mb = out_mp4.stat().st_size / 1048576.0
        print(f"==> BUILT STORY INTRO FILM: {out_mp4} ({sz_mb:.2f} MB, {TOTAL_DUR:.1f}s, 1920x1080 @ {FPS}fps)", flush=True)
        print(f"==> WROTE SUBTITLES JSON:   {out_json}", flush=True)


if __name__ == "__main__":
    main()
