import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/Match.js';
import { PHYSICS } from '../src/config.js';

const dt = PHYSICS.fixedDt;
function setup() {
  const m = new Match({ seed: 11 });
  m.start({ mode: 'training', userTeam: 0, minutes: 3 });
  m.countdown = 0; m.fixedUpdate(dt);
  const c = m.players.find((p) => p.team === 0 && p.role === 'MID');
  m.controlledId = c.id; c.position.set(0, 0, -6); c.facing = 0;
  m.ball.reset(0, -5.6); m.ballOwner = c; m.possessionTeam = 0;
  return { m, c };
}
const park = (m) => { for (const p of m.players) if (p.team === 1) { p.position.set(-14 + p.index * 7, 0, 20.5); p.velocity.set(0, 0, 0); p.desired.set(0, 0, 0); } };

for (const [name, stick, move] of [['drag back', { moveX: 0, moveZ: -1 }, 'dragBack'], ['sidestep', { moveX: 1, moveZ: 0 }, 'sidestep'], ['knock on', { moveX: 0, moveZ: 1 }, 'knockOn']]) {
  test(`skill move ${name} keeps possession`, () => {
    const { m, c } = setup();
    let seen = null;
    const emit = m.emit.bind(m); m.emit = (e) => { if (e.type === 'skill') seen = e.move; emit(e); };
    for (let i = 0; i < 90; i += 1) { park(m); m.handleInput({ moveX: 0, moveZ: 1 }); m.fixedUpdate(dt); }
    m.handleInput({ ...stick, skillPressed: true });
    for (let i = 0; i < 360; i += 1) { park(m); m.handleInput(move === 'knockOn' ? { moveX: 0, moveZ: 1 } : {}); m.fixedUpdate(dt); }
    assert.equal(seen, move);
    assert.equal(m.ballOwner, c);
  });
}

test('shielding blocks a tackle from an equal or weaker defender', () => {
  const { m, c } = setup();
  const opp = m.players.find((p) => p.team === 1 && p.role === 'DEF');
  opp.skill = 0.5; c.skill = 0.8; c.position.set(0, 0, 0); m.ball.reset(0, 0.4);
  opp.position.set(0.3, 0, 1.4); opp.facing = Math.PI;
  let blocked = 0; const emit = m.emit.bind(m); m.emit = (e) => { if (e.type === 'tackleBlocked') blocked += 1; emit(e); };
  for (let i = 0; i < 30; i += 1) { m.handleInput({ shield: true }); m.fixedUpdate(dt); }
  m.shooting.start(opp, 'tackle', { power: 0.8, aimX: -0.3, aimZ: -1 });
  for (let i = 0; i < 120; i += 1) { m.handleInput({ shield: true }); m.fixedUpdate(dt); }
  assert.equal(blocked, 1);
});

test('a released stick never hands the user player to the AI', () => {
  const { m, c } = setup();
  for (let i = 0; i < 480; i += 1) { park(m); m.handleInput({}); m.fixedUpdate(dt); }
  assert.equal(m.controlledId, c.id);
  assert.equal(m.ballOwner, c);
});

test('user pass finds the stick-direction teammate but never steals control', () => {
  const { m, c } = setup();
  const mate = m.players.find((p) => p.team === 0 && p.role === 'FWD');
  mate.position.set(3, 0, 6);
  for (let i = 0; i < 30; i += 1) { park(m); mate.desired.set(0, 0, 0); m.handleInput({ moveX: 0.4, moveZ: 1 }); m.fixedUpdate(dt); }
  m.handleInput({ passPressed: true, moveX: 0.4, moveZ: 1 });
  for (let i = 0; i < 360 && m.ballOwner !== mate; i += 1) { park(m); mate.desired.set(0, 0, 0); m.handleInput({}); m.fixedUpdate(dt); }
  assert.equal(m.ballOwner, mate);
  assert.equal(m.controlledId, c.id, 'the passer stays selected after the pass');
  assert.equal(m.selectControlled(mate.id), true, 'the user explicitly takes the receiver');
  assert.equal(m.controlledId, mate.id);
});
