#!/usr/bin/env python3
"""
ALGER HOMTI 16 — v16.0.0 TITAN ENGINE
Original Cinematic Mediterranean / Andalusi-Orchestral Intro & Lobby Theme Generator.

Synthesizes a lush, warm, seamlessly looping 32-second stereo soundtrack featuring:
  - Warm analog cello/string pad ensemble (D minor / Andalusi Hijaz cadence: Dm -> Bbmaj7 -> C -> A7/C#)
  - Expressive plucked acoustic oud / nylon guitar arpeggios (Karplus-Strong physical modeling!)
  - Soft reverberant felt piano melody & sunlit Algiers bay shimmer harmonics
  - Subtle deep warm frame-drum (bendir/darbuka-inspired) cinematic pulse
  - Stereo Schroeder algorithmic hall reverb + soft analog tape saturation + seamless crossfade loop

Outputs a 44.1 kHz stereo 16-bit WAV (and optionally encodes to compact 128 kbps OGG via ffmpeg).
100% original procedural DSP — zero copyrighted samples!
"""
import math
import os
import shutil
import struct
import subprocess
import sys
import wave

SAMPLE_RATE = 44100
DURATION_S = 32.0
BPM = 90.0
BEAT_S = 60.0 / BPM  # 0.66667 s -> 48 beats = 12 bars of 4/4 (32.0s exact!)


def midi_to_hz(m: float) -> float:
    return 440.0 * (2.0 ** ((m - 69.0) / 12.0))


def synthesize_numpy(wav_path: str) -> None:
    import numpy as np

    n = int(SAMPLE_RATE * DURATION_S)
    t = np.arange(n, dtype=np.float64) / SAMPLE_RATE
    left = np.zeros(n, dtype=np.float64)
    right = np.zeros(n, dtype=np.float64)

    # 8-chord warm cinematic Mediterranean / Andalusi progression (1.5 bars = 4.0s each, 8 * 4s = 32s exact!)
    chords = [
        # (bass, pad voices MIDI)
        (38, [50, 57, 62, 65]),      # Dm (D2 | D3 A3 D4 F4)
        (46, [53, 58, 62, 65]),      # Bbmaj7/F
        (48, [55, 60, 64, 67]),      # C
        (45, [52, 57, 61, 64]),      # A7 (Andalusi Hijaz C#!)
        (38, [50, 57, 62, 65]),      # Dm
        (43, [50, 55, 58, 62]),      # Gm
        (46, [50, 58, 62, 69]),      # Bbmaj7
        (45, [52, 57, 61, 67]),      # A7sus/b9 glow back to Dm
    ]
    chord_len = DURATION_S / len(chords)  # 4.0 s

    # 1. Lush detuned stereo string/cello pad ensemble with smooth raised-cosine crossfades
    rng = np.random.default_rng(202616)
    for ci, (bass, voices) in enumerate(chords):
        t0 = ci * chord_len
        i0 = int(t0 * SAMPLE_RATE)
        seg_n = int((chord_len + 0.9) * SAMPLE_RATE)
        lt = np.arange(seg_n, dtype=np.float64) / SAMPLE_RATE

        # Smooth swell envelope that overlaps neatly across bar boundaries
        atk = np.clip(lt / 0.85, 0.0, 1.0)
        rel = np.clip((chord_len + 0.85 - lt) / 0.95, 0.0, 1.0)
        env = 0.5 * (1.0 - np.cos(np.pi * atk)) * 0.5 * (1.0 - np.cos(np.pi * rel))

        # Deep warm bass cello + sub harmonic
        bf = midi_to_hz(bass)
        vib = 1.0 + 0.0022 * np.sin(2.0 * math.pi * 4.4 * lt)
        b_sig = (
            0.55 * np.sin(2.0 * math.pi * bf * lt)
            + 0.28 * np.sin(2.0 * math.pi * bf * 2.0 * vib * lt)
            + 0.12 * np.sin(2.0 * math.pi * bf * 3.0 * lt)
        ) * env * 0.20

        pad_l = b_sig.copy()
        pad_r = b_sig.copy()
        for vi, vm in enumerate(voices):
            f = midi_to_hz(vm)
            pan = (vi / max(len(voices) - 1, 1)) * 0.72 - 0.36
            gl = math.cos((pan + 1.0) * math.pi * 0.25)
            gr = math.sin((pan + 1.0) * math.pi * 0.25)
            ph = rng.uniform(0.0, 2.0 * math.pi)
            d1 = 1.0 - 0.0028
            d2 = 1.0 + 0.0031
            v_l = (
                0.58 * np.sin(2.0 * math.pi * f * d1 * lt + ph)
                + 0.24 * np.sin(2.0 * math.pi * f * 2.0 * d1 * lt + ph * 0.5)
                + 0.09 * np.sin(2.0 * math.pi * f * 3.0 * d1 * lt)
            )
            v_r = (
                0.58 * np.sin(2.0 * math.pi * f * d2 * lt + ph + 0.7)
                + 0.24 * np.sin(2.0 * math.pi * f * 2.0 * d2 * lt + ph * 0.5 + 0.4)
                + 0.09 * np.sin(2.0 * math.pi * f * 3.0 * d2 * lt)
            )
            pad_l += v_l * env * 0.072 * gl
            pad_r += v_r * env * 0.072 * gr

        idx = (i0 + np.arange(seg_n)) % n
        left[idx] += pad_l
        right[idx] += pad_r

    # 2. Karplus-Strong plucked Andalusi oud / nylon-string arpeggios (crisp, silky, acoustic!)
    def synth_pluck(freq: float, dur_s: float, brightness: float = 0.52) -> np.ndarray:
        p = max(12, int(round(SAMPLE_RATE / freq)))
        total = int(dur_s * SAMPLE_RATE)
        out = np.zeros(total, dtype=np.float64)
        # Warm smoothed burst excitation (sounds like nylon/oud plectrum instead of harsh buzz)
        burst = rng.uniform(-1.0, 1.0, p)
        burst = np.convolve(burst, [0.2, 0.3, 0.3, 0.2], mode="same")
        burst -= np.mean(burst)
        out[:p] = burst
        decay = 0.9962 - 0.0008 * (1.0 - brightness)
        b0 = 0.50 + 0.18 * brightness
        b1 = 1.0 - b0
        # Vectorized chunk-by-period Karplus-Strong (ultra-fast in Python!)
        cur = burst.copy()
        pos = p
        while pos < total:
            nxt = np.empty(p, dtype=np.float64)
            nxt[0] = decay * (b0 * cur[0] + b1 * cur[-1])
            nxt[1:] = decay * (b0 * cur[1:] + b1 * cur[:-1])
            take = min(p, total - pos)
            out[pos : pos + take] = nxt[:take]
            cur = nxt
            pos += take
        env_p = np.exp(-np.arange(total) / (SAMPLE_RATE * dur_s * 0.48))
        fade_in = np.clip(np.arange(total) / 90.0, 0.0, 1.0)
        return out * env_p * fade_in

    arp_patterns = [
        [0, 1, 2, 3, 2, 1, 3, 2, 1, 2, 3, 1],
        [0, 2, 1, 3, 2, 0, 3, 2, 1, 3, 2, 1],
    ]
    step_s = chord_len / 12.0  # delicate rolling 12/8 Mediterranean pulse (0.3333s!)
    for ci, (_, voices) in enumerate(chords):
        pat = arp_patterns[ci % 2]
        for si, vi in enumerate(pat):
            t0 = ci * chord_len + si * step_s
            note = voices[vi] + (12 if si in (3, 7, 10) else 0)
            sig = synth_pluck(midi_to_hz(note), 1.65, brightness=0.58 if si % 3 == 0 else 0.42)
            vel = 0.115 if si % 3 == 0 else 0.072
            pan = -0.35 + 0.70 * ((si % 4) / 3.0)
            gl = math.cos((pan + 1.0) * math.pi * 0.25)
            gr = math.sin((pan + 1.0) * math.pi * 0.25)
            i0 = int(t0 * SAMPLE_RATE)
            idx = (i0 + np.arange(len(sig))) % n
            left[idx] += sig * vel * gl
            right[idx] += sig * vel * gr

    # 3. Expressive felt piano / cinematic Andalusi Hijaz lead motif (D5 E5 F5 A5 G5 F5 E5 C#5 D5...)
    melody = [
        (0.66, 74, 2.2, 0.14), (2.66, 77, 1.5, 0.13),
        (4.00, 76, 1.8, 0.12), (5.66, 74, 2.2, 0.13),
        (8.00, 79, 2.1, 0.14), (10.00, 77, 1.9, 0.12),
        (12.00, 76, 1.6, 0.13), (13.66, 73, 2.4, 0.15),  # Hijaz C#5!
        (16.00, 74, 2.6, 0.15), (18.66, 81, 1.8, 0.14),
        (20.00, 79, 1.9, 0.13), (22.00, 77, 2.0, 0.13),
        (24.00, 76, 1.7, 0.13), (25.66, 74, 1.6, 0.12),
        (27.33, 77, 1.4, 0.12), (28.66, 73, 2.9, 0.14),
    ]
    for t0, note, dur, amp in melody:
        mn = int((dur + 0.8) * SAMPLE_RATE)
        mt = np.arange(mn, dtype=np.float64) / SAMPLE_RATE
        f = midi_to_hz(note)
        atk = np.clip(mt / 0.022, 0.0, 1.0)
        dec = np.exp(-mt / (dur * 0.58))
        # Warm felt piano timbre (rich fundamental + gentle 2nd/3rd harmonics + subtle string chorus)
        sig = (
            0.66 * np.sin(2.0 * math.pi * f * mt)
            + 0.22 * np.sin(2.0 * math.pi * f * 2.0 * mt) * np.exp(-mt * 1.4)
            + 0.08 * np.sin(2.0 * math.pi * f * 3.0 * mt) * np.exp(-mt * 2.6)
            + 0.04 * np.sin(2.0 * math.pi * f * 4.006 * mt) * np.exp(-mt * 4.0)
        ) * atk * dec * amp
        i0 = int(t0 * SAMPLE_RATE)
        idx = (i0 + np.arange(mn)) % n
        left[idx] += sig * 0.78
        right[idx] += sig * 0.86

    # 4. Soft deep cinematic bendir / frame-drum heartbeat pulse (subtle, classy, never harsh!)
    for bi in range(int(DURATION_S / (BEAT_S * 2.0))):
        t0 = bi * BEAT_S * 2.0
        dn = int(0.45 * SAMPLE_RATE)
        dt = np.arange(dn, dtype=np.float64) / SAMPLE_RATE
        is_down = (bi % 3 == 0)
        f_start = 96.0 if is_down else 128.0
        f_end = 52.0 if is_down else 74.0
        phase = 2.0 * math.pi * (f_end * dt + (f_start - f_end) * (1.0 - np.exp(-dt * 18.0)) / 18.0)
        drum = np.sin(phase) * np.exp(-dt * (6.2 if is_down else 11.0)) * np.clip(dt / 0.008, 0.0, 1.0)
        amp = 0.13 if is_down else 0.055
        i0 = int(t0 * SAMPLE_RATE)
        idx = (i0 + np.arange(dn)) % n
        left[idx] += drum * amp
        right[idx] += drum * amp * (1.0 if is_down else 0.90)

    # 5. Seamless circular multi-tap stereo Mediterranean hall reverb!
    taps_l = [(0.043, 0.24), (0.089, 0.19), (0.147, 0.15), (0.223, 0.11), (0.317, 0.08), (0.431, 0.05)]
    taps_r = [(0.053, 0.24), (0.101, 0.19), (0.163, 0.15), (0.241, 0.11), (0.337, 0.08), (0.461, 0.05)]
    wet_l = np.zeros(n, dtype=np.float64)
    wet_r = np.zeros(n, dtype=np.float64)
    for d_s, g in taps_l:
        k = int(d_s * SAMPLE_RATE)
        wet_l += np.roll(left, k) * g + np.roll(right, k + 131) * (g * 0.35)
    for d_s, g in taps_r:
        k = int(d_s * SAMPLE_RATE)
        wet_r += np.roll(right, k) * g + np.roll(left, k + 173) * (g * 0.35)

    # One-pole gentle low-pass warm sheen on reverb tail
    kernel = np.array([0.15, 0.22, 0.26, 0.22, 0.15])
    wet_l = np.convolve(np.pad(wet_l, 2, mode="wrap"), kernel, mode="valid")
    wet_r = np.convolve(np.pad(wet_r, 2, mode="wrap"), kernel, mode="valid")

    mix_l = left * 0.78 + wet_l * 0.42
    mix_r = right * 0.78 + wet_r * 0.42

    # Soft analog warm saturation + peak normalize to -1.5 dBFS (~0.84)
    mix_l = np.tanh(mix_l * 1.18)
    mix_r = np.tanh(mix_r * 1.18)
    peak = max(float(np.max(np.abs(mix_l))), float(np.max(np.abs(mix_r))), 1e-6)
    gain = 0.84 / peak
    mix_l = np.clip(mix_l * gain * 32767.0, -32767.0, 32767.0).astype(np.int16)
    mix_r = np.clip(mix_r * gain * 32767.0, -32767.0, 32767.0).astype(np.int16)

    interleaved = np.empty(n * 2, dtype=np.int16)
    interleaved[0::2] = mix_l
    interleaved[1::2] = mix_r

    os.makedirs(os.path.dirname(os.path.abspath(wav_path)), exist_ok=True)
    with wave.open(wav_path, "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(interleaved.tobytes())


def synthesize_fallback_stdlib(wav_path: str) -> None:
    """Zero-dependency pure-Python 22.05 kHz stereo fallback if NumPy is absent."""
    from array import array
    sr = 22050
    dur = 16.0
    n = int(sr * dur)
    chords = [(38, [50, 57, 62, 65]), (46, [53, 58, 62, 65]), (48, [55, 60, 64, 67]), (45, [52, 57, 61, 64])]
    clen = dur / len(chords)
    out = array("h", [0]) * (n * 2)
    two_pi = 2.0 * math.pi
    for i in range(n):
        t = i / sr
        ci = int(t / clen) % len(chords)
        lt = t - ci * clen
        atk = min(1.0, lt / 0.5)
        rel = min(1.0, max(0.0, (clen - lt) / 0.5))
        env = math.sin(atk * math.pi * 0.5) * math.sin(rel * math.pi * 0.5)
        bass, vs = chords[ci]
        bf = midi_to_hz(bass)
        val_l = 0.25 * math.sin(two_pi * bf * t) * env
        val_r = val_l
        for vi, vm in enumerate(vs):
            f = midi_to_hz(vm)
            s = math.sin(two_pi * f * t) * env * 0.11
            val_l += s * (1.0 - 0.18 * vi)
            val_r += s * (0.46 + 0.18 * vi)
        out[i * 2] = max(-32767, min(32767, int(math.tanh(val_l) * 26000)))
        out[i * 2 + 1] = max(-32767, min(32767, int(math.tanh(val_r) * 26000)))
    os.makedirs(os.path.dirname(os.path.abspath(wav_path)), exist_ok=True)
    with wave.open(wav_path, "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        wf.writeframes(out.tobytes())


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: generate_intro_music.py <out.ogg|out.wav>", file=sys.stderr)
        return 2
    out_path = sys.argv[1]
    want_ogg = out_path.lower().endswith(".ogg")
    wav_path = (out_path[:-4] + ".tmp.wav") if want_ogg else out_path

    try:
        synthesize_numpy(wav_path)
    except ImportError:
        print("NOTE: numpy not available — synthesizing pure-stdlib stereo fallback.", file=sys.stderr)
        synthesize_fallback_stdlib(wav_path)
    if want_ogg:
        ff = shutil.which("ffmpeg")
        if not ff:
            print("WARNING: ffmpeg not found, keeping WAV at " + wav_path, file=sys.stderr)
            return 1
        os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
        subprocess.run(
            [ff, "-y", "-loglevel", "error", "-i", wav_path,
             "-c:a", "libvorbis", "-b:a", "128k", "-ar", "44100", out_path],
            check=True,
        )
        os.remove(wav_path)
        sz = os.path.getsize(out_path)
        print(f"Generated {out_path} ({sz:,} B, {DURATION_S:.1f}s stereo OGG Vorbis 128k)")
    else:
        sz = os.path.getsize(wav_path)
        print(f"Generated {wav_path} ({sz:,} B, {DURATION_S:.1f}s stereo WAV 44.1kHz)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
