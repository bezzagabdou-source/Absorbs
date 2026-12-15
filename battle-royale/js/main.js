import * as THREE from 'three';
import {
  QUALITY_PRESETS, MATCH_STATE, TOTAL_PARTICIPANTS, PLAYER_MAX_HP, STANCE,
} from './core/Constants.js';
import { EventBus } from './core/EventBus.js';
import { WorldECS } from './core/ECS.js';
import { InputManager } from './core/Input.js';
import { GameLoop } from './core/GameLoop.js';
import { loadSettings, saveSettings } from './core/Storage.js';
import { t } from './data/I18n.js';
import { WEAPONS } from './data/WeaponsData.js';
import { terrainMath } from './world/TerrainMath.js';
import { ChunkManager } from './world/ChunkManager.js';
import { WaterSystem } from './world/WaterSystem.js';
import { BuildingKit } from './world/BuildingKit.js';
import { PropsSystem } from './world/PropsSystem.js';
import { MinimapRenderer } from './world/MinimapRenderer.js';
import { TextureGenerator } from './rendering/TextureGenerator.js';
import { MaterialLibrary } from './rendering/MaterialLibrary.js';
import { SkyAndWeather } from './rendering/SkyAndWeather.js';
import { LightingSystem } from './rendering/LightingSystem.js';
import { PostProcessing } from './rendering/PostProcessing.js';
import { VFXSystem } from './rendering/VFXSystem.js';
import { CharacterModel } from './rendering/CharacterModel.js';
import { buildWeaponMesh } from './rendering/WeaponModels.js';
import { PhysicsWorld } from './physics/PhysicsWorld.js';
import { BallisticsSystem } from './physics/BallisticsSystem.js';
import { WeaponSystem } from './weapons/WeaponSystem.js';
import { ThrowablesSystem } from './weapons/ThrowablesSystem.js';
import { LootSystem } from './loot/LootSystem.js';
import { InventorySystem } from './loot/InventorySystem.js';
import { NavSystem } from './ai/NavSystem.js';
import { PerceptionSystem } from './ai/PerceptionSystem.js';
import { BotManager } from './ai/BotManager.js';
import { AudioSystem } from './audio/AudioSystem.js';
import { PlayerController } from './rules/PlayerController.js';
import { GameRules } from './rules/GameRules.js';
import { HUD } from './ui/HUD.js';
import { MenuUI } from './ui/MenuUI.js';
import { InventoryUI } from './ui/InventoryUI.js';
import { CAMO_PALETTES } from './data/BotNames.js';

/**
 * BLACKZONE: WARFRONT — Main AAA Battle Royale Engine Bootstrapper.
 * Wires all ECS subsystems, WebGL2 renderer (with graceful fallback), ordered async
 * loading screen with real progress, animated menu flyover camera, and 60 Hz match loop.
 */
class GameEngine {
  constructor() {
    this.settings = loadSettings();
    this.quality = QUALITY_PRESETS[this.settings.quality] || QUALITY_PRESETS.high;
    this.events = new EventBus();
    this.ecs = new WorldECS();
    this.canvas = document.getElementById('game-canvas');
    this.paused = false;
    this.mapOpen = false;
    this.flashWhite = 0;
    this.damageCA = 0;
    this.lastYaw = 0;
    this.lastPitch = 0;
    this.heartbeatHits = [];
    this.heartbeatTimer = 0;
    this.gunfireBlips = [];

    this.menuUI = new MenuUI(this.settings, {
      onDeploy: () => this.deployMatch(),
      onResume: () => this.setPaused(false),
      onMainMenu: () => this.returnToMenu(),
      onSettingsChanged: (s, key) => this.applySettings(s, key),
      onRebind: (action, done) => this.input && this.input.startRebind(action, done),
      onBuy: (item) => this.handleBuy(item),
      onPingMap: (cx, cy) => this.handleMapPing(cx, cy),
    });

    this.hud = new HUD();
    this.invUI = new InventoryUI({
      onPickup: (item) => this.pickupGroundItem(item),
      onUseItem: (id) => { this.inventory.startHeal(this.player, id); this.invUI.toggle(false); },
      onAttach: (id) => {
        if (this.inventory.attachFromBackpack(id)) this.weaponSys.rebuildCurrentMesh();
      },
      onDropItem: (id) => {
        if (this.inventory.removeItem(id, 1) > 0) {
          this.loot.spawnGroundItem({ itemId: id, count: 1 }, this.player.x, this.player.y + 0.1, this.player.z);
        }
      },
    });
  }

  async boot() {
    const lang = this.settings.language || 'en';
    try {
      // 1) WebGL2 Renderer initialization with graceful fallback
      this.renderer = new THREE.WebGLRenderer({
        canvas: this.canvas,
        antialias: false, // Handled by SMAA/FXAA in EffectComposer
        powerPreference: 'high-performance',
      });
      this.renderer.setSize(window.innerWidth, window.innerHeight);
      this.renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, this.quality.pixelRatio));
      this.renderer.shadowMap.enabled = !!this.quality.shadowsEnabled;
      this.renderer.shadowMap.type = THREE.PCFSoftShadowMap;
      this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
      this.renderer.toneMappingExposure = 1.05;

      this.scene = new THREE.Scene();
      this.camera = new THREE.PerspectiveCamera(this.settings.fov, window.innerWidth / window.innerHeight, 0.1, 4500);
      this.scene.add(this.camera);

      // 2) Core Input & Audio
      this.menuUI.setLoading(0.08, t(lang, 'loadingAudio'));
      this.audio = new AudioSystem(this.settings);
      this.input = new InputManager(this.canvas, this.settings);
      this.input.onPointerLockChange = (locked) => {
        if (!locked && this.rules && this.rules.state !== MATCH_STATE.MENU && this.rules.state !== MATCH_STATE.VICTORY && this.rules.state !== MATCH_STATE.DEFEAT && !this.mapOpen && !this.invUI.open && !this.buyOpen()) {
          this.setPaused(true);
        }
      };
      this._bindTouchControls();

      // 3) Procedural PBR Textures (with real progress bar)
      this.menuUI.setLoading(0.14, t(lang, 'loadingTextures'));
      this.texGen = new TextureGenerator(this.quality.textureSize);
      await this.texGen.generateAll((p) => {
        this.menuUI.setLoading(0.14 + p * 0.34, t(lang, 'loadingTextures'));
      });
      this.mats = new MaterialLibrary(this.texGen);

      // 4) Sky, Clouds, Lighting, Water, Post-Processing
      this.sky = new SkyAndWeather(this.scene, this.renderer, this.quality);
      this.lighting = new LightingSystem(this.scene, this.quality);
      const lState = this.sky.apply(this.settings.timeOfDay, this.settings.weather);
      this.lighting.applyLightingState(lState);
      this.mats.updateEnvironment(lState);

      this.water = new WaterSystem(this.scene, this.texGen.get('water_normal').normalMap, this.quality);
      this.post = new PostProcessing(this.renderer, this.scene, this.camera, this.quality);
      this.post.motionBlurToggle = !!this.settings.motionBlur;

      // 5) Physics (Rapier3D WASM optional + fast SpatialHash capsule solver)
      this.menuUI.setLoading(0.52, t(lang, 'loadingTerrain'));
      this.physics = new PhysicsWorld();
      await this.physics.initRapier();

      // 6) Terrain Chunk Streaming (preload central city & surroundings synchronously)
      this.chunks = new ChunkManager(this.scene, this.mats.get('terrain'), this.quality);
      this.chunks.preloadAround(-140, 80, 3);

      // 7) Build all 14 unique POIs + Gulag Arena + Doors + Ladders + Buy Stations
      this.menuUI.setLoading(0.68, t(lang, 'loadingWorld'));
      await new Promise((r) => setTimeout(r, 0));
      this.buildings = new BuildingKit(this.scene, this.mats, this.physics);
      this.buildings.buildAllPOIs();

      // 8) Instanced trees, rocks, bushes, tall wind grass, bridges, rail line, vehicles, power lines
      this.menuUI.setLoading(0.8, t(lang, 'loadingProps'));
      await new Promise((r) => setTimeout(r, 0));
      this.props = new PropsSystem(this.scene, this.mats, this.physics, this.quality);
      this.props.buildAll();

      // 9) VFX, Ballistics, Loot, Weapons, Throwables, Inventory, Minimap
      this.vfx = new VFXSystem(this.scene, this.texGen.get('sprites'), this.lighting, this.quality);
      this.ballistics = new BallisticsSystem(this.physics, this.vfx, this.audio, this.events);
      this.throwables = new ThrowablesSystem(this.scene, this.physics, this.vfx, this.audio, this.events);
      this.loot = new LootSystem(this.scene, this.mats, this.audio);
      this.loot.spawnAllFromMarkers(this.buildings.lootSpawns);

      this.minimap = new MinimapRenderer(
        document.getElementById('minimap-canvas'),
        document.getElementById('full-map-canvas')
      );

      // 10) Navigation Web Worker + Perception + 99 AI Bots
      this.menuUI.setLoading(0.92, t(lang, 'loadingNav'));
      this.nav = new NavSystem(this.buildings.coverPoints, this.buildings.sniperSpots);
      this.perception = new PerceptionSystem(this.physics, this.vfx);
      this.bots = new BotManager(
        this.scene, this.physics, this.ballistics, this.throwables,
        this.loot, this.nav, this.perception, this.vfx, this.audio, this.events, this.quality
      );

      // 11) Player Entity + Inventory + Controller + WeaponSystem + GameRules
      this.player = {
        id: 1,
        name: 'OPERATOR',
        isPlayer: true,
        isBot: false,
        squadId: 0,
        alive: true,
        hp: PLAYER_MAX_HP,
        maxHp: PLAYER_MAX_HP,
        armor: 100,
        helmetReduction: 0,
        stance: 'stand',
        stanceHeight: STANCE.STAND.height,
        x: -140, y: 20, z: 80,
        vx: 0, vy: 0, vz: 0,
        yaw: 0, pitch: 0,
        grounded: true,
        stunTimer: 0,
      };
      this.playerEntityId = this.ecs.createEntity('player');
      this.ecs.addComponent(this.playerEntityId, 'transform', this.player);
      this.ecs.addComponent(this.playerEntityId, 'vitals', { hp: this.player.hp, armor: this.player.armor });

      this.inventory = new InventorySystem();
      this.playerModel = new CharacterModel(CAMO_PALETTES[0], false);
      this.playerModel.root.visible = false;
      this.scene.add(this.playerModel.root);

      this.controller = new PlayerController(this.camera, this.player, this.physics, this.buildings, this.water, this.audio, this.vfx);
      this.weaponSys = new WeaponSystem(this.camera, this.renderer, this.ballistics, this.vfx, this.audio, this.events, this.quality);
      this.rules = new GameRules(this.scene, this.camera, this.loot, this.audio, this.events);

      // Events wiring
      this.events.on('gunshot', (e) => {
        if (!e.actor.isPlayer) {
          this.gunfireBlips.push({ x: e.x, z: e.z, color: '#ef4444', size: 4, life: 1.5 });
        }
      });
      this.events.on('callout', (e) => this.hud.showCallout(e.name, e.text));

      window.addEventListener('resize', () => this._onResize());
      window.addEventListener('keydown', (e) => {
        if (e.code === this.settings.keybinds.debug) {
          e.preventDefault();
          this.hud.toggleDebug();
        }
        if (e.code === 'Escape' && this.rules.state !== MATCH_STATE.MENU) {
          if (this.mapOpen) { this.mapOpen = false; this.menuUI.toggleMap(false); this.input.requestLock(); }
          else if (this.invUI.open) { this.invUI.toggle(false); this.input.requestLock(); }
          else if (this.buyOpen()) { this.menuUI.toggleBuy(false); this.input.requestLock(); }
          else this.setPaused(!this.paused);
        }
      });

      this.menuUI.setLoading(1.0, t(lang, 'loadingReady'));
      await new Promise((r) => setTimeout(r, 240));
      this.menuUI.hideLoading();
      this.menuUI.showMainMenu(true);
      this.hud.setVisible(false);

      this.loop = new GameLoop(
        (dt, time) => this.simStep(dt, time),
        (alpha, dt, time) => this.renderFrame(alpha, dt, time)
      );
      this.loop.start();
    } catch (err) {
      console.error('Fatal boot error:', err);
      this.menuUI.setLoading(1.0, `WebGL Error: ${err?.message || 'Unable to initialize 3D engine'}`);
    }
  }

  _bindTouchControls() {
    const joyL = document.getElementById('touch-move');
    const joyR = document.getElementById('touch-look');
    const attachStick = (el, cb) => {
      if (!el) return;
      let startX = 0, startY = 0;
      el.addEventListener('touchstart', (e) => {
        const t = e.touches[0]; startX = t.clientX; startY = t.clientY;
      }, { passive: true });
      el.addEventListener('touchmove', (e) => {
        const t = e.touches[0];
        cb((t.clientX - startX) / 48, (t.clientY - startY) / 48);
      }, { passive: true });
      el.addEventListener('touchend', () => cb(0, 0), { passive: true });
    };
    attachStick(joyL, (x, y) => { this.input.touchMove.x = Math.max(-1, Math.min(1, x)); this.input.touchMove.y = Math.max(-1, Math.min(1, y)); });
    attachStick(joyR, (x, y) => { this.input.touchLook.x = x; this.input.touchLook.y = y; });
    const btn = (id, downCb, upCb) => {
      const el = document.getElementById(id);
      if (!el) return;
      el.addEventListener('touchstart', (e) => { e.preventDefault(); downCb(); });
      el.addEventListener('touchend', (e) => { e.preventDefault(); if (upCb) upCb(); });
    };
    btn('t-fire', () => { this.input.touchFire = true; }, () => { this.input.touchFire = false; });
    btn('t-ads', () => { this.input.touchADS = !this.input.touchADS; });
    btn('t-jump', () => { this.input.touchJump = true; });
    btn('t-crouch', () => { this.input.touchCrouch = true; }, () => { this.input.touchCrouch = false; });
    btn('t-reload', () => { this.input.touchReload = true; });
    btn('t-use', () => { this.input.touchInteract = true; }, () => { this.input.touchInteract = false; });
  }

  buyOpen() {
    const m = document.getElementById('buy-modal');
    return m && !m.classList.contains('hidden');
  }

  deployMatch() {
    this.audio.init();
    this.paused = false;
    this.mapOpen = false;
    this.invUI.toggle(false);
    this.menuUI.showMainMenu(false);
    this.menuUI.showPause(false);
    this.menuUI.toggleMap(false);
    this.menuUI.toggleBuy(false);
    document.getElementById('end-modal')?.classList.add('hidden');

    // Starter loadout (rifle + pistol + knife so action feels crisp right off landing)
    this.inventory = new InventorySystem();
    this.inventory.slots[0] = { weaponId: 'm4a1', mag: 30, rarity: 1, attachments: { optic: 'optic_reddot' }, fireMode: 'auto' };
    this.inventory.slots[1] = { weaponId: 'glock', mag: 17, rarity: 0, attachments: {}, fireMode: 'semi' };
    this.inventory.activeSlot = 0;
    this.inventory.addToBackpack('bandage', 3, 0);
    this.inventory.addToBackpack('medkit', 1, 2);
    this.weaponSys.equip(this.inventory.getActiveWeapon());
    this.playerModel.setWeaponMesh(buildWeaponMesh(WEAPONS.m4a1, { optic: 'optic_reddot' }, 1, false));

    const lState = this.sky.apply(this.settings.timeOfDay, this.settings.weather);
    this.lighting.applyLightingState(lState);
    this.mats.updateEnvironment(lState);

    this.rules.startMatch(this.player, {
      gulagEnabled: this.settings.gulagEnabled,
      contractsEnabled: this.settings.contractsEnabled,
    });
    this.bots.spawnBots(TOTAL_PARTICIPANTS - 1, {
      difficulty: this.settings.difficulty,
      squadMode: this.settings.mode === 'squad',
      playerSquadId: 0,
      flightPath: this.rules.flightPath,
    });

    this.hud.setVisible(true);
    this.hud.setTouchVisible(!!this.settings.touchMode);
    this.controller.isThirdPerson = this.settings.perspective === 'tp';
    this.input.lockedEnabled = true;
    this.input.requestLock();
  }

  returnToMenu() {
    this.paused = false;
    this.rules.state = MATCH_STATE.MENU;
    this.bots.clear();
    this.input.exitLock();
    this.input.lockedEnabled = false;
    this.hud.setVisible(false);
    this.hud.setTouchVisible(false);
    this.menuUI.showMainMenu(true);
  }

  setPaused(p) {
    this.paused = p;
    this.menuUI.showPause(p);
    if (p) this.input.exitLock();
    else this.input.requestLock();
  }

  applySettings(s, key) {
    saveSettings(s);
    this.input.setSettings(s);
    this.audio.setVolumes({ master: s.masterVolume, sfx: s.sfxVolume, amb: s.ambienceVolume });
    this.post.motionBlurToggle = !!s.motionBlur;
    this.controller.isThirdPerson = s.perspective === 'tp';
    this.hud.setTouchVisible(!!s.touchMode && this.rules.state !== MATCH_STATE.MENU);
    if (key === 'timeOfDay' || key === 'weather') {
      const lState = this.sky.apply(s.timeOfDay, s.weather);
      this.lighting.applyLightingState(lState);
      this.mats.updateEnvironment(lState);
    }
    if (key === 'quality') {
      this.quality = QUALITY_PRESETS[s.quality] || QUALITY_PRESETS.high;
      this.renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, this.quality.pixelRatio));
      this.chunks.setQuality(this.quality);
      this.post.build(this.quality);
    }
  }

  handleBuy(item) {
    if (this.inventory.cash < item.price) return false;
    this.inventory.cash -= item.price;
    if (item.itemId) {
      this.inventory.pickupLoot({ itemId: item.itemId, count: item.count || 1 }, false);
    } else if (item.special === 'ammo_full') {
      this.inventory.refillAllAmmo();
    } else if (item.special === 'uav') {
      this.rules.uavTimer = 25;
      this.hud.showCallout('COMMAND', 'UAV sweep online — hostiles revealed.');
    } else if (item.special === 'loadout') {
      this.loot.spawnSupplyDrop(this.player.x + 8, 120, this.player.z, this.player.y);
      this.hud.showCallout('COMMAND', 'Loadout crate inbound on your marker!');
    }
    this.audio.playUI('crate');
    return true;
  }

  handleMapPing(clientX, clientY) {
    const pos = this.minimap.screenToWorld(clientX, clientY);
    if (pos) {
      this.rules.ping = { x: pos.x, z: pos.z };
      this.audio.playUI('click');
    }
  }

  pickupGroundItem(item) {
    if (!item) return;
    const res = this.inventory.pickupLoot(item, true);
    if (res.ok) {
      this.loot.removeItem(item);
      if (res.dropped) {
        this.loot.spawnGroundItem({ itemId: `wpn_${res.dropped.weaponId}`, weaponId: res.dropped.weaponId, count: 1, rarity: res.dropped.rarity, attachments: res.dropped.attachments, mag: res.dropped.mag }, this.player.x, this.player.y + 0.1, this.player.z);
      }
      if (res.weaponChanged) {
        this.weaponSys.equip(this.inventory.getActiveWeapon());
      }
      this.audio.playUI('click');
    }
  }

  applyDamage(target, rawAmount, zone, hitInfo, attacker, weaponDef) {
    if (!target || !target.alive) return;
    let dmg = rawAmount;

    // Armor plates absorb 65% of torso/limb incoming damage first
    if (zone !== 'head' && target.armor > 0) {
      const absorbed = Math.min(target.armor, Math.ceil(dmg * 0.65));
      target.armor -= absorbed;
      dmg -= absorbed;
    }
    target.hp = Math.max(0, target.hp - dmg);

    if (target.isPlayer) {
      this.inventory.interruptChannel();
      this.damageCA = Math.min(1.0, this.damageCA + 0.72);
      this.controller.triggerShake(0.28);
      this.controller.triggerHitFlinch();
      this.hud.triggerDamageArc();
    } else if (target.model) {
      target.model.triggerHitReact();
    }

    if (attacker && attacker.isPlayer) {
      this.rules.matchStats.damage += rawAmount;
      this.rules.matchStats.shotsHit++;
      const isHead = zone === 'head';
      this.hud.triggerHitMarker(target.hp <= 0 ? 'kill' : isHead ? 'headshot' : 'hit');
      this.audio.playUI(target.hp <= 0 ? 'kill' : isHead ? 'headshot' : 'hit');
      this.hud.spawnDamageNumber(rawAmount, isHead, 46 + Math.random() * 8, 42 + Math.random() * 8, this.settings.damageNumbers);
    }

    if (target.hp <= 0) {
      target.alive = false;
      this.physics.unregisterActor(target);
      const kName = attacker ? attacker.name : 'ZONE GAS';
      const wName = weaponDef ? weaponDef.name : 'GAS';
      this.rules.addKillFeed(kName, target.name, wName, zone === 'head');

      if (target.isPlayer) {
        if (this.rules.gulagEnabled && !this.rules.gulagUsed && this.rules.state === MATCH_STATE.ACTIVE) {
          this.rules.sendPlayerToGulag(this.player, this.bots.bots);
          this.inventory.slots[0] = { weaponId: 'm4a1', mag: 30, rarity: 0, attachments: {}, fireMode: 'auto' };
          this.weaponSys.equip(this.inventory.slots[0]);
        } else {
          this.rules.matchStats.placement = this.bots.getAliveCount() + 1;
          this.rules.state = MATCH_STATE.DEFEAT;
          this.input.exitLock();
          this.menuUI.showEndScreen(false, this.rules.matchStats);
        }
      } else {
        // Drop cash & plates on bot elimination
        this.loot.spawnGroundItem({ itemId: 'cash_stack', count: 2, rarity: 1 }, target.x, target.y + 0.1, target.z);
        this.loot.spawnGroundItem({ itemId: 'armor_plate', count: 1, rarity: 1 }, target.x + 0.5, target.y + 0.1, target.z);
        if (attacker && attacker.isPlayer) {
          this.rules.matchStats.kills++;
          this.inventory.cash += 500;
          if (this.rules.contract && !this.rules.contract.done) {
            this.rules.contract.progress++;
            if (this.rules.contract.progress >= this.rules.contract.goal) {
              this.rules.contract.done = true;
              this.inventory.cash += this.rules.contract.reward;
              this.hud.showCallout('CONTRACT COMPLETE', `+$${this.rules.contract.reward} deposited!`);
            }
          }
        }
      }
    }
  }

  handleExplosion(x, y, z, radius, maxDamage, owner, weaponDef) {
    this.vfx.spawnExplosion(x, y, z, radius);
    this.audio.playExplosion({ x, y, z }, 1.0);
    this.events.emit('explosion', { x, y, z, range: 260 });

    const all = [this.player, ...this.bots.bots];
    for (const a of all) {
      if (!a.alive) continue;
      const d = Math.hypot(a.x - x, a.y + 1 - y, a.z - z);
      if (d < radius) {
        const dmg = Math.round(maxDamage * (1 - d / radius));
        this.applyDamage(a, dmg, 'torso', null, owner, weaponDef);
        if (a.isPlayer) this.controller.triggerShake(0.65 * (1 - d / radius));
      }
    }
  }

  simStep(dt, time) {
    // Decay post-FX pulses
    this.flashWhite = Math.max(0, this.flashWhite - dt * 0.45);
    this.damageCA = Math.max(0, this.damageCA - dt * 2.4);
    this.heartbeatTimer = Math.max(0, this.heartbeatTimer - dt);
    if (this.heartbeatTimer <= 0) this.heartbeatHits = [];

    if (this.rules.state === MATCH_STATE.MENU) {
      // Sweeping cinematic drone flyover over Downtown & mountains for live animated menu background
      const ang = time * 0.08;
      this.camera.position.set(-140 + Math.cos(ang) * 280, 96 + Math.sin(time * 0.25) * 14, 80 + Math.sin(ang) * 280);
      this.camera.lookAt(-140, 22, 80);
      this.buildings.update(dt, time);
      this.input.endTick();
      return;
    }

    if (this.paused) {
      this.input.endTick();
      return;
    }

    // Toggles (Map M, Inventory Tab, Buy Station F)
    if (this.input.wasPressed('map')) {
      this.mapOpen = this.menuUI.toggleMap();
      if (this.mapOpen) this.input.exitLock();
      else this.input.requestLock();
    }
    if (this.input.wasPressed('inventory')) {
      const open = this.invUI.toggle();
      if (open) this.input.exitLock();
      else this.input.requestLock();
    }

    const aliveBots = this.bots.getAliveCount();
    this.rules.update(dt, this.player, this.input, aliveBots, this.bots.bots);

    if (this.rules.state === MATCH_STATE.VICTORY) {
      this.input.exitLock();
      this.menuUI.showEndScreen(true, this.rules.matchStats);
    }

    const playingGround = this.rules.state === MATCH_STATE.ACTIVE || this.rules.state === MATCH_STATE.GULAG;
    const controlsFree = !this.mapOpen && !this.invUI.open && !this.buyOpen();
    let promptText = '';
    let weaponOut = { recoilPitchDelta: 0, recoilYawDelta: 0, ads: 0, spread: 0.01, useScopeOverlay: false };

    if (playingGround && this.player.alive) {
      // Weapon slots (1-3, mouse wheel)
      if (this.input.wasPressed('slot1')) { this.inventory.activeSlot = 0; this.weaponSys.equip(this.inventory.getActiveWeapon()); }
      if (this.input.wasPressed('slot2')) { this.inventory.activeSlot = 1; this.weaponSys.equip(this.inventory.getActiveWeapon()); }
      if (this.input.wasPressed('slot3')) { this.inventory.activeSlot = 2; this.weaponSys.equip(this.inventory.getActiveWeapon()); }
      const wh = this.input.consumeWheel();
      if (wh !== 0) {
        this.inventory.activeSlot = (this.inventory.activeSlot + (wh > 0 ? 1 : 2)) % 3;
        this.weaponSys.equip(this.inventory.getActiveWeapon());
      }
      if (this.input.wasPressed('fireMode')) this.weaponSys.cycleFireMode();
      if (this.input.wasPressed('reload')) this.weaponSys.startReload(this.inventory);
      if (this.input.wasPressed('inspect')) this.weaponSys.triggerInspect();
      if (this.input.wasPressed('armorPlate')) this.inventory.startArmorPlate(this.player);
      if (this.input.wasPressed('heal')) this.inventory.startHeal(this.player);

      // Melee knife strike (V)
      if (controlsFree && this.input.wasPressed('melee')) {
        const dir = new THREE.Vector3(); this.camera.getWorldDirection(dir);
        this.throwables.meleeStrike(this.player, this.camera.position.x, this.camera.position.y, this.camera.position.z, dir.x, dir.y, dir.z, (a, d, z, h, atk, w) => this.applyDamage(a, d, z, h, atk, w));
      }

      // Throw grenade (G)
      if (controlsFree && this.input.wasPressed('grenade')) {
        const tType = ['frag', 'smoke', 'flashbang', 'stun', 'molotov'].find((k) => (this.inventory.throwables[k] || 0) > 0);
        if (tType) {
          this.inventory.throwables[tType]--;
          const dir = new THREE.Vector3(); this.camera.getWorldDirection(dir);
          this.throwables.throwGrenade(this.player, tType, this.camera.position.x, this.camera.position.y, this.camera.position.z, dir.x, dir.y, dir.z, 22);
        }
      }

      // Tactical Heartbeat Sensor pulse (H)
      if (controlsFree && this.input.wasPressed('heartbeat')) {
        this.heartbeatHits = this.throwables.heartbeatScan(this.player, [this.player, ...this.bots.bots], 50);
        this.heartbeatTimer = 3.2;
        this.audio.playUI('click');
      }

      // Quick pickup / Doors / Crates / Buy station prompts
      const nearLoot = this.loot.getNearbyLoot(this.player.x, this.player.y, this.player.z, 3.1);
      // Auto-pickup ammo if enabled
      if (this.settings.autoPickupAmmo) {
        for (const it of nearLoot.items) {
          if (it.category === 'ammo' || it.category === 'cash') this.pickupGroundItem(it.ref);
        }
      }
      const nearDoor = this.buildings.getNearestDoor(this.player.x, this.player.y + 1, this.player.z, 3.0);
      const nearBuy = this.buildings.getNearestBuyStation(this.player.x, this.player.y, this.player.z, 3.8);

      if (nearBuy && this.rules.contractsEnabled) {
        promptText = t(this.settings.language, 'buyStation');
        if (this.input.wasPressed('buyStation')) {
          const open = this.menuUI.toggleBuy(undefined, this.inventory.cash);
          if (open) this.input.exitLock();
          else this.input.requestLock();
        }
      } else if (nearLoot.containers.length > 0) {
        promptText = `[E] ${t(this.settings.language, 'openCrate')}`;
        if (this.input.wasPressed('interact')) this.loot.openContainer(nearLoot.containers[0].ref);
      } else if (nearLoot.items.length > 0) {
        promptText = `[E] ${t(this.settings.language, 'pickup')}${nearLoot.items[0].name}`;
        if (this.input.wasPressed('interact')) this.pickupGroundItem(nearLoot.items[0].ref);
      } else if (nearDoor) {
        promptText = `[E] ${t(this.settings.language, nearDoor.open ? 'closeDoor' : 'openDoor')}`;
        if (this.input.wasPressed('interact')) this.buildings.toggleDoor(nearDoor);
      }

      // Active weapon update & recoil -> feed into player controller
      const firing = controlsFree && this.input.isMouseDown(0);
      const ads = controlsFree && this.input.isMouseDown(2);
      if (firing && this.weaponSys.fireTimer <= 0 && !this.weaponSys.isReloading) {
        this.rules.matchStats.shotsFired++;
      }
      weaponOut = this.weaponSys.update(dt, time, {
        player: this.player,
        inventory: this.inventory,
        firing, ads,
        movingSpeed: this.controller.speed,
        crouched: this.player.stance === 'crouch' || this.player.stance === 'prone',
        lookDX: this.player.yaw - this.lastYaw,
        lookDY: this.player.pitch - this.lastPitch,
        isThirdPerson: this.controller.isThirdPerson,
        baseFov: this.settings.fov,
        onHitActor: (a, d, z, h, atk, w) => this.applyDamage(a, d, z, h, atk, w),
        onExplosion: (x, y, z, r, d, o, w) => this.handleExplosion(x, y, z, r, d, o, w),
      });
      this.lastYaw = this.player.yaw;
      this.lastPitch = this.player.pitch;

      this.controller.update(dt, this.input, weaponOut.recoilPitchDelta, weaponOut.recoilYawDelta, controlsFree);
      this.player.helmetReduction = this.inventory.helmetReduction;
      this.inventory.updateChannel(dt, this.player);
      this.player.stunTimer = Math.max(0, this.player.stunTimer - dt);

      // Update player third-person body visibility & pose
      this.playerModel.root.visible = this.controller.isThirdPerson;
      if (this.controller.isThirdPerson) {
        this.playerModel.root.position.set(this.player.x, this.player.y, this.player.z);
        this.playerModel.root.rotation.y = this.player.yaw + Math.PI;
        this.playerModel.update(dt, {
          alive: true, speed: this.controller.speed, stance: this.player.stance,
          aiming: ads, reloading: this.weaponSys.isReloading, grounded: this.player.grounded,
          swimming: this.controller.swimming, climbing: this.controller.climbing, pitch: this.player.pitch,
        });
      }

      if (this.invUI.open) this.invUI.render(this.inventory, nearLoot.items);
    }

    // Safe-zone gas damage to player (gas mask absorbs first!)
    const distFromZone = Math.hypot(this.player.x - this.rules.zone.cx, this.player.z - this.rules.zone.cz);
    const inGas = this.rules.state === MATCH_STATE.ACTIVE && distFromZone > this.rules.zone.radius;
    if (inGas && this.player.alive) {
      if (this.inventory.gasMaskDurability > 0) {
        this.inventory.gasMaskDurability = Math.max(0, this.inventory.gasMaskDurability - dt);
      } else {
        this.applyDamage(this.player, this.rules.zone.dps * dt, 'torso', null, null, null);
      }
    }

    // Update AI bots, ballistics, throwables, physics, loot, VFX, doors
    const lightMult = this.sky.state.night > 0.6 ? 0.68 : 1.0;
    this.bots.update(dt, time, {
      player: this.player,
      zone: this.rules.zone,
      lightMult,
      onHitActor: (a, d, z, h, atk, w) => this.applyDamage(a, d, z, h, atk, w),
      onExplosion: (x, y, z, r, d, o, w) => this.handleExplosion(x, y, z, r, d, o, w),
      onZoneDamage: (b, d) => this.applyDamage(b, d, 'torso', null, null, null),
    });

    this.ballistics.update(dt, this.camera.position);
    this.throwables.update(
      dt,
      [this.player, ...this.bots.bots],
      (x, y, z, r, d, o, w) => this.handleExplosion(x, y, z, r, d, o, w),
      (flash, dur) => { this.flashWhite = Math.min(1.0, flash); this.player.stunTimer = Math.max(this.player.stunTimer, dur * 0.6); },
      (bot, dur) => { bot.stunTimer = Math.max(bot.stunTimer, dur); }
    );
    this.vfx.update(dt, [this.player, ...this.bots.bots], (act, d, own) => this.applyDamage(act, d, 'torso', null, own, WEAPONS.molotov));
    this.buildings.update(dt, time);
    this.loot.update(dt, time, this.vfx);
    this.physics.step(dt);

    // Decay gunfire blips
    for (let i = this.gunfireBlips.length - 1; i >= 0; i--) {
      this.gunfireBlips[i].life -= dt;
      if (this.gunfireBlips[i].life <= 0) this.gunfireBlips.splice(i, 1);
    }

    // Audio ambience & heartbeat
    this.audio.updateAmbience(dt, {
      pos: this.camera.position,
      rain: this.sky.state.rain,
      wind: this.sky.state.wind,
      hpRatio: this.player.hp / this.player.maxHp,
      planeActive: this.rules.state === MATCH_STATE.PLANE,
    });

    // Update Minimap & Full Map
    const mapState = {
      player: this.player,
      zone: this.rules.zone,
      flightPath: this.rules.flightPath,
      ping: this.rules.ping,
      buyStations: this.buildings.buyStations,
      supplyDrops: this.loot.supplyDrops,
      squadmates: this.bots.bots.filter((b) => b.alive && b.isSquadmate),
      blips: [
        ...this.gunfireBlips,
        ...(this.rules.uavTimer > 0 ? this.bots.bots.filter((b) => b.alive && !b.isSquadmate).slice(0, 40).map((b) => ({ x: b.x, z: b.z, color: '#fb7185', size: 3 })) : []),
      ],
    };
    this.minimap.renderMini(mapState);
    if (this.mapOpen) this.minimap.renderFull(mapState);

    // HUD refresh
    this.hud.update(dt, {
      lang: this.settings.language,
      rules: this.rules,
      player: this.player,
      inv: this.inventory,
      weaponSys: this.weaponSys,
      spread: weaponOut.spread,
      stamina: this.controller.stamina,
      promptText,
      useScope: weaponOut.useScopeOverlay,
      inGas,
      aliveTotal: (this.player.alive ? 1 : 0) + aliveBots,
      heartbeatHits: this.heartbeatHits,
      stats: {
        fps: this.loop.fps,
        frameMs: this.loop.frameMs,
        calls: this.renderer.info.render.calls,
        tris: this.renderer.info.render.triangles,
        chunks: this.chunks.getActiveChunkCount(),
        entities: this.ecs.getStats().entities,
        rapier: this.physics.rapierReady,
        projectiles: this.ballistics.projectiles.length,
        botsAlive: aliveBots,
      },
    });

    this._lastWeaponAds = weaponOut.ads;
    this.input.endTick();
  }

  renderFrame(alpha, dt, time) {
    this.chunks.update(this.camera);
    this.sky.update(dt, time, this.camera.position);
    this.water.update(time, this.sky.state);
    this.mats.updateTime(time);
    this.lighting.update(dt, this.camera.position);

    // Optional real render-to-texture 8x sniper scope optic pass
    if (this.rules.state === MATCH_STATE.ACTIVE || this.rules.state === MATCH_STATE.GULAG) {
      this.weaponSys.renderScopeLens(this.scene);
    }

    // Project sun direction to screen coordinates for atmospheric god-ray glow
    const sunWorld = this.camera.position.clone().addScaledVector(this.sky.state.sunDir, 1000);
    const sunProj = sunWorld.project(this.camera);
    const facingSun = sunProj.z < 1 && sunProj.z > -1;
    const godRays = facingSun && this.sky.state.night < 0.5 ? Math.max(0, 1 - Math.hypot(sunProj.x, sunProj.y) * 0.65) : 0;

    this.post.render(time, {
      damageCA: this.damageCA,
      lowHp: Math.max(0, 1 - this.player.hp / 38),
      gasTint: Math.hypot(this.player.x - this.rules.zone.cx, this.player.z - this.rules.zone.cz) > this.rules.zone.radius && this.rules.state === MATCH_STATE.ACTIVE ? 1 : 0,
      flashWhite: this.flashWhite,
      ads: this._lastWeaponAds || 0,
      motionBlur: this.controller.speed > 7 ? 0.55 : 0.0,
      blurDir: new THREE.Vector2(Math.min(1, Math.abs(this.player.vx) * 0.05), 0),
      godRays,
      sunScreen: new THREE.Vector2(sunProj.x * 0.5 + 0.5, sunProj.y * 0.5 + 0.5),
    });
  }

  _onResize() {
    const w = window.innerWidth;
    const h = window.innerHeight;
    this.camera.aspect = w / h;
    this.camera.updateProjectionMatrix();
    this.renderer.setSize(w, h);
    this.post.resize(w, h);
  }
}

window.addEventListener('DOMContentLoaded', () => {
  const engine = new GameEngine();
  window.__BLACKZONE__ = engine;
  engine.boot();
});
