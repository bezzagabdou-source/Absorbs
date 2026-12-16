import assert from 'node:assert/strict';
import { BALL_MAX_SPEED, BALL_R, JOYSTICK_DEADZONE, TICK_DT } from '../src/core/constants.ts';
import { applyStickCurve, SeededRng } from '../src/core/math.ts';
import {
  claimDailyReward,
  createDefaultProfile,
  deserializeProfile,
  serializeProfile,
} from '../src/core/storage.ts';
import { LOCALES, isRtl } from '../src/data/localization.ts';
import { getMapDef } from '../src/maps/mapDefinitions.ts';
import { buildMapColliders } from '../src/physics/collisions.ts';
import { stepBallPhysics, type BallStepEvent } from '../src/physics/ballPhysics.ts';
import { MatchSim } from '../src/gameplay/matchSim.ts';
import {
  createTournament,
  getCurrentPlayerTournamentMatch,
  purchaseOrEquipItem,
  recordTournamentMatchResult,
  upgradeCareerAttribute,
} from '../src/gameplay/meta.ts';
import type { BallSimState, InputState, MatchConfig } from '../src/core/types.ts';

function idleInput(): InputState {
  return {
    moveX: 0, moveZ: 0, sprint: false,
    shootHeld: false, shootPressed: false, shootReleased: false,
    passPressed: false, lobPressed: false,
    skillPressed: false, skillSwipeX: 0, skillSwipeZ: 0,
    tacklePressed: false, switchPressed: false, pausePressed: false, cameraPressed: false,
  };
}

function makeBall(x = 0, y = BALL_R, z = 0, vx = 0, vy = 0, vz = 0, spinY = 0): BallSimState {
  return {
    x, y, z, prevX: x, prevY: y, prevZ: z,
    vx, vy, vz, spinX: 0, spinY, spinZ: 0,
    rollAngleX: 0, rollAngleZ: 0, owner: -1,
    lastTouch: -1, lastTouchTeam: -1, prevTouch: -1, prevTouchTeam: -1,
    lastTouchWall: false, lastTouchFirstTime: true, inGoal: 0, inBoxSide: 0,
    scuff: 0, surface: 'asphalt', shotId: 1, lastShotPower: 0.8,
  };
}

const map = getMapDef('cite');
const cols = buildMapColliders(map);
let passed = 0;

function test(name: string, fn: () => void): void {
  fn();
  passed++;
  console.log(`  PASS  ${name}`);
}

console.log('\n=== HOMTI FOOT Automated Verification Suite ===\n');

// 1. Physics sanity
test('ball never produces NaN or leaves street bounds at MAX_SPEED', () => {
  const rng = new SeededRng(101);
  const events: BallStepEvent[] = [];
  const ball = makeBall(0, 1.2, 0, BALL_MAX_SPEED, 8.0, BALL_MAX_SPEED * 0.7, 4.0);
  for (let i = 0; i < 1200; i++) {
    stepBallPhysics(ball, TICK_DT, map, cols, 'leather', null, rng, events);
    assert.ok(Number.isFinite(ball.x) && Number.isFinite(ball.y) && Number.isFinite(ball.z));
    assert.ok(Math.abs(ball.x) <= map.streetHalfX + 2.3, `ball escaped x: ${ball.x}`);
    assert.ok(Math.abs(ball.z) <= map.streetHalfZ + 0.7, `ball escaped z: ${ball.z}`);
    assert.ok(ball.y >= BALL_R - 1e-4, `ball sunk y: ${ball.y}`);
  }
});

test('ball crossing outside the stone goal never counts as a goal', () => {
  const rng = new SeededRng(202);
  const events: BallStepEvent[] = [];
  const ball = makeBall(map.pitchHalfX - 1.5, 0.2, map.goalHalfW + 1.2, 22, 0, 0);
  for (let i = 0; i < 40; i++) {
    stepBallPhysics(ball, TICK_DT, map, cols, 'leather', null, rng, events);
  }
  assert.equal(ball.inGoal, 0, 'outside-of-stone ball must not register goal');
});

test('ball blasted cleanly inside stone goal mouth registers exact goal', () => {
  const rng = new SeededRng(303);
  const events: BallStepEvent[] = [];
  const ball = makeBall(map.pitchHalfX - 2.0, 0.35, 0.2, 28, 0.8, 0);
  for (let i = 0; i < 30; i++) {
    stepBallPhysics(ball, TICK_DT, map, cols, 'leather', null, rng, events);
    if (ball.inGoal !== 0) break;
  }
  assert.equal(ball.inGoal, 1, 'shot through mouth must register +1 goal');
});

test('Magnus spin curves ball laterally in flight', () => {
  const events: BallStepEvent[] = [];
  const bPos = makeBall(-6, 1.0, 0, 20, 2.0, 0, 6.0);
  const bNeg = makeBall(-6, 1.0, 0, 20, 2.0, 0, -6.0);
  for (let i = 0; i < 35; i++) {
    stepBallPhysics(bPos, TICK_DT, map, cols, 'plastic', null, new SeededRng(4), events);
    stepBallPhysics(bNeg, TICK_DT, map, cols, 'plastic', null, new SeededRng(4), events);
  }
  assert.ok(Math.abs(bPos.z - bNeg.z) > 0.3, `expected Magnus separation, got ${bPos.z} vs ${bNeg.z}`);
});

test('puddle zone slows rolling ball significantly more than asphalt', () => {
  const events: BallStepEvent[] = [];
  const bAsphalt = makeBall(-4, BALL_R, 0, 8, 0, 0);
  const bPuddle = makeBall(-4.8, BALL_R, 3.2, 8, 0, 0); // inside cite puddle zone
  for (let i = 0; i < 18; i++) {
    stepBallPhysics(bAsphalt, TICK_DT, map, cols, 'leather', null, new SeededRng(5), events);
    stepBallPhysics(bPuddle, TICK_DT, map, cols, 'leather', null, new SeededRng(5), events);
  }
  assert.ok(bPuddle.vx < bAsphalt.vx, `puddle ball (${bPuddle.vx}) should be slower than asphalt (${bAsphalt.vx})`);
});

test('parked car collider bounces ball cleanly', () => {
  const car = map.parkedCars[0];
  const events: BallStepEvent[] = [];
  const ball = makeBall(car.x, 0.5, car.z + 1.5, 0, 0, -14);
  let sawCar = false;
  for (let i = 0; i < 20; i++) {
    stepBallPhysics(ball, TICK_DT, map, cols, 'leather', null, new SeededRng(6), events);
    if (events.some((e) => e.type === 'car')) sawCar = true;
  }
  assert.ok(sawCar, 'expected parked car bounce event');
  assert.ok(ball.vz > 0, 'ball should rebound toward positive Z after hitting -Z parked car');
});

// 2. AI & Match simulation stability
for (const size of [2, 3, 4, 5] as const) {
  test(`headless full ${size}v${size} match finishes cleanly with zero NaN`, () => {
    const cfg: MatchConfig = {
      mode: 'quick',
      mapId: 'cite',
      teamSize: size,
      goalLimit: 5,
      durationSecs: 45,
      difficulty: 'medium',
      ballVariant: 'leather',
      goalStyle: 'stones',
      rules: {
        oneTouchOnly: false,
        rushKeeper: size === 2,
        noKeeper: size === 2,
        nextGoalWins: false,
        winnerStays: false,
        disputedFouls: true,
        trafficEvents: true,
        chalkLines: true,
        whistleAudio: false,
      },
      seed: 1000 + size,
    };
    const sim = new MatchSim(cfg);
    sim.triggerTrafficEvent(true);
    const inp = idleInput();
    for (let i = 0; i < 60 * 160 && sim.phase !== 'ended'; i++) {
      sim.step(TICK_DT, inp);
      assert.ok(Number.isFinite(sim.ball.x) && Number.isFinite(sim.ball.z));
      for (const p of sim.players) {
        assert.ok(Number.isFinite(p.x) && Number.isFinite(p.z));
      }
    }
    assert.equal(
      sim.phase,
      'ended',
      `expected ended phase for ${size}v${size}, got ${sim.phase} (score=${sim.score[0]}-${sim.score[1]}, clock=${sim.clockSecs.toFixed(1)}, traffic=${sim.traffic.active}/${sim.traffic.pauseTimer.toFixed(1)})`
    );
  });
}

test('house rule: oneTouchOnly rejects non-first-time goals', () => {
  const cfg: MatchConfig = {
    mode: 'quick', mapId: 'cite', teamSize: 2, goalLimit: 3, durationSecs: 180,
    difficulty: 'easy', ballVariant: 'leather', goalStyle: 'stones',
    rules: {
      oneTouchOnly: true, rushKeeper: false, noKeeper: true, nextGoalWins: false,
      winnerStays: false, disputedFouls: false, trafficEvents: false, chalkLines: true, whistleAudio: false,
    },
    seed: 77,
  };
  const sim = new MatchSim(cfg);
  sim.phase = 'playing';
  sim.ball.lastTouchFirstTime = false;
  sim.ball.x = map.pitchHalfX - 0.5;
  sim.ball.z = 0;
  sim.ball.y = 0.25;
  sim.ball.vx = 18;
  sim.ball.vz = 0;
  sim.ball.owner = -1;
  for (let i = 0; i < 20; i++) sim.step(TICK_DT, idleInput());
  assert.equal(sim.score[0], 0, 'non-first-time shot must be disallowed under 1-touch rule');
});

test('penalty shootout & skills challenge execute cleanly', () => {
  const penSim = new MatchSim({
    mode: 'penalty', mapId: 'casbah', teamSize: 2, goalLimit: 0, durationSecs: 0,
    difficulty: 'medium', ballVariant: 'leather', goalStyle: 'bricks',
    rules: { oneTouchOnly: false, rushKeeper: false, noKeeper: false, nextGoalWins: false, winnerStays: false, disputedFouls: false, trafficEvents: false, chalkLines: true, whistleAudio: false },
  });
  for (let i = 0; i < 20; i++) penSim.step(TICK_DT, idleInput());
  assert.equal(penSim.phase, 'penalty_setup');

  const skSim = new MatchSim({
    mode: 'skills', skillChallengeId: 'target_shot', mapId: 'cite', teamSize: 2, goalLimit: 0, durationSecs: 45,
    difficulty: 'easy', ballVariant: 'leather', goalStyle: 'sandals',
    rules: { oneTouchOnly: false, rushKeeper: false, noKeeper: false, nextGoalWins: false, winnerStays: false, disputedFouls: false, trafficEvents: false, chalkLines: true, whistleAudio: false },
  });
  for (let i = 0; i < 30; i++) skSim.step(TICK_DT, idleInput());
  assert.ok(skSim.skillTimer < 45);
});

// 3. Storage, Shop, Daily, Tournament & Career
test('save/load round-trips cleanly and recovers from corrupted JSON', () => {
  const prof = createDefaultProfile();
  prof.coins = 777;
  prof.settings.language = 'ar';
  const round = deserializeProfile(serializeProfile(prof));
  assert.equal(round.coins, 777);
  assert.equal(round.settings.language, 'ar');

  const recovered = deserializeProfile('{broken-json');
  assert.equal(recovered.version, 1);
  assert.ok(recovered.coins > 0);
});

test('daily reward prevents double claim on same day', () => {
  const prof = createDefaultProfile();
  const r1 = claimDailyReward(prof, '2026-12-16');
  const r2 = claimDailyReward(prof, '2026-12-16');
  assert.equal(r1.claimed, true);
  assert.equal(r2.claimed, false);
  assert.equal(prof.dailyStreakDay, 1);
});

test('shop deducts coins, unlocks item, and refuses insufficient balance', () => {
  const prof = createDefaultProfile();
  prof.coins = 100;
  const failGold = purchaseOrEquipItem(prof, 'ball_gold');
  assert.equal(failGold.status, 'insufficient');
  const buyBricks = purchaseOrEquipItem(prof, 'goal_bricks');
  assert.equal(buyBricks.status, 'bought');
  assert.equal(prof.coins, 10);
  assert.equal(prof.equippedGoal, 'bricks');
});

test('tournament bracket progresses to champion & unlocks maps', () => {
  const prof = createDefaultProfile();
  prof.tournament = createTournament('dz_houma', 3);
  for (let round = 0; round < 3; round++) {
    assert.ok(getCurrentPlayerTournamentMatch(prof.tournament));
    recordTournamentMatchResult(prof, [3, 1]);
  }
  assert.equal(prof.tournament.champion, true);
  assert.ok(prof.unlockedMaps.includes('toits_rouges'));
});

test('career attribute upgrade consumes upgrade points', () => {
  const prof = createDefaultProfile();
  const before = prof.career.attributes.sho;
  const ok = upgradeCareerAttribute(prof, 'sho');
  assert.equal(ok, true);
  assert.equal(prof.career.attributes.sho, before + 2);
});

// 4. Input mapping & Localization completeness
test('joystick deadzone and monotonic curve behave correctly', () => {
  assert.deepEqual(applyStickCurve(0.05, 0.05, JOYSTICK_DEADZONE), [0, 0, 0]);
  const [, , mid] = applyStickCurve(0.5, 0, JOYSTICK_DEADZONE);
  const [, , full] = applyStickCurve(1.0, 0, JOYSTICK_DEADZONE);
  assert.ok(mid > 0 && mid < full && full <= 1.0001);
});

test('EN / FR / AR locales share identical keys and AR is RTL', () => {
  const enKeys = Object.keys(LOCALES.en).sort();
  const frKeys = Object.keys(LOCALES.fr).sort();
  const arKeys = Object.keys(LOCALES.ar).sort();
  assert.deepEqual(frKeys, enKeys, 'FR locale missing or extra keys');
  assert.deepEqual(arKeys, enKeys, 'AR locale missing or extra keys');
  assert.equal(isRtl('ar'), true);
  assert.equal(isRtl('en'), false);
  assert.equal(isRtl('fr'), false);
});

// 5. Performance smoke test
test('10,000 fixed 5v5 sim ticks finish under 2500ms on CPU', () => {
  const sim = new MatchSim({
    mode: 'quick', mapId: 'cite', teamSize: 5, goalLimit: 0, durationSecs: 0,
    difficulty: 'hard', ballVariant: 'leather', goalStyle: 'stones',
    rules: { oneTouchOnly: false, rushKeeper: false, noKeeper: false, nextGoalWins: false, winnerStays: false, disputedFouls: false, trafficEvents: false, chalkLines: true, whistleAudio: false },
    seed: 2026,
  });
  const inp = idleInput();
  const start = performance.now();
  for (let i = 0; i < 10000; i++) {
    sim.step(TICK_DT, inp);
  }
  const elapsed = performance.now() - start;
  console.log(`        (10,000 ticks = ${elapsed.toFixed(1)} ms | ${(elapsed / 10000).toFixed(4)} ms/tick)`);
  assert.ok(elapsed < 2500, `Simulation too slow: ${elapsed} ms`);
});

console.log(`\nALL ${passed} TESTS PASSED!\n`);
