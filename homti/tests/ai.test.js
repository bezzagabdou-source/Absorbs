import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/Match.js';
import { FIELD, GOALKEEPER, PHYSICS } from '../src/config.js';

function playing(seed = 17) {
  const match = new Match({ seed });
  match.start({ mode: 'match', userTeam: 0, minutes: 3 });
  match.countdown = 0;
  match.fixedUpdate(PHYSICS.fixedDt);
  return match;
}

test('AI carrier shoots when close to goal', () => {
  const match = playing();
  const striker = match.players.find((p) => p.team === 0 && p.role === 'FWD');
  striker.position.set(0, 0, 18);
  striker.aiTimer = 0;
  striker.action = null;
  match.ballOwner = striker;
  match.ball.position.copy(striker.position);
  match.random = () => 0.1;
  match.ai.update(match, PHYSICS.fixedDt, null);
  assert.equal(striker.aiState, 'ATTACK');
  assert.equal(striker.action?.type, 'shot');
});

test('only the nearest defender presses while others mark or hold formation', () => {
  const match = playing();
  const owner = match.players.find((p) => p.team === 0 && p.role === 'MID');
  match.ballOwner = owner;
  match.ball.position.set(0, 0.11, 0);
  owner.position.set(0, 0, 0);
  const defenders = match.players.filter((p) => p.team === 1 && p.role === 'DEF');
  defenders[0].position.set(1, 0, 1);
  defenders[1].position.set(12, 0, 12);
  match.ai.update(match, PHYSICS.fixedDt, null);
  assert.equal(defenders[0].aiState, 'PRESS');
  assert.notEqual(defenders[1].aiState, 'PRESS');
});

test('user input uses the camera basis for both teams, including horizontal directions', () => {
  const match = playing();
  for (const team of [0, 1]) {
    match.userTeam = team;
    const player = match.players.find((p) => p.team === team && p.role === 'FWD');
    match.controlledId = player.id;
    const side = team === 0 ? 1 : -1;
    for (const [moveX, moveZ] of [[-1, 0], [1, 0], [0, 1], [0, -1]]) {
      match.input = { moveX, moveZ, sprint: false };
      match.ai.update(match, PHYSICS.fixedDt, player.id);
      const desired = player.desired.clone().normalize();
      assert.ok(Math.abs(desired.x + moveX * side) < 1e-9, `team ${team} horizontal sign`);
      assert.ok(Math.abs(desired.z - moveZ * side) < 1e-9, `team ${team} forward sign`);
    }
  }
});

test('selected player is never taken over by the AI when the stick is released', () => {
  const match = playing();
  const striker = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  match.controlledId = striker.id;
  striker.position.set(0, 0, 18);
  striker.aiTimer = 0;
  striker.action = null;
  match.ballOwner = striker;
  match.ball.position.set(0, FIELD.ballRadius, 18);
  match.input = { moveX: 0, moveZ: 0, sprint: false };
  for (let i = 0; i < 240; i += 1) match.ai.update(match, PHYSICS.fixedDt, striker.id);
  assert.equal(match.controlledId, striker.id);
  assert.equal(striker.action, null, 'no automatic shot/pass while the user idles');
  assert.equal(striker.aiState, 'USER');
});

test('goalkeeper predicts an on-target ball and dives', () => {
  const match = playing();
  const keeper = match.players.find((p) => p.team === 0 && p.role === 'GK');
  keeper.position.set(0, 0, -FIELD.halfLength + 0.8);
  keeper.action = null;
  keeper.keeperState = { decision: 0, distribute: 0, lastSave: -10 };
  match.ball.position.set(1.8, 0.8, -FIELD.halfLength + 10);
  match.ball.velocity.set(0.4, 0.5, -15);
  match.random = () => 0.5;
  match.goalkeeper.random = () => 0.5;
  match.goalkeeper.update(keeper, match, PHYSICS.fixedDt);
  assert.equal(keeper.action, null, 'human reaction delay must precede the dive');
  for (let index = 0; index < 30 && !keeper.action; index += 1) match.goalkeeper.update(keeper, match, PHYSICS.fixedDt);
  assert.equal(keeper.action?.type, 'dive');
  assert.ok([-1, 1].includes(keeper.action.direction));
});

test('nearest AI defender autonomously starts a tackle against the carrier', () => {
  const match = playing();
  const owner = match.players.find((p) => p.team === 0 && p.role === 'MID');
  const defender = match.players.find((p) => p.team === 1 && p.role === 'DEF');
  owner.position.set(0, 0, 0);
  owner.aiTimer = 10;
  owner.action = null;
  defender.position.set(1.2, 0, 0);
  defender.action = null;
  defender.touchCooldown = 0;
  match.ballOwner = owner;
  match.ball.position.copy(owner.position);
  match.ai.update(match, PHYSICS.fixedDt, null);
  assert.equal(defender.aiState, 'PRESS');
  assert.equal(defender.action?.type, 'tackle');
  assert.equal(match.stats[1].tackles, 1);
});

test('fast incoming balls cannot be captured by generic goalkeeper possession', () => {
  const match = playing();
  const keeper = match.players.find((p) => p.team === 0 && p.role === 'GK');
  for (const player of match.players) if (player !== keeper) player.position.set(12, 0, 12);
  keeper.position.set(0, 0, -21.2);
  match.ballOwner = null;
  match.ball.position.set(0, 0.11, -21.1);
  match.ball.velocity.set(0, 0, -12);
  match._updatePossession(PHYSICS.fixedDt);
  assert.notEqual(match.ballOwner, keeper);
});

test('goalkeeper save attempt has one roll and cannot repeat on a parry', () => {
  const match = playing();
  const keeper = match.players.find((p) => p.team === 0 && p.role === 'GK');
  keeper.position.set(0, 0, -21.2);
  keeper.action = null;
  keeper.readyCrouch = GOALKEEPER.lowReadyCrouch;
  keeper.keeperState = { decision: 0, distribute: 0, lastSave: -10, reactionRemaining: 0 };
  match.ballOwner = null;
  match.ball.position.set(0, 0.11, -21.1);
  match.ball.previousPosition.copy(match.ball.position);
  match.ball.velocity.set(0, 0, -12);
  match.time = 10;
  // The first roll succeeds but the high-speed ball is parried, not caught.
  match.goalkeeper.random = () => 0;
  const save = match.goalkeeper._trySave(keeper, match);
  assert.equal(save?.caught, false);
  assert.equal(match.stats[0].saves, 1);
  assert.ok(match.ball.velocity.length() > 0);

  // Even after the old cooldown expires, the same incoming threat cannot get
  // a second roll. Restore the incoming segment to isolate the latch from the
  // outgoing-parry guard.
  match.time += 0.5;
  match.ball.position.set(0, 0.11, -21.1);
  match.ball.previousPosition.copy(match.ball.position);
  match.ball.velocity.set(0, 0, -12);
  const velocity = match.ball.velocity.clone();
  match.goalkeeper._trySave(keeper, match);
  assert.deepEqual(match.ball.velocity, velocity);
  assert.equal(match.stats[0].saves, 1);

  // A genuinely new threat gets one new attempt.
  keeper.keeperState.threatId = 1;
  keeper.keeperState.saveThreatId = null;
  match.time += 0.5;
  match.goalkeeper._trySave(keeper, match);
  assert.equal(match.stats[0].saves, 2);
});

test('formation roles remain distinct during open play', () => {
  const match = new Match({ seed: 99 });
  match.ai.update(match, PHYSICS.fixedDt, null);
  assert.ok(match.players.some((p) => p.aiState === 'KEEP'));
  assert.ok(match.players.some((p) => ['CHASE', 'FORMATION', 'ATTACK'].includes(p.aiState)));
});
