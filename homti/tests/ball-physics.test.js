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
  assert.equal(ball.position.y, FIELD.ballRadius);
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
