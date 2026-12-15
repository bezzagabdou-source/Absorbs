import { FIXED_DT, MAX_FRAME_DT } from './Constants.js';

/**
 * Fixed-timestep 60 Hz simulation loop with accumulator and render interpolation alpha.
 * Clamps frame delta so tab-switching never causes physics explosions.
 */
export class GameLoop {
  constructor(onSimStep, onRender) {
    this.onSimStep = onSimStep;
    this.onRender = onRender;
    this.running = false;
    this.rafId = 0;
    this.lastTime = 0;
    this.accumulator = 0;
    this.simTime = 0;
    this.tickCount = 0;

    // Smoothed telemetry
    this.fps = 60;
    this.frameMs = 16.6;
    this._frames = 0;
    this._fpsTimer = 0;
    this._loop = this._loop.bind(this);
  }

  start() {
    if (this.running) return;
    this.running = true;
    this.lastTime = performance.now();
    this.accumulator = 0;
    this.rafId = requestAnimationFrame(this._loop);
  }

  stop() {
    this.running = false;
    if (this.rafId) {
      cancelAnimationFrame(this.rafId);
      this.rafId = 0;
    }
  }

  _loop(now) {
    if (!this.running) return;
    this.rafId = requestAnimationFrame(this._loop);

    const rawDt = Math.max(0, (now - this.lastTime) / 1000);
    this.lastTime = now;
    const clampedDt = Math.min(rawDt, MAX_FRAME_DT);

    this.accumulator += clampedDt;
    let steps = 0;
    const maxSteps = 5;
    while (this.accumulator >= FIXED_DT && steps < maxSteps) {
      this.onSimStep(FIXED_DT, this.simTime);
      this.simTime += FIXED_DT;
      this.accumulator -= FIXED_DT;
      this.tickCount++;
      steps++;
    }
    if (steps === maxSteps) this.accumulator = 0;

    const alpha = this.accumulator / FIXED_DT;
    this.onRender(alpha, clampedDt, this.simTime);

    this._frames++;
    this._fpsTimer += rawDt;
    if (this._fpsTimer >= 0.4) {
      this.fps = Math.round(this._frames / this._fpsTimer);
      this.frameMs = (this._fpsTimer / Math.max(1, this._frames)) * 1000;
      this._frames = 0;
      this._fpsTimer = 0;
    }
  }
}
