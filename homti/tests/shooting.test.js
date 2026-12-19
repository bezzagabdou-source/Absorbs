import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/Match.js';
import { FIELD, PHYSICS } from '../src/config.js';

function readyMatch(seed = 5) {
  const match = new Match({ seed });
  match.start({ mode: 'training', userTeam: 0 });
  match.countdown = 0;
  match.fixedUpdate(PHYSICS.fixedDt);
  const player = match.players.find((entry) => entry.team === 0 && entry.role === 'FWD');
  player.position.set(0, 0, 0);
  player.velocity.set(0, 0, 0);
  player.action = null;
  match.ball.reset(0.35, 0.35);
  match.ballOwner = player;
  return { match, player };
}

test('longer shoot charge produces more power', () => {
  const first = readyMatch(1);
  const second = readyMatch(2);
  first.match.shooting.beginCharge(first.player);
  second.match.shooting.beginCharge(second.player);
  first.match.shooting.updateCharge(first.player, 0.15);
  second.match.shooting.updateCharge(second.player, 1.0);
  const weak = first.match.shooting.releaseCharge(first.player, { moveZ: 1 });
  const strong = second.match.shooting.releaseCharge(second.player, { moveZ: 1 });
  assert.ok(strong.power > weak.power);
  assert.ok(strong.power <= 1);
});

test('shot contact applies velocity, counts a shot and releases possession', () => {
  const { match, player } = readyMatch();
  match.shooting.start(player, 'shot', { power: 1, aimZ: 1, curve: 0.4 });
  match.shooting.update(0.3, match);
  assert.ok(match.ball.velocity.z > 15);
  assert.ok(match.ball.spin.y > 0);
  assert.equal(match.stats[0].shots, 1);
  assert.equal(match.ballOwner, null);
  assert.ok(match.drainEvents().some((event) => event.type === 'shot'));
});

test('chip has real loft and backspin', () => {
  const { match, player } = readyMatch();
  match.shooting.start(player, 'chip', { power: 0.8, aimZ: 1 });
  match.shooting.update(0.3, match);
  assert.ok(match.ball.velocity.y > 4);
  assert.ok(match.ball.spin.x > 0);
});

test('pass increments passes rather than shots', () => {
  const { match, player } = readyMatch();
  match.shooting.start(player, 'pass', { power: 0.6, aimZ: 1 });
  match.shooting.update(0.25, match);
  assert.equal(match.stats[0].passes, 1);
  assert.equal(match.stats[0].shots, 0);
});

test('kick preparation retains possession until the contact phase', () => {
  const { match, player } = readyMatch();
  for (const other of match.players) if (other !== player) other.position.set(12, 0, 12);
  match.shooting.start(player, 'shot', { power: 0.8, aimZ: 1 });
  match.ball.position.set(1.7, FIELD.ballRadius, 0);
  match.ball.previousPosition.copy(match.ball.position);
  match.ball.velocity.set(0, 0, 0);
  match._updatePossession(PHYSICS.fixedDt);
  assert.equal(match.ballOwner, player, 'wind-up must not lose the ball to the generic capture radius');
  player.action.contacted = true;
  match._updatePossession(PHYSICS.fixedDt);
  assert.notEqual(match.ballOwner, player, 'a completed whiff can release possession');
});

test('a whiff does not teleport or kick a distant ball', () => {
  const { match, player } = readyMatch();
  match.ball.reset(8, 8);
  const before = match.ball.position.clone();
  match.shooting.start(player, 'shot', { power: 1, aimZ: 1 });
  match.shooting.update(0.3, match);
  assert.equal(match.ball.velocity.length(), 0);
  assert.deepEqual(match.ball.position.toArray(), before.toArray());
  assert.ok(match.drainEvents().some((event) => event.type === 'whiff'));
});

test('best pass excludes self, goalkeeper and distant team-mates', () => {
  const { match, player } = readyMatch();
  const mate = match.players.find((entry) => entry.team === 0 && entry.role === 'MID');
  mate.position.set(2, 0, 8);
  const result = match.shooting.bestPass(player, match);
  assert.ok(result);
  assert.notEqual(result, player);
  assert.notEqual(result.role, 'GK');
  assert.equal(result.team, player.team);
});
