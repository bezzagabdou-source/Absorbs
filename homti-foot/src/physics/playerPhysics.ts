import type { MapDefinition, PlayerSimState, RectCollider } from '../core/types.ts';
import {
  BASE_ACCEL,
  BASE_DECEL,
  BASE_SPEED,
  CARRY_SPEED_MUL,
  PLAYER_R,
  SHARP_TURN_DOT,
  SPEED_PER_RATING,
  SPRINT_MUL,
} from '../core/constants.ts';
import { clamp, damp, dot2, normalize2 } from '../core/math.ts';
import { dribbleKeepMul, dribbleTurnMul, paceAccelMul } from '../core/ratings.ts';

/**
 * Kinematic player movement controller inspired by Godot's 3D Platformer/Kinematic Character
 * demos (accel/decel curves, sharp turn momentum & lean, slide-along-wall collision).
 */
export function playerMaxSpeed(p: PlayerSimState, hasBall: boolean, sprinting: boolean): number {
  let spd = BASE_SPEED + p.data.ratings.pac * SPEED_PER_RATING;
  if (hasBall) {
    spd *= dribbleKeepMul(p.data.ratings, CARRY_SPEED_MUL);
  }
  if (sprinting && p.stamina > 0.08) {
    spd *= SPRINT_MUL * (0.94 + 0.06 * p.stamina);
  }
  // Slight fatigue slowdown at very low stamina
  if (p.stamina < 0.15) spd *= 0.88;
  return spd;
}

export function steerPlayer(
  p: PlayerSimState,
  desiredVx: number,
  desiredVz: number,
  dt: number,
  hasBall: boolean,
  sprinting: boolean
): void {
  const desiredSpeed = Math.hypot(desiredVx, desiredVz);
  const currSpeed = Math.hypot(p.vx, p.vz);

  let accel = BASE_ACCEL * paceAccelMul(p.data.ratings);
  if (hasBall) accel *= dribbleTurnMul(p.data.ratings) * 0.88;

  if (desiredSpeed < 0.1) {
    // Decelerate smoothly (no instant snap stop)
    const dec = BASE_DECEL * dt;
    if (currSpeed <= dec) {
      p.vx = 0;
      p.vz = 0;
    } else {
      const k = (currSpeed - dec) / currSpeed;
      p.vx *= k;
      p.vz *= k;
    }
    p.lean = damp(p.lean, 0, 10, dt);
    p.stamina = Math.min(1, p.stamina + dt * 0.16);
    return;
  }

  // Sharp turn check (inertia/banking lean)
  let targetLean = 0;
  if (currSpeed > 1.2) {
    const [cvx, cvz] = normalize2(p.vx, p.vz);
    const [dvx, dvz] = normalize2(desiredVx, desiredVz);
    const d = dot2(cvx, cvz, dvx, dvz);
    if (d < SHARP_TURN_DOT) {
      accel *= 1.35; // Foot plant kick-off on pivot
    }
    // Cross product gives bank sign
    const cross = cvx * dvz - cvz * dvx;
    targetLean = clamp(cross * 0.36, -0.32, 0.32);
  }

  const dx = desiredVx - p.vx;
  const dz = desiredVz - p.vz;
  const deltaLen = Math.hypot(dx, dz);
  const maxStep = accel * dt;
  if (deltaLen <= maxStep) {
    p.vx = desiredVx;
    p.vz = desiredVz;
  } else if (deltaLen > 1e-6) {
    p.vx += (dx / deltaLen) * maxStep;
    p.vz += (dz / deltaLen) * maxStep;
  }

  // Smooth facing toward velocity
  const ns = Math.hypot(p.vx, p.vz);
  if (ns > 0.35) {
    const [tx, tz] = normalize2(p.vx, p.vz);
    const turnRate = hasBall ? 10 : 13;
    p.facingX = damp(p.facingX, tx, turnRate, dt);
    p.facingZ = damp(p.facingZ, tz, turnRate, dt);
    const [fx, fz] = normalize2(p.facingX, p.facingZ);
    p.facingX = fx;
    p.facingZ = fz;
  }

  p.lean = damp(p.lean, targetLean, 9, dt);

  if (sprinting && ns > 5.0) {
    p.stamina = Math.max(0, p.stamina - dt * 0.14);
    p.sweat = Math.min(1, p.sweat + dt * 0.02);
  } else {
    p.stamina = Math.min(1, p.stamina + dt * 0.09);
  }
}

export function integratePlayerPosition(
  p: PlayerSimState,
  dt: number,
  map: MapDefinition,
  colliders: readonly RectCollider[]
): void {
  p.x += p.vx * dt;
  p.z += p.vz * dt;

  // Slide-along street walls & bounds
  const minX = -map.streetHalfX + PLAYER_R + 0.15;
  const maxX = map.streetHalfX - PLAYER_R - 0.15;
  const minZ = -map.streetHalfZ + PLAYER_R + 0.15;
  const maxZ = map.streetHalfZ - PLAYER_R - 0.15;

  if (p.x < minX) { p.x = minX; if (p.vx < 0) p.vx = 0; }
  if (p.x > maxX) { p.x = maxX; if (p.vx > 0) p.vx = 0; }
  if (p.z < minZ) { p.z = minZ; if (p.vz < 0) p.vz = 0; }
  if (p.z > maxZ) { p.z = maxZ; if (p.vz > 0) p.vz = 0; }

  // Slide along parked cars / bins / crates
  for (let i = 0; i < colliders.length; i++) {
    const col = colliders[i];
    const cx = clamp(p.x, col.minX, col.maxX);
    const cz = clamp(p.z, col.minZ, col.maxZ);
    const dx = p.x - cx;
    const dz = p.z - cz;
    const dSq = dx * dx + dz * dz;
    if (dSq < PLAYER_R * PLAYER_R) {
      if (dSq > 1e-8) {
        const d = Math.sqrt(dSq);
        const nx = dx / d;
        const nz = dz / d;
        p.x = cx + nx * PLAYER_R;
        p.z = cz + nz * PLAYER_R;
        const vn = p.vx * nx + p.vz * nz;
        if (vn < 0) {
          p.vx -= nx * vn;
          p.vz -= nz * vn;
        }
      } else {
        p.z += p.z < (col.minZ + col.maxZ) * 0.5 ? -PLAYER_R : PLAYER_R;
      }
    }
  }

  // Advance locomotion animation phase
  const spd = Math.hypot(p.vx, p.vz);
  if (p.state === 'run' || p.state === 'hold') {
    p.animPhase += spd * dt * 1.95;
  } else {
    p.animPhase += dt * 4.5;
  }
}

export function separatePlayers(players: PlayerSimState[]): void {
  const minDist = PLAYER_R * 2.02;
  for (let i = 0; i < players.length; i++) {
    const a = players[i];
    for (let j = i + 1; j < players.length; j++) {
      const b = players[j];
      const dx = b.x - a.x;
      const dz = b.z - a.z;
      const dSq = dx * dx + dz * dz;
      if (dSq < minDist * minDist && dSq > 1e-6) {
        const d = Math.sqrt(dSq);
        const overlap = (minDist - d) * 0.5;
        const nx = dx / d;
        const nz = dz / d;
        a.x -= nx * overlap;
        a.z -= nz * overlap;
        b.x += nx * overlap;
        b.z += nz * overlap;
      }
    }
  }
}
