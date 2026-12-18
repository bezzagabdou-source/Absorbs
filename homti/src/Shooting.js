import * as THREE from 'three';
import { FIELD } from './config.js';
import { clamp, distance2D, seededRandom } from './utils.js';

const ATTACK = [1, -1];
const _direction = new THREE.Vector3();

/** Charge, contact timing, aiming, passing and shot variants. */
export class ShootingSystem {
  constructor(random = Math.random) {
    this.random = random;
  }

  beginCharge(player) {
    if (!player || player.role === 'GK' || player.fall > 0) return;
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
    return this.start(player, type, {
      power,
      aimX: input.moveX || 0,
      aimZ: input.moveZ || 0,
      curve: clamp((input.moveX || 0) * 0.85 + (this.random() - 0.5) * (1.1 - player.skill) * 0.32, -1, 1),
    });
  }

  start(player, type, options = {}) {
    if (!player || player.fall > 0) return null;
    const durations = { pass: 0.48, through: 0.55, chip: 0.72, shot: 0.68, cross: 0.72, tackle: 0.62, clearance: 0.58 };
    const contacts = { pass: 0.18, through: 0.20, chip: 0.25, shot: 0.27, cross: 0.25, tackle: 0.22, clearance: 0.20 };
    const action = {
      type,
      time: 0,
      duration: durations[type] || 0.6,
      contactAt: contacts[type] || 0.22,
      contacted: false,
      power: clamp(options.power ?? 0.65, 0.12, 1),
      aimX: options.aimX || 0,
      aimZ: options.aimZ || 0,
      curve: options.curve || 0,
      target: options.target ? new THREE.Vector3(options.target.x, 0, options.target.z) : null,
      player,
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
      if (!action.contacted && action.time >= action.contactAt) {
        action.contacted = true;
        this._contact(action, match);
      }
      if (action.time >= action.duration) {
        if (action.type === 'tackle' && !action.tackleResolved) match.emit({ type: 'whiff', player });
        player.action = null;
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
    // A whiff is possible if the opponent moved the ball away during wind-up.
    if (distance2D(player.position, ball.position) > 1.65 || ball.position.y > 1.65) {
      match.emit({ type: 'whiff', player });
      return;
    }

    const attack = ATTACK[player.team] || 1;
    if (action.target) _direction.set(action.target.x - player.position.x, 0, action.target.z - player.position.z);
    else if (Math.abs(action.aimX) + Math.abs(action.aimZ) > 0.08) _direction.set(action.aimX, 0, action.aimZ);
    else _direction.set(0, 0, attack);
    if (_direction.lengthSq() < 0.001) _direction.set(0, 0, attack);
    _direction.normalize();

    // Small skill-based error; better players produce tighter distributions.
    const error = (1.05 - player.skill) * 0.12;
    const angle = (this.random() - 0.5) * error;
    _direction.applyAxisAngle(new THREE.Vector3(0, 1, 0), angle);

    let speed = 9 + action.power * 8;
    let loft = 0.4 + action.power * 0.8;
    let curve = action.curve;
    let backspin = 0;
    if (action.type === 'shot') { speed = 10 + action.power * 15; loft = 0.3 + action.power * 2.1; }
    if (action.type === 'chip') { speed = 7 + action.power * 7; loft = 4.6 + action.power * 2.2; backspin = 7; }
    if (action.type === 'pass') { speed = 8 + action.power * 6; loft = 0.15; curve *= 0.2; }
    if (action.type === 'through') { speed = 12 + action.power * 7; loft = 0.3; }
    if (action.type === 'cross') { speed = 12 + action.power * 7; loft = 5.2; }
    if (action.type === 'clearance') { speed = 10 + action.power * 6; loft = 1.4; curve *= 0.2; }
    if (action.type === 'tackle') { speed = 5 + action.power * 5; loft = 1.2; }

    ball.kick({
      direction: _direction,
      speed: speed * (0.88 + player.skill * 0.12),
      loft,
      curve,
      backspin,
      player,
      team: player.team,
    });
    // Nudge the ball to the contact edge so it does not intersect the boot.
    ball.position.addScaledVector(_direction, 0.16);
    match.ballOwner = null;
    match.possessionTeam = null;
    if (action.type === 'pass' || action.type === 'through' || action.type === 'cross') match.stats[player.team].passes += 1;
    if (action.type === 'shot' || action.type === 'chip') match.stats[player.team].shots += 1;
    match.emit({ type: action.type === 'shot' || action.type === 'chip' ? 'shot' : 'kick', player, action: action.type, power: action.power, position: ball.position.clone() });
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
