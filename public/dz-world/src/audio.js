/* DZ World — audio.js
 * 100% synthesized Web Audio (zero audio files):
 *  · wind ambience, distant sea surf
 *  · footsteps (sand / pavement), jump & landing
 *  · car engine (oscillators following RPM) + horn + door thunk
 *  · tram bell
 *  · guembri / mandole-flavoured generative loop (Kabyle gnawa-ish pentatonic)
 *  · adhan-like distant tone? no — keep it respectful: nothing religious, just music + city.
 */
import { clamp } from "./utils.js";

export class AudioEngine {
  constructor() {
    this.ctx = null; this.master = null; this.enabled = false; this.musicOn = true;
    this.engine = null; this.musicTimer = 0; this.step = 0;
    this._lastStep = 0;
  }

  /** must be called from a user gesture (the Start button) */
  init() {
    if (this.ctx) return;
    const AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return;
    try {
      this.ctx = new AC();
      this.master = this.ctx.createGain();
      this.master.gain.value = 0.55;
      this.master.connect(this.ctx.destination);
      this.setupAmbience();
      this.setupEngine();
      this.enabled = true;
    } catch { this.enabled = false; }
  }
  resume() { this.ctx?.resume?.().catch(() => {}); }
  toggle() {
    if (!this.ctx) return this.enabled;
    this.enabled = !this.enabled;
    this.master.gain.setTargetAtTime(this.enabled ? 0.55 : 0, this.ctx.currentTime, 0.05);
    return this.enabled;
  }

  /* ── noise buffer helper ── */
  _noise(seconds = 2) {
    const ctx = this.ctx;
    const buf = ctx.createBuffer(1, ctx.sampleRate * seconds, ctx.sampleRate);
    const d = buf.getChannelData(0);
    let last = 0;
    for (let i = 0; i < d.length; i++) {
      const white = Math.random() * 2 - 1;
      last = (last + 0.02 * white) / 1.02; // brown-ish
      d[i] = last * 3.2 + white * 0.18;
    }
    return buf;
  }

  setupAmbience() {
    const ctx = this.ctx;
    // wind + surf: two filtered noise beds
    const mk = (freq, q, gain) => {
      const src = ctx.createBufferSource(); src.buffer = this._noise(3); src.loop = true;
      const f = ctx.createBiquadFilter(); f.type = "bandpass"; f.frequency.value = freq; f.Q.value = q;
      const g = ctx.createGain(); g.gain.value = gain;
      src.connect(f); f.connect(g); g.connect(this.master); src.start();
      return { f, g };
    };
    this.wind = mk(420, 0.6, 0.045);
    this.surf = mk(900, 0.4, 0.015);
    // slow LFO on wind
    const lfo = ctx.createOscillator(); lfo.frequency.value = 0.07;
    const lg = ctx.createGain(); lg.gain.value = 0.02;
    lfo.connect(lg); lg.connect(this.wind.g.gain); lfo.start();
  }

  setupEngine() {
    const ctx = this.ctx;
    const osc1 = ctx.createOscillator(); osc1.type = "sawtooth"; osc1.frequency.value = 46;
    const osc2 = ctx.createOscillator(); osc2.type = "square"; osc2.frequency.value = 23;
    const lp = ctx.createBiquadFilter(); lp.type = "lowpass"; lp.frequency.value = 260; lp.Q.value = 1.2;
    const g = ctx.createGain(); g.gain.value = 0;
    osc1.connect(lp); osc2.connect(lp); lp.connect(g); g.connect(this.master);
    osc1.start(); osc2.start();
    this.engine = { osc1, osc2, lp, g };
  }

  /** engine follows speed 0..1 while in a car, 0 when on foot */
  setEngine(level, isCar) {
    if (!this.engine || !this.ctx) return;
    const t = this.ctx.currentTime;
    const lv = isCar ? clamp(level, 0, 1) : 0;
    this.engine.osc1.frequency.setTargetAtTime(42 + lv * 150, t, 0.08);
    this.engine.osc2.frequency.setTargetAtTime(21 + lv * 75, t, 0.08);
    this.engine.lp.frequency.setTargetAtTime(180 + lv * 900, t, 0.1);
    this.engine.g.gain.setTargetAtTime(isCar ? 0.05 + lv * 0.1 : 0, t, 0.12);
  }

  setSurf(near) {
    if (!this.surf || !this.ctx) return;
    this.surf.g.gain.setTargetAtTime(near * 0.14, this.ctx.currentTime, 0.6);
  }

  /* ── one-shots ── */
  _tone(freq, dur, type = "sine", gain = 0.2, slideTo = null, delay = 0) {
    if (!this.ctx || !this.enabled) return;
    const ctx = this.ctx; const t = ctx.currentTime + delay;
    const o = ctx.createOscillator(); o.type = type; o.frequency.setValueAtTime(freq, t);
    if (slideTo) o.frequency.exponentialRampToValueAtTime(slideTo, t + dur);
    const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t);
    g.gain.exponentialRampToValueAtTime(gain, t + 0.012);
    g.gain.exponentialRampToValueAtTime(0.0001, t + dur);
    o.connect(g); g.connect(this.master); o.start(t); o.stop(t + dur + 0.05);
  }
  _burst(dur = 0.12, freq = 900, gain = 0.16, type = "bandpass") {
    if (!this.ctx || !this.enabled) return;
    const ctx = this.ctx; const t = ctx.currentTime;
    const src = ctx.createBufferSource(); src.buffer = this._noise(0.4);
    const f = ctx.createBiquadFilter(); f.type = type; f.frequency.value = freq; f.Q.value = 0.8;
    const g = ctx.createGain(); g.gain.setValueAtTime(gain, t); g.gain.exponentialRampToValueAtTime(0.0001, t + dur);
    src.connect(f); f.connect(g); g.connect(this.master); src.start(t); src.stop(t + dur + 0.05);
  }

  play(name) {
    if (!this.ctx || !this.enabled) return;
    switch (name) {
      case "step": this._burst(0.07, 520 + Math.random() * 260, 0.07); break;
      case "stepRun": this._burst(0.09, 640 + Math.random() * 300, 0.11); break;
      case "jump": this._tone(190, 0.22, "triangle", 0.14, 430); break;
      case "land": this._burst(0.14, 240, 0.16, "lowpass"); break;
      case "door": this._tone(110, 0.16, "square", 0.1, 70); this._burst(0.1, 300, 0.08, "lowpass"); break;
      case "horn": {
        this._tone(415, 0.34, "square", 0.11); this._tone(523, 0.34, "square", 0.09); break;
      }
      case "tramBell": {
        this._tone(1240, 0.5, "sine", 0.12); this._tone(1860, 0.5, "sine", 0.06); break;
      }
      case "click": this._tone(880, 0.05, "square", 0.05); break;
    }
  }

  /* ── generative Chaabi / Kabyle-ish loop (D Ahidous pentatonic + guembri bass) ── */
  update(dt, time, inCarSpeed, nearSurf) {
    if (!this.ctx || !this.enabled) return;
    this.setSurf(nearSurf);
    if (!this.musicOn) return;
    const bpm = 88 + clamp(inCarSpeed, 0, 20) * 1.4;
    const stepDur = 60 / bpm / 2; // eighth notes
    this.musicTimer += dt;
    if (this.musicTimer < stepDur) return;
    this.musicTimer -= stepDur;
    this.step++;
    const ctx = this.ctx; const t = ctx.currentTime;
    // D minor pentatonic-ish: D F G A C (D Ahidous feel)
    const scale = [146.83, 174.61, 196.0, 220.0, 261.63, 293.66, 349.23, 392.0];
    const bassPat = [0, 0, 3, 0, 0, 2, 0, 4];
    const s = this.step % 8;
    // bass pluck (guembri-like)
    {
      const f = scale[bassPat[s]] * 0.5;
      const o = ctx.createOscillator(); o.type = "triangle"; o.frequency.value = f;
      const o2 = ctx.createOscillator(); o2.type = "sawtooth"; o2.frequency.value = f * 2.01;
      const lp = ctx.createBiquadFilter(); lp.type = "lowpass"; lp.frequency.value = 420;
      const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t);
      g.gain.exponentialRampToValueAtTime(0.16, t + 0.015);
      g.gain.exponentialRampToValueAtTime(0.0001, t + stepDur * 1.4);
      o.connect(lp); o2.connect(lp); lp.connect(g); g.connect(this.master);
      o.start(t); o2.start(t); o.stop(t + stepDur * 1.5); o2.stop(t + stepDur * 1.5);
    }
    // melodic fragment every other step
    if (s % 2 === 0 || Math.random() < 0.3) {
      const idx = [5, 4, 6, 5, 3, 4, 5, 7][Math.floor(Math.random() * 8)];
      const f = scale[idx];
      const o = ctx.createOscillator(); o.type = "triangle"; o.frequency.value = f;
      const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t);
      g.gain.exponentialRampToValueAtTime(0.045, t + 0.02);
      g.gain.exponentialRampToValueAtTime(0.0001, t + stepDur * 1.9);
      o.connect(g); g.connect(this.master); o.start(t); o.stop(t + stepDur * 2);
    }
    // bendir / darbuka percussion
    if (s === 0 || s === 3 || s === 4 || s === 6) {
      // "doum" low
      const o = ctx.createOscillator(); o.type = "sine"; o.frequency.setValueAtTime(92, t); o.frequency.exponentialRampToValueAtTime(48, t + 0.14);
      const g = ctx.createGain(); g.gain.setValueAtTime(0.2, t); g.gain.exponentialRampToValueAtTime(0.0001, t + 0.2);
      o.connect(g); g.connect(this.master); o.start(t); o.stop(t + 0.22);
    }
    if (s === 2 || s === 5 || s === 7) {
      const src = ctx.createBufferSource(); src.buffer = this._noise(0.2);
      const f = ctx.createBiquadFilter(); f.type = "bandpass"; f.frequency.value = 1900; f.Q.value = 1.5;
      const g = ctx.createGain(); g.gain.setValueAtTime(0.09, t); g.gain.exponentialRampToValueAtTime(0.0001, t + 0.09);
      src.connect(f); f.connect(g); g.connect(this.master); src.start(t); src.stop(t + 0.12);
    }
  }
}
