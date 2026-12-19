import { createHash } from 'node:crypto';
import * as THREE from 'three';
import { Match } from '../src/Match.js';
import { DRIBBLING, FIELD, PHYSICS, SHOOTING } from '../src/config.js';

export const DT = PHYSICS.fixedDt;

export function isolatedMatch(seed = 1, formation = '5v5') {
  const match = new Match({ seed, formation });
  match.start({ mode: 'training', userTeam: -1, formation });
  match.state = 'playing';
  match.countdown = 0;
  match.controlledId = null;
  match.drainEvents();
  return match;
}

export function isolatePlayer(match, player) {
  match.pendingRestart = null;
  match.freeKickTimer = 0;
  match.ballOwner = null;
  match.possessionTeam = null;
  match.input = { moveX: 0, moveZ: 0, sprint: false };
  for (const other of match.players) {
    other.action = null;
    other.charge = null;
    other.desired.set(0, 0, 0);
    other.velocity.set(0, 0, 0);
    if (other === player) continue;
    // Keep the fixture away from the contact capsule without changing the
    // player's attributes or the system under test.
    other.position.set(12 + (other.id % 2) * 0.45, 0, 12 + (Math.floor(other.id / 2) % 8) * 0.42);
    other.fall = 1;
    other.recovering = 0;
  }
  player.fall = 0;
  player.recovering = 0;
  player.action = null;
  player.charge = null;
  player.velocity.set(0, 0, 0);
  player.desired.set(0, 0, 0);
  return player;
}

export function runReceptionStress(count = 100) {
  const failures = [];
  const contactSides = new Set();
  let receptions = 0;
  let maxRemainingRatio = 0;
  let totalAbsorption = 0;
  let minAbsorption = Infinity;
  let maxAbsorption = 0;
  for (let index = 0; index < count; index += 1) {
    const match = isolatedMatch(100 + index);
    const team = index % 2;
    const player = match.players.find((entry) => entry.team === team && entry.role === 'MID');
    isolatePlayer(match, player);
    const attack = team === 0 ? 1 : -1;
    player.position.set(0, 0, 0);
    player.facing = team === 0 ? 0 : Math.PI;
    player.stamina = 0.55 + (index % 5) * 0.09;
    player.balance = 0.72 + (index % 4) * 0.08;
    player.gaitPhase = 0.9999;
    player.contactCooldown = 0;
    player.contactCount = index % 2;
    player.animationContact = false;
    const forward = new THREE.Vector3(Math.sin(player.facing), 0, Math.cos(player.facing));
    const distance = 0.55 + (index % 3) * 0.10;
    const ballPosition = player.position.clone().addScaledVector(forward, distance);
    ballPosition.x += (index % 4 - 1.5) * 0.035;
    ballPosition.y = 0.24 + (index % 5) * 0.11;
    match.ball.reset(ballPosition.x, ballPosition.z);
    match.ball.position.copy(ballPosition);
    match.ball.previousPosition.copy(ballPosition);
    const incomingSpeed = 1.5 + (index % 7) * 0.8;
    match.ball.velocity.set((index % 4 - 1.5) * 0.12, 0, -attack * incomingSpeed);
    match.drainEvents();
    match._updatePossession(DT);
    const events = match.drainEvents();
    const reception = events.find((event) => event.type === 'possession' && event.player === player);
    const remaining = match.ball.velocity.length();
    // Use the event's incoming speed for the absorption measurement; the
    // post-capture spring has not run yet in this isolated contact step.
    const absorptionRatio = reception ? remaining / Math.max(0.0001, reception.incomingSpeed) : Infinity;
    if (reception) {
      receptions += 1;
      contactSides.add(reception.contactSide);
      totalAbsorption += reception.absorption;
      minAbsorption = Math.min(minAbsorption, reception.absorption);
      maxAbsorption = Math.max(maxAbsorption, reception.absorption);
      maxRemainingRatio = Math.max(maxRemainingRatio, absorptionRatio);
    }
    if (!reception || match.ballOwner !== player || !(absorptionRatio < 0.55)
      || !['Left', 'Right'].includes(reception?.contactSide)) {
      failures.push({ index, owner: match.ballOwner?.id ?? null, events: events.map((event) => event.type), absorptionRatio });
      continue;
    }
    // A second possession evaluation may touch the owned ball, but must not
    // create a second reception or change the owner spuriously.
    match._updatePossession(DT);
    const secondEvents = match.drainEvents();
    if (match.ballOwner !== player || secondEvents.some((event) => event.type === 'possession')) {
      failures.push({ index, reason: 'duplicate-or-lost-reception', events: secondEvents.map((event) => event.type) });
    }
  }
  return {
    attempts: count,
    receptions,
    failures,
    contactSides: [...contactSides].sort(),
    averageAbsorption: count ? totalAbsorption / count : 0,
    minAbsorption,
    maxAbsorption,
    maxRemainingRatio,
  };
}

export function runShotStress(count = 100) {
  const types = ['shot', 'finesse', 'power', 'low', 'chip'];
  const failures = [];
  const speeds = [];
  const contactDistances = [];
  const feet = new Set();
  for (let index = 0; index < count; index += 1) {
    const match = isolatedMatch(300 + index);
    const team = index % 2;
    const player = match.players.find((entry) => entry.team === team && entry.role === 'FWD');
    isolatePlayer(match, player);
    const attack = team === 0 ? 1 : -1;
    player.position.set((index % 5 - 2) * 0.37, 0, team === 0 ? -2 + (index % 7) * 0.4 : 2 - (index % 7) * 0.4);
    player.facing = team === 0 ? 0 : Math.PI;
    player.stamina = 0.62 + (index % 5) * 0.075;
    player.aiTimer = 10;
    const type = types[index % types.length];
    const foot = index % 2 === 0 ? 'Right' : 'Left';
    const action = match.shooting.start(player, type, {
      power: 0.34 + (index % 8) * 0.08,
      aimX: 0,
      aimZ: attack,
      curve: (index % 5 - 2) * 0.08,
      foot,
    });
    const forward = new THREE.Vector3(Math.sin(player.facing), 0, Math.cos(player.facing));
    const right = new THREE.Vector3(Math.cos(player.facing), 0, -Math.sin(player.facing));
    const boot = player.position.clone().addScaledVector(forward, 0.43)
      .addScaledVector(right, foot === 'Left' ? -0.16 : 0.16);
    boot.y = FIELD.ballRadius;
    match.ball.reset(boot.x, boot.z);
    match.ball.position.copy(boot);
    match.ball.previousPosition.copy(boot);
    match.ballOwner = player;
    match.possessionTeam = team;
    match.drainEvents();
    const events = [];
    const maxSteps = Math.ceil((action.duration + 0.15) / DT);
    for (let step = 0; step < maxSteps; step += 1) {
      match.fixedUpdate(DT);
      events.push(...match.drainEvents());
      if (events.some((event) => event.type === 'shot' || event.type === 'whiff')) break;
    }
    const shot = events.find((event) => event.type === 'shot' && event.player === player);
    const whiff = events.find((event) => event.type === 'whiff' && event.player === player);
    if (shot) {
      speeds.push(shot.speed);
      contactDistances.push(shot.contactDistance);
      feet.add(shot.foot);
    }
    if (!shot || whiff || shot.foot !== foot || !(shot.speed > 0)
      || !(shot.contactDistance <= SHOOTING.contactReach)
      || match.stats[team].shots !== 1 || match.ballOwner !== null
      || !Number.isFinite(match.ball.position.x + match.ball.position.y + match.ball.position.z)) {
      failures.push({
        index, type, team, foot, whiff: whiff?.reason || null,
        events: events.map((event) => event.type), shots: match.stats[team].shots,
        owner: match.ballOwner?.id ?? null, speed: shot?.speed ?? null,
      });
    }
  }
  return {
    attempts: count,
    shots: speeds.length,
    failures,
    feet: [...feet].sort(),
    minSpeed: speeds.length ? Math.min(...speeds) : 0,
    maxSpeed: speeds.length ? Math.max(...speeds) : 0,
    maxContactDistance: contactDistances.length ? Math.max(...contactDistances) : 0,
  };
}

export function runSaveStress(count = 100) {
  const failures = [];
  let catches = 0;
  let parries = 0;
  let minReachMargin = Infinity;
  for (let index = 0; index < count; index += 1) {
    const match = isolatedMatch(500 + index);
    const team = index % 2;
    const keeper = match.players.find((entry) => entry.team === team && entry.role === 'GK');
    isolatePlayer(match, keeper);
    const ownGoalZ = team === 0 ? -FIELD.halfLength : FIELD.halfLength;
    const inward = team === 0 ? 1 : -1;
    keeper.position.set((index % 5 - 2) * 0.28, 0, ownGoalZ + inward * 0.8);
    keeper.facing = team === 0 ? 0 : Math.PI;
    keeper.readyCrouch = 0.18 + (index % 3) * 0.10;
    keeper.keeperState = {
      decision: 0, distribute: 0, lastSave: -10, reactionRemaining: 0,
      threatActive: true, threatId: index + 1, saveThreatId: null,
    };
    match.time = 10 + index * 2;
    match.ballOwner = null;
    match.possessionTeam = null;
    // Let the real ready pose place its gloves at the requested height before
    // constructing the incoming swept segment.
    match.ball.position.set(keeper.position.x + (index % 3 - 1) * 0.18, 0.55 + (index % 6) * 0.22, keeper.position.z + inward * 0.3);
    const segment = match.goalkeeper._armSegments(keeper, match.ball)[index % 2];
    const contact = segment.shoulder.clone().lerp(segment.glove, 0.72);
    match.ball.reset(contact.x, contact.z);
    match.ball.position.copy(contact);
    const speed = 4 + (index % 9);
    match.ball.velocity.set(0, 0, -inward * speed);
    match.ball.previousPosition.copy(contact).addScaledVector(match.ball.velocity, -DT);
    match.ball.spin.set(0, index % 4 === 0 ? 0 : 2 + (index % 5), 0);
    match.drainEvents();
    const save = match.goalkeeper._trySave(keeper, match);
    if (save?.type === 'save') {
      if (save.caught) catches += 1; else parries += 1;
      minReachMargin = Math.min(minReachMargin, save.reachability.availableReach - save.reachability.requiredReach);
    }
    const savesAfterFirst = match.stats[team].saves;
    match.goalkeeper._trySave(keeper, match);
    const armLengths = save?.anatomicalReach?.map((arm) => arm.armLength) || [];
    if (!save || save.type !== 'save' || savesAfterFirst !== 1 || match.stats[team].saves !== 1
      || !save.reachability?.reachable || armLengths.length !== 2
      || armLengths.some((length) => !Number.isFinite(length) || length <= 0)) {
      failures.push({ index, team, save: save?.type || null, saves: match.stats[team].saves, reach: save?.reachability || match.goalkeeper.lastDecision });
    }
  }
  return { attempts: count, saves: catches + parries, catches, parries, failures, minReachMargin };
}

export const CONTROL_LIMIT = 1.5;
export const CONTROL_STEPS = 7200;

/**
 * Bounded isolated close-control runs. Only AI/opponents are disabled; the
 * real movement integrator, gait contacts, dribbling spring and native ball
 * step remain in the authoritative Match.fixedUpdate order.
 */
export function runControlStress(steps = CONTROL_STEPS) {
  const patterns = ['straight', 'curve', 'sharp'];
  const runs = [];
  const failures = [];
  for (const pattern of patterns) {
    const match = isolatedMatch(91);
    match.start({ mode: 'training', userTeam: 0, formation: '5v5' });
    match.state = 'playing';
    match.countdown = 0;
    match.ai.update = () => {};
    const owner = match.players.find((player) => player.team === 0 && player.role === 'FWD');
    match.controlledId = owner.id;
    for (const other of match.players) {
      if (other === owner) continue;
      other.recovering = Infinity;
      other.fall = 1;
      other.position.set(other.team === 0 ? -14 : 14, 0, other.id % 2 ? 21 : -21);
      other.velocity.set(0, 0, 0);
      other.desired.set(0, 0, 0);
    }
    owner.position.set(0, 0, 0);
    owner.velocity.set(0, 0, 0);
    owner.desired.set(0, 0, 0);
    owner.facing = 0;
    owner.fall = 0;
    owner.recovering = 0;
    owner.action = null;
    owner.stamina = 1;
    owner.balance = 1;
    owner.gaitPhase = 0.9999;
    owner.contactCooldown = 0;
    owner.contactCount = 0;
    match.ball.reset(0, 0.48);
    match.ball.position.set(0, FIELD.ballRadius, 0.48);
    match.ball.previousPosition.copy(match.ball.position);
    match.ballOwner = owner;
    match.possessionTeam = 0;
    match.drainEvents();

    const waypoints = [[3, 0], [0, 3], [-3, 0], [0, -3]];
    let waypoint = 0;
    let maxPlayerDistance = 0;
    let maxFootDistance = 0;
    let escapes = 0;
    const lossSteps = [];
    const lossStepSet = new Set();
    const unexpectedEvents = [];
    let hadOwner = true;
    for (let step = 0; step < steps; step += 1) {
      const time = step * DT;
      let targetX = 0;
      let targetZ = 0;
      if (pattern === 'straight') {
        // A bounded straight lane with smooth reversals, not an unbounded run.
        targetZ = 3 * Math.sin(time * 0.35);
      } else if (pattern === 'curve') {
        targetX = 3 * Math.sin(time * 0.35);
        targetZ = 3 * Math.cos(time * 0.35);
      } else {
        let target = waypoints[waypoint];
        if (Math.hypot(target[0] - owner.position.x, target[1] - owner.position.z) < 0.3) {
          waypoint = (waypoint + 1) % waypoints.length;
          target = waypoints[waypoint];
        }
        targetX = target[0]; targetZ = target[1];
      }
      owner.desired.set(targetX - owner.position.x, 0, targetZ - owner.position.z);
      if (owner.desired.lengthSq() > 0) owner.desired.normalize().multiplyScalar(4.25);
      match.fixedUpdate(DT);
      const events = match.drainEvents();
      for (const event of events) {
        if (event.type === 'possessionLost' && !lossStepSet.has(step)) {
          lossStepSet.add(step);
          lossSteps.push(step);
        }
        if (['goal', 'out', 'restart', 'foul', 'fulltime'].includes(event.type)) unexpectedEvents.push({ step, type: event.type });
      }
      const playerDistance = Math.hypot(owner.position.x - match.ball.position.x, owner.position.z - match.ball.position.z);
      const side = owner.contactSide === 'Left' ? -1 : 1;
      const footX = owner.position.x + Math.sin(owner.facing) * 0.43 + Math.cos(owner.facing) * side * 0.16;
      const footZ = owner.position.z + Math.cos(owner.facing) * 0.43 - Math.sin(owner.facing) * side * 0.16;
      const footDistance = Math.hypot(footX - match.ball.position.x, footZ - match.ball.position.z);
      maxPlayerDistance = Math.max(maxPlayerDistance, playerDistance);
      maxFootDistance = Math.max(maxFootDistance, footDistance);
      if (playerDistance > CONTROL_LIMIT) escapes += 1;
      if (hadOwner && match.ballOwner !== owner && !lossStepSet.has(step)) {
        lossStepSet.add(step);
        lossSteps.push(step);
      }
      hadOwner = match.ballOwner === owner;
      if (!Number.isFinite(playerDistance + footDistance)) unexpectedEvents.push({ step, type: 'non-finite' });
    }
    const run = {
      pattern, steps, maxPlayerDistance, maxFootDistance, escapes,
      possessionLosses: lossStepSet.size, firstLossSteps: lossSteps.slice(0, 5), unexpectedEvents: unexpectedEvents.slice(0, 5),
    };
    runs.push(run);
    if (maxPlayerDistance > CONTROL_LIMIT || escapes > 0 || lossSteps.length > 0 || unexpectedEvents.length > 0) failures.push(run);
  }
  return {
    attempts: runs.length,
    stepsPerAttempt: steps,
    limit: CONTROL_LIMIT,
    metric: 'horizontal player-to-ball distance; foot-to-ball is reported separately',
    runs,
    failures,
    maxPlayerDistance: Math.max(...runs.map((run) => run.maxPlayerDistance)),
    maxFootDistance: Math.max(...runs.map((run) => run.maxFootDistance)),
  };
}

/**
 * Real pass/contact/possession path with scripted user input. Any controlledId
 * transition without a switch/direct request is a failure, for either team.
 */
export function runManualControlStress(count = 24) {
  const failures = [];
  let stableSteps = 0;
  let passes = 0;
  let explicitSwitches = 0;
  for (let index = 0; index < count; index += 1) {
    const team = index % 2;
    const attack = team === 0 ? 1 : -1;
    const match = new Match({ seed: 501 + index * 13 });
    match.start({ mode: 'training', userTeam: team, formation: '5v5' });
    match.state = 'playing';
    match.countdown = 0;
    match.ai.update = () => {};
    const squad = match.players.filter((player) => player.team === team)
      .sort((a, b) => a.index - b.index || a.id - b.id);
    const passer = squad.find((player) => player.role === 'MID');
    const receiver = squad.find((player) => player.role === 'FWD');
    for (const player of match.players) {
      if (player === passer || player === receiver) continue;
      player.fall = 1;
      player.recovering = Infinity;
      player.position.set(15, 0, 20);
      player.velocity.set(0, 0, 0);
      player.desired.set(0, 0, 0);
    }
    passer.position.set(0, 0, 0);
    passer.velocity.set(0, 0, 0);
    passer.desired.set(0, 0, 0);
    passer.facing = team === 0 ? 0 : Math.PI;
    passer.action = null;
    passer.charge = null;
    passer.fall = 0;
    passer.recovering = 0;
    receiver.position.set(0, 0, attack * 8);
    receiver.velocity.set(0, 0, 0);
    receiver.desired.set(0, 0, 0);
    receiver.fall = 0;
    receiver.recovering = 0;
    match.controlledId = passer.id;
    match.controlHistory = [];
    match.ball.reset(0, attack * 0.45);
    match.ballOwner = passer;
    match.possessionTeam = team;
    match.drainEvents();
    match.handleInput({ passPressed: true, moveX: 0, moveZ: 1, passAimX: 0, passAimZ: 1 });
    const runFailures = [];
    for (let step = 0; step < 180; step += 1) {
      match.handleInput({});
      match.fixedUpdate(DT);
      stableSteps += 1;
      const events = match.drainEvents();
      if (events.some((event) => event.type === 'switch')) runFailures.push({ step, reason: 'unrequested-switch-event' });
      if (match.controlledId !== passer.id) {
        runFailures.push({ step, reason: 'unrequested-controlledId-change', actual: match.controlledId, expected: passer.id });
        break;
      }
    }
    passes += match.stats[team].passes;
    if (match.stats[team].passes !== 1) runFailures.push({ reason: 'pass-did-not-commit-exactly-once', passes: match.stats[team].passes });

    const currentIndex = squad.findIndex((player) => player.id === match.controlledId);
    const expected = squad[(currentIndex + 1) % squad.length];
    match.handleInput({ switchPressed: true });
    explicitSwitches += 1;
    if (match.controlledId !== expected.id || match.controlHistory.at(-1)?.reason !== 'cycle') {
      runFailures.push({ reason: 'fixed-order-cycle-failed', actual: match.controlledId, expected: expected.id });
    }
    for (const player of squad) {
      match.selectControlledByIndex(player.index);
      explicitSwitches += 1;
      if (match.controlledId !== player.id) runFailures.push({ reason: 'direct-selection-failed', expected: player.id, actual: match.controlledId });
    }
    if (runFailures.length) failures.push({ index, team, failures: runFailures.slice(0, 8) });
  }
  return { attempts: count, stableSteps, passes, explicitSwitches, failures };
}

export function hashMatch(match) {
  const payload = {
    seed: match.seed,
    formation: match.formation,
    state: match.state,
    mode: match.mode,
    time: match.time,
    elapsed: match.elapsed,
    fixedStepCount: match.fixedStepCount,
    score: match.score,
    stats: match.stats,
    controlledId: match.controlledId,
    possessionTeam: match.possessionTeam,
    ballOwner: match.ballOwner?.id ?? null,
    ball: {
      position: match.ball.position.toArray(), previous: match.ball.previousPosition.toArray(),
      velocity: match.ball.velocity.toArray(), spin: match.ball.spin.toArray(),
      goalPending: match.ball.goalPending, outPending: match.ball.outPending,
      inNet: match.ball.inNet, surface: match.ball.surface,
      sleeping: match.ball._sleeping, sleepSeconds: match.ball._sleepSeconds,
    },
    ai: { clock: match.ai.clock, lastMatchTime: match.ai.lastMatchTime, decisionCount: match.ai.decisionCount },
    pendingRestart: match.pendingRestart ? {
      team: match.pendingRestart.team, time: match.pendingRestart.time,
      position: match.pendingRestart.position.toArray(), reason: match.pendingRestart.reason,
    } : null,
    players: match.players.map((player) => ({
      id: player.id, team: player.team, role: player.role,
      position: player.position.toArray(), velocity: player.velocity.toArray(), desired: player.desired.toArray(),
      facing: player.facing, stamina: player.stamina, balance: player.balance,
      fall: player.fall, recovering: player.recovering, action: player.action ? {
        type: player.action.type, time: player.action.time, contacted: player.action.contacted,
        foot: player.action.foot, phase: player.action.phase,
      } : null,
      aiState: player.aiState, aiTimer: player.aiTimer, idleTime: player.idleTime,
      gaitPhase: player.gaitPhase, contactCooldown: player.contactCooldown,
      touchCooldown: player.touchCooldown, tackleCooldown: player.tackleCooldown,
      releaseTimer: player.releaseTimer, keeperState: player.keeperState,
    })),
  };
  return createHash('sha256').update(JSON.stringify(payload)).digest('hex');
}

export function runFullMatch({ seed = 1, userTeam = -1, minutes = 0.75, formation = '5v5', maxSteps = 12000 } = {}) {
  const match = new Match({ seed, formation });
  match.start({ mode: 'match', userTeam, minutes, formation });
  match.countdown = 0;
  const events = [];
  let steps = 0;
  while (match.state !== 'fulltime' && steps < maxSteps) {
    match.fixedUpdate(DT);
    events.push(...match.drainEvents());
    if (match.state === 'goal') match.restartAfterGoal(1 - match.goalPayload.scoringTeam);
    if (match.state === 'countdown') match.countdown = Math.min(match.countdown, 0.05);
    steps += 1;
  }
  const eventCounts = {};
  for (const event of events) eventCounts[event.type] = (eventCounts[event.type] || 0) + 1;
  return {
    match, events, steps, eventCounts,
    hash: hashMatch(match),
    finite: Number.isFinite(match.ball.position.x + match.ball.position.y + match.ball.position.z)
      && match.players.every((player) => Number.isFinite(player.position.x + player.position.y + player.position.z
        + player.velocity.x + player.velocity.y + player.velocity.z)),
    score: [...match.score],
    stats: match.stats,
  };
}

export function summarizeFullMatch(run) {
  return {
    seed: run.match.seed, formation: run.match.formation, state: run.match.state,
    steps: run.steps, score: run.score, stats: run.stats, hash: run.hash,
    finite: run.finite, events: run.eventCounts,
  };
}
