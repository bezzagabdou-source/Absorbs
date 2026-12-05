/**
 * ALGER HOMTI — HUD + menus controller.
 *
 * Owns every DOM interaction: boot sequence, title screen, the tilted glass
 * settings panel, pause, the minimap (drawn from the real world colliders and
 * road graph), touch stick, action buttons and the mission objective ticker.
 */

import * as THREE from 'three';
import { LANGS, resolvePreset, QUALITY_TIERS, money as fmtMoney } from '../core/settings.js';
import { ROADS, WORLD, heightAt, districtAt } from '../world/terrain.js';
import { audio } from '../audio/audio.js';

const $ = (id) => document.getElementById(id);

export class HUD {
  constructor(game) {
    this.game = game;
    this.settings = game.settings;
    this.lang = LANGS[this.settings.lang] || LANGS.ar;
    this.bootEl = $('boot');
    this.menuEl = $('menu');
    this.hudEl = $('hud');
    this.settingsEl = $('settings');
    this.aboutEl = $('about');
    this.pauseEl = $('pause');
    this.logo = null;
    this.minimapCtx = $('minimap')?.getContext('2d');
    this.mmTimer = 0;
    this.objective = '';
    this._bind();
    this._applyLang();
  }

  /* --------------------------------------------------------------- binding */
  _bind() {
    const click = (f) => (e) => {
      e.preventDefault();
      audio.click();
      f(e);
    };

    $('menuList')?.addEventListener('click', (e) => {
      const btn = e.target.closest('[data-act]');
      if (!btn) return;
      audio.click();
      const act = btn.dataset.act;
      if (act === 'play') this.game.startGame(false);
      else if (act === 'continue') this.game.startGame(true);
      else if (act === 'settings') this.openSettings();
      else if (act === 'about') this.aboutEl.classList.remove('hidden');
    });

    $('settingsClose')?.addEventListener('click', click(() => this.closeSettings()));
    $('aboutClose')?.addEventListener('click', click(() => this.aboutEl.classList.add('hidden')));
    $('settingsApply')?.addEventListener('click', click(() => this.closeSettings(true)));
    $('settingsReset')?.addEventListener('click', click(() => this.game.resetSettings()));

    $('pauseBtn')?.addEventListener('click', click(() => this.game.pause()));
    $('pauseClose')?.addEventListener('click', click(() => this.game.resume()));
    $('pauseResume')?.addEventListener('click', click(() => this.game.resume()));
    $('pauseSettings')?.addEventListener('click', click(() => { this.pauseEl.classList.add('hidden'); this.openSettings(); }));
    $('pauseSave')?.addEventListener('click', click(() => this.game.saveGame(true)));
    $('pauseQuit')?.addEventListener('click', click(() => this.game.quitToMenu()));

    // quality segmented control
    document.querySelectorAll('#qualitySeg button').forEach((b) => {
      b.addEventListener('click', (e) => {
        e.preventDefault();
        audio.click();
        this.game.setQuality(b.dataset.q);
        this.syncSettingsUI();
      });
    });

    // language
    document.querySelectorAll('#langSeg button').forEach((b) => {
      b.addEventListener('click', (e) => {
        e.preventDefault();
        audio.click();
        this.game.setLang(b.dataset.l);
        this.lang = LANGS[this.settings.lang] || LANGS.ar;
        this._applyLang();
        this.syncSettingsUI();
      });
    });

    const bindRange = (id, key, fmt, apply) => {
      const el = $(id);
      if (!el) return;
      el.addEventListener('input', () => {
        const v = Number(el.value);
        apply(v);
        $(id.replace('Range', 'Value')).textContent = fmt(v);
      });
    };
    bindRange('shadowRange', 'shadows', (v) => ['OFF', '512', '1024', '2048'][v], (v) => { this.settings.shadows = v; this.game.applySettings(); });
    bindRange('drawRange', 'draw', (v) => ['قصير', 'متوسط', 'بعيد', 'أقصى'][v] || '', (v) => { this.settings.draw = v; this.game.applySettings(); });
    bindRange('bloomRange', 'bloom', (v) => ['OFF', 'LOW', 'FULL'][v], (v) => { this.settings.bloom = v; this.game.applySettings(); });
    bindRange('particleRange', 'particles', (v) => ['OFF', 'قليل', 'متوسط', 'كامل'][v] || '', (v) => { this.settings.particles = v; this.game.applySettings(); });
    bindRange('masterRange', 'master', (v) => `${v}%`, (v) => { this.settings.master = v / 100; this.game.applyAudio(); });
    bindRange('musicRange', 'music', (v) => `${v}%`, (v) => { this.settings.music = v / 100; this.game.applyAudio(); });
    bindRange('sfxRange', 'sfx', (v) => `${v}%`, (v) => { this.settings.sfx = v / 100; this.game.applyAudio(); });
    bindRange('sensRange', 'sens', (v) => (v / 100).toFixed(2), (v) => { this.settings.sens = v / 100; this.game.applySettings(); });

    $('optVoice')?.addEventListener('change', (e) => {
      this.settings.voice = e.target.checked;
      audio.setVoice(this.settings.voice);
      this.game.saveSettings();
    });
    $('optMusic')?.addEventListener('change', (e) => {
      this.settings.musicOn = e.target.checked;
      audio.setMusic(this.settings.musicOn);
      this.game.saveSettings();
    });
    $('optFps')?.addEventListener('change', (e) => {
      this.settings.showFps = e.target.checked;
      $('fps')?.classList.toggle('hidden', !this.settings.showFps);
      this.game.saveSettings();
    });
    $('optLeftHand')?.addEventListener('change', (e) => {
      this.settings.leftHand = e.target.checked;
      this._applyHandedness();
      this.game.saveSettings();
    });
  }

  _applyHandedness() {
    const stick = document.getElementById('stick');
    const btns = document.querySelector('.btns');
    if (!stick || !btns) return;
    const left = this.settings.leftHand;
    stick.style.insetInlineStart = left ? 'auto' : '16px';
    stick.style.insetInlineEnd = left ? '16px' : 'auto';
    btns.style.insetInlineEnd = left ? 'auto' : '14px';
    btns.style.insetInlineStart = left ? '14px' : 'auto';
  }

  /* ---------------------------------------------------------------- labels */
  _applyLang() {
    const L = this.lang;
    document.documentElement.lang = this.settings.lang;
    document.documentElement.dir = this.settings.lang === 'ar' ? 'rtl' : 'ltr';
    document.querySelectorAll('[data-i18n]').forEach((el) => {
      const key = el.dataset.i18n;
      if (L[key]) el.textContent = L[key];
    });
    const lv = $('langValue');
    if (lv) lv.textContent = L.name;
    this._applyHandedness();
  }

  /* ------------------------------------------------------- boot / progress */
  setBoot(pct, step) {
    const bar = $('bootBar');
    const pctEl = $('bootPct');
    const stepEl = $('bootStep');
    if (bar) bar.style.width = `${Math.round(pct * 100)}%`;
    if (pctEl) pctEl.textContent = `${Math.round(pct * 100)}%`;
    if (stepEl) stepEl.textContent = step;
  }

  hideBoot() {
    this.bootEl?.classList.add('hidden');
    document.body.classList.remove('booting');
  }

  showMenu() {
    this.menuEl?.classList.remove('hidden');
    this.hudEl?.classList.add('hidden');
    this.pauseEl?.classList.add('hidden');
    document.body.classList.remove('playing');
    if (!this.logo) {
      const canvas = $('logoCanvas');
      if (canvas) {
        // import lazily to keep boot fast
        import('./logo.js').then(({ LogoRenderer }) => {
          this.logo = new LogoRenderer(canvas);
          this._logoLoop();
        });
      }
    }
    this.syncSettingsUI();
    const clock = new Date();
    const str = `${String(clock.getHours()).padStart(2, '0')}:${String(clock.getMinutes()).padStart(2, '0')}`;
    if ($('menuClock')) $('menuClock').textContent = str;
  }

  _logoLoop = () => {
    if (!this.logo) return;
    const now = performance.now();
    const dt = Math.min(0.05, (now - (this._logoPrev || now)) / 1000);
    this._logoPrev = now;
    this._logoIn = Math.min(1, (this._logoIn || 0) + dt * 1.4);
    this.logo.render(dt, this._logoIn);
    if (!this.menuEl.classList.contains('hidden')) requestAnimationFrame(this._logoLoop);
  };

  showHUD() {
    this.menuEl?.classList.add('hidden');
    this.hudEl?.classList.remove('hidden');
    document.body.classList.add('playing');
  }

  openSettings() {
    this.settingsEl?.classList.remove('hidden');
    this.pauseEl?.classList.add('hidden');
    this.syncSettingsUI();
  }

  closeSettings(apply = false) {
    this.settingsEl?.classList.add('hidden');
    if (apply) this.game.applyAudio();
    if (this.game.state === 'playing' && this.game.paused) this.pauseEl?.classList.remove('hidden');
    this.game.saveSettings();
  }

  syncSettingsUI() {
    const s = this.settings;
    document.querySelectorAll('#qualitySeg button').forEach((b) => b.classList.toggle('on', b.dataset.q === s.quality));
    document.querySelectorAll('#langSeg button').forEach((b) => b.classList.toggle('on', b.dataset.l === s.lang));
    const qv = $('qualityValue');
    if (qv) qv.textContent = s.quality.toUpperCase();
    const setV = (id, txt) => {
      const el = $(id);
      if (el) el.textContent = txt;
    };
    $('shadowRange') && ($('shadowRange').value = s.shadows);
    $('drawRange') && ($('drawRange').value = s.draw);
    $('bloomRange') && ($('bloomRange').value = s.bloom);
    $('particleRange') && ($('particleRange').value = s.particles);
    $('masterRange') && ($('masterRange').value = Math.round(s.master * 100));
    $('musicRange') && ($('musicRange').value = Math.round(s.music * 100));
    $('sfxRange') && ($('sfxRange').value = Math.round(s.sfx * 100));
    $('sensRange') && ($('sensRange').value = Math.round(s.sens * 100));
    setV('shadowValue', ['OFF', '512', '1024', '2048'][s.shadows]);
    setV('drawValue', ['قصير', 'متوسط', 'بعيد', 'أقصى'][s.draw] || '');
    setV('bloomValue', ['OFF', 'LOW', 'FULL'][s.bloom]);
    setV('particleValue', ['OFF', 'قليل', 'متوسط', 'كامل'][s.particles] || '');
    setV('masterValue', `${Math.round(s.master * 100)}%`);
    setV('musicValue', `${Math.round(s.music * 100)}%`);
    setV('sfxValue', `${Math.round(s.sfx * 100)}%`);
    setV('sensValue', s.sens.toFixed(2));
    $('optVoice') && ($('optVoice').checked = s.voice);
    $('optMusic') && ($('optMusic').checked = s.musicOn);
    $('optFps') && ($('optFps').checked = s.showFps);
    $('optLeftHand') && ($('optLeftHand').checked = s.leftHand);
    const badge = $('qualityBadge');
    if (badge) badge.textContent = s.quality.toUpperCase();
    this._applyHandedness();
  }

  /* ----------------------------------------------------------------- HUD */
  update(dt, data) {
    const { player, vehicle, fps, timeOfDay } = data;
    // meters
    const hp = $('hpBar');
    if (hp) hp.style.width = `${Math.round(player.health * 100)}%`;
    const st = $('stBar');
    if (st) st.style.width = `${Math.round(player.stamina * 100)}%`;
    const mv = $('money');
    if (mv) mv.textContent = fmtMoney(player.money);
    const clockEl = $('clock');
    if (clockEl) {
      const hours = 15 + timeOfDay * 6;
      const hh = Math.floor(hours) % 24;
      const mm = Math.floor((hours % 1) * 60);
      clockEl.textContent = `${String(hh).padStart(2, '0')}:${String(mm).padStart(2, '0')}`;
    }
    // speedo
    const speedo = $('speedo');
    if (speedo) {
      speedo.classList.toggle('hidden', !vehicle);
      if (vehicle) {
        const kmh = Math.round(vehicle.kmh);
        $('spNum').textContent = kmh;
        const frac = Math.min(1, kmh / 160);
        const circ = 2 * Math.PI * 52 * 0.75;
        $('spFill').style.strokeDasharray = `${frac * circ} 400`;
      }
    }
    // fps
    if (this.settings.showFps) {
      const f = $('fps');
      if (f) {
        f.classList.remove('hidden');
        f.textContent = `${Math.round(fps)} FPS · ${this.game.preset?.tier?.toUpperCase() || ''}`;
      }
    }
    // minimap at ~8 Hz
    this.mmTimer += dt;
    if (this.mmTimer > 0.12) {
      this.mmTimer = 0;
      this._drawMinimap(player, vehicle);
    }
  }

  _drawMinimap(player, vehicle) {
    const ctx = this.minimapCtx;
    if (!ctx) return;
    const S = 320;
    const cx = S / 2;
    const scale = S / 420; // world metres visible
    const px = player.position.x;
    const pz = player.position.z;
    const yaw = player.heading;
    ctx.clearRect(0, 0, S, S);
    ctx.save();
    ctx.beginPath();
    ctx.arc(cx, cx, cx - 3, 0, 6.28);
    ctx.clip();
    ctx.fillStyle = 'rgba(3,20,13,0.92)';
    ctx.fillRect(0, 0, S, S);

    // rotate the map so the player always points up
    ctx.translate(cx, cx);
    ctx.rotate(yaw);
    ctx.translate(-px * scale, -pz * scale);

    // roads
    ctx.strokeStyle = 'rgba(120,200,160,0.30)';
    for (const r of ROADS) {
      ctx.lineWidth = Math.max(2, r.width * scale * 0.8);
      ctx.beginPath();
      if (r.dir === 'x') {
        ctx.moveTo(r.from * scale, r.at * scale);
        ctx.lineTo(r.to * scale, r.at * scale);
      } else {
        ctx.moveTo(r.at * scale, r.from * scale);
        ctx.lineTo(r.at * scale, r.to * scale);
      }
      ctx.stroke();
    }
    // sea
    ctx.fillStyle = 'rgba(30,110,150,0.5)';
    ctx.fillRect(-400 * scale, -300 * scale, 800 * scale, 174 * scale);

    // buildings
    ctx.fillStyle = 'rgba(180,230,205,0.20)';
    for (const c of this.game.world.colliders) {
      if (c.type !== 'AABB') continue;
      const dx = c.minX - px;
      const dz = c.minZ - pz;
      if (Math.abs(dx) > 220 || Math.abs(dz) > 220) continue;
      ctx.fillRect(c.minX * scale, c.minZ * scale, (c.maxX - c.minX) * scale, (c.maxZ - c.minZ) * scale);
    }
    // landmark markers
    const marks = [
      { x: -176, z: 182, c: '#ffc857' },
      { x: 140, z: -12, c: '#7fd4ff' },
      { x: -104, z: 24, c: '#ff9d5d' },
      { x: -26, z: 24, c: '#9dff8a' },
    ];
    for (const m of marks) {
      ctx.fillStyle = m.c;
      ctx.beginPath();
      ctx.arc(m.x * scale, m.z * scale, 5, 0, 6.28);
      ctx.fill();
      ctx.strokeStyle = 'rgba(255,255,255,0.5)';
      ctx.lineWidth = 1.5;
      ctx.stroke();
    }
    // vehicles (traffic)
    ctx.fillStyle = 'rgba(255,255,255,0.45)';
    for (const v of this.game.traffic?.vehicles || []) {
      ctx.fillRect(v.position.x * scale - 1.5, v.position.z * scale - 1.5, 3, 3);
    }
    ctx.restore();

    // player arrow
    ctx.save();
    ctx.translate(cx, cx);
    ctx.fillStyle = '#6ff5b0';
    ctx.shadowColor = 'rgba(0,255,170,0.9)';
    ctx.shadowBlur = 10;
    ctx.beginPath();
    ctx.moveTo(0, -9);
    ctx.lineTo(6.5, 7);
    ctx.lineTo(0, 3.4);
    ctx.lineTo(-6.5, 7);
    ctx.closePath();
    ctx.fill();
    ctx.restore();

    // compass N
    ctx.fillStyle = 'rgba(255,200,87,0.9)';
    ctx.font = '700 15px "Anton", sans-serif';
    ctx.textAlign = 'center';
    const nAng = -yaw - Math.PI / 2;
    ctx.fillText('N', cx + Math.cos(nAng) * (cx - 14), cx + Math.sin(nAng) * (cx - 14) + 5);

    // district label
    const d = districtAt(px, pz);
    const dn = $('districtName');
    if (dn && dn.textContent !== d.name) dn.textContent = d.name;
  }

  /* ------------------------------------------------------------- messages */
  setObjective(text) {
    if (text === this.objective) return;
    this.objective = text;
    const el = $('objectiveText');
    if (el) el.textContent = text;
    const box = $('objective');
    if (box) {
      box.style.transform = 'scale(1.04)';
      setTimeout(() => (box.style.transform = ''), 180);
    }
  }

  say(who, line, ms = 4200) {
    const box = $('subtitle');
    if (!box) return;
    $('subWho').textContent = who;
    $('subLine').textContent = line;
    box.classList.remove('hidden');
    clearTimeout(this._sayT);
    this._sayT = setTimeout(() => box.classList.add('hidden'), ms);
  }

  toast(text, ms = 1600) {
    const el = $('toast');
    if (!el) return;
    el.textContent = text;
    el.classList.add('show');
    clearTimeout(this._toastT);
    this._toastT = setTimeout(() => el.classList.remove('show'), ms);
  }

  setPrompt(text) {
    const p = $('prompt');
    if (!p) return;
    if (!text) {
      p.classList.add('hidden');
      return;
    }
    p.classList.remove('hidden');
    const t = $('promptText');
    if (t) t.textContent = text;
  }

  setVehicleMode(on) {
    $('vehicleBtns')?.classList.toggle('hidden', !on);
    $('crosshair')?.classList.toggle('hidden', on);
    const act = document.querySelector('[data-t="action"]');
    if (act) act.textContent = on ? 'انزل' : 'اركب';
  }

  setPaused(p) {
    this.pauseEl?.classList.toggle('hidden', !p);
  }

  updatePromptAction(label) {
    const act = document.querySelector('[data-t="action"]');
    if (act) act.textContent = label;
  }
}
