export interface SimState {
  playerX: number;
  playerZ: number;
  velocityX: number;
  velocityZ: number;
  ballX: number;
  ballZ: number;
  ballVx: number;
  ballVz: number;
}

export interface InputFrame {
  x: number;
  y: number;
  sprint: boolean;
}

export const FIXED_STEP = 1 / 60;
export const MAX_FRAME_DELTA = 0.1;
export const STREET_LIMIT_X = 4.65;
export const STREET_LIMIT_Z = 12.8;

export function clamp(value: number, min: number, max: number): number {
  return Math.min(max, Math.max(min, value));
}

export function createInitialState(): SimState {
  return { playerX: -1, playerZ: 3.4, velocityX: 0, velocityZ: 0, ballX: -0.35, ballZ: 2.7, ballVx: 0, ballVz: 0 };
}

export function stepSimulation(state: SimState, input: InputFrame, dt = FIXED_STEP): SimState {
  const step = clamp(dt, 0, FIXED_STEP);
  const length = Math.hypot(input.x, input.y);
  const scale = length > 1 ? 1 / length : 1;
  const targetX = input.x * scale * (input.sprint ? 5.5 : 3.35);
  const targetZ = input.y * scale * (input.sprint ? 5.5 : 3.35);
  const blend = Math.min(1, step * (length > 0.08 ? 11 : 16));
  state.velocityX += (targetX - state.velocityX) * blend;
  state.velocityZ += (targetZ - state.velocityZ) * blend;
  state.playerX = clamp(state.playerX + state.velocityX * step, -STREET_LIMIT_X, STREET_LIMIT_X);
  state.playerZ = clamp(state.playerZ + state.velocityZ * step, -STREET_LIMIT_Z, STREET_LIMIT_Z);

  const dx = state.ballX - state.playerX;
  const dz = state.ballZ - state.playerZ;
  if (Math.hypot(dx, dz) < 0.88 && Math.hypot(state.ballVx, state.ballVz) < 3.8) {
    const forwardX = length > 0.08 ? input.x / Math.max(1, length) : 0;
    const forwardZ = length > 0.08 ? input.y / Math.max(1, length) : -1;
    state.ballX += (state.playerX + forwardX * 0.64 - state.ballX) * Math.min(1, step * 12);
    state.ballZ += (state.playerZ + forwardZ * 0.64 - state.ballZ) * Math.min(1, step * 12);
  } else {
    state.ballX += state.ballVx * step;
    state.ballZ += state.ballVz * step;
    const friction = Math.exp(-step * 1.45);
    state.ballVx *= friction;
    state.ballVz *= friction;
    if (Math.abs(state.ballX) > 4.8) {
      state.ballX = clamp(state.ballX, -4.8, 4.8);
      state.ballVx *= -0.58;
    }
    if (Math.abs(state.ballZ) > 13.1) {
      state.ballZ = clamp(state.ballZ, -13.1, 13.1);
      state.ballVz *= -0.62;
    }
  }
  return state;
}

export function kickBall(state: SimState, kind: "shot" | "pass", charge = 0.45): void {
  const power = clamp(charge, 0.15, 1);
  if (kind === "shot") {
    const aimX = clamp(state.playerX * -0.12, -0.35, 0.35);
    state.ballVx = aimX * (5 + power * 4);
    state.ballVz = -(8 + power * 9);
  } else {
    state.ballVx = clamp((state.playerX < 0 ? 1.15 : -1.15), -1.5, 1.5);
    state.ballVz = -3.8 - power * 2.4;
  }
}

export class FixedStepper {
  private accumulator = 0;
  private readonly tick = FIXED_STEP;
  public droppedSteps = 0;

  advance(deltaSeconds: number, update: (dt: number) => void): number {
    this.accumulator += clamp(deltaSeconds, 0, MAX_FRAME_DELTA);
    let updates = 0;
    while (this.accumulator >= this.tick && updates < 5) {
      update(this.tick);
      this.accumulator -= this.tick;
      updates += 1;
    }
    if (this.accumulator >= this.tick - 1e-9) {
      this.accumulator = 0;
      this.droppedSteps += 1;
    }
    return this.accumulator / this.tick;
  }
}
