import test from 'node:test';
import assert from 'node:assert/strict';
import * as THREE from 'three';
import { BallPhysics } from '../src/BallPhysics.js';
import { CameraDirector } from '../src/CameraDirector.js';
import { Match } from '../src/Match.js';
import { CAMERA, DRIBBLING, FIELD, PHYSICS } from '../src/config.js';

const dt = PHYSICS.fixedDt;

function playingMatch() {
  const match = new Match({ seed: 23 });
  match.start({ mode: 'training', userTeam: 0, minutes: 3 });
  match.countdown = 0;
  match.fixedUpdate(dt);
  match.drainEvents();
  return match;
}

function finishRestart(match) {
  for (let index = 0; index < 80; index += 1) match.fixedUpdate(dt);
  return match.drainEvents().find((event) => event.type === 'restart');
}

test('manual selection is stable and is never replaced by possession or proximity AI', () => {
  const match = playingMatch();
  const current = match.players.find((player) => player.team === 0 && player.role === 'MID');
  const mate = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  match.controlledId = current.id;
  current.position.set(0, 0, 0);
  mate.position.set(0, 0, 5);
  match.ball.reset(0, 5.45);
  match.ballOwner = mate;
  assert.equal(match.selectControlled(mate.id), true, 'a direct user choice selects the teammate');

  match.ballOwner = current;
  match.ball.reset(0, 0.45);
  for (let index = 0; index < 180; index += 1) match._autoSwitch(dt);
  assert.equal(match.controlledId, mate.id, 'the old player and the ball never steal manual control');

  const other = match.players.find((player) => player.team === 0 && player.role === 'DEF');
  match.ballOwner = other;
  match.ball.reset(other.position.x, other.position.z + 0.4);
  for (let index = 0; index < 180; index += 1) {
    match._autoSwitch(dt);
    match._updatePossession(dt);
  }
  assert.equal(match.controlledId, mate.id, 'another player receiving possession cannot steal control');
  assert.equal(match.selectControlled(other.id), true, 'only a new explicit choice moves control');
  assert.equal(match.controlledId, other.id);
});

test('a completed user pass keeps control on the passer until an explicit selection', () => {
  const match = playingMatch();
  match.ai.update = () => {};
  const passer = match.players.find((player) => player.team === 0 && player.role === 'MID');
  const receiver = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  for (const player of match.players) {
    if (player === passer || player === receiver) continue;
    player.fall = 1;
    player.recovering = Infinity;
    player.position.set(15, 0, 20);
  }
  passer.position.set(0, 0, 0);
  passer.velocity.set(0, 0, 0);
  passer.desired.set(0, 0, 0);
  passer.facing = 0;
  passer.action = null;
  receiver.position.set(0, 0, 8);
  receiver.velocity.set(0, 0, 0);
  receiver.desired.set(0, 0, 0);
  receiver.fall = 0;
  receiver.recovering = 0;
  match.controlledId = passer.id;
  match.ball.reset(0, 0.45);
  match.ballOwner = passer;
  match.possessionTeam = 0;
  match.handleInput({ passPressed: true, moveX: 0, moveZ: 0, passAimX: 0, passAimZ: 1 });
  const switches = [];
  for (let index = 0; index < 60; index += 1) {
    match.fixedUpdate(dt);
    switches.push(...match.drainEvents().filter((event) => event.type === 'switch'));
  }
  assert.equal(match.controlledId, passer.id, 'boot contact never follows the pass with an automatic switch');
  assert.equal(match.ballOwner, null, 'the receiver does not need to magnetically capture first');
  assert.ok(match.ball.velocity.length() > 1, 'the pass is genuinely travelling');
  assert.equal(switches.length, 0);
  assert.equal(match.selectControlled(receiver.id), true, 'the user can explicitly take the receiver');
  assert.equal(match.controlledId, receiver.id);
});

test('release hysteresis is not a close-control magnet outside the foot region', () => {
  const match = playingMatch();
  const owner = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  owner.position.set(0, 0, 0);
  owner.velocity.set(0, 0, 0);
  owner.desired.set(0, 0, 0);
  owner.facing = 0;
  owner.animationContact = false;
  assert.ok(DRIBBLING.controlRadius < 1.2 && DRIBBLING.releaseDistance > 1.2);
  match.ball.reset(0, 1.2);
  match.ballOwner = owner;
  match.dribbling.updateOwner(match, owner, dt);
  assert.deepEqual(match.ball.velocity.toArray(), [0, 0, 0]);
  assert.equal(match.drainEvents().some((event) => event.type === 'touch'), false);
});

test('side-line and goal-line exits produce distinct throw-in, corner and goal-kick restarts', () => {
  const throwMatch = playingMatch();
  const selected = throwMatch.controlledId;
  throwMatch._ballEvent({ type: 'out', outX: true, outZ: false, lastTouchTeam: 0,
    position: new THREE.Vector3(FIELD.halfWidth + FIELD.ballRadius, FIELD.ballRadius, 3) });
  assert.equal(throwMatch.pendingRestart?.reason, 'throw-in');
  assert.equal(throwMatch.pendingRestart?.team, 1);
  const throwEvent = finishRestart(throwMatch);
  assert.equal(throwEvent.reason, 'throw-in');
  assert.equal(throwEvent.team, 1);
  assert.equal(throwEvent.player.team, 1);
  assert.equal(throwMatch.ballOwner, throwEvent.player);
  assert.equal(throwMatch.controlledId, selected, 'a restart does not randomly switch the user player');

  const cornerMatch = playingMatch();
  cornerMatch._ballEvent({ type: 'out', outX: true, outZ: true, lastTouchTeam: 1,
    position: new THREE.Vector3(FIELD.halfWidth + FIELD.ballRadius, FIELD.ballRadius, FIELD.halfLength + FIELD.ballRadius) });
  assert.equal(cornerMatch.pendingRestart?.reason, 'corner');
  assert.equal(cornerMatch.pendingRestart?.team, 0);
  const cornerEvent = finishRestart(cornerMatch);
  assert.equal(cornerEvent.reason, 'corner');
  assert.equal(cornerEvent.team, 0);
  assert.notEqual(cornerEvent.player.role, 'GK');

  const goalMatch = playingMatch();
  goalMatch._ballEvent({ type: 'out', outX: false, outZ: true, lastTouchTeam: 0,
    position: new THREE.Vector3(4, FIELD.ballRadius, FIELD.halfLength + FIELD.ballRadius) });
  assert.equal(goalMatch.pendingRestart?.reason, 'goal-kick');
  assert.equal(goalMatch.pendingRestart?.team, 1);
  const goalEvent = finishRestart(goalMatch);
  assert.equal(goalEvent.reason, 'goal-kick');
  assert.equal(goalEvent.team, 1);
  assert.equal(goalEvent.player.role, 'GK');
  for (let index = 0; index < 120; index += 1) goalMatch.fixedUpdate(dt);
  assert.ok(goalMatch.drainEvents().some((event) => event.type === 'kick' && event.player === goalEvent.player && event.action === 'clearance'),
    'the goalkeeper distributes instead of abandoning the goal-kick ball');
});

test('the whole ball must cross a boundary and the out event fires only once', () => {
  const ball = new BallPhysics({ native: false });
  const events = [];
  ball.position.set(FIELD.halfWidth + FIELD.ballRadius - 0.01, FIELD.ballRadius, 0);
  ball.previousPosition.copy(ball.position);
  ball.step(dt, (event) => events.push(event));
  assert.equal(events.some((event) => event.type === 'out'), false);
  ball.position.x = FIELD.halfWidth + FIELD.ballRadius + 0.01;
  ball.previousPosition.copy(ball.position);
  ball.step(dt, (event) => events.push(event));
  ball.step(dt, (event) => events.push(event));
  assert.equal(events.filter((event) => event.type === 'out').length, 1);
});

test('camera zoom is real, bounded and countdown keeps the playable camera', () => {
  const match = playingMatch();
  const controlled = match.controlledPlayer;
  controlled.position.set(0, 0, 0);
  match.ball.reset(0, 0.45);
  match.ballOwner = controlled;
  const camera = new THREE.PerspectiveCamera(54, 16 / 9, 0.08, 180);
  const director = new CameraDirector(camera);
  director.mode = 'close';
  director.setZoom(1);
  director.update(1 / 60, match);
  const normalDistance = director.targetDistance;
  director.setZoom(1.5);
  director.update(1 / 60, match);
  assert.ok(director.targetDistance > normalDistance * 1.4);
  assert.equal(director.diagnostics().zoom, 1.5);
  director.setZoom(99);
  assert.equal(director.diagnostics().zoom, CAMERA.maxZoom);
  director.setZoom(1);

  match.state = 'countdown';
  match.countdown = 1.5;
  director.prepareForMatch();
  director.update(1 / 60, match);
  const horizontalDistance = Math.hypot(camera.position.x - match.ball.position.x, camera.position.z - match.ball.position.z);
  assert.ok(horizontalDistance > 5, 'no extreme one-metre kickoff orbit');
  assert.equal(camera.fov, CAMERA.closeFov, 'no countdown FOV punch');
  match.countdown = 1.2;
  director.update(1 / 60, match);
  assert.equal(camera.fov, CAMERA.closeFov);
});

test('defenders and midfielders mark while forwards retain a high counter-press role', () => {
  const match = playingMatch();
  const owner = match.players.find((player) => player.team === 1 && player.role === 'MID');
  match.ballOwner = owner;
  const pressers = [[], []];
  const defender = match.players.find((player) => player.team === 0 && player.role === 'DEF');
  const midfielder = match.players.find((player) => player.team === 0 && player.role === 'MID');
  const forward = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  match.ai._decide(defender, match, pressers, dt);
  match.ai._decide(midfielder, match, pressers, dt);
  match.ai._decide(forward, match, pressers, dt);
  assert.equal(defender.aiState, 'MARK');
  assert.equal(midfielder.aiState, 'MARK');
  assert.equal(forward.aiState, 'CONTAIN');
});

test('AI diagnostic decisions are JSON-safe and retain only teammate ids', () => {
  const match = playingMatch();
  const carrier = match.players.find((player) => player.team === 0 && player.role === 'MID');
  match.ballOwner = carrier;
  carrier.position.set(0, 0, 0);
  carrier.aiTimer = 0;
  carrier.action = null;
  match.ai._carrier(carrier, match, dt);
  assert.ok(carrier.utilityScores.length > 0);
  assert.doesNotThrow(() => JSON.stringify({ scores: carrier.utilityScores, decision: carrier.lastDecision }));
  assert.equal(carrier.utilityScores.some((option) => option.mate && typeof option.mate === 'object'), false);
});
