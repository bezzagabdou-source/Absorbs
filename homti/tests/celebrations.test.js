import test from 'node:test';
import assert from 'node:assert/strict';
import { CelebrationSystem } from '../src/Celebrations.js';
import { CELEBRATIONS, FIELD, PHYSICS } from '../src/config.js';
import { Match } from '../src/Match.js';

function goalContext() {
  const match = new Match({ seed: 31 });
  match.start({ mode: 'match', userTeam: 0, minutes: 3 });
  match.countdown = 0;
  match.fixedUpdate(PHYSICS.fixedDt);
  const scorer = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  scorer.position.set(2, 0, 4);
  match.score[0] = 1;
  const payload = {
    type: 'goal', scoringTeam: 0, scorer, ownGoal: false,
    scorerName: scorer.name, score: [1, 0], minute: 10,
    position: match.ball.position.clone(),
  };
  const celebration = new CelebrationSystem();
  celebration.start(payload, match, CELEBRATIONS.map((item) => item.id));
  return { match, scorer, payload, celebration };
}

test('all fifteen requested celebrations can be selected and reach the skinned player action', () => {
  for (const item of CELEBRATIONS) {
    const { match, scorer, celebration } = goalContext();
    assert.equal(celebration.select(item.id, match, CELEBRATIONS.map((entry) => entry.id)), true, item.id);
    celebration.update(1 / 60, match);
    assert.equal(scorer.action.type, 'celebration', item.id);
    assert.equal(scorer.action.celebration, item.id, item.id);
  }
});

test('selector rejects changes after its real five-second window', () => {
  const { match, celebration } = goalContext();
  celebration.update(5.01, match);
  assert.equal(celebration.selectionTime, 0);
  assert.equal(celebration.active, true);
  assert.equal(celebration.select('slide', match, CELEBRATIONS.map((item) => item.id)), false);
});

test('corner celebration moves the real player toward a corner without teleporting', () => {
  const { match, scorer, celebration } = goalContext();
  celebration.select('corner', match, CELEBRATIONS.map((item) => item.id));
  const before = scorer.position.clone();
  celebration.update(0.5, match);
  const distance = before.distanceTo(scorer.position);
  assert.ok(distance > 0.5 && distance <= 4.1 * 0.5 + 0.001, `move=${distance}`);
  assert.ok(Math.abs(scorer.position.x) <= FIELD.halfWidth);
  assert.ok(Math.abs(scorer.position.z) <= FIELD.halfLength);
});

test('celebration ends into a kickoff countdown and preserves the score', () => {
  const { match, celebration } = goalContext();
  celebration.update(6.5, match);
  assert.equal(celebration.active, false);
  assert.equal(match.state, 'countdown');
  assert.deepEqual(match.score, [1, 0]);
  assert.equal(match.countdown, 1.6);
});

test('windmill uses bounded root motion around its anchor', () => {
  const { match, scorer, celebration } = goalContext();
  celebration.select('windmill', match, CELEBRATIONS.map((item) => item.id));
  for (let i = 0; i < 60; i += 1) celebration.update(1 / 60, match);
  assert.ok(Math.hypot(scorer.position.x - 2, scorer.position.z - 4) < 1.2);
});
