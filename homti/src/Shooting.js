import * as THREE from 'three';
import { FIELD, SHOOTING } from './config.js';
import { clamp, distance2D, seededRandom, smoothstep } from './utils.js';

const ATTACK = [1, -1];
const _direction = new THREE.Vector3();
const _axis = new THREE.Vector3(0, 1, 0);
const _boot = new THREE.Vector3();
const _forward = new THREE.Vector3();
const _right = new THREE.Vector3();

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

/** Charge, explicit kick phases, contact-time aiming, passing and feints. */
export class ShootingSystem {
  constructor(random = Math.random) {
    this.random = random;
  }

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
    const type = forcedType || (input.chip ? 'chip' : 'shot');
    // These are intentions only. _contact() re-reads the current input and
    // physical state at the actual boot/ball contact, not at button release.
    return this.start(player, type, {
      power,
      aimX: input.moveX || 0,
      aimZ: input.moveZ || 0,
      curve: clamp((input.moveX || 0) * 0.85 + (this.random() - 0.5) * (1.1 - player.skill) * 0.32, -1, 1),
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
      target: options.target ? new THREE.Vector3(options.target.x, 0, options.target.z) : null,
      player,
      lungeApplied: false,
      feintEmitted: false,
      feintSide: options.feintSide || (this.random() > 0.5 ? 1 : -1),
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
      if (action.phase !== previousPhase && ['shot', 'chip', 'cross'].includes(action.type)) {
        match.emit({ type: 'shotPhase', phase: action.phase, player, action: action.type, time: action.time });
      }

      if (action.type === 'feint') {
        if (!action.feintEmitted && action.time >= action.contactAt) {
          action.feintEmitted = true;
          player.feintGrace = 0.35;
          match.emit({ type: 'feint', player, direction: action.feintSide, position: player.position.clone() });
        }
      } else if (!action.contacted && action.time >= action.contactAt) {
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
    if (action.type === 'tackle') {
      // Tackles are resolved only by Match capsule contact, never by a second
      // generic ball kick here. This keeps foul/clean-tackle decisions atomic.
      return;
    }

    // The striking boot and plant foot are derived from body orientation. The
    // ball must be inside the boot's contact capsule at contact time or it whiffs.
    _forward.set(Math.sin(player.facing), 0, Math.cos(player.facing));
    _right.set(Math.cos(player.facing), 0, -Math.sin(player.facing));
    _boot.copy(player.position).addScaledVector(_forward, 0.43).addScaledVector(_right, 0.16);
    const horizontalMiss = Math.hypot(ball.position.x - _boot.x, ball.position.z - _boot.z);
    const reach = SHOOTING.contactReach * (action.type === 'pass' ? 0.82 : 1);
    if (horizontalMiss > reach || ball.position.y > 1.65 || distance2D(player.position, ball.position) > 1.72) {
      match.emit({ type: 'whiff', player, reason: 'contact-capsule', distance: horizontalMiss });
      return;
    }

    const attack = ATTACK[player.team] || 1;
    const currentInput = match.controlledId === player.id ? match.input : null;
    const liveAimX = currentInput && Math.abs(currentInput.moveX || 0) + Math.abs(currentInput.moveZ || 0) > 0.08
      ? currentInput.moveX : action.aimX;
    const liveAimZ = currentInput && Math.abs(currentInput.moveX || 0) + Math.abs(currentInput.moveZ || 0) > 0.08
      ? currentInput.moveZ : action.aimZ;
    if (action.target) _direction.set(action.target.x - player.position.x, 0, action.target.z - player.position.z);
    else if (Math.abs(liveAimX) + Math.abs(liveAimZ) > 0.08) _direction.set(liveAimX, 0, liveAimZ);
    else _direction.copy(_forward);
    if (_direction.lengthSq() < 0.001) _direction.set(0, 0, attack);
    _direction.normalize();

    const speed = Math.hypot(player.velocity.x, player.velocity.z);
    const pressure = pressureOn(player, match);
    const fatigue = 1 - clamp(player.stamina, 0, 1);
    const distance = distance2D(player.position, ball.position);
    const contactQuality = clamp(1 - Math.abs(distance - SHOOTING.idealContactDistance) * 0.55, 0.55, 1);
    const error = SHOOTING.skillError * (1 - player.skill)
      + SHOOTING.speedError * speed + SHOOTING.pressureError * pressure
      + SHOOTING.fatigueError * fatigue + (1 - contactQuality) * 0.08;
    const angle = (this.random() - 0.5) * 2 * error;
    _direction.applyAxisAngle(_axis, angle);

    action.contactQuality = contactQuality;
    action.contactPower = clamp(action.power * contactQuality
      * (1 - fatigue * SHOOTING.staminaPower)
      * (1 - Math.min(0.30, pressure * SHOOTING.pressurePower)), 0.08, 1);
    const power = action.contactPower;
    const liveCurve = currentInput ? currentInput.moveX || 0 : 0;
    let shotSpeed = 9 + power * 8;
    let loft = 0.4 + power * 0.8;
    let curve = clamp(action.curve + liveCurve * SHOOTING.curveAtContact
      + (this.random() - 0.5) * error * (1 + pressure + fatigue), -1, 1);
    let backspin = 0;
    if (action.type === 'shot') {
      shotSpeed = SHOOTING.shotSpeedMin + power * (SHOOTING.shotSpeedMax - SHOOTING.shotSpeedMin);
      loft = 0.3 + power * 2.1;
    }
    if (action.type === 'chip') { shotSpeed = 7 + power * 7; loft = 4.6 + power * 2.2; backspin = 7; }
    if (action.type === 'pass') {
      shotSpeed = SHOOTING.passSpeedMin + power * (SHOOTING.passSpeedMax - SHOOTING.passSpeedMin);
      loft = 0.15; curve *= 0.2;
    }
    if (action.type === 'through') { shotSpeed = 12 + power * 7; loft = 0.3; }
    if (action.type === 'cross') { shotSpeed = 12 + power * 7; loft = 5.2; }
    if (action.type === 'clearance') { shotSpeed = 10 + power * 6; loft = 1.4; curve *= 0.2; }

    // Direction, power and spin are committed only here, at actual contact.
    ball.kick({
      direction: _direction,
      speed: shotSpeed * (0.88 + player.skill * 0.12),
      loft,
      curve,
      backspin,
      player,
      team: player.team,
    });
    ball.position.addScaledVector(_direction, 0.16);
    ball.position.y = Math.max(ball.position.y, ball.radius);
    action.bodyLean = (action.type === 'shot' ? 0.20 : 0.10) * contactQuality;
    match.ballOwner = null;
    match.possessionTeam = null;
    if (action.type === 'pass' || action.type === 'through' || action.type === 'cross') match.stats[player.team].passes += 1;
    if (action.type === 'shot' || action.type === 'chip') match.stats[player.team].shots += 1;
    match.emit({
      type: action.type === 'shot' || action.type === 'chip' ? 'shot' : 'kick',
      player, action: action.type, power, contactQuality, pressure, fatigue,
      curve, speed: shotSpeed, position: ball.position.clone(),
    });
  }

  bestPass(player, match) {
    const attack = ATTACK[player.team];
    const goalZ = attack * FIELD.halfLength;
    let best = null;
    let bestScore = -Infinity;
    for (const mate of match.players) {
      if (mate === player || mate.team !== player.team || mate.role === 'GK') continue;
      const distance = distance2D(player.position, mate.position);
      if (distance < 3 || distance > 24) continue;
      const forward = (mate.position.z - player.position.z) * attack;
      const goalDistance = Math.abs(goalZ - mate.position.z);
      let pressure = 0;
      for (const opponent of match.players) {
        if (opponent.team !== player.team && distance2D(opponent.position, mate.position) < 2.4) pressure += 1;
      }
      const score = forward * 0.35 - goalDistance * 0.12 - pressure * 4 - Math.abs(distance - 10) * 0.08 + this.random() * 0.4;
      if (score > bestScore) { bestScore = score; best = mate; }
    }
    return best;
  }
}

export function createDeterministicShooting(seed = 42) {
  return new ShootingSystem(seededRandom(seed));
}
