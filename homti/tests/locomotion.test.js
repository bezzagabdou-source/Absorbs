import test from 'node:test';
import assert from 'node:assert/strict';
import * as THREE from 'three';
import { Locomotion, EXPERIMENTAL_JUMP_FADE_SECONDS } from '../src/Locomotion.js';

function clip(name, duration, height) {
  return new THREE.AnimationClip(name, duration, [
    new THREE.VectorKeyframeTrack('Bip01.position', [0, duration], [0, 0, 0, 0, height, 0]),
  ]);
}

function fixture({ enabled = false, includeJump = true } = {}) {
  const model = new THREE.Group();
  const bone = new THREE.Bone();
  bone.name = 'Bip01';
  model.add(bone);
  const rig = {
    model,
    restoreAnimatedPose() {}, captureAnimatedPose() {}, additive() {}, lookAtBall() {},
    footWorldPosition() { return new THREE.Vector3(); }, solveLegIK() { return false; },
  };
  const clips = [clip('Idle', 2, 0), clip('Walk', 1, 0.1), clip('Run', 0.8, 0.2)];
  if (includeJump) clips.push(clip('Jump', 1, 1));
  const locomotion = new Locomotion(rig, clips, { walkSpeed: 1.4, runSpeed: 2.6, jumpEnabled: enabled });
  const player = {
    velocity: new THREE.Vector3(), position: new THREE.Vector3(), skill: 0.5,
    turnAmount: 0, action: null, role: 'OUT', contactPulse: 0, facing: 0,
  };
  const ball = { position: new THREE.Vector3(100, 0, 100) };
  const update = (dt = 1 / 60, speed = 0) => {
    player.velocity.set(speed, 0, 0);
    locomotion.update(dt, player, ball, false);
    return locomotion.diagnostics();
  };
  return { locomotion, update };
}

function close(actual, expected, message) {
  assert.ok(Math.abs(actual - expected) < 1e-6, `${message || 'weight'}: ${actual} != ${expected}`);
}

test('flag-off locomotion preserves Idle/Walk/Run weights and cannot trigger Jump', () => {
  const { locomotion, update } = fixture({ enabled: false });
  assert.equal(locomotion.triggerJump(), false);
  let state = update(1 / 60, 0);
  close(state.weights.Idle, 1); close(state.weights.Walk, 0); close(state.weights.Run, 0); close(state.weights.Jump, 0);
  state = update(1 / 60, 1);
  close(state.weights.Idle, 0); close(state.weights.Walk, 1); close(state.weights.Run, 0); close(state.weights.Jump, 0);
  assert.equal(state.currentClip, 'Walk');
  state = update(1 / 60, 2.6);
  close(state.weights.Idle, 0); close(state.weights.Walk, 0); close(state.weights.Run, 1); close(state.weights.Jump, 0);
  assert.equal(state.currentClip, 'Run');
  assert.equal(state.enabled, false);
});

test('enabled but idle Jump leaves the reviewed locomotion weights unchanged', () => {
  const off = fixture({ enabled: false });
  const on = fixture({ enabled: true });
  for (const speed of [0, 1, 2.6]) {
    const expected = off.update(1 / 60, speed);
    const actual = on.update(1 / 60, speed);
    for (const name of ['Idle', 'Walk', 'Run']) close(actual.weights[name], expected.weights[name], `${name} at ${speed}`);
    close(actual.weights.Jump, 0);
    assert.equal(actual.currentClip, expected.currentClip);
  }
});

test('experimental Jump fades, clamps manual time, returns to locomotion and can retrigger', () => {
  const { locomotion, update } = fixture({ enabled: true });
  assert.equal(locomotion.triggerJump(), true);
  assert.equal(locomotion.triggerJump(), false, 'a second trigger is rejected during playback/fade');
  let state = update(EXPERIMENTAL_JUMP_FADE_SECONDS / 2);
  close(state.weight, 0.5); close(state.weights.Idle, 0.5); close(state.weights.Jump, 0.5);
  close(state.time, EXPERIMENTAL_JUMP_FADE_SECONDS / 2);
  state = update(EXPERIMENTAL_JUMP_FADE_SECONDS / 2);
  close(state.weight, 1); close(state.weights.Idle, 0); close(state.weights.Jump, 1);
  assert.equal(state.currentClip, 'Jump');
  assert.equal(locomotion.actions.Jump.paused, true);
  for (let frame = 0; frame < 240 && (state.active || state.weight > 0); frame += 1) {
    state = update(1 / 60);
    assert.ok(state.time <= state.duration + 1e-9, 'manual clip time never exceeds duration');
    assert.ok(state.weight >= 0 && state.weight <= 1);
  }
  assert.equal(state.active, false);
  close(state.time, state.duration);
  close(state.weight, 0); close(state.weights.Jump, 0); close(state.weights.Idle, 1);
  assert.equal(state.currentClip, 'Idle');
  assert.equal(locomotion.triggerJump(), true, 'a completed Jump can be triggered again');
});

test('enabled flag without a Jump clip fails closed without affecting locomotion', () => {
  const { locomotion, update } = fixture({ enabled: true, includeJump: false });
  assert.equal(locomotion.jumpEnabled, false);
  assert.equal(locomotion.triggerJump(), false);
  const state = update(1 / 60, 1);
  close(state.weights.Idle, 0); close(state.weights.Walk, 1); close(state.weights.Run, 0);
  assert.equal(state.currentClip, 'Walk');
});
