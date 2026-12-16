import type {
  BallSimState,
  BallVariant,
  MapDefinition,
  RectCollider,
  SurfaceType,
  TrafficEventState,
} from '../core/types.ts';
import {
  BALL_AIR_DRAG,
  BALL_CCD_MAX_STEP,
  BALL_MAGNUS_K,
  BALL_MAX_SPEED,
  BALL_R,
  BALL_SPIN_DECAY,
  BALL_VARIANTS,
  GRAVITY,
  STONE_POST_H,
  STONE_POST_R,
  SURFACE_PARAMS,
  WALL_RESTITUTION,
} from '../core/constants.ts';
import { clamp, isFiniteNumber, SeededRng } from '../core/math.ts';
import { surfaceAt } from './collisions.ts';

export interface BallStepEvent {
  type: 'bounce' | 'wall' | 'post' | 'car' | 'goal' | 'lost';
  x: number;
  y: number;
  z: number;
  speed: number;
  surface?: SurfaceType;
  kind?: RectCollider['kind'];
  goalSide?: -1 | 1;
}

/**
 * Deterministic sub-stepped Continuous Collision Detection (CCD) ball physics.
 * Ported & extended from iampopovich/OpenPitchbox (src/core/ball.gd, MIT License)
 * with Magnus curl, surface-type friction/bounce, puddles, parked cars, and stone goalposts.
 */
export function stepBallPhysics(
  ball: BallSimState,
  dt: number,
  map: MapDefinition,
  colliders: readonly RectCollider[],
  variant: BallVariant,
  traffic: TrafficEventState | null,
  rng: SeededRng,
  outEvents: BallStepEvent[]
): void {
  outEvents.length = 0;
  if (ball.owner >= 0) {
    ball.inBoxSide = 0;
    return;
  }

  // Defensive NaN guard
  if (!isFiniteNumber(ball.x) || !isFiniteNumber(ball.y) || !isFiniteNumber(ball.z)) {
    ball.x = 0;
    ball.y = BALL_R;
    ball.z = 0;
    ball.vx = 0;
    ball.vy = 0;
    ball.vz = 0;
  }

  let speed = Math.hypot(ball.vx, ball.vy, ball.vz);
  if (speed > BALL_MAX_SPEED) {
    const k = BALL_MAX_SPEED / speed;
    ball.vx *= k;
    ball.vy *= k;
    ball.vz *= k;
    speed = BALL_MAX_SPEED;
  }

  const varSpec = BALL_VARIANTS[variant];
  const steps = Math.max(1, Math.ceil((speed * dt) / BALL_CCD_MAX_STEP));
  const h = dt / steps;

  for (let i = 0; i < steps; i++) {
    subStep(ball, h, map, colliders, varSpec, traffic, rng, outEvents);
    if (ball.inGoal !== 0) break;
  }

  // Visual spin integration
  const hv = Math.hypot(ball.vx, ball.vz);
  ball.rollAngleZ -= (ball.vx * dt) / BALL_R;
  ball.rollAngleX += (ball.vz * dt) / BALL_R;
  ball.scuff = Math.min(1, ball.scuff + hv * dt * 0.0002);

  // Hard safety clamp inside outer street envelope so ball never escapes universe
  const limitX = map.streetHalfX + 2.2;
  const limitZ = map.streetHalfZ + 0.6;
  ball.x = clamp(ball.x, -limitX, limitX);
  ball.z = clamp(ball.z, -limitZ, limitZ);
  ball.y = clamp(ball.y, BALL_R, 14.0);
}

function subStep(
  ball: BallSimState,
  dt: number,
  map: MapDefinition,
  colliders: readonly RectCollider[],
  varSpec: (typeof BALL_VARIANTS)[BallVariant],
  traffic: TrafficEventState | null,
  rng: SeededRng,
  outEvents: BallStepEvent[]
): void {
  // Gravity
  ball.vy -= GRAVITY * dt;

  // Magnus spin force: F_m = k * (omega x v)
  const mk = BALL_MAGNUS_K * varSpec.magnusMul;
  const ax = mk * (ball.spinY * ball.vz - ball.spinZ * ball.vy);
  const ay = mk * (ball.spinZ * ball.vx - ball.spinX * ball.vz);
  const az = mk * (ball.spinX * ball.vy - ball.spinY * ball.vx);
  ball.vx += ax * dt;
  ball.vy += ay * dt;
  ball.vz += az * dt;

  // Air drag & spin decay
  const drag = Math.max(0, 1 - BALL_AIR_DRAG * varSpec.dragMul * dt);
  ball.vx *= drag;
  ball.vy *= drag;
  ball.vz *= drag;
  const sDecay = Math.max(0, 1 - BALL_SPIN_DECAY * dt);
  ball.spinX *= sDecay;
  ball.spinY *= sDecay;
  ball.spinZ *= sDecay;

  // Advance position
  ball.x += ball.vx * dt;
  ball.y += ball.vy * dt;
  ball.z += ball.vz * dt;

  // Surface lookup
  const surf = surfaceAt(map, ball.x, ball.z);
  ball.surface = surf;
  const sp = SURFACE_PARAMS[surf];

  // Ground bounce & roll
  if (ball.y < BALL_R) {
    ball.y = BALL_R;
    if (ball.vy < -1.1) {
      const impact = -ball.vy;
      ball.vy = impact * clamp(sp.restitution * varSpec.restMul, 0.2, 0.86);
      ball.vx *= sp.grip;
      ball.vz *= sp.grip;
      // Cobblestone/dirt micro-bounce deflection
      if (sp.jitter > 0) {
        ball.vx += (rng.next() - 0.5) * sp.jitter * impact;
        ball.vz += (rng.next() - 0.5) * sp.jitter * impact;
      }
      // Transfer ground spin slightly on bounce
      ball.spinY *= 0.72;
      outEvents.push({ type: 'bounce', x: ball.x, y: BALL_R, z: ball.z, speed: impact, surface: surf });
    } else {
      ball.vy = 0;
    }
  }

  // Rolling friction on ground
  if (ball.y <= BALL_R + 0.004 && Math.abs(ball.vy) < 0.05) {
    const hv = Math.hypot(ball.vx, ball.vz);
    if (hv > 0.01) {
      const decel = sp.rollDecel * varSpec.rollMul * dt;
      const nhv = Math.max(0, hv - decel);
      const scale = nhv / hv;
      ball.vx *= scale;
      ball.vz *= scale;
    } else {
      ball.vx = 0;
      ball.vz = 0;
    }
    ball.spinY *= Math.max(0, 1 - 1.8 * dt);
  }

  // Side street walls (-streetHalfZ building block wall & +streetHalfZ shop arcade wall)
  const wallLimitZ = map.streetHalfZ - BALL_R;
  if (ball.z < -wallLimitZ) {
    ball.z = -wallLimitZ;
    if (ball.vz < -0.25) {
      const spd = Math.abs(ball.vz);
      ball.vz = -ball.vz * WALL_RESTITUTION;
      ball.vx *= 0.94;
      ball.lastTouchWall = true;
      outEvents.push({ type: 'wall', x: ball.x, y: ball.y, z: ball.z, speed: spd, kind: 'wall' });
    } else {
      ball.vz = Math.max(0, ball.vz);
    }
  } else if (ball.z > wallLimitZ) {
    ball.z = wallLimitZ;
    if (ball.vz > 0.25) {
      const spd = Math.abs(ball.vz);
      ball.vz = -ball.vz * WALL_RESTITUTION;
      ball.vx *= 0.94;
      ball.lastTouchWall = true;
      outEvents.push({ type: 'wall', x: ball.x, y: ball.y, z: ball.z, speed: spd, kind: 'wall' });
    } else {
      ball.vz = Math.min(0, ball.vz);
    }
  }

  // Parked cars & street prop AABBs (wall-pass bounces!)
  for (let i = 0; i < colliders.length; i++) {
    resolveBallRectCollider(ball, colliders[i], outEvents);
  }

  // Moving traffic car collider
  if (traffic && traffic.active) {
    const halfL = traffic.spec.length * 0.5;
    const halfW = traffic.spec.width * 0.5;
    const dynCol: RectCollider = {
      id: 'traffic_car',
      minX: traffic.x - halfL,
      maxX: traffic.x + halfL,
      minZ: traffic.z - halfW,
      maxZ: traffic.z + halfW,
      height: traffic.spec.height,
      restitution: 0.72,
      kind: 'moving_car',
    };
    resolveBallRectCollider(ball, dynCol, outEvents);
  }

  // Stone goalposts (4 corner markers at x = ±pitchHalfX, z = ±goalHalfW)
  const postXs = [-map.pitchHalfX, map.pitchHalfX];
  const postZs = [-map.goalHalfW, map.goalHalfW];
  for (let ix = 0; ix < 2; ix++) {
    for (let iz = 0; iz < 2; iz++) {
      const px = postXs[ix];
      const pz = postZs[iz];
      if (ball.y <= STONE_POST_H + BALL_R * 0.6) {
        const dx = ball.x - px;
        const dz = ball.z - pz;
        const d = Math.hypot(dx, dz);
        const minD = STONE_POST_R + BALL_R;
        if (d < minD && d > 1e-5) {
          const nx = dx / d;
          const nz = dz / d;
          ball.x = px + nx * minD;
          ball.z = pz + nz * minD;
          const vn = ball.vx * nx + ball.vz * nz;
          if (vn < 0) {
            ball.vx -= nx * vn * 1.72;
            ball.vz -= nz * vn * 1.72;
            outEvents.push({ type: 'post', x: px, y: ball.y, z: pz, speed: Math.abs(vn) });
          }
        }
      }
    }
  }

  // Street goal detection using OpenPitchbox's anti-cheat in_box mouth entry check:
  // Ball only counts as a goal if it crossed the goal line INSIDE the two stones and under imaginary crossbar height.
  const absX = Math.abs(ball.x);
  const side: -1 | 1 = ball.x >= 0 ? 1 : -1;
  const insideMouthZ = Math.abs(ball.z) < map.goalHalfW - STONE_POST_R * 0.2;
  const underCrossbarY = ball.y < map.goalHeight;

  if (absX < map.pitchHalfX - BALL_R * 0.5) {
    ball.inBoxSide = 0;
  } else if (ball.inBoxSide === 0 && absX >= map.pitchHalfX - BALL_R * 0.5 && absX <= map.pitchHalfX + 0.55) {
    if (insideMouthZ && underCrossbarY) {
      ball.inBoxSide = side;
    }
  }

  if (ball.inBoxSide !== 0 && ball.inBoxSide === side && absX > map.pitchHalfX + BALL_R * 0.9) {
    ball.inGoal = side;
    outEvents.push({ type: 'goal', x: ball.x, y: ball.y, z: ball.z, speed: Math.hypot(ball.vx, ball.vz), goalSide: side });
    return;
  }

  // Far end backstop walls at ±streetHalfX (soft rebound or "ball lost" fetch if blasted high over the corner!)
  const endWallX = map.streetHalfX - BALL_R;
  if (absX > endWallX) {
    if (ball.y > 2.8 && absX > endWallX + 0.6) {
      outEvents.push({ type: 'lost', x: ball.x, y: ball.y, z: ball.z, speed: Math.hypot(ball.vx, ball.vz) });
      ball.vx *= -0.35;
      ball.x = side * endWallX;
    } else {
      ball.x = side * endWallX;
      const spd = Math.abs(ball.vx);
      if (side * ball.vx > 0) {
        ball.vx = -ball.vx * 0.62;
        ball.vz *= 0.9;
        ball.lastTouchWall = true;
        if (spd > 1.0) {
          outEvents.push({ type: 'wall', x: ball.x, y: ball.y, z: ball.z, speed: spd, kind: 'wall' });
        }
      }
    }
  }
}

function resolveBallRectCollider(
  ball: BallSimState,
  col: RectCollider,
  outEvents: BallStepEvent[]
): void {
  if (ball.y - BALL_R > col.height) return;

  const cx = clamp(ball.x, col.minX, col.maxX);
  const cz = clamp(ball.z, col.minZ, col.maxZ);
  const dx = ball.x - cx;
  const dz = ball.z - cz;
  const distSq = dx * dx + dz * dz;
  if (distSq >= BALL_R * BALL_R) return;

  // Handle ball resting/landing on top of hood/roof
  if (ball.y > col.height - 0.14 && ball.vy <= 0 && ball.x >= col.minX && ball.x <= col.maxX && ball.z >= col.minZ && ball.z <= col.maxZ) {
    ball.y = col.height + BALL_R;
    const spd = Math.abs(ball.vy);
    ball.vy = spd * 0.55;
    if (spd > 1.0) {
      outEvents.push({ type: 'car', x: ball.x, y: ball.y, z: ball.z, speed: spd, kind: col.kind });
    }
    return;
  }

  let nx = 0;
  let nz = 0;
  let pen = 0;
  if (distSq > 1e-8) {
    const d = Math.sqrt(distSq);
    nx = dx / d;
    nz = dz / d;
    pen = BALL_R - d;
  } else {
    // Inside box: push out via nearest face
    const left = Math.abs(ball.x - col.minX);
    const right = Math.abs(col.maxX - ball.x);
    const front = Math.abs(ball.z - col.minZ);
    const back = Math.abs(col.maxZ - ball.z);
    const m = Math.min(left, right, front, back);
    if (m === left) { nx = -1; pen = left + BALL_R; }
    else if (m === right) { nx = 1; pen = right + BALL_R; }
    else if (m === front) { nz = -1; pen = front + BALL_R; }
    else { nz = 1; pen = back + BALL_R; }
  }

  ball.x += nx * pen;
  ball.z += nz * pen;
  const vn = ball.vx * nx + ball.vz * nz;
  if (vn < 0) {
    ball.vx -= nx * vn * (1 + col.restitution);
    ball.vz -= nz * vn * (1 + col.restitution);
    ball.vx *= 0.94;
    ball.vz *= 0.94;
    ball.lastTouchWall = true;
    const evType = col.kind === 'car' || col.kind === 'moving_car' ? 'car' : 'wall';
    outEvents.push({ type: evType, x: ball.x, y: ball.y, z: ball.z, speed: Math.abs(vn), kind: col.kind });
  }
}
