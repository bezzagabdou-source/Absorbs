import * as THREE from 'three';
import { DRIBBLING, FIELD, PHYSICS, SHOOTING } from './config.js';
import { angleDelta, clamp, distance2D } from './utils.js';

const ATTACK = [1, -1];
const _direction = new THREE.Vector3();
const _axis = new THREE.Vector3(0, 1, 0);
const _boot = new THREE.Vector3();
const _forward = new THREE.Vector3();
const _right = new THREE.Vector3();
const _segment = new THREE.Vector3();
const _toOpponent = new THREE.Vector3();

function phaseAt(action) {
  if (action.time < action.plantAt) return 'preparation';
  if (action.time < action.contactAt) return 'plant';
  if (action.time < action.contactAt + 0.06) return 'contact';
  return 'follow-through';
}

function pressureOn(player, match) {
  let pressure = 0;
  for (const opponent of match.players) {
    if (opponent.team === player.team) continue;
    const distance = distance2D(player.position, opponent.position);
    if (distance < 2.4) pressure += 1 - distance / 2.4;
  }
  return clamp(pressure, 0, 1.5);
}

function pointSegmentDistance(point, a, b) {
  _segment.copy(b).sub(a).setY(0);
  const lengthSq = _segment.lengthSq();
  if (lengthSq < 0.00001) return distance2D(point, a);
  _toOpponent.copy(point).sub(a).setY(0);
  const t = clamp(_toOpponent.dot(_segment) / lengthSq, 0, 1);
  return Math.hypot(point.x - (a.x + _segment.x * t), point.z - (a.z + _segment.z * t));
}

/**
 * Launch speed for a ground pass so the ball ARRIVES at the receiver with a
 * controllable speed (deterministic forward simulation of the turf damping).
 */
export function groundPassSpeed(distance, arrival = 3.4) {
  let lo = 3; let hi = 24;
  const k = PHYSICS.grassFriction + PHYSICS.moisture * 0.1;
  for (let iteration = 0; iteration < 22; iteration += 1) {
    const mid = (lo + hi) / 2;
    let v = mid; let x = 0;
    for (let step = 0; step < 600 && x < distance && v > 0.2; step += 1) {
      const h = 1 / 60;
      x += v * h;
      v = Math.max(0, v - (k * v + PHYSICS.rollingResistance) * h);
    }
    if (x >= distance && v > arrival) hi = mid; else lo = mid;
  }
  return hi;
}

/** Charge, explicit kick phases, deterministic contact-time aiming and passing. */
export class ShootingSystem {
  constructor(_legacyRandom = null) {}

  beginCharge(player) {
    if (!player || player.role === 'GK' || player.fall > 0 || player.recovering > 0) return;
    player.charge = { time: 0 };
  }

  updateCharge(player, dt) {
    if (player.charge) player.charge.time = Math.min(1.25, player.charge.time + dt);
  }

  releaseCharge(player, input = {}, forcedType = null) {
    if (!player?.charge) return null;
    const held = player.charge.time;
    player.charge = null;
    const power = clamp(0.2 + held / 0.95, 0.2, 1);
    const type = forcedType || (input.chip ? 'chip' : input.finesse ? 'finesse' : input.power ? 'power' : input.low ? 'low' : 'shot');
    return this.start(player, type, {
      power,
      aimX: input.moveX || 0,
      aimZ: input.moveZ || 0,
      curve: clamp((input.moveX || 0) * 0.85 + (1 - player.skill) * (player.id % 2 === 0 ? 0.08 : -0.08), -1, 1),
    });
  }

  start(player, type, options = {}) {
    if (!player || player.fall > 0 || player.recovering > 0) return null;
    const phase = SHOOTING.phases[type] || SHOOTING.phases.pass;
    const action = {
      type,
      time: 0,
      duration: options.duration ?? phase.duration,
      plantAt: phase.plantAt,
      contactAt: phase.contactAt,
      phase: 'preparation',
      contacted: false,
      contactQuality: 0,
      contactPower: 0,
      bodyLean: 0,
      power: clamp(options.power ?? 0.65, 0.12, 1),
      aimX: options.aimX || 0,
      aimZ: options.aimZ || 0,
      curve: options.curve || 0,
      lockAim: Boolean(options.lockAim),
      target: options.target ? new THREE.Vector3(options.target.x, 0, options.target.z) : null,
      player,
      playerId: player.id,
      foot: options.foot || player.preferredFoot || (player.id % 2 === 0 ? 'Right' : 'Left'),
      lungeApplied: false,
      feintEmitted: false,
      feintSide: options.feintSide ?? (player.id % 2 === 0 ? 1 : -1),
    };
    player.action = action;
    player.charge = null;
    return action;
  }

  update(dt, match) {
    for (const player of match.players) {
      this.updateCharge(player, dt);
      const action = player.action;
      if (!action || ['celebration', 'dive'].includes(action.type)) continue;
      action.time += dt;
      const previousPhase = action.phase;
      action.phase = phaseAt(action);
      if (action.phase !== previousPhase && ['shot', 'finesse', 'power', 'low', 'chip', 'cross'].includes(action.type)) {
        match.emit({ type: 'shotPhase', phase: action.phase, player, action: action.type, time: action.time });
      }
      if (action.type === 'feint') {
        if (!action.feintEmitted && action.time >= action.contactAt) {
          action.feintEmitted = true;
          player.feintGrace = 0.35;
          match.emit({ type: 'feint', player, direction: action.feintSide, position: player.position.clone() });
        }
      } else if (!action.contacted && action.time >= action.contactAt) {
        // This is the only kick-commit point. Match calls update after player
        // integration and before ball.step, never before movement.
        action.contacted = true;
        action.phase = phaseAt(action);
        this._contact(action, match);
      }
      if (action.time >= action.duration) {
        if (action.type === 'tackle' && !action.tackleResolved) match.emit({ type: 'whiff', player });
        player.action = null;
        player.feintGrace = Math.max(0, player.feintGrace || 0);
      }
    }
  }

  _contact(action, match) {
    const player = action.player;
    const ball = match.ball;
    if (action.type === 'tackle') return; // Match owns atomic tackle contact.
    _forward.set(Math.sin(player.facing), 0, Math.cos(player.facing));
    _right.set(Math.cos(player.facing), 0, -Math.sin(player.facing));
    const footSide = action.foot === 'Left' ? -1 : 1;
    _boot.copy(player.position).addScaledVector(_forward, 0.43).addScaledVector(_right, footSide * 0.16);
    const horizontalMiss = Math.hypot(ball.position.x - _boot.x, ball.position.z - _boot.z);
    const reach = SHOOTING.contactReach * (action.type === 'pass' ? 0.82 : 1);
    const maxHeight = ['chip', 'cross', 'clearance'].includes(action.type) ? 1.65 : DRIBBLING.captureHeight;
    if (horizontalMiss > reach || ball.position.y > maxHeight || distance2D(player.position, ball.position) > 1.35) {
      if (match.controlledId === player.id) match.pendingReceiver = null;
      match.emit({ type: 'whiff', player, reason: 'contact-capsule', distance: horizontalMiss, foot: action.foot });
      return;
    }

    const attack = ATTACK[player.team] || 1;
    const currentInput = match.controlledId === player.id && !action.lockAim ? match.input : null;
    const liveAimX = currentInput && Math.abs(currentInput.moveX || 0) + Math.abs(currentInput.moveZ || 0) > 0.08
      ? currentInput.moveX : action.aimX;
    const liveAimZ = currentInput && Math.abs(currentInput.moveX || 0) + Math.abs(currentInput.moveZ || 0) > 0.08
      ? currentInput.moveZ : action.aimZ;
    if (action.target) _direction.set(action.target.x - player.position.x, 0, action.target.z - player.position.z);
    else if (Math.abs(liveAimX) + Math.abs(liveAimZ) > 0.08) _direction.set(liveAimX, 0, liveAimZ);
    else _direction.copy(_forward);
    if (_direction.lengthSq() < 0.001) _direction.set(0, 0, attack);
    _direction.normalize();
    // Limited aim assist only blends an explicit target; it never chooses a
    // target or switches the controlled player for the user.
    if (action.target && currentInput && (Math.abs(liveAimX) + Math.abs(liveAimZ) > 0.08)) {
      _forward.set(liveAimX, 0, liveAimZ).normalize();
      _direction.lerp(_forward, SHOOTING.aimAssist).normalize();
    }

    const speed = Math.hypot(player.velocity.x, player.velocity.z);
    const pressure = pressureOn(player, match);
    const fatigue = 1 - clamp(player.stamina, 0, 1);
    // Quality is measured from the actual striking boot, not from the player's
    // root. A root-near ball can still be a foot-level whiff.
    const contactQuality = clamp(1 - Math.abs(horizontalMiss - SHOOTING.idealBootDistance) * 0.55, 0.35, 1);
    const contactPoint = clamp(1 - Math.abs(horizontalMiss - SHOOTING.idealBootDistance) / (reach * SHOOTING.contactEfficiencyRange), 0.25, 1);
    const bootOffset = _right.dot(_offset(ball.position, _boot));
    const bodyAngle = angleDelta(player.facing, Math.atan2(_direction.x, _direction.z));
    const error = SHOOTING.skillError * (1 - player.skill)
      + SHOOTING.speedError * speed + SHOOTING.pressureError * pressure
      + SHOOTING.fatigueError * fatigue + (1 - contactQuality) * 0.08;
    const errorSide = Math.sign(bootOffset) || (player.id % 2 === 0 ? 1 : -1);
    // Signed deterministic accuracy error: body angle and contact geometry
    // determine direction, while stats/pressure determine magnitude.
    const angle = clamp(Math.sin(bodyAngle) * error + errorSide * error * (0.35 + pressure * 0.2), -error, error);
    _direction.applyAxisAngle(_axis, angle);

    action.contactQuality = contactQuality;
    action.contactDistance = horizontalMiss;
    action.contactPower = clamp(action.power * contactQuality
      * (1 - fatigue * SHOOTING.staminaPower)
      * (1 - Math.min(0.30, pressure * SHOOTING.pressurePower)), 0.08, 1);
    const power = action.contactPower;
    const liveCurve = currentInput ? currentInput.moveX || 0 : 0;
    let force = SHOOTING.shotForce;
    let loft = 0.3 + power * 2.1;
    let backspin = 0;
    if (action.type === 'pass' || action.type === 'through') force = SHOOTING.passForce;
    if (action.type === 'chip') { force = SHOOTING.chipForce; loft = 4.6 + power * 2.2; backspin = 7 + power * 2; }
    if (action.type === 'cross' || action.type === 'clearance') { force = SHOOTING.passForce * 1.15; loft = action.type === 'cross' ? 5.2 : 1.4; }
    if (action.type === 'finesse') { force = SHOOTING.finesseForce; loft = 0.65; }
    if (action.type === 'power') { force = SHOOTING.shotForce * 1.15; loft = 1.1; }
    if (action.type === 'low') { force = SHOOTING.drivenForce; loft = 0.22; backspin = -1.5; }
    if (action.type === 'through') loft = 0.3;
    if (action.type === 'pass') loft = 0.15;
    const impulse = force * SHOOTING.footMass * SHOOTING.contactTime * contactPoint
      * power * (0.88 + player.skill * 0.12);
    let shotSpeed = clamp(impulse / ball.mass, 0, PHYSICS.maxBallSpeed);
    if (action.type === 'pass') shotSpeed = clamp(shotSpeed, SHOOTING.passSpeedMin, SHOOTING.passSpeedMax);
    if (action.type === 'shot' || action.type === 'finesse' || action.type === 'power' || action.type === 'low') {
      shotSpeed = clamp(shotSpeed, SHOOTING.shotSpeedMin, SHOOTING.shotSpeedMax * (action.type === 'power' ? 1.08 : 1));
    }
    const curve = clamp(action.curve + liveCurve * SHOOTING.curveAtContact
      + bootOffset * SHOOTING.contactPointSpin + Math.sin(bodyAngle) * error, -1, 1);
    if (action.target && (action.type === 'pass' || action.type === 'through')) {
      const reach = Math.hypot(action.target.x - player.position.x, action.target.z - player.position.z);
      shotSpeed = clamp(groundPassSpeed(reach, action.type === 'through' ? 4.4 : 3.4) * (0.92 + 0.08 * contactQuality), 6, PHYSICS.maxBallSpeed * 0.72);
    }
    if (action.type === 'pass' || action.type === 'clearance') backspin *= 0.2;

    // Direction, power and spin are committed only at actual boot contact.
    ball.kick({ direction: _direction, speed: shotSpeed, loft, curve, backspin, player, team: player.team });
    action.bodyLean = (['shot', 'power', 'finesse', 'low'].includes(action.type) ? 0.20 : 0.10) * contactQuality;
    action.impulse = impulse;
    action.force = force;
    action.contactPoint = contactPoint;
    match.ballOwner = null;
    match.possessionTeam = null;
    if (['pass', 'through', 'cross'].includes(action.type) && match.controlledId === player.id && match.pendingReceiver) {
      const receiver = match.players.find((mate) => mate.id === match.pendingReceiver.id && mate.team === player.team);
      if (receiver) {
        // Transfer on the actual boot contact, not when the ball eventually
        // happens to be captured. The receiver is immediately playable while
        // the pass travels; a manual switch already cancelled this request.
        match._setControlled(receiver);
        match.pendingReceiver = null;
      }
    }
    if (['pass', 'through', 'cross'].includes(action.type)) match.stats[player.team].passes += 1;
    if (['shot', 'chip', 'finesse', 'power', 'low'].includes(action.type)) match.stats[player.team].shots += 1;
    match.emit({
      type: ['shot', 'chip', 'finesse', 'power', 'low'].includes(action.type) ? 'shot' : 'kick',
      player, action: action.type, power, contactQuality, pressure, fatigue,
      curve, speed: shotSpeed, impulse, force, foot: action.foot, contactPoint,
      contactDistance: horizontalMiss, position: ball.position.clone(),
    });
  }

  passOptions(player, match) {
    const attack = ATTACK[player.team];
    const goalZ = attack * FIELD.halfLength;
    const options = [];
    for (const mate of match.players) {
      if (mate === player || mate.team !== player.team || mate.role === 'GK') continue;
      const distance = distance2D(player.position, mate.position);
      if (distance < 2.2 || distance > 26) continue;
      const forward = (mate.position.z - player.position.z) * attack;
      const goalDistance = Math.abs(goalZ - mate.position.z);
      let pressure = 0;
      let lane = Infinity;
      for (const opponent of match.players) {
        if (opponent.team === player.team) continue;
        pressure += Math.max(0, 1 - distance2D(opponent.position, mate.position) / 2.4);
        lane = Math.min(lane, pointSegmentDistance(opponent.position, player.position, mate.position));
      }
      const laneClear = clamp((lane - 0.35) / 2.2, 0, 1);
      const score = forward * 0.35 - goalDistance * 0.12 - pressure * 2.2
        - Math.abs(distance - 10) * 0.08 + laneClear * 2.4 + mate.skill * 0.25;
      options.push({ player: mate, score, distance, laneClear, pressure, forward });
    }
    options.sort((a, b) => b.score - a.score || a.player.id - b.player.id);
    return options;
  }

  bestPass(player, match) {
    return this.passOptions(player, match)[0]?.player || null;
  }
}

function _offset(a, b) {
  return _toOpponent.copy(a).sub(b).setY(0);
}

// Backwards-compatible factory name; it now returns a genuinely deterministic
// system and does not create or consume a random generator.
export function createDeterministicShooting() {
  return new ShootingSystem();
}
