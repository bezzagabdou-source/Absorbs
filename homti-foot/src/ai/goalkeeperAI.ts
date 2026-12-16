import type { BallSimState, DifficultyLevel, MapDefinition, PlayerSimState } from '../core/types.ts';
import { clamp, dist2, SeededRng } from '../core/math.ts';
import { gkReactDelay, gkReadErrorMax } from '../core/ratings.ts';
import { playerMaxSpeed, steerPlayer } from '../physics/playerPhysics.ts';

const DIFF_GK_MUL: Record<DifficultyLevel, number> = {
  easy: 0.72,
  medium: 0.92,
  hard: 1.08,
  legend: 1.24,
};

interface GkMemory {
  lastShotId: number;
  readErr: number;
  reactTimer: number;
}

const gkMemories = new Map<number, GkMemory>();

export function resetGkMemories(): void {
  gkMemories.clear();
}

/**
 * Goalkeeper positioning, shot prediction, reaction delay, and diving saves.
 * Adapted from iampopovich/OpenPitchbox keeper logic: keeper commits with a
 * skill-dependent lateral error so great curled shots realistically beat him.
 */
export function updateGoalkeeperAI(
  gk: PlayerSimState,
  ball: BallSimState,
  map: MapDefinition,
  difficulty: DifficultyLevel,
  rushKeeper: boolean,
  dt: number,
  rng: SeededRng
): { attemptDive: boolean; diveSide: -1 | 0 | 1; diveHigh: boolean } {
  const goalDir = gk.team === 0 ? 1 : -1; // team 0 defends -X, team 1 defends +X
  const goalLineX = -goalDir * (map.pitchHalfX - 0.55);
  const diffMul = DIFF_GK_MUL[difficulty];

  let mem = gkMemories.get(gk.index);
  if (!mem) {
    mem = { lastShotId: -1, readErr: 0, reactTimer: 0 };
    gkMemories.set(gk.index, mem);
  }

  // Track ball line along Z clamped inside stone goalposts
  let targetZ = clamp(ball.z * 0.72, -map.goalHalfW + 0.3, map.goalHalfW - 0.3);
  let targetX = goalLineX + goalDir * 0.55;

  // Rush keeper (Goal Volant): step forward when team attacks or loose ball near box
  const distBallToGoal = Math.abs(ball.x - goalLineX);
  if (rushKeeper && ball.owner !== gk.index) {
    if (ball.lastTouchTeam === gk.team && Math.abs(ball.x) < map.pitchHalfX * 0.6) {
      targetX = goalLineX + goalDir * 4.5;
    } else if (distBallToGoal < 5.0 && ball.owner === -1) {
      targetX = ball.x;
      targetZ = ball.z;
    }
  }

  // Check incoming shot heading toward our goal
  const movingTowardUs = goalDir === 1 ? ball.vx < -4.2 : ball.vx > 4.2;
  if (ball.owner === -1 && movingTowardUs && distBallToGoal < 15.0) {
    if (mem.lastShotId !== ball.shotId) {
      mem.lastShotId = ball.shotId;
      const errMax = gkReadErrorMax(gk.data.ratings) / diffMul;
      mem.readErr = rng.range(-errMax, errMax);
      mem.reactTimer = gkReactDelay(gk.data.ratings) / diffMul;
    }
    mem.reactTimer -= dt;
    if (mem.reactTimer <= 0) {
      const tToLine = Math.abs((goalLineX - ball.x) / (ball.vx || -0.01));
      if (tToLine > 0 && tToLine < 1.3) {
        const predZ = ball.z + ball.vz * tToLine + mem.readErr;
        targetZ = clamp(predZ, -map.goalHalfW - 0.2, map.goalHalfW + 0.2);

        // Trigger dive when ball is close & laterally offset
        const lateral = predZ - gk.z;
        if (tToLine < 0.42 && Math.abs(lateral) > 0.62 && gk.state === 'run') {
          const diveSide: -1 | 0 | 1 = lateral >= 0 ? 1 : -1;
          const diveHigh = ball.y > 0.85;
          return { attemptDive: true, diveSide, diveHigh };
        }
      }
    }
  } else if (ball.owner === -1 && distBallToGoal < 3.6 && Math.abs(ball.z) < map.goalHalfW + 1.4 && dist2(gk.x, gk.z, ball.x, ball.z) < 4.5) {
    // Smother loose balls right in front of the stones
    targetX = ball.x;
    targetZ = ball.z;
  }

  const dx = targetX - gk.x;
  const dz = targetZ - gk.z;
  const dist = Math.hypot(dx, dz);
  const maxSpd = playerMaxSpeed(gk, false, dist > 2.5) * (0.85 * diffMul);
  if (dist > 0.16) {
    const k = Math.min(dist * 3.8, maxSpd) / dist;
    steerPlayer(gk, dx * k, dz * k, dt, false, dist > 2.5);
  } else {
    steerPlayer(gk, 0, 0, dt, false, false);
    // Face outward toward ball
    const bx = ball.x - gk.x;
    const bz = ball.z - gk.z;
    const bl = Math.hypot(bx, bz);
    if (bl > 0.1) {
      gk.facingX = bx / bl;
      gk.facingZ = bz / bl;
    }
  }

  return { attemptDive: false, diveSide: 0, diveHigh: false };
}
