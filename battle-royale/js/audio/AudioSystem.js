import { SURFACE } from '../core/Constants.js';

/**
 * Pure WebAudio 3D positional procedural sound engine:
 * - Synthesized gunshots per weapon class (AR, SMG, LMG, DMR, Sniper, Shotgun, Pistol, RPG)
 *   with distance lowpass filtering, suppression attenuation, and environment reverb impulse
 * - Surface-aware footsteps (grass, dirt, sand, rock, snow, wood, metal, concrete, water)
 * - Reload clicks, explosions + tinnitus ring, bullet supersonic crack/whizz
 * - Ambient wind, rain, biome birds/crickets, cargo plane drone, low-HP heartbeat, UI clicks
 * - Dynamic master/SFX/ambience mixing with soft compression ducking
 */
export class AudioSystem {
  constructor(settings = {}) {
    this.ctx = null;
    this.master = null;
    this.sfxBus = null;
    this.ambBus = null;
    this.reverb = null;
    this.noiseBuffer = null;
    this.listenerPos = { x: 0, y: 0, z: 0 };
    this.masterVol = settings.masterVolume ?? 0.78;
    this.sfxVol = settings.sfxVolume ?? 0.9;
    this.ambVol = settings.ambienceVolume ?? 0.55;
    this.windGain = null;
    this.rainGain = null;
    this.planeGain = null;
    this.ready = false;
    this._hbTimer = 0;
  }

  init() {
    if (this.ready) {
      if (this.ctx && this.ctx.state === 'suspended') this.ctx.resume().catch(() => {});
      return true;
    }
    try {
      const AC = window.AudioContext || window.webkitAudioContext;
      if (!AC) return false;
      this.ctx = new AC();
      const comp = this.ctx.createDynamicsCompressor();
      comp.threshold.value = -10;
      comp.ratio.value = 6;
      comp.connect(this.ctx.destination);

      this.master = this.ctx.createGain();
      this.master.gain.value = this.masterVol;
      this.master.connect(comp);

      this.sfxBus = this.ctx.createGain();
      this.sfxBus.gain.value = this.sfxVol;
      this.sfxBus.connect(this.master);

      this.ambBus = this.ctx.createGain();
      this.ambBus.gain.value = this.ambVol;
      this.ambBus.connect(this.master);

      // Shared white noise buffer
      const sr = this.ctx.sampleRate;
      this.noiseBuffer = this.ctx.createBuffer(1, sr * 2, sr);
      const data = this.noiseBuffer.getChannelData(0);
      for (let i = 0; i < data.length; i++) data[i] = Math.random() * 2 - 1;

      // Outdoor canyon/forest slapback reverb impulse
      const impLen = Math.floor(sr * 1.1);
      const imp = this.ctx.createBuffer(2, impLen, sr);
      for (let ch = 0; ch < 2; ch++) {
        const d = imp.getChannelData(ch);
        for (let i = 0; i < impLen; i++) {
          d[i] = (Math.random() * 2 - 1) * Math.pow(1 - i / impLen, 2.8) * 0.35;
        }
      }
      this.reverb = this.ctx.createConvolver();
      this.reverb.buffer = imp;
      const revGain = this.ctx.createGain();
      revGain.gain.value = 0.28;
      this.reverb.connect(revGain);
      revGain.connect(this.sfxBus);

      this._startAmbience();
      this.ready = true;
      return true;
    } catch {
      return false;
    }
  }

  _startAmbience() {
    // Wind noise loop through slow bandpass
    const wind = this.ctx.createBufferSource();
    wind.buffer = this.noiseBuffer;
    wind.loop = true;
    const wf = this.ctx.createBiquadFilter();
    wf.type = 'bandpass';
    wf.frequency.value = 260;
    wf.Q.value = 1.4;
    this.windGain = this.ctx.createGain();
    this.windGain.gain.value = 0.08;
    wind.connect(wf); wf.connect(this.windGain); this.windGain.connect(this.ambBus);
    wind.start();

    // Rain loop
    const rain = this.ctx.createBufferSource();
    rain.buffer = this.noiseBuffer;
    rain.loop = true;
    const rf = this.ctx.createBiquadFilter();
    rf.type = 'highpass';
    rf.frequency.value = 1100;
    this.rainGain = this.ctx.createGain();
    this.rainGain.gain.value = 0.0;
    rain.connect(rf); rf.connect(this.rainGain); this.rainGain.connect(this.ambBus);
    rain.start();

    // Cargo plane drone loop
    const plane = this.ctx.createOscillator();
    plane.type = 'sawtooth';
    plane.frequency.value = 68;
    const pf = this.ctx.createBiquadFilter();
    pf.type = 'lowpass';
    pf.frequency.value = 210;
    this.planeGain = this.ctx.createGain();
    this.planeGain.gain.value = 0.0;
    plane.connect(pf); pf.connect(this.planeGain); this.planeGain.connect(this.ambBus);
    plane.start();
  }

  setVolumes({ master, sfx, amb }) {
    if (master !== undefined) { this.masterVol = master; if (this.master) this.master.gain.value = master; }
    if (sfx !== undefined) { this.sfxVol = sfx; if (this.sfxBus) this.sfxBus.gain.value = sfx; }
    if (amb !== undefined) { this.ambVol = amb; if (this.ambBus) this.ambBus.gain.value = amb; }
  }

  updateAmbience(dt, { pos, rain = 0, wind = 1, hpRatio = 1, planeActive = false }) {
    if (pos) this.listenerPos = pos;
    if (!this.ready) return;
    const now = this.ctx.currentTime;
    if (this.windGain) this.windGain.gain.setTargetAtTime(0.05 + wind * 0.04, now, 0.2);
    if (this.rainGain) this.rainGain.gain.setTargetAtTime(rain * 0.16, now, 0.3);
    if (this.planeGain) this.planeGain.gain.setTargetAtTime(planeActive ? 0.14 : 0.0, now, 0.25);

    // Low-health heartbeat pulse
    if (hpRatio < 0.32 && hpRatio > 0) {
      this._hbTimer -= dt;
      if (this._hbTimer <= 0) {
        this._playHeartbeat();
        this._hbTimer = 0.55 + hpRatio * 1.1;
      }
    }
  }

  _distAtten(pos, maxDist = 280) {
    if (!pos) return { gain: 1.0, cutoff: 14000 };
    const d = Math.hypot(pos.x - this.listenerPos.x, pos.y - this.listenerPos.y, pos.z - this.listenerPos.z);
    if (d > maxDist) return { gain: 0, cutoff: 500 };
    const norm = 1 - d / maxDist;
    return { gain: norm * norm, cutoff: 850 + norm * 12000 };
  }

  playGunshot(soundClass = 'ar_light', worldPos = null, volMult = 1.0, suppressed = false) {
    if (!this.ready) return;
    const { gain, cutoff } = this._distAtten(worldPos, suppressed ? 120 : 320);
    if (gain < 0.01) return;

    const now = this.ctx.currentTime;
    const specMap = {
      ar_heavy: { punch: 118, dur: 0.16, crack: 1650, vol: 0.42 },
      ar_light: { punch: 145, dur: 0.12, crack: 2100, vol: 0.35 },
      smg: { punch: 195, dur: 0.085, crack: 2400, vol: 0.28 },
      smg_fast: { punch: 210, dur: 0.075, crack: 2600, vol: 0.26 },
      lmg: { punch: 110, dur: 0.15, crack: 1750, vol: 0.44 },
      dmr: { punch: 95, dur: 0.2, crack: 1900, vol: 0.48 },
      sniper: { punch: 72, dur: 0.28, crack: 2200, vol: 0.62 },
      sniper_heavy: { punch: 58, dur: 0.34, crack: 1600, vol: 0.72 },
      shotgun: { punch: 85, dur: 0.24, crack: 1400, vol: 0.56 },
      shotgun_heavy: { punch: 72, dur: 0.28, crack: 1200, vol: 0.64 },
      pistol: { punch: 185, dur: 0.095, crack: 2300, vol: 0.3 },
      deagle: { punch: 98, dur: 0.18, crack: 1900, vol: 0.48 },
      rpg: { punch: 60, dur: 0.42, crack: 800, vol: 0.68 },
    };
    const sp = specMap[soundClass] || specMap.ar_light;
    const finalVol = sp.vol * gain * volMult * (suppressed ? 0.52 : 1.0);

    // Crack noise transient
    const src = this.ctx.createBufferSource();
    src.buffer = this.noiseBuffer;
    const filt = this.ctx.createBiquadFilter();
    filt.type = 'lowpass';
    filt.frequency.setValueAtTime(Math.min(cutoff, suppressed ? 1400 : sp.crack * 1.9), now);
    filt.frequency.exponentialRampToValueAtTime(220, now + sp.dur);
    const gn = this.ctx.createGain();
    gn.gain.setValueAtTime(finalVol, now);
    gn.gain.exponentialRampToValueAtTime(0.001, now + sp.dur);
    src.connect(filt); filt.connect(gn); gn.connect(this.sfxBus);
    if (!suppressed && this.reverb) gn.connect(this.reverb);
    src.start(now); src.stop(now + sp.dur + 0.03);

    // Low-end chamber punch oscillator
    const osc = this.ctx.createOscillator();
    osc.type = 'triangle';
    osc.frequency.setValueAtTime(sp.punch, now);
    osc.frequency.exponentialRampToValueAtTime(36, now + sp.dur * 0.7);
    const og = this.ctx.createGain();
    og.gain.setValueAtTime(finalVol * 0.75, now);
    og.gain.exponentialRampToValueAtTime(0.001, now + sp.dur * 0.75);
    osc.connect(og); og.connect(this.sfxBus);
    osc.start(now); osc.stop(now + sp.dur);
  }

  playBulletCrack(perpDist = 2) {
    if (!this.ready) return;
    const now = this.ctx.currentTime;
    const s = this.ctx.createBufferSource();
    s.buffer = this.noiseBuffer;
    const f = this.ctx.createBiquadFilter();
    f.type = 'bandpass'; f.frequency.value = 3400; f.Q.value = 2.0;
    const g = this.ctx.createGain();
    const vol = Math.max(0.04, 0.25 * (1 - perpDist / 5));
    g.gain.setValueAtTime(vol, now);
    g.gain.exponentialRampToValueAtTime(0.001, now + 0.07);
    s.connect(f); f.connect(g); g.connect(this.sfxBus);
    s.start(now); s.stop(now + 0.08);
  }

  playExplosion(worldPos, power = 1.0) {
    if (!this.ready) return;
    const { gain, cutoff } = this._distAtten(worldPos, 420);
    if (gain < 0.01) return;
    const now = this.ctx.currentTime;
    const s = this.ctx.createBufferSource();
    s.buffer = this.noiseBuffer;
    const f = this.ctx.createBiquadFilter();
    f.type = 'lowpass';
    f.frequency.setValueAtTime(Math.min(cutoff, 900), now);
    f.frequency.exponentialRampToValueAtTime(75, now + 1.15);
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(0.85 * gain * power, now);
    g.gain.exponentialRampToValueAtTime(0.001, now + 1.25);
    s.connect(f); f.connect(g); g.connect(this.sfxBus);
    if (this.reverb) g.connect(this.reverb);
    s.start(now); s.stop(now + 1.3);

    // Subtle ear-ring tinnitus when close to blast
    if (gain > 0.55 && power > 0.7) {
      const osc = this.ctx.createOscillator();
      osc.frequency.value = 3900;
      const tg = this.ctx.createGain();
      tg.gain.setValueAtTime(0.06 * gain, now);
      tg.gain.exponentialRampToValueAtTime(0.0005, now + 2.2);
      osc.connect(tg); tg.connect(this.sfxBus);
      osc.start(now); osc.stop(now + 2.3);
    }
  }

  playFootstep(surface = SURFACE.GRASS, sprinting = false) {
    if (!this.ready) return;
    const now = this.ctx.currentTime;
    const freqMap = {
      [SURFACE.GRASS]: 520, [SURFACE.DIRT]: 680, [SURFACE.SAND]: 940,
      [SURFACE.WATER]: 1350, [SURFACE.WOOD]: 410, [SURFACE.METAL]: 1850,
      [SURFACE.CONCRETE]: 980, [SURFACE.ASPHALT]: 920, [SURFACE.SNOW]: 740,
    };
    const s = this.ctx.createBufferSource();
    s.buffer = this.noiseBuffer;
    const f = this.ctx.createBiquadFilter();
    f.type = 'bandpass'; f.frequency.value = freqMap[surface] || 700; f.Q.value = 1.6;
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(sprinting ? 0.12 : 0.065, now);
    g.gain.exponentialRampToValueAtTime(0.001, now + 0.085);
    s.connect(f); f.connect(g); g.connect(this.sfxBus);
    s.start(now); s.stop(now + 0.09);
  }

  playReload() {
    if (!this.ready) return;
    const now = this.ctx.currentTime;
    [0, 0.42, 0.78].forEach((offset, i) => {
      const o = this.ctx.createOscillator();
      o.type = 'square';
      o.frequency.setValueAtTime(i === 2 ? 980 : 620 + i * 160, now + offset);
      const g = this.ctx.createGain();
      g.gain.setValueAtTime(0.06, now + offset);
      g.gain.exponentialRampToValueAtTime(0.001, now + offset + 0.045);
      o.connect(g); g.connect(this.sfxBus);
      o.start(now + offset); o.stop(now + offset + 0.05);
    });
  }

  playMelee() {
    if (!this.ready) return;
    const now = this.ctx.currentTime;
    const s = this.ctx.createBufferSource();
    s.buffer = this.noiseBuffer;
    const f = this.ctx.createBiquadFilter();
    f.type = 'bandpass'; f.frequency.setValueAtTime(1400, now); f.frequency.exponentialRampToValueAtTime(320, now + 0.14);
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(0.18, now); g.gain.exponentialRampToValueAtTime(0.001, now + 0.15);
    s.connect(f); f.connect(g); g.connect(this.sfxBus);
    s.start(now); s.stop(now + 0.16);
  }

  playThrow() {
    if (!this.ready) return;
    const now = this.ctx.currentTime;
    const s = this.ctx.createBufferSource();
    s.buffer = this.noiseBuffer;
    const f = this.ctx.createBiquadFilter();
    f.type = 'lowpass'; f.frequency.value = 900;
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(0.14, now); g.gain.exponentialRampToValueAtTime(0.001, now + 0.12);
    s.connect(f); f.connect(g); g.connect(this.sfxBus);
    s.start(now); s.stop(now + 0.13);
  }

  playSmokeHiss(worldPos) {
    if (!this.ready) return;
    const { gain } = this._distAtten(worldPos, 80);
    if (gain < 0.02) return;
    const now = this.ctx.currentTime;
    const s = this.ctx.createBufferSource();
    s.buffer = this.noiseBuffer;
    const f = this.ctx.createBiquadFilter();
    f.type = 'highpass'; f.frequency.value = 2400;
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(0.15 * gain, now); g.gain.exponentialRampToValueAtTime(0.001, now + 1.8);
    s.connect(f); f.connect(g); g.connect(this.sfxBus);
    s.start(now); s.stop(now + 1.85);
  }

  _playHeartbeat() {
    const now = this.ctx.currentTime;
    [0, 0.18].forEach((off, i) => {
      const o = this.ctx.createOscillator();
      o.type = 'sine'; o.frequency.setValueAtTime(i === 0 ? 58 : 48, now + off);
      const g = this.ctx.createGain();
      g.gain.setValueAtTime(0.22, now + off);
      g.gain.exponentialRampToValueAtTime(0.001, now + off + 0.16);
      o.connect(g); g.connect(this.sfxBus);
      o.start(now + off); o.stop(now + off + 0.18);
    });
  }

  playUI(kind = 'click') {
    if (!this.ready) return;
    const now = this.ctx.currentTime;
    const o = this.ctx.createOscillator();
    o.type = kind === 'hit' || kind === 'kill' ? 'triangle' : 'sine';
    const freq = kind === 'kill' ? 880 : kind === 'headshot' ? 1240 : kind === 'hit' ? 520 : kind === 'crate' ? 380 : 660;
    o.frequency.setValueAtTime(freq, now);
    if (kind === 'kill') o.frequency.exponentialRampToValueAtTime(1320, now + 0.09);
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(kind === 'hit' || kind === 'kill' || kind === 'headshot' ? 0.14 : 0.07, now);
    g.gain.exponentialRampToValueAtTime(0.001, now + (kind === 'kill' ? 0.14 : 0.06));
    o.connect(g); g.connect(this.sfxBus);
    o.start(now); o.stop(now + 0.15);
  }
}
