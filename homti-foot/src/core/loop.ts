import { MAX_FRAME_DT, TICK_DT } from './constants.ts';

/**
 * Fixed-timestep 60 Hz accumulator loop with interpolated rendering alpha,
 * pause control, and micro hit-stop support (game feel punch on big shots/goals).
 */
export class FixedGameLoop {
  private rafId: number | null = null;
  private lastTime = 0;
  private accumulator = 0;
  private running = false;
  private paused = false;
  private hitStopTimer = 0;
  private fpsSamples: number[] = [];
  private currentFps = 60;
  private lastFrameMs = 16.6;
  private lastSimMs = 0;

  private readonly onFixedTick: (dt: number) => void;
  private readonly onRender: (alpha: number, frameDt: number) => void;

  constructor(
    onFixedTick: (dt: number) => void,
    onRender: (alpha: number, frameDt: number) => void
  ) {
    this.onFixedTick = onFixedTick;
    this.onRender = onRender;
  }

  start(): void {
    if (this.running) return;
    this.running = true;
    this.lastTime = performance.now();
    this.accumulator = 0;
    const step = (now: number) => {
      if (!this.running) return;
      const rawDt = Math.max(0, (now - this.lastTime) / 1000);
      this.lastTime = now;
      const frameMs = rawDt * 1000;
      this.lastFrameMs = frameMs;
      if (frameMs > 0 && frameMs < 250) {
        this.fpsSamples.push(1000 / frameMs);
        if (this.fpsSamples.length > 30) this.fpsSamples.shift();
        let sum = 0;
        for (let i = 0; i < this.fpsSamples.length; i++) sum += this.fpsSamples[i];
        this.currentFps = Math.round(sum / this.fpsSamples.length);
      }

      const clampedDt = Math.min(rawDt, MAX_FRAME_DT);

      if (!this.paused) {
        if (this.hitStopTimer > 0) {
          this.hitStopTimer = Math.max(0, this.hitStopTimer - clampedDt);
        } else {
          this.accumulator += clampedDt;
          const simStart = performance.now();
          let guard = 0;
          while (this.accumulator >= TICK_DT && guard < 6) {
            this.onFixedTick(TICK_DT);
            this.accumulator -= TICK_DT;
            guard++;
          }
          this.lastSimMs = performance.now() - simStart;
        }
      }

      const alpha = this.accumulator / TICK_DT;
      this.onRender(alpha, clampedDt);
      this.rafId = requestAnimationFrame(step);
    };
    this.rafId = requestAnimationFrame(step);
  }

  stop(): void {
    this.running = false;
    if (this.rafId !== null) {
      cancelAnimationFrame(this.rafId);
      this.rafId = null;
    }
  }

  setPaused(p: boolean): void {
    this.paused = p;
    this.accumulator = 0;
  }

  isPaused(): boolean {
    return this.paused;
  }

  triggerHitStop(secs: number): void {
    this.hitStopTimer = Math.max(this.hitStopTimer, secs);
  }

  getFps(): number {
    return this.currentFps;
  }

  getFrameMs(): number {
    return this.lastFrameMs;
  }

  getSimMs(): number {
    return this.lastSimMs;
  }
}
