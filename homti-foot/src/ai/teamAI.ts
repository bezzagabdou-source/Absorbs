import type {
  BallSimState,
  DifficultyLevel,
  MapDefinition,
  PlayerSimState,
  TeamSide,
} from '../core/types.ts';
import { clamp, dist2, SeededRng } from '../core/math.ts';
import { playerMaxSpeed, steerPlayer } from '../physics/playerPhysics.ts';

/**
 * Utility-based team shape AI adapted from iampopovich/OpenPitchbox (src/core/team_ai.gd, MIT).
 * Strategic decisions tick at 10 Hz; movement steering smoothly interpolates at 60 Hz.
 * Prevents bunching with spacing repulsion and uses street wall-passes & personalities.
 */

export interface AiActionRequest {
  kind: 'none' | 'pass' | 'shoot' | 'lob' | 'skill' | 'tackle' | 'slide';
  dirX: number;
  dirZ: number;
  power: number;
  curve: number;
}

const DIFF_PARAMS: Record<DifficultyLevel, { pace: number; shootAgg: number; passSmart: number; tackleAgg: number; skillChance: number }> = {
  easy: { pace: 0.72, shootAgg: 0.45, passSmart: 0.45, tackleAgg: 0.25, skillChance: 0.08 },
  medium: { pace: 0.88, shootAgg: 0.65, passSmart: 0.70, tackleAgg: 0.48, skillChance: 0.18 },
  hard: { pace: 1.0, shootAgg: 0.82, passSmart: 0.88, tackleAgg: 0.70, skillChance: 0.30 },
  legend: { pace: 1.12, shootAgg: 0.94, passSmart: 0.96, tackleAgg: 0.84, skillChance: 0.45 },
};

const MIN_TEAMMATE_SPACING = 4.2;

export function assignTeamRoles(
  players: PlayerSimState[],
  ball: BallSimState,
  team: TeamSide,
  noKeeper: boolean
): void {
  const mates = players.filter((p) => p.team === team && (noKeeper || p.slot !== 0));
  if (mates.length === 0) return;

  // Closest outfielder presses the ball
  let presser: PlayerSimState | null = null;
  let bestD = Infinity;
  for (const p of mates) {
    if (p.state === 'fall' || p.state === 'getup') continue;
    const d = dist2(p.x, p.z, ball.x, ball.z);
    if (d < bestD) {
      bestD = d;
      presser = p;
    }
  }

  let cover: PlayerSimState | null = null;
  let bestCoverD = Infinity;
  for (const p of mates) {
    if (p === presser) continue;
    const d = dist2(p.x, p.z, ball.x, ball.z);
    if (d < bestCoverD) {
      bestCoverD = d;
      cover = p;
    }
  }

  for (const p of mates) {
    if (p === presser) p.aiRole = 'presser';
    else if (p === cover && mates.length >= 2) p.aiRole = 'cover';
    else if (p.data.role === 'FWD') p.aiRole = 'striker';
    else p.aiRole = 'support';
  }
}

export function updateOutfieldAI(
  p: PlayerSimState,
  players: PlayerSimState[],
  ball: BallSimState,
  map: MapDefinition,
  difficulty: DifficultyLevel,
  dt: number,
  rng: SeededRng
): AiActionRequest {
  const none: AiActionRequest = { kind: 'none', dirX: p.facingX, dirZ: p.facingZ, power: 0, curve: 0 };
  if (p.state !== 'run' && p.state !== 'hold') return none;

  const diff = DIFF_PARAMS[difficulty];
  const attackDir = p.team === 0 ? 1 : -1;
  const oppGoalX = attackDir * map.pitchHalfX;
  const ownGoalX = -attackDir * map.pitchHalfX;

  // If this AI carries the ball -> decide shoot / pass / wall-pass / dribble / feint
  if (ball.owner === p.index) {
    return updateCarrierAI(p, players, map, diff, attackDir, oppGoalX, dt, rng);
  }

  // 10 Hz tactical target refresh
  p.aiThinkTimer -= dt;
  const teamHasBall = ball.owner >= 0 && players[ball.owner]?.team === p.team;
  const oppHasBall = ball.owner >= 0 && !teamHasBall;

  if (p.aiThinkTimer <= 0) {
    p.aiThinkTimer = 0.08 + rng.range(0, 0.05);

    if (teamHasBall) {
      // Spread out into passing triangles ahead & beside the carrier
      const carrier = players[ball.owner];
      const baseAdvance = clamp(ball.x + attackDir * (p.aiRole === 'striker' ? 6.5 : 2.5), -map.pitchHalfX + 3, map.pitchHalfX - 2.5);
      const laneOffset = ((p.slot % 2 === 0 ? 1 : -1) * (map.pitchHalfZ * 0.56));
      let tx = baseAdvance;
      let tz = laneOffset;
      if (p.aiRole === 'cover') {
        tx = clamp(carrier.x - attackDir * 4.8, -map.pitchHalfX + 3.5, map.pitchHalfX - 3.5);
        tz = clamp(-carrier.z * 0.4, -map.pitchHalfZ + 1.5, map.pitchHalfZ - 1.5);
      }
      // Teammate spacing repulsion so teammates never bunch up
      [tx, tz] = applySpacing(p, players, tx, tz, map);
      p.aiTargetX = tx;
      p.aiTargetZ = tz;
    } else if (p.aiRole === 'presser') {
      // Intercept loose ball or press carrier
      p.aiTargetX = ball.owner === -1 ? ball.x + ball.vx * 0.16 : ball.x;
      p.aiTargetZ = ball.owner === -1 ? ball.z + ball.vz * 0.16 : ball.z;
    } else if (p.aiRole === 'cover') {
      // Goal-side defensive cover
      const t = 0.38;
      let tx = ball.x + (ownGoalX - ball.x) * t;
      let tz = ball.z * 0.65;
      [tx, tz] = applySpacing(p, players, tx, tz, map);
      p.aiTargetX = tx;
      p.aiTargetZ = tz;
    } else {
      // Hold lane / mark space
      let tx = clamp(ball.x * 0.6 + ownGoalX * 0.28 + attackDir * (p.data.role === 'FWD' ? 4.0 : -1.5), -map.pitchHalfX + 2.8, map.pitchHalfX - 2.8);
      let tz = (p.slot % 2 === 0 ? -1 : 1) * map.pitchHalfZ * 0.48;
      [tx, tz] = applySpacing(p, players, tx, tz, map);
      p.aiTargetX = tx;
      p.aiTargetZ = tz;
    }

    // Defensive personality modifier
    if (p.data.personality === 'lazy' && !teamHasBall && p.aiRole !== 'presser') {
      p.aiTargetX = (p.aiTargetX + ownGoalX * 0.2) * 0.8;
    }
  }

  // Move smoothly toward aiTarget
  const dx = p.aiTargetX - p.x;
  const dz = p.aiTargetZ - p.z;
  const d = Math.hypot(dx, dz);
  const sprint = (p.aiRole === 'presser' && d > 3.2) || (teamHasBall && p.aiRole === 'striker' && d > 5.0);
  const maxSpd = playerMaxSpeed(p, false, sprint) * diff.pace;

  if (d > 0.32) {
    const spd = Math.min(d * 2.8, maxSpd);
    steerPlayer(p, (dx / d) * spd, (dz / d) * spd, dt, false, sprint);
  } else {
    steerPlayer(p, 0, 0, dt, false, false);
  }

  // Attempt tackle when pressing opponent carrier close
  if (oppHasBall && p.aiRole === 'presser') {
    const carrier = players[ball.owner];
    const dc = dist2(p.x, p.z, carrier.x, carrier.z);
    if (dc < 1.35 && rng.chance(diff.tackleAgg * 0.04)) {
      const lx = carrier.x - p.x;
      const lz = carrier.z - p.z;
      const ll = Math.hypot(lx, lz) || 1;
      return { kind: dc > 0.95 && rng.chance(0.45) ? 'slide' : 'tackle', dirX: lx / ll, dirZ: lz / ll, power: 1, curve: 0 };
    }
  }

  return none;
}

function updateCarrierAI(
  p: PlayerSimState,
  players: PlayerSimState[],
  map: MapDefinition,
  diff: (typeof DIFF_PARAMS)[DifficultyLevel],
  attackDir: 1 | -1,
  oppGoalX: number,
  dt: number,
  rng: SeededRng
): AiActionRequest {
  const goalDx = oppGoalX - p.x;
  const goalDz = -p.z * 0.85;
  const distGoal = Math.hypot(goalDx, goalDz);

  // Measure nearest opponent pressure
  let nearestOppDist = 99;
  let nearestOpp: PlayerSimState | null = null;
  for (const o of players) {
    if (o.team === p.team) continue;
    const d = dist2(p.x, p.z, o.x, o.z);
    if (d < nearestOppDist) {
      nearestOppDist = d;
      nearestOpp = o;
    }
  }

  p.aiThinkTimer -= dt;
  if (p.aiThinkTimer <= 0) {
    p.aiThinkTimer = 0.12 + rng.range(0, 0.08);

    // 1. Clear shooting chance inside range
    if (distGoal < 12.5 && Math.abs(p.z) < map.goalHalfW + 3.2) {
      const shootBias = distGoal < 7.5 ? 0.55 : 0.25;
      if (rng.chance(shootBias * diff.shootAgg)) {
        const aimZ = rng.range(-map.goalHalfW + 0.35, map.goalHalfW - 0.35);
        const sdx = oppGoalX - p.x;
        const sdz = aimZ - p.z;
        const sl = Math.hypot(sdx, sdz) || 1;
        return {
          kind: 'shoot',
          dirX: sdx / sl,
          dirZ: sdz / sl,
          power: clamp(0.55 + distGoal / 28, 0.55, 0.96),
          curve: rng.range(-0.65, 0.65),
        };
      }
    }

    // 2. Under pressure -> pass to open teammate or pull a skill move!
    if (nearestOppDist < 2.9 && nearestOpp) {
      if ((p.data.personality === 'dribbler' || p.data.personality === 'tricky' || p.data.personality === 'legend') && rng.chance(diff.skillChance)) {
        return {
          kind: 'skill',
          dirX: attackDir,
          dirZ: -Math.sign(nearestOpp.z - p.z || 1),
          power: 1,
          curve: 0,
        };
      }

      // Find best open teammate ahead
      let bestMate: PlayerSimState | null = null;
      let bestScore = -999;
      for (const m of players) {
        if (m.team !== p.team || m.index === p.index || m.slot === 0) continue;
        const d = dist2(p.x, p.z, m.x, m.z);
        if (d < 2.2 || d > 15) continue;
        const progress = (m.x - p.x) * attackDir;
        let oppClear = 99;
        for (const o of players) {
          if (o.team === p.team) continue;
          oppClear = Math.min(oppClear, dist2(m.x, m.z, o.x, o.z));
        }
        const score = progress * 0.9 + oppClear * 1.4 - d * 0.15;
        if (score > bestScore) {
          bestScore = score;
          bestMate = m;
        }
      }
      if (bestMate && rng.chance(diff.passSmart)) {
        const pdx = bestMate.x - p.x;
        const pdz = bestMate.z - p.z;
        const pl = Math.hypot(pdx, pdz) || 1;
        return { kind: 'pass', dirX: pdx / pl, dirZ: pdz / pl, power: clamp(pl / 14, 0.4, 0.95), curve: 0 };
      }

      // Authentic Algerian street move: bounce a wall-pass off the apartment block or van!
      if (Math.abs(p.z) > map.pitchHalfZ - 1.6 && rng.chance(0.28 * diff.passSmart)) {
        const wallSign = Math.sign(p.z);
        return { kind: 'pass', dirX: attackDir * 0.72, dirZ: wallSign * 0.69, power: 0.72, curve: 0 };
      }
    }

    // 3. Otherwise dribble forward weaving slightly around nearest opponent
    let tx = oppGoalX - attackDir * 1.5;
    let tz = p.z * 0.55;
    if (nearestOpp && nearestOppDist < 4.0) {
      tz += (p.z >= nearestOpp.z ? 1 : -1) * 2.2;
    }
    p.aiTargetX = clamp(tx, -map.pitchHalfX + 2, map.pitchHalfX - 2);
    p.aiTargetZ = clamp(tz, -map.pitchHalfZ + 1.1, map.pitchHalfZ - 1.1);
  }

  const dx = p.aiTargetX - p.x;
  const dz = p.aiTargetZ - p.z;
  const d = Math.hypot(dx, dz) || 1;
  const sprint = nearestOppDist > 4.2 && distGoal > 6.0;
  const spd = playerMaxSpeed(p, true, sprint) * diff.pace;
  steerPlayer(p, (dx / d) * spd, (dz / d) * spd, dt, true, sprint);

  return { kind: 'none', dirX: p.facingX, dirZ: p.facingZ, power: 0, curve: 0 };
}

function applySpacing(
  self: PlayerSimState,
  players: PlayerSimState[],
  tx: number,
  tz: number,
  map: MapDefinition
): [number, number] {
  let ox = tx;
  let oz = tz;
  for (const mate of players) {
    if (mate.team !== self.team || mate.index === self.index) continue;
    const dx = ox - mate.x;
    const dz = oz - mate.z;
    const d = Math.hypot(dx, dz);
    if (d < MIN_TEAMMATE_SPACING && d > 1e-4) {
      const push = (MIN_TEAMMATE_SPACING - d) * 0.6;
      ox += (dx / d) * push;
      oz += (dz / d) * push;
    }
  }
  return [
    clamp(ox, -map.pitchHalfX + 2.0, map.pitchHalfX - 2.0),
    clamp(oz, -map.pitchHalfZ + 1.1, map.pitchHalfZ - 1.1),
  ];
}
