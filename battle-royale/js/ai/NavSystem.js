import { terrainMath } from '../world/TerrainMath.js';
import { WATER_LEVEL } from '../core/Constants.js';

/**
 * Main-thread bridge to navWorker.js (async A* with path smoothing over the 4km map)
 * plus immediate local obstacle avoidance and tactical cover-point lookup.
 */
export class NavSystem {
  constructor(coverPoints = [], sniperSpots = []) {
    this.worker = null;
    this.ready = false;
    this.pending = new Map();
    this.nextId = 1;
    this.coverPoints = coverPoints;
    this.sniperSpots = sniperSpots;
    this._initWorker();
  }

  _initWorker() {
    try {
      this.worker = new Worker('./workers/navWorker.js', { type: 'module' });
      this.worker.onmessage = (e) => {
        const msg = e.data;
        if (msg.type === 'ready') {
          this.ready = true;
        } else if (msg.type === 'path') {
          const cb = this.pending.get(msg.id);
          this.pending.delete(msg.id);
          if (cb) cb(msg.waypoints || []);
        }
      };
      this.worker.onerror = () => {
        this.worker = null;
      };
      this.worker.postMessage({ type: 'init' });
    } catch {
      this.worker = null;
    }
  }

  requestPath(sx, sz, tx, tz, cb) {
    if (this.worker && this.ready && this.pending.size < 24) {
      const id = this.nextId++;
      this.pending.set(id, cb);
      this.worker.postMessage({ type: 'path', id, sx, sz, tx, tz });
      return;
    }
    // Lightweight steering fallback when worker is busy/unavailable
    cb([{ x: tx, z: tz }]);
  }

  /**
   * Finds nearest registered tactical cover point away from threatPos.
   */
  findCover(x, z, threatX, threatZ, maxRange = 42) {
    let best = null;
    let bestScore = -Infinity;
    for (let i = 0; i < this.coverPoints.length; i++) {
      const c = this.coverPoints[i];
      const d = Math.hypot(c.x - x, c.z - z);
      if (d > maxRange || d < 2.0) continue;
      const toThreat = Math.hypot(c.x - threatX, c.z - threatZ);
      const score = toThreat * 0.45 - d;
      if (score > bestScore) {
        bestScore = score;
        best = c;
      }
    }
    return best;
  }

  findSniperSpot(x, z, maxRange = 220) {
    let best = null;
    let bestD = maxRange;
    for (let i = 0; i < this.sniperSpots.length; i++) {
      const s = this.sniperSpots[i];
      const d = Math.hypot(s.x - x, s.z - z);
      if (d < bestD) { bestD = d; best = s; }
    }
    return best;
  }

  /**
   * Applies local water & steep-slope avoidance steering nudge.
   */
  steerDirection(x, z, dirX, dirZ) {
    const aheadX = x + dirX * 5.0;
    const aheadZ = z + dirZ * 5.0;
    const h = terrainMath.getHeight(aheadX, aheadZ);
    if (h < WATER_LEVEL - 0.8 || terrainMath.getSlope(aheadX, aheadZ) > 0.5) {
      // Deflect tangentially
      return { x: -dirZ * 0.7 + dirX * 0.3, z: dirX * 0.7 + dirZ * 0.3 };
    }
    return { x: dirX, z: dirZ };
  }

  dispose() {
    if (this.worker) this.worker.terminate();
  }
}
