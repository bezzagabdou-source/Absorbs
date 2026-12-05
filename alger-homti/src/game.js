/**
 * ALGER HOMTI — the game orchestrator.
 *
 * Boots the renderer, streams the city in, wires the hero, vehicles, traffic,
 * crowd, audio, missions and HUD together, and owns the deterministic fixed-step
 * loop. Save/load + adaptive quality live here too.
 */

import * as THREE from 'three';
import { Engine } from './core/engine.js';
import { loadSettings, saveSettings, resolvePreset, STUDIO } from './core/settings.js';
import { clamp, damp, lerp, smoothstep } from './core/math.js';
import { heightAt, districtAt, SPAWN, insideRoad } from './world/terrain.js';
import { buildGround, paintRoads } from './world/terrain.js';
import { buildCity } from './world/city.js';
import { buildMaqam } from './world/maqam.js';
import { buildTraffic } from './world/traffic.js';
import { setAnisotropy } from './world/textures.js';
import { Player } from './entities/player.js';
import { Vehicle } from './entities/vehicle.js';
import { HUD } from './ui/hud.js';
import { Input } from './core/input.js';
import { audio } from './audio/audio.js';
import { WorldParticles } from './entities/smoke.js';
import { buildTMAX, buildPedestrian } from './entities/models.js';
import { Crowd } from './world/crowd.js';
import { Missions } from './world/missions.js';

const SAVE_KEY = 'alger-homti:save:v1';

export class Game {
  constructor() {
    this.canvas = document.getElementById('gl');
    this.settings = loadSettings();
    // ?q=low|medium|high|ultra overrides the saved tier (CI + low-end previews)
    const qOverride = new URLSearchParams(location.search).get('q');
    if (qOverride && ['low', 'medium', 'high', 'ultra'].includes(qOverride)) {
      this.settings.quality = qOverride;
      this.settings.shadows = qOverride === 'low' ? 0 : this.settings.shadows;
      if (qOverride === 'low') this.settings.bloom = 0;
    }
    this.preset = resolvePreset(this.settings);
    this.state = 'boot';
    this.paused = false;
    this.timeOfDay = 0.62;
    this.lastSave = null;
    this.loopStarted = false;
    this.fps = 60;
    this.district = null;
  }

  /* =================================================================== boot */
  async boot() {
    const hud = (this.hud = new HUD(this));
    const steps = [
      [0.04, 'قراءة الإعدادات…'],
      [0.1, 'تشغيل محرك WebGL2…'],
      [0.2, 'رسم الأرصفة والطرقات…'],
      [0.34, 'بناء أحياء باب الوادي…'],
      [0.5, 'نحت القصبة والدرج…'],
      [0.62, 'تشييد مقام الشهيد…'],
      [0.7, 'إشعال الشعلة…'],
      [0.78, 'توليد الحشود والمركبات…'],
      [0.86, 'خلط أصوات المدينة…'],
      [0.94, 'تحضير البطل…'],
      [1.0, 'جاهز'],
    ];
    const step = async (i) => {
      console.log(`[boot] ${steps[i][0]} ${steps[i][1]}`);
      hud.setBoot(steps[i][0], steps[i][1]);
      await new Promise((r) => setTimeout(r, 16));
    };

    await step(0);
    this.engine = new Engine(this.canvas, this.preset);
    this.engine.setTimeOfDay(this.timeOfDay);
    this.engine.onAutoQuality = (dir, scale) => this.hud?.toast(dir === 'down' ? `ضبط الأداء تلقائياً (${Math.round(scale * 100)}%)` : 'استعادة الجودة الكاملة');
    setAnisotropy(this.preset.anisotropy);

    await step(1);
    this.scene = this.engine.scene;
    this.camera = this.engine.camera;

    // each subsystem builds inside a guard so a single failure reports fully
    // instead of hiding every later error behind the first throw
    this.bootErrors = [];
    const safe = (label, fn) => {
      try {
        return fn();
      } catch (e) {
        console.error(`[ALGER HOMTI] ${label} failed`, e);
        const stack = (e && e.stack ? e.stack.split('\n').slice(0, 4).join(' | ') : '');
        this.bootErrors.push(`${label}: ${e && e.message ? e.message : e} ${stack}`);
        return null;
      }
    };

    await step(2);
    const ground = safe('ground', () => buildGround(this.scene, this.preset));
    this.groundRefs = ground;
    safe('roads', () => paintRoads(this.scene));

    await step(3);
    this.world = safe('city', () => buildCity(this.scene, this.preset)) || {
      colliders: [],
      interactables: [],
      crowdSpots: [],
      cafeSpot: { x: -104, z: 24 },
      marketSpot: { x: -26, z: 24 },
      mosqueSpot: { x: 140, z: -12 },
    };

    await step(4);
    // (already inside buildCity; kept as a distinct progress beat)

    await step(5);
    this.maqam = safe('maqam', () => buildMaqam(this.scene, this.preset)) || {
      group: null,
      update: () => {},
      centre: { x: -176, z: 182 },
      viewTarget: new THREE.Vector3(-176, 40, 182),
      interactables: [],
      colliders: [],
    };
    if (this.maqam.colliders?.length) this.world.colliders.push(...this.maqam.colliders);

    await step(6);
    this.particles = safe('particles', () => new WorldParticles(this.scene, this.preset)) || {
      update: () => {},
      puffDust: () => {},
      puffTyre: () => {},
    };

    await step(7);
    this.traffic = safe('traffic', () => buildTraffic(this.scene, this.world, this.preset)) || { vehicles: [], update: () => {} };
    this.crowd = safe('crowd', () => new Crowd(this.scene, this.world, this.preset)) || { people: [], update: () => {} };

    await step(8);
    this.input = new Input(this.canvas);
    this._wireInput();

    await step(9);
    this.player = new Player(this.scene, this.world, { particleCount: Math.round(60 * (this.preset.particles || 0.6)) });
    const initialSave = this.loadSave();
    if (initialSave?.player) this.player.restore(initialSave.player);

    // park a scout bike and a taxi near the spawn so the player can ride
    this.vehicles = [];
    this._spawnVehicles();

    await step(10);
    this.missions = new Missions(this);
    this.missions.init();

    if (this.bootErrors.length) {
      throw new Error('world build failed:\n  ' + this.bootErrors.join('\n  '));
    }

    hud.hideBoot();
    hud.showMenu();
    hud.syncSettingsUI();
    this.state = 'menu';

    // menu camera: slow orbit of the memorial
    this.menuCam = { t: 0 };

    this._startLoop();
    return true;
  }

  _spawnVehicles() {
    const spawns = [
      { type: 'tmax', x: SPAWN.x + 3.2, z: SPAWN.z - 1.5, heading: SPAWN.heading, color: 0x1b2a4a },
      { type: 'tmax', x: -104, z: 40, heading: 1.2, color: 0x8a1f2b },
      { type: 'taxi', x: -64, z: 60, heading: 0, color: 0xf2c400 },
      { type: 'sedan', x: 20, z: -30, heading: Math.PI / 2, color: 0x22364f },
      { type: 'van', x: -180, z: 130, heading: 0.4 },
      { type: 'tmax', x: 150, z: 40, heading: -1.4, color: 0x2b6b4a },
      { type: 'tmax', x: -200, z: 190, heading: 0.9, color: 0x151519 },
    ];
    for (const s of spawns) {
      const v = new Vehicle(this.scene, this.world, s);
      v.onImpact = (pos, speed) => {
        this.particles.puffTyre(pos.x, pos.y + 0.4, pos.z, 6);
        this.engine.shake = Math.min(0.5, speed / 30);
      };
      this.vehicles.push(v);
    }
    this.nearestVehicle = null;
  }

  _wireInput() {
    const input = this.input;
    input.onAction = () => this.doAction();
    input.onJump = () => this.doJump();
    input.onPause = () => (this.paused ? this.resume() : this.pause());
    input.onToggleSmoke = () => this.doSmoke();
    input.onWeapon = (w) => this.doWeapon(w);
  }

  /* ================================================================== loop */
  _startLoop() {
    if (this.loopStarted) return;
    this.loopStarted = true;
    this._last = performance.now();
    const frame = (now) => {
      requestAnimationFrame(frame);
      let dt = (now - this._last) / 1000;
      this._last = now;
      if (dt > 0.1) dt = 0.1;
      this._tick(dt);
    };
    requestAnimationFrame(frame);
  }

  _tick(dt) {
    this.engine.governor(dt);
    this.fps = this.engine.fps;

    if (this.state === 'menu') {
      this._menuTick(dt);
    } else if (this.state === 'playing') {
      if (!this.paused) this._playTick(dt);
      else this._pausedTick(dt);
    } else {
      // boot
      this.engine.render(dt);
      return;
    }
    this.engine.render(dt);
  }

  /* -------------------------------------------------------------- menu cam */
  _menuTick(dt) {
    const t = (this.menuCam.t += dt * 0.055);
    this.engine.setTimeOfDay(this.timeOfDay);
    this.maqam.update(this.engine.time, dt);
    this.particles.update(dt, this.engine.time);
    this.traffic.update(dt * 0.6);
    this.crowd.update(dt * 0.5, null);
    // cinematic orbit around the memorial, ending on the bay
    const centre = this.maqam.viewTarget;
    const a = t * Math.PI * 2;
    const rad = 96 + Math.sin(t * 3) * 8;
    const cam = this.camera;
    cam.position.set(centre.x + Math.cos(a) * rad, centre.y + 22 + Math.sin(t * 2.1) * 6, centre.z + Math.sin(a) * rad);
    cam.lookAt(centre.x, centre.y - 12, centre.z);
    cam.fov = 56;
    cam.updateProjectionMatrix();
    this.engine.sky.position.copy(cam.position);
    this.engine.horizon.position.set(cam.position.x, -20, cam.position.z);
    this.engine.updateShadowFocus({ x: centre.x, z: centre.z }, 140);
  }

  /* -------------------------------------------------------------- gameplay */
  _playTick(dt) {
    const input = this.input.update(!!this.player.vehicle, this.settings.sens);
    if (input.jump && !this.player.vehicle) {
      input.jump = false;
      this.input.state.jump = false;
    }
    const look = this.input.consumeLook();
    const sens = 0.0022 * this.settings.sens;

    // camera orbit from pointer / touch look
    this.player.cameraYaw -= look.dx * sens;
    this.player.cameraPitch = clamp(this.player.cameraPitch + look.dy * sens, -0.35, 0.95);

    // driving input is analogue from the stick
    if (this.player.vehicle) {
      const v = this.player.vehicle;
      v.update(dt, {
        throttle: clamp(input.moveY, -1, 1),
        brake: input.brake ? 0.85 : 0,
        steer: clamp(input.moveX, -1, 1),
        horn: input.horn,
      });
      if (Math.abs(v.speed) < 1 && (input.moveY > 0.9 || input.moveY < -0.9)) {
        // pushing the stick when stopped = dismount prompt stays visible
      }
      this.player.update(dt, { moveX: 0, moveY: 0 }, this.player.cameraYaw);
      // engine audio follows the vehicle
      if (v.scrapeCooldown > 0.4) this.particles.puffTyre(v.position.x, v.position.y + 0.3, v.position.z, 2);
      if (this.missions) this.missions.update(dt);
    } else {
      this.player.update(dt, input, this.player.cameraYaw);
      if (this.missions) this.missions.update(dt);
    }

    this.player.applyCamera(this.camera, dt);

    // world systems
    this.maqam.update(this.engine.time, dt);
    this.traffic.update(dt);
    this.crowd.update(dt, this.player.position);
    this.particles.update(dt, this.engine.time);
    this.engine.updateShadowFocus(this.player.position, this.preset.shadowMap >= 2048 ? 120 : 90);

    // sky follows the camera so the dome never clips
    this.engine.sky.position.copy(this.camera.position);
    this.engine.horizon.position.set(this.camera.position.x, -20, this.camera.position.z);

    // ambience switching per district
    const d = districtAt(this.player.position.x, this.player.position.z);
    if (d !== this.district) {
      this.district = d;
      audio.setAmbience(d.ambience);
      this.hud?.toast(d.name, 1400);
    }

    // proximity prompts
    this._updateInteractions();

    // HUD
    this.hud.update(dt, {
      player: this.player,
      vehicle: this.player.vehicle,
      fps: this.fps,
      timeOfDay: this.timeOfDay,
    });

    // autosave every 25 s
    this._autosaveT = (this._autosaveT || 0) + dt;
    if (this._autosaveT > 25) {
      this._autosaveT = 0;
      this.saveGame(false);
    }

    if (this.engine.shake > 0) {
      this.engine.shake = damp(this.engine.shake, 0, 6, dt);
      this.camera.position.x += (Math.random() - 0.5) * this.engine.shake;
      this.camera.position.y += (Math.random() - 0.5) * this.engine.shake;
    }
  }

  _pausedTick(dt) {
    this.engine.updateShadowFocus(this.player.position, 100);
    this.maqam.update(this.engine.time, dt * 0.2);
  }

  _updateInteractions() {
    const p = this.player;
    let best = null;
    let bestD = Infinity;
    if (p.vehicle) {
      this.hud.setPrompt('اضغط للإنزال من المركبة');
      this.hud.updatePromptAction('انزل');
      this.hud.setVehicleMode(true);
      return;
    }
    // nearby vehicles
    for (const v of this.vehicles) {
      const d = Math.hypot(v.position.x - p.position.x, v.position.z - p.position.z);
      if (d < 3.4 && d < bestD) {
        bestD = d;
        best = { kind: 'vehicle', v, label: v.type === 'tmax' ? 'اركب الدراجة' : 'اركب السيارة' };
      }
    }
    // interactables
    for (const it of this.world.interactables) {
      const d = Math.hypot(it.x - p.position.x, it.z - p.position.z);
      if (d < it.radius && d < bestD) {
        bestD = d;
        best = { kind: 'interact', it, label: it.prompt };
      }
    }
    for (const it of this.maqam.interactables) {
      const d = Math.hypot(it.x - p.position.x, it.z - p.position.z);
      if (d < it.radius && d < bestD) {
        bestD = d;
        best = { kind: 'interact', it, label: it.prompt };
      }
    }
    this.nearby = best;
    this.hud.setPrompt(best ? best.label : null);
    this.hud.setVehicleMode(false);
  }

  /* =============================================================== actions */
  doAction() {
    if (this.state !== 'playing' || this.paused) return;
    const p = this.player;
    if (p.vehicle) {
      p.dismount();
      this.hud.setVehicleMode(false);
      this.hud.toast('نزلت من المركبة');
      return;
    }
    const near = this.nearby;
    if (!near) {
      this.hud.toast('لا يوجد شيء قريب');
      return;
    }
    if (near.kind === 'vehicle') {
      p.mount(near.v);
      this.hud.setVehicleMode(true);
      this.hud.toast(near.v.type === 'tmax' ? 'TMAX · دراجة جاهزة' : 'محرك جاهز');
      this.cameraYawReset();
    } else if (near.kind === 'interact') {
      this.missions.touchInteractable(near.it);
    }
  }

  cameraYawReset() {
    this.player.cameraYaw = this.player.heading + Math.PI;
  }

  doJump() {
    if (this.state !== 'playing' || this.paused) return;
    if (this.player.vehicle) return;
    this.player.queuedJump = true;
    this.input.state.jump = true;
    setTimeout(() => (this.input.state.jump = false), 90);
  }

  doSmoke() {
    if (this.state !== 'playing' || this.paused) return;
    if (this.player.vehicle) {
      audio.horn(0.35, 2800);
      return;
    }
    const on = this.player.toggleCigarette();
    this.hud.toast(on ? '🔥 ولّعت السيجارة' : 'أطفأت السيجارة');
    if (on) {
      this.hud.say('حمّو', 'الدنيا ماشية… وريحة الدخان في باب الوادي.', 3600);
      if (this.settings.voice) audio.speak('دخان الحياة', { mood: 'calm' });
    }
  }

  doWeapon(w) {
    if (this.state !== 'playing' || this.paused) return;
    const cur = this.player.setWeapon(w);
    this.hud.toast(cur === 'knife' ? '🗡️ سكين كرونداري' : cur === 'pistol' ? '🔫 مسدس' : 'أيدٍ فارغة');
    this.hud.setVehicleMode(!!this.player.vehicle);
  }

  /* ============================================================== lifecycle */
  async startGame(continueSave) {
    if (this.starting) return;
    this.starting = true;
    await audio.init();
    audio.setVolumes({ master: this.settings.master, music: this.settings.music, sfx: this.settings.sfx });
    audio.setVoice(this.settings.voice);
    audio.setMusic(this.settings.musicOn);
    audio.startMusic();
    audio.startAmbience('city');

    if (continueSave) {
      const save = this.loadSave();
      if (save?.player) this.player.restore(save.player);
    } else {
      this.player.teleport(SPAWN.x, SPAWN.z, SPAWN.heading);
      this.player.health = 1;
      this.player.stamina = 1;
    }
    this.player.cameraYaw = this.player.heading + Math.PI;
    this.player.cameraPitch = 0.16;
    this.missions.reset();
    this.state = 'playing';
    this.paused = false;
    this.hud.showHUD();
    this.hud.syncSettingsUI();
    this.hud.setVehicleMode(false);
    this.hud.say('حمّو', 'باب الوادي… نهار جديد. وين راك رايح؟', 4600);
    if (this.settings.voice) setTimeout(() => audio.speak('باب الوادي نهار جديد وين راك رايح', { mood: 'happy' }), 700);
    audio.startAmbience(districtAt(this.player.position.x, this.player.position.z).ambience);
    this.starting = false;
  }

  pause() {
    if (this.state !== 'playing') return;
    this.paused = true;
    this.hud.setPaused(true);
    audio.suspend();
  }

  resume() {
    this.paused = false;
    this.hud.setPaused(false);
    this.hud.closeSettings(false);
    audio.resume();
  }

  quitToMenu() {
    this.saveGame(false);
    this.state = 'menu';
    this.paused = false;
    this.hud.setPaused(false);
    this.hud.showMenu();
    audio.stopEngine();
    this.player.vehicle = null;
    this.player.model.parent || this.scene.add(this.player.model);
  }

  /* ============================================================== settings */
  setQuality(q) {
    this.settings.quality = q;
    this.applySettings();
  }

  setLang(l) {
    this.settings.lang = l;
    saveSettings(this.settings);
  }

  resetSettings() {
    import('./core/settings.js').then(({ DEFAULT_SETTINGS }) => {
      Object.assign(this.settings, DEFAULT_SETTINGS);
      this.hud.syncSettingsUI();
      this.applySettings();
    });
  }

  applySettings() {
    saveSettings(this.settings);
    const preset = resolvePreset(this.settings);
    this.preset = preset;
    this.engine.applyPreset(preset);
    this.hud.syncSettingsUI();
    audio.setVolumes({ master: this.settings.master, music: this.settings.music, sfx: this.settings.sfx });
    audio.setMusic(this.settings.musicOn);
  }

  applyAudio() {
    saveSettings(this.settings);
    audio.setVolumes({ master: this.settings.master, music: this.settings.music, sfx: this.settings.sfx });
    audio.setMusic(this.settings.musicOn);
    audio.setVoice(this.settings.voice);
  }

  saveSettings() {
    saveSettings(this.settings);
  }

  /* ================================================================== save */
  saveGame(notify) {
    try {
      const data = {
        player: this.player.serialize(),
        money: this.player.money,
        mission: this.missions?.serialize?.(),
        time: this.timeOfDay,
        at: Date.now(),
      };
      localStorage.setItem(SAVE_KEY, JSON.stringify(data));
      this.lastSave = data;
      if (notify) this.hud.toast('💾 تم حفظ اللعبة');
    } catch (e) {
      if (notify) this.hud.toast('تعذر الحفظ');
    }
  }

  loadSave() {
    try {
      const raw = localStorage.getItem(SAVE_KEY);
      if (!raw) return null;
      return JSON.parse(raw);
    } catch {
      return null;
    }
  }
}
