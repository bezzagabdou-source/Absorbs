import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/Match.js';
import { FIELD, PHYSICS } from '../src/config.js';
import { distance2D } from '../src/utils.js';

const dt = PHYSICS.fixedDt;

function playingMatch(seed = 11) {
  const match = new Match({ seed });
  match.start({ mode: 'match', userTeam: 0, minutes: 3 });
  match.countdown = 0;
  match.fixedUpdate(dt);
  assert.equal(match.state, 'playing');
  return match;
}

test('match creates exactly 5v5 with one goalkeeper per team', () => {
  const match = new Match({ seed: 1 });
  assert.equal(match.players.length, 10);
  assert.equal(match.players.filter((p) => p.team === 0).length, 5);
  assert.equal(match.players.filter((p) => p.team === 1).length, 5);
  assert.equal(match.players.filter((p) => p.team === 0 && p.role === 'GK').length, 1);
  assert.equal(match.players.filter((p) => p.team === 1 && p.role === 'GK').length, 1);
  assert.equal(new Set(match.players.map((p) => p.id)).size, 10);
});

test('two simulated seconds remain finite at fixed 120 Hz', () => {
  const match = new Match({ seed: 4 });
  for (let i = 0; i < 240; i += 1) match.fixedUpdate(dt);
  for (const player of match.players) {
    assert.ok(Number.isFinite(player.position.x + player.position.y + player.position.z));
    assert.ok(Math.abs(player.position.x) <= FIELD.halfWidth);
    assert.ok(Math.abs(player.position.z) <= FIELD.halfLength);
  }
  assert.ok(Number.isFinite(match.ball.position.x + match.ball.position.y + match.ball.position.z));
});

test('goal updates score, scorer and goal state, then restart keeps score', () => {
  const match = playingMatch();
  const scorer = match.players.find((p) => p.team === 0 && p.role === 'FWD');
  match.ball.lastTouch = scorer;
  match.ball.position.set(0, FIELD.ballRadius, FIELD.halfLength - 0.1);
  match.ball.previousPosition.copy(match.ball.position);
  match.ball.velocity.set(0, 0, 12);
  match.ball.step(0.03, (event) => match._ballEvent(event));
  assert.deepEqual(match.score, [1, 0]);
  assert.equal(match.state, 'goal');
  assert.equal(match.goalPayload.scorer, scorer);
  assert.equal(scorer.matchGoals, 1);
  match.restartAfterGoal(1);
  assert.equal(match.state, 'countdown');
  assert.deepEqual(match.score, [1, 0]);
});

test('fulltime fires once when the configurable duration expires', () => {
  const match = new Match({ seed: 8 });
  match.start({ mode: 'match', userTeam: 0, minutes: 0.001 });
  match.countdown = 0;
  match.fixedUpdate(dt);
  for (let i = 0; i < 40 && match.state !== 'fulltime'; i += 1) match.fixedUpdate(dt);
  assert.equal(match.state, 'fulltime');
  const count = match.drainEvents().filter((event) => event.type === 'fulltime').length;
  assert.equal(count, 1);
  match.fixedUpdate(dt);
  assert.equal(match.drainEvents().filter((event) => event.type === 'fulltime').length, 0);
});

test('out awards a restart to the other team', () => {
  const match = playingMatch();
  match.ball.lastTouchTeam = 0;
  match._ballEvent({ type: 'out', position: match.ball.position.clone(), outX: true, outZ: false, lastTouchTeam: 0 });
  assert.equal(match.possessionTeam, 1);
  assert.ok(match.pendingRestart, 'the throw-in has a short whistle delay');
  for (let index = 0; index < 80; index += 1) match.fixedUpdate(dt);
  assert.ok(match.drainEvents().some((event) => event.type === 'restart' && event.team === 1 && event.reason === 'throw-in'));
});

test('rear strong tackle can produce a foul and knockdown', () => {
  const match = playingMatch(3);
  match.random = () => 0; // guaranteed foul branch for a deterministic test.
  const tackler = match.players.find((p) => p.team === 1 && p.role === 'DEF');
  const victim = match.players.find((p) => p.team === 0 && p.role === 'FWD');
  tackler.position.copy(victim.position);
  tackler.position.x += 0.4;
  tackler.facing = victim.facing;
  tackler.velocity.set(0, 0, 6);
  tackler.action = { type: 'tackle', time: 0.23, duration: 0.62, contactAt: 0.22 };
  match.ballOwner = victim;
  match.ball.position.copy(victim.position);
  match._tackleContact(tackler, victim);
  assert.equal(match.stats[1].fouls, 1);
  assert.ok(victim.fall > 0);
  assert.equal(match.ballOwner, null);
  assert.equal(match.pendingRestart.team, victim.team);
  assert.ok(match.drainEvents().some((event) => event.type === 'foul'));
  for (let i = 0; i < 133; i += 1) match._updatePendingRestart(dt);
  assert.equal(match.pendingRestart, null);
  assert.equal(match.ballOwner.team, victim.team);
  assert.ok(match.drainEvents().some((event) => event.type === 'restart' && event.reason === 'foul' && event.team === victim.team));
});

test('tackle contact before its active window cannot foul or move the ball', () => {
  const match = playingMatch(3);
  const tackler = match.players.find((p) => p.team === 1 && p.role === 'DEF');
  const victim = match.players.find((p) => p.team === 0 && p.role === 'FWD');
  tackler.position.copy(victim.position);
  tackler.position.x += 0.4;
  tackler.action = { type: 'tackle', time: 0.1, duration: 0.62, contactAt: 0.22 };
  match.ballOwner = victim;
  match.ball.position.copy(victim.position);
  const velocity = match.ball.velocity.clone();
  match._tackleContact(tackler, victim);
  assert.equal(match.stats[1].fouls, 0);
  assert.equal(match.stats[1].tackles, 0);
  assert.equal(match.ballOwner, victim);
  assert.deepEqual(match.ball.velocity, velocity);
  assert.equal(match.pendingRestart, null);
});

test('clean tackle contact is atomic and cannot kick the ball twice', () => {
  const match = playingMatch(3);
  match.random = () => 0.99;
  const tackler = match.players.find((p) => p.team === 1 && p.role === 'DEF');
  const victim = match.players.find((p) => p.team === 0 && p.role === 'FWD');
  tackler.position.copy(victim.position);
  tackler.position.x += 0.4;
  tackler.facing = victim.facing + Math.PI;
  tackler.velocity.set(0, 0, 2);
  tackler.action = { type: 'tackle', time: 0.23, duration: 0.62, contactAt: 0.22 };
  match.ballOwner = victim;
  match.ball.position.copy(victim.position);
  match._tackleContact(tackler, victim);
  const velocity = match.ball.velocity.clone();
  match._tackleContact(tackler, victim);
  assert.deepEqual(match.ball.velocity, velocity);
  assert.equal(match.stats[1].fouls, 0);
  assert.equal(match.drainEvents().filter((event) => event.type === 'tackle').length, 1);
});

test('dribbling keeps the ball near the owner foot', () => {
  const match = playingMatch(9);
  const owner = match.controlledPlayer;
  match.ballOwner = owner;
  owner.velocity.set(0, 0, 2.5);
  match.ball.position.copy(owner.position);
  for (let i = 0; i < 90; i += 1) {
    match._updatePossession(dt);
    match.ball.step(dt);
  }
  assert.equal(match.ballOwner, owner);
  assert.ok(distance2D(owner.position, match.ball.position) < 1.55);
});

test('HUD snapshot includes stable player identity and per-match goals', () => {
  const match = playingMatch(21);
  const snapshot = match.snapshot();
  assert.equal(snapshot.players.length, 10);
  for (const player of snapshot.players) {
    assert.equal(typeof player.name, 'string');
    assert.ok(player.name.length > 0);
    assert.ok(Number.isInteger(player.number));
    assert.equal(player.matchGoals, 0);
  }
  const scorer = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  scorer.matchGoals = 2;
  assert.equal(match.snapshot().players.find((player) => player.id === scorer.id).matchGoals, 2);
  match.start({ mode: 'match', userTeam: 0, minutes: 3 });
  assert.equal(scorer.matchGoals, 0);
});

test('possession percentages always total 100', () => {
  const match = new Match({ seed: 2 });
  match.stats[0].possession = 30;
  match.stats[1].possession = 70;
  assert.deepEqual(match.possessionPercent(), [30, 70]);
  match.stats[0].possession = 0;
  match.stats[1].possession = 0;
  assert.deepEqual(match.possessionPercent(), [50, 50]);
});
