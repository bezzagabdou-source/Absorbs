import test from 'node:test';
import assert from 'node:assert/strict';
import * as THREE from 'three';
import { Match } from '../src/Match.js';
import { CameraDirector } from '../src/CameraDirector.js';
import { PHYSICS, PRO } from '../src/config.js';
import { angleDelta, screenDirectionToWorld } from '../src/utils.js';

const DT = PHYSICS.fixedDt;
const DIRECTIONS = Object.freeze([
  ['left', -1, 0], ['right', 1, 0], ['up', 0, 1], ['down', 0, -1],
]);

function isolatedMatch(team, withBall = false) {
  const match = new Match({ seed: 41 });
  match.start({ mode: 'training', userTeam: team, formation: '5v5' });
  match.state = 'playing';
  match.countdown = 0;
  const player = match.controlledPlayer;
  match.ai._decide = () => {};
  for (const other of match.players) {
    if (other === player) continue;
    other.position.set(15, 0, 20);
    other.fall = 1;
    other.recovering = Infinity;
    other.action = null;
    other.desired.set(0, 0, 0);
    other.velocity.set(0, 0, 0);
  }
  player.position.set(0, 0, 0);
  player.velocity.set(0, 0, 0);
  player.desired.set(0, 0, 0);
  player.facing = team === 0 ? 0 : Math.PI;
  player.action = null;
  player.charge = null;
  player.fall = 0;
  player.recovering = 0;
  player.stamina = 1;
  const forwardZ = team === 0 ? 1 : -1;
  match.ball.reset(0, withBall ? forwardZ * 0.45 : 2);
  match.ballOwner = withBall ? player : null;
  match.possessionTeam = withBall ? team : null;
  match.drainEvents();
  return { match, player };
}

function realCameraBasis(match, mode = 'close') {
  const camera = new THREE.PerspectiveCamera();
  const director = new CameraDirector(camera);
  director.mode = mode;
  director.update(1 / 60, match);
  const forward = camera.getWorldDirection(new THREE.Vector3());
  forward.y = 0;
  forward.normalize();
  const right = forward.clone().cross(new THREE.Vector3(0, 1, 0)).normalize();
  return { forward, right };
}

function runDirection(team, moveX, moveZ, modifiers = {}) {
  const { match, player } = isolatedMatch(team);
  const { forward, right } = realCameraBasis(match);
  // Keep the ball away after measuring the centered playable camera.
  match.ball.reset(10, 10);
  const start = player.position.clone();
  const controlledId = match.controlledId;
  let yawTravel = 0;
  for (let step = 0; step < 90; step += 1) {
    const previousFacing = player.facing;
    match.handleInput({ ...modifiers, moveX, moveZ });
    match.fixedUpdate(DT);
    yawTravel += Math.abs(angleDelta(previousFacing, player.facing));
    match.drainEvents();
  }
  const delta = player.position.clone().sub(start);
  return {
    match, player, controlledId, yawTravel,
    screenX: delta.dot(right), screenY: delta.dot(forward),
    facingError: Math.abs(angleDelta(player.facing, Math.atan2(player.velocity.x, player.velocity.z))),
  };
}

test('shared stick conversion matches close and broadcast camera bases for both teams', () => {
  for (const team of [0, 1]) {
    const { match } = isolatedMatch(team);
    for (const mode of ['close', 'broadcast']) {
      const { forward, right } = realCameraBasis(match, mode);
      for (const [name, moveX, moveZ] of DIRECTIONS) {
        const actual = screenDirectionToWorld(moveX, moveZ, team);
        const expected = right.clone().multiplyScalar(moveX).addScaledVector(forward, moveZ);
        assert.ok(Math.abs(actual.x - expected.x) < 1e-9, `${mode} team ${team} ${name} x: ${actual.x} != ${expected.x}`);
        assert.ok(Math.abs(actual.z - expected.z) < 1e-9, `${mode} team ${team} ${name} z: ${actual.z} != ${expected.z}`);
      }
    }
  }
});

test('real fixed-step movement follows every screen direction without continuous spinning', () => {
  for (const team of [0, 1]) {
    for (const [name, moveX, moveZ] of DIRECTIONS) {
      const result = runDirection(team, moveX, moveZ);
      const expectedX = moveX;
      const expectedY = moveZ;
      const detail = JSON.stringify({ team, name, screenX: result.screenX, screenY: result.screenY, yawTravel: result.yawTravel });
      if (expectedX) assert.ok(result.screenX * expectedX > 0.2, detail);
      else assert.ok(Math.abs(result.screenX) < 0.02, detail);
      if (expectedY) assert.ok(result.screenY * expectedY > 0.2, detail);
      else assert.ok(Math.abs(result.screenY) < 0.02, detail);
      assert.equal(result.match.controlledId, result.controlledId, detail);
      assert.ok(result.yawTravel <= Math.PI + 0.02, `unbounded turn: ${detail}`);
      assert.ok(result.facingError < 0.03, `body does not settle onto movement: ${detail}`);
    }
  }
});

test('jockey keeps screen-correct movement while its body intentionally faces the ball', () => {
  for (const team of [0, 1]) {
    for (const [name, moveX, moveZ] of DIRECTIONS) {
      const result = runDirection(team, moveX, moveZ, { jockey: true });
      const detail = JSON.stringify({ team, name, screenX: result.screenX, screenY: result.screenY });
      if (moveX) assert.ok(result.screenX * moveX > 0.05, detail);
      else assert.ok(Math.abs(result.screenX) < 0.02, detail);
      if (moveZ) assert.ok(result.screenY * moveZ > 0.05, detail);
      else assert.ok(Math.abs(result.screenY) < 0.02, detail);
      assert.equal(result.player.aiState, 'JOCKEY', detail);
      assert.ok(result.player.desired.length() <= PRO.jockeySpeed + 1e-9, detail);
      assert.equal(result.match.controlledId, result.controlledId, detail);
    }
  }
});

test('a 180-degree reversal with the ball takes one bounded shortest-path turn', () => {
  for (const team of [0, 1]) {
    const { match, player } = isolatedMatch(team, true);
    const { forward } = realCameraBasis(match);
    const controlledId = match.controlledId;
    for (let step = 0; step < 90; step += 1) {
      match.handleInput({ moveX: 0, moveZ: 1 });
      match.fixedUpdate(DT);
      match.drainEvents();
    }
    let yawTravel = 0;
    for (let step = 0; step < 180; step += 1) {
      const previousFacing = player.facing;
      match.handleInput({ moveX: 0, moveZ: -1 });
      match.fixedUpdate(DT);
      yawTravel += Math.abs(angleDelta(previousFacing, player.facing));
      match.drainEvents();
    }
    assert.ok(yawTravel >= Math.PI - 0.05 && yawTravel <= Math.PI + 0.02,
      `team ${team} reversal yaw was ${yawTravel * 180 / Math.PI} degrees`);
    assert.ok(player.velocity.dot(forward) < -1, `team ${team} did not move in the new screen-down direction`);
    assert.equal(match.controlledId, controlledId);
  }
});

test('pass target and locked pass aim use the same screen directions as movement', () => {
  for (const team of [0, 1]) {
    const { match, player } = isolatedMatch(team, true);
    const mates = match.players.filter((entry) => entry.team === team && entry.role !== 'GK' && entry !== player);
    const leftMate = mates[0];
    const rightMate = mates[1];
    const left = screenDirectionToWorld(-1, 0, team);
    const right = screenDirectionToWorld(1, 0, team);
    for (const [mate, direction] of [[leftMate, left], [rightMate, right]]) {
      mate.fall = 0;
      mate.recovering = 0;
      mate.position.set(direction.x * 8, 0, direction.z * 8);
      mate.velocity.set(0, 0, 0);
    }
    assert.equal(match._pickPassTarget(player, { passAimX: -1, passAimZ: 0 }), leftMate, `team ${team} screen-left pass`);
    assert.equal(match._pickPassTarget(player, { passAimX: 1, passAimZ: 0 }), rightMate, `team ${team} screen-right pass`);

    leftMate.fall = 1;
    rightMate.fall = 1;
    for (const [name, moveX, moveZ] of DIRECTIONS) {
      player.action = null;
      match.handleInput({ passPressed: true, passAimX: moveX, passAimZ: moveZ, moveX, moveZ });
      const expected = screenDirectionToWorld(moveX, moveZ, team);
      assert.ok(player.action, `team ${team} ${name} pass did not start`);
      assert.equal(player.action.lockAim, true);
      assert.ok(Math.abs(player.action.aimX - expected.x) < 1e-9, `team ${team} ${name} locked aim x`);
      assert.ok(Math.abs(player.action.aimZ - expected.z) < 1e-9, `team ${team} ${name} locked aim z`);
    }
  }
});

function shootWithCurve(team, stickX) {
  const { match, player } = isolatedMatch(team, true);
  const side = team === 0 ? 1 : -1;
  player.skill = 1;
  player.stamina = 1;
  player.preferredFoot = 'Right';
  player.facing = team === 0 ? 0 : Math.PI;
  const forward = { x: Math.sin(player.facing), z: Math.cos(player.facing) };
  const right = { x: Math.cos(player.facing), z: -Math.sin(player.facing) };
  const boot = {
    x: player.position.x + forward.x * 0.43 + right.x * 0.16,
    z: player.position.z + forward.z * 0.43 + right.z * 0.16,
  };
  // Ideal boot distance and zero lateral offset remove accuracy/contact spin,
  // leaving only the explicit user curve in this comparison.
  match.ball.reset(boot.x + forward.x * 0.12, boot.z + forward.z * 0.12);
  match.ballOwner = player;
  match.possessionTeam = team;
  match.shooting.beginCharge(player);
  player.charge.time = 0.2;
  const action = match.shooting.releaseCharge(player, { moveX: stickX, moveZ: 1 });
  // Straighten the aim before contact while retaining the curve captured at
  // release. This isolates lateral bend from the initial shot direction.
  match.input = { moveX: 0, moveZ: 1 };
  match.shooting.update(0.3, match);
  assert.equal(action.contacted, true);
  assert.equal(action.contactQuality, 1);
  const start = match.ball.position.clone();
  for (let step = 0; step < 60; step += 1) match.ball.step(DT);
  return {
    spinY: match.ball.spin.y,
    screenX: -(match.ball.position.x - start.x) * side,
    screenY: (match.ball.position.z - start.z) * side,
  };
}

test('charged-shot curve bends toward the requested screen side for both teams', () => {
  for (const team of [0, 1]) {
    const left = shootWithCurve(team, -1);
    const neutral = shootWithCurve(team, 0);
    const right = shootWithCurve(team, 1);
    const detail = JSON.stringify({ team, left, neutral, right });
    assert.ok(left.spinY > 0 && right.spinY < 0, detail);
    assert.ok(Math.abs(neutral.spinY) < 1e-9, detail);
    assert.ok(left.screenX < neutral.screenX - 0.001, detail);
    assert.ok(right.screenX > neutral.screenX + 0.001, detail);
    assert.ok(left.screenY > 1 && neutral.screenY > 1 && right.screenY > 1, detail);
  }
});

test('charged shot contact converts live stick aim to the correct world direction', () => {
  for (const team of [0, 1]) {
    for (const [name, moveX, moveZ] of DIRECTIONS) {
      const { match, player } = isolatedMatch(team, true);
      match.input = { moveX, moveZ };
      match.shooting.beginCharge(player);
      player.charge.time = 0.2;
      const action = match.shooting.releaseCharge(player, match.input);
      const expected = screenDirectionToWorld(moveX, moveZ, team);
      assert.ok(Math.abs(action.aimX - expected.x) < 1e-9, `team ${team} ${name} release aim x`);
      assert.ok(Math.abs(action.aimZ - expected.z) < 1e-9, `team ${team} ${name} release aim z`);
      match.shooting.update(0.3, match);
      const velocity = match.ball.velocity.clone().setY(0).normalize();
      const alignment = velocity.x * expected.x + velocity.z * expected.z;
      assert.ok(alignment > 0.75, `team ${team} ${name} shot alignment ${alignment}; velocity ${match.ball.velocity.toArray()}`);
      assert.equal(match.stats[team].shots, 1);
    }
  }
});
