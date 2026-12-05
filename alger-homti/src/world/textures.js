/**
 * ALGER HOMTI — procedural texture atelier.
 *
 * Every pixel of the game's surface detail is painted here at runtime with the
 * Canvas2D API: Algiers limestone, French-colonial stucco, zellige tilework,
 * asphalt repairs, Casbah cobbles, sea foam, street murals and Arabic shop
 * signage. No image files ship with the game, which keeps the APK tiny and
 * keeps everything original at the same time.
 */

import * as THREE from 'three';
import { rng, clamp } from '../core/math.js';

const cache = new Map();
const ANISO = { value: 4 };

export function setAnisotropy(a) {
  ANISO.value = a;
  for (const tex of cache.values()) {
    tex.anisotropy = a;
    tex.needsUpdate = true;
  }
}

const get = (key, make) => {
  if (cache.has(key)) return cache.get(key);
  const tex = make();
  tex.anisotropy = ANISO.value;
  tex.colorSpace = THREE.SRGBColorSpace;
  tex.needsUpdate = true;
  cache.set(key, tex);
  return tex;
};

function canvas(size, h = size) {
  const c = document.createElement('canvas');
  c.width = size;
  c.height = h;
  return c;
}

function toTexture(c, repeatX = 1, repeatY = 1) {
  const t = new THREE.CanvasTexture(c);
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.repeat.set(repeatX, repeatY);
  t.anisotropy = ANISO.value;
  t.colorSpace = THREE.SRGBColorSpace;
  t.generateMipmaps = true;
  t.minFilter = THREE.LinearMipmapLinearFilter;
  return t;
}

/* ------------------------------------------------------------------ noise */
function noiseLayer(ctx, w, h, scale, alpha, tint = [0, 0, 0], rnd) {
  const r = rnd || Math.random;
  const img = ctx.createImageData(w, h);
  const d = img.data;
  for (let i = 0; i < w * h; i++) {
    const n = (r() - 0.5) * 255 * alpha;
    d[i * 4] = clamp(tint[0] + n, 0, 255);
    d[i * 4 + 1] = clamp(tint[1] + n, 0, 255);
    d[i * 4 + 2] = clamp(tint[2] + n, 0, 255);
    d[i * 4 + 3] = 255;
  }
  ctx.save();
  ctx.globalCompositeOperation = 'overlay';
  ctx.globalAlpha = alpha;
  ctx.putImageData(img, 0, 0);
  ctx.restore();
}

function grime(ctx, w, h, amount, rnd) {
  const r = rnd || Math.random;
  for (let i = 0; i < amount; i++) {
    const x = r() * w;
    const y = r() * h;
    const rad = 10 + r() * (w * 0.14);
    const g = ctx.createRadialGradient(x, y, 0, x, y, rad);
    const dark = r() > 0.45;
    g.addColorStop(0, dark ? 'rgba(40,34,26,0.10)' : 'rgba(255,250,235,0.07)');
    g.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.fillStyle = g;
    ctx.beginPath();
    ctx.ellipse(x, y, rad, rad * (0.5 + r()), r() * 6.28, 0, 6.28);
    ctx.fill();
  }
  // vertical rain streaks
  for (let i = 0; i < amount * 0.6; i++) {
    const x = r() * w;
    const g = ctx.createLinearGradient(x, 0, x, h);
    g.addColorStop(0, 'rgba(30,24,18,0.16)');
    g.addColorStop(0.7, 'rgba(30,24,18,0.02)');
    g.addColorStop(1, 'rgba(30,24,18,0)');
    ctx.fillStyle = g;
    ctx.fillRect(x, 0, 1 + r() * 3, h * (0.3 + r() * 0.7));
  }
}

function cracks(ctx, w, h, count, rnd, color = 'rgba(30,24,18,0.35)') {
  const r = rnd || Math.random;
  ctx.strokeStyle = color;
  for (let i = 0; i < count; i++) {
    let x = r() * w;
    let y = r() * h;
    ctx.lineWidth = 0.6 + r() * 1.5;
    ctx.beginPath();
    ctx.moveTo(x, y);
    const steps = 4 + Math.floor(r() * 7);
    for (let s = 0; s < steps; s++) {
      x += (r() - 0.5) * w * 0.14;
      y += (r() - 0.5) * h * 0.14;
      ctx.lineTo(x, y);
    }
    ctx.stroke();
  }
}

/* ------------------------------------------------------------ materials/fx */
export const textures = {
  /** Algiers limestone / tuffeau wall, warm cream. */
  limestone(seed = 1, repeat = [2, 2]) {
    const key = `limestone:${seed}`;
    return get(key, () => {
      const r = rng(seed * 977 + 11);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#e8dcc3';
      ctx.fillRect(0, 0, S, S);
      // block courses
      const rows = 8;
      const bh = S / rows;
      for (let row = 0; row < rows; row++) {
        const cols = 5 + (row % 2);
        const offset = (row % 2) * (S / cols / 2);
        for (let col = -1; col <= cols; col++) {
          const bw = S / cols;
          const x = col * bw + offset + 2;
          const y = row * bh + 2;
          const shade = 226 + r() * 22;
          ctx.fillStyle = `rgb(${shade},${shade - 10},${shade - 30})`;
          ctx.fillRect(x, y, bw - 3, bh - 3);
          ctx.strokeStyle = 'rgba(120,108,88,0.35)';
          ctx.lineWidth = 1.4;
          ctx.strokeRect(x, y, bw - 3, bh - 3);
        }
      }
      noiseLayer(ctx, S, S, 1, 0.11, [232, 222, 200], r);
      grime(ctx, S, S, 55, r);
      cracks(ctx, S, S, 7, r, 'rgba(90,78,60,0.22)');
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** French-colonial stucco, painted in the ochre/pink/teal Algiers palette. */
  stucco(seed = 1, tint = '#efe4cf', repeat = [1, 1]) {
    const key = `stucco:${seed}:${tint}`;
    return get(key, () => {
      const r = rng(seed * 131 + 7);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = tint;
      ctx.fillRect(0, 0, S, S);
      // trowel strokes
      for (let i = 0; i < 190; i++) {
        const x = r() * S;
        const y = r() * S;
        const w = 30 + r() * 160;
        ctx.fillStyle = `rgba(${r() > 0.5 ? '255,255,255' : '90,70,50'},${0.012 + r() * 0.03})`;
        ctx.beginPath();
        ctx.ellipse(x, y, w, 8 + r() * 22, (r() - 0.5) * 0.7, 0, 6.28);
        ctx.fill();
      }
      noiseLayer(ctx, S, S, 1, 0.08, [240, 230, 210], r);
      grime(ctx, S, S, 42, r);
      cracks(ctx, S, S, 4, r, 'rgba(80,66,50,0.18)');
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Casbah rubble stone for stairs and retaining walls. */
  rubble(seed = 3, repeat = [2, 2]) {
    const key = `rubble:${seed}`;
    return get(key, () => {
      const r = rng(seed * 313);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#6f6455';
      ctx.fillRect(0, 0, S, S);
      for (let i = 0; i < 240; i++) {
        const x = r() * S;
        const y = r() * S;
        const w = 18 + r() * 58;
        const h = 12 + r() * 34;
        const shade = 130 + r() * 65;
        ctx.fillStyle = `rgb(${shade},${shade - 12},${shade - 34})`;
        ctx.beginPath();
        ctx.ellipse(x, y, w / 2, h / 2, r() * 0.8, 0, 6.28);
        ctx.fill();
        ctx.strokeStyle = 'rgba(50,42,32,0.4)';
        ctx.lineWidth = 1.5;
        ctx.stroke();
      }
      noiseLayer(ctx, S, S, 1, 0.14, [110, 100, 84], r);
      grime(ctx, S, S, 40, r);
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Asphalt with patch repairs, tar snakes and faded paint. */
  asphalt(seed = 5, repeat = [8, 8]) {
    const key = 'asphalt';
    return get(key, () => {
      const r = rng(seed * 601);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#4a4b4d';
      ctx.fillRect(0, 0, S, S);
      for (let i = 0; i < 4200; i++) {
        const x = r() * S;
        const y = r() * S;
        const s = 0.6 + r() * 2.2;
        const v = 58 + r() * 50;
        ctx.fillStyle = `rgba(${v},${v},${v},${0.25 + r() * 0.5})`;
        ctx.fillRect(x, y, s, s);
      }
      // patch repairs
      for (let i = 0; i < 5; i++) {
        ctx.fillStyle = `rgba(30,30,32,${0.25 + r() * 0.25})`;
        ctx.beginPath();
        const x = r() * S;
        const y = r() * S;
        ctx.roundRect(x, y, 40 + r() * 130, 30 + r() * 90, 10);
        ctx.fill();
      }
      cracks(ctx, S, S, 12, r, 'rgba(18,18,20,0.6)');
      noiseLayer(ctx, S, S, 1, 0.1, [70, 70, 72], r);
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** City paving: neutral pale slabs — tinted per-vertex into grass/sand/stone. */
  paving(seed = 31, repeat = [1, 1]) {
    return get('paving', () => {
      const r = rng(seed);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#b9b4aa';
      ctx.fillRect(0, 0, S, S);
      const n = 6;
      const s = S / n;
      for (let i = 0; i < n; i++) {
        for (let j = 0; j < n; j++) {
          const v = 196 + r() * 34;
          ctx.fillStyle = `rgb(${v},${v - 3},${v - 10})`;
          ctx.fillRect(i * s + 2, j * s + 2, s - 4, s - 4);
        }
      }
      noiseLayer(ctx, S, S, 1, 0.1, [200, 196, 188], r);
      grime(ctx, S, S, 26, r);
      cracks(ctx, S, S, 8, r, 'rgba(120,112,100,0.22)');
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Sidewalk: big square slabs with joints. */
  sidewalk(seed = 9, repeat = [6, 6]) {
    const key = 'sidewalk';
    return get(key, () => {
      const r = rng(seed);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#8b8378';
      ctx.fillRect(0, 0, S, S);
      const n = 4;
      const s = S / n;
      for (let i = 0; i < n; i++) {
        for (let j = 0; j < n; j++) {
          const v = 150 + r() * 30;
          ctx.fillStyle = `rgb(${v},${v - 6},${v - 20})`;
          ctx.fillRect(i * s + 2, j * s + 2, s - 4, s - 4);
        }
      }
      noiseLayer(ctx, S, S, 1, 0.13, [150, 144, 132], r);
      grime(ctx, S, S, 30, r);
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Casbah cobblestone / granite sett. */
  cobble(seed = 13, repeat = [4, 4]) {
    const key = 'cobble';
    return get(key, () => {
      const r = rng(seed);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#3f3a33';
      ctx.fillRect(0, 0, S, S);
      const cols = 12;
      const cw = S / cols;
      for (let row = 0; row < cols; row++) {
        for (let col = 0; col < cols; col++) {
          const x = col * cw + (row % 2) * cw * 0.5 + 2;
          const y = row * (S / cols) + 2;
          const v = 115 + r() * 70;
          ctx.fillStyle = `rgb(${v},${v - 8},${v - 24})`;
          ctx.beginPath();
          ctx.roundRect(x, y, cw - 4, S / cols - 4, 6);
          ctx.fill();
        }
      }
      noiseLayer(ctx, S, S, 1, 0.14, [120, 112, 100], r);
      grime(ctx, S, S, 34, r);
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Zellige / geometric Islamic tilework used on the mosque and fountains. */
  zellige(seed = 17, repeat = [3, 3]) {
    const key = `zellige:${seed}`;
    return get(key, () => {
      const r = rng(seed);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#0e6d63';
      ctx.fillRect(0, 0, S, S);
      const s = S / 4;
      for (let i = 0; i < 4; i++) {
        for (let j = 0; j < 4; j++) {
          const x = i * s;
          const y = j * s;
          ctx.save();
          ctx.translate(x + s / 2, y + s / 2);
          ctx.fillStyle = ['#f4f0e4', '#0e6d63', '#1d8fb3', '#efd27a'][(i + j) % 4];
          ctx.beginPath();
          for (let k = 0; k < 8; k++) {
            const a = (k / 8) * Math.PI * 2;
            const rad = k % 2 ? s * 0.24 : s * 0.44;
            ctx.lineTo(Math.cos(a) * rad, Math.sin(a) * rad);
          }
          ctx.closePath();
          ctx.fill();
          ctx.strokeStyle = 'rgba(20,20,20,0.32)';
          ctx.lineWidth = 2;
          ctx.stroke();
          // inner star
          ctx.fillStyle = ['#efd27a', '#f4f0e4', '#0e6d63'][(i * 3 + j) % 3];
          ctx.beginPath();
          ctx.arc(0, 0, s * 0.11, 0, 6.28);
          ctx.fill();
          ctx.restore();
        }
      }
      noiseLayer(ctx, S, S, 1, 0.06, [255, 255, 255], r);
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Roof terrace: red/white checker + bitumen patches. */
  rooftop(seed = 19, repeat = [3, 3]) {
    const key = 'rooftop';
    return get(key, () => {
      const r = rng(seed);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#b8b0a2';
      ctx.fillRect(0, 0, S, S);
      const n = 8;
      const s = S / n;
      for (let i = 0; i < n; i++) {
        for (let j = 0; j < n; j++) {
          if ((i + j) % 2 === 0) {
            ctx.fillStyle = 'rgba(178,82,66,0.55)';
            ctx.fillRect(i * s, j * s, s, s);
          }
        }
      }
      for (let i = 0; i < 14; i++) {
        ctx.fillStyle = 'rgba(40,40,38,0.22)';
        ctx.beginPath();
        ctx.ellipse(r() * S, r() * S, 20 + r() * 70, 14 + r() * 40, r() * 3, 0, 6.28);
        ctx.fill();
      }
      noiseLayer(ctx, S, S, 1, 0.1, [190, 184, 172], r);
      grime(ctx, S, S, 20, r);
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Mediterranean sea: layered swell + foam. */
  sea(seed = 23, repeat = [40, 40]) {
    const key = 'sea';
    return get(key, () => {
      const r = rng(seed);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      const g = ctx.createLinearGradient(0, 0, 0, S);
      g.addColorStop(0, '#1b7fa6');
      g.addColorStop(0.5, '#2aa1bd');
      g.addColorStop(1, '#166f93');
      ctx.fillStyle = g;
      ctx.fillRect(0, 0, S, S);
      for (let i = 0; i < 700; i++) {
        const y = r() * S;
        const x = r() * S;
        const w = 20 + r() * 90;
        ctx.strokeStyle = `rgba(255,255,255,${0.03 + r() * 0.13})`;
        ctx.lineWidth = 1 + r() * 2.5;
        ctx.beginPath();
        ctx.moveTo(x, y);
        ctx.quadraticCurveTo(x + w / 2, y - 4 - r() * 6, x + w, y);
        ctx.stroke();
      }
      noiseLayer(ctx, S, S, 1, 0.07, [40, 140, 170], r);
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Sand / dry earth for the Maqam plaza edges and building sites. */
  sand(seed = 29, repeat = [6, 6]) {
    const key = 'sand';
    return get(key, () => {
      const r = rng(seed);
      const S = 512;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      ctx.fillStyle = '#cbb491';
      ctx.fillRect(0, 0, S, S);
      for (let i = 0; i < 3000; i++) {
        const v = 180 + r() * 60;
        ctx.fillStyle = `rgba(${v},${v - 18},${v - 46},${0.2 + r() * 0.4})`;
        ctx.fillRect(r() * S, r() * S, 1 + r() * 2, 1 + r() * 2);
      }
      for (let i = 0; i < 30; i++) {
        ctx.strokeStyle = `rgba(150,128,96,${0.08 + r() * 0.1})`;
        ctx.lineWidth = 1 + r() * 2;
        ctx.beginPath();
        const y = r() * S;
        ctx.moveTo(0, y);
        ctx.bezierCurveTo(S * 0.3, y + (r() - 0.5) * 60, S * 0.7, y + (r() - 0.5) * 60, S, y + (r() - 0.5) * 20);
        ctx.stroke();
      }
      noiseLayer(ctx, S, S, 1, 0.1, [200, 178, 146], r);
      return toTexture(c, repeat[0], repeat[1]);
    });
  },

  /** Crude but convincing palm frond alpha card. */
  palmFrond(seed = 31) {
    const key = 'palmFrond';
    return get(key, () => {
      const S = 256;
      const c = canvas(S, S);
      const ctx = c.getContext('2d');
      ctx.clearRect(0, 0, S, S);
      const cx = S / 2;
      const r = rng(seed);
      ctx.strokeStyle = '#3c6b2a';
      ctx.lineCap = 'round';
      ctx.lineWidth = 4;
      ctx.beginPath();
      ctx.moveTo(cx, S);
      ctx.quadraticCurveTo(cx + 10, S * 0.5, cx, 6);
      ctx.stroke();
      for (let i = 0; i < 34; i++) {
        const t = i / 34;
        const y = S - t * (S - 10);
        const spread = 46 * (1 - t * 0.25);
        const shade = 60 + r() * 50;
        ctx.strokeStyle = `rgb(${shade * 0.7},${shade + 40},${shade * 0.6})`;
        ctx.lineWidth = 2.4;
        [-1, 1].forEach((dir) => {
          ctx.beginPath();
          ctx.moveTo(cx, y);
          ctx.quadraticCurveTo(cx + dir * spread * 0.6, y - 12, cx + dir * spread, y + 6);
          ctx.stroke();
        });
      }
      const t = new THREE.CanvasTexture(c);
      t.colorSpace = THREE.SRGBColorSpace;
      return t;
    });
  },

  /** Leaf cluster card for the ficus / plane trees. */
  leafCard(seed = 37) {
    const key = 'leafCard';
    return get(key, () => {
      const S = 256;
      const c = canvas(S, S);
      const ctx = c.getContext('2d');
      ctx.clearRect(0, 0, S, S);
      const r = rng(seed);
      for (let i = 0; i < 120; i++) {
        const a = r() * 6.28;
        const rad = r() * S * 0.45;
        const x = S / 2 + Math.cos(a) * rad;
        const y = S / 2 + Math.sin(a) * rad * 0.9;
        const g = 70 + r() * 80;
        ctx.fillStyle = `rgba(${g * 0.45},${g + 30},${g * 0.4},${0.65 + r() * 0.35})`;
        ctx.beginPath();
        ctx.ellipse(x, y, 8 + r() * 12, 5 + r() * 8, r() * 3, 0, 6.28);
        ctx.fill();
      }
      const t = new THREE.CanvasTexture(c);
      t.colorSpace = THREE.SRGBColorSpace;
      return t;
    });
  },

  /** Soft radial sprite for smoke, fire, dust and glows. */
  sprite(kind = 'smoke') {
    const key = `sprite:${kind}`;
    return get(key, () => {
      const S = 128;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      const g = ctx.createRadialGradient(S / 2, S / 2, 0, S / 2, S / 2, S / 2);
      if (kind === 'smoke') {
        g.addColorStop(0, 'rgba(255,255,255,0.9)');
        g.addColorStop(0.35, 'rgba(230,230,230,0.5)');
        g.addColorStop(1, 'rgba(200,200,200,0)');
      } else if (kind === 'fire') {
        g.addColorStop(0, 'rgba(255,250,220,1)');
        g.addColorStop(0.3, 'rgba(255,190,80,0.85)');
        g.addColorStop(0.65, 'rgba(255,90,30,0.35)');
        g.addColorStop(1, 'rgba(255,60,0,0)');
      } else if (kind === 'spark') {
        g.addColorStop(0, 'rgba(255,255,255,1)');
        g.addColorStop(0.25, 'rgba(140,255,200,0.9)');
        g.addColorStop(1, 'rgba(0,200,120,0)');
      } else {
        g.addColorStop(0, 'rgba(255,255,255,0.95)');
        g.addColorStop(1, 'rgba(255,255,255,0)');
      }
      ctx.fillStyle = g;
      ctx.fillRect(0, 0, S, S);
      const t = new THREE.CanvasTexture(c);
      t.colorSpace = THREE.SRGBColorSpace;
      return t;
    });
  },

  /** Night window glow used on facades at dusk. */
  windowGlow(seed = 41) {
    const key = 'windowGlow';
    return get(key, () => {
      const S = 128;
      const c = canvas(S);
      const ctx = c.getContext('2d');
      const g = ctx.createRadialGradient(S / 2, S / 2, 0, S / 2, S / 2, S / 2);
      g.addColorStop(0, 'rgba(255,226,168,0.95)');
      g.addColorStop(0.5, 'rgba(255,200,120,0.45)');
      g.addColorStop(1, 'rgba(255,180,90,0)');
      ctx.fillStyle = g;
      ctx.fillRect(0, 0, S, S);
      const t = new THREE.CanvasTexture(c);
      t.colorSpace = THREE.SRGBColorSpace;
      return t;
    });
  },

  /** White puffy cloud alpha for the sky dome. */
  cloud(seed = 43) {
    const key = 'cloud';
    return get(key, () => {
      const S = 256;
      const c = canvas(S, S);
      const ctx = c.getContext('2d');
      const r = rng(seed);
      for (let i = 0; i < 26; i++) {
        const x = S * (0.2 + r() * 0.6);
        const y = S * (0.45 + r() * 0.22);
        const rad = S * (0.1 + r() * 0.16);
        const g = ctx.createRadialGradient(x, y, 0, x, y, rad);
        g.addColorStop(0, 'rgba(255,255,255,0.55)');
        g.addColorStop(1, 'rgba(255,255,255,0)');
        ctx.fillStyle = g;
        ctx.beginPath();
        ctx.arc(x, y, rad, 0, 6.28);
        ctx.fill();
      }
      const t = new THREE.CanvasTexture(c);
      t.colorSpace = THREE.SRGBColorSpace;
      return t;
    });
  },
};

/* =================================================================== signs */

const SHOP_SIGNS = [
  ['مقهى الفلاح', 'CAFÉ EL FELLAH', '#0e5c3a', '#f7e6b6'],
  ['بقالة الحاج عمر', 'ÉPICERIE OMAR', '#8e1b2c', '#ffe9c9'],
  ['مخبزة باب الوادي', 'BOULANGERIE', '#1b3d6b', '#ffeec2'],
  ['جزارة الكدية', 'BOUCHERIE', '#6b1414', '#ffe3c4'],
  ['صيدلية النور', 'PHARMACIE', '#0a4b3a', '#e9fff4'],
  ['مطعم القصبة', 'RESTAURANT CASBAH', '#7a3d0c', '#ffe7b8'],
  ['بريد الجزائر', 'ALGÉRIE POSTE', '#f2c400', '#12324f'],
  ['اتصالات الجزائر', 'ALGÉRIE TÉLÉCOM', '#0b6fb8', '#ffffff'],
  ['موبيليس', 'MOBILIS', '#0a9d4f', '#ffffff'],
  ['حلويات حمود بوعلام', 'HAMOUD BOUALEM', '#7d1c52', '#ffe7f4'],
  ['قهوة شعبي', 'CAFÉ POPULAIRE', '#1d5c4a', '#f4e4b8'],
  ['سوق الفلاح', 'MARCHÉ EL FELLAH', '#c1571a', '#fff3d0'],
  ['مدرسة القرآن', 'ÉCOLE CORANIQUE', '#123f2e', '#f3e6bd'],
  ['ميكانيك ورشة', 'GARAGE MÉCANIQUE', '#2f3a46', '#ffd45e'],
  ['خياطة رجالية', 'TAILLEUR', '#4a2a5c', '#ffe6c6'],
  ['عصير و فواكه', 'JUS & FRUITS', '#0f7a52', '#fff4c9'],
];

/** Arabic/French shop fascia, painted with normal + emissive variants. */
export function shopSign(index = 0) {
  const [ar, fr, bg, fg] = SHOP_SIGNS[index % SHOP_SIGNS.length];
  const key = `sign:${index}`;
  return get(key, () => {
    const W = 512;
    const H = 128;
    const c = canvas(W, H);
    const ctx = c.getContext('2d');
    ctx.fillStyle = bg;
    ctx.fillRect(0, 0, W, H);
    const g = ctx.createLinearGradient(0, 0, 0, H);
    g.addColorStop(0, 'rgba(255,255,255,0.22)');
    g.addColorStop(0.5, 'rgba(255,255,255,0.03)');
    g.addColorStop(1, 'rgba(0,0,0,0.25)');
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, W, H);
    ctx.strokeStyle = fg;
    ctx.lineWidth = 4;
    ctx.strokeRect(7, 7, W - 14, H - 14);
    ctx.fillStyle = fg;
    ctx.textAlign = 'center';
    ctx.direction = 'rtl';
    ctx.font = '700 44px "PlexArabic", "Segoe UI", sans-serif';
    ctx.fillText(ar, W / 2, 62);
    ctx.font = '400 19px "Anton", "PlexArabic", sans-serif';
    ctx.direction = 'ltr';
    ctx.globalAlpha = 0.85;
    ctx.fillText(fr, W / 2, 96);
    noiseLayer(ctx, W, H, 1, 0.05, [255, 255, 255], rng(index + 3));
    return toTexture(c, 1, 1);
  });
}

export const SIGN_COUNT = SHOP_SIGNS.length;

/* ============================================================ street murals */

const MURAL_TEXTS = ['ALGER HOMTI', 'باب الوادي', 'EL DJAZAIR', 'قصبة ١٥١٦', 'مقام الشهيد', 'DZ PRIDE', 'شارع الحرية', 'THUG LIFE 16'];

/**
 * Big painted wall: layered spray tags, stencil face, Arabic calligraphy and
 * a drippy stencil headline. These read like real Algiers street walls.
 */
export function mural(seed = 1) {
  const key = `mural:${seed}`;
  return get(key, () => {
    const W = 1024;
    const H = 512;
    const c = canvas(W, H);
    const ctx = c.getContext('2d');
    const r = rng(seed * 877 + 5);
    const g = ctx.createLinearGradient(0, 0, W, H);
    g.addColorStop(0, ['#e8dcc3', '#dfd2b6', '#efe6d2'][Math.floor(r() * 3)]);
    g.addColorStop(1, ['#d8c8a8', '#e5d8bd'][Math.floor(r() * 2)]);
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, W, H);
    // painted band
    ctx.fillStyle = ['#0f5c46', '#1c3f6e', '#7c1f2b', '#c96a1b'][Math.floor(r() * 4)];
    ctx.fillRect(0, H * (0.62 + r() * 0.1), W, H * 0.16);
    // spray splats
    for (let i = 0; i < 60; i++) {
      const x = r() * W;
      const y = r() * H;
      const rad = 6 + r() * 90;
      const gg = ctx.createRadialGradient(x, y, 0, x, y, rad);
      const col = ['255,80,120', '80,220,255', '255,220,70', '120,255,150', '255,140,40'][Math.floor(r() * 5)];
      gg.addColorStop(0, `rgba(${col},${0.1 + r() * 0.26})`);
      gg.addColorStop(1, `rgba(${col},0)`);
      ctx.fillStyle = gg;
      ctx.beginPath();
      ctx.arc(x, y, rad, 0, 6.28);
      ctx.fill();
    }
    // bubble tags
    for (let i = 0; i < 3; i++) {
      const x = W * (0.1 + r() * 0.7);
      const y = H * (0.25 + r() * 0.4);
      const size = 40 + r() * 70;
      ctx.save();
      ctx.translate(x, y);
      ctx.rotate((r() - 0.5) * 0.35);
      ctx.font = `700 ${size}px "Anton", Impact, sans-serif`;
      ctx.textAlign = 'center';
      ctx.lineWidth = size * 0.16;
      ctx.strokeStyle = 'rgba(10,10,12,0.85)';
      ctx.fillStyle = ['#ff4d7e', '#4de0ff', '#ffe14d', '#7dffa8'][Math.floor(r() * 4)];
      const tag = ['DZ', '16', 'CASBAH', 'BEO', 'ALGER', 'HOMTI'][Math.floor(r() * 6)];
      ctx.strokeText(tag, 0, 0);
      ctx.fillText(tag, 0, 0);
      ctx.restore();
    }
    // Arabic stencil line
    ctx.save();
    ctx.direction = 'rtl';
    ctx.font = '700 84px "PlexArabic", sans-serif';
    ctx.textAlign = 'center';
    ctx.fillStyle = 'rgba(248,244,232,0.92)';
    ctx.shadowColor = 'rgba(0,0,0,0.5)';
    ctx.shadowBlur = 12;
    ctx.fillText(MURAL_TEXTS[Math.floor(r() * MURAL_TEXTS.length)], W / 2, H * 0.72, W * 0.9);
    ctx.restore();
    // drips
    ctx.fillStyle = 'rgba(248,244,232,0.5)';
    for (let i = 0; i < 16; i++) {
      const x = r() * W;
      const y = H * 0.7;
      ctx.fillRect(x, y, 2 + r() * 3, 20 + r() * 90);
    }
    // stencil face silhouette
    if (r() > 0.45) {
      ctx.save();
      ctx.translate(W * (0.15 + r() * 0.7), H * 0.38);
      ctx.fillStyle = 'rgba(20,22,26,0.8)';
      ctx.beginPath();
      ctx.ellipse(0, 0, 52, 68, 0, 0, 6.28);
      ctx.fill();
      ctx.fillRect(-58, 44, 116, 90);
      ctx.fillStyle = 'rgba(255,255,255,0.75)';
      ctx.fillRect(-30, -10, 20, 7);
      ctx.fillRect(12, -10, 20, 7);
      ctx.restore();
    }
    grime(ctx, W, H, 40, r);
    return toTexture(c, 1, 1);
  });
}

/* ================================================================= facades */

const FACADE_PALETTES = [
  ['#f2e6cd', '#e9d9b8'],
  ['#e9d3b0', '#dfc49b'],
  ['#dfe6dd', '#cdd8ce'],
  ['#f0cfae', '#e8bd97'],
  ['#e7dfd2', '#d9cfbe'],
  ['#c9d8d3', '#b9cbc5'],
  ['#f4e2b8', '#ead1a1'],
  ['#e6c9c0', '#d9b4aa'],
];

const SHUTTER_COLORS = ['#1c4d6b', '#2f6b3f', '#7c2a24', '#2b4f76', '#3e6b5c', '#8a5a24'];

/**
 * One whole façade slab: plaster + window grid with shutters, French balconies,
 * AC units, awning stripes, drainpipes, satellite dishes and street grime.
 * Baked into a texture so a 12-storey block is a single quad.
 */
export function facade(seed = 1, opts = {}) {
  const floors = opts.floors || 5;
  const bays = opts.bays || 4;
  const key = `facade:${seed}:${floors}:${bays}:${opts.mural ? 1 : 0}`;
  return get(key, () => {
    const W = 512;
    const H = Math.min(1024, Math.round((floors / bays) * 512));
    const c = canvas(W, H);
    const ctx = c.getContext('2d');
    const r = rng(seed * 7919 + 13);
    const pal = FACADE_PALETTES[Math.floor(r() * FACADE_PALETTES.length)];
    const g = ctx.createLinearGradient(0, 0, 0, H);
    g.addColorStop(0, pal[0]);
    g.addColorStop(1, pal[1]);
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, W, H);
    noiseLayer(ctx, W, H, 1, 0.07, [235, 226, 208], r);

    const storeyH = H / floors;
    const bayW = W / bays;
    const shutter = SHUTTER_COLORS[Math.floor(r() * SHUTTER_COLORS.length)];

    // ground floor: shopfronts / doors
    const groundH = storeyH;
    ctx.fillStyle = 'rgba(60,50,42,0.35)';
    ctx.fillRect(0, H - groundH, W, 3);
    for (let b = 0; b < bays; b++) {
      const x = b * bayW + bayW * 0.1;
      const w = bayW * 0.8;
      const isShop = r() > 0.25;
      if (isShop) {
        const sg = ctx.createLinearGradient(0, H - groundH * 0.85, 0, H);
        sg.addColorStop(0, 'rgba(30,40,48,0.92)');
        sg.addColorStop(1, 'rgba(12,16,20,0.96)');
        ctx.fillStyle = sg;
        ctx.fillRect(x, H - groundH * 0.86, w, groundH * 0.86);
        // interior light
        if (r() > 0.4) {
          const lg = ctx.createRadialGradient(x + w / 2, H - groundH * 0.45, 2, x + w / 2, H - groundH * 0.45, w * 0.6);
          lg.addColorStop(0, 'rgba(255,220,150,0.5)');
          lg.addColorStop(1, 'rgba(255,200,120,0)');
          ctx.fillStyle = lg;
          ctx.fillRect(x, H - groundH * 0.86, w, groundH * 0.86);
        }
        // awning
        const aw = Math.floor(r() * 4);
        const awnCols = [['#a8223a', '#f3e6cf'], ['#14503c', '#f6ecd4'], ['#1c3f6e', '#f4e8cf'], ['#c96a1b', '#fbeeda']];
        for (let i = 0; i < 8; i++) {
          ctx.fillStyle = awnCols[aw][i % 2];
          ctx.fillRect(x - 6 + (i * (w + 12)) / 8, H - groundH * 0.95, (w + 12) / 8, groundH * 0.13);
        }
      } else {
        // arched wooden door
        ctx.fillStyle = '#5b3a22';
        ctx.beginPath();
        ctx.roundRect(x + w * 0.15, H - groundH * 0.8, w * 0.7, groundH * 0.8, [w * 0.35, w * 0.35, 0, 0]);
        ctx.fill();
        ctx.strokeStyle = 'rgba(30,20,12,0.6)';
        ctx.lineWidth = 3;
        ctx.stroke();
      }
    }

    // upper floors
    for (let f = 1; f < floors; f++) {
      const y = H - (f + 1) * storeyH;
      // floor band / cornice
      ctx.fillStyle = 'rgba(255,255,255,0.22)';
      ctx.fillRect(0, y + storeyH - 8, W, 5);
      ctx.fillStyle = 'rgba(70,58,44,0.12)';
      ctx.fillRect(0, y + storeyH - 3, W, 3);

      for (let b = 0; b < bays; b++) {
        const bx = b * bayW + bayW * 0.22;
        const bw = bayW * 0.56;
        const wh = storeyH * 0.56;
        const wy = y + storeyH * 0.2;

        // stone surround
        ctx.fillStyle = 'rgba(255,255,255,0.4)';
        ctx.fillRect(bx - 5, wy - 5, bw + 10, wh + 10);
        // glass
        const lit = r() < 0.28;
        const glass = ctx.createLinearGradient(bx, wy, bx + bw, wy + wh);
        if (lit) {
          glass.addColorStop(0, 'rgba(255,226,170,0.95)');
          glass.addColorStop(1, 'rgba(255,190,110,0.75)');
        } else {
          glass.addColorStop(0, 'rgba(40,54,62,0.95)');
          glass.addColorStop(0.5, 'rgba(70,92,102,0.85)');
          glass.addColorStop(1, 'rgba(28,38,44,0.95)');
        }
        ctx.fillStyle = glass;
        ctx.fillRect(bx, wy, bw, wh);
        // mullions
        ctx.strokeStyle = 'rgba(240,236,224,0.75)';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(bx + bw / 2, wy);
        ctx.lineTo(bx + bw / 2, wy + wh);
        ctx.moveTo(bx, wy + wh * 0.45);
        ctx.lineTo(bx + bw, wy + wh * 0.45);
        ctx.stroke();

        // shutters
        const sh = r();
        if (sh < 0.55) {
          ctx.fillStyle = shutter;
          const sw = bw * 0.28;
          ctx.fillRect(bx - sw - 3, wy, sw, wh);
          ctx.fillRect(bx + bw + 3, wy, sw, wh);
          ctx.strokeStyle = 'rgba(0,0,0,0.28)';
          ctx.lineWidth = 1;
          for (let k = 1; k < 6; k++) {
            const yy = wy + (wh * k) / 6;
            ctx.beginPath();
            ctx.moveTo(bx - sw - 3, yy);
            ctx.lineTo(bx - 3, yy);
            ctx.moveTo(bx + bw + 3, yy);
            ctx.lineTo(bx + bw + sw + 3, yy);
            ctx.stroke();
          }
        }
        // French balcony railing
        if (sh > 0.3) {
          ctx.strokeStyle = 'rgba(24,26,28,0.75)';
          ctx.lineWidth = 1.6;
          const ry = wy + wh - 4;
          ctx.beginPath();
          ctx.moveTo(bx - 8, ry);
          ctx.lineTo(bx + bw + 8, ry);
          ctx.stroke();
          for (let k = 0; k <= 12; k++) {
            const xx = bx - 8 + ((bw + 16) * k) / 12;
            ctx.beginPath();
            ctx.moveTo(xx, ry);
            ctx.lineTo(xx, ry - wh * 0.32);
            ctx.stroke();
          }
        }
        // AC unit
        if (r() < 0.22) {
          const ax = bx + bw * 0.6;
          const ay = wy + wh * 0.62;
          ctx.fillStyle = '#dcd8cf';
          ctx.fillRect(ax, ay, 30, 22);
          ctx.fillStyle = 'rgba(60,60,60,0.5)';
          ctx.fillRect(ax + 3, ay + 3, 24, 16);
          ctx.fillStyle = 'rgba(0,0,0,0.18)';
          ctx.fillRect(ax, ay + 22, 30, 14);
        }
        // laundry line
        if (r() < 0.1) {
          ctx.strokeStyle = 'rgba(60,60,60,0.5)';
          ctx.lineWidth = 1;
          ctx.beginPath();
          ctx.moveTo(bx, wy + 4);
          ctx.quadraticCurveTo(bx + bw / 2, wy + 16, bx + bw, wy + 4);
          ctx.stroke();
          ['#e0574c', '#f2f0e8', '#4c74e0', '#f3d34c'].forEach((col, k) => {
            ctx.fillStyle = col;
            ctx.fillRect(bx + 6 + k * (bw / 5), wy + 8 + Math.sin(k) * 3, 10, 14);
          });
        }
      }
    }
    // rooftop parapet
    ctx.fillStyle = 'rgba(255,255,255,0.3)';
    ctx.fillRect(0, 0, W, 10);
    // drainpipes
    ctx.fillStyle = 'rgba(120,110,96,0.55)';
    for (let i = 0; i < Math.floor(1 + r() * 2); i++) {
      ctx.fillRect(r() * W, 0, 5, H);
    }
    grime(ctx, W, H, 60, r);
    cracks(ctx, W, H, 5, r, 'rgba(80,66,50,0.16)');
    return toTexture(c, 1, 1);
  });
}

/** Balcony-wrapped corner shophouse façade variant: more ornate, arcaded. */
export function arcadeFacade(seed = 2) {
  const key = `arcade:${seed}`;
  return get(key, () => {
    const W = 512;
    const H = 512;
    const c = canvas(W, H);
    const ctx = c.getContext('2d');
    const r = rng(seed * 991);
    ctx.fillStyle = '#efe0c2';
    ctx.fillRect(0, 0, W, H);
    noiseLayer(ctx, W, H, 1, 0.07, [240, 228, 208], r);
    // arcade arches
    const n = 4;
    const bw = W / n;
    for (let i = 0; i < n; i++) {
      const x = i * bw;
      ctx.fillStyle = '#2a2118';
      ctx.beginPath();
      ctx.moveTo(x + 12, H);
      ctx.lineTo(x + 12, H * 0.55);
      ctx.quadraticCurveTo(x + bw / 2, H * 0.28, x + bw - 12, H * 0.55);
      ctx.lineTo(x + bw - 12, H);
      ctx.fill();
      ctx.strokeStyle = 'rgba(255,255,255,0.5)';
      ctx.lineWidth = 6;
      ctx.stroke();
      // arch tile detail
      ctx.fillStyle = 'rgba(20,110,100,0.75)';
      for (let k = 0; k < 9; k++) {
        const a = Math.PI + (k / 8) * Math.PI;
        ctx.beginPath();
        ctx.arc(x + bw / 2, H * 0.55, bw * 0.36, a - 0.08, a + 0.08);
        ctx.lineWidth = 10;
        ctx.strokeStyle = k % 2 ? 'rgba(240,224,180,0.7)' : 'rgba(16,100,92,0.8)';
        ctx.stroke();
      }
    }
    // upper windows
    for (let f = 0; f < 2; f++) {
      for (let i = 0; i < 4; i++) {
        const x = i * bw + bw * 0.24;
        const y = 34 + f * 96;
        ctx.fillStyle = 'rgba(36,50,58,0.9)';
        ctx.fillRect(x, y, bw * 0.52, 62);
        ctx.strokeStyle = 'rgba(250,244,232,0.8)';
        ctx.lineWidth = 3;
        ctx.strokeRect(x, y, bw * 0.52, 62);
        // wrought-iron balcony
        ctx.strokeStyle = 'rgba(24,26,28,0.8)';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(x - 8, y + 62);
        ctx.lineTo(x + bw * 0.52 + 8, y + 62);
        ctx.stroke();
        for (let k = 0; k <= 10; k++) {
          const xx = x - 8 + ((bw * 0.52 + 16) * k) / 10;
          ctx.beginPath();
          ctx.moveTo(xx, y + 62);
          ctx.lineTo(xx, y + 40);
          ctx.stroke();
        }
      }
    }
    grime(ctx, W, H, 50, r);
    return toTexture(c, 1, 1);
  });
}

/** The white-and-green Algiers mosque façade with horseshoe arch entry. */
export function mosqueFacade() {
  return get('mosqueFacade', () => {
    const W = 512;
    const H = 512;
    const c = canvas(W, H);
    const ctx = c.getContext('2d');
    const r = rng(4242);
    ctx.fillStyle = '#f4efe2';
    ctx.fillRect(0, 0, W, H);
    noiseLayer(ctx, W, H, 1, 0.05, [250, 246, 238], r);
    // zellige dado
    const z = textures.zellige(17, [1, 1]).image;
    ctx.save();
    ctx.globalAlpha = 0.9;
    ctx.drawImage(z, 0, H * 0.72, W, H * 0.28);
    ctx.restore();
    // great horseshoe arch
    ctx.fillStyle = '#0b5b4d';
    ctx.beginPath();
    ctx.moveTo(W * 0.3, H * 0.78);
    ctx.bezierCurveTo(W * 0.28, H * 0.42, W * 0.44, H * 0.3, W * 0.5, H * 0.26);
    ctx.bezierCurveTo(W * 0.56, H * 0.3, W * 0.72, H * 0.42, W * 0.7, H * 0.78);
    ctx.fill();
    ctx.strokeStyle = '#e9d8a6';
    ctx.lineWidth = 10;
    ctx.stroke();
    // inner arch void
    ctx.fillStyle = '#12241f';
    ctx.beginPath();
    ctx.moveTo(W * 0.34, H * 0.8);
    ctx.bezierCurveTo(W * 0.33, H * 0.46, W * 0.45, H * 0.35, W * 0.5, H * 0.32);
    ctx.bezierCurveTo(W * 0.55, H * 0.35, W * 0.67, H * 0.46, W * 0.66, H * 0.8);
    ctx.fill();
    // calligraphy band
    ctx.fillStyle = '#e9d8a6';
    ctx.font = '700 34px "PlexArabic", sans-serif';
    ctx.textAlign = 'center';
    ctx.direction = 'rtl';
    ctx.fillText('بسم الله الرحمن الرحيم', W / 2, H * 0.16);
    ctx.font = '600 20px "PlexArabic", sans-serif';
    ctx.fillText('جامع المرابطين', W / 2, H * 0.22);
    grime(ctx, W, H, 20, r);
    return toTexture(c, 1, 1);
  });
}

/** Wrought-iron balustrade alpha texture (used on real 3D balconies). */
export function railing() {
  return get('railing', () => {
    const W = 256;
    const H = 128;
    const c = canvas(W, H);
    const ctx = c.getContext('2d');
    ctx.clearRect(0, 0, W, H);
    ctx.strokeStyle = '#1b1d1f';
    ctx.lineWidth = 6;
    ctx.beginPath();
    ctx.moveTo(0, H - 5);
    ctx.lineTo(W, H - 5);
    ctx.moveTo(0, 8);
    ctx.lineTo(W, 8);
    ctx.stroke();
    ctx.lineWidth = 3;
    for (let i = 0; i < 16; i++) {
      const x = (i / 15) * (W - 8) + 4;
      ctx.beginPath();
      ctx.moveTo(x, 8);
      ctx.lineTo(x, H - 5);
      ctx.stroke();
      ctx.beginPath();
      ctx.arc(x + 8, H / 2, 7, 0, 6.28);
      ctx.stroke();
    }
    const t = new THREE.CanvasTexture(c);
    t.colorSpace = THREE.SRGBColorSpace;
    return t;
  });
}

/** Dense hedge/foliage used on the Maqam lawns. */
export function hedge() {
  return get('hedge', () => {
    const S = 256;
    const c = canvas(S);
    const ctx = c.getContext('2d');
    ctx.fillStyle = '#24491f';
    ctx.fillRect(0, 0, S, S);
    const r = rng(88);
    for (let i = 0; i < 900; i++) {
      const g = 60 + r() * 90;
      ctx.fillStyle = `rgba(${g * 0.5},${g + 30},${g * 0.4},${0.5 + r() * 0.5})`;
      ctx.beginPath();
      ctx.ellipse(r() * S, r() * S, 3 + r() * 6, 2 + r() * 4, r() * 3, 0, 6.28);
      ctx.fill();
    }
    return toTexture(c, 4, 4);
  });
}

/** Warm interior card seen through café windows. */
export function cafeInterior() {
  return get('cafeInterior', () => {
    const W = 512;
    const H = 256;
    const c = canvas(W, H);
    const ctx = c.getContext('2d');
    const g = ctx.createLinearGradient(0, 0, 0, H);
    g.addColorStop(0, '#3a2415');
    g.addColorStop(0.5, '#6b4426');
    g.addColorStop(1, '#2a1a10');
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, W, H);
    const r = rng(919);
    // hanging bulbs
    for (let i = 0; i < 6; i++) {
      const x = 30 + i * 80;
      const rad = 42;
      const gg = ctx.createRadialGradient(x, 60, 0, x, 60, rad);
      gg.addColorStop(0, 'rgba(255,214,140,0.95)');
      gg.addColorStop(1, 'rgba(255,190,110,0)');
      ctx.fillStyle = gg;
      ctx.beginPath();
      ctx.arc(x, 60, rad, 0, 6.28);
      ctx.fill();
    }
    // tables / chairs silhouettes
    ctx.fillStyle = 'rgba(12,8,5,0.8)';
    for (let i = 0; i < 7; i++) {
      const x = r() * W;
      const y = H * 0.62 + r() * 40;
      ctx.fillRect(x, y, 46, 8);
      ctx.fillRect(x + 8, y + 8, 6, 46);
      ctx.fillRect(x + 32, y + 8, 6, 46);
    }
    // mirror / posters
    ctx.fillStyle = 'rgba(230,220,190,0.18)';
    ctx.fillRect(W * 0.62, 20, 90, 60);
    return toTexture(c, 1, 1);
  });
}

/** Mosaic pavement in front of the Maqam — pale stone with dark inlay. */
export function plazaMosaic() {
  return get('plazaMosaic', () => {
    const S = 512;
    const c = canvas(S);
    const ctx = c.getContext('2d');
    ctx.fillStyle = '#d9cfb6';
    ctx.fillRect(0, 0, S, S);
    const r = rng(77);
    const n = 8;
    const s = S / n;
    for (let i = 0; i < n; i++) {
      for (let j = 0; j < n; j++) {
        const v = 200 + r() * 24;
        ctx.fillStyle = `rgb(${v},${v - 10},${v - 30})`;
        ctx.fillRect(i * s + 2, j * s + 2, s - 4, s - 4);
      }
    }
    ctx.strokeStyle = 'rgba(60,70,66,0.5)';
    ctx.lineWidth = 8;
    ctx.strokeRect(s * 2, s * 2, s * 4, s * 4);
    ctx.strokeStyle = 'rgba(20,110,100,0.55)';
    ctx.lineWidth = 3;
    ctx.beginPath();
    ctx.arc(S / 2, S / 2, s * 1.4, 0, 6.28);
    ctx.stroke();
    noiseLayer(ctx, S, S, 1, 0.07, [220, 210, 190], r);
    grime(ctx, S, S, 18, r);
    return toTexture(c, 4, 4);
  });
}

/* Late binding: kit.js accesses these through the `textures` object. */
Object.assign(textures, {
  railing,
  hedge,
  cafeInterior,
  plazaMosaic,
  mosqueFacade,
  arcadeFacade,
  facade,
  mural,
  shopSign,
});

export function disposeTextures() {
  for (const t of cache.values()) t.dispose();
  cache.clear();
}
