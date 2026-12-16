import type { AudioSettings, ShotKind, SurfaceType } from '../core/types.ts';
import { clamp } from '../core/math.ts';

/**
 * 100% procedural WebAudio synthesizer, spatial panner, ambience bed,
 * Algerian darbouka/mandole music sequencer, and Darija shout cues.
 * Synthesis primitives adapted from iampopovich/OpenPitchbox (tools/gen_sfx.py, MIT).
 */
export class SoundEngine {
  private ctx: AudioContext | null = null;
  private masterGain: GainNode | null = null;
  private sfxGain: GainNode | null = null;
  private musicGain: GainNode | null = null;
  private ambGain: GainNode | null = null;
  private noiseBuf: AudioBuffer | null = null;
  private musicTimer: number | null = null;
  private musicStep = 0;
  private ambNode: AudioBufferSourceNode | null = null;
  private settings: AudioSettings;
  private muted = false;
  private unlocked = false;
  private intenseMode = false;

  constructor(settings: AudioSettings) {
    this.settings = structuredClone(settings);
  }

  unlock(): void {
    if (this.unlocked || typeof window === 'undefined') return;
    const AudioCtx = window.AudioContext || (window as unknown as { webkitAudioContext: typeof AudioContext }).webkitAudioContext;
    if (!AudioCtx) return;
    try {
      this.ctx = new AudioCtx();
      this.masterGain = this.ctx.createGain();
      this.sfxGain = this.ctx.createGain();
      this.musicGain = this.ctx.createGain();
      this.ambGain = this.ctx.createGain();

      this.sfxGain.connect(this.masterGain);
      this.musicGain.connect(this.masterGain);
      this.ambGain.connect(this.masterGain);
      this.masterGain.connect(this.ctx.destination);

      // Pre-allocate shared white noise buffer (zero allocation per SFX trigger!)
      const len = this.ctx.sampleRate * 1.5;
      this.noiseBuf = this.ctx.createBuffer(1, len, this.ctx.sampleRate);
      const ch = this.noiseBuf.getChannelData(0);
      for (let i = 0; i < len; i++) ch[i] = Math.random() * 2 - 1;

      this.applyVolumes();
      this.startAmbience();
      this.startMusicLoop();
      this.unlocked = true;
      if (this.ctx.state === 'suspended') {
        this.ctx.resume().catch(() => {});
      }
    } catch {
      // Audio unavailable
    }
  }

  updateSettings(settings: AudioSettings): void {
    this.settings = structuredClone(settings);
    this.applyVolumes();
  }

  setMuted(m: boolean): void {
    this.muted = m;
    this.applyVolumes();
  }

  isMuted(): boolean {
    return this.muted;
  }

  setMatchPointIntensity(intense: boolean): void {
    this.intenseMode = intense;
  }

  private applyVolumes(): void {
    if (!this.ctx || !this.masterGain || !this.sfxGain || !this.musicGain || !this.ambGain) return;
    const now = this.ctx.currentTime;
    this.masterGain.gain.setTargetAtTime(this.muted ? 0 : this.settings.masterVolume, now, 0.04);
    this.sfxGain.gain.setTargetAtTime(this.settings.sfxVolume, now, 0.04);
    this.musicGain.gain.setTargetAtTime(this.settings.musicVolume * 0.28, now, 0.08);
    this.ambGain.gain.setTargetAtTime(this.settings.ambienceVolume * 0.20, now, 0.08);
  }

  private panForX(x: number): number {
    return clamp(x / 18, -0.85, 0.85);
  }

  private connectPanned(node: AudioNode, target: AudioNode, x = 0): void {
    if (!this.ctx) return;
    if (this.ctx.createStereoPanner) {
      const p = this.ctx.createStereoPanner();
      p.pan.value = this.panForX(x);
      node.connect(p);
      p.connect(target);
    } else {
      node.connect(target);
    }
  }

  duckForGoal(): void {
    if (!this.ctx || !this.musicGain) return;
    const now = this.ctx.currentTime;
    this.musicGain.gain.setTargetAtTime(0.03, now, 0.05);
    this.musicGain.gain.setTargetAtTime(this.settings.musicVolume * 0.28, now + 2.4, 0.4);
  }

  playKick(power: number, _kind: ShotKind, x: number, scuffed = false): void {
    if (!this.ctx || !this.sfxGain || this.muted) return;
    const t = this.ctx.currentTime;
    const p = clamp(power, 0.25, 1.0);

    // Sub-thump membrane boom
    const osc = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    osc.type = 'sine';
    osc.frequency.setValueAtTime(145 + p * 65, t);
    osc.frequency.exponentialRampToValueAtTime(42, t + 0.11 + p * 0.05);
    g.gain.setValueAtTime(0.45 + p * 0.35, t);
    g.gain.exponentialRampToValueAtTime(0.001, t + 0.14 + p * 0.05);
    osc.connect(g);
    this.connectPanned(g, this.sfxGain, x);
    osc.start(t);
    osc.stop(t + 0.22);

    // Leather snap click
    if (this.noiseBuf) {
      const ns = this.ctx.createBufferSource();
      ns.buffer = this.noiseBuf;
      const bp = this.ctx.createBiquadFilter();
      bp.type = 'bandpass';
      bp.frequency.value = scuffed ? 1400 : 880 + p * 420;
      bp.Q.value = scuffed ? 1.2 : 2.2;
      const ng = this.ctx.createGain();
      ng.gain.setValueAtTime(0.22 * p, t);
      ng.gain.exponentialRampToValueAtTime(0.001, t + (scuffed ? 0.09 : 0.045));
      ns.connect(bp);
      bp.connect(ng);
      this.connectPanned(ng, this.sfxGain, x);
      ns.start(t);
      ns.stop(t + 0.1);
    }
  }

  playBounce(surface: SurfaceType, speed: number, x: number): void {
    if (!this.ctx || !this.sfxGain || this.muted || speed < 1.2) return;
    const t = this.ctx.currentTime;
    const v = clamp(speed / 12, 0.1, 0.85);

    if (surface === 'puddle' && this.noiseBuf) {
      const ns = this.ctx.createBufferSource();
      ns.buffer = this.noiseBuf;
      const lp = this.ctx.createBiquadFilter();
      lp.type = 'bandpass';
      lp.frequency.setValueAtTime(1100, t);
      lp.frequency.exponentialRampToValueAtTime(380, t + 0.18);
      const g = this.ctx.createGain();
      g.gain.setValueAtTime(v * 0.32, t);
      g.gain.exponentialRampToValueAtTime(0.001, t + 0.20);
      ns.connect(lp);
      lp.connect(g);
      this.connectPanned(g, this.sfxGain, x);
      ns.start(t);
      ns.stop(t + 0.22);
      return;
    }

    const freq = surface === 'concrete' ? 195 : surface === 'cobble' ? 175 : surface === 'dirt' ? 115 : 155;
    const osc = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    osc.type = 'triangle';
    osc.frequency.setValueAtTime(freq, t);
    osc.frequency.exponentialRampToValueAtTime(52, t + 0.08);
    g.gain.setValueAtTime(v * 0.34, t);
    g.gain.exponentialRampToValueAtTime(0.001, t + 0.09);
    osc.connect(g);
    this.connectPanned(g, this.sfxGain, x);
    osc.start(t);
    osc.stop(t + 0.1);
  }

  playWallOrCarHit(kind: string, speed: number, x: number): void {
    if (!this.ctx || !this.sfxGain || this.muted || speed < 1.0) return;
    const t = this.ctx.currentTime;
    const v = clamp(speed / 15, 0.15, 0.9);
    const isCar = kind === 'car' || kind === 'moving_car' || kind === 'bin';

    const osc = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    osc.type = isCar ? 'triangle' : 'sine';
    osc.frequency.setValueAtTime(isCar ? 240 : 95, t);
    osc.frequency.exponentialRampToValueAtTime(isCar ? 105 : 44, t + (isCar ? 0.14 : 0.08));
    g.gain.setValueAtTime(v * (isCar ? 0.48 : 0.32), t);
    g.gain.exponentialRampToValueAtTime(0.001, t + (isCar ? 0.18 : 0.09));
    osc.connect(g);
    this.connectPanned(g, this.sfxGain, x);
    osc.start(t);
    osc.stop(t + 0.2);
  }

  playPostHit(x: number, metal = false): void {
    if (!this.ctx || !this.sfxGain || this.muted) return;
    const t = this.ctx.currentTime;
    const osc = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    osc.type = metal ? 'square' : 'sine';
    osc.frequency.setValueAtTime(metal ? 620 : 320, t);
    osc.frequency.exponentialRampToValueAtTime(metal ? 410 : 120, t + 0.22);
    g.gain.setValueAtTime(0.32, t);
    g.gain.exponentialRampToValueAtTime(0.001, t + 0.24);
    osc.connect(g);
    this.connectPanned(g, this.sfxGain, x);
    osc.start(t);
    osc.stop(t + 0.25);
  }

  playTackle(slide: boolean, x: number): void {
    if (!this.ctx || !this.sfxGain || !this.noiseBuf || this.muted) return;
    const t = this.ctx.currentTime;
    const ns = this.ctx.createBufferSource();
    ns.buffer = this.noiseBuf;
    const bp = this.ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.setValueAtTime(slide ? 1850 : 620, t);
    bp.frequency.exponentialRampToValueAtTime(slide ? 650 : 300, t + (slide ? 0.35 : 0.12));
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(slide ? 0.26 : 0.18, t);
    g.gain.exponentialRampToValueAtTime(0.001, t + (slide ? 0.36 : 0.14));
    ns.connect(bp);
    bp.connect(g);
    this.connectPanned(g, this.sfxGain, x);
    ns.start(t);
    ns.stop(t + 0.4);
  }

  playWhistle(end = false): void {
    if (!this.ctx || !this.sfxGain || this.muted) return;
    const t = this.ctx.currentTime;
    const bursts = end ? [0, 0.24, 0.52] : [0];
    for (const off of bursts) {
      const dur = end && off === 0.52 ? 0.45 : 0.19;
      const osc = this.ctx.createOscillator();
      const lfo = this.ctx.createOscillator();
      const lfoG = this.ctx.createGain();
      const g = this.ctx.createGain();
      osc.type = 'sine';
      osc.frequency.setValueAtTime(2850, t + off);
      lfo.frequency.value = 34;
      lfoG.gain.value = 95;
      lfo.connect(lfoG);
      lfoG.connect(osc.frequency);
      g.gain.setValueAtTime(0.001, t + off);
      g.gain.linearRampToValueAtTime(0.18, t + off + 0.02);
      g.gain.exponentialRampToValueAtTime(0.001, t + off + dur);
      osc.connect(g);
      g.connect(this.sfxGain);
      osc.start(t + off);
      lfo.start(t + off);
      osc.stop(t + off + dur + 0.02);
      lfo.stop(t + off + dur + 0.02);
    }
  }

  /** Classic dual-tone Algerian car horn: "bip-bip!" */
  playHorn(x: number): void {
    if (!this.ctx || !this.sfxGain || this.muted) return;
    const t = this.ctx.currentTime;
    for (const off of [0, 0.22]) {
      for (const f of [415, 512]) {
        const osc = this.ctx.createOscillator();
        const g = this.ctx.createGain();
        osc.type = 'sawtooth';
        osc.frequency.value = f;
        const lp = this.ctx.createBiquadFilter();
        lp.type = 'lowpass';
        lp.frequency.value = 1450;
        g.gain.setValueAtTime(0.001, t + off);
        g.gain.linearRampToValueAtTime(0.11, t + off + 0.015);
        g.gain.setValueAtTime(0.11, t + off + 0.14);
        g.gain.exponentialRampToValueAtTime(0.001, t + off + 0.17);
        osc.connect(lp);
        lp.connect(g);
        this.connectPanned(g, this.sfxGain, x);
        osc.start(t + off);
        osc.stop(t + off + 0.19);
      }
    }
  }

  playGoalCheer(): void {
    if (!this.ctx || !this.sfxGain || !this.noiseBuf || this.muted) return;
    this.duckForGoal();
    const t = this.ctx.currentTime;
    // Crowd cheer roar swell (filtered noise + bright harmonic fanfare chord)
    const ns = this.ctx.createBufferSource();
    ns.buffer = this.noiseBuf;
    const bp = this.ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.setValueAtTime(720, t);
    bp.frequency.linearRampToValueAtTime(1250, t + 0.6);
    bp.Q.value = 0.85;
    const ng = this.ctx.createGain();
    ng.gain.setValueAtTime(0.001, t);
    ng.gain.linearRampToValueAtTime(0.32, t + 0.15);
    ng.gain.exponentialRampToValueAtTime(0.001, t + 1.48);
    ns.connect(bp);
    bp.connect(ng);
    ng.connect(this.sfxGain);
    ns.start(t);
    ns.stop(t + 1.49);

    // Joyful street fanfare triad
    const notes = [392, 494, 587, 784];
    notes.forEach((f, idx) => {
      const osc = this.ctx!.createOscillator();
      const g = this.ctx!.createGain();
      osc.type = 'triangle';
      const st = t + idx * 0.085;
      osc.frequency.setValueAtTime(f, st);
      g.gain.setValueAtTime(0.001, st);
      g.gain.linearRampToValueAtTime(0.22, st + 0.02);
      g.gain.exponentialRampToValueAtTime(0.001, st + 0.45);
      osc.connect(g);
      g.connect(this.sfxGain!);
      osc.start(st);
      osc.stop(st + 0.48);
    });
  }

  playSave(): void {
    if (!this.ctx || !this.sfxGain || this.muted) return;
    const t = this.ctx.currentTime;
    const osc = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    osc.type = 'sine';
    osc.frequency.setValueAtTime(220, t);
    osc.frequency.exponentialRampToValueAtTime(88, t + 0.12);
    g.gain.setValueAtTime(0.36, t);
    g.gain.exponentialRampToValueAtTime(0.001, t + 0.13);
    osc.connect(g);
    g.connect(this.sfxGain);
    osc.start(t);
    osc.stop(t + 0.15);
  }

  playUiClick(accent = false): void {
    if (!this.ctx || !this.sfxGain || this.muted) return;
    const t = this.ctx.currentTime;
    const osc = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    osc.type = 'triangle';
    osc.frequency.setValueAtTime(accent ? 660 : 440, t);
    osc.frequency.exponentialRampToValueAtTime(accent ? 880 : 320, t + 0.05);
    g.gain.setValueAtTime(0.11, t);
    g.gain.exponentialRampToValueAtTime(0.001, t + 0.055);
    osc.connect(g);
    g.connect(this.sfxGain);
    osc.start(t);
    osc.stop(t + 0.06);
  }

  playCallout(text: string): void {
    if (!this.settings.voicesEnabled || this.muted || typeof window === 'undefined') return;
    // Optional gentle Web Speech shout for Darija/French phrasing without failing offline
    if ('speechSynthesis' in window) {
      try {
        if (window.speechSynthesis.speaking) return;
        const u = new SpeechSynthesisUtterance(text);
        u.rate = 1.2;
        u.pitch = 1.08;
        u.volume = clamp(this.settings.sfxVolume * this.settings.masterVolume * 0.55, 0, 1);
        window.speechSynthesis.speak(u);
      } catch {
        // Ignore blocked speech synthesis policies
      }
    }
  }

  private startAmbience(): void {
    if (!this.ctx || !this.noiseBuf || !this.ambGain || this.ambNode) return;
    const src = this.ctx.createBufferSource();
    src.buffer = this.noiseBuf;
    src.loop = true;
    const lp = this.ctx.createBiquadFilter();
    lp.type = 'lowpass';
    lp.frequency.value = 340;
    src.connect(lp);
    lp.connect(this.ambGain);
    src.start();
    this.ambNode = src;
  }

  /**
   * Subtle Algerian-flavored procedural groove:
   * Darbouka rhythm (Doum - Tek - - Tek - Doum - Tek -) + Hijaz mandole pluck!
   */
  private startMusicLoop(): void {
    if (this.musicTimer !== null || typeof window === 'undefined') return;
    const hijaz = [293.66, 311.13, 369.99, 392.0, 440.0, 466.16, 554.37, 587.33]; // D Hijaz
    const melodyIdx = [0, -1, 2, 3, 4, -1, 3, 2, 1, -1, 0, -1, 4, 3, 2, 1];
    this.musicTimer = window.setInterval(() => {
      if (!this.ctx || !this.musicGain || this.muted || this.ctx.state !== 'running') return;
      const t = this.ctx.currentTime;
      const step = this.musicStep % 16;
      this.musicStep++;

      // Darbouka Doum (low) & Tek (rim slap)
      if (step === 0 || step === 6 || (this.intenseMode && step === 10)) {
        const osc = this.ctx.createOscillator();
        const g = this.ctx.createGain();
        osc.type = 'sine';
        osc.frequency.setValueAtTime(125, t);
        osc.frequency.exponentialRampToValueAtTime(52, t + 0.14);
        g.gain.setValueAtTime(0.45, t);
        g.gain.exponentialRampToValueAtTime(0.001, t + 0.16);
        osc.connect(g);
        g.connect(this.musicGain);
        osc.start(t);
        osc.stop(t + 0.18);
      } else if (step === 2 || step === 4 || step === 8 || step === 12 || step === 14) {
        const osc = this.ctx.createOscillator();
        const g = this.ctx.createGain();
        osc.type = 'triangle';
        osc.frequency.setValueAtTime(420, t);
        osc.frequency.exponentialRampToValueAtTime(185, t + 0.045);
        g.gain.setValueAtTime(0.18, t);
        g.gain.exponentialRampToValueAtTime(0.001, t + 0.055);
        osc.connect(g);
        g.connect(this.musicGain);
        osc.start(t);
        osc.stop(t + 0.06);
      }

      // Mandole / Oud inspired pluck
      const m = melodyIdx[step];
      if (m >= 0 && (this.intenseMode || step % 4 === 0)) {
        const osc = this.ctx.createOscillator();
        const g = this.ctx.createGain();
        osc.type = 'sawtooth';
        const lp = this.ctx.createBiquadFilter();
        lp.type = 'lowpass';
        lp.frequency.setValueAtTime(1600, t);
        lp.frequency.exponentialRampToValueAtTime(450, t + 0.25);
        osc.frequency.value = hijaz[m];
        g.gain.setValueAtTime(0.12, t);
        g.gain.exponentialRampToValueAtTime(0.001, t + 0.28);
        osc.connect(lp);
        lp.connect(g);
        g.connect(this.musicGain);
        osc.start(t);
        osc.stop(t + 0.30);
      }
    }, 185);
  }

  dispose(): void {
    if (this.musicTimer !== null) {
      clearInterval(this.musicTimer);
      this.musicTimer = null;
    }
    try {
      this.ambNode?.stop();
      this.ctx?.close();
    } catch {
      // ignore
    }
  }
}
