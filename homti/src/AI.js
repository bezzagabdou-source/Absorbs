import * as THREE from 'three';
import { FIELD, FORMATION, MOVEMENT, PLAYER_NAMES } from './config.js';
import { clamp, distance2D } from './utils.js';

const _target = new THREE.Vector3();
const _direction = new THREE.Vector3();

export function createPlayers(random = Math.random) {
  const players = [];
  for (let team = 0; team < 2; team += 1) {
    FORMATION.forEach((slot, index) => {
      const id = team * 5 + index;
      const height = 1.64 + random() * 0.23;
      const bulk = 0.90 + random() * 0.18;
      players.push({
        id, team, index, role: slot.role,
        name: PLAYER_NAMES[id].trim(),
        number: index === 0 ? 1 : [4, 5, 8, 10][index - 1],
        skill: clamp(0.58 + random() * 0.34 + (slot.role === 'FWD' ? 0.05 : 0), 0.45, 0.96),
        height,
        bulk,
        radius: FIELD.playerRadius * (0.90 + bulk * 0.10),
        position: new THREE.Vector3(slot.x * (team ? -1 : 1), 0, slot.z * (team ? -1 : 1)),
        velocity: new THREE.Vector3(),
        desired: new THREE.Vector3(),
        facing: team === 0 ? 0 : Math.PI,
        stamina: 1,
        charge: null,
        action: null,
        fall: 0,
        recovering: 0,
        balance: 1,
        diveHeight: 0,
        aiState: 'FORMATION',
        aiTimer: random() * 0.35,
        touchCooldown: random() * 0.2,
        idleTime: 0,
        lastKickTeam: null,
      });
    });
  }
  return players;
}

function formationTarget(player, match, out) {
  const slot = FORMATION[player.index];
  const side = player.team === 0 ? 1 : -1;
  // World-Z is shared by both teams: positive advance shifts team 0 forward
  // and team 1 backward only through its mirrored home slot, not a second flip.
  const ballAdvance = clamp(match.ball.position.z * side / FIELD.halfLength, -1, 1);
  out.set(
    slot.x * side + match.ball.position.x * 0.18,
    0,
    slot.z * side + ballAdvance * side * (slot.role === 'DEF' ? 3.5 : 5.5),
  );
  return out;
}

function nearestOpponent(player, match) {
  let nearest = null;
  let distance = Infinity;
  for (const other of match.players) {
    if (other.team === player.team) continue;
    const d = distance2D(player.position, other.position);
    if (d < distance) { distance = d; nearest = other; }
  }
  return { player: nearest, distance };
}

function setDesired(player, target, speed) {
  player.desired.copy(target).sub(player.position);
  player.desired.y = 0;
  const distance = player.desired.length();
  if (distance < 0.12) player.desired.set(0, 0, 0);
  else player.desired.multiplyScalar(Math.min(speed, distance * 3.2) / distance);
}

/** Finite-state team AI: ATTACK, SUPPORT, PRESS, MARK and FORMATION. */
export class FootballAI {
  update(match, dt, controlledId = null) {
    // An idle human keeps the same controlled player, but that player may use
    // the team AI after a short grace period. This is assistance, not the old
    // automatic possession/restart switching that took control away from users.
    let assistedControlId = controlledId;
    if (controlledId !== null && match.state === 'playing') {
      const controlled = match.players.find((player) => player.id === controlledId);
      const input = match.input || {};
      const engaged = Math.abs(input.moveX || 0) + Math.abs(input.moveZ || 0) > 0.04
        || input.sprint || input.chip || input.switchPressed || input.passPressed
        || input.chipPressed || input.feintPressed || input.shootPressed
        || input.shootReleased || input.tacklePressed;
      if (controlled) {
        controlled.idleTime = engaged ? 0 : (controlled.idleTime || 0) + dt;
        if (controlled.idleTime >= 0.65) assistedControlId = null;
      }
    }
    if (match.pendingRestart) {
      for (const player of match.players) {
        player.desired.set(0, 0, 0);
        player.aiState = 'RESTART';
      }
      return;
    }
    const pressers = [null, null];
    const pressDistances = [Infinity, Infinity];
    for (const player of match.players) {
      if (player.role === 'GK' || (player.id === assistedControlId && match.state === 'playing')) continue;
      const d = distance2D(player.position, match.ball.position);
      if (d < pressDistances[player.team]) { pressDistances[player.team] = d; pressers[player.team] = player; }
    }

    for (const player of match.players) {
      player.aiTimer -= dt;
      if (player.id === assistedControlId && match.state === 'playing') {
        this._controlled(player, match);
        continue;
      }
      if (player.role === 'GK') {
        player.aiState = 'KEEP';
        match.goalkeeper.update(player, match, dt);
        continue;
      }
      if (player.fall > 0 || player.recovering > 0) {
        player.desired.set(0, 0, 0);
        continue;
      }

      const owner = match.ballOwner;
      const weHaveBall = owner?.team === player.team;
      const theyHaveBall = owner && owner.team !== player.team;

      if (owner === player) {
        player.aiState = 'ATTACK';
        this._carrier(player, match);
      } else if (theyHaveBall) {
        if (pressers[player.team] === player) {
          player.aiState = 'PRESS';
          _target.copy(owner?.position || match.ball.position);
          setDesired(player, _target, MOVEMENT.sprintSpeed * 0.92);
          const tackleDistance = owner ? distance2D(player.position, owner.position) : Infinity;
          if (owner && tackleDistance < 1.42 && tackleDistance > 0.55 && !player.action && player.touchCooldown <= 0 && owner.fall <= 0) {
            const aimX = owner.position.x - player.position.x;
            const aimZ = owner.position.z - player.position.z;
            match.shooting.start(player, 'tackle', { power: 0.76, aimX, aimZ });
            match.stats[player.team].tackles += 1;
            player.touchCooldown = 0.85 + thisRandom(match) * 0.55;
          }
        } else {
          player.aiState = 'MARK';
          this._mark(player, match);
        }
      } else if (weHaveBall) {
        player.aiState = player.role === 'FWD' ? 'RUN' : 'SUPPORT';
        this._support(player, match);
      } else if (pressers[player.team] === player || (player.role === 'FWD' && pressDistances[player.team] < 7)) {
        player.aiState = 'CHASE';
        _target.copy(match.ball.position);
        setDesired(player, _target, MOVEMENT.runSpeed * 1.08);
      } else {
        player.aiState = 'FORMATION';
        formationTarget(player, match, _target);
        setDesired(player, _target, MOVEMENT.runSpeed * 0.72);
      }
    }
  }

  _controlled(player, match) {
    const input = match.input;
    const side = player.team === 0 ? 1 : -1;
    player.desired.set((input.moveX || 0) * side, 0, (input.moveZ || 0) * side);
    if (player.desired.lengthSq() > 1) player.desired.normalize();
    const sprint = input.sprint && player.stamina > 0.04 && !player.action;
    const strength = Math.min(1, player.desired.length());
    let speed = sprint ? MOVEMENT.sprintSpeed : MOVEMENT.runSpeed;
    if (!sprint && strength < 0.55) {
      speed = MOVEMENT.walkSpeed + (MOVEMENT.runSpeed - MOVEMENT.walkSpeed) * (strength / 0.55);
      player.desired.multiplyScalar(strength / 0.55);
    }
    // Fatigue reduces top speed as well as acceleration; analog input remains stable.
    player.desired.multiplyScalar(speed * (0.82 + 0.18 * clamp(player.stamina, 0, 1)));
    player.aiState = sprint ? 'SPRINT' : 'USER';
  }

  _carrier(player, match) {
    const attack = player.team === 0 ? 1 : -1;
    const goal = new THREE.Vector3(0, 0, attack * FIELD.halfLength);
    const goalDistance = distance2D(player.position, goal);
    const pressure = nearestOpponent(player, match);

    if (player.aiTimer <= 0 && !player.action) {
      if (goalDistance < 19 && Math.abs(player.position.x) < 13 && thisRandom(match) < 0.62 + player.skill * 0.30) {
        const shotTarget = goal.clone();
        const corner = FIELD.goalWidth / 2 - 0.35 - thisRandom(match) * 0.55;
        shotTarget.x = (thisRandom(match) < 0.5 ? -1 : 1) * corner;
        match.shooting.start(player, 'shot', { target: shotTarget, power: clamp(goalDistance / 15, 0.35, 0.95), curve: (thisRandom(match) - 0.5) * 0.7 });
        player.aiTimer = 0.8;
      } else if (pressure.distance < 1.65 || thisRandom(match) < 0.08) {
        const mate = match.shooting.bestPass(player, match);
        if (mate) {
          const lead = mate.velocity.clone().multiplyScalar(0.28);
          match.shooting.start(player, pressure.distance < 1.5 ? 'through' : 'pass', { target: mate.position.clone().add(lead), power: 0.62 });
          player.aiTimer = 0.65;
        }
      } else player.aiTimer = 0.12 + thisRandom(match) * 0.16;
    }

    _direction.copy(goal).sub(player.position).setY(0).normalize();
    if (pressure.distance < 2.2 && pressure.player) {
      const away = player.position.clone().sub(pressure.player.position).setY(0).normalize();
      _direction.addScaledVector(away, 0.85).normalize();
    }
    const speed = player.action ? MOVEMENT.runSpeed * 0.32 : MOVEMENT.runSpeed * (0.82 + player.skill * 0.18);
    player.desired.copy(_direction).multiplyScalar(speed);
  }

  _support(player, match) {
    formationTarget(player, match, _target);
    const attack = player.team === 0 ? 1 : -1;
    if (player.role === 'FWD') {
      _target.z += attack * 4.5;
      _target.x += Math.sin(match.time * 0.7 + player.id) * 3.2;
    } else if (player.role === 'MID') {
      _target.lerp(match.ballOwner.position, 0.28);
    }
    _target.x = clamp(_target.x, -FIELD.halfWidth + 1, FIELD.halfWidth - 1);
    _target.z = clamp(_target.z, -FIELD.halfLength + 1.5, FIELD.halfLength - 1.5);
    setDesired(player, _target, MOVEMENT.runSpeed * 0.88);
  }

  _mark(player, match) {
    let mark = null;
    let best = Infinity;
    const home = formationTarget(player, match, new THREE.Vector3());
    for (const opponent of match.players) {
      if (opponent.team === player.team || opponent.role === 'GK') continue;
      const d = distance2D(home, opponent.position);
      if (d < best) { best = d; mark = opponent; }
    }
    if (mark && best < 8) {
      _target.copy(mark.position).lerp(match.ball.position, 0.18);
      // Stay goalside of the marked attacker.
      _target.z += (player.team === 0 ? -0.8 : 0.8);
    } else formationTarget(player, match, _target);
    setDesired(player, _target, MOVEMENT.runSpeed * 0.86);
  }
}

function thisRandom(match) {
  return match.random();
}
