import type {
  BallSimState,
  BufferedAction,
  CelebrationKind,
  GoalLogEntry,
  HudBanner,
  HudSnapshot,
  InputState,
  MapDefinition,
  MatchConfig,
  MatchPhase,
  MatchStats,
  PlayerSimState,
  RectCollider,
  ReplayFrame,
  ShotKind,
  SkillMoveType,
  TeamData,
  TeamSide,
  TrafficEventState,
} from '../core/types.ts';
import {
  AERIAL_MAX_Y,
  AERIAL_MIN_Y,
  AERIAL_REACH,
  BALL_FETCH_DURATION,
  BALL_R,
  BALL_VARIANTS,
  CHARGE_FULL_TIME,
  CONTROL_DIST,
  CONTROL_MAX_Y,
  DRIBBLE_OFFSET,
  FALL_DURATION,
  FOUL_ARGUE_DURATION,
  GETUP_DURATION,
  GOAL_CELEBRATE_DURATION,
  INPUT_BUFFER_TIME,
  INTRO_DURATION,
  KICKOFF_DURATION,
  REPLAY_BUFFER_FRAMES,
  REPLAY_DURATION,
  SKILL_DURATION,
  SLIDE_DURATION,
  SLIDE_RECOVER,
  SLIDE_SPEED,
  STAND_TACKLE_DURATION,
  STAND_TACKLE_SPEED,
  STEAL_BASE_RATE,
  STEAL_DIST,
  SWITCH_COOLDOWN,
  TOUCH_COOLDOWN,
  TRAFFIC_MAX_INTERVAL,
  TRAFFIC_MIN_INTERVAL,
  TRAFFIC_SPEED,
} from '../core/constants.ts';
import { clamp, dist2, normalize2, SeededRng } from '../core/math.ts';
import {
  duelRate,
  passPowerMul,
  passSpreadMul,
  shotPowerMul,
  shotSpreadMul,
  tackleReachMul,
} from '../core/ratings.ts';
import { EventBus } from '../core/eventBus.ts';
import { getTeamById, VEHICLE_FLEET } from '../data/catalog.ts';
import { getMapDef } from '../maps/mapDefinitions.ts';
import { buildMapColliders } from '../physics/collisions.ts';
import { stepBallPhysics, type BallStepEvent } from '../physics/ballPhysics.ts';
import {
  integratePlayerPosition,
  playerMaxSpeed,
  separatePlayers,
  steerPlayer,
} from '../physics/playerPhysics.ts';
import { assignTeamRoles, updateOutfieldAI } from '../ai/teamAI.ts';
import { resetGkMemories, updateGoalkeeperAI } from '../ai/goalkeeperAI.ts';

/**
 * Pure deterministic match simulation engine.
 * Zero DOM or Three.js dependencies -> runs cleanly in browser AND headless Node tests.
 */
export class MatchSim {
  readonly config: MatchConfig;
  readonly map: MapDefinition;
  readonly colliders: RectCollider[];
  readonly teams: [TeamData, TeamData];
  readonly bus: EventBus;
  readonly rng: SeededRng;

  players: PlayerSimState[] = [];
  ball: BallSimState;
  phase: MatchPhase = 'intro';
  phaseTimer = INTRO_DURATION;
  score: [number, number] = [0, 0];
  clockSecs = 180;
  elapsedSecs = 0;
  tickCount = 0;
  kickoffTeam: TeamSide = 0;
  humanIndex = 2;
  switchCooldown = 0;
  chargeHeldTime = 0;
  isCharging = false;
  lastBanner: HudBanner | null = null;
  bannerTimer = 0;
  bannerSeq = 1;
  subtitleText = '';
  subtitleTimer = 0;
  goalsLog: GoalLogEntry[] = [];
  stats: MatchStats = {
    shots: [0, 0],
    onTarget: [0, 0],
    passes: [0, 0],
    tackles: [0, 0],
    saves: [0, 0],
    possessionTicks: [0, 0],
    wallPasses: [0, 0],
    nutmegs: [0, 0],
  };

  traffic: TrafficEventState;
  nextTrafficTimer: number;
  momCalloutTimer: number;

  // Replay ring buffer (5 seconds @ 60 Hz)
  replayBuffer: ReplayFrame[] = [];
  replayCursor = 0;
  replaySnapshot: ReplayFrame[] = [];
  replayPlayTime = 0;

  // Special mode states
  penaltyRound = 0;
  penaltyTurn: TeamSide = 0;
  penaltyHistory: [boolean[], boolean[]] = [[], []];
  penaltyShotFired = false;
  penaltyWaitTimer = 0;

  skillScore = 0;
  skillTarget = 5;
  skillTimer = 45;
  skillTargetZ = 0;
  skillTargetY = 0.9;
  skillLastWallPlayer = -1;

  // Scratch buffer to avoid per-tick allocation
  private ballEvents: BallStepEvent[] = [];
  private activeCelebration: CelebrationKind = 'fist_pump';
  private winStreak = 0;

  constructor(config: MatchConfig, bus?: EventBus, equippedCelebration: CelebrationKind = 'fist_pump', winStreak = 0) {
    this.config = structuredClone(config);
    this.map = getMapDef(config.mapId);
    this.colliders = buildMapColliders(this.map);
    this.bus = bus ?? new EventBus();
    this.rng = new SeededRng(config.seed ?? 19620705);
    this.activeCelebration = equippedCelebration;
    this.winStreak = winStreak;

    const home = getTeamById(config.homeTeamId ?? 'dz_houma');
    const away = getTeamById(config.awayTeamId ?? (home.id === 'bab_el_oued' ? 'oran_31' : 'bab_el_oued'));
    this.teams = [structuredClone(home), structuredClone(away)];

    this.clockSecs = config.mode === 'skills' ? 45 : config.durationSecs > 0 ? config.durationSecs : 0;
    this.nextTrafficTimer = this.rng.range(TRAFFIC_MIN_INTERVAL, TRAFFIC_MAX_INTERVAL);
    this.momCalloutTimer = this.rng.range(35, 70);

    this.ball = this.makeInitialBall();
    this.traffic = {
      active: false,
      x: -this.map.streetHalfX - 4,
      z: 0,
      vx: TRAFFIC_SPEED,
      dir: 1,
      spec: VEHICLE_FLEET.fiat_500,
      wheelAngle: 0,
      honked: false,
      stoppedPlay: false,
      pauseTimer: 0,
    };

    resetGkMemories();
    this.spawnSquads();

    if (config.mode === 'penalty') {
      this.setupPenaltyTurn();
    } else if (config.mode === 'skills') {
      this.phase = 'playing';
      this.phaseTimer = 0;
      this.setupSkillChallenge();
    } else if (config.mode === 'tutorial') {
      this.phase = 'playing';
      this.phaseTimer = 0;
      this.resetPositions(0);
    } else {
      this.phase = 'intro';
      this.phaseTimer = INTRO_DURATION;
      this.resetPositions(0);
    }
  }

  private makeInitialBall(): BallSimState {
    return {
      x: 0,
      y: BALL_R,
      z: 0,
      prevX: 0,
      prevY: BALL_R,
      prevZ: 0,
      vx: 0,
      vy: 0,
      vz: 0,
      spinX: 0,
      spinY: 0,
      spinZ: 0,
      rollAngleX: 0,
      rollAngleZ: 0,
      owner: -1,
      lastTouch: -1,
      lastTouchTeam: -1,
      prevTouch: -1,
      prevTouchTeam: -1,
      lastTouchWall: false,
      lastTouchFirstTime: false,
      inGoal: 0,
      inBoxSide: 0,
      scuff: 0,
      surface: this.map.baseSurface,
      shotId: 0,
      lastShotPower: 0,
    };
  }

  private spawnSquads(): void {
    this.players = [];
    const size = this.config.mode === 'penalty' || this.config.mode === 'skills' ? 2 : this.config.teamSize;
    let idx = 0;

    for (let team = 0 as TeamSide; team <= 1; team = (team + 1) as TeamSide) {
      const squad = this.teams[team].players;
      for (let slot = 0; slot < size; slot++) {
        // In skills mode, only spawn 1 attacker + 1 away keeper
        if (this.config.mode === 'skills') {
          if (team === 0 && slot !== 0) continue;
          if (team === 1 && slot !== 0) continue;
        }
        const data = squad[slot % squad.length];
        const p: PlayerSimState = {
          index: idx,
          team,
          slot: this.config.mode === 'skills' && team === 0 ? 2 : slot,
          data,
          isHuman: false,
          x: 0,
          z: 0,
          y: 0,
          prevX: 0,
          prevZ: 0,
          prevY: 0,
          vx: 0,
          vz: 0,
          vy: 0,
          facingX: team === 0 ? 1 : -1,
          facingZ: 0,
          lean: 0,
          stamina: 1,
          sweat: 0,
          dirt: 0,
          state: 'run',
          stateTimer: 0,
          animTime: 0,
          animPhase: this.rng.range(0, 6.28),
          touchCooldown: 0,
          stealGuard: 0,
          kickWindup: 0,
          chargeRatio: 0,
          skillMove: 'none',
          celebration: this.activeCelebration,
          diveSide: 0,
          diveHigh: false,
          shoutTimer: 0,
          lookBall: true,
          blinkTimer: this.rng.range(1.2, 4.0),
          pendingShot: null,
          bufferedAction: 'none',
          bufferedTimer: 0,
          bufferedDirX: team === 0 ? 1 : -1,
          bufferedDirZ: 0,
          aiThinkTimer: this.rng.range(0, 0.1),
          aiTargetX: 0,
          aiTargetZ: 0,
          aiRole: slot === 0 ? 'gk' : slot === 1 ? 'cover' : 'presser',
          lastTouchWasPass: false,
          goals: 0,
          assists: 0,
          shots: 0,
          tackles: 0,
          saves: 0,
          nutmegs: 0,
          wallPasses: 0,
        };
        this.players.push(p);
        idx++;
      }
    }

    // Assign default human to highest outfielder on home team
    const homeOutfield = this.players.find((p) => p.team === 0 && p.slot !== 0) ?? this.players[0];
    if (homeOutfield) {
      homeOutfield.isHuman = true;
      this.humanIndex = homeOutfield.index;
    }
  }

  private setupSkillChallenge(): void {
    const id = this.config.skillChallengeId ?? 'target_shot';
    this.skillScore = 0;
    this.skillTimer = 45;
    this.skillTarget = id === 'juggling' ? 12 : id === 'wall_pass' ? 6 : 5;
    this.skillTargetZ = 0;
    this.skillTargetY = 0.85;
    this.skillLastWallPlayer = -1;

    const striker = this.players[0];
    const gk = this.players[1];
    if (striker) {
      striker.x = 2.0;
      striker.z = 0;
      striker.prevX = striker.x;
      striker.prevZ = striker.z;
      striker.facingX = 1;
      striker.facingZ = 0;
      this.humanIndex = striker.index;
      striker.isHuman = true;
    }
    if (gk) {
      gk.x = this.map.pitchHalfX - 0.9;
      gk.z = 0;
      gk.prevX = gk.x;
      gk.prevZ = gk.z;
      gk.facingX = -1;
      gk.facingZ = 0;
    }
    this.resetBall(3.0, 0);
  }

  private setupPenaltyTurn(): void {
    this.phase = 'penalty_setup';
    this.penaltyShotFired = false;
    this.penaltyWaitTimer = 0;
    const isHomeShooting = this.penaltyTurn === 0;
    const goalX = isHomeShooting ? this.map.pitchHalfX : -this.map.pitchHalfX;
    const dir = isHomeShooting ? 1 : -1;

    const p0 = this.players[0];
    const p1 = this.players[1];
    const p2 = this.players[2];
    const p3 = this.players[3];
    // Park unused extras offside neatly
    [p0, p1, p2, p3].forEach((p, i) => {
      if (!p) return;
      p.vx = 0;
      p.vz = 0;
      p.state = 'run';
      p.isHuman = false;
      p.x = -dir * 4.5 + (i % 2) * 1.4;
      p.z = (i - 1.5) * 2.0;
      p.prevX = p.x;
      p.prevZ = p.z;
    });

    const shooter = isHomeShooting ? this.players.find((p) => p.team === 0 && p.slot !== 0) ?? p0 : this.players.find((p) => p.team === 1 && p.slot !== 0) ?? p2;
    const keeper = isHomeShooting ? this.players.find((p) => p.team === 1 && p.slot === 0) ?? p2 : this.players.find((p) => p.team === 0 && p.slot === 0) ?? p0;

    if (shooter) {
      shooter.x = goalX - dir * 7.2;
      shooter.z = 0;
      shooter.prevX = shooter.x;
      shooter.prevZ = shooter.z;
      shooter.facingX = dir;
      shooter.facingZ = 0;
      shooter.isHuman = isHomeShooting;
      if (isHomeShooting) this.humanIndex = shooter.index;
    }
    if (keeper) {
      keeper.x = goalX - dir * 0.7;
      keeper.z = 0;
      keeper.prevX = keeper.x;
      keeper.prevZ = keeper.z;
      keeper.facingX = -dir;
      keeper.facingZ = 0;
      keeper.isHuman = !isHomeShooting;
      if (!isHomeShooting) this.humanIndex = keeper.index;
    }

    this.resetBall(goalX - dir * 6.5, 0);
  }

  private resetBall(x: number, z: number): void {
    this.ball.x = x;
    this.ball.y = BALL_R;
    this.ball.z = z;
    this.ball.prevX = x;
    this.ball.prevY = BALL_R;
    this.ball.prevZ = z;
    this.ball.vx = 0;
    this.ball.vy = 0;
    this.ball.vz = 0;
    this.ball.spinX = 0;
    this.ball.spinY = 0;
    this.ball.spinZ = 0;
    this.ball.owner = -1;
    this.ball.inGoal = 0;
    this.ball.inBoxSide = 0;
    this.ball.lastTouchWall = false;
  }

  resetPositions(kickTeam: TeamSide): void {
    this.resetBall(0, 0);
    const formations: Record<number, Array<[number, number]>> = {
      2: [[-13.5, 0], [-4.2, 0]],
      3: [[-13.5, 0], [-7.5, -1.8], [-2.2, 1.4]],
      4: [[-13.5, 0], [-8.8, 0.2], [-4.5, -2.5], [-1.8, 1.8]],
      5: [[-14.2, 0], [-9.5, -1.8], [-9.5, 2.0], [-4.8, -2.2], [-2.0, 1.2]],
    };

    const form = formations[this.config.teamSize] ?? formations[3];
    for (const p of this.players) {
      const side = p.team === 0 ? 1 : -1;
      const slotPos = form[p.slot % form.length];
      let sx = slotPos[0] * side;
      const sz = slotPos[1] * side;
      // Place kicking striker slightly closer to center spot
      if (p.team === kickTeam && p.slot === Math.min(2, this.config.teamSize - 1)) {
        sx = -side * 1.15;
      }
      // Adjust for narrower streets
      sx = clamp(sx, -this.map.pitchHalfX + 1.1, this.map.pitchHalfX - 1.1);
      p.x = sx;
      p.z = clamp(sz, -this.map.pitchHalfZ + 1.0, this.map.pitchHalfZ - 1.0);
      p.y = 0;
      p.prevX = p.x;
      p.prevZ = p.z;
      p.prevY = 0;
      p.vx = 0;
      p.vz = 0;
      p.vy = 0;
      p.lean = 0;
      p.facingX = side;
      p.facingZ = 0;
      p.state = 'run';
      p.stateTimer = 0;
      p.kickWindup = 0;
      p.pendingShot = null;
      p.bufferedAction = 'none';
      p.bufferedTimer = 0;
      p.diveSide = 0;
    }
    this.isCharging = false;
    this.chargeHeldTime = 0;
  }

  /** Trigger a passing traffic car immediately (also called on timer). */
  triggerTrafficEvent(force = false): void {
    if (!force && !this.config.rules.trafficEvents) return;
    if (this.traffic.active) return;

    const dir: 1 | -1 = this.rng.chance(0.65) ? 1 : -1;
    const spec = this.rng.chance(0.78) ? VEHICLE_FLEET.fiat_500 : this.rng.chance(0.5) ? VEHICLE_FLEET.moped_dz : VEHICLE_FLEET.renault_4;
    this.traffic.active = true;
    this.traffic.dir = dir;
    this.traffic.spec = spec;
    this.traffic.x = -dir * (this.map.streetHalfX + 5.0);
    this.traffic.z = this.rng.range(-1.6, 1.6);
    this.traffic.vx = dir * TRAFFIC_SPEED;
    this.traffic.honked = false;
    this.traffic.stoppedPlay = false;
    this.traffic.pauseTimer = 0;
    this.bus.emit('trafficStart', { dir, carName: spec.name });
  }

  skipReplay(): void {
    if (this.phase === 'replay' || this.phase === 'goal') {
      this.checkPostGoalTransition();
    }
  }

  pushBanner(title: string, variant: HudBanner['variant'], subtitle?: string, duration = 2.0, color?: string): void {
    const b: HudBanner = { id: this.bannerSeq++, title, subtitle, variant, duration, color };
    this.lastBanner = b;
    this.bannerTimer = duration;
    this.bus.emit('banner', { banner: b });
  }

  setSubtitle(text: string, duration = 1.9): void {
    this.subtitleText = text;
    this.subtitleTimer = duration;
  }

  /** Primary fixed 60 Hz step. */
  step(dt: number, input: InputState): void {
    this.tickCount++;

    // Record prev positions for crisp interpolation (Godot physics_interpolation pattern)
    this.ball.prevX = this.ball.x;
    this.ball.prevY = this.ball.y;
    this.ball.prevZ = this.ball.z;
    for (const p of this.players) {
      p.prevX = p.x;
      p.prevY = p.y;
      p.prevZ = p.z;
      p.touchCooldown = Math.max(0, p.touchCooldown - dt);
      p.stealGuard = Math.max(0, p.stealGuard - dt);
      p.shoutTimer = Math.max(0, p.shoutTimer - dt);
      p.blinkTimer -= dt;
      if (p.blinkTimer < -0.14) p.blinkTimer = this.rng.range(2.2, 4.8);
      if (p.bufferedTimer > 0) {
        p.bufferedTimer -= dt;
        if (p.bufferedTimer <= 0) p.bufferedAction = 'none';
      }
    }

    this.switchCooldown = Math.max(0, this.switchCooldown - dt);
    if (this.bannerTimer > 0) {
      this.bannerTimer -= dt;
      if (this.bannerTimer <= 0) this.lastBanner = null;
    }
    if (this.subtitleTimer > 0) {
      this.subtitleTimer -= dt;
      if (this.subtitleTimer <= 0) this.subtitleText = '';
    }

    // Occasional nostalgic balcony call from mom!
    if (this.phase === 'playing' && this.config.mode !== 'skills') {
      this.momCalloutTimer -= dt;
      if (this.momCalloutTimer <= 0) {
        this.momCalloutTimer = this.rng.range(55, 95);
        this.bus.emit('callout', { key: 'callout_mom', x: 0, z: -this.map.streetHalfZ });
      }
    }

    // Phase state machine
    if (this.phase === 'intro') {
      this.phaseTimer -= dt;
      if (this.phaseTimer <= 0) {
        this.phase = 'kickoff';
        this.phaseTimer = KICKOFF_DURATION;
        if (this.config.rules.whistleAudio) this.bus.emit('whistle', { end: false });
      }
      return;
    }

    if (this.phase === 'kickoff') {
      this.phaseTimer -= dt;
      if (this.phaseTimer <= 0) {
        this.phase = 'playing';
      }
      return;
    }

    if (this.phase === 'goal') {
      this.phaseTimer -= dt;
      // Players celebrate / react while ball settles
      for (const p of this.players) {
        if (p.state === 'celebrate') {
          p.animPhase += dt * 6.0;
          if (p.celebration === 'knee_slide' || p.celebration === 'airplane') {
            p.x += p.facingX * 2.2 * dt;
            p.z += p.facingZ * 2.2 * dt;
          }
        }
      }
      stepBallPhysics(this.ball, dt, this.map, this.colliders, this.config.ballVariant, this.traffic, this.rng, this.ballEvents);
      if (this.phaseTimer <= 0) {
        if (this.replaySnapshot.length > 35 && this.config.mode !== 'penalty' && this.config.mode !== 'skills') {
          this.phase = 'replay';
          this.replayPlayTime = 0;
        } else {
          this.checkPostGoalTransition();
        }
      }
      return;
    }

    if (this.phase === 'replay') {
      this.replayPlayTime += dt * 0.72; // Smooth slow-motion replay
      if (this.replayPlayTime >= REPLAY_DURATION) {
        this.checkPostGoalTransition();
      }
      return;
    }

    if (this.phase === 'foul_argue') {
      this.phaseTimer -= dt;
      for (const p of this.players) {
        steerPlayer(p, 0, 0, dt, false, false);
        p.animPhase += dt * 5.0;
      }
      if (this.phaseTimer <= 0) {
        this.phase = 'playing';
        for (const p of this.players) {
          if (p.state === 'argue') p.state = 'run';
        }
      }
      return;
    }

    if (this.phase === 'ball_fetch') {
      this.phaseTimer -= dt;
      if (this.phaseTimer <= 0) {
        this.phase = 'playing';
        this.resetBall(clamp(this.ball.x * 0.7, -this.map.pitchHalfX + 3, this.map.pitchHalfX - 3), clamp(this.ball.z * 0.5, -3, 3));
      }
      return;
    }

    if (this.phase === 'traffic_stop') {
      this.updateTraffic(dt);
      if (!this.traffic.active || this.traffic.pauseTimer <= 0) {
        this.phase = 'playing';
      }
      return;
    }

    if (this.phase === 'ended') {
      return;
    }

    // Active play clock (timed matches)
    if (this.phase === 'playing' && this.config.mode !== 'penalty' && this.config.mode !== 'tutorial') {
      this.elapsedSecs += dt;
      if (this.config.durationSecs > 0 || this.config.mode === 'skills') {
        this.clockSecs = Math.max(0, this.clockSecs - dt);
        if (this.config.mode === 'skills') {
          this.skillTimer = this.clockSecs;
          if (this.clockSecs <= 0) {
            this.phase = 'ended';
            this.bus.emit('matchEnd', { score: [this.skillScore, this.skillTarget], won: this.skillScore >= this.skillTarget });
            return;
          }
        } else if (this.clockSecs <= 0 && !this.config.rules.nextGoalWins) {
          this.finishMatch();
          return;
        }
      }
    }

    // Update moving traffic event
    if (this.config.mode !== 'penalty' && this.config.mode !== 'skills') {
      this.updateTraffic(dt);
    }

    // Penalty shootout logic
    if (this.config.mode === 'penalty') {
      this.stepPenalty(dt, input);
      return;
    }

    // Track possession stats
    if (this.ball.owner >= 0) {
      const owner = this.players[this.ball.owner];
      if (owner) this.stats.possessionTicks[owner.team]++;
    }

    // Switch player button (when human doesn't have ball)
    if (input.switchPressed && this.switchCooldown <= 0 && this.config.mode !== 'skills') {
      this.switchHumanPlayer();
    }

    // Assign dynamic presser/cover AI roles per team
    assignTeamRoles(this.players, this.ball, 0, this.config.rules.noKeeper);
    assignTeamRoles(this.players, this.ball, 1, this.config.rules.noKeeper);

    // Update every player
    for (const p of this.players) {
      this.updatePlayer(p, dt, input);
    }

    // Soft player-player body separation
    separatePlayers(this.players);

    // Ball-to-player touch / dribble / tackle duels
    this.handleBallOwnershipAndDuels(dt);

    // Step CCD ball physics
    if (this.ball.owner >= 0) {
      const c = this.players[this.ball.owner];
      if (c) {
        const off = DRIBBLE_OFFSET + (c.state === 'skill' ? 0.14 : 0);
        this.ball.x = c.x + c.facingX * off;
        this.ball.z = c.z + c.facingZ * off;
        this.ball.y = BALL_R;
        const spd = Math.hypot(c.vx, c.vz);
        this.ball.rollAngleZ -= (c.vx * dt) / BALL_R;
        this.ball.rollAngleX += (c.vz * dt) / BALL_R;
        this.ball.vx = c.vx * 0.9;
        this.ball.vz = c.vz * 0.9;
        this.ball.vy = 0;
        if (spd > 3.5 && this.rng.chance(0.03)) {
          this.ball.scuff = Math.min(1, this.ball.scuff + 0.002);
        }
      }
    } else {
      stepBallPhysics(this.ball, dt, this.map, this.colliders, this.config.ballVariant, this.traffic, this.rng, this.ballEvents);
      this.processBallEvents();
    }

    // Skills challenge scoring check
    if (this.config.mode === 'skills') {
      this.checkSkillsProgress();
    }

    // Push deterministic replay frame into ring buffer
    this.recordReplayFrame();
  }

  private updateTraffic(dt: number): void {
    if (!this.traffic.active) {
      if (this.config.rules.trafficEvents && this.phase === 'playing') {
        this.nextTrafficTimer -= dt;
        if (this.nextTrafficTimer <= 0) {
          this.nextTrafficTimer = this.rng.range(TRAFFIC_MIN_INTERVAL, TRAFFIC_MAX_INTERVAL);
          this.triggerTrafficEvent();
        }
      }
      return;
    }

    this.traffic.x += this.traffic.vx * dt;
    this.traffic.wheelAngle += (Math.abs(this.traffic.vx) * dt) / 0.32;

    if (!this.traffic.honked && Math.abs(this.traffic.x) < this.map.pitchHalfX - 1.5) {
      this.traffic.honked = true;
      this.bus.emit('trafficHonk', { x: this.traffic.x, z: this.traffic.z });
      // 50% chance of iconic Algerian "car stops the match!" pause moment
      if (!this.traffic.stoppedPlay && this.phase === 'playing' && this.rng.chance(0.55)) {
        this.traffic.stoppedPlay = true;
        this.traffic.pauseTimer = 2.0;
        this.phase = 'traffic_stop';
        this.bus.emit('trafficStopPlay', { x: this.traffic.x, z: this.traffic.z });
      }
    }

    if (this.traffic.pauseTimer > 0) {
      this.traffic.pauseTimer -= dt;
    }

    // Despawn once past opposite end of the street
    if (Math.abs(this.traffic.x) > this.map.streetHalfX + 7.0) {
      this.traffic.active = false;
      this.bus.emit('trafficEnd', {});
    }
  }

  private stepPenalty(dt: number, input: InputState): void {
    const isHomeShooting = this.penaltyTurn === 0;
    const goalX = isHomeShooting ? this.map.pitchHalfX : -this.map.pitchHalfX;
    const dir = isHomeShooting ? 1 : -1;
    const shooter = isHomeShooting ? this.players.find((p) => p.team === 0 && p.slot !== 0) ?? this.players[0] : this.players.find((p) => p.team === 1 && p.slot !== 0) ?? this.players[2];
    const keeper = isHomeShooting ? this.players.find((p) => p.team === 1 && p.slot === 0) ?? this.players[2] : this.players.find((p) => p.team === 0 && p.slot === 0) ?? this.players[0];

    if (!shooter || !keeper) return;

    if (!this.penaltyShotFired) {
      if (isHomeShooting) {
        // Human aims with stick and holds Shoot to power up
        if (input.shootHeld) {
          this.isCharging = true;
          this.chargeHeldTime = Math.min(CHARGE_FULL_TIME, this.chargeHeldTime + dt);
          shooter.chargeRatio = this.chargeHeldTime / CHARGE_FULL_TIME;
        }
        if (input.shootReleased || (input.passPressed && !this.isCharging)) {
          const pwr = clamp(this.chargeHeldTime / CHARGE_FULL_TIME, 0.45, 1.0);
          const aimZ = clamp(input.moveZ * (this.map.goalHalfW - 0.15), -this.map.goalHalfW + 0.12, this.map.goalHalfW - 0.12);
          const dx = goalX - this.ball.x;
          const dz = aimZ - this.ball.z;
          const dl = Math.hypot(dx, dz) || 1;
          this.launchBall(shooter, dx / dl, dz / dl, 16 + pwr * 11, 2.2 + pwr * 1.9, input.moveZ * 3.8, 'power');
          this.penaltyShotFired = true;
          this.isCharging = false;
          this.chargeHeldTime = 0;
          shooter.chargeRatio = 0;
          // AI keeper dives
          const dive = this.rng.chance(0.45) ? (dz >= 0 ? 1 : -1) : (this.rng.chance(0.5) ? 1 : -1);
          keeper.state = 'dive';
          keeper.stateTimer = 0.65;
          keeper.diveSide = dive as -1 | 1;
          keeper.vz = dive * 6.5;
        }
      } else {
        // Human controls keeper moving left/right & AI shoots after brief pause
        steerPlayer(keeper, 0, input.moveZ * 5.8, dt, false, false);
        integratePlayerPosition(keeper, dt, this.map, this.colliders);
        this.penaltyWaitTimer += dt;
        if (this.penaltyWaitTimer > 1.35) {
          const aimZ = this.rng.range(-this.map.goalHalfW + 0.25, this.map.goalHalfW - 0.25);
          const dx = goalX - this.ball.x;
          const dz = aimZ - this.ball.z;
          const dl = Math.hypot(dx, dz) || 1;
          this.launchBall(shooter, dx / dl, dz / dl, 20 + this.rng.range(0, 6), this.rng.range(1.5, 3.6), this.rng.range(-3, 3), 'power');
          this.penaltyShotFired = true;
        }
      }
      return;
    }

    // Ball in flight -> step keeper & ball
    if (keeper.state === 'dive') {
      keeper.stateTimer -= dt;
      keeper.z = clamp(keeper.z + keeper.vz * dt, -this.map.goalHalfW - 0.4, this.map.goalHalfW + 0.4);
      if (keeper.stateTimer <= 0) keeper.state = 'run';
    } else if (!isHomeShooting) {
      steerPlayer(keeper, 0, input.moveZ * 6.2, dt, false, false);
      integratePlayerPosition(keeper, dt, this.map, this.colliders);
    } else {
      const kDz = clamp(this.ball.z, -this.map.goalHalfW, this.map.goalHalfW) - keeper.z;
      keeper.z += clamp(kDz, -0.055, 0.055);
    }

    stepBallPhysics(this.ball, dt, this.map, this.colliders, this.config.ballVariant, null, this.rng, this.ballEvents);

    // Keeper save check
    const dk = dist2(keeper.x, keeper.z, this.ball.x, this.ball.z);
    if (dk < 0.78 && this.ball.y < 1.9 && this.ball.vx * dir > 0) {
      this.ball.vx *= -0.45;
      this.ball.vz += (this.ball.z - keeper.z) * 4;
      this.bus.emit('save', { x: this.ball.x, y: this.ball.y, z: this.ball.z, power: 1 });
      this.recordPenaltyResult(false);
      return;
    }

    this.penaltyWaitTimer += dt;
    if (this.ball.inGoal !== 0) {
      this.recordPenaltyResult(true);
    } else if (this.penaltyWaitTimer > 2.6 || Math.abs(this.ball.x) > this.map.pitchHalfX + 0.9) {
      this.recordPenaltyResult(false);
    }
  }

  private recordPenaltyResult(scored: boolean): void {
    this.penaltyHistory[this.penaltyTurn].push(scored);
    if (scored) {
      this.score[this.penaltyTurn]++;
      this.pushBanner('GOOOOL!', 'goal', undefined, 1.4);
    } else {
      this.pushBanner('MISS / SAVE!', 'save', undefined, 1.3);
    }

    if (this.penaltyTurn === 1) {
      this.penaltyRound++;
      const s0 = this.score[0];
      const s1 = this.score[1];
      if (this.penaltyRound >= 5 && s0 !== s1) {
        this.finishMatch();
        return;
      }
      this.penaltyTurn = 0;
    } else {
      this.penaltyTurn = 1;
    }
    this.setupPenaltyTurn();
  }

  private updatePlayer(p: PlayerSimState, dt: number, input: InputState): void {
    // Handle timed action states
    if (p.state === 'kick') {
      p.stateTimer -= dt;
      if (p.kickWindup > 0) {
        p.kickWindup -= dt;
        if (p.kickWindup <= 0 && p.pendingShot) {
          this.releasePendingShot(p);
        }
      }
      steerPlayer(p, 0, 0, dt, false, false);
      integratePlayerPosition(p, dt, this.map, this.colliders);
      if (p.stateTimer <= 0) p.state = 'run';
      return;
    }

    if (p.state === 'slide') {
      p.stateTimer -= dt;
      const dampK = Math.max(0.25, p.stateTimer / SLIDE_DURATION);
      p.vx = p.facingX * SLIDE_SPEED * dampK;
      p.vz = p.facingZ * SLIDE_SPEED * dampK;
      p.dirt = Math.min(1, p.dirt + dt * 0.35);
      integratePlayerPosition(p, dt, this.map, this.colliders);
      this.checkSlideHit(p);
      if (p.stateTimer <= 0) {
        p.state = 'getup';
        p.stateTimer = SLIDE_RECOVER;
      }
      return;
    }

    if (p.state === 'tackle') {
      p.stateTimer -= dt;
      p.vx = p.facingX * STAND_TACKLE_SPEED * (p.stateTimer / STAND_TACKLE_DURATION);
      p.vz = p.facingZ * STAND_TACKLE_SPEED * (p.stateTimer / STAND_TACKLE_DURATION);
      integratePlayerPosition(p, dt, this.map, this.colliders);
      this.checkStandTackleHit(p);
      if (p.stateTimer <= 0) p.state = 'run';
      return;
    }

    if (p.state === 'skill') {
      p.stateTimer -= dt;
      integratePlayerPosition(p, dt, this.map, this.colliders);
      if (p.stateTimer <= 0) {
        p.state = 'run';
        p.skillMove = 'none';
      }
      return;
    }

    if (p.state === 'dive') {
      p.stateTimer -= dt;
      p.vz = p.diveSide * 5.8 * Math.max(0.2, p.stateTimer / 0.55);
      p.vx *= 0.88;
      integratePlayerPosition(p, dt, this.map, this.colliders);
      if (p.stateTimer <= 0) {
        p.state = 'getup';
        p.stateTimer = 0.28;
        p.diveSide = 0;
      }
      return;
    }

    if (p.state === 'fall' || p.state === 'getup') {
      p.stateTimer -= dt;
      steerPlayer(p, 0, 0, dt, false, false);
      integratePlayerPosition(p, dt, this.map, this.colliders);
      if (p.stateTimer <= 0) {
        p.state = p.state === 'fall' ? 'getup' : 'run';
        p.stateTimer = p.state === 'getup' ? GETUP_DURATION : 0;
      }
      return;
    }

    // Active control: Human vs GK AI vs Outfield AI
    if (p.isHuman) {
      this.updateHumanPlayer(p, dt, input);
    } else if (p.slot === 0 && !this.config.rules.noKeeper) {
      const gkRes = updateGoalkeeperAI(
        p,
        this.ball,
        this.map,
        this.config.difficulty,
        this.config.rules.rushKeeper,
        dt,
        this.rng
      );
      if (gkRes.attemptDive) {
        p.state = 'dive';
        p.stateTimer = 0.56;
        p.diveSide = gkRes.diveSide;
        p.diveHigh = gkRes.diveHigh;
      }
    } else {
      const req = updateOutfieldAI(
        p,
        this.players,
        this.ball,
        this.map,
        this.config.difficulty,
        dt,
        this.rng
      );
      if (req.kind === 'pass') this.executePass(p, req.dirX, req.dirZ, req.power);
      else if (req.kind === 'shoot') this.executeShot(p, req.dirX, req.dirZ, req.power, req.curve, 'power');
      else if (req.kind === 'skill') this.executeSkillMove(p, req.dirX, req.dirZ);
      else if (req.kind === 'tackle') this.executeTackle(p, false);
      else if (req.kind === 'slide') this.executeTackle(p, true);
    }

    integratePlayerPosition(p, dt, this.map, this.colliders);

    // Execute buffered first-time action as soon as ball is within reach
    if (p.bufferedAction !== 'none' && (this.ball.owner === p.index || (this.ball.owner === -1 && dist2(p.x, p.z, this.ball.x, this.ball.z) < 1.35 && this.ball.y < 1.8))) {
      const act = p.bufferedAction;
      p.bufferedAction = 'none';
      p.bufferedTimer = 0;
      if (act === 'pass') this.executePass(p, p.bufferedDirX, p.bufferedDirZ, 0.72);
      else if (act === 'lob') this.executeLob(p, p.bufferedDirX, p.bufferedDirZ, 0.8);
      else if (act === 'shoot') this.executeShot(p, p.bufferedDirX, p.bufferedDirZ, 0.85, 0, this.ball.y > AERIAL_MIN_Y ? 'volley' : 'power');
    }
  }

  private updateHumanPlayer(p: PlayerSimState, dt: number, input: InputState): void {
    const hasBall = this.ball.owner === p.index;
    const mag = Math.hypot(input.moveX, input.moveZ);
    const maxSpd = playerMaxSpeed(p, hasBall, input.sprint);
    const dvx = mag > 0.05 ? input.moveX * maxSpd : 0;
    const dvz = mag > 0.05 ? input.moveZ * maxSpd : 0;

    steerPlayer(p, dvx, dvz, dt, hasBall, input.sprint);

    // Direction used for kicks (stick direction if held, otherwise facing)
    const dirX = mag > 0.15 ? input.moveX / mag : p.facingX;
    const dirZ = mag > 0.15 ? input.moveZ / mag : p.facingZ;

    // Shot charge mechanic (hold Shoot to power up, release to strike!)
    if (input.shootPressed) {
      this.isCharging = true;
      this.chargeHeldTime = 0;
    }
    if (this.isCharging && input.shootHeld) {
      this.chargeHeldTime = Math.min(CHARGE_FULL_TIME, this.chargeHeldTime + dt);
      p.chargeRatio = this.chargeHeldTime / CHARGE_FULL_TIME;
    }
    if (input.shootReleased && this.isCharging) {
      const pwr = clamp(this.chargeHeldTime / CHARGE_FULL_TIME, 0.28, 1.0);
      this.isCharging = false;
      this.chargeHeldTime = 0;
      p.chargeRatio = 0;

      if (hasBall || (this.ball.owner === -1 && dist2(p.x, p.z, this.ball.x, this.ball.z) < AERIAL_REACH && this.ball.y < AERIAL_MAX_Y)) {
        // Choose shot flavor from ball height, stick lateral curve, & charge
        const curve = clamp(input.moveZ * (pwr > 0.72 ? 1.15 : 0.75), -1.2, 1.2);
        let kind: ShotKind = pwr > 0.78 ? 'power' : 'placed';
        if (this.ball.y > 1.35) kind = 'header';
        else if (this.ball.y > AERIAL_MIN_Y) kind = pwr > 0.85 ? 'bicycle' : 'volley';
        else if (pwr > 0.92 && Math.abs(curve) < 0.2) kind = 'knuckle';
        this.executeShot(p, dirX, dirZ, pwr, curve, kind);
      } else if (!hasBall && this.ball.owner >= 0) {
        // Defending with Shoot = aggressive slide/tackle
        this.executeTackle(p, pwr > 0.55);
      } else {
        this.bufferAction(p, 'shoot', dirX, dirZ);
      }
    }

    if (input.passPressed) {
      if (hasBall || (this.ball.owner === -1 && dist2(p.x, p.z, this.ball.x, this.ball.z) < 1.2 && this.ball.y < 1.2)) {
        this.executePass(p, dirX, dirZ, 0.72);
      } else {
        this.bufferAction(p, 'pass', dirX, dirZ);
      }
    }

    if (input.lobPressed) {
      if (hasBall || (this.ball.owner === -1 && dist2(p.x, p.z, this.ball.x, this.ball.z) < 1.2)) {
        this.executeLob(p, dirX, dirZ, 0.82);
      } else {
        this.bufferAction(p, 'lob', dirX, dirZ);
      }
    }

    if (input.skillPressed) {
      if (hasBall) {
        this.executeSkillMove(p, input.skillSwipeX || dirX, input.skillSwipeZ || dirZ);
      } else {
        this.executeTackle(p, false);
      }
    }

    if (input.tacklePressed) {
      if (!hasBall) {
        this.executeTackle(p, input.sprint);
      } else {
        this.executeSkillMove(p, dirX, dirZ);
      }
    }
  }

  private bufferAction(p: PlayerSimState, action: BufferedAction, dirX: number, dirZ: number): void {
    p.bufferedAction = action;
    p.bufferedTimer = INPUT_BUFFER_TIME;
    p.bufferedDirX = dirX;
    p.bufferedDirZ = dirZ;
  }

  private executePass(p: PlayerSimState, dirX: number, dirZ: number, power: number): void {
    // Smart pass assist: find teammate roughly in desired cone
    let [nx, nz] = normalize2(dirX, dirZ);
    if (nx === 0 && nz === 0) {
      nx = p.facingX;
      nz = p.facingZ;
    }

    let bestMate: PlayerSimState | null = null;
    let bestScore = -1;
    for (const m of this.players) {
      if (m.team !== p.team || m.index === p.index) continue;
      const dx = m.x - p.x;
      const dz = m.z - p.z;
      const d = Math.hypot(dx, dz);
      if (d < 1.5 || d > 22) continue;
      const align = (dx * nx + dz * nz) / d;
      if (align > 0.38) {
        const sc = align * 1.4 - d * 0.03;
        if (sc > bestScore) {
          bestScore = sc;
          bestMate = m;
        }
      }
    }

    if (bestMate) {
      // Lead target gently along velocity (through ball feel)
      const leadX = bestMate.x + bestMate.vx * 0.28 - p.x;
      const leadZ = bestMate.z + bestMate.vz * 0.28 - p.z;
      [nx, nz] = normalize2(leadX, leadZ);
      power = clamp(Math.hypot(leadX, leadZ) / 14.5, 0.45, 0.92);
    }

    const spread = (this.rng.next() - 0.5) * 0.06 * passSpreadMul(p.data.ratings);
    const cos = Math.cos(spread);
    const sin = Math.sin(spread);
    const fx = nx * cos - nz * sin;
    const fz = nx * sin + nz * cos;
    const spd = (10.5 + power * 8.2) * passPowerMul(p.data.ratings);

    p.state = 'kick';
    p.stateTimer = 0.2;
    p.kickWindup = 0.04;
    p.facingX = fx;
    p.facingZ = fz;
    p.shoutTimer = 0.3;
    p.pendingShot = { vx: fx * spd, vy: 0.45, vz: fz * spd, sx: 0, sy: 0, sz: 0, kind: 'pass', power };
    this.stats.passes[p.team]++;
    if (p.isHuman && this.rng.chance(0.45)) {
      this.bus.emit('callout', { key: 'callout_passi', x: p.x, z: p.z });
    }
  }

  private executeLob(p: PlayerSimState, dirX: number, dirZ: number, power: number): void {
    let [nx, nz] = normalize2(dirX, dirZ);
    if (nx === 0 && nz === 0) {
      nx = p.facingX;
      nz = p.facingZ;
    }
    const spd = (9.0 + power * 6.5) * passPowerMul(p.data.ratings);
    p.state = 'kick';
    p.stateTimer = 0.24;
    p.kickWindup = 0.05;
    p.facingX = nx;
    p.facingZ = nz;
    p.pendingShot = { vx: nx * spd, vy: 5.8 + power * 2.8, vz: nz * spd, sx: 0, sy: 1.5, sz: 0, kind: 'chip', power };
    this.stats.passes[p.team]++;
  }

  private executeShot(
    p: PlayerSimState,
    dirX: number,
    dirZ: number,
    power: number,
    curve: number,
    kind: ShotKind
  ): void {
    let [nx, nz] = normalize2(dirX, dirZ);
    if (nx === 0 && nz === 0) {
      nx = p.team === 0 ? 1 : -1;
      nz = 0;
    }

    // Light goal assist when shooting roughly forward toward opponent stones
    const attackDir = p.team === 0 ? 1 : -1;
    if (nx * attackDir > 0.45) {
      const targetZ = clamp(nz * this.map.goalHalfW * 1.45, -this.map.goalHalfW + 0.15, this.map.goalHalfW - 0.15);
      const gx = attackDir * this.map.pitchHalfX - p.x;
      const gz = targetZ - p.z;
      const [gnx, gnz] = normalize2(gx, gz);
      nx = nx * 0.52 + gnx * 0.48;
      nz = nz * 0.52 + gnz * 0.48;
      [nx, nz] = normalize2(nx, nz);
    }

    const spread = (this.rng.next() - 0.5) * 0.12 * shotSpreadMul(p.data.ratings) * (0.6 + 0.6 * power);
    const fx = nx * Math.cos(spread) - nz * Math.sin(spread);
    const fz = nx * Math.sin(spread) + nz * Math.cos(spread);

    const varSpec = BALL_VARIANTS[this.config.ballVariant];
    const baseSpd = (kind === 'chip' ? 12.5 : kind === 'placed' ? 16.5 : 18.0) + power * 10.5;
    const spd = baseSpd * shotPowerMul(p.data.ratings) * varSpec.powerMul;
    const lift = kind === 'chip' ? 6.6 : kind === 'volley' || kind === 'bicycle' ? 2.6 + power * 2.2 : 1.15 + power * 2.6;
    const spinY = kind === 'knuckle' ? (this.rng.next() - 0.5) * 1.4 : curve * (5.2 + power * 4.5);

    p.state = 'kick';
    p.stateTimer = 0.28;
    p.kickWindup = kind === 'volley' || kind === 'bicycle' ? 0.02 : 0.06;
    p.facingX = fx;
    p.facingZ = fz;
    p.shoutTimer = 0.45;
    p.shots++;
    this.stats.shots[p.team]++;
    if (Math.abs(fz) < 0.65 && fx * attackDir > 0.5) this.stats.onTarget[p.team]++;

    p.pendingShot = { vx: fx * spd, vy: lift, vz: fz * spd, sx: 0, sy: spinY, sz: kind === 'knuckle' ? 2.4 : 0, kind, power };
  }

  private releasePendingShot(p: PlayerSimState): void {
    const ps = p.pendingShot;
    p.pendingShot = null;
    if (!ps) return;
    this.launchBall(p, ps.vx, ps.vz, 1, ps.vy, ps.sy, ps.kind, ps.sz, ps.power);
  }

  private launchBall(
    p: PlayerSimState,
    vxOrDirX: number,
    vzOrDirZ: number,
    speedMul: number,
    vy: number,
    spinY: number,
    kind: ShotKind,
    spinZ = 0,
    power = 0.75
  ): void {
    const wasFirstTime = this.ball.owner === -1;
    this.ball.prevTouch = this.ball.lastTouch;
    this.ball.prevTouchTeam = this.ball.lastTouchTeam;
    this.ball.lastTouch = p.index;
    this.ball.lastTouchTeam = p.team;
    this.ball.lastTouchFirstTime = wasFirstTime;
    this.ball.lastTouchWall = false;
    this.ball.owner = -1;
    this.ball.vx = vxOrDirX * speedMul;
    this.ball.vz = vzOrDirZ * speedMul;
    this.ball.vy = vy;
    this.ball.spinX = 0;
    this.ball.spinY = spinY;
    this.ball.spinZ = spinZ;
    this.ball.shotId++;
    this.ball.lastShotPower = power;
    p.touchCooldown = TOUCH_COOLDOWN;
    p.lastTouchWasPass = kind === 'pass' || kind === 'through';

    this.bus.emit('kick', {
      power,
      kind,
      x: this.ball.x,
      z: this.ball.z,
      scuffed: this.rng.chance(0.18),
    });
  }

  private executeSkillMove(p: PlayerSimState, dirX: number, dirZ: number): void {
    const moves: SkillMoveType[] = ['stepover', 'dragback', 'roulette', 'feint_l', 'feint_r'];
    const move = this.rng.pick(moves);
    p.state = 'skill';
    p.stateTimer = SKILL_DURATION;
    p.skillMove = move;
    const [nx, nz] = normalize2(dirX, dirZ);
    const fx = nx || p.facingX;
    const fz = nz || p.facingZ;
    p.vx = fx * 8.2;
    p.vz = fz * 8.2;
    p.facingX = fx;
    p.facingZ = fz;
    p.stealGuard = 0.42;

    // Detect nutmeg (tunnel!) if an opponent stands right in front within 1.45m
    let nutmeg = false;
    for (const o of this.players) {
      if (o.team === p.team) continue;
      const d = dist2(p.x, p.z, o.x, o.z);
      if (d < 1.55) {
        nutmeg = true;
        p.nutmegs++;
        this.stats.nutmegs[p.team]++;
        o.state = 'fall';
        o.stateTimer = 0.45;
        if (this.config.mode === 'skills' && this.config.skillChallengeId === 'nutmeg') {
          this.skillScore++;
        }
        this.pushBanner('OLE! NUTMEG!', 'skill', p.data.appearance.name, 1.4);
        break;
      }
    }
    this.bus.emit('skillMove', { x: p.x, z: p.z, move, nutmeg });
  }

  private executeTackle(p: PlayerSimState, slide: boolean): void {
    if (p.state !== 'run' && p.state !== 'hold') return;
    p.state = slide ? 'slide' : 'tackle';
    p.stateTimer = slide ? SLIDE_DURATION : STAND_TACKLE_DURATION;
    this.stats.tackles[p.team]++;
    p.tackles++;
    // Aim gently toward ball
    const dx = this.ball.x - p.x;
    const dz = this.ball.z - p.z;
    const [nx, nz] = normalize2(dx, dz);
    if (nx !== 0 || nz !== 0) {
      p.facingX = nx;
      p.facingZ = nz;
    }
    this.bus.emit('tackle', { slide, x: p.x, z: p.z, won: false });
  }

  private checkStandTackleHit(tackler: PlayerSimState): void {
    const reach = STEAL_DIST * tackleReachMul(tackler.data.ratings);
    if (this.ball.owner >= 0 && this.ball.owner !== tackler.index) {
      const victim = this.players[this.ball.owner];
      if (!victim || victim.team === tackler.team || victim.stealGuard > 0) return;
      if (dist2(tackler.x, tackler.z, victim.x, victim.z) <= reach) {
        this.ball.owner = tackler.index;
        this.ball.lastTouch = tackler.index;
        this.ball.lastTouchTeam = tackler.team;
        tackler.stealGuard = 0.45;
        victim.state = 'fall';
        victim.stateTimer = 0.35;
        this.bus.emit('tackle', { slide: false, x: tackler.x, z: tackler.z, won: true });
      }
    }
  }

  private checkSlideHit(tackler: PlayerSimState): void {
    const reach = (STEAL_DIST + 0.32) * tackleReachMul(tackler.data.ratings);
    if (this.ball.owner >= 0 && this.ball.owner !== tackler.index) {
      const victim = this.players[this.ball.owner];
      if (!victim || victim.team === tackler.team) return;
      if (dist2(tackler.x, tackler.z, victim.x, victim.z) <= reach) {
        // Knock ball free & send victim stumbling
        this.ball.owner = -1;
        this.ball.vx = tackler.facingX * 7.5;
        this.ball.vz = tackler.facingZ * 7.5;
        this.ball.lastTouch = tackler.index;
        this.ball.lastTouchTeam = tackler.team;
        victim.state = 'fall';
        victim.stateTimer = FALL_DURATION;
        this.bus.emit('fall', { x: victim.x, z: victim.z, intensity: 1.0 });
        this.bus.emit('tackle', { slide: true, x: tackler.x, z: tackler.z, won: true });

        // Iconic street disputed foul mini-event!
        if (this.config.rules.disputedFouls && this.phase === 'playing' && this.rng.chance(0.28)) {
          this.phase = 'foul_argue';
          this.phaseTimer = FOUL_ARGUE_DURATION;
          victim.state = 'argue';
          tackler.state = 'argue';
          this.bus.emit('foulArgue', { x: victim.x, z: victim.z, phraseKey: 'callout_faute' });
        }
      }
    }
  }

  private handleBallOwnershipAndDuels(dt: number): void {
    if (this.ball.owner >= 0) {
      // Passive shoulder-to-shoulder contest
      const carrier = this.players[this.ball.owner];
      if (!carrier) {
        this.ball.owner = -1;
        return;
      }
      for (const o of this.players) {
        if (o.team === carrier.team || o.touchCooldown > 0 || o.state === 'fall' || o.state === 'getup') continue;
        if (carrier.stealGuard > 0) continue;
        const d = dist2(o.x, o.z, carrier.x, carrier.z);
        if (d < STEAL_DIST) {
          const rate = STEAL_BASE_RATE * duelRate(o.data.ratings, carrier.data.ratings);
          if (this.rng.chance(rate * dt)) {
            this.ball.owner = o.index;
            this.ball.lastTouch = o.index;
            this.ball.lastTouchTeam = o.team;
            o.stealGuard = 0.55;
            carrier.touchCooldown = 0.38;
          }
        }
      }
      return;
    }

    // Loose ball claim / goalkeeper save check
    for (const p of this.players) {
      if (p.touchCooldown > 0 || p.state === 'fall' || p.state === 'getup') continue;
      const isGk = p.slot === 0 && !this.config.rules.noKeeper;
      const reach = isGk && p.state === 'dive' ? 1.15 : isGk ? 0.92 : CONTROL_DIST;
      const maxH = isGk ? 1.85 : CONTROL_MAX_Y;
      const d = dist2(p.x, p.z, this.ball.x, this.ball.z);
      if (d <= reach && this.ball.y <= maxH) {
        const ballSpeed = Math.hypot(this.ball.vx, this.ball.vz);

        // Hard shot parry by keeper
        if (isGk && ballSpeed > 11.5) {
          p.saves++;
          this.stats.saves[p.team]++;
          const deflectDir = p.team === 0 ? 1 : -1;
          this.ball.vx = deflectDir * (5.5 + this.rng.range(0, 4));
          this.ball.vz += (this.ball.z - p.z) * 5.2;
          this.ball.vy = 2.4;
          this.ball.lastTouch = p.index;
          this.ball.lastTouchTeam = p.team;
          p.touchCooldown = 0.35;
          this.bus.emit('save', { x: this.ball.x, y: this.ball.y, z: this.ball.z, power: ballSpeed / 25 });
          this.pushBanner('WHAT A SAVE!', 'save', p.data.appearance.name, 1.3);
          return;
        }

        // Wall-pass assist credit!
        if (this.ball.lastTouchWall && this.ball.lastTouchTeam === p.team && this.ball.lastTouch !== p.index) {
          p.wallPasses++;
          this.stats.wallPasses[p.team]++;
          if (this.config.mode === 'skills' && this.config.skillChallengeId === 'wall_pass') {
            this.skillScore++;
          }
        }

        this.ball.prevTouch = this.ball.lastTouch;
        this.ball.prevTouchTeam = this.ball.lastTouchTeam;
        this.ball.owner = p.index;
        this.ball.lastTouch = p.index;
        this.ball.lastTouchTeam = p.team;
        this.ball.lastTouchWall = false;
        this.ball.vx = 0;
        this.ball.vy = 0;
        this.ball.vz = 0;
        p.stealGuard = 0.25;
        return;
      }
    }
  }

  private processBallEvents(): void {
    for (let i = 0; i < this.ballEvents.length; i++) {
      const ev = this.ballEvents[i];
      if (ev.type === 'bounce') {
        this.bus.emit('bounce', { surface: ev.surface ?? 'asphalt', speed: ev.speed, x: ev.x, y: ev.y, z: ev.z });
      } else if (ev.type === 'wall' || ev.type === 'car') {
        this.bus.emit('wallHit', { speed: ev.speed, x: ev.x, y: ev.y, z: ev.z, kind: ev.kind ?? (ev.type === 'car' ? 'car' : 'wall') });
      } else if (ev.type === 'post') {
        this.bus.emit('postHit', { speed: ev.speed, x: ev.x, y: ev.y, z: ev.z, metal: this.config.goalStyle === 'bricks' });
      } else if (ev.type === 'lost' && this.phase === 'playing') {
        this.phase = 'ball_fetch';
        this.phaseTimer = BALL_FETCH_DURATION;
        this.bus.emit('ballFetch', { x: ev.x, z: ev.z });
      } else if (ev.type === 'goal' && ev.goalSide) {
        this.handleGoalScored(ev.goalSide);
        return;
      }
    }
  }

  private handleGoalScored(goalSide: -1 | 1): void {
    // Ball in +X goal means team 0 (home) scored; in -X goal means team 1 (away) scored.
    const scoringTeam: TeamSide = goalSide === 1 ? 0 : 1;

    // House rule check: 1-touch goals only!
    if (this.config.rules.oneTouchOnly && !this.ball.lastTouchFirstTime) {
      this.pushBanner('1-TOUCH ONLY!', 'rule', 'Does not count!', 1.5);
      this.resetBall(goalSide * (this.map.pitchHalfX - 3.5), 0);
      return;
    }

    if (this.config.mode === 'skills') {
      if (this.config.skillChallengeId === 'target_shot') {
        this.skillScore++;
        this.skillTargetZ = this.rng.range(-this.map.goalHalfW + 0.4, this.map.goalHalfW - 0.4);
        this.pushBanner('TARGET HIT!', 'skill', `${this.skillScore}/${this.skillTarget}`, 1.1);
      }
      this.resetBall(2.8, 0);
      return;
    }

    this.score[scoringTeam]++;
    const scorer = this.ball.lastTouch >= 0 ? this.players[this.ball.lastTouch] : null;
    const ownGoal = scorer ? scorer.team !== scoringTeam : false;
    if (scorer && !ownGoal) scorer.goals++;

    const assist =
      this.ball.prevTouch >= 0 &&
      this.ball.prevTouch !== this.ball.lastTouch &&
      this.ball.prevTouchTeam === scoringTeam
        ? this.players[this.ball.prevTouch]
        : null;
    if (assist) assist.assists++;

    const entry: GoalLogEntry = {
      team: scoringTeam,
      scorerIndex: scorer?.index ?? -1,
      scorerName: scorer?.data.appearance.name ?? 'STREET',
      scorerNumber: scorer?.data.appearance.number ?? 10,
      assistName: assist?.data.appearance.name ?? null,
      timeSecs: this.elapsedSecs,
      ownGoal,
      kind: this.ball.lastShotPower > 0.78 ? 'power' : 'placed',
      viaWall: this.ball.lastTouchWall,
      speedKmh: Math.round(Math.hypot(this.ball.vx, this.ball.vy, this.ball.vz) * 3.6),
    };
    this.goalsLog.push(entry);

    // Freeze replay snapshot from ring buffer
    this.replaySnapshot = this.exportReplayFrames();

    // Put scoring team in celebration pose
    for (const p of this.players) {
      p.vx = 0;
      p.vz = 0;
      if (p.team === scoringTeam) {
        p.state = 'celebrate';
        p.celebration = p.isHuman ? this.activeCelebration : this.rng.pick(['fist_pump', 'jump_spin', 'airplane', 'knee_slide']);
      }
    }

    this.kickoffTeam = scoringTeam === 0 ? 1 : 0;
    this.phase = 'goal';
    this.phaseTimer = GOAL_CELEBRATE_DURATION;
    this.bus.emit('goal', { entry });
  }

  private checkSkillsProgress(): void {
    if (this.config.skillChallengeId === 'juggling' && this.ball.y > 0.4 && this.ball.vy > 1.2 && this.ball.owner === -1 && this.ball.lastTouchTeam === 0) {
      if (this.tickCount % 25 === 0) {
        this.skillScore++;
      }
    }
    if (this.skillScore >= this.skillTarget) {
      this.phase = 'ended';
      this.bus.emit('matchEnd', { score: [this.skillScore, this.skillTarget], won: true });
    }
  }

  private checkPostGoalTransition(): void {
    const goalLimitReached = this.config.goalLimit > 0 && (this.score[0] >= this.config.goalLimit || this.score[1] >= this.config.goalLimit);
    const goldenDone = this.config.rules.nextGoalWins && (this.score[0] !== this.score[1]);
    const timeUp = this.config.durationSecs > 0 && this.clockSecs <= 0;

    if (goalLimitReached || goldenDone || timeUp) {
      this.finishMatch();
      return;
    }

    this.resetPositions(this.kickoffTeam);
    this.phase = 'kickoff';
    this.phaseTimer = KICKOFF_DURATION;
  }

  private finishMatch(): void {
    this.phase = 'ended';
    if (this.config.rules.whistleAudio) this.bus.emit('whistle', { end: true });
    this.bus.emit('matchEnd', { score: [this.score[0], this.score[1]], won: this.score[0] > this.score[1] });
  }

  switchHumanPlayer(): void {
    const candidates = this.players.filter((p) => p.team === 0 && p.index !== this.humanIndex && (this.config.rules.noKeeper || p.slot !== 0));
    if (candidates.length === 0) return;

    candidates.sort((a, b) => dist2(a.x, a.z, this.ball.x, this.ball.z) - dist2(b.x, b.z, this.ball.x, this.ball.z));
    const prev = this.players[this.humanIndex];
    if (prev) prev.isHuman = false;
    candidates[0].isHuman = true;
    this.humanIndex = candidates[0].index;
    this.switchCooldown = SWITCH_COOLDOWN;
  }

  private recordReplayFrame(): void {
    const frame: ReplayFrame = {
      ball: { x: this.ball.x, y: this.ball.y, z: this.ball.z, rx: this.ball.rollAngleX, rz: this.ball.rollAngleZ },
      players: this.players.map((p) => ({
        x: p.x,
        y: p.y,
        z: p.z,
        fx: p.facingX,
        fz: p.facingZ,
        state: p.state,
        lean: p.lean,
        phase: p.animPhase,
        diveSide: p.diveSide,
        diveHigh: p.diveHigh,
      })),
      traffic: { active: this.traffic.active, x: this.traffic.x, z: this.traffic.z, dir: this.traffic.dir },
    };
    if (this.replayBuffer.length < REPLAY_BUFFER_FRAMES) {
      this.replayBuffer.push(frame);
    } else {
      this.replayBuffer[this.replayCursor] = frame;
      this.replayCursor = (this.replayCursor + 1) % REPLAY_BUFFER_FRAMES;
    }
  }

  private exportReplayFrames(): ReplayFrame[] {
    if (this.replayBuffer.length < REPLAY_BUFFER_FRAMES) {
      return this.replayBuffer.slice(-160);
    }
    const ordered: ReplayFrame[] = [];
    for (let i = 0; i < 160; i++) {
      const idx = (this.replayCursor - 160 + i + REPLAY_BUFFER_FRAMES) % REPLAY_BUFFER_FRAMES;
      ordered.push(this.replayBuffer[idx]);
    }
    return ordered;
  }

  getReplayFrame(): ReplayFrame | null {
    if (this.replaySnapshot.length === 0) return null;
    const t = clamp(this.replayPlayTime / REPLAY_DURATION, 0, 0.999);
    const idx = Math.floor(t * this.replaySnapshot.length);
    return this.replaySnapshot[idx] ?? null;
  }

  getHudSnapshot(muted: boolean, paused: boolean): HudSnapshot {
    const human = this.players[this.humanIndex];
    const hasBall = this.ball.owner === this.humanIndex;
    let ctx: HudSnapshot['contextAction'] = 'none';
    if (this.ball.owner === -1 && human && dist2(human.x, human.z, this.ball.x, this.ball.z) < 2.2) {
      if (this.ball.y > 1.35) ctx = 'header';
      else if (this.ball.y > AERIAL_MIN_Y) ctx = 'volley';
    } else if (!hasBall) {
      ctx = 'tackle';
    } else if (human && Math.abs(human.z) > this.map.pitchHalfZ * 0.65) {
      ctx = 'cross';
    }

    const ruleBadge = this.config.rules.oneTouchOnly
      ? '1-TOUCH'
      : this.config.rules.noKeeper
      ? 'NO GK'
      : this.config.rules.nextGoalWins
      ? 'GOLDEN'
      : this.config.rules.rushKeeper
      ? 'VOLANT'
      : '';

    return {
      phase: this.phase,
      mode: this.config.mode,
      score: [this.score[0], this.score[1]],
      clockSecs: this.clockSecs,
      elapsedSecs: this.elapsedSecs,
      goalLimit: this.config.goalLimit,
      homeName: this.teams[0].name,
      homeAbbr: this.teams[0].abbr,
      homeColor: this.teams[0].crestColor,
      awayName: this.teams[1].name,
      awayAbbr: this.teams[1].abbr,
      awayColor: this.teams[1].crestColor,
      chargeRatio: this.isCharging ? clamp(this.chargeHeldTime / CHARGE_FULL_TIME, 0, 1) : 0,
      isCharging: this.isCharging,
      stamina: human?.stamina ?? 1,
      humanHasBall: hasBall,
      contextAction: ctx,
      activeRuleBadge: ruleBadge,
      banner: this.lastBanner,
      lastGoal: this.goalsLog[this.goalsLog.length - 1] ?? null,
      replayProgress: this.phase === 'replay' ? clamp(this.replayPlayTime / REPLAY_DURATION, 0, 1) : 0,
      subtitle: this.subtitleText,
      winStreak: this.winStreak,
      penaltyScore: this.config.mode === 'penalty' ? [this.penaltyHistory[0], this.penaltyHistory[1]] : undefined,
      penaltyRound: this.config.mode === 'penalty' ? this.penaltyRound + 1 : undefined,
      skillScore: this.config.mode === 'skills' ? this.skillScore : undefined,
      skillTarget: this.config.mode === 'skills' ? this.skillTarget : undefined,
      skillLabel: this.config.skillChallengeId,
      muted,
      paused,
    };
  }
}
