import test from 'node:test';
import assert from 'node:assert/strict';
import * as THREE from 'three';
import { BallPhysics } from '../src/BallPhysics.js';
import { FIELD, PHYSICS } from '../src/config.js';

const dt = PHYSICS.fixedDt;

test('size-5 ball and fixed timestep match the configurable real-world baseline', () => {
  const ball = new BallPhysics();
  assert.equal(ball.radius, 0.11);
  assert.equal(ball.mass, 0.43);
  assert.equal(Math.round(1 / dt), 120);
});

test('gravity accelerates an airborne ball downward', () => {
  const ball = new BallPhysics();
  ball.position.y = 5;
  for (let i = 0; i < 60; i += 1) ball.step(dt);
  assert.ok(ball.position.y < 5);
  assert.ok(ball.velocity.y < 0);
});

test('ground contact bounces with restitution and then rolls', () => {
  const ball = new BallPhysics();
  ball.position.y = FIELD.ballRadius;
  ball.velocity.set(2, -5, 0);
  ball.step(dt);
  // Continuous impact resolution uses the unused portion of the timestep after
  // contact, so the ball has already started rising instead of being clamped.
  assert.ok(ball.position.y >= FIELD.ballRadius);
  assert.ok(ball.position.y < FIELD.ballRadius + 0.05);
  assert.ok(ball.velocity.y > 0);
  assert.ok(ball.velocity.y < 5 * PHYSICS.groundRestitution + 0.2);
});

test('a ball crossing the goal line emits exactly one goal for team 0', () => {
  const ball = new BallPhysics();
  const events = [];
  ball.position.set(0, FIELD.ballRadius, FIELD.halfLength - 0.05);
  ball.previousPosition.copy(ball.position);
  ball.velocity.set(0, 0, 12);
  ball.step(0.03, (event) => events.push(event));
  ball.step(0.03, (event) => events.push(event));
  const goals = events.filter((event) => event.type === 'goal');
  assert.equal(goals.length, 1);
  assert.equal(goals[0].scoringTeam, 0);
});

test('team 1 scores at the opposite goal', () => {
  const ball = new BallPhysics();
  const events = [];
  ball.position.set(0, FIELD.ballRadius, -FIELD.halfLength + 0.05);
  ball.previousPosition.copy(ball.position);
  ball.velocity.set(0, 0, -12);
  ball.step(0.03, (event) => events.push(event));
  assert.equal(events.find((event) => event.type === 'goal').scoringTeam, 1);
});

test('goal post collision reflects the ball and emits post', () => {
  const ball = new BallPhysics();
  const events = [];
  ball.position.set(FIELD.goalWidth / 2 + 0.15, 0.5, FIELD.halfLength);
  ball.previousPosition.copy(ball.position);
  ball.velocity.set(-5, 0, 0);
  ball.step(0.01, (event) => events.push(event));
  assert.ok(events.some((event) => event.type === 'post'));
  assert.ok(ball.velocity.x > 0);
});

test('Magnus spin bends a moving ball sideways', () => {
  const straight = new BallPhysics();
  const curved = new BallPhysics();
  straight.position.set(0, 1, 0);
  curved.position.copy(straight.position);
  straight.velocity.set(0, 0, 12);
  curved.velocity.copy(straight.velocity);
  curved.spin.set(0, 24, 0);
  for (let i = 0; i < 20; i += 1) { straight.step(dt); curved.step(dt); }
  assert.ok(curved.position.x > straight.position.x + 0.001);
});

test('side-line exit emits out once', () => {
  const ball = new BallPhysics();
  const events = [];
  ball.position.set(FIELD.halfWidth + 1.35, FIELD.ballRadius, 0);
  ball.previousPosition.copy(ball.position);
  ball.velocity.set(4, 0, 0);
  ball.step(0.03, (event) => events.push(event));
  ball.step(0.03, (event) => events.push(event));
  assert.equal(events.filter((event) => event.type === 'out').length, 1);
});

test('prediction is finite and includes gravity', () => {
  const ball = new BallPhysics();
  ball.position.set(0, 1, 0);
  ball.velocity.set(1, 4, 2);
  const predicted = ball.predict(0.5);
  assert.ok(Number.isFinite(predicted.x + predicted.y + predicted.z));
  assert.ok(predicted.y < 3);
  assert.ok(predicted instanceof THREE.Vector3);
});

test('the bundled C++ core is explicit and the compatibility fallback is labelled', () => {
  const native = new BallPhysics();
  assert.equal(native.backend, 'C++17 / WebAssembly');
  assert.equal(native.diagnostics().continuousCollision, true);
  assert.ok(native.diagnostics().bytes > 0);
  const fallback = new BallPhysics({ native: false });
  assert.equal(fallback.backend, 'JavaScript compatibility fallback');
  assert.equal(fallback.diagnostics().continuousCollision, false);
});

test('an overlapping post only responds while the ball is approaching', () => {
  const outgoing = new BallPhysics();
  const x = FIELD.goalWidth / 2 + FIELD.postRadius + outgoing.radius - 0.02;
  outgoing.position.set(x, 0.5, FIELD.halfLength);
  outgoing.previousPosition.copy(outgoing.position);
  outgoing.velocity.set(5, 0, 0);
  const outgoingEvents = [];
  outgoing.step(0.01, (event) => outgoingEvents.push(event));
  assert.ok(!outgoingEvents.some((event) => event.type === 'post'));
  assert.ok(outgoing.velocity.x > 0);

  const approaching = new BallPhysics();
  approaching.position.copy(outgoing.position);
  approaching.previousPosition.copy(approaching.position);
  approaching.velocity.set(-5, 0, 0);
  const approachingEvents = [];
  approaching.step(0.01, (event) => approachingEvents.push(event));
  assert.ok(approachingEvents.some((event) => event.type === 'post'));
  assert.ok(approaching.velocity.x > 0);
});

test('goal prediction never reports a below-ground crossing', () => {
  const ball = new BallPhysics();
  ball.position.set(0, FIELD.ballRadius, -FIELD.halfLength + 1);
  ball.previousPosition.copy(ball.position);
  ball.velocity.set(0, -10, -12);
  const intersection = ball.predictGoal(-FIELD.halfLength, 2);
  assert.ok(intersection);
  assert.ok(intersection.position.y >= FIELD.ballRadius);
  assert.ok(ball.predict(1).y >= FIELD.ballRadius);
});

test('native and compatibility predictors share trajectories and goal intersections', () => {
  const scenarios = [
    { position: [0, FIELD.ballRadius, -8], velocity: [1, 5, 14], spin: [8, 3, -2], goalZ: FIELD.halfLength },
    { position: [2, 0.8, 4], velocity: [-3, 2, -11], spin: [-4, 12, 3], goalZ: -FIELD.halfLength },
    { position: [0, FIELD.ballRadius, 0], velocity: [4, 0, 7], spin: [0, 0, 0], goalZ: FIELD.halfLength },
  ];
  for (const scenario of scenarios) {
    const native = new BallPhysics();
    const fallback = new BallPhysics({ native: false });
    for (const ball of [native, fallback]) {
      ball.reset(scenario.position[0], scenario.position[2]);
      ball.position.fromArray(scenario.position);
      ball.previousPosition.fromArray(scenario.position);
      ball.velocity.fromArray(scenario.velocity);
      ball.spin.fromArray(scenario.spin);
    }
    const before = native.position.toArray();
    for (const time of [0, 0.25, 0.5, 1, 2]) {
      const expected = native.predict(time);
      const actual = fallback.predict(time);
      assert.ok(expected.distanceTo(actual) < 1e-8, `prediction delta at ${time}s: ${expected.distanceTo(actual)}`);
      assert.ok(Number.isFinite(actual.x + actual.y + actual.z));
    }
    assert.deepEqual(native.position.toArray(), before, 'prediction must not mutate the live ball');
    const expectedGoal = native.predictGoal(scenario.goalZ, 2.5);
    const actualGoal = fallback.predictGoal(scenario.goalZ, 2.5);
    assert.equal(Boolean(expectedGoal), Boolean(actualGoal));
    if (expectedGoal) {
      assert.ok(Math.abs(expectedGoal.time - actualGoal.time) < 1e-8);
      assert.ok(expectedGoal.position.distanceTo(actualGoal.position) < 1e-8);
    }
  }
  const pooledNative = new BallPhysics();
  const pooledFallback = new BallPhysics({ native: false });
  for (const ball of [pooledNative, pooledFallback]) {
    ball.reset(0, -8);
    ball.velocity.set(1, 5, 14);
    ball.spin.set(8, 3, -2);
    const target = new THREE.Vector3();
    assert.equal(ball.predict(0.5, target), target, 'debug prediction can reuse its output vector');
    assert.ok(Number.isFinite(target.x + target.y + target.z));
  }
  const fallback = new BallPhysics({ native: false });
  fallback.reset(0, -8);
  fallback.velocity.set(1, 5, 14);
  assert.ok(fallback.predict(1).z > -8, 'long-range fallback prediction must not freeze horizontal motion');
  assert.equal(fallback.diagnostics().nativeEnvironmentCCD, false);
  assert.equal(fallback.diagnostics().playerCapsuleCCD, true);
  assert.equal(fallback.diagnostics().continuousCollision, false, 'aggregate CCD is true only when environment and player coverage are both active');
});
