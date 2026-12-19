import * as THREE from 'three';
import { BallPhysics } from './BallPhysics.js';
import { DribblingSystem } from './Dribbling.js';
import { FootballAI, createPlayers, formationSlots } from './AI.js';
import { GoalkeeperSystem } from './Goalkeeper.js';
import { RagdollSystem } from './Ragdoll.js';
import { ShootingSystem } from './Shooting.js';
import { CONTROL, DRIBBLING, FIELD, MOVEMENT, PHYSICS, PRO } from './config.js';
import { angleDelta, clamp, dampAngle, distance2D, screenDirectionToWorld } from './utils.js';

const _velocityDelta = new THREE.Vector3();
const _target = new THREE.Vector3();
const _forward = new THREE.Vector3();
const _push = new THREE.Vector3();
const _separation = new THREE.Vector3();
const _right = new THREE.Vector3();

const emptyInput = () => ({
  moveX: 0, moveZ: 0, sprint: false, chip: false, jockey: false, shield: false,
  shootPressed: false, shootReleased: false, passPressed: false, tacklePressed: false,
  switchPressed: false, skillPressed: false, feintPressed: false,
});
const freshStats = () => ([0, 1].map(() => ({ possession: 0, shots: 0, passes: 0, tackles: 0, fouls: 0, saves: 0 })));

/** Authoritative match simulation. Render frames only sample this fixed-step world. */
export class Match {
  constructor(options = {}) {
    this.seed = (options.seed ?? 0x48D17) >>> 0;
    this.formation = options.formation || '5v5';
    this.ball = new BallPhysics({ native: options.native !== false });
    this.players = createPlayers({ seed: this.seed, formation: this.formation });
    this.shooting = options.shooting || new ShootingSystem();
    this.dribbling = new DribblingSystem();
    this.goalkeeper = new GoalkeeperSystem();
    this.teamShape = [{}, {}];
    this.fixedStepCount = 0;
    this.lastUpdateOrder = [];
    this.ragdoll = new RagdollSystem();
    this.ai = new FootballAI();
    this.userTeam = 0;
    this.controlledId = null;
    this.sinceSwitch = 99;
    this.manualHold = 0;
    this.controlRevision = 0;
    this.controlHistory = [];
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

  start({ mode = 'match', userTeam = 0, minutes = 3, formation = this.formation } = {}) {
    const slots = formationSlots(formation);
    if (this.formation !== formation || this.players.length !== slots.length * 2
      || this.players.some((player) => player.role !== slots[player.index]?.role)) {
      this.players = createPlayers({ seed: this.seed, formation });
    }
    // A new match always has one deterministic starting selection: the user
    // team's kickoff taker. Never carry a stale selection over from a rematch.
    this.controlledId = null;
    this.sinceSwitch = 99;
    this.manualHold = 0;
    this.controlRevision = 0;
    this.controlHistory = [];
    this.mode = mode;
    this.formation = formation;
    this.userTeam = userTeam;
    this.duration = mode === 'training' ? Infinity : Math.max(0.25, minutes * 60);
    this.time = 0;
    this.elapsed = 0;
    this.fixedStepCount = 0;
    this.lastUpdateOrder = [];
    this.teamShape = [{}, {}];
    this.ai.reset();
    this.goalkeeper.lastReach = null;
    this.goalkeeper.lastDecision = null;
    this.goalkeeper.lastPrediction = null;
    this.score = [0, 0];
    this.stats = freshStats();
    this.events = [];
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
      player.releaseTimer = 0;
      player.controlCooldown = 0;
      player.controlTarget = null;
      player.possessionStartedAt = null;
      player.tackleCooldown = 0;
      player.animationContact = false;
      player.contactCooldown = player.id * 0.017;
      player.gaitPhase = (player.id * 0.137) % 1;
      player.turnAmount = 0;
      player.turnDirection = 1;
      player.contactPulse = 0;
      player.contactSide = 'Right';
      player.keeperState = { decision: 0, distribute: 0, lastSave: -10, reactionRemaining: 0, threatActive: false };
    }
    this.resetPositions(userTeam);
    // Initialization is the sole automatic selection. Subsequent restarts keep
    // the current player; only explicit user selection can change it in play.
    const kickoffTaker = this.players.find((player) => player.team === userTeam && player.role === 'FWD')
      || this.nearestOutfield(userTeam, this.ball.position);
    this.controlledId = kickoffTaker?.id ?? null;
    this.state = 'countdown';
    this.countdown = mode === 'training' ? 1.2 : 3.0;
    this.countdownTotal = this.countdown;
    this.emit({ type: 'matchStart', mode, userTeam });
  }

  startDemo() {
    this.mode = 'demo';
    this.state = 'demo';
    this.duration = Infinity;
    this.time = 0;
    this.elapsed = 0;
    this.fixedStepCount = 0;
    this.lastUpdateOrder = [];
    this.teamShape = [{}, {}];
    this.ai.reset();
    this.goalkeeper.lastReach = null;
    this.goalkeeper.lastDecision = null;
    this.goalkeeper.lastPrediction = null;
    this.score = [0, 0];
    this.stats = freshStats();
    this.events = [];
    this.goalPayload = null;
    this.freeKickTimer = 0;
    this.pendingRestart = null;
    this.resetPositions(0);
    this.controlledId = null;
  }

  resetPositions(kickoffTeam = 0) {
    this.pendingRestart = null;
    this.freeKickTimer = 0;
    const slots = formationSlots(this.formation);
    for (const player of this.players) {
      const slot = slots[player.index] || slots[0];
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
      player.releaseTimer = 0;
      player.controlCooldown = 0;
      player.controlTarget = null;
      player.possessionStartedAt = null;
      player.tackleCooldown = 0;
      player.animationContact = false;
      player.contactCooldown = player.id * 0.017;
      player.gaitPhase = (player.id * 0.137) % 1;
      player.turnAmount = 0;
      player.turnDirection = 1;
      player.contactPulse = 0;
      player.contactSide = 'Right';
      player.keeperState = { decision: 0, distribute: 0, lastSave: -10, reactionRemaining: 0, threatActive: false };
    }
    // Give the kickoff team a little central advantage without overlapping players.
    const striker = this.players.find((p) => p.team === kickoffTeam && p.role === 'FWD');
    // Kickoff taker stands with his foot on the ball (cinematic opening shot).
    if (striker) { striker.position.set(0, 0, kickoffTeam === 0 ? -0.5 : 0.5); striker.facing = kickoffTeam === 0 ? 0 : Math.PI; }
    this.ball.reset(0, 0);
    this.ballOwner = null;
    this.possessionTeam = kickoffTeam;
    this.input = emptyInput();
    // Never re-select here: resetPositions is also used for goals and restarts.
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

  /** Dribble skill move: stick back = drag-back, sideways = sidestep cut, forward/neutral = knock-on. */
  _skillMove(player, input) {
    if (this.ballOwner !== player || player.action || player.fall > 0 || (player.skillCooldown || 0) > 0) return;
    const direction = screenDirectionToWorld(input.moveX, input.moveZ, player.team);
    const sx = direction.x;
    const sz = direction.z;
    const f = { x: Math.sin(player.facing), z: Math.cos(player.facing) };
    const r = { x: Math.cos(player.facing), z: -Math.sin(player.facing) };
    const mag = Math.hypot(sx, sz);
    const fwd = mag > 0.3 ? (sx * f.x + sz * f.z) / mag : 0;
    const lat = mag > 0.3 ? (sx * r.x + sz * r.z) / mag : 0;
    const ball = this.ball;
    let move;
    if (mag > 0.3 && fwd < -0.5) {
      move = 'dragBack';
      ball.velocity.set(-f.x * PRO.dragBackSpeed + player.velocity.x * 0.2, 0, -f.z * PRO.dragBackSpeed + player.velocity.z * 0.2);
      player.velocity.x -= f.x * 1.2; player.velocity.z -= f.z * 1.2;
      player.facing = Math.atan2(-f.x, -f.z);
    } else if (mag > 0.3 && Math.abs(lat) > 0.5) {
      move = 'sidestep';
      const s = Math.sign(lat);
      ball.velocity.set(r.x * s * PRO.sidestepBall + player.velocity.x * 0.55, 0, r.z * s * PRO.sidestepBall + player.velocity.z * 0.55);
      player.velocity.x += r.x * s * PRO.sidestepBody; player.velocity.z += r.z * s * PRO.sidestepBody;
    } else if (mag <= 0.3) {
      // Neutral stick: roll the ball across the body, away from the nearest opponent.
      move = 'roll';
      let s = player.id % 2 === 0 ? 1 : -1;
      let best = Infinity;
      for (const o of this.players) {
        if (o.team === player.team) continue;
        const d = distance2D(o.position, player.position);
        if (d < best) { best = d; s = ((o.position.x - player.position.x) * r.x + (o.position.z - player.position.z) * r.z) > 0 ? -1 : 1; }
      }
      ball.velocity.set(r.x * s * PRO.sidestepBall * 0.75, 0, r.z * s * PRO.sidestepBall * 0.75);
      player.velocity.x += r.x * s * PRO.sidestepBody * 0.6; player.velocity.z += r.z * s * PRO.sidestepBody * 0.6;
    } else {
      move = 'knockOn';
      ball.velocity.set(f.x * (PRO.knockOnBall) + player.velocity.x * 0.6, 0, f.z * PRO.knockOnBall + player.velocity.z * 0.6);
      player.velocity.x += f.x * PRO.knockOnBody; player.velocity.z += f.z * PRO.knockOnBody;
    }
    player.skillTimer = PRO.skillTime;
    player.releaseTimer = 0;
    player.skillCooldown = PRO.skillCooldown;
    player.feintGrace = 0.45;
    ball.lastTouch = player; ball.lastTouchTeam = player.team;
    this.emit({ type: 'skill', player, move, position: ball.position.clone() });
  }

  _userMates(excludeId = null) {
    return this.players.filter((p) => p.team === this.userTeam && p.role !== 'GK'
      && p.id !== excludeId && p.fall <= 0);
  }

  _squad(team = this.userTeam) {
    return this.players.filter((player) => player.team === team)
      .sort((a, b) => a.index - b.index || a.id - b.id);
  }

  /**
   * The only way to change the user's player. Every caller is an explicit user
   * action (direct squad button, number key, or the cycle button). Passing,
   * possession, proximity, AI utility and restarts never call this method.
   */
  selectControlled(playerOrId, reason = 'direct') {
    const player = typeof playerOrId === 'object'
      ? playerOrId
      : this.players.find((candidate) => candidate.id === Number(playerOrId));
    if (!player || player.team !== this.userTeam || !['playing', 'countdown'].includes(this.state)) return false;
    if (player.id === this.controlledId) return false;
    const previous = this.controlledPlayer;
    if (previous && previous !== player) {
      // Do not leave a queued kick or charge behind on the player we just
      // handed back to AI. Already-contacted kicks cannot be undone.
      previous.charge = null;
      if (previous.action && !previous.action.contacted) previous.action = null;
      previous.desired.set(0, 0, 0);
      previous.jockeyTarget = null;
      previous.shielding = false;
    }
    // Taking over an AI player must be immediate, not delayed by an AI shot,
    // pass, tackle or dive that was already in progress.
    player.action = null;
    player.charge = null;
    player.desired.set(0, 0, 0);
    player.velocity.multiplyScalar(0.35);
    player.jockeyTarget = null;
    player.shielding = false;
    player.diveHeight = 0;
    player.aiState = 'USER';
    this.controlledId = player.id;
    this.sinceSwitch = 0;
    this.manualHold = CONTROL.manualHold;
    this.controlRevision += 1;
    const change = { time: this.time, from: previous?.id ?? null, to: player.id, reason };
    this.controlHistory.push(change);
    if (this.controlHistory.length > 20) this.controlHistory.splice(0, this.controlHistory.length - 20);
    this.emit({ type: 'switch', player, previousId: previous?.id ?? null, manual: true, reason });
    return true;
  }

  selectControlledByIndex(index, reason = 'direct') {
    const player = this._squad().find((candidate) => candidate.index === Number(index));
    return player ? this.selectControlled(player.id, reason) : false;
  }

  /** Cycle in stable squad-button/key order: 1 → 2 → 3 → 4 → 5 → 1 in 5v5. */
  switchControlled() {
    const players = this._squad();
    if (!players.length) return false;
    const currentIndex = players.findIndex((player) => player.id === this.controlledId);
    const next = currentIndex >= 0
      ? players[(currentIndex + 1) % players.length]
      : (players.find((player) => player.role !== 'GK') || players[0]);
    return this.selectControlled(next.id, 'cycle');
  }

  /** Pass target: teammate inside a cone around the stick (or facing) direction. */
  _pickPassTarget(player, input) {
    const direction = screenDirectionToWorld(
      input.passAimX ?? input.moveX ?? 0,
      input.passAimZ ?? input.moveZ ?? 0,
      player.team,
    );
    const sx = direction.x;
    const sz = direction.z;
    const aim = Math.hypot(sx, sz) > 0.3 ? Math.atan2(sx, sz) : player.facing;
    let best = null;
    let bestScore = -Infinity;
    for (const mate of this._userMates(player.id)) {
      const dx = mate.position.x - player.position.x;
      const dz = mate.position.z - player.position.z;
      const distance = Math.hypot(dx, dz);
      if (distance < 2 || distance > CONTROL.passMaxDistance) continue;
      const angle = Math.abs(angleDelta(aim, Math.atan2(dx, dz)));
      if (angle > CONTROL.passCone) continue;
      let lane = Infinity;
      for (const o of this.players) {
        if (o.team === player.team) continue;
        const t = clamp(((o.position.x - player.position.x) * dx + (o.position.z - player.position.z) * dz) / (distance * distance), 0, 1);
        lane = Math.min(lane, Math.hypot(o.position.x - (player.position.x + dx * t), o.position.z - (player.position.z + dz * t)));
      }
      const score = -angle * 3.2 - Math.abs(distance - 9) * 0.06 + clamp(lane, 0, 2.5) * 0.8;
      if (score > bestScore) { bestScore = score; best = mate; }
    }
    return best;
  }

  /** Legacy timer name: this method deliberately never changes controlledId. */
  _autoSwitch(dt) {
    this.sinceSwitch += dt;
    this.manualHold = Math.max(0, this.manualHold - dt);
  }

  handleInput(input) {
    this.input = { ...emptyInput(), ...input };
    const canSelect = ['playing', 'countdown'].includes(this.state);
    // Switching consumes this frame. Otherwise a simultaneous pass/shot would
    // still be executed by the old player after control had moved.
    if (input.switchPressed && canSelect) {
      this.switchControlled();
      return;
    }
    if (this.state !== 'playing' || this.pendingRestart) return;
    const player = this.controlledPlayer;
    if (!player) return;
    const moveDirection = screenDirectionToWorld(input.moveX, input.moveZ, player.team);
    const passDirection = screenDirectionToWorld(
      input.passAimX ?? input.moveX ?? 0,
      input.passAimZ ?? input.moveZ ?? 0,
      player.team,
    );
    const canKick = this.ballOwner === player
      || distance2D(player.position, this.ball.position) <= DRIBBLING.captureRadius;
    const needBall = () => {
      if (canKick) return false;
      this.emit({ type: 'controlHint', player, reason: 'need-ball' });
      return true;
    };
    if (input.passPressed && canKick && !player.action && player.fall <= 0) {
      const passType = input.through ? 'through' : input.cross ? 'cross' : input.chip ? 'chip' : 'pass';
      const mate = this._pickPassTarget(player, input);
      const opts = { power: 0.58, aimX: passDirection.x, aimZ: passDirection.z, lockAim: true };
      if (mate) {
        const dist = distance2D(player.position, mate.position);
        const lead = passType === 'through' ? 0.55 : 0.28;
        opts.target = { x: mate.position.x + mate.velocity.x * lead, z: mate.position.z + mate.velocity.z * lead };
        opts.power = clamp(0.34 + dist / 20, 0.4, 0.95);
      }
      this.shooting.start(player, passType, opts);
    } else if (input.passPressed) needBall();
    if (input.chipPressed && canKick && !player.action && player.fall <= 0) {
      this.shooting.start(player, 'chip', { power: 0.65, aimX: moveDirection.x, aimZ: moveDirection.z });
    } else if (input.chipPressed) needBall();
    if (input.feintPressed && !player.action && player.fall <= 0 && player.recovering <= 0) {
      this.shooting.start(player, 'feint', { aimX: moveDirection.x, aimZ: moveDirection.z, power: 0.4 });
    }
    if (input.skillPressed) this._skillMove(player, input);
    if (input.shootPressed && canKick) this.shooting.beginCharge(player);
    else if (input.shootPressed) needBall();
    if (input.shootReleased) this.shooting.releaseCharge(player, this.input);
    if (input.tacklePressed && this.freeKickTimer <= 0 && !player.action && player.fall <= 0) {
      this.shooting.start(player, 'tackle', { power: 0.8, aimX: moveDirection.x, aimZ: moveDirection.z });
      this.stats[player.team].tackles += 1;
    }
  }

  fixedUpdate(dt) {
    if (dt <= 0) return;
    this.time += dt;
    this.fixedStepCount += 1;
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

    // Authoritative order: decision -> movement -> contact -> ball -> render.
    // There is exactly one possession/touch update and it precedes ball.step.
    this.lastUpdateOrder = ['decision', 'movement', 'contact', 'ball'];
    this._autoSwitch(dt);
    this.ai.update(this, dt, this.state === 'playing' ? this.controlledId : null);
    for (const player of this.players) {
      this.ragdoll.update(player, dt);
      player.recovering = Math.max(0, player.recovering - dt);
      player.touchCooldown = Math.max(0, player.touchCooldown - dt);
      player.tackleCooldown = Math.max(0, (player.tackleCooldown || 0) - dt);
      player.controlCooldown = Math.max(0, (player.controlCooldown || 0) - dt);
      player.feintGrace = Math.max(0, (player.feintGrace || 0) - dt);
      player.skillCooldown = Math.max(0, (player.skillCooldown || 0) - dt);
      player.skillTimer = Math.max(0, (player.skillTimer || 0) - dt);
      player.balance = Math.min(1, (player.balance ?? 1) + dt * 0.55);
    }
    this._integratePlayers(dt);
    this.shooting.update(dt, this);
    this._resolveTackleContacts();
    this._updatePossession(dt);
    this.ball.controlOwner = this.ballOwner;
    this.ball.step(dt, (event) => this._ballEvent(event), this.players);
    this.ball.controlOwner = null;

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
      _target.copy(player.desired);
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
        _target.add(_separation);
      }

      if (action?.type === 'tackle' && !action.lungeApplied && action.time >= action.plantAt) {
        action.lungeApplied = true;
        _forward.set(Math.sin(player.facing), 0, Math.cos(player.facing));
        player.velocity.addScaledVector(_forward, MOVEMENT.lungeImpulse * (0.75 + action.power * 0.25));
      }

      // Sharp direction changes bleed speed smoothly; the dribbler's target
      // follows the same facing, so the ball is brought through the turn.
      if (this.ballOwner === player && player.desired.lengthSq() > 0.01 && player.velocity.lengthSq() > 0.04) {
        const desiredAngle = Math.atan2(player.desired.x, player.desired.z);
        const velocityAngle = Math.atan2(player.velocity.x, player.velocity.z);
        const turn = Math.abs(angleDelta(velocityAngle, desiredAngle));
        if (turn > 0.35) _target.multiplyScalar(clamp(1 - turn * DRIBBLING.turnDeceleration * dt, 0.35, 1));
      }
      _velocityDelta.copy(_target).multiplyScalar(actionSlow).sub(player.velocity);
      const accelerating = player.desired.lengthSq() > 0.01 && player.velocity.dot(player.desired) > 0;
      const baseRate = accelerating
        ? (player.desired.length() > MOVEMENT.runSpeed * 1.08 ? MOVEMENT.sprintAcceleration : MOVEMENT.acceleration)
        : MOVEMENT.deceleration;
      const fatigueScale = MOVEMENT.fatigueAcceleration + (1 - MOVEMENT.fatigueAcceleration) * clamp(player.stamina, 0, 1);
      const maxDelta = baseRate * fatigueScale * (player.agility || 1) * dt;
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
      if (player.jockeyTarget && player.role !== 'GK') {
        const want = Math.atan2(player.jockeyTarget.x - player.position.x, player.jockeyTarget.z - player.position.z);
        player.facing = dampAngle(player.facing, want, PRO.jockeyTurn, dt);
        player.turnAmount = 0;
      } else if (speed > 0.18 && player.role !== 'GK') {
        const targetAngle = Math.atan2(player.velocity.x, player.velocity.z);
        const previousFacing = player.facing;
        player.facing = dampAngle(player.facing, targetAngle, MOVEMENT.turnRate, dt);
        const delta = angleDelta(previousFacing, player.facing);
        player.turnAmount = clamp(Math.abs(angleDelta(previousFacing, targetAngle)) / Math.PI, 0, 1);
        player.turnDirection = Math.sign(delta) || player.turnDirection || 1;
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
      player.tackleCooldown = Math.max(0, (player.tackleCooldown || 0) - dt);
      player.controlCooldown = Math.max(0, (player.controlCooldown || 0) - dt);
      player.feintGrace = Math.max(0, (player.feintGrace || 0) - dt);
    }
    if (restart.time > 0) return;

    if (restart.preservePositions) {
      // Throw-ins, corners and goal kicks keep the live tactical shape. Only
      // the taker moves to the restart spot; nobody is teleported back to a
      // kickoff formation and the user's manual selection is left untouched.
      this.pendingRestart = null;
      const { team, position, reason, takerId } = restart;
      this.ball.reset(position.x, position.z);
      const taker = this.players.find((player) => player.id === takerId && player.team === team) || null;
      if (taker) {
        taker.action = null;
        taker.charge = null;
        taker.fall = 0;
        taker.recovering = 0;
        taker.velocity.set(0, 0, 0);
        taker.desired.set(0, 0, 0);
        if (reason === 'goal-kick') {
          const goalSide = Math.sign(position.z) || 1;
          taker.position.set(position.x, 0, position.z + goalSide * 0.55);
          taker.facing = Math.atan2(0, -goalSide);
          if (taker.keeperState) taker.keeperState.distribute = 0.35;
        } else if (reason === 'throw-in') {
          const side = Math.sign(position.x) || 1;
          taker.position.set(position.x - side * 0.58, 0, position.z);
          taker.facing = Math.atan2(-side, 0);
        } else {
          const sideX = Math.sign(position.x) || 1;
          const sideZ = Math.sign(position.z) || 1;
          taker.position.set(position.x - sideX * 0.52, 0, position.z - sideZ * 0.52);
          taker.facing = Math.atan2(-sideX, -sideZ);
        }
        taker.position.x = clamp(taker.position.x, -FIELD.halfWidth + 0.30, FIELD.halfWidth - 0.30);
        taker.position.z = clamp(taker.position.z, -FIELD.halfLength + 0.30, FIELD.halfLength - 0.30);
        this.ballOwner = taker;
        taker.controlTarget = null;
        taker.possessionStartedAt = this.time;
        taker.controlCooldown = 0;
      }
      this.possessionTeam = team;
      this.freeKickTimer = 0.8;
      this.input = emptyInput();
      this.emit({ type: 'restart', reason, team, player: taker, position: this.ball.position.clone() });
      return;
    }

    // Reset formation for a readable arcade free kick, then place its taker
    // behind the ball. The fouled team retains possession; the tackler cannot
    // immediately capture it during the whistle delay.
    const { team, position, reason } = restart;
    this.pendingRestart = null;
    this.resetPositions(team);
    // Protection starts after the delayed whistle, not during the pending
    // restart (resetPositions intentionally clears the old timer).
    this.freeKickTimer = 1.0;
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
      taker.controlTarget = null;
      taker.possessionStartedAt = this.time;
      taker.controlCooldown = 0;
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

  _resolveTackleContacts() {
    for (const tackler of this.players) {
      if (tackler.action?.type !== 'tackle' || tackler.action.tackleResolved) continue;
      for (const victim of this.players) {
        if (victim.team !== tackler.team) this._tackleContact(tackler, victim);
      }
    }
  }

  _tackleContact(tackler, victim) {
    const action = tackler.action;
    if (action?.type !== 'tackle' || action.tackleResolved || tackler.team === victim.team) return;
    if (this.freeKickTimer > 0) return;
    if (action.time < action.contactAt || action.time > action.contactAt + 0.2) return;
    if (distance2D(tackler.position, victim.position) > 1.05) return;
    const ownsBall = this.ballOwner === victim || distance2D(victim.position, this.ball.position) < 0.85;
    if (!ownsBall) return;
    action.tackleResolved = true;
    if (victim.shielding && victim.skill + 0.15 >= tackler.skill && this.ballOwner === victim) {
      // Body between ball and tackler: the tackle is deterministically blocked.
      tackler.recovering = Math.max(tackler.recovering, 0.4);
      tackler.velocity.multiplyScalar(0.3);
      this.emit({ type: 'tackleBlocked', player: tackler, victim, position: this.ball.position.clone() });
      return;
    }
    const speed = Math.hypot(tackler.velocity.x, tackler.velocity.z);
    const victimForward = new THREE.Vector3(Math.sin(victim.facing), 0, Math.cos(victim.facing));
    const tackleDirection = new THREE.Vector3(Math.sin(tackler.facing), 0, Math.cos(tackler.facing));
    const fromBehind = victimForward.dot(tackleDirection) > 0.45;
    const foulScore = clamp(0.10 + speed * 0.045 + (fromBehind ? 0.24 : 0) + (1 - tackler.skill) * 0.15, 0.05, 0.82);
    // Rear/high-speed contact crosses an explicit foul threshold. Clean front
    // tackles stay clean; no random foul or knockdown branch is consulted.
    const foul = foulScore >= 0.60 || (fromBehind && speed > 5.0);
    this.ballOwner = null;
    if (foul) {
      this.stats[tackler.team].fouls += 1;
      this.ragdoll.knock(victim, speed * 0.32, fromBehind ? 1 : -1);
      if (speed > 5.4 && foulScore > 0.68) this.ragdoll.knock(tackler, 0.8, -1, 0.7);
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
      // A clean tackle wins the ball, but does not launch it into the next
      // street. The victim gets a short capture lockout so the same contact
      // cannot instantly magnetise it back before the deflection is visible.
      victim.controlCooldown = Math.max(victim.controlCooldown || 0, 0.42);
      victim.controlTarget = null;
      victim.possessionStartedAt = null;
      this.ball.kick({ direction: tackleDirection, speed: 3.0 + speed * 0.25, loft: 0.65, player: tackler, team: tackler.team });
      this.emit({ type: 'tackle', player: tackler, victim, clean: true, position: this.ball.position.clone() });
    }
  }

  _updatePossession(dt) {
    if (this.state !== 'playing' && this.state !== 'demo') return;
    const ball = this.ball;
    // One animation-clock advance and one possession evaluation per fixed step.
    this.dribbling.beginStep(this, dt);
    let nearest = null;
    let nearestDistance = Infinity;
    for (const player of this.players) {
      if (player.fall > 0 || player.recovering > 0) continue;
      const d = distance2D(player.position, ball.position);
      if (d < nearestDistance || (d === nearestDistance && player.id < nearest?.id)) {
        nearest = player;
        nearestDistance = d;
      }
    }

    if (this.ballOwner) {
      const owner = this.ballOwner;
      const distance = distance2D(owner.position, ball.position);
      const kickTypes = ['shot', 'finesse', 'power', 'low', 'pass', 'through', 'chip', 'cross', 'clearance'];
      const preparingKick = owner.action && !owner.action.contacted && kickTypes.includes(owner.action.type);
      const completedWhiff = owner.action?.contacted && kickTypes.includes(owner.action.type) && !owner.action.impulse;
      const deterministicError = completedWhiff || owner.fall > 0 || (ball.position.y > 1.4 && !preparingKick);
      const skillInFlight = (owner.skillTimer || 0) > 0;
      const horizontalSpeed = Math.hypot(ball.velocity.x, ball.velocity.z);
      const activeRecovery = !preparingKick && !skillInFlight && this.dribbling.recoveryActive(owner, ball);
      const beyondRecovery = distance > DRIBBLING.releaseDistance + DRIBBLING.recoveryMargin
        || horizontalSpeed > DRIBBLING.maxRecoverySpeed;
      // A moving carrier gets a bounded chance to bring a slow ball back during
      // a cut. A stationary stale owner, a fast loose ball, or a ball beyond the
      // recovery margin still follows the original distance/time release rule.
      if (distance > DRIBBLING.releaseDistance && !deterministicError && !skillInFlight
        && (!activeRecovery || beyondRecovery)) {
        owner.releaseTimer = (owner.releaseTimer || 0) + dt;
      } else owner.releaseTimer = Math.max(0, (owner.releaseTimer || 0) - dt * 2);
      const timedEscape = (owner.releaseTimer || 0) >= DRIBBLING.releaseSeconds
        && (!activeRecovery || beyondRecovery);
      if (deterministicError || timedEscape) {
        this.emit({ type: 'possessionLost', player: owner, reason: deterministicError ? 'controlError' : 'distanceHysteresis', distance, time: owner.releaseTimer || 0 });
        this.ballOwner = null;
        this.possessionTeam = null;
        owner.releaseTimer = 0;
        owner.controlTarget = null;
        owner.possessionStartedAt = null;
        owner.controlCooldown = Math.max(owner.controlCooldown || 0, 0.22);
      } else {
        if (owner.possessionStartedAt == null) owner.possessionStartedAt = this.time;
        // Wind-up/plant remains the same possession inside the hysteresis
        // region; it never bypasses the configured distance/time escape rule.
        this.dribbling.updateOwner(this, owner, dt);
        return;
      }
    }

    const ballSpeed = Math.hypot(ball.velocity.x, ball.velocity.z);
    const captureReach = DRIBBLING.captureRadius + Math.min(0.16, ballSpeed * dt);
    // First touch is evaluated at 120 Hz, not only when the animation happens
    // to wrap. Otherwise a pass can cross the foot region between two gait
    // events and appear to be uncontrollable. The radial check below prevents
    // this window from capturing a ball that is already leaving the player.
    const candidates = this.players.filter((player) => {
      // A kick commits before ball.step. No nearby player may recapture it in
      // that same contact step; the short ignore window also prevents a pass
      // from being cancelled by the continuous first-touch improvement.
      if (ball.ignoreTime > 0) return false;
      if (player.fall > 0 || player.recovering > 0 || (player.controlCooldown || 0) > 0) return false;
      const distance = distance2D(player.position, ball.position);
      if (distance > captureReach || ball.position.y > DRIBBLING.captureHeight) return false;
      const previousDistance = distance2D(player.position, ball.previousPosition);
      const entering = previousDistance > DRIBBLING.captureRadius;
      const closeControl = distance <= DRIBBLING.captureRadius * 0.72;
      return player.animationContact || entering || closeControl;
    }).map((player) => ({ player, distance: distance2D(player.position, ball.position) }))
      .sort((a, b) => a.distance - b.distance || a.player.id - b.player.id);
    for (const { player, distance } of candidates) {
      if (this.freeKickTimer > 0 && player.team !== this.possessionTeam) continue;
      const kickAction = player.action && ['shot', 'finesse', 'power', 'low', 'pass', 'through', 'chip', 'cross', 'clearance', 'tackle'].includes(player.action.type);
      if (kickAction || distance > captureReach || ball.position.y > DRIBBLING.captureHeight) continue;
      const metrics = this.dribbling.metrics(player, ball);
      if (metrics.forward < -0.15 && distance > 0.65 && !player.animationContact) continue;
      if (!player.animationContact && distance > 0.0001) {
        const radialX = (ball.position.x - player.position.x) / distance;
        const radialZ = (ball.position.z - player.position.z) / distance;
        const relativeRadialSpeed = (ball.velocity.x - player.velocity.x) * radialX
          + (ball.velocity.z - player.velocity.z) * radialZ;
        if (relativeRadialSpeed > 2.2 && distance > DRIBBLING.captureRadius * 0.72) continue;
      }
      const pressure = this.dribbling.pressureOn(player, this);
      const fatigue = 1 - clamp(player.stamina, 0, 1);
      const speedLimit = DRIBBLING.maxCaptureSpeed * (0.72 + player.skill * 0.48) * (1 - fatigue * 0.15);
      const keeperOwnGoalZ = player.team === 0 ? -FIELD.halfLength : FIELD.halfLength;
      const keeperBlocked = player.role === 'GK'
        && (ballSpeed >= 6.8 || ball.velocity.z * keeperOwnGoalZ > 0.15);
      if (keeperBlocked || ballSpeed > speedLimit) continue;
      const balance = clamp(player.balance ?? 1, 0, 1);
      const absorption = clamp(DRIBBLING.firstTouchAbsorb + (1 - player.skill) * 0.06
        + pressure * 0.02 - balance * 0.02 + clamp(ballSpeed / 30, 0, 1) * 0.02, 0.60, 0.82);
      ball.velocity.multiplyScalar(1 - absorption);
      this.ballOwner = player;
      this.possessionTeam = player.team;
      player.firstTouch = DRIBBLING.firstTouchTime;
      player.controlTarget = null;
      player.possessionStartedAt = this.time;
      player.controlCooldown = 0;
      player.heavyTouch = 0;
      player.touchCooldown = 0;
      player.releaseTimer = 0;
      ball.lastTouch = player;
      ball.lastTouchTeam = player.team;
      this.emit({
        type: 'possession', player, team: player.team, distance, absorption,
        incomingSpeed: ballSpeed, contactSide: player.contactSide, position: ball.position.clone(),
        captureMode: player.animationContact ? 'gait-contact' : 'continuous-foot-window',
      });
      // Explicit user switching only: possession never changes controlledId.
      return;
    }
    if (!this.ballOwner && nearestDistance > 1.4) this.possessionTeam = null;
  }

  _ballEvent(event) {
    if (event.type === 'playerContact' && this.ballOwner && event.player !== this.ballOwner
      && event.strength > 1.8) {
      // A genuine player deflection ends close control; the recovery spring
      // must not erase the contact response on the following fixed step.
      const owner = this.ballOwner;
      this.ballOwner = null;
      this.possessionTeam = null;
      owner.controlTarget = null;
      owner.possessionStartedAt = null;
      owner.controlCooldown = Math.max(owner.controlCooldown || 0, 0.30);
      this.emit({ type: 'possessionLost', player: owner, reason: 'deflection', distance: distance2D(owner.position, this.ball.position), time: 0 });
    }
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
      const touchedTeam = event.lastTouchTeam === 0 || event.lastTouchTeam === 1 ? event.lastTouchTeam : null;
      const awardedTeam = touchedTeam == null ? (this.possessionTeam === 0 ? 1 : 0) : 1 - touchedTeam;
      let restart;
      if (event.outX && !event.outZ) {
        const side = Math.sign(event.position.x) || 1;
        const position = new THREE.Vector3(side * FIELD.halfWidth, this.ball.radius,
          clamp(event.position.z, -FIELD.halfLength + 0.6, FIELD.halfLength - 0.6));
        const taker = this.nearestOutfield(awardedTeam, position);
        restart = { team: awardedTeam, position, reason: 'throw-in', takerId: taker?.id ?? null };
      } else {
        const goalSide = Math.sign(event.position.z) || 1;
        const defendingTeam = goalSide > 0 ? 1 : 0;
        const attackingTeam = 1 - defendingTeam;
        if (touchedTeam === defendingTeam) {
          const position = new THREE.Vector3((Math.sign(event.position.x) || 1) * (FIELD.halfWidth - this.ball.radius),
            this.ball.radius, goalSide * (FIELD.halfLength - this.ball.radius));
          const taker = this.nearestOutfield(attackingTeam, position);
          restart = { team: attackingTeam, position, reason: 'corner', takerId: taker?.id ?? null };
        } else {
          const position = new THREE.Vector3(0, this.ball.radius, goalSide * (FIELD.halfLength - 4));
          const taker = this.players.find((player) => player.team === defendingTeam && player.role === 'GK') || null;
          restart = { team: defendingTeam, position, reason: 'goal-kick', takerId: taker?.id ?? null };
        }
      }
      this.ball.reset(restart.position.x, restart.position.z);
      this.ballOwner = null;
      this.possessionTeam = restart.team;
      this.pendingRestart = { ...restart, time: 0.65, preservePositions: true };
      this.freeKickTimer = 0;
      return;
    }
    this.emit(event);
  }

  restartAfterGoal(concedingTeam) {
    if (this.mode === 'demo') { this.startDemo(); return; }
    this.resetPositions(concedingTeam);
    this.state = 'countdown';
    this.countdown = 2.2;
    this.countdownTotal = this.countdown;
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
      state: this.state, mode: this.mode, formation: this.formation, time: this.elapsed, duration: this.duration,
      countdown: this.countdown, score: [...this.score], controlledId: this.controlledId,
      controlMode: 'manual-only', controlRevision: this.controlRevision,
      ballOwnerId: this.ballOwner?.id ?? null,
      ball: { x: this.ball.position.x, y: this.ball.position.y, z: this.ball.position.z },
      players: this.players.map((p) => ({
        id: p.id, team: p.team, index: p.index, role: p.role, name: p.name, number: p.number,
        skill: p.skill, matchGoals: p.matchGoals || 0,
        x: p.position.x, z: p.position.z, stamina: p.stamina, aiState: p.aiState,
        fall: p.fall, recovering: p.recovering,
      })),
      possession: this.possessionPercent(), stats: this.stats,
      charge: this.controlledPlayer?.charge?.time || 0,
    };
  }
}

export { PHYSICS };
