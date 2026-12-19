import { angleDelta, clamp } from './utils.js';

const STEP = 1 / 30;

/**
 * Broadcast-style instant replay. It records compact 30 Hz frames while the
 * match is live and later plays a slice back in slow motion by writing the
 * recorded pose into the (paused) match objects; the live state is saved and
 * restored exactly, so a replay can never change the result of the match.
 */
export class ReplaySystem {
  constructor({ seconds = 10 } = {}) {
    this.maxFrames = Math.round(seconds / STEP);
    this.active = false;
    this.clear();
  }

  clear() { this.frames = []; this.acc = 0; }

  capture(match, dt) {
    this.acc += dt;
    if (this.acc < STEP) return;
    this.acc %= STEP;
    this.push(match);
  }

  push(match) {
    const frame = {
      ball: [match.ball.position.x, match.ball.position.y, match.ball.position.z],
      ballVelocity: [match.ball.velocity.x, match.ball.velocity.y, match.ball.velocity.z],
      players: match.players.map((p) => ({
        x: p.position.x, y: p.position.y, z: p.position.z, f: p.facing,
        vx: p.velocity.x, vz: p.velocity.z,
        action: p.action ? { ...p.action } : null,
      })),
    };
    this.frames.push(frame);
    if (this.frames.length > this.maxFrames) this.frames.shift();
  }

  /** Returns false when there is too little footage to be worth showing. */
  start(kind, match, { seconds = 5, speed = 0.6, focus = null, goalSign = 1 } = {}) {
    if (this.active || this.frames.length < 12) return false;
    const count = Math.min(this.frames.length, Math.max(8, Math.round(seconds / STEP)));
    this.slice = this.frames.slice(this.frames.length - count);
    this.saved = {
      ball: { p: match.ball.position.clone(), v: match.ball.velocity.clone() },
      players: match.players.map((p) => ({ p: p.position.clone(), v: p.velocity.clone(), f: p.facing, a: p.action })),
    };
    this.kind = kind;
    this.focus = focus;
    this.goalSign = goalSign;
    this.speed = speed;
    this.time = 0;
    this.length = (this.slice.length - 1) * STEP;
    this.hold = 0.5; // seconds (wall) on the last frame
    this.progress = 0;
    this.skip = false;
    this.active = true;
    this.apply(match, 0);
    return true;
  }

  update(wallDt, match) {
    if (!this.active) return { done: true };
    this.time += wallDt * this.speed;
    const t = Math.min(this.time, this.length);
    this.apply(match, t);
    this.progress = this.length > 0 ? clamp(this.time / this.length, 0, 1) : 1;
    const done = this.skip || this.time >= this.length + this.hold * this.speed;
    return { done, progress: this.progress };
  }

  apply(match, t) {
    const a = this.slice[Math.min(this.slice.length - 1, Math.floor(t / STEP))];
    const b = this.slice[Math.min(this.slice.length - 1, Math.floor(t / STEP) + 1)];
    const k = clamp((t % STEP) / STEP, 0, 1);
    const mix = (x, y) => x + (y - x) * k;
    match.ball.position.set(mix(a.ball[0], b.ball[0]), mix(a.ball[1], b.ball[1]), mix(a.ball[2], b.ball[2]));
    match.ball.velocity.set(a.ballVelocity[0], a.ballVelocity[1], a.ballVelocity[2]);
    for (let index = 0; index < match.players.length; index += 1) {
      const p = match.players[index];
      const pa = a.players[index];
      const pb = b.players[index];
      if (!pa || !pb) continue;
      p.position.set(mix(pa.x, pb.x), mix(pa.y, pb.y), mix(pa.z, pb.z));
      p.facing = pa.f + angleDelta(pa.f, pb.f) * k;
      p.velocity.set(pa.vx, 0, pa.vz);
      p.action = pa.action ? { ...pa.action, time: pa.action.time + k * STEP } : null;
    }
  }

  end(match) {
    if (!this.active) return;
    const s = this.saved;
    match.ball.position.copy(s.ball.p);
    match.ball.velocity.copy(s.ball.v);
    match.players.forEach((p, index) => {
      const saved = s.players[index];
      if (!saved) return;
      p.position.copy(saved.p); p.velocity.copy(saved.v); p.facing = saved.f; p.action = saved.a;
    });
    this.active = false;
    this.saved = null;
    this.slice = null;
    this.clear();
  }
}
