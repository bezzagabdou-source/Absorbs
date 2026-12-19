import test from 'node:test';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { readFile } from 'node:fs/promises';
import * as THREE from 'three';
import { BallPhysics } from '../src/BallPhysics.js';
import { Match } from '../src/Match.js';
import { NATIVE_ABI } from '../src/native/NativeBallCore.js';
import { NATIVE_PHYSICS_SHA256 as GENERATED_SHA256 } from '../src/native/physics-binary.js';
import { FIELD, PHYSICS, SHOOTING } from '../src/config.js';
import {
  CONTROL_LIMIT, DT, hashMatch, isolatedMatch, runControlStress, runFullMatch, runManualControlStress, runReceptionStress,
  runSaveStress, runShotStress, summarizeFullMatch,
} from './stress-fixtures.js';

test('isolated close control stays within 1.5 m through bounded straight, curve and sharp runs', () => {
  const report = runControlStress();
  assert.deepEqual(report.failures, [], JSON.stringify(report.failures));
  assert.equal(report.attempts, 3);
  assert.equal(report.stepsPerAttempt, 7200);
  assert.equal(report.limit, CONTROL_LIMIT);
  for (const run of report.runs) {
    assert.ok(run.maxPlayerDistance <= CONTROL_LIMIT, `${run.pattern}: ${run.maxPlayerDistance}`);
    assert.equal(run.escapes, 0, run.pattern);
    assert.equal(run.possessionLosses, 0, run.pattern);
    assert.ok(Number.isFinite(run.maxFootDistance), run.pattern);
  }
});

test('manual-control stress rejects every unrequested switch for both teams', () => {
  const report = runManualControlStress(6);
  assert.deepEqual(report.failures, [], JSON.stringify(report.failures));
  assert.equal(report.attempts, 6);
  assert.equal(report.stableSteps, 6 * 180);
  assert.equal(report.passes, 6);
  assert.ok(report.explicitSwitches >= 6 * 6);
});

test('close-control spring does not magnetize a ball outside the release region', () => {
  const match = isolatedMatch(17);
  const owner = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  owner.position.set(0, 0, 0);
  owner.velocity.set(0, 0, 0);
  owner.facing = 0;
  match.ball.reset(0, 2.2);
  match.ballOwner = owner;
  match.possessionTeam = owner.team;
  match.drainEvents();
  const before = match.ball.position.clone();
  match.dribbling.updateOwner(match, owner, DT);
  assert.ok(match.ball.position.distanceTo(before) < 1e-12);
  assert.deepEqual(match.ball.velocity.toArray(), [0, 0, 0]);
  assert.equal(match.drainEvents().some((event) => event.type === 'touch'), false);
});

test('100 deterministic receptions use contact gating, absorption and both feet', () => {
  const report = runReceptionStress(100);
  assert.deepEqual(report.failures, [], JSON.stringify(report.failures.slice(0, 4)));
  assert.equal(report.attempts, 100);
  assert.equal(report.receptions, 100);
  assert.deepEqual(report.contactSides, ['Left', 'Right']);
  assert.ok(report.averageAbsorption >= 0.60 && report.averageAbsorption <= 0.82);
  assert.ok(report.minAbsorption >= 0.60 && report.maxAbsorption <= 0.82, JSON.stringify(report));
  assert.ok(report.maxRemainingRatio < 0.45, `remaining speed ratio ${report.maxRemainingRatio}`);
});

test('100 deterministic shots commit at boot contact with finite bounded impulses', () => {
  const report = runShotStress(100);
  assert.deepEqual(report.failures, [], JSON.stringify(report.failures.slice(0, 4)));
  assert.equal(report.attempts, 100);
  assert.equal(report.shots, 100);
  assert.deepEqual(report.feet, ['Left', 'Right']);
  assert.ok(report.minSpeed > 0);
  assert.ok(report.maxSpeed <= PHYSICS.maxBallSpeed);
  assert.ok(report.maxContactDistance <= SHOOTING.contactReach);
});

test('100 deterministic goalkeeper scenarios use anatomical reach and latch each threat', () => {
  const report = runSaveStress(100);
  assert.deepEqual(report.failures, [], JSON.stringify(report.failures.slice(0, 4)));
  assert.equal(report.attempts, 100);
  assert.equal(report.saves, 100);
  assert.ok(report.catches > 0, 'low direct balls should include catches');
  assert.ok(report.parries > 0, 'fast or spinning balls should include parries');
  assert.ok(report.minReachMargin >= 0, `reach margin ${report.minReachMargin}`);
});

test('full-match stress matrix reaches fulltime with finite two-way open play', () => {
  const formations = ['5v5', '4-3-3', '4-4-2', '3-5-2'];
  const runs = formations.flatMap((formation, formationIndex) => [7, 23].map((seed, seedIndex) =>
    runFullMatch({ seed: seed + formationIndex * 100, formation, minutes: 0.5, userTeam: -1 })));
  const summaries = runs.map(summarizeFullMatch);
  for (const run of runs) {
    assert.equal(run.match.state, 'fulltime', JSON.stringify(summarizeFullMatch(run)));
    assert.ok(run.finite, 'all ball/player state must remain finite');
    assert.ok(run.steps < 12000, 'match must not deadlock');
  }
  const totals = runs.reduce((sum, run) => ({
    shots: sum.shots + run.stats[0].shots + run.stats[1].shots,
    passes: sum.passes + run.stats[0].passes + run.stats[1].passes,
    possessions: sum.possessions + (run.eventCounts.possession || 0),
    teamShots: [sum.teamShots[0] + run.stats[0].shots, sum.teamShots[1] + run.stats[1].shots],
  }), { shots: 0, passes: 0, possessions: 0, teamShots: [0, 0] });
  assert.ok(totals.shots >= 8, JSON.stringify({ totals, summaries }));
  assert.ok(totals.passes >= 20, JSON.stringify({ totals, summaries }));
  assert.ok(totals.possessions >= 20, JSON.stringify({ totals, summaries }));
  assert.ok(totals.teamShots[0] > 0 && totals.teamShots[1] > 0, JSON.stringify({ totals, summaries }));
});

test('same seed and inputs reproduce the complete final state hash', () => {
  for (const formation of ['5v5', '4-3-3']) {
    const first = runFullMatch({ seed: 77, formation, minutes: 0.25, userTeam: -1 });
    const second = runFullMatch({ seed: 77, formation, minutes: 0.25, userTeam: -1 });
    assert.equal(first.hash, second.hash, formation);
    assert.equal(first.steps, second.steps, formation);
    assert.deepEqual(first.eventCounts, second.eventCounts, formation);
    assert.equal(hashMatch(first.match), hashMatch(second.match), formation);
  }
});

test('AI team decisions run at 10 Hz and match start resets deterministic clocks', () => {
  const match = isolatedMatch(123);
  match.ai.reset();
  for (let index = 0; index < 120; index += 1) {
    match.time += DT;
    match.ai.update(match, DT, null);
  }
  assert.equal(match.ai.decisionCount, 10);
  match.goalkeeper.lastReach = { stale: true };
  match.goalkeeper.lastDecision = { stale: true };
  match.goalkeeper.lastPrediction = { stale: true };
  match.start({ mode: 'match', userTeam: -1, minutes: 1 });
  assert.equal(match.time, 0);
  assert.equal(match.fixedStepCount, 0);
  assert.equal(match.ai.decisionCount, 0);
  assert.equal(match.ai.clock, 0);
  assert.deepEqual(match.score, [0, 0]);
  assert.equal(match.goalkeeper.lastReach, null);
  assert.equal(match.goalkeeper.lastDecision, null);
  assert.equal(match.goalkeeper.lastPrediction, null);
  match.goalkeeper.lastReach = { stale: true };
  match.goalkeeper.lastDecision = { stale: true };
  match.goalkeeper.lastPrediction = { stale: true };
  match.startDemo();
  assert.equal(match.goalkeeper.lastReach, null);
  assert.equal(match.goalkeeper.lastDecision, null);
  assert.equal(match.goalkeeper.lastPrediction, null);
});

test('formation selection creates real mirrored rosters and resets their slots', () => {
  for (const [formation, size] of [['5v5', 5], ['4-3-3', 11], ['4-4-2', 11], ['3-5-2', 11]]) {
    const match = new Match({ seed: 42, formation });
    assert.equal(match.players.length, size * 2);
    assert.equal(new Set(match.players.map((player) => player.id)).size, size * 2);
    for (const team of [0, 1]) {
      assert.equal(match.players.filter((player) => player.team === team).length, size);
      assert.equal(match.players.filter((player) => player.team === team && player.role === 'GK').length, 1);
    }
    match.resetPositions(0);
    assert.ok(match.players.every((player) => Number.isFinite(player.position.x + player.position.z)));
  }
});

test('native ABI, binary hash, rest sleep and high-speed player CCD are explicit', async () => {
  assert.equal(NATIVE_ABI.stateDoubles, 16);
  assert.equal(NATIVE_ABI.configDoubles, 28);
  assert.equal(NATIVE_ABI.configNames.length, 28);
  assert.equal(NATIVE_ABI.eventStride, 8);
  const wasm = await readFile(new URL('../native/homti-physics.wasm', import.meta.url));
  assert.equal(createHash('sha256').update(wasm).digest('hex'), GENERATED_SHA256);

  const ball = new BallPhysics();
  assert.equal(ball.diagnostics().nativeActive, true);
  assert.equal(ball.diagnostics().configDoubles, 28);
  assert.equal(ball.diagnostics().sha256, GENERATED_SHA256);
  ball.reset(0, 0);
  for (let index = 0; index < 120; index += 1) ball.step(DT);
  assert.equal(ball.position.y, FIELD.ballRadius);
  assert.deepEqual(ball.velocity.toArray(), [0, 0, 0]);
  assert.equal(ball.diagnostics().sleeping, true);

  const fast = new BallPhysics();
  const defender = {
    id: 99, team: 1, role: 'DEF', position: new THREE.Vector3(0, 0, 1),
    velocity: new THREE.Vector3(), radius: FIELD.playerRadius, height: 1.75,
  };
  fast.reset(0, 0);
  fast.velocity.set(0, 0, PHYSICS.maxBallSpeed);
  const stepStart = fast.position.clone();
  const events = [];
  fast.step(0.1, (event) => events.push(event), [defender]);
  assert.ok(events.some((event) => event.type === 'playerContact'));
  assert.ok(fast.position.z < defender.position.z, 'fast ball must not tunnel through the capsule');
  assert.ok(fast.previousPosition.distanceTo(stepStart) < 1e-12, 'collider steps retain the whole-step starting segment');
  assert.ok(Number.isFinite(fast.position.x + fast.position.y + fast.position.z));

  const fallback = new BallPhysics({ native: false });
  assert.equal(fallback.diagnostics().nativeActive, false);
  assert.equal(fallback.diagnostics().continuousCollision, false);
  assert.ok(fallback.diagnostics().fallbackReason);
  const fallbackFast = new BallPhysics({ native: false });
  fallbackFast.reset(0, 0);
  fallbackFast.velocity.set(0, 0, PHYSICS.maxBallSpeed);
  const fallbackStart = fallbackFast.position.clone();
  const fallbackEvents = [];
  fallbackFast.step(0.1, (event) => fallbackEvents.push(event), [defender]);
  assert.ok(fallbackEvents.some((event) => event.type === 'playerContact'), 'fallback player capsules are swept too');
  assert.ok(fallbackFast.previousPosition.distanceTo(fallbackStart) < 1e-12);
});

test('free-kick protection prevents an immediate retackle after the restart', () => {
  const match = isolatedMatch(3);
  const tackler = match.players.find((player) => player.team === 1 && player.role === 'DEF');
  const victim = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  tackler.position.copy(victim.position); tackler.position.x += 0.4;
  tackler.facing = victim.facing;
  tackler.velocity.set(0, 0, 6);
  tackler.action = { type: 'tackle', time: 0.23, duration: 0.62, contactAt: 0.22 };
  match.ballOwner = victim;
  match.ball.position.copy(victim.position);
  match._tackleContact(tackler, victim);
  assert.equal(match.stats[1].fouls, 1);
  for (let index = 0; index < 133; index += 1) match._updatePendingRestart(DT);
  assert.equal(match.pendingRestart, null);
  assert.ok(match.freeKickTimer > 0);
  const restartedOwner = match.ballOwner;
  const opponent = match.players.find((player) => player.team !== restartedOwner.team && player.role !== 'GK');
  opponent.position.copy(restartedOwner.position); opponent.position.x += 0.4;
  opponent.action = { type: 'tackle', time: 0.23, duration: 0.62, contactAt: 0.22 };
  opponent.velocity.set(0, 0, 6);
  const foulsBeforeRetackle = match.stats[opponent.team].fouls;
  match._tackleContact(opponent, restartedOwner);
  assert.equal(match.ballOwner, restartedOwner);
  assert.equal(match.stats[opponent.team].fouls, foulsBeforeRetackle);
});
