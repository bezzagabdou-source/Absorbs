/**
 * Fast 2D grid SpatialHash for O(1) broadphase queries across the 4km x 4km map.
 * Used for colliders, actors, loot drops, cover nodes, and raycast broadphase.
 */
export class SpatialHash {
  constructor(cellSize = 32) {
    this.cellSize = cellSize;
    this.inv = 1 / cellSize;
    this.cells = new Map();
  }

  _key(cx, cz) {
    // Pack integer coordinates into a safe string key (handles negative coords cleanly)
    return `${cx},${cz}`;
  }

  insert(item, minX, minZ, maxX, maxZ) {
    const x0 = Math.floor(minX * this.inv);
    const z0 = Math.floor(minZ * this.inv);
    const x1 = Math.floor(maxX * this.inv);
    const z1 = Math.floor(maxZ * this.inv);
    item._shBounds = [x0, z0, x1, z1];
    for (let z = z0; z <= z1; z++) {
      for (let x = x0; x <= x1; x++) {
        const k = this._key(x, z);
        let bucket = this.cells.get(k);
        if (!bucket) {
          bucket = [];
          this.cells.set(k, bucket);
        }
        bucket.push(item);
      }
    }
  }

  remove(item) {
    if (!item._shBounds) return;
    const [x0, z0, x1, z1] = item._shBounds;
    for (let z = z0; z <= z1; z++) {
      for (let x = x0; x <= x1; x++) {
        const bucket = this.cells.get(this._key(x, z));
        if (!bucket) continue;
        const idx = bucket.indexOf(item);
        if (idx !== -1) {
          bucket[idx] = bucket[bucket.length - 1];
          bucket.pop();
        }
      }
    }
    item._shBounds = null;
  }

  update(item, minX, minZ, maxX, maxZ) {
    const x0 = Math.floor(minX * this.inv);
    const z0 = Math.floor(minZ * this.inv);
    const x1 = Math.floor(maxX * this.inv);
    const z1 = Math.floor(maxZ * this.inv);
    if (item._shBounds) {
      const b = item._shBounds;
      if (b[0] === x0 && b[1] === z0 && b[2] === x1 && b[3] === z1) return;
      this.remove(item);
    }
    this.insert(item, minX, minZ, maxX, maxZ);
  }

  queryAABB(minX, minZ, maxX, maxZ, out = []) {
    out.length = 0;
    const x0 = Math.floor(minX * this.inv);
    const z0 = Math.floor(minZ * this.inv);
    const x1 = Math.floor(maxX * this.inv);
    const z1 = Math.floor(maxZ * this.inv);
    const seen = new Set();
    for (let z = z0; z <= z1; z++) {
      for (let x = x0; x <= x1; x++) {
        const bucket = this.cells.get(this._key(x, z));
        if (!bucket) continue;
        for (let i = 0; i < bucket.length; i++) {
          const item = bucket[i];
          if (!seen.has(item)) {
            seen.add(item);
            out.push(item);
          }
        }
      }
    }
    return out;
  }

  queryRadius(x, z, r, out = []) {
    return this.queryAABB(x - r, z - r, x + r, z + r, out);
  }

  clear() {
    this.cells.clear();
  }
}
