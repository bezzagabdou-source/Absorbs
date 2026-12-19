import * as THREE from 'three';
import { AI, FIELD, FORMATION, FORMATIONS, MOVEMENT, PLAYER_NAMES, PRO } from './config.js';
import { clamp, distance2D, screenDirectionToWorld } from './utils.js';

const _target = new THREE.Vector3();
const _direction = new THREE.Vector3();
const _away = new THREE.Vector3();
const _home = new THREE.Vector3();
const _separation = new THREE.Vector3();

function hash32(value) {
  let x = value >>> 0;
  x ^= x >>> 16; x = Math.imul(x, 0x7feb352d);
  x ^= x >>> 15; x = Math.imul(x, 0x846ca68b);
  return (x ^ (x >>> 16)) >>> 0;
}

function seededUnit(seed, id, salt) {
  return hash32((seed >>> 0) ^ Math.imul(id + 1, 0x9e3779b1) ^ salt) / 4294967296;
}

const FORMATION_CACHE = new Map();

/** Normalize every formation to real world-x/z slots for creation and resets. */
export function formationSlots(name = '5v5') {
  if (FORMATION_CACHE.has(name)) return FORMATION_CACHE.get(name);
  let slots;
  if (name === '5v5' || !FORMATIONS[name]) {
    slots = FORMATION.map((slot, index) => ({
      ...slot,
      line: slot.line ?? (slot.role === 'GK' ? 0 : slot.role === 'DEF' ? 1 : slot.role === 'MID' ? 2 : 3),
      lane: slot.lane ?? (slot.x / AI.width),
      index,
    }));
  } else {
    slots = FORMATIONS[name].map((slot, index) => {
      const roleZ = slot.role === 'GK' ? -FIELD.halfLength + 1.8
        : slot.role === 'DEF' ? -FIELD.halfLength * 0.48
          : slot.role === 'MID' ? -FIELD.halfLength * 0.08 : FIELD.halfLength * 0.38;
      return { ...slot, x: slot.lane * AI.width, z: roleZ, index };
    });
  }
  const frozen = Object.freeze(slots.map((slot) => Object.freeze(slot)));
  FORMATION_CACHE.set(name, frozen);
  return frozen;
}

/** Deterministic attributes: a seed changes attributes, never frame-by-frame dice. */
export function createPlayers(options = null) {
  const settings = options && typeof options === 'object' ? options : {};
  const formation = typeof options === 'string' ? options : settings.formation || '5v5';
  const seed = (typeof options === 'number' ? options : settings.seed ?? 0x48D17) >>> 0;
  const slots = formationSlots(formation);
  const teamSize = slots.length;
  const players = [];
  for (let team = 0; team < 2; team += 1) {
    slots.forEach((slot, index) => {
      const id = team * teamSize + index;
      const height = 1.64 + seededUnit(seed, id, 0x13579bdf) * 0.23;
      const bulk = 0.90 + seededUnit(seed, id, 0x2468ace1) * 0.18;
      const skill = clamp(0.58 + seededUnit(seed, id, 0x51ed270b) * 0.34 + (slot.role === 'FWD' ? 0.05 : 0), 0.45, 0.96);
      players.push({
        id, team, index, role: slot.role,
        name: (PLAYER_NAMES[id % PLAYER_NAMES.length] || `Player ${id + 1}`).trim(),
        number: formation === '5v5' ? (index === 0 ? 1 : [4, 5, 8, 10][index - 1]) : index + 1,
        skill,
        height,
        bulk,
        preferredFoot: seededUnit(seed, id, 0x68e31da4) > 0.5 ? 'Right' : 'Left',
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
        aiTimer: (id % 5) * 0.04,
        touchCooldown: 0,
        tackleCooldown: 0,
        contactCooldown: id * 0.017,
        gaitPhase: (id * 0.137 + seededUnit(seed, id, 0x9e3779b9) * 0.08) % 1,
        idleTime: 0,
        lastKickTeam: null,
        lastDecisionAt: -Infinity,
        utilityChoice: null,
        utilityScore: 0,
        matchGoals: 0,
      });
    });
  }
  return players;
}

/** Return a real template when an 11-a-side tactical simulation requests it. */
export function formationTemplate(name = '5v5', teamSize = 5) {
  const slots = formationSlots(name);
  return slots.length === teamSize ? slots : null;
}

function slotFor(player, match) {
  return formationSlots(match.formation)[player.index] || FORMATION[0];
}

function formationTarget(player, match, out) {
  const slot = slotFor(player, match);
  const side = player.team === 0 ? 1 : -1;
  const ballAdvance = clamp(match.ball.position.z * side / FIELD.halfLength, -1, 1);
  const shape = match.teamShape?.[player.team] || {};
  const compact = shape.compactness ?? AI.lineCompactness;
  const width = shape.width ?? AI.width;
  const depth = shape.depth ?? AI.depth;
  const roleDepth = slot.role === 'DEF' ? 6 : slot.role === 'MID' ? 8 : 10;
  let x = (slot.x ?? slot.lane * width) * side + match.ball.position.x * 0.18 * compact;
  let z = (slot.z ?? (-FIELD.halfLength + 2.2 + (slot.line || 0) * depth)) * side
    + ballAdvance * side * roleDepth * compact;
  // A deterministic defensive line and offside trap: the line steps up only
  // when the opponent carrier is in front of it, never on a random timer.
  if (slot.role === 'DEF' && match.ballOwner && match.ballOwner.team !== player.team) {
    const line = shape.defensiveLine ?? AI.defensiveLineZ;
    const trapZ = (match.ball.position.z - side * (line + AI.offsideMargin)) * side;
    if (Math.abs(match.ball.position.z) < FIELD.halfLength * 0.72) z = clamp(trapZ * side, -FIELD.halfLength + 2, FIELD.halfLength - 2);
  }
  out.set(clamp(x, -FIELD.halfWidth + 0.8, FIELD.halfWidth - 0.8), 0,
    clamp(z, -FIELD.halfLength + 1.2, FIELD.halfLength - 1.2));
  return out;
}

function nearestOpponent(player, match) {
  let nearest = null;
  let distance = Infinity;
  for (const other of match.players) {
    if (other.team === player.team) continue;
    const d = distance2D(player.position, other.position);
    if (d < distance || (d === distance && other.id < nearest?.id)) { distance = d; nearest = other; }
  }
  return { player: nearest, distance };
}

function setDesired(player, target, speed, match, dt = 1 / 120) {
  _direction.copy(target).sub(player.position).setY(0);
  const distance = _direction.length();
  if (distance < 0.12) _direction.set(0, 0, 0);
  else _direction.multiplyScalar(Math.min(speed, distance * 3.2) / distance);
  // Seek/arrive plus local separation. The authoritative integrator supplies
  // acceleration limiting, so this cannot teleport or create a steering spike.
  _separation.set(0, 0, 0);
  for (const other of match.players) {
    if (other === player) continue;
    const d = distance2D(player.position, other.position);
    if (d <= 0.0001 || d >= AI.separationRadius) continue;
    _away.copy(player.position).sub(other.position).setY(0).normalize();
    _separation.addScaledVector(_away, (1 - d / AI.separationRadius) * MOVEMENT.separationStrength);
  }
  _direction.add(_separation);
  // The authoritative movement integrator provides the smoothing/acceleration
  // limit every 120 Hz step; decisions themselves remain at 10 Hz.
  player.desired.copy(_direction);
}

/** Explicit FSM + deterministic utility AI with 10 Hz team decisions. */
export class FootballAI {
  constructor() {
    this.reset();
  }

  reset() {
    this.clock = 0;
    this.lastMatchTime = -1;
    this.decisionCount = 0;
  }

  update(match, dt, controlledId = null) {
    // The user's player is ALWAYS fully user-driven: when the stick is released
    // he stands still and holds the ball. The old idle "assist" handed him back
    // to the AI after 0.65 s (it then shot, passed or ran on its own), which is
    // exactly the unpredictable behaviour the player must never see.
    const assistedControlId = controlledId;
    if (match.pendingRestart) {
      for (const player of match.players) {
        player.desired.set(0, 0, 0);
        player.aiState = 'RESTART';
      }
      return;
    }

    this.clock += dt;
    // Direct deterministic test/step calls at the same match timestamp are an
    // explicit decision tick. Live frames advance time and are limited to 10 Hz.
    const repeatedTimestamp = match.time === this.lastMatchTime;
    const teamDecision = this.clock + 1e-9 >= AI.decisionInterval || repeatedTimestamp || this.decisionCount === 0;
    this.lastMatchTime = match.time;
    if (teamDecision) { this.clock = 0; this.decisionCount += 1; }

    const pressers = this._pressers(match, assistedControlId);
    for (const player of match.players) {
      player.aiTimer = Math.max(0, (player.aiTimer || 0) - dt);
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
      if (!teamDecision) continue; // steering persists between 10 Hz decisions
      this._decide(player, match, pressers, dt);
    }
    this._updateTeamShape(match);
  }

  _pressers(match, controlledId) {
    const result = [ [], [] ];
    for (let team = 0; team < 2; team += 1) {
      const candidates = match.players.filter((player) => player.team === team && player.role !== 'GK'
        && player.id !== controlledId && player.fall <= 0 && player.recovering <= 0)
        .map((player) => ({ player, distance: distance2D(player.position, match.ball.position) }))
        .sort((a, b) => a.distance - b.distance || a.player.id - b.player.id);
      for (const candidate of candidates) {
        if (result[team].length >= AI.maxPressers) break;
        // One nearest presser always; a second only when actually close enough
        // to cover the ball, avoiding a whole-team swarm.
        if (result[team].length === 1 && candidate.distance > 3.8) break;
        result[team].push(candidate.player);
      }
    }
    return result;
  }

  _decide(player, match, pressers, dt) {
    const owner = match.ballOwner;
    const weHaveBall = owner?.team === player.team;
    const theyHaveBall = owner && owner.team !== player.team;
    if (owner === player) {
      player.aiState = 'ATTACK';
      this._carrier(player, match, dt);
    } else if (theyHaveBall) {
      const pressIndex = pressers[player.team].indexOf(player);
      if (pressIndex === 0) {
        player.aiState = 'PRESS';
        _target.copy(owner?.position || match.ball.position);
        setDesired(player, _target, MOVEMENT.sprintSpeed * AI.pressSpeedRatio, match, dt);
        const tackleDistance = owner ? distance2D(player.position, owner.position) : Infinity;
        const tackleScore = (1.42 - tackleDistance) + player.skill * 0.22
          + Math.hypot(player.velocity.x, player.velocity.z) * 0.025;
        // The short reception grace protects the human carrier from an
        // unavoidable instant tackle. AI-vs-AI carriers still contest normally.
        const possessionGrace = owner?.id === match.controlledId && owner.possessionStartedAt != null
          && match.time - owner.possessionStartedAt < AI.tackleGrace;
        if (owner && !possessionGrace && tackleDistance < AI.tackleRange && tackleDistance > AI.tackleMinDistance && !player.action
          && player.touchCooldown <= 0 && player.tackleCooldown <= 0 && match.freeKickTimer <= 0
          && owner.fall <= 0 && tackleScore > 0.18) {
          const aimX = owner.position.x - player.position.x;
          const aimZ = owner.position.z - player.position.z;
          match.shooting.start(player, 'tackle', { power: 0.62, aimX, aimZ });
          match.stats[player.team].tackles += 1;
          player.touchCooldown = 0.95 + player.skill * 0.25;
          player.tackleCooldown = 2.6 + player.skill * 0.8;
          player.lastDecision = { type: 'tackle', score: tackleScore, time: match.time };
        }
      } else if (pressIndex === 1) {
        player.aiState = 'COVER';
        this._cover(player, match, dt);
      } else if (player.role === 'FWD') {
        // Forwards contain high and preserve a counter-attack outlet instead of
        // dropping every non-pressing striker into a deep marking block.
        player.aiState = 'CONTAIN';
        this._contain(player, match, dt);
      } else {
        player.aiState = 'MARK';
        this._mark(player, match, dt);
      }
    } else if (weHaveBall) {
      player.aiState = player.role === 'FWD' ? 'RUN' : 'SUPPORT';
      this._support(player, match, dt);
    } else if (pressers[player.team].includes(player)) {
      player.aiState = 'CHASE';
      _target.copy(match.ball.position);
      setDesired(player, _target, MOVEMENT.runSpeed * 1.08, match, dt);
    } else {
      player.aiState = 'FORMATION';
      formationTarget(player, match, _target);
      setDesired(player, _target, MOVEMENT.runSpeed * 0.72, match, dt);
    }
  }

  _controlled(player, match) {
    const input = match.input;
    const direction = screenDirectionToWorld(input.moveX, input.moveZ, player.team);
    player.desired.set(direction.x, 0, direction.z);
    if (player.desired.lengthSq() > 1) player.desired.normalize();
    const sprint = input.sprint && player.stamina > 0.04 && !player.action;
    const strength = Math.min(1, player.desired.length());
    let speed = sprint ? MOVEMENT.sprintSpeed : MOVEMENT.runSpeed;
    if (!sprint && strength < 0.55) {
      speed = MOVEMENT.walkSpeed + (MOVEMENT.runSpeed - MOVEMENT.walkSpeed) * (strength / 0.55);
      player.desired.multiplyScalar(strength / 0.55);
    }
    player.desired.multiplyScalar(speed * (0.82 + 0.18 * clamp(player.stamina, 0, 1)));
    player.aiState = sprint ? 'SPRINT' : 'USER';
    // Jockey: contain stance, slow and agile, body kept facing the ball carrier.
    player.jockeyTarget = null;
    player.agility = 1;
    player.shielding = false;
    if (input.jockey && !sprint && match.ballOwner !== player) {
      const cap = PRO.jockeySpeed;
      if (player.desired.length() > cap) player.desired.setLength(cap);
      player.agility = PRO.jockeyAgility;
      player.jockeyTarget = match.ballOwner && match.ballOwner.team !== player.team ? match.ballOwner.position : match.ball.position;
      player.aiState = 'JOCKEY';
    } else if (input.shield && match.ballOwner === player) {
      const cap = PRO.shieldSpeed;
      if (player.desired.length() > cap) player.desired.setLength(cap);
      player.shielding = true;
      player.aiState = 'SHIELD';
    }
  }

  _carrier(player, match, dt) {
    const attack = player.team === 0 ? 1 : -1;
    const goal = _target.set(0, 0, attack * FIELD.halfLength);
    const goalDistance = distance2D(player.position, goal);
    const pressure = nearestOpponent(player, match);
    if (player.aiTimer <= 0 && !player.action) {
      const options = this._utilityOptions(player, match, goalDistance, pressure.distance);
      const choice = options.sort((a, b) => b.score - a.score || a.type.localeCompare(b.type))[0];
      // Keep player references out of stored diagnostics. A pass option points
      // at a teammate whose own options can point back, which otherwise creates
      // circular JSON in goal payloads and browser diagnostics.
      const diagnosticOptions = options.map((option) => ({
        type: option.type, score: option.score, shotType: option.shotType,
        passType: option.passType, power: option.power, mateId: option.mate?.id ?? null,
      }));
      player.utilityScores = diagnosticOptions;
      player.lastDecision = { type: choice?.type || 'dribble', scores: diagnosticOptions, time: match.time };
      if (choice?.type === 'shot') {
        const keeper = match.players.find((mate) => mate.team !== player.team && mate.role === 'GK');
        const targetSide = keeper && Math.abs(keeper.position.x) > 0.15
          ? (keeper.position.x > 0 ? -1 : 1) : (player.position.x > 0 ? -1 : 1);
        const shotTarget = new THREE.Vector3(targetSide * (FIELD.goalWidth / 2 - 0.42), 0, attack * FIELD.halfLength);
        match.shooting.start(player, choice.shotType || 'shot', {
          target: shotTarget, power: clamp(goalDistance / 15, 0.35, 0.98),
          curve: clamp((player.id % 2 === 0 ? 1 : -1) * (1 - player.skill) * 0.16, -0.3, 0.3),
        });
      } else if (choice?.type === 'pass' && choice.mate) {
        const lead = choice.mate.velocity.clone().multiplyScalar(0.28);
        match.shooting.start(player, choice.passType || 'pass', {
          target: choice.mate.position.clone().add(lead), power: choice.power || 0.62,
        });
      }
      player.utilityChoice = choice?.type || 'dribble';
      player.utilityScore = choice?.score || 0;
      player.aiTimer = clamp(0.46 - player.skill * 0.20 + (1.65 - Math.min(1.65, pressure.distance)) * 0.04, 0.2, 0.5);
      player.lastDecisionAt = match.time;
    }

    _direction.set(0, 0, attack * FIELD.halfLength).sub(player.position).setY(0).normalize();
    if (pressure.distance < 2.2 && pressure.player) {
      _away.copy(player.position).sub(pressure.player.position).setY(0).normalize();
      _direction.addScaledVector(_away, 0.85).normalize();
    }
    const speed = player.action ? MOVEMENT.runSpeed * 0.32 : MOVEMENT.runSpeed * (0.82 + player.skill * 0.18);
    player.desired.copy(_direction.multiplyScalar(speed));
  }

  _utilityOptions(player, match, goalDistance, pressureDistance) {
    const attack = player.team === 0 ? 1 : -1;
    const pressure = clamp(1 - pressureDistance / 3, 0, 1);
    const roleShot = player.role === 'FWD' ? 0.20 : player.role === 'DEF' ? -0.42 : 0;
    const rolePass = player.role === 'DEF' ? 0.30 : player.role === 'MID' ? 0.18 : 0;
    const shotRange = Math.min(AI.shotRange, FIELD.halfLength * 0.68);
    const shotScore = AI.shotWeight * (1.22 - goalDistance / Math.max(18, shotRange * 1.10) + player.skill * 0.38
      + roleShot - pressure * 0.62 - Math.abs(player.position.x) / FIELD.halfWidth * 0.22);
    const passes = match.shooting.passOptions(player, match);
    const bestPass = passes[0];
    // Judge the actual lane and receiver, rather than letting a long shot or a
    // double-counted goal-distance penalty suppress every pass.
    const passScore = bestPass ? AI.passWeight * (0.68 + rolePass + bestPass.laneClear * 1.15
      + clamp(bestPass.forward / 14, -0.25, 0.45) * 0.30 - pressure * 0.18
      + clamp(bestPass.score * 0.08, -0.55, 0.35)
      - Math.max(0, bestPass.distance - 18) * 0.025) : -Infinity;
    const space = clamp((FIELD.halfLength - Math.abs(player.position.z)) / FIELD.halfLength, 0, 1);
    const dribbleScore = AI.dribbleWeight * (0.34 + space * 0.38 + player.skill * 0.18 - pressure * 0.90);
    const options = [
      { type: 'shot', score: goalDistance < shotRange ? shotScore : -Infinity,
        shotType: goalDistance < 9 && player.role === 'FWD' && player.skill > 0.72
          ? 'finesse'
          : goalDistance > shotRange * 0.58 ? 'low' : 'shot' },
      { type: 'pass', score: passScore, mate: bestPass?.player, passType: bestPass && Math.abs(bestPass.player.position.x) > FIELD.halfWidth * 0.68 ? 'cross' : pressureDistance < 1.5 && bestPass?.forward > 2 ? 'through' : 'pass', power: clamp((bestPass?.distance || 8) / 30, 0.35, 0.9) },
      { type: 'dribble', score: dribbleScore },
    ];
    // Hysteresis favors the previous utility only by a small explicit margin.
    for (const option of options) if (option.type === player.utilityChoice) option.score += AI.switchHysteresis;
    return options;
  }

  _support(player, match, dt) {
    formationTarget(player, match, _target);
    const attack = player.team === 0 ? 1 : -1;
    if (player.role === 'FWD') {
      // Off-ball run is triggered by a clear forward lane, not a random timer.
      const laneClear = match.players.filter((p) => p.team !== player.team)
        .every((p) => distance2D(p.position, _target) > 1.4);
      _target.z += attack * (laneClear ? 4.5 : 1.4);
      _target.x += clamp(match.ball.position.x - player.position.x, -2.5, 2.5) * 0.35;
    } else if (player.role === 'MID' && match.ballOwner) {
      _target.lerp(match.ballOwner.position, 0.28);
    }
    _target.x = clamp(_target.x, -FIELD.halfWidth + 1, FIELD.halfWidth - 1);
    _target.z = clamp(_target.z, -FIELD.halfLength + 1.5, FIELD.halfLength - 1.5);
    setDesired(player, _target, MOVEMENT.runSpeed * 0.88, match, dt);
  }

  _contain(player, match, dt) {
    formationTarget(player, match, _target);
    const attack = player.team === 0 ? 1 : -1;
    _target.z += attack * 3.5;
    const owner = match.ballOwner;
    if (owner && distance2D(player.position, owner.position) < 9) {
      // Close enough to delay the carrier, but still goalside of the ball only
      // when that does not sacrifice the striker's high starting position.
      _target.lerp(owner.position, 0.28);
    }
    _target.x = clamp(_target.x, -FIELD.halfWidth + 1, FIELD.halfWidth - 1);
    const minZ = player.team === 0 ? -FIELD.halfLength * 0.25 : -FIELD.halfLength + 1.5;
    const maxZ = player.team === 0 ? FIELD.halfLength - 1.5 : FIELD.halfLength * 0.25;
    _target.z = clamp(_target.z, minZ, maxZ);
    setDesired(player, _target, MOVEMENT.runSpeed * 0.80, match, dt);
  }

  _mark(player, match, dt) {
    let mark = null;
    let best = Infinity;
    const home = formationTarget(player, match, _home);
    const rank = { DEF: 1, MID: 2, FWD: 3 };
    const preferredRank = player.role === 'DEF' ? 3 : 2;
    for (const opponent of match.players) {
      if (opponent.team === player.team || opponent.role === 'GK') continue;
      // Defenders prioritise strikers, midfielders prioritise central midfield
      // runners; distance alone must not drag every defender to the same man.
      const rolePenalty = Math.abs((rank[opponent.role] || 2) - preferredRank) * 1.25;
      const d = distance2D(home, opponent.position) + rolePenalty;
      if (d < best || (d === best && opponent.id < mark?.id)) { best = d; mark = opponent; }
    }
    if (mark && best < 8) {
      _target.copy(mark.position).lerp(match.ball.position, 0.18);
      _target.z += player.team === 0 ? -0.8 : 0.8; // goalside
    } else formationTarget(player, match, _target);
    setDesired(player, _target, MOVEMENT.runSpeed * 0.86, match, dt);
  }

  _cover(player, match, dt) {
    const owner = match.ballOwner;
    if (!owner) { formationTarget(player, match, _target); }
    else {
      // Cover the most dangerous passing lane while staying goalside.
      const mate = match.shooting.bestPass(owner, match);
      _target.copy(mate?.position || owner.position).lerp(match.ball.position, 0.42);
      _target.z += player.team === 0 ? -0.65 : 0.65;
    }
    setDesired(player, _target, MOVEMENT.runSpeed * 0.92, match, dt);
  }

  _updateTeamShape(match) {
    match.teamShape ||= [ {}, {} ];
    for (let team = 0; team < 2; team += 1) {
      const side = team === 0 ? 1 : -1;
      const advance = clamp(match.ball.position.z * side / FIELD.halfLength, -1, 1);
      const owner = match.ballOwner;
      const defending = owner && owner.team !== team;
      match.teamShape[team] = {
        width: AI.width * (defending ? 0.82 : 1),
        depth: AI.depth * (defending ? 0.78 : 1),
        compactness: clamp(AI.lineCompactness + (defending ? 0.16 : -0.08) + Math.abs(advance) * 0.08, 0.55, 1),
        defensiveLine: clamp(AI.defensiveLineZ + advance * 3.5, 6, FIELD.halfLength * 0.72),
        pressers: this._pressers(match, null)[team].map((player) => player.id),
      };
    }
  }
}
