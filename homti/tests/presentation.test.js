import test from 'node:test';
import assert from 'node:assert/strict';
import * as THREE from 'three';
import { RenderInterpolator } from '../src/RenderInterpolator.js';

function fixture() {
  return {
    players: [
      { id: 4, position: new THREE.Vector3(0, 0, 0), facing: 3.1 },
      { id: 8, position: new THREE.Vector3(2, 0, 1), facing: 0 },
    ],
    ball: { position: new THREE.Vector3(0, 0.11, 0) },
  };
}

test('render interpolation samples fixed-step snapshots without mutating authoritative state', () => {
  const match = fixture();
  const interpolator = new RenderInterpolator(match);
  interpolator.beforeStep(match);
  match.players[0].position.set(2, 0.2, 4);
  match.players[0].facing = -3.1;
  match.ball.position.set(4, 0.3, 8);

  const halfway = interpolator.sample(match, 0.5);
  assert.ok(Math.abs(halfway.players[0].position.x - 1) < 1e-6);
  assert.ok(Math.abs(halfway.players[0].position.y - 0.1) < 1e-6);
  assert.ok(Math.abs(halfway.players[0].position.z - 2) < 1e-6);
  assert.ok(Math.abs(Math.abs(halfway.players[0].facing) - Math.PI) < 1e-6, 'facing takes the short angular arc');
  assert.ok(Math.abs(halfway.ballPosition.z - 4) < 1e-6);
  assert.deepEqual(match.players[0].position.toArray(), [2, 0.2, 4]);
  assert.deepEqual(match.ball.position.toArray(), [4, 0.3, 8]);

  const end = interpolator.sample(match, 1);
  assert.equal(end.players, halfway.players, 'player samples are pooled');
  assert.equal(end.ballPosition, halfway.ballPosition, 'ball sample is pooled');
  assert.deepEqual(end.players[0].position.toArray(), [2, 0.2, 4]);
});

test('render interpolation resynchronizes teleports and roster changes', () => {
  const match = fixture();
  const interpolator = new RenderInterpolator(match);
  interpolator.beforeStep(match);
  match.players[0].position.set(20, 0, 20);
  interpolator.sync(match);
  assert.deepEqual(interpolator.sample(match, 0).players[0].position.toArray(), [20, 0, 20]);

  match.players.push({ id: 11, position: new THREE.Vector3(-2, 0, 3), facing: 1 });
  interpolator.sync(match);
  const sampled = interpolator.sample(match, 0.5);
  assert.equal(sampled.players.length, 3);
  assert.deepEqual(sampled.players[2].position.toArray(), [-2, 0, 3]);
});
