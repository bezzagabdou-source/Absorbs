import * as THREE from 'three';
import { angleDelta, clamp, lerp } from './utils.js';

/**
 * Render-only fixed-step interpolation. The authoritative Match objects are
 * never written here; pooled snapshots avoid per-frame transform allocations.
 */
export class RenderInterpolator {
  constructor(match) {
    this.ids = [];
    this.previous = new Float32Array(0);
    this.previousBall = new Float32Array(3);
    this.ballPosition = new THREE.Vector3();
    this.players = [];
    this.valid = false;
    this.sync(match);
  }

  _ensure(match) {
    const count = match.players.length;
    let same = count === this.ids.length;
    for (let index = 0; same && index < count; index += 1) same = match.players[index].id === this.ids[index];
    if (same) return;
    this.ids = match.players.map((player) => player.id);
    this.previous = new Float32Array(count * 4);
    this.players = this.ids.map(() => ({ position: new THREE.Vector3(), facing: 0 }));
    this.valid = false;
  }

  _copyLiveToPrevious(match) {
    for (let index = 0; index < match.players.length; index += 1) {
      const player = match.players[index];
      const offset = index * 4;
      this.previous[offset] = player.position.x;
      this.previous[offset + 1] = player.position.y;
      this.previous[offset + 2] = player.position.z;
      this.previous[offset + 3] = player.facing;
    }
    this.previousBall[0] = match.ball.position.x;
    this.previousBall[1] = match.ball.position.y;
    this.previousBall[2] = match.ball.position.z;
    this.valid = true;
  }

  /** Call immediately before each authoritative fixedUpdate, never per render. */
  beforeStep(match) {
    this._ensure(match);
    this._copyLiveToPrevious(match);
  }

  /** Resynchronize after kickoff/restart/formation changes and other teleports. */
  sync(match) {
    this._ensure(match);
    this._copyLiveToPrevious(match);
  }

  sample(match, alpha = 1) {
    this._ensure(match);
    if (!this.valid) this._copyLiveToPrevious(match);
    const t = clamp(Number.isFinite(alpha) ? alpha : 1, 0, 1);
    for (let index = 0; index < match.players.length; index += 1) {
      const player = match.players[index];
      const offset = index * 4;
      const output = this.players[index];
      output.position.set(
        lerp(this.previous[offset], player.position.x, t),
        lerp(this.previous[offset + 1], player.position.y, t),
        lerp(this.previous[offset + 2], player.position.z, t),
      );
      output.facing = this.previous[offset + 3] + angleDelta(this.previous[offset + 3], player.facing) * t;
    }
    this.ballPosition.set(
      lerp(this.previousBall[0], match.ball.position.x, t),
      lerp(this.previousBall[1], match.ball.position.y, t),
      lerp(this.previousBall[2], match.ball.position.z, t),
    );
    return { alpha: t, ballPosition: this.ballPosition, players: this.players };
  }
}
