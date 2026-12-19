import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/Match.js';
import { ReplaySystem } from '../src/Replay.js';
import { PHYSICS } from '../src/config.js';

const dt = PHYSICS.fixedDt;
function live() {
  const m = new Match({ seed: 5 });
  m.start({ mode: 'match', userTeam: 0, minutes: 3 });
  m.countdown = 0; m.fixedUpdate(dt);
  return m;
}

test('kickoff taker starts with his foot on the ball', () => {
  const m = new Match({ seed: 3 });
  m.start({ mode: 'match', userTeam: 0, minutes: 3 });
  const taker = m.players.find((p) => p.team === 0 && p.role === 'FWD');
  assert.ok(Math.hypot(taker.position.x - m.ball.position.x, taker.position.z - m.ball.position.z) < 0.6);
  assert.equal(m.countdownTotal, 3);
});

test('replay plays recorded footage and restores the live match exactly', () => {
  const m = live();
  const replay = new ReplaySystem();
  for (let i = 0; i < 360; i += 1) { m.fixedUpdate(dt); replay.capture(m, dt); }
  assert.ok(replay.frames.length > 40);
  const before = JSON.stringify({ b: m.ball.position, p: m.players.map((p) => [p.position, p.facing, p.velocity]) });
  const firstBall = replay.frames[replay.frames.length - 30].ball;
  assert.equal(replay.start('goal', m, { seconds: 1, speed: 0.5 }), true);
  // frame 0 of the replay is the recorded pose, not the live one
  assert.ok(Math.abs(m.ball.position.x - firstBall[0]) < 1e-9);
  let steps = 0;
  while (!replay.update(1 / 60, m).done && steps < 2000) steps += 1;
  assert.ok(steps > 30 && steps < 2000);
  replay.end(m);
  assert.equal(replay.active, false);
  assert.equal(JSON.stringify({ b: m.ball.position, p: m.players.map((p) => [p.position, p.facing, p.velocity]) }), before);
});

test('replay refuses to start with too little footage and can be skipped', () => {
  const m = live();
  const replay = new ReplaySystem();
  assert.equal(replay.start('foul', m), false);
  for (let i = 0; i < 240; i += 1) { m.fixedUpdate(dt); replay.capture(m, dt); }
  assert.equal(replay.start('foul', m, { seconds: 2 }), true);
  replay.skip = true;
  assert.equal(replay.update(0.016, m).done, true);
  replay.end(m);
});
