import * as THREE from 'three';
import { AssetLibrary } from './AssetLoader.js';
import { AudioManager } from './AudioManager.js';
import { CameraDirector } from './CameraDirector.js';
import { CelebrationSystem } from './Celebrations.js';
import { DebugRenderer } from './DebugRenderer.js';
import { CAMERA, CELEBRATIONS, DEFAULT_SETTINGS, FIELD, PHYSICS, QUALITY, RENDER, TEAMS } from './config.js';
import { InputController } from './Input.js';
import { Match } from './Match.js';
import { loadProfile, recordFulltime } from './Profile.js';
import { PlayerView } from './PlayerView.js';
import { RenderInterpolator } from './RenderInterpolator.js';
import { ReplaySystem } from './Replay.js';
import { Street } from './Street.js';
import { UI } from './UI.js';
import { clamp, damp, loadSettings, saveSettings, shouldRegisterServiceWorker } from './utils.js';

export class HomtiGame {
  constructor(root) {
    this.root = root;
    this.settings = loadSettings(DEFAULT_SETTINGS);
    this.profile = loadProfile();
    this.ready = false;
    this.paused = false;
    this.accumulator = 0;
    this.slowMoRemaining = 0;
    this.hudTimer = 0;
    this.fps = 60;
    this.frame = 0;
    this.lastFrameDt = 0;
    this.renderAlpha = 1;
    this.droppedSteps = false;
    this.lastTouchSound = 0;
    // Fixed seed and deterministic attributes make identical inputs replayable.
    this.match = new Match({ seed: 0x48D17, formation: this.settings.formation });
    this.renderInterpolator = new RenderInterpolator(this.match);
    this.celebration = new CelebrationSystem();
    this.replay = new ReplaySystem();
    this.experimentalJumpPreview = null;
    this.lastReplayAt = -99;
    this._skipReplay = () => { this.replay.skip = true; };
    this.views = [];
    this.ui = new UI({ settings: this.settings, profile: this.profile, actions: (action, data) => this.handleAction(action, data) });
    this.audio = new AudioManager(this.settings, (caption) => this.ui.caption(caption));
    this.input = new InputController(root, (action, data = {}) => {
      this.audio.unlock();
      if (action === 'select-player') {
        if (!this.paused) this.match.selectControlledByIndex(Number(data.playerIndex), 'keyboard');
        this.audio.play('click');
      } else if (action === 'pause') this.togglePause();
      else if (action === 'debug') this.toggleDebug();
      else this.audio.play('click');
    });
    this.cameraDirector = null;
    this.root.addEventListener('pointerdown', () => { this.audio.unlock(); }, { passive: true });
    window.addEventListener('resize', () => this.resize());
    document.addEventListener('visibilitychange', () => {
      if (document.hidden && !this.paused && this.match.mode !== 'demo' && ['playing', 'countdown'].includes(this.match.state)) this.togglePause();
    });
  }

  async init() {
    const quality = QUALITY[this.settings.quality];
    this.renderer = new THREE.WebGLRenderer({ antialias: this.settings.quality !== 'low', powerPreference: 'high-performance', alpha: false, stencil: false });
    this.renderer.domElement.id = 'game-canvas';
    this.renderer.domElement.setAttribute('aria-label', 'Real-time 3D Algerian street football');
    this.root.insertBefore(this.renderer.domElement, this.root.firstChild);
    this.renderer.outputColorSpace = THREE.SRGBColorSpace;
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.renderer.toneMappingExposure = 1.08;
    this.renderer.shadowMap.enabled = quality.shadows;
    this.renderer.shadowMap.type = THREE.PCFSoftShadowMap;
    this.scene = new THREE.Scene();
    this.camera = new THREE.PerspectiveCamera(54, 1, 0.1, 150);
    this.cameraDirector = new CameraDirector(this.camera);
    this.cameraDirector.mode = this.settings.camera;
    this.cameraDirector.setZoom(this.settings.cameraZoom);
    this.resize();

    this.library = new AssetLibrary('./assets/');
    this.ui.setLoading(0.02, this.library.characterProfile === 'rocketbox' ? 'Microsoft Rocketbox MIT · licensed originals' : 'Kenney CC0 · licensed originals');
    await this.library.load((progress, key) => this.ui.setLoading(0.03 + progress * 0.72, key));
    const experimentalJumpButton = this.root.querySelector('#experimental-jump');
    if (experimentalJumpButton) experimentalJumpButton.hidden = !this.library.experimentalJump;
    this.ui.setLoading(0.78, 'Building the street…');
    await new Promise((resolve) => setTimeout(resolve, 30));
    this.street = new Street(this.scene, this.renderer, this.library, this.settings.quality);
    this.applyRenderSettings();
    this.ui.setLoading(0.9, 'Retargeting 5v5 players…');
    this.views = this.match.players.map((player) => new PlayerView(player, this.library, this.scene));
    this.debugRenderer = new DebugRenderer(this.scene, this.match);
    this.debugRenderer.setVisible(this.settings.debug);
    this.match.startDemo();
    this.renderInterpolator.sync(this.match);
    this.applyQuality();
    this.ui.setLoading(1, 'Ready · Ready');
    this.ui.applySettings(this.settings);
    this.ui.showMenu();
    this.ready = true;
    document.body.dataset.ready = 'true';
    window.__HOMTI_READY__ = true;
    window.__HOMTI_DIAGNOSTICS__ = () => this.diagnostics();
    this._installTestHooks();
    this.lastTime = performance.now();
    requestAnimationFrame((time) => this._loop(time));
    if (!this.settings.tutorialSeen) setTimeout(() => { if (this.ready && this.match.mode === 'demo') this.ui.showTutorial(); }, 650);
    if ('serviceWorker' in navigator && shouldRegisterServiceWorker(location, window.isSecureContext)) {
      navigator.serviceWorker.register('./sw.js', { scope: './' }).catch((error) => console.warn('Offline cache registration failed:', error.message));
    }
  }

  handleAction(action, data = {}) {
    this.audio.unlock();
    if (!['celebration', 'settings-changed', 'control-layout'].includes(action)) this.audio.play('click');
    switch (action) {
      case 'quick': this.ui.showSetup(); break;
      case 'training': this.startMatch('training'); break;
      case 'select-team': this.ui.selectTeam(Number(data.team)); break;
      case 'duration': this.ui.selectDuration(Number(data.minutes)); saveSettings(this.settings); break;
      case 'start-match': this.startMatch('match'); break;
      case 'menu': case 'quit': case 'fulltime-menu': this.quitToMenu(); break;
      case 'rematch': this.startMatch(this.match.mode === 'training' ? 'training' : 'match'); break;
      case 'settings': this.ui.openSettings(); break;
      case 'settings-changed': this.updateSettings(data); break;
      case 'close-settings': this.updateSettings(this.ui.collectSettings()); this.ui.closeSettings(); break;
      case 'reset-settings': {
        const fresh = { ...DEFAULT_SETTINGS, coins: this.settings.coins, unlocked: [...this.settings.unlocked], tutorialSeen: true, userTeam: this.settings.userTeam, controlLayout: {} };
        this.updateSettings(fresh);
        this.ui.resetControlLayout();
        break;
      }
      case 'how': case 'store': case 'missions': case 'leaders': this.ui.openInfo(action); break;
      case 'close-info': this.ui.closeInfo(); break;
      case 'buy': this.purchase(data.id); break;
      case 'pause': this.togglePause(); break;
      case 'resume': this.togglePause(); break;
      case 'celebration':
        if (this.celebration.select(data.id, this.match, this.settings.unlocked)) {
          this.ui.renderCelebrations(data.id);
          this.audio.haptic(20);
        }
        break;
      case 'next-tutorial': case 'skip-tutorial':
        this.settings.tutorialSeen = true; saveSettings(this.settings); this.ui.closeTutorial(); break;
      case 'edit-controls': this.input.enabled = false; this.ui.setControlEditor(true); break;
      case 'done-controls': this.input.enabled = true; this.ui.setControlEditor(false); break;
      case 'control-layout': this.updateSettings({ controlLayout: data }); break;
      case 'select-player':
        if (!this.paused) this.match.selectControlledByIndex(Number(data.playerIndex), 'direct');
        break;
      case 'reset-controls': this.ui.resetControlLayout(); break;
      case 'dismiss-rotate': document.body.classList.add('rotate-dismissed'); break;
      case 'debug': this.toggleDebug(); break;
      case 'experimental-jump': this.triggerExperimentalJump(); break;
      default: break;
    }
  }

  triggerExperimentalJump() {
    if (!this.library?.experimentalJump) return false;
    const controlled = this.match.mode === 'demo' ? null
      : this.views.find((view) => view.player.id === this.match.controlledId);
    const view = controlled || this.views.find((candidate) => candidate.player.role !== 'GK' && !candidate.player.action) || this.views[0];
    const started = view?.locomotion.triggerJump() || false;
    if (started && this.match.mode === 'demo') {
      this.experimentalJumpPreview = { view, index: this.views.indexOf(view) };
      document.body.classList.add('experimental-jump-preview');
      this.cameraDirector?.prepareForMatch();
    }
    this.ui.toast(started
      ? 'Experimental preview · no physics/scoring · up to 2.18 mm landing penetration · 35.90 m/s² acceleration'
      : 'Experimental Jump is unavailable right now', started ? 5000 : 1600);
    return started;
  }

  _updateExperimentalJumpPreview() {
    const preview = this.experimentalJumpPreview;
    if (!preview) return;
    const locomotion = preview.view.locomotion;
    if (locomotion.jumpActive || locomotion.jumpWeight > 0 || locomotion.jumpTime === 0) return;
    this.experimentalJumpPreview = null;
    document.body.classList.remove('experimental-jump-preview');
    this.cameraDirector?.prepareForMatch();
  }

  toggleDebug() {
    this.settings.debug = !(this.settings.debug ?? false);
    this.debugRenderer?.setVisible(this.settings.debug);
    saveSettings(this.settings);
    this.ui.applySettings(this.settings);
    return this.settings.debug;
  }

  updateSettings(partial) {
    const previousQuality = this.settings.quality;
    const previousResolutionScale = this.settings.resolutionScale;
    const next = { ...partial };
    if (next.cameraZoom != null) next.cameraZoom = clamp(Number(next.cameraZoom) || 1, CAMERA.minZoom, CAMERA.maxZoom);
    Object.assign(this.settings, next);
    saveSettings(this.settings);
    this.audio.setSettings(this.settings);
    if (this.cameraDirector) {
      this.cameraDirector.mode = this.settings.camera;
      this.cameraDirector.setZoom(this.settings.cameraZoom);
    }
    this.debugRenderer?.setVisible(this.settings.debug);
    this.ui.applySettings(this.settings);
    if (this.renderer && (previousQuality !== this.settings.quality || previousResolutionScale !== this.settings.resolutionScale)) this.applyQuality();
    else if (this.renderer) { this.applyRenderSettings(); this.resize(); }
  }

  applyRenderSettings() {
    if (!this.renderer) return;
    const exposure = clamp(Number(this.settings.exposure ?? RENDER.exposure), 0.35, 2.2);
    const saturation = clamp(Number(this.settings.saturation ?? RENDER.saturation), 0, 2);
    const contrast = clamp(Number(this.settings.contrast ?? RENDER.contrast), 0.5, 1.8);
    this.renderer.toneMappingExposure = exposure;
    // sRGB output already performs the display gamma transform. Keep the
    // gamma setting as a small exposure trim rather than applying it twice.
    const gamma = clamp(Number(this.settings.gamma ?? RENDER.gamma), 1.6, 2.8);
    this.renderer.toneMappingExposure *= Math.pow(gamma / RENDER.gamma, 0.35);
    this.renderer.domElement.style.filter = `saturate(${saturation}) contrast(${contrast})`;
    this.street?.applyRenderSettings(this.settings);
  }

  applyQuality() {
    const quality = QUALITY[this.settings.quality];
    const resolutionScale = clamp(Number(this.settings.resolutionScale ?? 1), 0.5, 1.5);
    this.renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, quality.pixelRatio) * resolutionScale);
    this.renderer.shadowMap.enabled = quality.shadows;
    this.street?.setQuality(this.settings.quality);
    for (const view of this.views) view.setShadows(quality.shadows);
    this.applyRenderSettings();
    this.resize();
  }

  purchase(id) {
    const item = CELEBRATIONS.find((celebration) => celebration.id === id);
    if (!item) return;
    if (this.settings.unlocked.includes(id)) { this.ui.toast(this.ui.t('purchased')); return; }
    if (this.settings.coins < item.cost) { this.ui.toast(this.ui.t('locked')); return; }
    this.settings.coins -= item.cost;
    this.settings.unlocked.push(id);
    saveSettings(this.settings);
    this.ui.applySettings(this.settings);
    this.ui.renderInfo('store');
    this.ui.toast(`${item.name[this.settings.language] || item.name.en} · ${this.ui.t('purchased')}`);
    this.audio.play('goal');
    this.audio.haptic([25, 35, 25]);
  }

  _syncViews() {
    if (!this.library || !this.scene) return;
    const players = this.match.players;
    if (this.views.length === players.length && this.views.every((view, index) => view.player === players[index])) return;
    for (const view of this.views) view.dispose(this.scene);
    this.views = players.map((player) => new PlayerView(player, this.library, this.scene));
    this.applyQuality();
  }

  startMatch(mode = 'match') {
    const userTeam = this.ui.selectedTeam ?? this.settings.userTeam ?? 0;
    this.settings.userTeam = userTeam;
    saveSettings(this.settings);
    this.match.start({ mode, userTeam, minutes: this.settings.matchMinutes, formation: this.settings.formation });
    this._syncViews();
    this.renderInterpolator.sync(this.match);
    this.cameraDirector?.prepareForMatch();
    this.celebration.active = false;
    this.experimentalJumpPreview = null;
    document.body.classList.remove('experimental-jump-preview');
    this.paused = false;
    this.accumulator = 0;
    this.slowMoRemaining = 0;
    this.input.enabled = true;
    this.input.clear();
    document.body.classList.remove('rotate-dismissed');
    this.ui.currentUserTeam = userTeam;
    this.ui.showGame();
    this.ui.setHudVisible(true);
    this.audio.unlock();
  }

  quitToMenu() {
    this.paused = false;
    this.input.enabled = true;
    this.input.clear();
    this.celebration.active = false;
    this.experimentalJumpPreview = null;
    document.body.classList.remove('experimental-jump-preview');
    this.match.startDemo();
    this.renderInterpolator.sync(this.match);
    this.cameraDirector?.prepareForMatch();
    this.ui.showMenu();
    this.ui.applySettings(this.settings);
  }

  togglePause() {
    if (this.match.mode === 'demo' || !['playing', 'countdown'].includes(this.match.state)) return;
    this.paused = !this.paused;
    this.input.clear();
    if (this.paused) this.ui.showPause();
    else { this.ui.showGame(); this.ui.setHudVisible(true); this.lastTime = performance.now(); }
  }

  resize() {
    if (!this.renderer || !this.camera) return;
    const width = Math.max(1, this.root.clientWidth);
    const height = Math.max(1, this.root.clientHeight);
    this.renderer.setSize(width, height, false);
    this.camera.aspect = width / height;
    this.camera.updateProjectionMatrix();
  }

  _loop(time) {
    const frameDt = Math.max(0, (time - (this.lastTime || time)) / 1000);
    // Physics gets a bounded accumulator. Menus, slow-motion and celebration
    // timers use wall time so a slow renderer cannot freeze game state.
    const realDt = clamp(frameDt, 0, 0.05);
    const wallDt = document.hidden ? 0 : frameDt;
    this.lastTime = time;
    this.lastFrameDt = frameDt;
    this.frame += 1;
    if (frameDt > 0 && frameDt < 1) this.fps = damp(this.fps, 1 / frameDt, 3, Math.min(frameDt, 0.1));
    if (this.ready && !this.paused) {
      const input = this.input.snapshot();
      const replaying = this.replay.active;
      if (['playing', 'countdown'].includes(this.match.state) && !replaying) this.match.handleInput(input);
      let simulationDt = realDt;
      let renderAlpha = 1;
      let droppedSteps = false;
      let replayState = null;
      if (replaying) {
        const info = this.replay.update(wallDt, this.match);
        this.renderInterpolator.sync(this.match);
        replayState = this.renderInterpolator.sample(this.match, 1);
        simulationDt = realDt * this.replay.speed;
        if (info.done) this._endReplay();
      } else if (this.match.state === 'goal' && this.celebration.active) {
        if (this.slowMoRemaining > 0) {
          this.slowMoRemaining = Math.max(0, this.slowMoRemaining - wallDt);
          simulationDt = realDt * 0.25;
        }
        const result = this.celebration.update(wallDt, this.match);
        this.ui.updateCelebration(this.celebration);
        if (result?.type === 'ended') {
          this.renderInterpolator.sync(this.match);
          this.ui.hideGoal();
          this.ui.setHudVisible(true);
          this._startReplay('goal', { position: this.lastGoalPosition, goalSign: this.lastGoalSign });
        }
      } else {
        this.accumulator = Math.min(0.12, this.accumulator + Math.min(frameDt, 0.12));
        let steps = 0;
        while (this.accumulator >= PHYSICS.fixedDt && steps < PHYSICS.maxStepsPerFrame) {
          this.renderInterpolator.beforeStep(this.match);
          this.match.fixedUpdate(PHYSICS.fixedDt);
          this.accumulator -= PHYSICS.fixedDt;
          steps += 1;
          if (['goal', 'fulltime'].includes(this.match.state)) break;
        }
        droppedSteps = steps >= PHYSICS.maxStepsPerFrame;
        if (droppedSteps) this.accumulator = 0;
        renderAlpha = droppedSteps ? 1 : clamp(this.accumulator / PHYSICS.fixedDt, 0, 1);
      }
      this.renderAlpha = renderAlpha;
      this.droppedSteps = droppedSteps;
      this.processEvents();
      const renderState = replayState || this.renderInterpolator.sample(this.match, renderAlpha);
      if (!replaying && this.match.state === 'playing') this.replay.capture(this.match, wallDt);
      const quality = QUALITY[this.settings.quality];
      for (let index = 0; index < this.views.length; index += 1) {
        const view = this.views[index];
        const player = view.player;
        view.update(simulationDt, this.match.ball, player.id === this.match.controlledId && this.match.state !== 'demo', quality, this.match.ragdoll.pose(player), renderState, index);
      }
      this._updateExperimentalJumpPreview();
      this.street.update(simulationDt, this.match.ball, renderState.ballPosition);
      if (replaying && this.replay.active) this.cameraDirector.updateReplay(realDt, this.match, renderState, this.replay);
      else this.cameraDirector.update(realDt, this.match, this.celebration.active ? this.celebration : null, renderState, this.experimentalJumpPreview);
      this.debugRenderer?.update(this.match, realDt);
      this.hudTimer += wallDt;
      if (this.hudTimer > 0.08 && this.match.mode !== 'demo' && this.match.state !== 'fulltime') {
        this.ui.updateHUD(this.match.snapshot(), this.match.userTeam);
        this.hudTimer = 0;
      }
    }
    if (this.renderer && this.scene && this.camera) this.renderer.render(this.scene, this.camera);
    requestAnimationFrame((next) => this._loop(next));
  }

  processEvents() {
    for (const event of this.match.drainEvents()) {
      switch (event.type) {
        case 'kickoff':
          this.audio.play('whistle');
          this.audio.commentary('kickoff', this.settings.commentaryLanguage);
          break;
        case 'kick': case 'shot':
          this.audio.play('kick', 0.5 + (event.power || 0.5));
          if (event.type === 'shot') this.audio.haptic(24);
          break;
        case 'touch':
          if (performance.now() - this.lastTouchSound > 150 && event.speed > 1.4) { this.audio.play('touch', 0.35); this.lastTouchSound = performance.now(); }
          break;
        case 'bounce': if (event.strength > 2.4) this.audio.play('touch', event.strength * 0.15); break;
        case 'post': case 'crossbar':
          this.audio.play('post'); this.audio.commentary('post', this.settings.commentaryLanguage);
          this.street.burst(event.position, 'dust', 22); this.audio.haptic(38); break;
        case 'save':
          this.audio.play('save', event.strength / 8); this.audio.commentary('save', this.settings.commentaryLanguage); break;
        case 'foul':
          this.audio.play('whistle'); this.audio.commentary('foul', this.settings.commentaryLanguage); this.audio.haptic(55);
          if (event.severity > 3.5) this._startReplay('foul', { position: event.position });
          break;
        case 'tackle': case 'keeperDive': this.audio.play('tackle', 0.65); break;
        case 'net': this.street.disturbNet(event.position, event.strength); break;
        case 'goal': this.onGoal(event); break;
        case 'fulltime': this.onFulltime(event); break;
        case 'restart': this.audio.play('click'); break;
        case 'switch': this.audio.play('click'); break;
        case 'controlHint':
          if (event.reason === 'need-ball') this.ui.toast(this.ui.t('needBall'), 1500);
          break;
        case 'demoGoal': this.street.burst(event.position, 'confetti', 24); break;
        default: break;
      }
    }
  }

  onGoal(payload) {
    this.replay.push(this.match); // include the ball in the net
    this.lastGoalPosition = payload.position ? { x: payload.position.x, z: payload.position.z } : null;
    this.lastGoalSign = payload.position && payload.position.z < 0 ? -1 : 1;
    this.celebration.start(payload, this.match, this.settings.unlocked);
    this.slowMoRemaining = 0.3;
    this.street.disturbNet(payload.position, 10);
    this.street.burst(payload.position, 'confetti', payload.important ? 140 : 90);
    this.audio.play('goal');
    this.audio.commentary('goal', this.settings.commentaryLanguage, { name: payload.scorerName });
    this.audio.haptic(payload.important ? [55, 35, 80] : [35, 25, 45]);
    this.ui.showGoal(payload, this.celebration, this.match.userTeam);
    this.settings.coins += payload.important ? 30 : 15;
    saveSettings(this.settings);
    this.ui.applySettings(this.settings);
  }

  _startReplay(kind, { position = null, goalSign = 1 } = {}) {
    if (this.replay.active || this.match.state === 'fulltime' || this.match.mode === 'demo') return;
    if (kind !== 'goal' && this.match.time - this.lastReplayAt < 25) return;
    const ok = this.replay.start(kind, this.match, {
      seconds: kind === 'goal' ? 5.5 : 3.2, speed: kind === 'goal' ? 0.55 : 0.6, focus: position, goalSign,
    });
    if (!ok) return;
    this.lastReplayAt = this.match.time;
    document.body.classList.add('replay-on');
    const layer = this.root.querySelector('#replay-layer');
    if (layer) layer.hidden = false;
    this.replayShot = null;
    window.addEventListener('pointerdown', this._skipReplay);
    window.addEventListener('keydown', this._skipReplay);
  }

  _endReplay() {
    this.replay.end(this.match);
    this.renderInterpolator.sync(this.match);
    this.cameraDirector.endReplay();
    document.body.classList.remove('replay-on');
    const layer = this.root.querySelector('#replay-layer');
    if (layer) layer.hidden = true;
    window.removeEventListener('pointerdown', this._skipReplay);
    window.removeEventListener('keydown', this._skipReplay);
    this.input.clear();
    this.accumulator = 0;
  }

  onFulltime(payload) {
    const userGoals = this.match.players.filter((player) => player.team === this.match.userTeam).reduce((sum, player) => sum + (player.matchGoals || 0), 0);
    const reward = recordFulltime(this.profile, { userTeam: this.match.userTeam, score: payload.score, mode: this.match.mode, goals: userGoals });
    this.settings.coins += reward;
    saveSettings(this.settings);
    this.audio.play('fulltime');
    this.audio.commentary('fulltime', this.settings.commentaryLanguage);
    this.audio.haptic([30, 40, 30]);
    this.ui.showFulltime(payload, this.match, reward);
    this.ui.applySettings(this.settings);
    this.input.clear();
  }

  diagnostics() {
    const rig = this.views[0]?.rig.diagnostics();
    return {
      ready: this.ready,
      state: this.match.state,
      mode: this.match.mode,
      score: [...this.match.score],
      players: this.match.players.length,
      teamCounts: [this.match.players.filter((p) => p.team === 0).length, this.match.players.filter((p) => p.team === 1).length],
      ball: this.match.ball.position.toArray(),
      fixedHz: Math.round(1 / PHYSICS.fixedDt),
      physics: this.match.ball.diagnostics(),
      debug: this.debugRenderer?.diagnostics() || null,
      simulation: {
        updateOrder: [...this.match.lastUpdateOrder], fixedSteps: this.match.fixedStepCount,
        aiDecisions: this.match.ai.decisionCount, ballOwnerId: this.match.ballOwner?.id ?? null,
        formation: this.match.formation,
      },
      control: {
        mode: 'manual-only', controlledId: this.match.controlledId, userTeam: this.match.userTeam,
        revision: this.match.controlRevision,
        history: this.match.controlHistory.map((change) => ({ ...change })),
        input: {
          moveX: this.match.input.moveX || 0, moveZ: this.match.input.moveZ || 0,
          sprint: Boolean(this.match.input.sprint),
        },
      },
      bones: rig?.boneCount || this.library?.report.bones || 0,
      skinnedMeshes: this.library?.report.skinnedMeshes || 0,
      clips: this.library?.report.clips || [],
      assets: this.library?.report || {},
      experimentalJump: {
        enabled: Boolean(this.library?.experimentalJump),
        asset: this.library?.experimentalJump ? this.library.experimentalJumpAsset : null,
        preview: this.experimentalJumpPreview ? { playerId: this.experimentalJumpPreview.view.player.id, index: this.experimentalJumpPreview.index } : null,
        players: this.views.map((view, index) => ({ index, playerId: view.player.id, ...view.locomotion.diagnostics() }))
          .filter((view) => view.enabled && (view.active || view.weight > 0)),
      },
      render: this.renderer ? { calls: this.renderer.info.render.calls, triangles: this.renderer.info.render.triangles, fps: Math.round(this.fps), frame: this.frame, lastFrameDt: this.lastFrameDt, exposure: this.renderer.toneMappingExposure, pixelRatio: this.renderer.getPixelRatio() } : null,
      camera: this.cameraDirector?.diagnostics() || null,
      interpolation: {
        alpha: this.renderAlpha,
        accumulatorSeconds: this.accumulator,
        droppedSteps: this.droppedSteps,
        maxStepsPerFrame: PHYSICS.maxStepsPerFrame,
      },
      atmosphere: { dustParticles: this.street?.dust?.geometry?.attributes?.position?.count || 0, activeParticles: this.street?.particleLife?.reduce((sum, life) => sum + (life > 0 ? 1 : 0), 0) || 0 },
      street: this.street?.diagnostics() || null,
      celebration: { active: this.celebration.active, elapsed: this.celebration.elapsed, selectionTime: this.celebration.selectionTime, selected: this.celebration.selected },
      batching: {
        batches: this.street?.staticBatches.length || 0,
        visibleInstances: this.street?.staticBatches.reduce((sum, batch) => sum + batch.mesh.count, 0) || 0,
      },
      quality: this.settings.quality,
      language: this.settings.language,
      paused: this.paused,
    };
  }

  _installTestHooks() {
    if (!new URLSearchParams(location.search).has('test')) return;
    window.__HOMTI_TEST__ = {
      start: (mode = 'match', team = 0) => { this.ui.selectedTeam = team; this.startMatch(mode); },
      goal: (team = this.match.userTeam) => {
        if (!['playing', 'countdown'].includes(this.match.state)) this.match.state = 'playing';
        const side = team === 0 ? 1 : -1;
        const scorer = this.match.players.find((player) => player.team === team && player.role === 'FWD');
        this.match.ball.lastTouch = scorer;
        this.match.ball.lastTouchTeam = team;
        this.match.ball.position.set(0, FIELD.ballRadius, side * (FIELD.halfLength - 0.12));
        this.match.ball.previousPosition.copy(this.match.ball.position);
        this.match.ball.velocity.set(0, 0, side * 12);
        this.match.ball.goalPending = false;
        this.match.ball.step(0.03, (event) => this.match._ballEvent(event));
        this.processEvents();
        const payload = this.match.goalPayload;
        // Browser diagnostics cross the DevTools/JSON boundary. Return a compact
        // DTO rather than the live scorer, whose action and AI references are
        // intentionally circular and are needed by the celebration system.
        return payload ? {
          scoringTeam: payload.scoringTeam, scorerId: payload.scorer?.id ?? null,
          scorerName: payload.scorerName, ownGoal: payload.ownGoal,
          minute: payload.minute, score: [...payload.score],
          position: payload.position?.toArray?.() || null,
        } : null;
      },
      snapshot: () => this.match.snapshot(),
      jump: () => this.triggerExperimentalJump(),
      diagnostics: () => this.diagnostics(),
      skipCountdown: () => { if (this.match.state === 'countdown') { this.match.countdown = 0; this.match.fixedUpdate(PHYSICS.fixedDt); this.processEvents(); } },
      endMatch: () => {
        if (this.match.mode === 'training') return null;
        if (this.match.state === 'countdown') window.__HOMTI_TEST__.skipCountdown();
        this.match.elapsed = this.match.duration;
        this.match.fixedUpdate(PHYSICS.fixedDt);
        this.processEvents();
        return this.match.snapshot();
      },
    };
  }
}
