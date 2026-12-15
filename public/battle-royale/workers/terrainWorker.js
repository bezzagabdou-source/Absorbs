/**
 * Web Worker: Generates 128m x 128m terrain chunk geometry with downward skirts
 * to eliminate LOD cracks, plus exact vertex normals and 6-layer splat weights.
 */
import { terrainMath } from '../js/world/TerrainMath.js';
import { CHUNK_SIZE } from '../js/core/Constants.js';

function buildChunkBuffers(cx, cz, segments) {
  const originX = cx * CHUNK_SIZE;
  const originZ = cz * CHUNK_SIZE;
  const grid = segments + 1;
  const baseVertCount = grid * grid;
  const skirtVertCount = grid * 4;
  const totalVerts = baseVertCount + skirtVertCount;

  const positions = new Float32Array(totalVerts * 3);
  const normals = new Float32Array(totalVerts * 3);
  const uvs = new Float32Array(totalVerts * 2);
  // Two vec3 splat attributes: splatA = [grass, dirt, sand], splatB = [rock, snow, asphalt]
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
      const slope = 1.0 - Math.max(0, Math.min(1, n.y));
      const w = terrainMath.getSplatWeights(wx, wz, h, slope);

      positions[idx * 3] = lx;
      positions[idx * 3 + 1] = h;
      positions[idx * 3 + 2] = lz;

      normals[idx * 3] = n.x;
      normals[idx * 3 + 1] = n.y;
      normals[idx * 3 + 2] = n.z;

      uvs[idx * 2] = wx / 16.0;
      uvs[idx * 2 + 1] = wz / 16.0;

      splatA[idx * 3] = w[0];
      splatA[idx * 3 + 1] = w[1];
      splatA[idx * 3 + 2] = w[2];
      splatB[idx * 3] = w[3];
      splatB[idx * 3 + 1] = w[4];
      splatB[idx * 3 + 2] = w[5];
    }
  }

  // Downward skirts along all 4 edges so neighboring chunks at different LODs have zero visible seams
  const skirtDepth = 8.0;
  let sv = baseVertCount;
  const copySkirt = (srcIdx) => {
    positions[sv * 3] = positions[srcIdx * 3];
    positions[sv * 3 + 1] = positions[srcIdx * 3 + 1] - skirtDepth;
    positions[sv * 3 + 2] = positions[srcIdx * 3 + 2];
    normals[sv * 3] = normals[srcIdx * 3];
    normals[sv * 3 + 1] = normals[srcIdx * 3 + 1];
    normals[sv * 3 + 2] = normals[srcIdx * 3 + 2];
    uvs[sv * 2] = uvs[srcIdx * 2];
    uvs[sv * 2 + 1] = uvs[srcIdx * 2 + 1];
    splatA[sv * 3] = splatA[srcIdx * 3];
    splatA[sv * 3 + 1] = splatA[srcIdx * 3 + 1];
    splatA[sv * 3 + 2] = splatA[srcIdx * 3 + 2];
    splatB[sv * 3] = splatB[srcIdx * 3];
    splatB[sv * 3 + 1] = splatB[srcIdx * 3 + 1];
    splatB[sv * 3 + 2] = splatB[srcIdx * 3 + 2];
    return sv++;
  };

  const baseTris = segments * segments * 6;
  const skirtTris = segments * 4 * 6;
  const indices = new Uint32Array(baseTris + skirtTris);
  let ptr = 0;

  for (let iz = 0; iz < segments; iz++) {
    for (let ix = 0; ix < segments; ix++) {
      const a = iz * grid + ix;
      const b = a + 1;
      const c = a + grid;
      const d = c + 1;
      indices[ptr++] = a; indices[ptr++] = c; indices[ptr++] = b;
      indices[ptr++] = b; indices[ptr++] = c; indices[ptr++] = d;
    }
  }

  // North edge (iz = 0)
  let prevS = copySkirt(0);
  for (let ix = 1; ix < grid; ix++) {
    const a = ix - 1;
    const b = ix;
    const curS = copySkirt(b);
    indices[ptr++] = a; indices[ptr++] = b; indices[ptr++] = prevS;
    indices[ptr++] = b; indices[ptr++] = curS; indices[ptr++] = prevS;
    prevS = curS;
  }
  // South edge (iz = segments)
  const sRow = segments * grid;
  prevS = copySkirt(sRow);
  for (let ix = 1; ix < grid; ix++) {
    const a = sRow + ix - 1;
    const b = sRow + ix;
    const curS = copySkirt(b);
    indices[ptr++] = a; indices[ptr++] = prevS; indices[ptr++] = b;
    indices[ptr++] = b; indices[ptr++] = prevS; indices[ptr++] = curS;
    prevS = curS;
  }
  // West edge (ix = 0)
  prevS = copySkirt(0);
  for (let iz = 1; iz < grid; iz++) {
    const a = (iz - 1) * grid;
    const b = iz * grid;
    const curS = copySkirt(b);
    indices[ptr++] = a; indices[ptr++] = prevS; indices[ptr++] = b;
    indices[ptr++] = b; indices[ptr++] = prevS; indices[ptr++] = curS;
    prevS = curS;
  }
  // East edge (ix = segments)
  prevS = copySkirt(segments);
  for (let iz = 1; iz < grid; iz++) {
    const a = (iz - 1) * grid + segments;
    const b = iz * grid + segments;
    const curS = copySkirt(b);
    indices[ptr++] = a; indices[ptr++] = b; indices[ptr++] = prevS;
    indices[ptr++] = b; indices[ptr++] = curS; indices[ptr++] = prevS;
    prevS = curS;
  }

  return { positions, normals, uvs, splatA, splatB, indices };
}

self.onmessage = (e) => {
  const { id, cx, cz, segments } = e.data;
  const buffers = buildChunkBuffers(cx, cz, segments);
  self.postMessage(
    { id, cx, cz, segments, ...buffers },
    [
      buffers.positions.buffer,
      buffers.normals.buffer,
      buffers.uvs.buffer,
      buffers.splatA.buffer,
      buffers.splatB.buffer,
      buffers.indices.buffer,
    ]
  );
};
