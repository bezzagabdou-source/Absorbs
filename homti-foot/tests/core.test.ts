import assert from 'node:assert/strict';
import test from 'node:test';
import { createInitialState, FixedStepper, kickBall, stepSimulation } from '../src/core/sim.ts';

test('movement advances on fixed deltas and remains inside street bounds', () => {
  const state = createInitialState();
  for (let index = 0; index < 600; index += 1) stepSimulation(state, { x: 1, y: 0, sprint: true });
  assert.ok(state.playerX <= 4.65 && state.playerX >= -4.65);
  assert.ok(Number.isFinite(state.playerX));
  assert.ok(state.playerX > 0);
});

test('negative vertical input moves toward the far goal', () => {
  const state = createInitialState();
  for (let index = 0; index < 60; index += 1) stepSimulation(state, { x: 0, y: -1, sprint: false });
  assert.ok(state.playerZ < 3.4);
});

test('diagonal movement does not exceed sprint speed', () => {
  const state = createInitialState();
  for (let index = 0; index < 60; index += 1) stepSimulation(state, { x: 1, y: -1, sprint: true });
  assert.ok(Math.hypot(state.velocityX, state.velocityZ) <= 5.501);
});

test('kick charge is bounded and moves ball toward opponent goal', () => {
  const state = createInitialState();
  kickBall(state, 'shot', 99);
  assert.ok(state.ballVz < -8);
  assert.ok(Number.isFinite(state.ballVx));
});

test('fixed stepper caps catch-up work during a long frame', () => {
  const fixed = new FixedStepper();
  let updates = 0;
  fixed.advance(0.1, () => { updates += 1; });
  assert.ok(updates <= 5);
  assert.ok(fixed.droppedSteps >= 1);
});

test('zero input damps player movement without NaN', () => {
  const state = createInitialState();
  stepSimulation(state, { x: 0, y: 0, sprint: false });
  assert.ok(Number.isFinite(state.playerZ));
  assert.ok(state.playerZ > 3.3);
});
