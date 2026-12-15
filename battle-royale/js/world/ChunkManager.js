import * as THREE from 'three';
import { CHUNK_SIZE, CHUNKS_PER_SIDE, MAP_HALF } from '../core/Constants.js';
import { terrainMath } from './TerrainMath.js';

/**
 * Streams 128m x 128m terrain chunks across the 4km x 4km map with 3 LOD levels,
 * downward skirt geometry (zero cracks), frustum culling, and async Web Worker pool
 * (with automatic synchronous fallback if Workers are unavailable).
 */
export class ChunkManager {
  constructor(scene, terrainMaterial, quality) {
    this.scene = scene;
    this.material = terrainMaterial;
    this.quality = quality;
    this.chunks = new Map(); // key "cx,cz" -> { cx, cz, lod, mesh, pending }
    this.group = new THREE.Group();
    this.group.name = 'TerrainChunks';
    this.scene.add(this.group);

    this.workers = [];
    this.pendingJobs = new Map();
    this.nextJobId = 1;
    this.rrIndex = 0;
    this.useWorkers = true;
    this._frustum = new THREE.Frustum();
    this._projScreen = new THREE.Matrix4();
    this._box = new THREE.Box3();
    this._initWorkers();
  }

  _initWorkers() {
    try {
      const count = Math.min(3, Math.max(1, (navigator.hardwareConcurrency || 4) >> 1));
      for (let i = 0; i < count; i++) {
        const w = new Worker('./workers/terrainWorker.js', { type: 'module' });
        w.onmessage = (e) => this._onWorkerMessage(e.data);
        w.onerror = () => {
          this.useWorkers = false;
        };
        this.workers.push(w);
      }
    } catch {
      this.useWorkers = false;
    }
  }

  setQuality(quality) {
    this.quality = quality;
    // Mark existing chunks to refresh LOD smoothly on next update
    for (const c of this.chunks.values()) {
      c.forceRefresh = true;
    }
  }

  _key(cx, cz) {
    return `${cx},${cz}`;
  }

  _segmentsForLod(lod) {
    if (lod === 0) return this.quality.terrainSegmentsLod0;
    if (lod === 1) return this.quality.terrainSegmentsLod1;
    return this.quality.terrainSegmentsLod2;
  }

  _onWorkerMessage(data) {
    const job = this.pendingJobs.get(data.id);
    this.pendingJobs.delete(data.id);
    if (!job) return;
    const key = this._key(data.cx, data.cz);
    const entry = this.chunks.get(key);
    if (!entry || entry.targetLod !== job.lod) return;

    this._applyGeometry(entry, data, job.lod);
    entry.pending = false;
  }

  _applyGeometry(entry, data, lod) {
    const geo = new THREE.BufferGeometry();
    geo.setAttribute('position', new THREE.BufferAttribute(data.positions, 3));
    geo.setAttribute('normal', new THREE.BufferAttribute(data.normals, 3));
    geo.setAttribute('uv', new THREE.BufferAttribute(data.uvs, 2));
    geo.setAttribute('splatA', new THREE.BufferAttribute(data.splatA, 3));
    geo.setAttribute('splatB', new THREE.BufferAttribute(data.splatB, 3));
    geo.setIndex(new THREE.BufferAttribute(data.indices, 1));
    geo.computeBoundingSphere();
    geo.computeBoundingBox();

    if (entry.mesh) {
      entry.mesh.geometry.dispose();
      entry.mesh.geometry = geo;
    } else {
      const mesh = new THREE.Mesh(geo, this.material);
      mesh.position.set(entry.cx * CHUNK_SIZE, 0, entry.cz * CHUNK_SIZE);
      mesh.receiveShadow = true;
      mesh.castShadow = false;
      mesh.matrixAutoUpdate = false;
      mesh.updateMatrix();
      entry.mesh = mesh;
      this.group.add(mesh);
    }
    entry.lod = lod;
    entry.forceRefresh = false;
  }

  _buildSync(cx, cz, segments) {
    const originX = cx * CHUNK_SIZE;
    const originZ = cz * CHUNK_SIZE;
    const grid = segments + 1;
    const totalVerts = grid * grid + grid * 4;
    const positions = new Float32Array(totalVerts * 3);
    const normals = new Float32Array(totalVerts * 3);
    const uvs = new Float32Array(totalVerts * 2);
    const splatA = new Float32Array(totalVerts * 3);
    const splatB = new Float32Array(totalVerts * 3);
    const step = CHUNK_SIZE / segments;

    for (let iz = 0; iz < grid; iz++) {
      const lz = iz * step;
      const wz = originZ + lz;
      for (let ix = 0; ix < grid; ix++) {
        const lx = ix * step;
        const wx = originX + lx;
        const idx = iz * grid + ix;
        const h = terrainMath.getHeight(wx, wz);
        const n = terrainMath.getNormal(wx, wz, Math.max(1.2, step * 0.45));
        const w = terrainMath.getSplatWeights(wx, wz, h, 1 - Math.max(0, Math.min(1, n.y)));
        positions[idx * 3] = lx; positions[idx * 3 + 1] = h; positions[idx * 3 + 2] = lz;
        normals[idx * 3] = n.x; normals[idx * 3 + 1] = n.y; normals[idx * 3 + 2] = n.z;
        uvs[idx * 2] = wx / 16.0; uvs[idx * 2 + 1] = wz / 16.0;
        splatA[idx * 3] = w[0]; splatA[idx * 3 + 1] = w[1]; splatA[idx * 3 + 2] = w[2];
        splatB[idx * 3] = w[3]; splatB[idx * 3 + 1] = w[4]; splatB[idx * 3 + 2] = w[5];
      }
    }

    let sv = grid * grid;
    const copySkirt = (src) => {
      positions[sv * 3] = positions[src * 3];
      positions[sv * 3 + 1] = positions[src * 3 + 1] - 8.0;
      positions[sv * 3 + 2] = positions[src * 3 + 2];
      normals[sv * 3] = normals[src * 3]; normals[sv * 3 + 1] = normals[src * 3 + 1]; normals[sv * 3 + 2] = normals[src * 3 + 2];
      uvs[sv * 2] = uvs[src * 2]; uvs[sv * 2 + 1] = uvs[src * 2 + 1];
      splatA[sv * 3] = splatA[src * 3]; splatA[sv * 3 + 1] = splatA[src * 3 + 1]; splatA[sv * 3 + 2] = splatA[src * 3 + 2];
      splatB[sv * 3] = splatB[src * 3]; splatB[sv * 3 + 1] = splatB[src * 3 + 1]; splatB[sv * 3 + 2] = splatB[src * 3 + 2];
      return sv++;
    };
    const indices = new Uint32Array(segments * segments * 6 + segments * 4 * 6);
    let ptr = 0;
    for (let iz = 0; iz < segments; iz++) {
      for (let ix = 0; ix < segments; ix++) {
        const a = iz * grid + ix; const b = a + 1; const c = a + grid; const d = c + 1;
        indices[ptr++] = a; indices[ptr++] = c; indices[ptr++] = b;
        indices[ptr++] = b; indices[ptr++] = c; indices[ptr++] = d;
      }
    }
    let ps = copySkirt(0);
    for (let ix = 1; ix < grid; ix++) {
      const a = ix - 1, b = ix, cs = copySkirt(b);
      indices[ptr++] = a; indices[ptr++] = b; indices[ptr++] = ps;
      indices[ptr++] = b; indices[ptr++] = cs; indices[ptr++] = ps;
      ps = cs;
    }
    const sr = segments * grid; ps = copySkirt(sr);
    for (let ix = 1; ix < grid; ix++) {
      const a = sr + ix - 1, b = sr + ix, cs = copySkirt(b);
      indices[ptr++] = a; indices[ptr++] = ps; indices[ptr++] = b;
      indices[ptr++] = b; indices[ptr++] = ps; indices[ptr++] = cs;
      ps = cs;
    }
    ps = copySkirt(0);
    for (let iz = 1; iz < grid; iz++) {
      const a = (iz - 1) * grid, b = iz * grid, cs = copySkirt(b);
      indices[ptr++] = a; indices[ptr++] = ps; indices[ptr++] = b;
      indices[ptr++] = b; indices[ptr++] = ps; indices[ptr++] = cs;
      ps = cs;
    }
    ps = copySkirt(segments);
    for (let iz = 1; iz < grid; iz++) {
      const a = (iz - 1) * grid + segments, b = iz * grid + segments, cs = copySkirt(b);
      indices[ptr++] = a; indices[ptr++] = b; indices[ptr++] = ps;
      indices[ptr++] = b; indices[ptr++] = cs; indices[ptr++] = ps;
      ps = cs;
    }
    return { positions, normals, uvs, splatA, splatB, indices };
  }

  /**
   * Synchronously pre-warms immediate chunks around spawn so frame 1 looks complete.
   */
  preloadAround(wx, wz, radiusChunks = 3) {
    const ccx = Math.floor(wx / CHUNK_SIZE);
    const ccz = Math.floor(wz / CHUNK_SIZE);
    const minC = -CHUNKS_PER_SIDE / 2;
    const maxC = CHUNKS_PER_SIDE / 2 - 1;

    for (let dz = -radiusChunks; dz <= radiusChunks; dz++) {
      for (let dx = -radiusChunks; dx <= radiusChunks; dx++) {
        const cx = ccx + dx;
        const cz = ccz + dz;
        if (cx < minC || cx > maxC || cz < minC || cz > maxC) continue;
        const key = this._key(cx, cz);
        if (this.chunks.has(key)) continue;
        const dist = Math.hypot(dx, dz) * CHUNK_SIZE;
        const lod = dist <= this.quality.chunkLod0 ? 0 : dist <= this.quality.chunkLod1 ? 1 : 2;
        const entry = { cx, cz, lod: -1, targetLod: lod, mesh: null, pending: false, forceRefresh: false };
        this.chunks.set(key, entry);
        this._applyGeometry(entry, this._buildSync(cx, cz, this._segmentsForLod(lod)), lod);
      }
    }
  }

  /**
   * Streams chunks in/out and applies frustum culling every frame.
   */
  update(camera) {
    const camX = camera.position.x;
    const camZ = camera.position.z;
    const viewDist = this.quality.viewDistance;
    const rangeC = Math.ceil(viewDist / CHUNK_SIZE) + 1;
    const ccx = Math.floor(camX / CHUNK_SIZE);
    const ccz = Math.floor(camZ / CHUNK_SIZE);
    const minC = -CHUNKS_PER_SIDE / 2;
    const maxC = CHUNKS_PER_SIDE / 2 - 1;

    const needed = new Set();
    let maxDispatches = 6;

    for (let dz = -rangeC; dz <= rangeC; dz++) {
      for (let dx = -rangeC; dx <= rangeC; dx++) {
        const cx = ccx + dx;
        const cz = ccz + dz;
        if (cx < minC || cx > maxC || cz < minC || cz > maxC) continue;
        const centerX = (cx + 0.5) * CHUNK_SIZE;
        const centerZ = (cz + 0.5) * CHUNK_SIZE;
        const dist = Math.hypot(centerX - camX, centerZ - camZ);
        if (dist > viewDist + CHUNK_SIZE) continue;

        const key = this._key(cx, cz);
        needed.add(key);

        const lod = dist <= this.quality.chunkLod0 ? 0 : dist <= this.quality.chunkLod1 ? 1 : 2;
        let entry = this.chunks.get(key);
        if (!entry) {
          entry = { cx, cz, lod: -1, targetLod: lod, mesh: null, pending: false, forceRefresh: false };
          this.chunks.set(key, entry);
        }

        if ((entry.lod !== lod || entry.forceRefresh) && !entry.pending && maxDispatches > 0) {
          entry.targetLod = lod;
          const segs = this._segmentsForLod(lod);
          if (this.useWorkers && this.workers.length > 0) {
            entry.pending = true;
            const jobId = this.nextJobId++;
            this.pendingJobs.set(jobId, { lod });
            const w = this.workers[this.rrIndex % this.workers.length];
            this.rrIndex++;
            w.postMessage({ id: jobId, cx, cz, segments: segs });
          } else {
            this._applyGeometry(entry, this._buildSync(cx, cz, segs), lod);
          }
          maxDispatches--;
        }
      }
    }

    // Evict distant chunks
    for (const [key, entry] of this.chunks.entries()) {
      if (!needed.has(key)) {
        if (entry.mesh) {
          this.group.remove(entry.mesh);
          entry.mesh.geometry.dispose();
        }
        this.chunks.delete(key);
      }
    }

    // Frustum culling per active chunk mesh
    this._projScreen.multiplyMatrices(camera.projectionMatrix, camera.matrixWorldInverse);
    this._frustum.setFromProjectionMatrix(this._projScreen);

    for (const entry of this.chunks.values()) {
      if (!entry.mesh) continue;
      const x0 = entry.cx * CHUNK_SIZE;
      const z0 = entry.cz * CHUNK_SIZE;
      this._box.min.set(x0, -32, z0);
      this._box.max.set(x0 + CHUNK_SIZE, 190, z0 + CHUNK_SIZE);
      entry.mesh.visible = this._frustum.intersectsBox(this._box);
    }
  }

  getActiveChunkCount() {
    return this.chunks.size;
  }

  dispose() {
    for (const w of this.workers) w.terminate();
    this.workers.length = 0;
    for (const entry of this.chunks.values()) {
      if (entry.mesh) {
        this.group.remove(entry.mesh);
        entry.mesh.geometry.dispose();
      }
    }
    this.chunks.clear();
  }
}
