/**
 * Web Worker: Generates coarse walkable navigation grid over 4km x 4km map
 * (avoiding deep ocean, cliffs, respecting roads and bridges) and runs A* pathfinding
 * with line-of-sight string-pulling smoothing.
 */
import { terrainMath } from '../js/world/TerrainMath.js';
import { MAP_SIZE, MAP_HALF, WATER_LEVEL } from '../js/core/Constants.js';
import { BRIDGES } from '../js/data/POIData.js';

const CELL = 32; // 32m nav cell => 128 x 128 = 16,384 nodes (ultra fast A*)
const GRID = Math.floor(MAP_SIZE / CELL);
let costGrid = null;

function isNearBridge(x, z) {
  for (let i = 0; i < BRIDGES.length; i++) {
    const b = BRIDGES[i];
    if (Math.hypot(x - b.x, z - b.z) < b.length * 0.65) return true;
  }
  return false;
}

function buildNavGrid() {
  costGrid = new Float32Array(GRID * GRID);
  for (let gz = 0; gz < GRID; gz++) {
    const wz = -MAP_HALF + (gz + 0.5) * CELL;
    for (let gx = 0; gx < GRID; gx++) {
      const wx = -MAP_HALF + (gx + 0.5) * CELL;
      const idx = gz * GRID + gx;
      const h = terrainMath.getHeight(wx, wz);
      const slope = terrainMath.getSlope(wx, wz);
      const bridge = isNearBridge(wx, wz);

      if (bridge) {
        costGrid[idx] = 0.7;
      } else if (h < WATER_LEVEL - 1.8) {
        costGrid[idx] = 16.0; // Deep water discouraged unless crossing
      } else if (h < WATER_LEVEL + 0.2) {
        costGrid[idx] = 3.8; // Shallow water wadeable
      } else if (slope > 0.48) {
        costGrid[idx] = 12.0; // Very steep cliff
      } else {
        const road = terrainMath.getRoadInfo(wx, wz);
        if (road.edgeDist < 6) {
          costGrid[idx] = 0.65; // Prefer roads for fast rotation
        } else {
          costGrid[idx] = 1.0 + slope * 3.0;
        }
      }
    }
  }
}

function worldToGrid(x, z) {
  return {
    gx: Math.max(0, Math.min(GRID - 1, Math.floor((x + MAP_HALF) / CELL))),
    gz: Math.max(0, Math.min(GRID - 1, Math.floor((z + MAP_HALF) / CELL))),
  };
}

function gridToWorld(gx, gz) {
  return {
    x: -MAP_HALF + (gx + 0.5) * CELL,
    z: -MAP_HALF + (gz + 0.5) * CELL,
  };
}

function runAStar(sx, sz, tx, tz) {
  if (!costGrid) buildNavGrid();
  const s = worldToGrid(sx, sz);
  const t = worldToGrid(tx, tz);
  const startIdx = s.gz * GRID + s.gx;
  const goalIdx = t.gz * GRID + t.gx;
  if (startIdx === goalIdx) return [{ x: tx, z: tz }];

  const total = GRID * GRID;
  const gScore = new Float32Array(total).fill(1e9);
  const fScore = new Float32Array(total).fill(1e9);
  const cameFrom = new Int32Array(total).fill(-1);
  const closed = new Uint8Array(total);
  const inOpen = new Uint8Array(total);
  const open = [startIdx];

  gScore[startIdx] = 0;
  fScore[startIdx] = Math.hypot(t.gx - s.gx, t.gz - s.gz);
  inOpen[startIdx] = 1;

  const dirs = [
    [1, 0, 1], [-1, 0, 1], [0, 1, 1], [0, -1, 1],
    [1, 1, 1.414], [-1, 1, 1.414], [1, -1, 1.414], [-1, -1, 1.414],
  ];

  let iter = 0;
  const maxIter = 1200;
  let bestNode = startIdx;
  let bestH = fScore[startIdx];

  while (open.length > 0 && iter++ < maxIter) {
    let minPos = 0;
    let current = open[0];
    let minF = fScore[current];
    for (let i = 1; i < open.length; i++) {
      const f = fScore[open[i]];
      if (f < minF) {
        minF = f;
        current = open[i];
        minPos = i;
      }
    }
    if (current === goalIdx) {
      bestNode = goalIdx;
      break;
    }

    open[minPos] = open[open.length - 1];
    open.pop();
    inOpen[current] = 0;
    closed[current] = 1;

    const cx = current % GRID;
    const cz = (current / GRID) | 0;
    const hCur = Math.hypot(t.gx - cx, t.gz - cz);
    if (hCur < bestH) {
      bestH = hCur;
      bestNode = current;
    }

    for (let d = 0; d < 8; d++) {
      const nx = cx + dirs[d][0];
      const nz = cz + dirs[d][1];
      if (nx < 0 || nx >= GRID || nz < 0 || nz >= GRID) continue;
      const nIdx = nz * GRID + nx;
      if (closed[nIdx]) continue;
      const tentG = gScore[current] + dirs[d][2] * costGrid[nIdx];
      if (tentG < gScore[nIdx]) {
        cameFrom[nIdx] = current;
        gScore[nIdx] = tentG;
        fScore[nIdx] = tentG + Math.hypot(t.gx - nx, t.gz - nz);
        if (!inOpen[nIdx]) {
          open.push(nIdx);
          inOpen[nIdx] = 1;
        }
      }
    }
  }

  // Reconstruct path
  const raw = [];
  let cur = bestNode;
  while (cur !== -1 && cur !== startIdx) {
    const gx = cur % GRID;
    const gz = (cur / GRID) | 0;
    raw.push(gridToWorld(gx, gz));
    cur = cameFrom[cur];
  }
  raw.reverse();
  if (bestNode === goalIdx && raw.length > 0) {
    raw[raw.length - 1] = { x: tx, z: tz };
  }

  // Simple path smoothing: drop redundant colinear/close waypoints
  if (raw.length <= 2) return raw;
  const smooth = [raw[0]];
  for (let i = 1; i < raw.length - 1; i++) {
    const prev = smooth[smooth.length - 1];
    const next = raw[i + 1];
    const curPt = raw[i];
    const d1x = curPt.x - prev.x, d1z = curPt.z - prev.z;
    const d2x = next.x - curPt.x, d2z = next.z - curPt.z;
    const l1 = Math.hypot(d1x, d1z) || 1;
    const l2 = Math.hypot(d2x, d2z) || 1;
    const dot = (d1x * d2x + d1z * d2z) / (l1 * l2);
    if (dot < 0.96) smooth.push(curPt);
  }
  smooth.push(raw[raw.length - 1]);
  return smooth;
}

self.onmessage = (e) => {
  const msg = e.data;
  if (msg.type === 'init') {
    buildNavGrid();
    self.postMessage({ type: 'ready', grid: GRID, cell: CELL });
  } else if (msg.type === 'path') {
    const waypoints = runAStar(msg.sx, msg.sz, msg.tx, msg.tz);
    self.postMessage({ type: 'path', id: msg.id, waypoints });
  }
};
