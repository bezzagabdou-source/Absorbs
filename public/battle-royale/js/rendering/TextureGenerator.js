import * as THREE from 'three';
import { Simplex2D, clamp, lerp, hashFloat } from '../core/MathUtils.js';

/**
 * Generates high-detail tileable procedural PBR textures (albedo, normal from heightfield,
 * roughness, AO) plus particle sprites entirely on offscreen canvases at load time.
 */
export class TextureGenerator {
  constructor(size = 512) {
    this.size = Math.min(1024, Math.max(256, size));
    this.simplex = new Simplex2D(0xC0FFEE);
    this.cache = new Map();
  }

  _makeCanvas(w = this.size, h = this.size) {
    const c = document.createElement('canvas');
    c.width = w;
    c.height = h;
    return c;
  }

  /**
   * Derives a tangent-space normal map canvas directly from a scalar height Float32Array [0..1].
   */
  _heightToNormal(heightData, size, strength = 3.2) {
    const canvas = this._makeCanvas(size, size);
    const ctx = canvas.getContext('2d');
    const img = ctx.createImageData(size, size);
    const d = img.data;
    const at = (x, y) => heightData[((y + size) % size) * size + ((x + size) % size)];

    for (let y = 0; y < size; y++) {
      for (let x = 0; x < size; x++) {
        const dx = (at(x + 1, y) - at(x - 1, y)) * strength;
        const dy = (at(x, y + 1) - at(x, y - 1)) * strength;
        let nx = -dx;
        let ny = -dy;
        let nz = 1.0;
        const inv = 1.0 / Math.hypot(nx, ny, nz);
        nx *= inv; ny *= inv; nz *= inv;
        const i = (y * size + x) * 4;
        d[i] = Math.round((nx * 0.5 + 0.5) * 255);
        d[i + 1] = Math.round((ny * 0.5 + 0.5) * 255);
        d[i + 2] = Math.round((nz * 0.5 + 0.5) * 255);
        d[i + 3] = 255;
      }
    }
    ctx.putImageData(img, 0, 0);
    return canvas;
  }

  _heightToGray(data, size, minV = 0, maxV = 255) {
    const canvas = this._makeCanvas(size, size);
    const ctx = canvas.getContext('2d');
    const img = ctx.createImageData(size, size);
    const d = img.data;
    for (let i = 0; i < size * size; i++) {
      const v = Math.round(clamp(lerp(minV, maxV, data[i]), 0, 255));
      d[i * 4] = v;
      d[i * 4 + 1] = v;
      d[i * 4 + 2] = v;
      d[i * 4 + 3] = 255;
    }
    ctx.putImageData(img, 0, 0);
    return canvas;
  }

  _toTex(canvas, isColor = true, repeat = 1) {
    const tex = new THREE.CanvasTexture(canvas);
    tex.wrapS = THREE.RepeatWrapping;
    tex.wrapT = THREE.RepeatWrapping;
    tex.repeat.set(repeat, repeat);
    tex.anisotropy = 4;
    if (isColor) tex.colorSpace = THREE.SRGBColorSpace;
    tex.needsUpdate = true;
    return tex;
  }

  /**
   * Builds a complete PBR texture set from a pixel callback returning { r, g, b, h, rough, ao }.
   */
  _buildSet(name, size, pixelFn, normalStrength = 3.2) {
    const canvas = this._makeCanvas(size, size);
    const ctx = canvas.getContext('2d');
    const img = ctx.createImageData(size, size);
    const d = img.data;
    const hArr = new Float32Array(size * size);
    const rArr = new Float32Array(size * size);
    const aoArr = new Float32Array(size * size);

    for (let y = 0; y < size; y++) {
      const v = y / size;
      for (let x = 0; x < size; x++) {
        const u = x / size;
        const p = pixelFn(u, v, x, y);
        const idx = y * size + x;
        const o = idx * 4;
        d[o] = clamp(Math.round(p.r), 0, 255);
        d[o + 1] = clamp(Math.round(p.g), 0, 255);
        d[o + 2] = clamp(Math.round(p.b), 0, 255);
        d[o + 3] = 255;
        hArr[idx] = clamp(p.h, 0, 1);
        rArr[idx] = clamp(p.rough ?? 0.78, 0, 1);
        aoArr[idx] = clamp(p.ao ?? 1.0, 0, 1);
      }
    }
    ctx.putImageData(img, 0, 0);

    const set = {
      map: this._toTex(canvas, true),
      normalMap: this._toTex(this._heightToNormal(hArr, size, normalStrength), false),
      roughnessMap: this._toTex(this._heightToGray(rArr, size, 0, 255), false),
      aoMap: this._toTex(this._heightToGray(aoArr, size, 80, 255), false),
    };
    this.cache.set(name, set);
    return set;
  }

  /**
   * Generates all procedural PBR textures asynchronously with progress callback.
   */
  async generateAll(onProgress) {
    const s = this.simplex;
    const sz = this.size;
    const half = Math.max(256, sz >> 1);
    const yieldFrame = () => new Promise((r) => setTimeout(r, 0));

    const tasks = [
      ['grass', () => this._buildSet('grass', sz, (u, v) => {
        const n1 = s.tileableFbm(u, v, 8, 4, 11);
        const n2 = s.tileableFbm(u, v, 32, 3, 27);
        const blades = Math.sin(u * 140 + n1 * 9) * 0.5 + 0.5;
        const mixG = n1 * 0.58 + n2 * 0.28 + blades * 0.14;
        return {
          r: lerp(42, 102, mixG),
          g: lerp(86, 152, mixG),
          b: lerp(26, 62, mixG * 0.85),
          h: mixG,
          rough: lerp(0.92, 0.72, n2),
          ao: lerp(0.6, 1.0, n1),
        };
      }, 3.6)],

      ['dirt', () => this._buildSet('dirt', sz, (u, v) => {
        const n1 = s.tileableFbm(u, v, 6, 4, 43);
        const pebbles = Math.pow(s.tileable(u, v, 32, 57), 3);
        const h = clamp(n1 * 0.75 + pebbles * 0.35, 0, 1);
        return {
          r: lerp(84, 148, n1) + pebbles * 28,
          g: lerp(62, 108, n1) + pebbles * 22,
          b: lerp(42, 74, n1) + pebbles * 18,
          h, rough: lerp(0.95, 0.78, pebbles), ao: lerp(0.65, 1.0, n1),
        };
      }, 4.2)],

      ['mud', () => this._buildSet('mud', half, (u, v) => {
        const n1 = s.tileableFbm(u, v, 6, 4, 71);
        const puddle = n1 < 0.36 ? 1 : 0;
        return {
          r: lerp(46, 86, n1),
          g: lerp(36, 66, n1),
          b: lerp(24, 46, n1),
          h: puddle ? 0.15 : n1,
          rough: puddle ? 0.18 : 0.76,
          ao: lerp(0.58, 0.96, n1),
        };
      }, 3.0)],

      ['sand', () => this._buildSet('sand', sz, (u, v) => {
        const n1 = s.tileableFbm(u, v, 8, 3, 89);
        const ripple = Math.sin((u * 16 + n1 * 1.9) * Math.PI * 2) * 0.5 + 0.5;
        const grain = s.tileable(u, v, 64, 97);
        const h = ripple * 0.55 + n1 * 0.3 + grain * 0.15;
        return {
          r: lerp(186, 224, h),
          g: lerp(158, 194, h),
          b: lerp(108, 146, h),
          h, rough: lerp(0.9, 0.76, grain), ao: lerp(0.75, 1.0, ripple),
        };
      }, 2.4)],

      ['rock', () => this._buildSet('rock', sz, (u, v) => {
        const n1 = s.tileableFbm(u, v, 6, 4, 111);
        const crack = Math.abs(s.tileableFbm(u, v, 10, 3, 129) - 0.5) * 2;
        const strata = Math.sin((v * 10 + n1 * 1.6) * Math.PI * 2) * 0.5 + 0.5;
        const h = clamp(n1 * 0.5 + strata * 0.25 + crack * 0.3, 0, 1);
        return {
          r: lerp(68, 138, h),
          g: lerp(66, 132, h),
          b: lerp(62, 126, h),
          h, rough: lerp(0.94, 0.68, strata), ao: lerp(0.45, 1.0, crack),
        };
      }, 5.4)],

      ['snow', () => this._buildSet('snow', half, (u, v) => {
        const n1 = s.tileableFbm(u, v, 6, 4, 151);
        const sparkle = hashFloat((u * half) | 0, (v * half) | 0, 173) > 0.992 ? 1 : 0;
        return {
          r: lerp(214, 245, n1) + sparkle * 12,
          g: lerp(224, 250, n1) + sparkle * 10,
          b: lerp(236, 255, n1),
          h: n1, rough: sparkle ? 0.14 : lerp(0.76, 0.54, n1), ao: lerp(0.84, 1.0, n1),
        };
      }, 1.8)],

      ['asphalt', () => this._buildSet('asphalt', sz, (u, v) => {
        const base = s.tileableFbm(u, v, 10, 4, 181);
        const agg = s.tileable(u, v, 64, 199);
        const crackNoise = Math.abs(s.tileableFbm(u, v, 5, 3, 211) - 0.5);
        const crack = crackNoise < 0.018 ? 1 : 0;
        // Double yellow center line & dashed lane markings
        const centerLine = Math.abs(u - 0.5) < 0.018 && Math.abs(u - 0.5) > 0.004;
        const edgeLine = Math.abs(u - 0.07) < 0.012 || Math.abs(u - 0.93) < 0.012;
        const dash = ((v * 4) % 1) < 0.45;
        let r = lerp(42, 74, base * 0.65 + agg * 0.35);
        let g = lerp(44, 76, base * 0.65 + agg * 0.35);
        let b = lerp(48, 80, base * 0.65 + agg * 0.35);
        if (crack) { r *= 0.45; g *= 0.45; b *= 0.45; }
        if (centerLine && dash) { r = 218; g = 176; b = 52; }
        if (edgeLine) { r = 215; g = 218; b = 220; }
        return { r, g, b, h: crack ? 0.1 : agg * 0.6 + base * 0.4, rough: crack ? 0.95 : lerp(0.86, 0.68, base), ao: crack ? 0.4 : 0.9 };
      }, 3.4)],

      ['concrete', () => this._buildSet('concrete', sz, (u, v) => {
        const n1 = s.tileableFbm(u, v, 8, 4, 229);
        const pores = s.tileable(u, v, 48, 241) < 0.16 ? 0.2 : 0;
        const seam = (Math.abs((u * 2) % 1) < 0.012 || Math.abs((v * 2) % 1) < 0.012) ? 1 : 0;
        const stain = s.tileableFbm(u, v * 0.5, 4, 3, 257);
        const val = lerp(136, 188, n1) - pores * 28 - stain * 18 - seam * 38;
        return { r: val, g: val - 2, b: val - 5, h: clamp(n1 - pores - seam * 0.5, 0, 1), rough: lerp(0.9, 0.72, n1), ao: seam ? 0.45 : lerp(0.76, 1.0, n1) };
      }, 3.1)],

      ['brick', () => this._buildSet('brick', sz, (u, v) => {
        const rows = 10, cols = 5;
        const ry = v * rows;
        const row = Math.floor(ry);
        const off = (row % 2) * 0.5;
        const rx = u * cols + off;
        const fy = ry - row;
        const fx = rx - Math.floor(rx);
        const mortar = fx < 0.06 || fx > 0.94 || fy < 0.12 || fy > 0.88;
        const bVar = hashFloat(Math.floor(rx) % cols, row, 277);
        const n = s.tileableFbm(u, v, 24, 3, 283);
        if (mortar) {
          return { r: 158 + n * 18, g: 152 + n * 18, b: 142 + n * 14, h: 0.18 + n * 0.1, rough: 0.95, ao: 0.55 };
        }
        return {
          r: lerp(128, 178, bVar) + (n - 0.5) * 32,
          g: lerp(56, 84, bVar) + (n - 0.5) * 20,
          b: lerp(42, 62, bVar) + (n - 0.5) * 16,
          h: 0.65 + n * 0.35, rough: lerp(0.88, 0.72, n), ao: 0.95,
        };
      }, 4.8)],

      ['wood', () => this._buildSet('wood', half, (u, v) => {
        const planks = 6;
        const py = v * planks;
        const pIdx = Math.floor(py);
        const fy = py - pIdx;
        const gap = fy < 0.035 || fy > 0.965;
        const grain = s.tileableFbm(u * 2.0, v * 0.6, 8, 4, 307 + pIdx * 13);
        const ring = Math.sin((grain * 12 + fy * 3.2) * Math.PI) * 0.5 + 0.5;
        const pTone = hashFloat(pIdx, 3, 311) * 0.25 + 0.85;
        if (gap) return { r: 28, g: 20, b: 14, h: 0.08, rough: 0.95, ao: 0.3 };
        return {
          r: lerp(96, 148, ring) * pTone,
          g: lerp(66, 104, ring) * pTone,
          b: lerp(38, 62, ring) * pTone,
          h: 0.45 + ring * 0.4, rough: lerp(0.84, 0.62, ring), ao: 0.9,
        };
      }, 3.6)],

      ['rusted_metal', () => this._buildSet('rusted_metal', half, (u, v) => {
        const n = s.tileableFbm(u, v, 8, 4, 331);
        const rust = clamp((n - 0.42) * 3.0, 0, 1);
        const r = lerp(92, 134, rust);
        const g = lerp(98, 66, rust);
        const b = lerp(104, 38, rust);
        return { r, g, b, h: n, rough: lerp(0.38, 0.92, rust), ao: lerp(0.68, 1.0, n) };
      }, 3.8)],

      ['corrugated', () => this._buildSet('corrugated', half, (u, v) => {
        const wave = Math.sin(u * Math.PI * 2 * 14) * 0.5 + 0.5;
        const n = s.tileableFbm(u, v, 10, 3, 353);
        const rust = clamp((n - 0.65) * 3.0, 0, 0.55);
        return {
          r: lerp(lerp(122, 152, wave), 130, rust),
          g: lerp(lerp(128, 158, wave), 72, rust),
          b: lerp(lerp(134, 164, wave), 44, rust),
          h: wave * 0.8 + n * 0.2, rough: lerp(0.36, 0.86, rust), ao: lerp(0.65, 1.0, wave),
        };
      }, 4.5)],

      ['painted_metal', () => this._buildSet('painted_metal', half, (u, v) => {
        const n = s.tileableFbm(u, v, 8, 3, 367);
        const edge = Math.abs(u - 0.5) > 0.46 || Math.abs(v - 0.5) > 0.46 ? 1 : 0;
        const base = lerp(164, 188, n) - edge * 28;
        return { r: base, g: base, b: base + 4, h: edge ? 0.2 : 0.6 + n * 0.15, rough: edge ? 0.72 : 0.34, ao: edge ? 0.5 : 0.95 };
      }, 2.2)],

      ['tiles', () => this._buildSet('tiles', half, (u, v) => {
        const n = 4;
        const fx = (u * n) % 1;
        const fy = (v * n) % 1;
        const grout = fx < 0.04 || fy < 0.04;
        const vNoise = s.tileableFbm(u, v, 12, 2, 389);
        if (grout) return { r: 100, g: 100, b: 96, h: 0.1, rough: 0.92, ao: 0.4 };
        const tone = hashFloat((u * n) | 0, (v * n) | 0, 397) * 20;
        return { r: 178 + tone + vNoise * 12, g: 174 + tone + vNoise * 12, b: 164 + tone + vNoise * 10, h: 0.75 + vNoise * 0.1, rough: 0.28, ao: 0.98 };
      }, 2.8)],

      ['fabric', () => this._buildSet('fabric', half, (u, v) => {
        const weave = ((Math.sin(u * 180) * Math.sin(v * 180)) * 0.5 + 0.5);
        const n = s.tileableFbm(u, v, 6, 3, 409);
        return { r: lerp(68, 92, n * 0.7 + weave * 0.3), g: lerp(78, 102, n * 0.7 + weave * 0.3), b: lerp(54, 72, n * 0.7 + weave * 0.3), h: weave * 0.5 + n * 0.3, rough: 0.92, ao: lerp(0.75, 1.0, weave) };
      }, 2.2)],

      ['leather', () => this._buildSet('leather', half, (u, v) => {
        const n = s.tileableFbm(u, v, 16, 4, 421);
        return { r: lerp(58, 96, n), g: lerp(38, 62, n), b: lerp(24, 40, n), h: n, rough: lerp(0.68, 0.44, n), ao: lerp(0.68, 1.0, n) };
      }, 2.4)],

      ['gunmetal', () => this._buildSet('gunmetal', half, (u, v) => {
        const brush = s.tileableFbm(u * 4, v * 0.5, 16, 3, 443);
        const micro = s.tileable(u, v, 48, 457);
        const val = lerp(38, 64, brush * 0.7 + micro * 0.3);
        return { r: val, g: val + 2, b: val + 5, h: brush * 0.5 + micro * 0.2, rough: lerp(0.38, 0.24, brush), ao: 0.9 };
      }, 2.0)],

      ['bark', () => this._buildSet('bark', half, (u, v) => {
        const ridge = s.tileableFbm(u * 2.5, v * 0.5, 10, 4, 463);
        return { r: lerp(52, 92, ridge), g: lerp(38, 66, ridge), b: lerp(26, 44, ridge), h: ridge, rough: 0.94, ao: lerp(0.45, 1.0, ridge) };
      }, 5.5)],

      ['water_normal', () => {
        const wSz = half;
        const hArr = new Float32Array(wSz * wSz);
        for (let y = 0; y < wSz; y++) {
          const v = y / wSz;
          for (let x = 0; x < wSz; x++) {
            const u = x / wSz;
            const n1 = s.tileableFbm(u, v, 6, 4, 503);
            const n2 = s.tileableFbm(u + 0.3, v - 0.2, 14, 3, 521);
            hArr[y * wSz + x] = n1 * 0.65 + n2 * 0.35;
          }
        }
        const normalMap = this._toTex(this._heightToNormal(hArr, wSz, 4.2), false);
        this.cache.set('water_normal', { normalMap });
      }],

      ['sprites', () => {
        // Muzzle flash sprite
        const mf = this._makeCanvas(128, 128);
        const mctx = mf.getContext('2d');
        const grd = mctx.createRadialGradient(64, 64, 2, 64, 64, 60);
        grd.addColorStop(0, 'rgba(255,255,235,1)');
        grd.addColorStop(0.28, 'rgba(255,205,90,0.95)');
        grd.addColorStop(0.65, 'rgba(255,100,25,0.45)');
        grd.addColorStop(1, 'rgba(255,40,0,0)');
        mctx.fillStyle = grd;
        mctx.fillRect(0, 0, 128, 128);
        // Starburst spikes
        mctx.fillStyle = 'rgba(255,235,175,0.8)';
        for (let i = 0; i < 6; i++) {
          mctx.save();
          mctx.translate(64, 64);
          mctx.rotate((i * Math.PI) / 3 + 0.15);
          mctx.beginPath();
          mctx.moveTo(0, -5);
          mctx.lineTo(58, 0);
          mctx.lineTo(0, 5);
          mctx.closePath();
          mctx.fill();
          mctx.restore();
        }
        const muzzleTex = new THREE.CanvasTexture(mf);

        // Soft smoke / dust puff sprite
        const sm = this._makeCanvas(128, 128);
        const sctx = sm.getContext('2d');
        const sgrd = sctx.createRadialGradient(64, 64, 4, 64, 64, 60);
        sgrd.addColorStop(0, 'rgba(240,242,245,0.92)');
        sgrd.addColorStop(0.45, 'rgba(215,218,224,0.55)');
        sgrd.addColorStop(1, 'rgba(180,184,190,0)');
        sctx.fillStyle = sgrd;
        sctx.fillRect(0, 0, 128, 128);
        const smokeTex = new THREE.CanvasTexture(sm);

        // Bullet hole decal sprite
        const bh = this._makeCanvas(64, 64);
        const bctx = bh.getContext('2d');
        const bgrd = bctx.createRadialGradient(32, 32, 2, 32, 32, 28);
        bgrd.addColorStop(0, 'rgba(10,10,12,0.95)');
        bgrd.addColorStop(0.35, 'rgba(32,32,34,0.75)');
        bgrd.addColorStop(0.6, 'rgba(70,68,64,0.28)');
        bgrd.addColorStop(1, 'rgba(0,0,0,0)');
        bctx.fillStyle = bgrd;
        bctx.fillRect(0, 0, 64, 64);
        const decalTex = new THREE.CanvasTexture(bh);

        this.cache.set('sprites', { muzzleTex, smokeTex, decalTex });
      }],
    ];

    for (let i = 0; i < tasks.length; i++) {
      tasks[i][1]();
      if (onProgress) onProgress((i + 1) / tasks.length, tasks[i][0]);
      await yieldFrame();
    }
    return this.cache;
  }

  get(name) {
    return this.cache.get(name);
  }
}
