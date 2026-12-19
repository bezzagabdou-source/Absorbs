import test from 'node:test';
import assert from 'node:assert/strict';
import * as THREE from 'three';
import { Match } from '../src/Match.js';
import { DRIBBLING, FIELD, FORMATIONS, PHYSICS, RENDER } from '../src/config.js';

const DT = PHYSICS.fixedDt;

function isolated(team = 0, seed = 41) {
  const match = new Match({ seed, formation: '5v5' });
  match.start({ mode: 'training', userTeam: team, formation: '5v5' });
  match.state = 'playing';
  match.countdown = 0;
  match.duration = Infinity;
  match.ai.update = () => {};
  const owner = match.players.find((player) => player.team === team && player.role === 'FWD');
  match.controlledId = owner.id;
  for (const player of match.players) {
    player.action = null;
    player.charge = null;
    player.desired.set(0, 0, 0);
    player.velocity.set(0, 0, 0);
    player.controlCooldown = 0;
    player.controlTarget = null;
    player.possessionStartedAt = null;
    if (player === owner) continue;
    player.fall = 1;
    player.recovering = Infinity;
    player.position.set(player.team === 0 ? -FIELD.halfWidth + 2 : FIELD.halfWidth - 2, 0,
      player.id % 2 ? FIELD.halfLength - 2 : -FIELD.halfLength + 2);
  }
  owner.position.set(0, 0, 0);
  owner.facing = team === 0 ? 0 : Math.PI;
  owner.fall = 0;
  owner.recovering = 0;
  owner.stamina = 1;
  owner.balance = 1;
  owner.gaitPhase = 0.5;
  owner.contactCooldown = 1;
  owner.animationContact = false;
  match.ball.reset(0, team === 0 ? 0.46 : -0.46);
  match.ballOwner = owner;
  match.possessionTeam = team;
  match.drainEvents();
  return { match, owner };
}

test('the enlarged pitch and its derived formations stay inside the new boundaries', () => {
  assert.equal(FIELD.halfWidth * 2, 50);
  assert.equal(FIELD.halfLength * 2, 80);
  assert.ok(FIELD.halfWidth * FIELD.halfLength > 18 * 28 * 1.9);
  for (const [formation, slots] of Object.entries(FORMATIONS)) {
    const match = new Match({ seed: 5, formation });
    assert.equal(match.players.length, slots.length * 2);
    for (const player of match.players) {
      assert.ok(Math.abs(player.position.x) <= FIELD.halfWidth, `${formation}/${player.id} x`);
      assert.ok(Math.abs(player.position.z) <= FIELD.halfLength, `${formation}/${player.id} z`);
    }
  }
  assert.equal(RENDER.ballVisualScale > 1, true);
  assert.equal(FIELD.ballRadius, 0.11, 'readability must not silently change regulation physics');
});

test('a first touch is captured between gait events instead of tunnelling through the foot window', () => {
  const { match, owner } = isolated(0, 83);
  match.ballOwner = null;
  match.possessionTeam = null;
  owner.contactCooldown = 1;
  owner.gaitPhase = 0.5;
  owner.animationContact = false;
  match.ball.position.set(0, FIELD.ballRadius, 0.90);
  match.ball.previousPosition.set(0, FIELD.ballRadius, 1.20);
  match.ball.velocity.set(0, 0, -3.2);
  match.ball.ignoreTime = 0;
  match._updatePossession(DT);
  const events = match.drainEvents();
  const reception = events.find((event) => event.type === 'possession' && event.player === owner);
  assert.ok(reception, JSON.stringify(events.map((event) => event.type)));
  assert.equal(reception.captureMode, 'continuous-foot-window');
  assert.ok(reception.absorption >= 0.60 && reception.absorption <= 0.82);
  assert.equal(match.ballOwner, owner);
  assert.ok(Math.abs(match.ball.velocity.length() / 3.2 - (1 - reception.absorption)) < 1e-9);
});

test('a committed kick cannot be recaptured in its own contact step', () => {
  const { match, owner } = isolated(1, 84);
  const receiver = match.players.find((player) => player.team === owner.team && player.role === 'MID');
  receiver.fall = 0;
  receiver.recovering = 0;
  receiver.position.set(0, 0, -0.65);
  receiver.facing = Math.PI;
  receiver.animationContact = true;
  match.ball.kick({ direction: new THREE.Vector3(0, 0, -1), speed: 8, player: owner, team: owner.team });
  match.ballOwner = null;
  match._updatePossession(DT);
  assert.equal(match.ballOwner, null);
  assert.ok(match.ball.ignoreTime > 0);

  // The lockout is short, not a permanent reception ban.
  owner.fall = 1;
  receiver.controlCooldown = 0;
  match.ball.ignoreTime = 0;
  match.ball.position.set(receiver.position.x, FIELD.ballRadius, receiver.position.z - 0.5);
  match.ball.previousPosition.set(receiver.position.x, FIELD.ballRadius, receiver.position.z - 0.8);
  match.ball.velocity.set(0, 0, 2);
  match._updatePossession(DT);
  assert.equal(match.ballOwner, receiver);
});

test('normal running and sharp turns do not cause distance/control escapes for either team', () => {
  const reports = [];
  for (const team of [0, 1]) {
    for (const pattern of ['straight', 'sharp', 'sprint']) {
      const { match, owner } = isolated(team, 100 + team * 10 + pattern.length);
      const waypoints = [[3.5, 0], [0, 3.5], [-3.5, 0], [0, -3.5]];
      let waypoint = 0;
      let maxDistance = 0;
      const losses = [];
      for (let step = 0; step < 1800; step += 1) {
        const time = step * DT;
        let x = 0;
        let z = 0;
        if (pattern === 'straight' || pattern === 'sprint') {
          x = Math.sin(time * 0.7) * 0.35;
          z = Math.sin(time * 1.1) > 0 ? 1 : -1;
        } else {
          let target = waypoints[waypoint];
          if (Math.hypot(target[0] - owner.position.x, target[1] - owner.position.z) < 0.35) {
            waypoint = (waypoint + 1) % waypoints.length;
            target = waypoints[waypoint];
          }
          x = target[0] - owner.position.x;
          z = target[1] - owner.position.z;
        }
        owner.desired.set(x, 0, z);
        if (owner.desired.lengthSq() > 0.0001) owner.desired.normalize().multiplyScalar(pattern === 'sprint' ? 6.1 : 4.2);
        match.fixedUpdate(DT);
        const events = match.drainEvents();
        for (const event of events) {
          if (event.type === 'possessionLost') losses.push({ step, reason: event.reason, distance: event.distance });
        }
        const distance = Math.hypot(owner.position.x - match.ball.position.x, owner.position.z - match.ball.position.z);
        maxDistance = Math.max(maxDistance, distance);
        assert.equal(match.ballOwner, owner, `${team}/${pattern} lost ownership at step ${step}: ${JSON.stringify(losses)}`);
      }
      reports.push({ team, pattern, maxDistance, losses });
      assert.deepEqual(losses, [], `${team}/${pattern}`);
      assert.ok(maxDistance <= 1.5, `${team}/${pattern} reached ${maxDistance}`);
    }
  }
  assert.equal(reports.length, 6);
});

test('a real deflection releases ownership instead of being erased by recovery', () => {
  const { match, owner } = isolated(0, 99);
  const opponent = match.players.find((player) => player.team !== owner.team);
  opponent.fall = 0;
  opponent.recovering = 0;
  match._ballEvent({ type: 'playerContact', player: opponent, strength: 2.4, position: match.ball.position.clone() });
  const events = match.drainEvents();
  assert.equal(match.ballOwner, null);
  assert.ok(owner.controlCooldown > 0);
  assert.ok(events.some((event) => event.type === 'possessionLost' && event.reason === 'deflection'));
});

test('release hysteresis still releases a stationary stale owner outside the foot region', () => {
  const { match, owner } = isolated(0, 101);
  owner.velocity.set(0, 0, 0);
  owner.desired.set(0, 0, 0);
  match.ball.position.set(0, FIELD.ballRadius, DRIBBLING.releaseDistance + 0.2);
  match.ball.previousPosition.copy(match.ball.position);
  for (let step = 0; step < Math.ceil(DRIBBLING.releaseSeconds / DT) + 2; step += 1) match._updatePossession(DT);
  assert.equal(match.ballOwner, null);
  assert.ok(match.drainEvents().some((event) => event.type === 'possessionLost' && event.reason === 'distanceHysteresis'));
});
