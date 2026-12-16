import * as THREE from 'three';
import type {
  BallVariant,
  CameraPreset,
  GoalMarkerStyle,
  HudSnapshot,
  MapId,
  MatchConfig,
  PerfMetrics,
  QualityTier,
  SaveProfile,
} from '../core/types.ts';
import { BALL_R, TIER_PRESETS } from '../core/constants.ts';
import { EventBus } from '../core/eventBus.ts';
import { FixedGameLoop } from '../core/loop.ts';
import { InputManager } from '../core/input.ts';
import { DynamicDprScaler, resolveQualityTier, runFrameBenchmark } from '../core/quality.ts';
import { t } from '../data/localization.ts';
import { MatchSim } from '../gameplay/matchSim.ts';
import { getMapDef } from '../maps/mapDefinitions.ts';
import { buildStreetScene, type StreetSceneHandle } from './streetRenderer.ts';
import { PlayerRig } from './playerRig.ts';
import { CameraRig } from './cameraRig.ts';
import { ParticlePool } from './particles.ts';
import { createBallTexture, createRadialGlowTexture } from './textureAtlas.ts';
import { SoundEngine } from '../audio/soundEngine.ts';
import { exportCanvasClip } from './replayExporter.ts';

export class GameEngine {
  readonly canvas: HTMLCanvasElement;
  readonly bus = new EventBus();
  readonly input = new InputManager();
  readonly sound: SoundEngine;

  private renderer: THREE.WebGLRenderer;
  private scene = new THREE.Scene();
  private cameraRig: CameraRig;
  private street: StreetSceneHandle | null = null;
  private activeMapId: MapId = 'cite';
  private tier: QualityTier;
  private dprScaler: DynamicDprScaler;
  private loop: FixedGameLoop;
  private sim: MatchSim | null = null;
  private playerRigs: PlayerRig[] = [];
  private ballMesh: THREE.Mesh;
  private ballShadow: THREE.Mesh;
  private ballTex: THREE.CanvasTexture;
  private ballVariant: BallVariant = 'leather';
  private particles: ParticlePool;
  private profile: SaveProfile;
  private clockTime = 0;
  private modeState: 'menu' | 'match' = 'menu';
  private hudCallback: (snap: HudSnapshot) => void;
  private perfCallback: (perf: PerfMetrics) => void;
  private endCallback: (sim: MatchSim) => void;
  private hudAccum = 0;
  private perfAccum = 0;
  private lastScore: [number, number] = [0, 0];
  private lastWholeSec = -1;
  private lastPhase = '';
  private lastBannerId = -1;
  private disposables: Array<{ dispose: () => void }> = [];

  constructor(
    canvas: HTMLCanvasElement,
    profile: SaveProfile,
    callbacks: {
      onHud: (snap: HudSnapshot) => void;
      onPerf: (perf: PerfMetrics) => void;
      onMatchEnd: (sim: MatchSim) => void;
      onContextLost?: () => void;
    }
  ) {
    this.canvas = canvas;
    this.profile = profile;
    this.hudCallback = callbacks.onHud;
    this.perfCallback = callbacks.onPerf;
    this.endCallback = callbacks.onMatchEnd;

    this.tier = resolveQualityTier(profile.settings.quality);
    const preset = TIER_PRESETS[this.tier];
    this.dprScaler = new DynamicDprScaler(this.tier);

    // WebGL2 Renderer configured for crisp sunset lighting & low mobile overhead
    this.renderer = new THREE.WebGLRenderer({
      canvas,
      antialias: this.tier !== 'low',
      powerPreference: 'high-performance',
      preserveDrawingBuffer: true, // Needed for PNG/WebM highlight capture fallback
    });
    this.renderer.setPixelRatio(this.dprScaler.getDpr());
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.renderer.toneMappingExposure = 1.08;
    this.renderer.outputColorSpace = THREE.SRGBColorSpace;
    this.renderer.shadowMap.enabled = preset.shadows;
    this.renderer.shadowMap.type = this.tier === 'high' ? THREE.PCFSoftShadowMap : THREE.PCFShadowMap;

    const cam = new THREE.PerspectiveCamera(45, 16 / 9, 0.25, 220);
    this.cameraRig = new CameraRig(cam);
    this.cameraRig.preset = profile.settings.camera;

    this.sound = new SoundEngine(profile.settings.audio);

    // Particle pool
    this.particles = new ParticlePool(preset.particleCount);
    this.scene.add(this.particles.mesh);

    // Soccer ball mesh + radial blob shadow
    this.ballVariant = profile.equippedBall;
    this.ballTex = createBallTexture(this.ballVariant);
    const bGeo = new THREE.SphereGeometry(BALL_R, this.tier === 'low' ? 12 : 20, this.tier === 'low' ? 10 : 16);
    const bMat = new THREE.MeshStandardMaterial({
      map: this.ballTex,
      roughness: this.ballVariant === 'gold' ? 0.35 : 0.62,
      metalness: this.ballVariant === 'gold' ? 0.55 : 0.08,
    });
    this.ballMesh = new THREE.Mesh(bGeo, bMat);
    this.ballMesh.castShadow = preset.shadows;
    this.ballMesh.position.set(0, BALL_R, 0);
    this.scene.add(this.ballMesh);

    const bsTex = createRadialGlowTexture('rgba(8,10,14,0.72)', 'rgba(8,10,14,0.0)');
    const bsGeo = new THREE.PlaneGeometry(0.46, 0.46);
    const bsMat = new THREE.MeshBasicMaterial({ map: bsTex, transparent: true, depthWrite: false });
    this.ballShadow = new THREE.Mesh(bsGeo, bsMat);
    this.ballShadow.rotation.x = -Math.PI * 0.5;
    this.ballShadow.position.y = 0.018;
    this.scene.add(this.ballShadow);
    this.disposables.push(bGeo, bMat, bsTex, bsGeo, bsMat);

    // Handle WebGL context loss gracefully
    canvas.addEventListener('webglcontextlost', (e) => {
      e.preventDefault();
      this.loop.setPaused(true);
      callbacks.onContextLost?.();
    });
    canvas.addEventListener('webglcontextrestored', () => {
      this.loop.setPaused(false);
    });

    this.input.attach();
    this.wireBusEvents();
    this.loadMap('cite');
    this.resize();
    window.addEventListener('resize', this.resize);

    this.loop = new FixedGameLoop(
      (dt) => this.fixedTick(dt),
      (alpha, frameDt) => this.renderFrame(alpha, frameDt)
    );
    this.loop.start();
  }

  private wireBusEvents(): void {
    this.bus.on('kick', (ev) => {
      this.sound.playKick(ev.power, ev.kind, ev.x, ev.scuffed);
      if (ev.power > 0.72) {
        this.cameraRig.addShake(0.28 * ev.power);
        this.particles.burstDust(ev.x, 0.08, ev.z, 5);
      }
      if (this.profile.settings.controls.haptics) {
        InputManager.vibrate(ev.power > 0.75 ? 24 : 12, true);
      }
    });
    this.bus.on('bounce', (ev) => {
      this.sound.playBounce(ev.surface, ev.speed, ev.x);
      if (ev.surface === 'puddle' && ev.speed > 1.8) {
        this.particles.burstSplash(ev.x, ev.z, 7);
      } else if (ev.surface === 'dirt' && ev.speed > 2.4) {
        this.particles.burstDust(ev.x, 0.06, ev.z, 4);
      }
    });
    this.bus.on('wallHit', (ev) => {
      this.sound.playWallOrCarHit(ev.kind, ev.speed, ev.x);
      if (ev.speed > 6.5) {
        this.particles.burstSparks(ev.x, ev.y, ev.z, ev.kind === 'car' ? 5 : 2);
      }
    });
    this.bus.on('postHit', (ev) => {
      this.sound.playPostHit(ev.x, ev.metal);
      this.cameraRig.addShake(0.22);
      this.particles.burstSparks(ev.x, ev.y, ev.z, 7);
    });
    this.bus.on('tackle', (ev) => {
      this.sound.playTackle(ev.slide, ev.x);
      if (ev.slide) this.particles.burstDust(ev.x, 0.06, ev.z, 8);
    });
    this.bus.on('save', (ev) => {
      this.sound.playSave();
      this.cameraRig.addShake(0.32);
      this.particles.burstDust(ev.x, ev.y * 0.5, ev.z, 6, 0xffffff);
    });
    this.bus.on('whistle', (ev) => {
      this.sound.playWhistle(ev.end);
    });
    this.bus.on('skillMove', (ev) => {
      this.particles.burstDust(ev.x, 0.08, ev.z, ev.nutmeg ? 10 : 4);
      if (ev.nutmeg && this.profile.settings.audio.subtitles) {
        this.sim?.setSubtitle(t('skill_banner'));
      }
    });
    this.bus.on('goal', (ev) => {
      this.sound.playGoalCheer();
      this.loop.triggerHitStop(0.065);
      this.cameraRig.addShake(0.55);
      this.particles.burstConfetti(ev.entry.team === 0 ? 13 : -13, 0.6, 0, this.tier === 'low' ? 20 : 38);
      const sub = ev.entry.viaWall ? t('via_wall') : ev.entry.ownGoal ? t('own_goal') : `${ev.entry.scorerName} #${ev.entry.scorerNumber} • ${ev.entry.speedKmh} km/h`;
      this.sim?.pushBanner(t('goal_banner'), 'goal', sub, 2.5);
      if (this.profile.settings.audio.subtitles) {
        this.sim?.setSubtitle(t('callout_gol'), 2.4);
      }
      this.sound.playCallout('Goooool!');
      InputManager.vibrate([40, 30, 70], this.profile.settings.controls.haptics);
    });
    this.bus.on('trafficStart', () => {
      this.sim?.pushBanner(t('traffic_banner'), 'traffic', t('traffic_sub'), 2.0);
    });
    this.bus.on('trafficHonk', (ev) => {
      this.sound.playHorn(ev.x);
      if (this.profile.settings.audio.subtitles) this.sim?.setSubtitle(t('callout_tomobile'), 1.8);
    });
    this.bus.on('trafficStopPlay', () => {
      this.sim?.pushBanner(t('traffic_banner'), 'traffic', t('traffic_sub'), 1.9);
      this.sound.playCallout('Tomobile! Stop!');
    });
    this.bus.on('foulArgue', () => {
      this.sim?.pushBanner(t('foul_banner'), 'foul', t('foul_sub'), 1.9);
      if (this.profile.settings.audio.subtitles) this.sim?.setSubtitle(t('callout_faute'), 1.8);
    });
    this.bus.on('ballFetch', () => {
      this.sim?.pushBanner(t('fetch_banner'), 'fetch', t('fetch_sub'), 1.5);
    });
    this.bus.on('callout', (ev) => {
      const txt = t(ev.key as Parameters<typeof t>[0]);
      if (this.profile.settings.audio.subtitles) {
        this.sim?.setSubtitle(txt, 2.1);
      }
    });
    this.bus.on('matchEnd', () => {
      if (this.sim) this.endCallback(this.sim);
    });
  }

  resize = (): void => {
    const w = Math.max(320, this.canvas.clientWidth || window.innerWidth);
    const h = Math.max(240, this.canvas.clientHeight || window.innerHeight);
    this.renderer.setSize(w, h, false);
    this.cameraRig.camera.aspect = w / h;
    this.cameraRig.camera.updateProjectionMatrix();
  };

  loadMap(mapId: MapId): void {
    if (this.street) {
      this.scene.remove(this.street.group);
      this.street.dispose();
      this.street = null;
    }
    this.activeMapId = mapId;
    const def = getMapDef(mapId);
    const preset = TIER_PRESETS[this.tier];
    this.scene.fog = preset.fogEnabled ? new THREE.FogExp2(def.fogColor, def.fogDensity) : null;
    this.scene.background = new THREE.Color(def.palette.skyHorizon);

    this.street = buildStreetScene(def, this.tier, this.profile.settings.chalkLines, this.profile.settings.goalStyle);
    this.scene.add(this.street.group);
  }

  updateBallVariant(variant: BallVariant): void {
    this.ballVariant = variant;
    const oldTex = this.ballTex;
    this.ballTex = createBallTexture(variant);
    const mat = this.ballMesh.material as THREE.MeshStandardMaterial;
    mat.map = this.ballTex;
    mat.roughness = variant === 'gold' ? 0.35 : 0.62;
    mat.metalness = variant === 'gold' ? 0.55 : 0.08;
    mat.needsUpdate = true;
    oldTex.dispose();
  }

  updateGoalStyle(style: GoalMarkerStyle): void {
    this.profile.settings.goalStyle = style;
    this.street?.setGoalStyle(style);
  }

  updateProfile(profile: SaveProfile): void {
    this.profile = profile;
    this.sound.updateSettings(profile.settings.audio);
    this.cameraRig.preset = profile.settings.camera;
    this.updateBallVariant(profile.equippedBall);
    const nextTier = resolveQualityTier(profile.settings.quality);
    if (nextTier !== this.tier) {
      this.setTier(nextTier);
    }
  }

  setTier(tier: QualityTier): void {
    this.tier = tier;
    const preset = TIER_PRESETS[tier];
    this.renderer.shadowMap.enabled = preset.shadows;
    const dpr = this.dprScaler.setTier(tier);
    this.renderer.setPixelRatio(dpr);
    this.loadMap(this.activeMapId);
    if (this.sim) this.rebuildPlayerRigs();
  }

  async runAutoBenchmark(): Promise<{ tier: QualityTier; avgMs: number; fps: number }> {
    const res = await runFrameBenchmark(() => {
      this.renderFrame(0.5, 0.016);
    }, 2400);
    this.profile.settings.quality = res.tier;
    this.setTier(res.tier);
    return res;
  }

  startMatch(config: MatchConfig): void {
    this.sound.unlock();
    this.input.resetAll();
    if (config.mapId !== this.activeMapId) {
      this.loadMap(config.mapId);
    }
    this.updateBallVariant(config.ballVariant);
    this.updateGoalStyle(config.goalStyle);
    this.sim = new MatchSim(config, this.bus, this.profile.equippedCelebration, this.profile.winStreak);

    // Apply player creator customization to slot 2 / human player on home team
    const human = this.sim.players[this.sim.humanIndex];
    if (human && config.mode !== 'penalty') {
      human.data.appearance.name = this.profile.customPlayer.name.toUpperCase();
      human.data.appearance.number = this.profile.customPlayer.number;
      human.data.appearance.skinColor = this.profile.customPlayer.skinColor;
      human.data.appearance.hairColor = this.profile.customPlayer.hairColor;
      human.data.appearance.hairStyle = this.profile.customPlayer.hairStyle;
      human.data.appearance.shoeStyle = this.profile.customPlayer.shoeStyle;
      human.data.appearance.shoeColor = this.profile.customPlayer.shoeColor;
      this.sim.teams[0].kit.shirt = this.profile.customPlayer.shirtColor;
      this.sim.teams[0].kit.accent = this.profile.customPlayer.accentColor;
      if (config.mode === 'career') {
        human.data.ratings = { ...this.profile.career.attributes };
      }
    }

    this.rebuildPlayerRigs();
    this.modeState = 'match';
    this.loop.setPaused(false);
    this.sound.setMatchPointIntensity(false);
    this.pushHudNow();
  }

  exitToMenu(): void {
    this.modeState = 'menu';
    this.sim = null;
    this.clearPlayerRigs();
    this.ballMesh.position.set(0, BALL_R, 0);
    this.ballShadow.position.set(0, 0.018, 0);
    this.street?.setTrafficVisible(false, 0, 0, 1, 0);
    this.loop.setPaused(false);
    if (this.activeMapId !== 'cite') this.loadMap('cite');
  }

  getSim(): MatchSim | null {
    return this.sim;
  }

  setPaused(p: boolean): void {
    this.loop.setPaused(p);
    this.pushHudNow();
  }

  isPaused(): boolean {
    return this.loop.isPaused();
  }

  toggleMute(): boolean {
    const next = !this.sound.isMuted();
    this.sound.setMuted(next);
    this.pushHudNow();
    return next;
  }

  cycleCamera(): CameraPreset {
    const p = this.cameraRig.cyclePreset();
    this.profile.settings.camera = p;
    return p;
  }

  skipReplay(): void {
    this.sim?.skipReplay();
  }

  triggerTrafficNow(): void {
    this.sim?.triggerTrafficEvent(true);
  }

  async saveHighlightClip(): Promise<'webm' | 'png' | 'unsupported'> {
    return exportCanvasClip(this.canvas, 2200);
  }

  private clearPlayerRigs(): void {
    for (const r of this.playerRigs) {
      this.scene.remove(r.root);
      r.dispose();
    }
    this.playerRigs = [];
  }

  private rebuildPlayerRigs(): void {
    this.clearPlayerRigs();
    if (!this.sim) return;
    const highPoly = TIER_PRESETS[this.tier].highPolyPlayer;
    const cb = this.profile.settings.accessibility.colorBlindMarkers;
    for (const p of this.sim.players) {
      const teamData = this.sim.teams[p.team];
      const kit = p.slot === 0 && !this.sim.config.rules.noKeeper ? teamData.gkKit : teamData.kit;
      const rig = new PlayerRig(p.data, kit, highPoly, cb);
      this.scene.add(rig.root);
      this.playerRigs.push(rig);
    }
  }

  private fixedTick(dt: number): void {
    if (this.modeState !== 'match' || !this.sim) return;
    const input = this.input.consumeFrame();

    if (input.pausePressed) {
      this.setPaused(!this.loop.isPaused());
      return;
    }
    if (input.cameraPressed) {
      this.cycleCamera();
    }

    this.sim.step(dt, input);

    // Elevate music intensity on match point!
    const matchPoint =
      (this.sim.config.goalLimit > 0 && Math.max(this.sim.score[0], this.sim.score[1]) >= this.sim.config.goalLimit - 1) ||
      (this.sim.config.durationSecs > 0 && this.sim.clockSecs > 0 && this.sim.clockSecs <= 25);
    this.sound.setMatchPointIntensity(matchPoint);
  }

  private renderFrame(alpha: number, frameDt: number): void {
    this.clockTime += frameDt;
    const mapDef = getMapDef(this.activeMapId);

    this.street?.update(this.clockTime, frameDt);

    if (this.modeState === 'menu' || !this.sim) {
      // Living dusk street showcase: moving Fiat 500 slowly cruises past every ~18s!
      const cruise = ((this.clockTime * 3.8) % 52) - 26;
      this.street?.setTrafficVisible(true, cruise, 0.8, 1, this.clockTime * 8.5);
      this.cameraRig.updateMenuOrbit(this.clockTime, mapDef);
    } else {
      const sim = this.sim;
      if (sim.phase === 'replay') {
        const rf = sim.getReplayFrame();
        if (rf) {
          this.ballMesh.position.set(rf.ball.x, rf.ball.y, rf.ball.z);
          this.ballMesh.rotation.set(rf.ball.rx, 0, rf.ball.rz);
          this.ballShadow.position.set(rf.ball.x, 0.018, rf.ball.z);
          this.street?.setTrafficVisible(rf.traffic.active, rf.traffic.x, rf.traffic.z, rf.traffic.dir, this.clockTime * 10);
          for (let i = 0; i < this.playerRigs.length; i++) {
            const rp = rf.players[i];
            if (!rp) continue;
            const ghost = {
              ...sim.players[i],
              prevX: rp.x,
              x: rp.x,
              prevY: rp.y,
              y: rp.y,
              prevZ: rp.z,
              z: rp.z,
              facingX: rp.fx,
              facingZ: rp.fz,
              state: rp.state,
              lean: rp.lean,
              animPhase: rp.phase,
              diveSide: rp.diveSide,
              diveHigh: rp.diveHigh,
            };
            this.playerRigs[i].syncFromSim(ghost, 1, rf.ball.x, rf.ball.z, false, this.clockTime);
          }
          this.cameraRig.updateGameplay(
            rf.ball.x, rf.ball.y, rf.ball.z,
            rf.ball.x, rf.ball.z,
            false, true, sim.replayPlayTime / 3.2,
            false, this.profile.settings.accessibility.reducedMotion,
            sim.map, frameDt
          );
        }
      } else {
        // Interpolated live rendering (Godot physics_interpolation style)
        const bx = sim.ball.prevX + (sim.ball.x - sim.ball.prevX) * alpha;
        const by = sim.ball.prevY + (sim.ball.y - sim.ball.prevY) * alpha;
        const bz = sim.ball.prevZ + (sim.ball.z - sim.ball.prevZ) * alpha;
        this.ballMesh.position.set(bx, by, bz);
        this.ballMesh.rotation.set(sim.ball.rollAngleX, 0, sim.ball.rollAngleZ);
        this.ballShadow.position.set(bx, 0.018, bz);
        const sScale = Math.max(0.45, 1.0 - (by - BALL_R) * 0.22);
        this.ballShadow.scale.set(sScale, sScale, 1);

        this.street?.setTrafficVisible(
          sim.traffic.active,
          sim.traffic.x,
          sim.traffic.z,
          sim.traffic.dir,
          sim.traffic.wheelAngle
        );

        for (let i = 0; i < this.playerRigs.length; i++) {
          const ps = sim.players[i];
          if (!ps) continue;
          this.playerRigs[i].syncFromSim(ps, alpha, bx, bz, ps.isHuman && sim.phase !== 'goal', this.clockTime);
        }

        const human = sim.players[sim.humanIndex];
        const sprinting = human ? Math.hypot(human.vx, human.vz) > 7.2 : false;
        this.cameraRig.updateGameplay(
          bx, by, bz,
          human?.x ?? bx,
          human?.z ?? bz,
          sim.phase === 'goal',
          false,
          0,
          sprinting,
          this.profile.settings.accessibility.reducedMotion,
          sim.map,
          frameDt
        );
      }

      // Throttled HUD pushes to prevent DOM layout thrashing
      this.hudAccum += frameDt;
      const wholeSec = Math.floor(sim.clockSecs);
      const bId = sim.lastBanner?.id ?? -1;
      const urgent =
        sim.score[0] !== this.lastScore[0] ||
        sim.score[1] !== this.lastScore[1] ||
        wholeSec !== this.lastWholeSec ||
        sim.phase !== this.lastPhase ||
        bId !== this.lastBannerId;
      if (urgent || this.hudAccum >= 0.08) {
        this.hudAccum = 0;
        this.pushHudNow();
      }
    }

    this.particles.update(frameDt, this.cameraRig.camera.quaternion);
    this.renderer.render(this.scene, this.cameraRig.camera);

    // Dynamic DPR resolution scaling monitor
    const newDpr = this.dprScaler.recordFrame(frameDt * 1000, frameDt);
    if (newDpr !== null) {
      this.renderer.setPixelRatio(newDpr);
    }

    // Live Perf Debug Metrics (~4 Hz)
    this.perfAccum += frameDt;
    if (this.perfAccum >= 0.25) {
      this.perfAccum = 0;
      const info = this.renderer.info;
      const speed = this.sim ? Math.round(Math.hypot(this.sim.ball.vx, this.sim.ball.vz) * 3.6) : 0;
      this.perfCallback({
        fps: this.loop.getFps(),
        frameMs: Math.round(this.loop.getFrameMs() * 10) / 10,
        simMs: Math.round(this.loop.getSimMs() * 100) / 100,
        drawCalls: info.render.calls,
        triangles: info.render.triangles,
        geometries: info.memory.geometries,
        textures: info.memory.textures,
        tier: this.tier,
        dpr: this.dprScaler.getDpr(),
        ballSpeedKmh: speed,
        poolActive: this.particles.activeCount,
      });
    }
  }

  private pushHudNow(): void {
    if (!this.sim) return;
    this.lastScore = [this.sim.score[0], this.sim.score[1]];
    this.lastWholeSec = Math.floor(this.sim.clockSecs);
    this.lastPhase = this.sim.phase;
    this.lastBannerId = this.sim.lastBanner?.id ?? -1;
    this.hudCallback(this.sim.getHudSnapshot(this.sound.isMuted(), this.loop.isPaused()));
  }

  dispose(): void {
    this.loop.stop();
    this.input.detach();
    window.removeEventListener('resize', this.resize);
    this.clearPlayerRigs();
    this.street?.dispose();
    this.particles.dispose();
    this.ballTex.dispose();
    this.disposables.forEach((d) => d.dispose());
    this.sound.dispose();
    this.renderer.dispose();
  }
}
