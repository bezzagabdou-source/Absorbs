import { MAP_SIZE, MAP_HALF, WATER_LEVEL, BIOME } from '../core/Constants.js';
import { POIS } from '../data/POIData.js';
import { terrainMath } from './TerrainMath.js';

/**
 * Pre-bakes a rich 512x512 tactical terrain base map from TerrainMath,
 * then renders both the corner rotating/north-up minimap canvas AND the
 * interactive full-screen map (M) with POIs, safe zone, flight path, supply drops,
 * ping markers, gunfire blips, UAV sweeps, and squadmates.
 */
export class MinimapRenderer {
  constructor(miniCanvas, fullCanvas) {
    this.miniCanvas = miniCanvas;
    this.fullCanvas = fullCanvas;
    this.miniCtx = miniCanvas ? miniCanvas.getContext('2d') : null;
    this.fullCtx = fullCanvas ? fullCanvas.getContext('2d') : null;

    this.baseSize = 512;
    this.baseCanvas = document.createElement('canvas');
    this.baseCanvas.width = this.baseSize;
    this.baseCanvas.height = this.baseSize;
    this.bakeTerrain();
  }

  bakeTerrain() {
    const ctx = this.baseCanvas.getContext('2d');
    const sz = this.baseSize;
    const img = ctx.createImageData(sz, sz);
    const d = img.data;

    for (let py = 0; py < sz; py++) {
      const wz = -MAP_HALF + (py / sz) * MAP_SIZE;
      for (let px = 0; px < sz; px++) {
        const wx = -MAP_HALF + (px / sz) * MAP_SIZE;
        const h = terrainMath.getHeight(wx, wz);
        const hR = terrainMath.getHeight(wx + 12, wz);
        const shade = Math.max(0.68, Math.min(1.26, 1.0 + (h - hR) * 0.04));

        let r = 60, g = 98, b = 52;
        if (h < WATER_LEVEL - 4) { r = 14; g = 52; b = 82; }
        else if (h < WATER_LEVEL) { r = 28; g = 92; b = 114; }
        else {
          const road = terrainMath.getRoadInfo(wx, wz);
          if (road.edgeDist < 6) {
            r = road.type === 'asphalt' ? 76 : 138;
            g = road.type === 'asphalt' ? 78 : 112;
            b = road.type === 'asphalt' ? 82 : 82;
          } else if (terrainMath.getRailDist(wx, wz) < 5) {
            r = 128; g = 104; b = 88;
          } else {
            const biome = terrainMath.getBiome(wx, wz, h);
            if (biome === BIOME.BEACH) { r = 198; g = 178; b = 132; }
            else if (biome === BIOME.DESERT_CANYON) { r = 186; g = 144; b = 96; }
            else if (biome === BIOME.SNOW) { r = 228; g = 234; b = 240; }
            else if (biome === BIOME.MOUNTAIN) { r = 116; g = 112; b = 106; }
            else if (biome === BIOME.PINE_FOREST) { r = 38; g = 78; b = 42; }
            else if (biome === BIOME.DECIDUOUS_FOREST) { r = 56; g = 104; b = 46; }
            else if (biome === BIOME.SWAMP) { r = 58; g = 76; b = 48; }
            else { r = 92; g = 122; b = 58; }
          }
        }
        const i = (py * sz + px) * 4;
        d[i] = Math.min(255, r * shade);
        d[i + 1] = Math.min(255, g * shade);
        d[i + 2] = Math.min(255, b * shade);
        d[i + 3] = 255;
      }
    }
    ctx.putImageData(img, 0, 0);

    // Subtle tactical grid overlay
    ctx.strokeStyle = 'rgba(255,255,255,0.08)';
    ctx.lineWidth = 1;
    const step = sz / 8;
    for (let i = 1; i < 8; i++) {
      ctx.beginPath(); ctx.moveTo(i * step, 0); ctx.lineTo(i * step, sz); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(0, i * step); ctx.lineTo(sz, i * step); ctx.stroke();
    }
  }

  _worldToMap(wx, wz, size) {
    return {
      x: ((wx + MAP_HALF) / MAP_SIZE) * size,
      y: ((wz + MAP_HALF) / MAP_SIZE) * size,
    };
  }

  screenToWorld(clientX, clientY) {
    if (!this.fullCanvas) return null;
    const rect = this.fullCanvas.getBoundingClientRect();
    const u = (clientX - rect.left) / rect.width;
    const v = (clientY - rect.top) / rect.height;
    return {
      x: -MAP_HALF + u * MAP_SIZE,
      z: -MAP_HALF + v * MAP_SIZE,
    };
  }

  renderMini(state) {
    const ctx = this.miniCtx;
    if (!ctx) return;
    const w = this.miniCanvas.width;
    const h = this.miniCanvas.height;
    const span = 520; // meters visible across minimap width
    const px = state.player.x;
    const pz = state.player.z;

    ctx.clearRect(0, 0, w, h);
    ctx.save();
    ctx.fillStyle = '#0e283b';
    ctx.fillRect(0, 0, w, h);

    // Draw zoomed terrain window centered on player
    const sx = ((px - span * 0.5 + MAP_HALF) / MAP_SIZE) * this.baseSize;
    const sy = ((pz - span * 0.5 + MAP_HALF) / MAP_SIZE) * this.baseSize;
    const sw = (span / MAP_SIZE) * this.baseSize;
    ctx.drawImage(this.baseCanvas, sx, sy, sw, sw, 0, 0, w, h);

    const toLocal = (wx, wz) => ({
      x: ((wx - px) / span + 0.5) * w,
      y: ((wz - pz) / span + 0.5) * h,
    });

    // Safe zone circle & next zone circle
    if (state.zone) {
      const zc = toLocal(state.zone.cx, state.zone.cz);
      const zr = (state.zone.radius / span) * w;
      ctx.strokeStyle = 'rgba(56, 189, 248, 0.92)';
      ctx.lineWidth = 2.5;
      ctx.beginPath(); ctx.arc(zc.x, zc.y, zr, 0, Math.PI * 2); ctx.stroke();

      const nc = toLocal(state.zone.nextCx, state.zone.nextCz);
      const nr = (state.zone.nextRadius / span) * w;
      ctx.strokeStyle = 'rgba(255, 255, 255, 0.75)';
      ctx.setLineDash([4, 4]);
      ctx.lineWidth = 1.5;
      ctx.beginPath(); ctx.arc(nc.x, nc.y, nr, 0, Math.PI * 2); ctx.stroke();
      ctx.setLineDash([]);
    }

    // Gunfire / UAV / supply drop / ping blips
    if (state.blips) {
      for (const b of state.blips) {
        const bp = toLocal(b.x, b.z);
        ctx.fillStyle = b.color || '#ff4444';
        ctx.beginPath(); ctx.arc(bp.x, bp.y, b.size || 3.5, 0, Math.PI * 2); ctx.fill();
      }
    }
    if (state.ping) {
      const pp = toLocal(state.ping.x, state.ping.z);
      ctx.fillStyle = '#fbbf24';
      ctx.beginPath(); ctx.arc(pp.x, pp.y, 4.5, 0, Math.PI * 2); ctx.fill();
    }
    if (state.supplyDrops) {
      for (const d of state.supplyDrops) {
        const dp = toLocal(d.x, d.z);
        ctx.fillStyle = '#38bdf8';
        ctx.fillRect(dp.x - 4, dp.y - 4, 8, 8);
      }
    }
    if (state.squadmates) {
      for (const s of state.squadmates) {
        const sp = toLocal(s.x, s.z);
        ctx.fillStyle = '#38d399';
        ctx.beginPath(); ctx.arc(sp.x, sp.y, 4, 0, Math.PI * 2); ctx.fill();
      }
    }

    // Player heading arrow
    ctx.translate(w * 0.5, h * 0.5);
    ctx.rotate(-state.player.yaw);
    ctx.fillStyle = '#ffffff';
    ctx.strokeStyle = '#0f172a';
    ctx.lineWidth = 1.5;
    ctx.beginPath();
    ctx.moveTo(0, -8);
    ctx.lineTo(5.5, 6);
    ctx.lineTo(0, 3);
    ctx.lineTo(-5.5, 6);
    ctx.closePath();
    ctx.fill();
    ctx.stroke();
    ctx.restore();
  }

  renderFull(state) {
    const ctx = this.fullCtx;
    if (!ctx) return;
    const w = this.fullCanvas.width;
    const h = this.fullCanvas.height;
    ctx.clearRect(0, 0, w, h);
    ctx.drawImage(this.baseCanvas, 0, 0, w, h);

    // Safe zone & gas overlay outside circle
    if (state.zone) {
      const zc = this._worldToMap(state.zone.cx, state.zone.cz, w);
      const zr = (state.zone.radius / MAP_SIZE) * w;
      ctx.save();
      ctx.fillStyle = 'rgba(20, 120, 195, 0.28)';
      ctx.beginPath();
      ctx.rect(0, 0, w, h);
      ctx.arc(zc.x, zc.y, Math.max(0, zr), 0, Math.PI * 2, true);
      ctx.fill();
      ctx.strokeStyle = '#38bdf8';
      ctx.lineWidth = 2.5;
      ctx.beginPath(); ctx.arc(zc.x, zc.y, Math.max(0, zr), 0, Math.PI * 2); ctx.stroke();

      const nc = this._worldToMap(state.zone.nextCx, state.zone.nextCz, w);
      const nr = (state.zone.nextRadius / MAP_SIZE) * w;
      ctx.strokeStyle = 'rgba(255,255,255,0.85)';
      ctx.setLineDash([6, 5]);
      ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(nc.x, nc.y, Math.max(0, nr), 0, Math.PI * 2); ctx.stroke();
      ctx.setLineDash([]);
      ctx.restore();
    }

    // Plane flight path line
    if (state.flightPath) {
      const a = this._worldToMap(state.flightPath.ax, state.flightPath.az, w);
      const b = this._worldToMap(state.flightPath.bx, state.flightPath.bz, w);
      ctx.strokeStyle = 'rgba(255,214,102,0.85)';
      ctx.lineWidth = 2;
      ctx.setLineDash([8, 6]);
      ctx.beginPath(); ctx.moveTo(a.x, a.y); ctx.lineTo(b.x, b.y); ctx.stroke();
      ctx.setLineDash([]);
    }

    // POI names
    ctx.font = 'bold 11px Inter, system-ui, sans-serif';
    ctx.textAlign = 'center';
    for (const p of POIS) {
      const m = this._worldToMap(p.x, p.z, w);
      ctx.fillStyle = 'rgba(0,0,0,0.72)';
      ctx.fillText(p.name, m.x + 1, m.y + 1);
      ctx.fillStyle = p.tier === 3 ? '#fbbf24' : '#f1f5f9';
      ctx.fillText(p.name, m.x, m.y);
    }

    // Supply drops & Buy stations
    if (state.buyStations) {
      ctx.fillStyle = '#22c55e';
      for (const b of state.buyStations) {
        const m = this._worldToMap(b.x, b.z, w);
        ctx.fillRect(m.x - 3, m.y - 3, 6, 6);
      }
    }
    if (state.supplyDrops) {
      ctx.fillStyle = '#38bdf8';
      for (const d of state.supplyDrops) {
        const m = this._worldToMap(d.x, d.z, w);
        ctx.beginPath(); ctx.arc(m.x, m.y, 5, 0, Math.PI * 2); ctx.fill();
      }
    }
    if (state.ping) {
      const m = this._worldToMap(state.ping.x, state.ping.z, w);
      ctx.strokeStyle = '#fbbf24';
      ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(m.x, m.y, 8, 0, Math.PI * 2); ctx.stroke();
      ctx.fillStyle = '#fbbf24';
      ctx.beginPath(); ctx.arc(m.x, m.y, 3, 0, Math.PI * 2); ctx.fill();
    }

    // Player marker
    const pm = this._worldToMap(state.player.x, state.player.z, w);
    ctx.save();
    ctx.translate(pm.x, pm.y);
    ctx.rotate(-state.player.yaw);
    ctx.fillStyle = '#facc15';
    ctx.strokeStyle = '#000000';
    ctx.lineWidth = 1.8;
    ctx.beginPath();
    ctx.moveTo(0, -10);
    ctx.lineTo(7, 8);
    ctx.lineTo(0, 4);
    ctx.lineTo(-7, 8);
    ctx.closePath();
    ctx.fill();
    ctx.stroke();
    ctx.restore();
  }
}
