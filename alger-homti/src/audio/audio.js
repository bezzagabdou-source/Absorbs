/**
 * ALGER HOMTI — procedural audio engine.
 *
 * 100% original audio, generated in real time with the WebAudio API:
 *   • Maghrebi-flavoured score (maqam-ish pentatonic sitar/qanun pluck + darbuka)
 *   • street ambience bed (crowd murmur, wind, distant horns)
 *   • engine loops for the TMAX scooter and the Algerian sedan/taxi
 *   • foley: footsteps, scooter idle, market chatter, lighter, knife, impact
 *   • Algerian darija voice lines (recorded text -> light formant-shaped
 *     "radio" synthesis, so it reads as an in-game voice-over, no external
 *     assets, no copyright issues).
 *
 * No network, no binaries: everything is oscillators + noise buffers.
 */

const NOTE = (semi, base = 220) => base * Math.pow(2, semi / 12);

/** D Hijaz-ish scale used across the Algerian/Maghrebi repertoire. */
const HIJAZ = [0, 1, 4, 5, 7, 8, 11, 12, 13, 16, 17, 19, 20, 23, 24];
const PENTA = [0, 2, 3, 5, 7, 10, 12, 14, 15, 17, 19, 22, 24];

export class AudioEngine {
  constructor() {
    this.ctx = null;
    this.ready = false;
    this.volumes = { master: 0.8, music: 0.55, sfx: 0.85 };
    this.voiceOn = true;
    this.musicOn = true;
    this._musicTimer = null;
    this._ambienceTimer = null;
    this._engine = null;
    this._noise = null;
    this._speaking = false;
  }

  /* --------------------------------------------------------------- setup */
  async init() {
    if (this.ctx) {
      if (this.ctx.state === 'suspended') await this.ctx.resume().catch(() => {});
      return this.ready;
    }
    const Ctx = window.AudioContext || window.webkitAudioContext;
    if (!Ctx) return false;
    this.ctx = new Ctx({ latencyHint: 'interactive' });

    // master chain: master -> compressor -> destination
    this.master = this.ctx.createGain();
    this.master.gain.value = this.volumes.master;
    this.comp = this.ctx.createDynamicsCompressor();
    this.comp.threshold.value = -16;
    this.comp.knee.value = 22;
    this.comp.ratio.value = 3.2;
    this.comp.attack.value = 0.004;
    this.comp.release.value = 0.24;

    this.musicBus = this.ctx.createGain();
    this.musicBus.gain.value = this.volumes.music;
    this.sfxBus = this.ctx.createGain();
    this.sfxBus.gain.value = this.volumes.sfx;
    this.voiceBus = this.ctx.createGain();
    this.voiceBus.gain.value = 0.95;

    // gentle master low-pass to tame the harsh synth top end
    this.glue = this.ctx.createBiquadFilter();
    this.glue.type = 'highshelf';
    this.glue.frequency.value = 7200;
    this.glue.gain.value = -4;

    this.master.connect(this.comp);
    this.comp.connect(this.glue);
    this.glue.connect(this.ctx.destination);
    this.musicBus.connect(this.master);
    this.sfxBus.connect(this.master);
    this.voiceBus.connect(this.master);

    this._noise = this._makeNoiseBuffer(2.5);
    this._impulse = this._makeImpulse(1.9, 2.6);
    this.ready = true;
    if (this.ctx.state === 'suspended') await this.ctx.resume().catch(() => {});
    return true;
  }

  setVolumes({ master, music, sfx }) {
    this.volumes.master = master;
    this.volumes.music = music;
    this.volumes.sfx = sfx;
    if (!this.ready) return;
    const t = this.ctx.currentTime;
    this.master.gain.setTargetAtTime(master, t, 0.08);
    this.musicBus.gain.setTargetAtTime(this.musicOn ? music : 0, t, 0.12);
    this.sfxBus.gain.setTargetAtTime(sfx, t, 0.08);
  }

  setVoice(enabled) {
    this.voiceOn = enabled;
  }

  setMusic(enabled) {
    this.musicOn = enabled;
    if (!this.ready) return;
    this.musicBus.gain.setTargetAtTime(enabled ? this.volumes.music : 0, this.ctx.currentTime, 0.2);
  }

  suspend() {
    if (this.ctx && this.ctx.state === 'running') this.ctx.suspend().catch(() => {});
  }

  resume() {
    if (this.ctx && this.ctx.state === 'suspended') this.ctx.resume().catch(() => {});
  }

  /* ------------------------------------------------------------- buffers */
  _makeNoiseBuffer(seconds) {
    const len = Math.floor(this.ctx.sampleRate * seconds);
    const buf = this.ctx.createBuffer(1, len, this.ctx.sampleRate);
    const d = buf.getChannelData(0);
    let last = 0;
    for (let i = 0; i < len; i++) {
      const white = Math.random() * 2 - 1;
      last = 0.92 * last + 0.08 * white; // slightly pinked
      d[i] = last * 3.2;
    }
    return buf;
  }

  _makeImpulse(seconds, decay) {
    const rate = this.ctx.sampleRate;
    const len = Math.floor(rate * seconds);
    const buf = this.ctx.createBuffer(2, len, rate);
    for (let c = 0; c < 2; c++) {
      const d = buf.getChannelData(c);
      for (let i = 0; i < len; i++) {
        d[i] = (Math.random() * 2 - 1) * Math.pow(1 - i / len, decay);
      }
    }
    return buf;
  }

  _noiseSource(loop = false) {
    const src = this.ctx.createBufferSource();
    src.buffer = this._noise;
    src.loop = loop;
    return src;
  }

  /* --------------------------------------------------------------- music */
  /**
   * Taqsīm-style generative score: a plucked qanun/sitar voice over a
   * darbuka pattern. Runs on a lookahead scheduler so it survives GC.
   */
  startMusic() {
    if (!this.ready || this._musicTimer) return;
    this._beat = 0;
    this._nextNoteTime = this.ctx.currentTime + 0.15;
    this._tempo = 84;
    const step = () => {
      if (!this.ready) return;
      const ahead = 0.35;
      while (this._nextNoteTime < this.ctx.currentTime + ahead) {
        this._scheduleBeat(this._beat, this._nextNoteTime);
        this._beat++;
        this._nextNoteTime += 60 / this._tempo / 2; // eighth notes
      }
    };
    this._musicTimer = setInterval(step, 90);
    step();
  }

  stopMusic() {
    if (this._musicTimer) clearInterval(this._musicTimer);
    this._musicTimer = null;
  }

  _scheduleBeat(beat, time) {
    const bar = Math.floor(beat / 8) % 4;
    const inBar = beat % 8;

    // darbuka (doum / tek), 8th grid with syncopation
    const dum = [0, 3, 6].includes(inBar);
    const tek = [2, 4, 5, 7].includes(inBar);
    if (dum) this._drum(time, 'doum', 0.9);
    if (tek) this._drum(time, 'tek', 0.5);
    if (inBar === 4 && bar % 2 === 1) this._shaker(time, 0.25);

    // melodic pluck: sparse, phrase-shaped, rests on the 7th eighth
    const phraseA = [0, 2, 4, 5, 7, 9, 11, 12];
    if (inBar !== 7 && (beat % 2 === 0 || Math.random() < 0.35)) {
      const scale = bar === 3 ? HIJAZ : PENTA;
      const idx = phraseA[(beat * 3 + bar * 5) % phraseA.length] % scale.length;
      const octave = bar === 2 ? -12 : 0;
      const freq = NOTE(scale[idx] + octave, 174.6); // F3 root
      this._pluck(time, freq, 0.42, bar === 0 ? 'sitar' : 'qanun');
      if (Math.random() < 0.3) this._pluck(time + 0.02, freq * 1.5, 0.18, 'qanun');
    }
    // bass drone every bar
    if (inBar === 0) this._drone(time, NOTE(bar % 2 ? 7 : 0, 87.3), 3.4, 0.22);
  }

  _pluck(time, freq, gain, flavour) {
    const ctx = this.ctx;
    const out = ctx.createGain();
    out.gain.setValueAtTime(0, time);
    out.gain.linearRampToValueAtTime(gain, time + 0.008);
    out.gain.exponentialRampToValueAtTime(0.0001, time + (flavour === 'sitar' ? 1.4 : 0.9));

    const filter = ctx.createBiquadFilter();
    filter.type = 'lowpass';
    filter.frequency.setValueAtTime(flavour === 'sitar' ? 3400 : 5200, time);
    filter.frequency.exponentialRampToValueAtTime(900, time + 0.8);
    filter.Q.value = flavour === 'sitar' ? 6 : 1.5;

    const dry = ctx.createGain();
    dry.gain.value = 0.9;
    const wet = ctx.createGain();
    wet.gain.value = 0.5;
    const verb = ctx.createConvolver();
    verb.buffer = this._impulse;

    const o1 = ctx.createOscillator();
    o1.type = flavour === 'sitar' ? 'sawtooth' : 'triangle';
    o1.frequency.value = freq;
    // microtonal shimmer characteristic of the maqam
    o1.detune.setValueAtTime(0, time);
    o1.detune.linearRampToValueAtTime(-14, time + 0.18);

    const o2 = ctx.createOscillator();
    o2.type = 'sine';
    o2.frequency.value = freq * 2.006;

    const o2g = ctx.createGain();
    o2g.gain.value = 0.28;

    o1.connect(filter);
    o2.connect(o2g);
    o2g.connect(filter);
    filter.connect(out);
    out.connect(dry);
    out.connect(verb);
    dry.connect(this.musicBus);
    verb.connect(this.musicBus);

    o1.start(time);
    o2.start(time);
    o1.stop(time + 1.6);
    o2.stop(time + 1.6);
  }

  _drum(time, kind, gain) {
    const ctx = this.ctx;
    if (kind === 'doum') {
      const o = ctx.createOscillator();
      o.type = 'sine';
      o.frequency.setValueAtTime(120, time);
      o.frequency.exponentialRampToValueAtTime(48, time + 0.16);
      const g = ctx.createGain();
      g.gain.setValueAtTime(gain * 0.7, time);
      g.gain.exponentialRampToValueAtTime(0.001, time + 0.3);
      o.connect(g);
      g.connect(this.musicBus);
      o.start(time);
      o.stop(time + 0.34);
      return;
    }
    // tek: filtered noise burst
    const src = this._noiseSource();
    const bp = ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.value = 2100;
    bp.Q.value = 3;
    const g = ctx.createGain();
    g.gain.setValueAtTime(gain * 0.4, time);
    g.gain.exponentialRampToValueAtTime(0.001, time + 0.11);
    src.connect(bp);
    bp.connect(g);
    g.connect(this.musicBus);
    src.start(time);
    src.stop(time + 0.14);
  }

  _shaker(time, gain) {
    const src = this._noiseSource();
    const hp = this.ctx.createBiquadFilter();
    hp.type = 'highpass';
    hp.frequency.value = 6200;
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(gain, time);
    g.gain.exponentialRampToValueAtTime(0.001, time + 0.08);
    src.connect(hp);
    hp.connect(g);
    g.connect(this.musicBus);
    src.start(time);
    src.stop(time + 0.1);
  }

  _drone(time, freq, dur, gain) {
    const ctx = this.ctx;
    const o = ctx.createOscillator();
    o.type = 'sawtooth';
    o.frequency.value = freq;
    const lp = ctx.createBiquadFilter();
    lp.type = 'lowpass';
    lp.frequency.value = 300;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, time);
    g.gain.linearRampToValueAtTime(gain * 0.5, time + 0.6);
    g.gain.linearRampToValueAtTime(0.0001, time + dur);
    o.connect(lp);
    lp.connect(g);
    g.connect(this.musicBus);
    o.start(time);
    o.stop(time + dur + 0.1);
  }

  /* ------------------------------------------------------------ ambience */
  startAmbience(kind = 'city') {
    if (!this.ready || this._ambience) return;
    const ctx = this.ctx;
    const bed = ctx.createGain();
    bed.gain.value = 0.0001;
    bed.gain.setTargetAtTime(0.5, ctx.currentTime, 1.6);
    bed.connect(this.sfxBus);

    // wind / distant air
    const wind = this._noiseSource(true);
    const windFilter = ctx.createBiquadFilter();
    windFilter.type = 'lowpass';
    windFilter.frequency.value = 620;
    const windGain = ctx.createGain();
    windGain.gain.value = 0.16;
    wind.connect(windFilter);
    windFilter.connect(windGain);
    windGain.connect(bed);
    wind.start();

    // slow LFO on the wind for a breathing city
    const lfo = ctx.createOscillator();
    lfo.frequency.value = 0.07;
    const lfoGain = ctx.createGain();
    lfoGain.gain.value = 240;
    lfo.connect(lfoGain);
    lfoGain.connect(windFilter.frequency);
    lfo.start();

    this._ambience = { bed, wind, windFilter, lfo, kind };

    // random street events: horns, seagulls, distant calls, market chatter
    const tick = () => {
      if (!this.ready) return;
      const r = Math.random();
      if (kind === 'casbah') {
        if (r < 0.3) this.horn(0.22 + Math.random() * 0.2, 1800);
        else if (r < 0.55) this.chatter();
        else if (r < 0.72) this.scooterPass(0.35);
        else if (r < 0.85) this.distantCall();
      } else {
        if (r < 0.24) this.horn(0.18 + Math.random() * 0.2, 2400);
        else if (r < 0.42) this.seagull();
        else if (r < 0.6) this.chatter();
        else if (r < 0.75) this.scooterPass(0.3);
        else if (r < 0.86) this.click();
      }
      this._ambienceTimer = setTimeout(tick, 2200 + Math.random() * 5200);
    };
    this._ambienceTimer = setTimeout(tick, 1200);
  }

  setAmbience(kind) {
    if (this._ambience) this._ambience.kind = kind;
  }

  stopAmbience() {
    if (this._ambienceTimer) clearTimeout(this._ambienceTimer);
    this._ambienceTimer = null;
    if (!this._ambience) return;
    const { bed } = this._ambience;
    bed.gain.setTargetAtTime(0.0001, this.ctx.currentTime, 0.4);
    setTimeout(() => {
      try {
        this._ambience.wind.stop();
        this._ambience.lfo.stop();
      } catch {
        /* already stopped */
      }
      this._ambience = null;
    }, 900);
  }

  /* --------------------------------------------------------------- one-shots */
  horn(dur = 0.4, cutoff = 2200) {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(0.11, t + 0.02);
    g.gain.setValueAtTime(0.11, t + dur);
    g.gain.exponentialRampToValueAtTime(0.0001, t + dur + 0.09);
    const lp = ctx.createBiquadFilter();
    lp.type = 'lowpass';
    lp.frequency.value = cutoff;
    [392, 466, 588].forEach((f, i) => {
      const o = ctx.createOscillator();
      o.type = i === 2 ? 'triangle' : 'square';
      o.frequency.value = f * (0.99 + Math.random() * 0.03);
      o.connect(lp);
      o.start(t);
      o.stop(t + dur + 0.12);
    });
    lp.connect(g);
    g.connect(this.sfxBus);
  }

  seagull() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    for (let i = 0; i < 3; i++) {
      const o = ctx.createOscillator();
      o.type = 'sine';
      const st = t + i * 0.19;
      o.frequency.setValueAtTime(1300 + Math.random() * 300, st);
      o.frequency.exponentialRampToValueAtTime(2100, st + 0.06);
      o.frequency.exponentialRampToValueAtTime(1100, st + 0.17);
      const g = ctx.createGain();
      g.gain.setValueAtTime(0.0001, st);
      g.gain.linearRampToValueAtTime(0.045, st + 0.02);
      g.gain.exponentialRampToValueAtTime(0.0001, st + 0.2);
      o.connect(g);
      g.connect(this.sfxBus);
      o.start(st);
      o.stop(st + 0.22);
    }
  }

  chatter() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const src = this._noiseSource();
    const bp = ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.value = 620 + Math.random() * 500;
    bp.Q.value = 5.5;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(0.05, t + 0.1);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 1.1);
    src.connect(bp);
    bp.connect(g);
    g.connect(this.sfxBus);
    src.start(t);
    src.stop(t + 1.2);
  }

  distantCall() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    // "adhan-ish" long vowel — an original 3-note phrase, no sample
    const seq = [[0, 0.9], [3, 0.7], [5, 1.4]];
    let cursor = t;
    seq.forEach(([semi, dur]) => {
      const o = ctx.createOscillator();
      o.type = 'sine';
      o.frequency.value = NOTE(semi, 196);
      const vib = ctx.createOscillator();
      vib.frequency.value = 5.2;
      const vibG = ctx.createGain();
      vibG.gain.value = 2.4;
      vib.connect(vibG);
      vibG.connect(o.detune);
      const g = ctx.createGain();
      g.gain.setValueAtTime(0.0001, cursor);
      g.gain.linearRampToValueAtTime(0.05, cursor + 0.18);
      g.gain.linearRampToValueAtTime(0.035, cursor + dur * 0.8);
      g.gain.exponentialRampToValueAtTime(0.0001, cursor + dur);
      const verb = ctx.createConvolver();
      verb.buffer = this._impulse;
      const wet = ctx.createGain();
      wet.gain.value = 1.6;
      o.connect(g);
      g.connect(this.sfxBus);
      g.connect(verb);
      verb.connect(wet);
      wet.connect(this.sfxBus);
      o.start(cursor);
      vib.start(cursor);
      o.stop(cursor + dur + 0.05);
      vib.stop(cursor + dur + 0.05);
      cursor += dur * 0.92;
    });
  }

  scooterPass(gain = 0.35) {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const o = ctx.createOscillator();
    o.type = 'sawtooth';
    o.frequency.setValueAtTime(58, t);
    o.frequency.linearRampToValueAtTime(96, t + 0.8);
    o.frequency.linearRampToValueAtTime(52, t + 2.0);
    const lp = ctx.createBiquadFilter();
    lp.type = 'lowpass';
    lp.frequency.setValueAtTime(400, t);
    lp.frequency.linearRampToValueAtTime(1100, t + 0.9);
    lp.frequency.linearRampToValueAtTime(300, t + 2.0);
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(0.09 * gain + 0.02, t + 0.5);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 2.1);
    o.connect(lp);
    lp.connect(g);
    g.connect(this.sfxBus);
    o.start(t);
    o.stop(t + 2.2);
  }

  footstep(surface = 'stone', strength = 1) {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const src = this._noiseSource();
    const bp = ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.value = surface === 'stone' ? 420 : 260;
    bp.Q.value = 1.4;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(0.09 * strength, t + 0.008);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 0.16);
    src.connect(bp);
    bp.connect(g);
    g.connect(this.sfxBus);
    src.start(t);
    src.stop(t + 0.18);
  }

  click() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const o = ctx.createOscillator();
    o.type = 'square';
    o.frequency.value = 1250;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.05, t);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 0.05);
    o.connect(g);
    g.connect(this.sfxBus);
    o.start(t);
    o.stop(t + 0.06);
  }

  lighter() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    // flint click
    const src = this._noiseSource();
    const hp = ctx.createBiquadFilter();
    hp.type = 'highpass';
    hp.frequency.value = 2600;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.12, t);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 0.08);
    src.connect(hp);
    hp.connect(g);
    g.connect(this.sfxBus);
    src.start(t);
    src.stop(t + 0.1);
    // flame whoosh
    const src2 = this._noiseSource();
    const lp = ctx.createBiquadFilter();
    lp.type = 'lowpass';
    lp.frequency.setValueAtTime(500, t + 0.05);
    lp.frequency.linearRampToValueAtTime(1600, t + 0.3);
    const g2 = ctx.createGain();
    g2.gain.setValueAtTime(0.0001, t + 0.05);
    g2.gain.linearRampToValueAtTime(0.07, t + 0.16);
    g2.gain.exponentialRampToValueAtTime(0.0001, t + 0.5);
    src2.connect(lp);
    lp.connect(g2);
    g2.connect(this.sfxBus);
    src2.start(t + 0.05);
    src2.stop(t + 0.55);
  }

  inhale() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const src = this._noiseSource();
    const bp = ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.setValueAtTime(900, t);
    bp.frequency.linearRampToValueAtTime(1700, t + 0.5);
    bp.Q.value = 1.1;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(0.05, t + 0.22);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 0.62);
    src.connect(bp);
    bp.connect(g);
    g.connect(this.sfxBus);
    src.start(t);
    src.stop(t + 0.66);
  }

  exhale() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const src = this._noiseSource();
    const lp = ctx.createBiquadFilter();
    lp.type = 'lowpass';
    lp.frequency.value = 1500;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(0.045, t + 0.12);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 0.9);
    src.connect(lp);
    lp.connect(g);
    g.connect(this.sfxBus);
    src.start(t);
    src.stop(t + 1.0);
  }

  knifeShing() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const o = ctx.createOscillator();
    o.type = 'triangle';
    o.frequency.setValueAtTime(2600, t);
    o.frequency.exponentialRampToValueAtTime(5400, t + 0.14);
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(0.06, t + 0.02);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 0.45);
    const src = this._noiseSource();
    const hp = ctx.createBiquadFilter();
    hp.type = 'highpass';
    hp.frequency.value = 4200;
    const g2 = ctx.createGain();
    g2.gain.setValueAtTime(0.05, t);
    g2.gain.exponentialRampToValueAtTime(0.0001, t + 0.3);
    o.connect(g);
    g.connect(this.sfxBus);
    src.connect(hp);
    hp.connect(g2);
    g2.connect(this.sfxBus);
    o.start(t);
    src.start(t);
    o.stop(t + 0.5);
    src.stop(t + 0.32);
  }

  impact(strength = 1) {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const o = ctx.createOscillator();
    o.type = 'sine';
    o.frequency.setValueAtTime(180 * strength, t);
    o.frequency.exponentialRampToValueAtTime(40, t + 0.22);
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.16 * strength, t);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 0.3);
    o.connect(g);
    g.connect(this.sfxBus);
    o.start(t);
    o.stop(t + 0.32);
    const src = this._noiseSource();
    const lp = ctx.createBiquadFilter();
    lp.type = 'lowpass';
    lp.frequency.value = 900;
    const g2 = ctx.createGain();
    g2.gain.setValueAtTime(0.12 * strength, t);
    g2.gain.exponentialRampToValueAtTime(0.0001, t + 0.18);
    src.connect(lp);
    lp.connect(g2);
    g2.connect(this.sfxBus);
    src.start(t);
    src.stop(t + 0.2);
  }

  coin() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    [0, 7].forEach((semi, i) => {
      const o = ctx.createOscillator();
      o.type = 'sine';
      o.frequency.value = NOTE(semi, 880 + i * 220);
      const g = ctx.createGain();
      g.gain.setValueAtTime(0.0001, t + i * 0.07);
      g.gain.linearRampToValueAtTime(0.07, t + i * 0.07 + 0.01);
      g.gain.exponentialRampToValueAtTime(0.0001, t + i * 0.07 + 0.3);
      o.connect(g);
      g.connect(this.sfxBus);
      o.start(t + i * 0.07);
      o.stop(t + i * 0.07 + 0.32);
    });
  }

  door() {
    if (!this.ready) return;
    const ctx = this.ctx;
    const t = ctx.currentTime;
    const src = this._noiseSource();
    const bp = ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.setValueAtTime(300, t);
    bp.frequency.linearRampToValueAtTime(700, t + 0.4);
    bp.Q.value = 7;
    const g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(0.06, t + 0.05);
    g.gain.exponentialRampToValueAtTime(0.0001, t + 0.65);
    src.connect(bp);
    bp.connect(g);
    g.connect(this.sfxBus);
    src.start(t);
    src.stop(t + 0.7);
  }

  /* ------------------------------------------------------------- engine loops */
  /** Pre-rendered-feel engine: 2 detuned saws + noise through a moving low-pass. */
  startEngine(kind = 'tmax') {
    if (!this.ready || this._engine) return;
    if (this._engine) return;
    const ctx = this.ctx;
    const out = ctx.createGain();
    out.gain.value = 0.0001;
    out.gain.setTargetAtTime(0.16, ctx.currentTime, 0.25);

    const lp = ctx.createBiquadFilter();
    lp.type = 'lowpass';
    lp.frequency.value = 700;
    lp.Q.value = 3.2;

    const o1 = ctx.createOscillator();
    o1.type = 'sawtooth';
    const o2 = ctx.createOscillator();
    o2.type = 'square';
    o2.detune.value = 9;

    const shaper = ctx.createWaveShaper();
    const curve = new Float32Array(1024);
    for (let i = 0; i < 1024; i++) {
      const x = (i / 1023) * 2 - 1;
      curve[i] = Math.tanh(x * 2.2) * 0.7;
    }
    shaper.curve = curve;

    // combustion noise
    const noise = this._noiseSource(true);
    const nbp = ctx.createBiquadFilter();
    nbp.type = 'bandpass';
    nbp.frequency.value = 320;
    nbp.Q.value = 1.6;
    const ng = ctx.createGain();
    ng.gain.value = 0.35;

    o1.connect(shaper);
    o2.connect(shaper);
    shaper.connect(lp);
    noise.connect(nbp);
    nbp.connect(ng);
    ng.connect(lp);
    lp.connect(out);
    out.connect(this.sfxBus);

    o1.start();
    o2.start();
    noise.start();

    this._engine = { out, lp, o1, o2, noise, nbp, kind, base: kind === 'tmax' ? 62 : 48 };
  }

  updateEngine({ rpm = 0.2, kind = 'tmax' } = {}) {
    if (!this._engine) return;
    const e = this._engine;
    const base = kind === 'tmax' ? 62 : 46;
    const rpmS = Math.max(0.08, Math.min(1, rpm));
    const f = base * (1 + rpmS * 3.3);
    const t = this.ctx.currentTime;
    e.o1.frequency.setTargetAtTime(f, t, 0.06);
    e.o2.frequency.setTargetAtTime(f * 0.5, t, 0.06);
    e.lp.frequency.setTargetAtTime(320 + rpmS * 2400, t, 0.08);
    e.nbp.frequency.setTargetAtTime(240 + rpmS * 700, t, 0.08);
    e.out.gain.setTargetAtTime(0.09 + rpmS * 0.1, t, 0.1);
  }

  stopEngine() {
    if (!this._engine) return;
    const e = this._engine;
    const t = this.ctx.currentTime;
    e.out.gain.setTargetAtTime(0.0001, t, 0.14);
    setTimeout(() => {
      try {
        e.o1.stop();
        e.o2.stop();
        e.noise.stop();
      } catch {
        /* noop */
      }
    }, 500);
    this._engine = null;
  }

  /* ------------------------------------------------------------ darija voice */
  /**
   * A compact "vocal" synth. Real recorded darija is not redistributable in a
   * sandbox build, so each line is vocalised as a pitched formant sequence —
   * it reads as a stylised radio voice-over and stays fully original.
   * Captions are rendered by the HUD at the same time, so the meaning is
   * always clear to the player.
   */
  speak(text, { pitch = 1, rate = 1, mood = 'calm', who = '' } = {}) {
    if (!this.ready || !this.voiceOn) return;
    if (this._speaking) return;
    this._speaking = true;
    const ctx = this.ctx;
    const now = ctx.currentTime + 0.02;

    const syllables = this._syllabify(text);
    const formantsTable = {
      a: [730, 1090, 2440],
      i: [270, 2290, 3010],
      u: [300, 870, 2240],
      e: [530, 1840, 2480],
      o: [570, 840, 2410],
    };
    const vowels = Object.keys(formantsTable);

    const master = ctx.createGain();
    master.gain.value = 0.9;
    const verb = ctx.createConvolver();
    verb.buffer = this._impulse;
    const wet = ctx.createGain();
    wet.gain.value = 0.22;
    master.connect(this.voiceBus);
    master.connect(verb);
    verb.connect(wet);
    wet.connect(this.voiceBus);

    let cursor = now;
    const basePitch = (mood === 'angry' ? 132 : mood === 'happy' ? 165 : 148) * pitch;

    for (let i = 0; i < syllables.length; i++) {
      const syl = syllables[i];
      const dur = Math.max(0.075, syl.dur / rate);
      const vowel = syl.vowel;
      const f = formantsTable[vowel] || formantsTable.a;

      const glottal = ctx.createOscillator();
      glottal.type = 'sawtooth';
      const pitchStart = basePitch * (1 + (Math.random() - 0.5) * 0.06);
      const isEnd = i === syllables.length - 1;
      const contour = isEnd ? (mood === 'angry' ? -0.14 : -0.08) : Math.random() < 0.5 ? 0.06 : -0.04;
      glottal.frequency.setValueAtTime(pitchStart, cursor);
      glottal.frequency.linearRampToValueAtTime(pitchStart * (1 + contour), cursor + dur);

      const srcGain = ctx.createGain();
      srcGain.gain.setValueAtTime(0.0001, cursor);
      srcGain.gain.linearRampToValueAtTime(0.5, cursor + 0.012);
      srcGain.gain.setValueAtTime(0.42, cursor + dur * 0.72);
      srcGain.gain.exponentialRampToValueAtTime(0.0001, cursor + dur);

      // three formant band-passes = cheap but convincing vowel
      const sum = ctx.createGain();
      sum.gain.value = 1;
      f.forEach((freq, idx) => {
        const bp = ctx.createBiquadFilter();
        bp.type = 'bandpass';
        bp.frequency.setValueAtTime(freq, cursor);
        bp.frequency.linearRampToValueAtTime(freq * (1 + (Math.random() - 0.5) * 0.04), cursor + dur);
        bp.Q.value = idx === 0 ? 9 : 14;
        const g = ctx.createGain();
        g.gain.value = idx === 0 ? 1.0 : idx === 1 ? 0.55 : 0.22;
        if (syl.cons === 's' || syl.cons === 'sh' || syl.cons === 'h' || syl.cons === 'kh') {
          bp.type = 'bandpass';
          bp.frequency.value = 3200 + Math.random() * 900;
          bp.Q.value = 1.6;
          g.gain.value = idx === 0 ? 0.5 : 0.16;
        }
        glottal.connect(bp);
        bp.connect(g);
        g.connect(sum);
      });

      // consonant transient
      if (syl.cons && syl.cons !== 'h') {
        const n = this._noiseSource();
        const nf = ctx.createBiquadFilter();
        nf.type = syl.cons === 's' || syl.cons === 'sh' ? 'highpass' : 'bandpass';
        nf.frequency.value = syl.cons === 'k' || syl.cons === 'q' ? 1800 : syl.cons === 'b' ? 600 : 2800;
        const ng = ctx.createGain();
        ng.gain.setValueAtTime(0.22, cursor);
        ng.gain.exponentialRampToValueAtTime(0.0001, cursor + Math.min(0.09, dur));
        n.connect(nf);
        nf.connect(ng);
        ng.connect(master);
        n.start(cursor);
        n.stop(cursor + 0.1);
      }

      sum.connect(srcGain);
      srcGain.connect(master);

      glottal.start(cursor);
      glottal.stop(cursor + dur + 0.02);

      cursor += dur + (syl.gap || 0.01);
    }

    const total = (cursor - now) * 1000;
    setTimeout(() => {
      this._speaking = false;
    }, total + 120);
    return total;
  }

  _syllabify(text) {
    const vowels = 'ائوىيـاouaei';
    const out = [];
    const cleaned = String(text || '')
      .replace(/[^\u0621-\u064Aa-zA-Z\s]/g, ' ')
      .split(/\s+/)
      .filter(Boolean);
    for (const word of cleaned) {
      const chars = word.split('');
      let cur = { cons: null, vowel: 'a', dur: 0.14 };
      for (const ch of chars) {
        if (vowels.includes(ch)) {
          cur.vowel =
            'اوي'.includes(ch) && 'وا'.includes(ch) ? 'u' : 'يو'.includes(ch) ? 'i' : 'ا'.includes(ch) ? 'a' : 'e';
          out.push({ ...cur });
          cur = { cons: null, vowel: 'a', dur: 0.12 };
        } else if (!cur.cons) {
          cur.cons = /[سصث]/.test(ch) ? 's' : /[شچ]/.test(ch) ? 'sh' : /[قهك]/.test(ch) ? 'q' : /[بم]/.test(ch) ? 'b' : 'k';
        }
      }
      if (out.length === 0 || cur.cons) out.push({ ...cur, dur: 0.1 });
      out[out.length - 1].gap = 0.05;
    }
    if (!out.length) out.push({ cons: null, vowel: 'a', dur: 0.15 });
    return out;
  }
}

export const audio = new AudioEngine();
