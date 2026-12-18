import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/Match.js';
import { PHYSICS } from '../src/config.js';

const dt = PHYSICS.fixedDt;

function runFullMatch(seed, userTeam) {
  const match = new Match({ seed });
  // A negative user team is an explicit test-only AI-vs-AI configuration:
  // no player is controlled and no automatic user-team switch can occur.
  match.start({ mode: 'match', userTeam, minutes: 0.75 });
  match.countdown = 0;
  const events = [];
  let steps = 0;
  while (match.state !== 'fulltime' && steps < 12000) {
    match.fixedUpdate(dt);
    events.push(...match.drainEvents());
    if (match.state === 'goal') match.restartAfterGoal(1 - match.goalPayload.scoringTeam);
    if (match.state === 'countdown') match.countdown = Math.min(match.countdown, 0.05);
    steps += 1;
  }
  assert.equal(match.state, 'fulltime', `seed ${seed} must reach fulltime`);
  assert.ok(steps < 12000, `seed ${seed} must not deadlock`);
  for (const player of match.players) {
    assert.ok(Number.isFinite(player.position.x + player.position.y + player.position.z));
  }
  assert.ok(Number.isFinite(match.ball.position.x + match.ball.position.y + match.ball.position.z));
  return { match, events };
}

function totals(runs) {
  return runs.reduce((sum, { match, events }) => ({
    goals: sum.goals + match.score[0] + match.score[1],
    shots: sum.shots + match.stats[0].shots + match.stats[1].shots,
    passes: sum.passes + match.stats[0].passes + match.stats[1].passes,
    tackles: sum.tackles + match.stats[0].tackles + match.stats[1].tackles,
    fouls: sum.fouls + match.stats[0].fouls + match.stats[1].fouls,
    saves: sum.saves + match.stats[0].saves + match.stats[1].saves,
    possession: sum.possession + events.filter((event) => event.type === 'possession').length,
    teamShots: [sum.teamShots[0] + match.stats[0].shots, sum.teamShots[1] + match.stats[1].shots],
  }), { goals: 0, shots: 0, passes: 0, tackles: 0, fouls: 0, saves: 0, possession: 0, teamShots: [0, 0] });
}

test('idle-user quick matches have autonomous pressing, passing and shots', () => {
  const runs = [1, 7, 19, 43, 91].map((seed) => runFullMatch(seed, 0));
  const result = totals(runs);
  // These are the seeds that previously produced five 0-0 matches, zero
  // shots and only one pass. Do not weaken this to a forced-goal smoke test.
  assert.ok(result.tackles >= 30, JSON.stringify(result));
  assert.ok(result.passes >= 30, JSON.stringify(result));
  assert.ok(result.shots >= 5, JSON.stringify(result));
  assert.ok(result.goals >= 1, JSON.stringify(result));
  assert.ok(result.possession >= 25, JSON.stringify(result));
});

test('genuine AI-vs-AI full matches produce two-way open play and goals', () => {
  const runs = Array.from({ length: 10 }, (_, index) => runFullMatch(index + 1, -1));
  const result = totals(runs);
  assert.ok(result.teamShots[0] > 0 && result.teamShots[1] > 0, JSON.stringify(result));
  assert.ok(result.shots >= 8, JSON.stringify(result));
  assert.ok(result.goals >= 3, JSON.stringify(result));
  assert.ok(result.passes >= 60, JSON.stringify(result));
  assert.ok(result.tackles >= 30, JSON.stringify(result));
  assert.ok(result.possession >= 50, JSON.stringify(result));
  assert.ok(runs.every(({ match }) => match.controlledId === null));
});
