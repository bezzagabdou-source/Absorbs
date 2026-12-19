import * as THREE from 'three';
import { BallPhysics } from './BallPhysics.js';
import { DribblingSystem } from './Dribbling.js';
import { FootballAI, createPlayers } from './AI.js';
import { GoalkeeperSystem } from './Goalkeeper.js';
import { RagdollSystem } from './Ragdoll.js';
import { ShootingSystem } from './Shooting.js';
import { DRIBBLING, FIELD, FORMATION, MOVEMENT, PHYSICS } from './config.js';
import { clamp, dampAngle, distance2D, seededRandom } from './utils.js';

const _velocityDelta = new THREE.Vector3();
const _target = new THREE.Vector3();
const _forward = new THREE.Vector3();
const _push = new THREE.Vector3();
const _separation = new THREE.Vector3();
const _right = new THREE.Vector3();

const emptyInput = () => ({ moveX: 0, moveZ: 0, sprint: false, chip: false });
const freshStats = () => ([0, 1].map(() => ({ possession: 0, shots: 0, passes: 0, tackles: 0, fouls: 0, saves: 0 })));

/** Authoritative match simulation. Render frames only sample this fixed-step world. */
export class Match {
  constructor(options = {}) {
    this.random = options.random || seededRandom(options.seed ?? 0x40D17);
    this.ball = new BallPhysics();
    this.players = createPlayers(this.random);
    this.shooting = options.shooting || new ShootingSystem(this.random);
    this.dribbling = new DribblingSystem(this.random);
    this.goalkeeper = new GoalkeeperSystem(options.goalkeeperRandom || (options.random
      ? this.random
      : seededRandom(((options.seed ?? 0x40D17) ^ 0x4B454550) >>> 0)));
    this.ragdoll = new RagdollSystem();
    this.ai = new FootballAI();
    this.userTeam = 0;
    this.controlledId = 4;
    this.mode = 'demo';
    this.state = 'demo';
    this.time = 0;
    this.elapsed = 0;
    this.duration = Infinity;
    this.countdown = 0;
    this.score = [0, 0];
    this.stats = freshStats();
    this.events = [];
    this.input = emptyInput();
    this.ballOwner = null;
    this.possessionTeam = 0;
    this.goalPayload = null;
    this.freeKickTimer = 0;
    this.pendingRestart = null;
    this.ball.onBounce = (strength, position) => this.emit({ type: 'bounce', strength, position });
    this.ball.onNet = (position, strength) => this.emit({ type: 'net', position, strength });
    this.resetPositions(0);
  }

  emit(event) {
    this.events.push(event);
    if (this.events.length > 128) this.events.splice(0, this.events.length - 128);
  }

  drainEvents() {
    return this.events.splice(0, this.events.length);
  }

  start({ mode = 'match', userTeam = 0, minutes = 3 } = {}) {
    this.mode = mode;
    this.userTeam = userTeam;
    this.duration = mode === 'training' ? Infinity : Math.max(0.25, minutes * 60);
    this.time = 0;
    this.elapsed = 0;
    this.score = [0, 0];
    this.stats = freshStats();
    this.goalPayload = null;
    this.freeKickTimer = 0;
    this.pendingRestart = null;
    for (const player of this.players) {
      player.action = null;
      player.charge = null;
      player.fall = 0;
      player.recovering = 0;
      player.stamina = 1;
      player.matchGoals = 0;
      player.idleTime = 0;
      player.velocity.set(0, 0, 0);
      player.diveHeight = 0;
      player.balance = 1;
      player.firstTouch = 0;
      player.heavyTouch = 0;
      player.feintGrace = 0;
      player.readyCrouch = 0;
      player.keeperState = { decision: 0, distribute: 0, lastSave: -10, reactionRemaining: 0, threatActive: false };
    }
    this.resetPositions(userTeam);
    this.state = 'countdown';
    this.countdown = mode === 'training' ? 1.2 : 2.6;
    this.emit({ type: 'matchStart', mode, userTeam });
  }

  startDemo() {
    this.mode = 'demo';
    this.state = 'demo';
    this.duration = Infinity;
    this.time = 0;
    this.elapsed = 0;
    this.score = [0, 0];
    this.stats = freshStats();
    this.pendingRestart = null;
    this.resetPositions(this.random() > 0.5 ? 0 : 1);
    this.controlledId = null;
  }

  resetPositions(kickoffTeam = 0) {
    this.pendingRestart = null;
    this.freeKickTimer = 0;
    for (const player of this.players) {
      const slot = FORMATION[player.index];
      const side = player.team === 0 ? 1 : -1;
      player.position.set(slot.x * side, 0, slot.z * side);
      player.velocity.set(0, 0, 0);
      player.desired.set(0, 0, 0);
      player.facing = player.team === 0 ? 0 : Math.PI;
      player.idleTime = 0;
      player.action = null;
      player.charge = null;
      player.fall = 0;
      player.recovering = 0;
      player.diveHeight = 0;
      player.balance = 1;
      player.firstTouch = 0;
      player.heavyTouch = 0;
      player.feintGrace = 0;
      player.readyCrouch = 0;
      player.keeperState = { decision: 0, distribute: 0, lastSave: -10, reactionRemaining: 0, threatActive: false };
    }
    // Give the kickoff team a little central advantage without overlapping players.
    const striker = this.players.find((p) => p.team === kickoffTeam && p.role === 'FWD');
    if (striker) striker.position.set(0, 0, kickoffTeam === 0 ? -1.2 : 1.2);
    this.ball.reset(0, 0);
    this.ballOwner = null;
    this.possessionTeam = kickoffTeam;
    this.input = emptyInput();
    const currentControl = this.controlledPlayer;
    if (!currentControl || currentControl.team !== this.userTeam) {
      this.controlledId = this.nearestOutfield(this.userTeam, this.ball.position)?.id ?? null;
    }
  }

  nearestOutfield(team, position) {
    let result = null;
    let best = Infinity;
    for (const player of this.players) {
      if (player.team !== team || player.role === 'GK') continue;
      const d = distance2D(player.position, position);
      if (d < best) { best = d; result = player; }
    }
    return result;
  }

  get controlledPlayer() {
    return this.players.find((player) => player.id === this.controlledId) || null;
  }

  switchControlled() {
    const candidates = this.players
      .filter((player) => player.team === this.userTeam && player.role !== 'GK')
      .sort((a, b) => distance2D(a.position, this.ball.position) - distance2D(b.position, this.ball.position));
    if (!candidates.length) return;
    const index = candidates.findIndex((player) => player.id === this.controlledId);
    this.controlledId = candidates[(index + 1 + candidates.length) % candidates.length].id;
    this.emit({ type: 'switch', player: this.controlledPlayer });
  }

  handleInput(input) {
    this.input = { ...emptyInput(), ...input };
    if (this.state !== 'playing') return;
    const player = this.controlledPlayer;
    if (!player) return;
    if (input.switchPressed) this.switchControlled();
    if (input.passPressed && !player.action && player.fall <= 0) {
      this.shooting.start(player, input.chip ? 'chip' : 'pass', { power: 0.58, aimX: input.moveX, aimZ: input.moveZ });
    }
    if (input.chipPressed && !player.action && player.fall <= 0) {
      this.shooting.start(player, 'chip', { power: 0.65, aimX: input.moveX, aimZ: input.moveZ });
    }
    if (input.feintPressed && !player.action && player.fall <= 0 && player.recovering <= 0) {
      this.shooting.start(player, 'feint', { aimX: input.moveX, aimZ: input.moveZ, power: 0.4 });
    }
    if (input.shootPressed) this.shooting.beginCharge(player);
    if (input.shootReleased) this.shooting.releaseCharge(player, this.input);
    if (input.tacklePressed && !player.action && player.fall <= 0) {
      this.shooting.start(player, 'tackle', { power: 0.8, aimX: input.moveX, aimZ: input.moveZ });
      this.stats[player.team].tackles += 1;
    }
  }

  fixedUpdate(dt) {
    if (dt <= 0) return;
    this.time += dt;
    if (this.state === 'countdown') {
      this.countdown -= dt;
      if (this.countdown <= 0) {
        this.state = 'playing';
        this.emit({ type: 'kickoff', team: this.possessionTeam });
      }
      return;
    }
    if (this.state !== 'playing' && this.state !== 'demo') return;

    if (this.state === 'playing') {
      this.elapsed += dt;
      this.freeKickTimer = Math.max(0, this.freeKickTimer - dt);
    }
    if (this.pendingRestart) {
      this._updatePendingRestart(dt);
      return;
    }
    this.ai.update(this, dt, this.state === 'playing' ? this.controlledId : null);
    this.shooting.update(dt, this);
    for (const player of this.players) {
      this.ragdoll.update(player, dt);
      player.recovering = Math.max(0, player.recovering - dt);
      player.touchCooldown -= dt;
      player.feintGrace = Math.max(0, (player.feintGrace || 0) - dt);
      player.balance = Math.min(1, (player.balance ?? 1) + dt * 0.55);
    }
    this._integratePlayers(dt);
    this._updatePossession(dt);
    this.ball.step(dt, (event) => this._ballEvent(event));
    this._updatePossession(dt);

    if (this.state === 'playing') {
      const team = this.possessionTeam;
      if (team === 0 || team === 1) this.stats[team].possession += dt;
      if (Number.isFinite(this.duration) && this.elapsed >= this.duration) this._fulltime();
    }
  }

  _integratePlayers(dt) {
    for (const player of this.players) {
      const action = player.action;
      const actionSlow = action && !['dive', 'celebration', 'tackle'].includes(action.type)
        ? (action.type === 'feint' ? 0.88 : 0.58)
        : 1;
      if (player.fall > 0 || player.recovering > 0) player.desired.set(0, 0, 0);
      else {
        // Short-range steering separates bodies before hard capsule contact.
        _separation.set(0, 0, 0);
        for (const other of this.players) {
          if (other === player) continue;
          const distance = distance2D(player.position, other.position);
          if (distance <= 0.0001 || distance >= MOVEMENT.separationRadius) continue;
          _push.copy(player.position).sub(other.position).setY(0).normalize();
          _separation.addScaledVector(_push, (1 - distance / MOVEMENT.separationRadius) * MOVEMENT.separationStrength);
        }
        player.desired.add(_separation);
      }

      if (action?.type === 'tackle' && !action.lungeApplied && action.time >= action.plantAt) {
        action.lungeApplied = true;
        _forward.set(Math.sin(player.facing), 0, Math.cos(player.facing));
        player.velocity.addScaledVector(_forward, MOVEMENT.lungeImpulse * (0.75 + action.power * 0.25));
      }

      _velocityDelta.copy(player.desired).multiplyScalar(actionSlow).sub(player.velocity);
      const accelerating = player.desired.lengthSq() > 0.01 && player.velocity.dot(player.desired) > 0;
      const baseRate = accelerating
        ? (player.desired.length() > MOVEMENT.runSpeed * 1.08 ? MOVEMENT.sprintAcceleration : MOVEMENT.acceleration)
        : MOVEMENT.deceleration;
      const fatigueScale = MOVEMENT.fatigueAcceleration + (1 - MOVEMENT.fatigueAcceleration) * clamp(player.stamina, 0, 1);
      const maxDelta = baseRate * fatigueScale * dt;
      if (_velocityDelta.length() > maxDelta) _velocityDelta.setLength(maxDelta);
      player.velocity.add(_velocityDelta);
      player.position.addScaledVector(player.velocity, dt);

      if (action?.type === 'feint') {
        const progress = clamp(action.time / action.duration, 0, 1);
        const wave = Math.sin(progress * Math.PI);
        _right.set(Math.cos(player.facing), 0, -Math.sin(player.facing));
        player.position.addScaledVector(_right, action.feintSide * wave * 1.35 * dt);
        action.bodyLean = action.feintSide * wave * 0.20;
      }
      player.position.x = clamp(player.position.x, -FIELD.halfWidth + 0.35, FIELD.halfWidth - 0.35);
      player.position.z = clamp(player.position.z, -FIELD.halfLength + 0.35, FIELD.halfLength - 0.35);
      if (player.action?.type !== 'dive') player.position.y = 0;
      const speed = Math.hypot(player.velocity.x, player.velocity.z);
      if (speed > 0.18 && player.role !== 'GK') {
        const targetAngle = Math.atan2(player.velocity.x, player.velocity.z);
        player.facing = dampAngle(player.facing, targetAngle, MOVEMENT.turnRate, dt);
      } else if (distance2D(player.position, this.ball.position) < 4) {
        player.facing = dampAngle(player.facing, Math.atan2(this.ball.position.x - player.position.x, this.ball.position.z - player.position.z), 4, dt);
      }
      if (speed > MOVEMENT.runSpeed * 1.08) player.stamina = Math.max(0, player.stamina - MOVEMENT.staminaDrain * dt * (speed / MOVEMENT.sprintSpeed));
      else player.stamina = Math.min(1, player.stamina + MOVEMENT.staminaRecovery * dt);
    }
    this._collidePlayers();
    for (const player of this.players) {
      player.position.x = clamp(player.position.x, -FIELD.halfWidth + 0.30, FIELD.halfWidth - 0.30);
      player.position.z = clamp(player.position.z, -FIELD.halfLength + 0.30, FIELD.halfLength - 0.30);
    }
  }

  _updatePendingRestart(dt) {
    const restart = this.pendingRestart;
    restart.time -= dt;
    this.ball.velocity.set(0, 0, 0);
    for (const player of this.players) {
      player.desired.set(0, 0, 0);
      player.velocity.multiplyScalar(Math.max(0, 1 - 8 * dt));
      this.ragdoll.update(player, dt);
      player.recovering = Math.max(0, player.recovering - dt);
      player.touchCooldown = Math.max(0, player.touchCooldown - dt);
    }
    if (restart.time > 0) return;

    // Reset formation for a readable arcade free kick, then place its taker
    // behind the ball. The fouled team retains possession; the tackler cannot
    // immediately capture it during the whistle delay.
    const { team, position, reason } = restart;
    this.pendingRestart = null;
    this.resetPositions(team);
    const x = clamp(position.x, -FIELD.halfWidth + 0.8, FIELD.halfWidth - 0.8);
    const z = clamp(position.z, -FIELD.halfLength + 0.8, FIELD.halfLength - 0.8);
    this.ball.reset(x, z);
    const taker = this.nearestOutfield(team, this.ball.position);
    if (taker) {
      const attack = team === 0 ? 1 : -1;
      taker.position.set(x, 0, clamp(z - attack * 0.72, -FIELD.halfLength + 0.4, FIELD.halfLength - 0.4));
      taker.fall = 0;
      taker.recovering = 0;
      this.ballOwner = taker;
    }
    this.possessionTeam = team;
    this.emit({ type: 'restart', reason, team, player: taker, position: this.ball.position.clone() });
  }

  _collidePlayers() {
    for (let i = 0; i < this.players.length; i += 1) {
      for (let j = i + 1; j < this.players.length; j += 1) {
        const a = this.players[i];
        const b = this.players[j];
        const distance = distance2D(a.position, b.position);
        const minimum = (a.radius || FIELD.playerRadius) + (b.radius || FIELD.playerRadius);
        if (distance < 1.05) {
          this._tackleContact(a, b);
          this._tackleContact(b, a);
        }
        if (distance >= minimum || distance < 0.0001) continue;
        _push.copy(a.position).sub(b.position).setY(0).normalize();
        const overlap = minimum - distance;
        const totalBulk = (a.bulk || 1) + (b.bulk || 1);
        // Lighter players yield more; bulk never changes the football mass.
        a.position.addScaledVector(_push, overlap * ((b.bulk || 1) / totalBulk));
        b.position.addScaledVector(_push, -overlap * ((a.bulk || 1) / totalBulk));
        // Equal-mass, inelastic normal impulse only while the players are
        // closing. The old per-frame speed impulse acted like a continuous
        // bulldozer at 120 Hz and could carry an opponent through the ball.
        const closing = _push.x * (a.velocity.x - b.velocity.x)
          + _push.z * (a.velocity.z - b.velocity.z);
        if (closing < 0) {
          const impulse = -closing * 0.5;
          a.velocity.addScaledVector(_push, impulse);
          b.velocity.addScaledVector(_push, -impulse);
        }
      }
    }
  }

  _tackleContact(tackler, victim) {
    const action = tackler.action;
    if (action?.type !== 'tackle' || action.tackleResolved || tackler.team === victim.team) return;
    if (action.time < action.contactAt || action.time > action.contactAt + 0.2) return;
    if (distance2D(tackler.position, victim.position) > 1.05) return;
    const ownsBall = this.ballOwner === victim || distance2D(victim.position, this.ball.position) < 0.85;
    if (!ownsBall) return;
    action.tackleResolved = true;
    const speed = Math.hypot(tackler.velocity.x, tackler.velocity.z);
    const victimForward = new THREE.Vector3(Math.sin(victim.facing), 0, Math.cos(victim.facing));
    const tackleDirection = new THREE.Vector3(Math.sin(tackler.facing), 0, Math.cos(tackler.facing));
    const fromBehind = victimForward.dot(tackleDirection) > 0.45;
    const foulChance = clamp(0.10 + speed * 0.045 + (fromBehind ? 0.24 : 0) + (1 - tackler.skill) * 0.15, 0.05, 0.72);
    this.ballOwner = null;
    if (this.random() < foulChance) {
      this.stats[tackler.team].fouls += 1;
      this.ragdoll.knock(victim, speed * 0.32, fromBehind ? 1 : -1);
      if (speed > 5.4 && this.random() < 0.35) this.ragdoll.knock(tackler, 0.8, -1, 0.7);
      this.ball.velocity.set(0, 0, 0);
      this.possessionTeam = victim.team;
      this.freeKickTimer = 1.1;
      this.pendingRestart = {
        team: victim.team,
        position: this.ball.position.clone(),
        reason: 'foul',
        time: 1.1,
      };
      this.emit({ type: 'foul', player: tackler, victim, team: victim.team, position: this.ball.position.clone(), severity: speed });
    } else {
      this.ball.kick({ direction: tackleDirection, speed: 4.5 + speed * 0.4, loft: 1.1, player: tackler, team: tackler.team });
      this.emit({ type: 'tackle', player: tackler, victim, clean: true, position: this.ball.position.clone() });
    }
  }

  _updatePossession(dt) {
    if (this.state !== 'playing' && this.state !== 'demo') return;
    const ball = this.ball;
    let nearest = null;
    let nearestDistance = Infinity;
    for (const player of this.players) {
      if (player.fall > 0 || player.recovering > 0) continue;
      const d = distance2D(player.position, ball.position);
      if (d < nearestDistance) { nearest = player; nearestDistance = d; }
    }

    if (this.ballOwner) {
      const owner = this.ballOwner;
      const distance = distance2D(owner.position, ball.position);
      const preparingKick = owner.action && !owner.action.contacted
        && ['shot', 'pass', 'through', 'chip', 'cross', 'clearance'].includes(owner.action.type);
      // Preparation and plant are part of the same possession. Releasing the
      // owner merely because the wind-up moved the ball outside the generic
      // capture radius caused otherwise valid shots and passes to whiff.
      if (owner.fall > 0 || (!preparingKick && (distance > 1.55 || ball.position.y > 1.4 || ball.velocity.length() > 10))) {
        this.ballOwner = null;
      } else {
        this.dribbling.updateOwner(this, owner, dt);
        return;
      }
    }

    const ballSpeed = ball.velocity.length();
    const capturePressure = nearest ? this.dribbling.pressureOn(nearest, this) : 0;
    const captureFatigue = nearest ? 1 - clamp(nearest.stamina, 0, 1) : 0;
    const controlRadius = (0.66 + (nearest?.skill || 0.5) * 0.20)
      * (1 - Math.min(0.28, ballSpeed * 0.012 + capturePressure * 0.08 + captureFatigue * 0.10));
    const keeperOwnGoalZ = nearest?.team === 0 ? -FIELD.halfLength : FIELD.halfLength;
    const keeperBlocked = nearest?.role === 'GK'
      && (ballSpeed >= 6.8 || ball.velocity.z * keeperOwnGoalZ > 0.15);
    if (nearest && nearestDistance < controlRadius && ball.position.y < 1.25 && !keeperBlocked && (ballSpeed < 8.5 || this.random() < nearest.skill * 0.22)) {
      this.ballOwner = nearest;
      this.possessionTeam = nearest.team;
      nearest.firstTouch = DRIBBLING.firstTouchTime;
      nearest.heavyTouch = 0;
      nearest.touchCooldown = 0;
      ball.lastTouch = nearest;
      ball.lastTouchTeam = nearest.team;
      this.emit({ type: 'possession', player: nearest, team: nearest.team });
      // Keep the user's selected player stable during open play. Auto-switching
      // on every touch made an idle user freeze the whole team; the explicit
      // switch input remains available when the user wants the ball carrier.
      if (this.state === 'playing' && this.controlledId === null && nearest.team === this.userTeam && nearest.role !== 'GK') this.controlledId = nearest.id;
    } else if (!this.ballOwner && nearestDistance > 1.4) {
      this.possessionTeam = null;
    }
  }

  _ballEvent(event) {
    if (event.type === 'goal') {
      if (this.state === 'demo') {
        this.emit({ type: 'demoGoal', position: event.position });
        this.ball.reset(0, 0);
        this.ballOwner = null;
        return;
      }
      if (this.state !== 'playing') return;
      const scoringTeam = event.scoringTeam;
      this.score[scoringTeam] += 1;
      const scorer = this.ball.lastTouch;
      const ownGoal = scorer ? scorer.team !== scoringTeam : false;
      if (scorer && !ownGoal) scorer.matchGoals = (scorer.matchGoals || 0) + 1;
      const minute = Number.isFinite(this.duration) ? clamp(Math.floor(this.elapsed / this.duration * 90), 1, 90) : Math.floor(this.elapsed / 60) + 1;
      this.goalPayload = {
        ...event,
        type: 'goal', scoringTeam, scorer, ownGoal, minute,
        scorerName: scorer?.name || '—', score: [...this.score],
        important: Number.isFinite(this.duration) && this.elapsed / this.duration > 0.82,
      };
      this.state = 'goal';
      this.ballOwner = null;
      this.emit(this.goalPayload);
      return;
    }
    if (event.type === 'out') {
      if (this.state === 'demo') {
        this.ball.reset(0, 0);
        this.ballOwner = null;
        return;
      }
      if (this.state !== 'playing') return;
      const awardedTeam = event.lastTouchTeam === 0 || event.lastTouchTeam === 1 ? 1 - event.lastTouchTeam : (this.possessionTeam === 0 ? 1 : 0);
      const x = clamp(event.position.x, -FIELD.halfWidth + 0.8, FIELD.halfWidth - 0.8);
      const z = clamp(event.position.z, -FIELD.halfLength + 0.8, FIELD.halfLength - 0.8);
      this.ball.reset(x, z);
      const taker = this.nearestOutfield(awardedTeam, this.ball.position);
      if (taker) {
        taker.position.set(clamp(x * 0.92, -FIELD.halfWidth + 0.6, FIELD.halfWidth - 0.6), 0, clamp(z * 0.92, -FIELD.halfLength + 0.6, FIELD.halfLength - 0.6));
        this.ballOwner = taker;
      }
      this.possessionTeam = awardedTeam;
      this.freeKickTimer = 0.65;
      this.emit({ type: 'restart', reason: event.outX ? 'throw' : 'goalKick', team: awardedTeam, player: taker, position: this.ball.position.clone() });
      return;
    }
    this.emit(event);
  }

  restartAfterGoal(concedingTeam) {
    if (this.mode === 'demo') { this.startDemo(); return; }
    this.resetPositions(concedingTeam);
    this.state = 'countdown';
    this.countdown = 1.6;
    this.goalPayload = null;
    this.emit({ type: 'afterGoal', team: concedingTeam });
  }

  _fulltime() {
    if (this.state === 'fulltime') return;
    this.state = 'fulltime';
    this.ballOwner = null;
    this.input = emptyInput();
    this.emit({ type: 'fulltime', score: [...this.score], stats: this.stats, duration: this.elapsed });
  }

  possessionPercent() {
    const total = this.stats[0].possession + this.stats[1].possession;
    if (total <= 0) return [50, 50];
    const first = Math.round(this.stats[0].possession / total * 100);
    return [first, 100 - first];
  }

  snapshot() {
    return {
      state: this.state, mode: this.mode, time: this.elapsed, duration: this.duration,
      countdown: this.countdown, score: [...this.score], controlledId: this.controlledId,
      ball: { x: this.ball.position.x, y: this.ball.position.y, z: this.ball.position.z },
      players: this.players.map((p) => ({
        id: p.id, team: p.team, role: p.role, name: p.name, number: p.number,
        skill: p.skill, matchGoals: p.matchGoals || 0,
        x: p.position.x, z: p.position.z, stamina: p.stamina, aiState: p.aiState,
      })),
      possession: this.possessionPercent(), stats: this.stats,
      charge: this.controlledPlayer?.charge?.time || 0,
    };
  }
}

export { PHYSICS };
