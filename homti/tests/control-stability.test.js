import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/Match.js';
import { CONTROL, PHYSICS } from '../src/config.js';

const dt = PHYSICS.fixedDt;

function playingMatch(seed = 23) {
  const match = new Match({ seed });
  match.start({ mode: 'training', userTeam: 0, minutes: 3, formation: '5v5' });
  match.countdown = 0;
  match.fixedUpdate(dt);
  match.drainEvents();
  return match;
}

function squad(match, team = match.userTeam) {
  return match.players.filter((player) => player.team === team)
    .sort((a, b) => a.index - b.index || a.id - b.id);
}

function passFixture() {
  const match = playingMatch();
  match.ai.update = () => {};
  const passer = match.players.find((player) => player.team === 0 && player.role === 'MID');
  const receiver = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  for (const player of match.players) {
    if (player === passer || player === receiver) continue;
    player.fall = 1;
    player.recovering = Infinity;
    player.position.set(15, 0, 20);
  }
  passer.position.set(0, 0, 0);
  passer.velocity.set(0, 0, 0);
  passer.desired.set(0, 0, 0);
  passer.facing = 0;
  passer.action = null;
  passer.charge = null;
  passer.fall = 0;
  passer.recovering = 0;
  receiver.position.set(0, 0, 8);
  receiver.velocity.set(0, 0, 0);
  receiver.desired.set(0, 0, 0);
  receiver.fall = 0;
  receiver.recovering = 0;
  match.controlledId = passer.id;
  match.ball.reset(0, 0.45);
  match.ballOwner = passer;
  match.possessionTeam = 0;
  return { match, passer, receiver };
}

test('a user pass never switches control without an explicit switch action', () => {
  const { match, passer } = passFixture();
  const switches = [];
  match.handleInput({ passPressed: true, moveX: 0, moveZ: 0, passAimX: 0, passAimZ: 1 });
  for (let index = 0; index < 120; index += 1) {
    match.handleInput({});
    match.fixedUpdate(dt);
    switches.push(...match.drainEvents().filter((event) => event.type === 'switch'));
  }
  assert.equal(match.stats[0].passes, 1, 'the pass itself must still happen');
  assert.equal(match.controlledId, passer.id, 'the passer remains selected until the user chooses somebody else');
  assert.equal(switches.length, 0, 'no hidden follow-pass switch is allowed');
});

test('the switch button cycles through all five players in fixed squad order, including GK and fallen players', () => {
  const match = playingMatch();
  const players = squad(match);
  assert.equal(players.length, 5);
  players[4].fall = 1;
  match.controlledId = players[2].id;
  const expected = [players[3], players[4], players[0], players[1], players[2]];
  for (const player of expected) {
    match.switchControlled({ moveX: 0, moveZ: 0, switchAimX: 0, switchAimZ: 0 });
    assert.equal(match.controlledId, player.id, `expected fixed-order selection of index ${player.index}`);
  }
});

test('direct selection can choose every member of the user squad and rejects the opponent', () => {
  const match = playingMatch();
  for (const player of squad(match)) {
    assert.equal(match.selectControlledByIndex(player.index), true);
    assert.equal(match.controlledId, player.id);
  }
  const opponent = squad(match, 1)[0];
  assert.equal(match.selectControlled(opponent.id), false);
  assert.notEqual(match.controlledId, opponent.id);
});

test('manual selection cancels stale AI actions and gives immediate movement control', () => {
  const match = playingMatch();
  const players = squad(match);
  const previous = players[2];
  const selected = players[3];
  match.controlledId = previous.id;
  previous.charge = { time: 0.8 };
  previous.action = { type: 'pass', contacted: false, time: 0 };
  selected.action = { type: 'shot', contacted: false, time: 0 };
  selected.velocity.set(5, 0, 0);
  assert.equal(match.selectControlled(selected.id), true);
  assert.equal(previous.charge, null);
  assert.equal(previous.action, null);
  assert.equal(selected.action, null);
  match.handleInput({ moveX: 1, moveZ: 0 });
  match.fixedUpdate(dt);
  assert.ok(selected.desired.x > 0, 'the newly selected player responds on the very next simulation step');
});

test('a switch press consumes the input frame instead of also passing or shooting with the old player', () => {
  const { match, passer } = passFixture();
  match.handleInput({ switchPressed: true, passPressed: true, shootPressed: true, moveX: 0, moveZ: 1 });
  assert.notEqual(match.controlledId, passer.id);
  assert.equal(passer.action, null);
  assert.equal(passer.charge, null);
  assert.equal(match.stats[0].passes, 0);
  assert.equal(match.stats[0].shots, 0);
});

test('a new match always starts with the deterministic kickoff taker selected', () => {
  const match = playingMatch();
  const defender = match.players.find((player) => player.team === 0 && player.role === 'DEF');
  match.controlledId = defender.id;
  match.start({ mode: 'match', userTeam: 0, minutes: 3, formation: '5v5' });
  const striker = match.players.find((player) => player.team === 0 && player.role === 'FWD');
  assert.equal(match.controlledId, striker.id);
});

test('manual selection works during countdown but kick actions remain locked', () => {
  const match = new Match({ seed: 31 });
  match.start({ mode: 'match', userTeam: 0, minutes: 3, formation: '5v5' });
  const players = squad(match);
  const before = match.controlledId;
  match.handleInput({ switchPressed: true, passPressed: true, shootPressed: true });
  assert.notEqual(match.controlledId, before);
  assert.equal(match.state, 'countdown');
  assert.ok(match.players.every((player) => !player.action && !player.charge));
  assert.equal(players.length, 5);
});

test('possession, proximity and restart clocks cannot steal a manual selection', () => {
  const match = playingMatch();
  const selected = squad(match)[2];
  const other = squad(match)[4];
  match.controlledId = selected.id;
  match.ballOwner = other;
  match.ball.reset(other.position.x, other.position.z + 0.4);
  match.resetPositions(1);
  assert.equal(match.controlledId, selected.id, 'a goal/kickoff restart preserves the explicit selection');
  match.ballOwner = other;
  for (let index = 0; index < 600; index += 1) {
    match._autoSwitch(dt);
    match._updatePossession(dt);
  }
  assert.equal(match.controlledId, selected.id);
});

test('live AI, open play, goals and restarts never steal the explicit selection for either team', () => {
  for (const team of [0, 1]) {
    const match = new Match({ seed: team === 0 ? 770 : 775 });
    match.start({ mode: 'match', userTeam: team, minutes: 0.25, formation: '5v5' });
    match.countdown = 0;
    match.fixedUpdate(dt);
    const selected = squad(match)[2];
    assert.equal(match.selectControlled(selected.id, 'direct'), true);
    match.drainEvents();
    match.controlHistory = [];
    let steps = 0;
    let restarts = 0;
    while (match.state !== 'fulltime' && steps < 5000) {
      const moveX = Math.sin(steps / 97) * 0.55;
      const moveZ = Math.cos(steps / 131) * 0.75;
      match.handleInput({
        moveX, moveZ, passAimX: moveX, passAimZ: moveZ,
        sprint: steps % 240 < 60,
        passPressed: match.ballOwner === selected && steps % 180 === 0,
      });
      match.fixedUpdate(dt);
      const events = match.drainEvents();
      assert.equal(match.controlledId, selected.id, `team ${team}, step ${steps}: live AI changed control`);
      assert.equal(events.some((event) => event.type === 'switch'), false, `team ${team}, step ${steps}: hidden switch event`);
      restarts += events.filter((event) => event.type === 'afterGoal' || event.type === 'restart').length;
      if (match.state === 'goal') match.restartAfterGoal(1 - match.goalPayload.scoringTeam);
      if (match.state === 'countdown') match.countdown = Math.min(match.countdown, 0.05);
      steps += 1;
    }
    assert.equal(match.state, 'fulltime', `team ${team} did not complete the live-AI match`);
    assert.equal(match.controlHistory.length, 0);
    assert.ok(steps > 1800, `team ${team} completed too few live steps: ${steps}`);
    assert.ok(restarts > 0, `team ${team} fixture must exercise a real goal/restart path`);
  }
});

test('manual-only control is an explicit configuration invariant', () => {
  assert.equal(CONTROL.autoSwitch, false);
  assert.equal(CONTROL.followPass, false);
});
