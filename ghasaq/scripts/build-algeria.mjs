// The Algerian quarter, first stage: the Martyrs' Memorial (مقام الشهيد) on its esplanade, drawn in code
// so the map carries only self-made art. Output: public/models/buildings/maqam.glb + a buildings.json row.
import { Document } from '@gltf-transform/core';
import { sharp, OUT, fs, ktxDocument } from './lib.mjs';
import { finish, writeOut } from './build-buildings.mjs';

const only = process.argv.slice(2);
if (only.length && !only.includes('maqam')) process.exit(0);

/* ------------------------------------------------------------------ textures */
const px = (w, h, body) => Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}">${body}</svg>`);
async function grain(size, amount, blur) {
  const buf = Buffer.alloc(size * size * 4); for (let i = 0; i < size * size; i++) { const v = 128 + (Math.random() - 0.5) * 255 * amount; buf[i * 4] = buf[i * 4 + 1] = buf[i * 4 + 2] = v; buf[i * 4 + 3] = 255; }
  return sharp(buf, { raw: { width: size, height: size, channels: 4 } }).blur(blur).png().toBuffer();
}
const warped = (w, h, cells) => Array.from({ length: cells }, (_, i) => {
  const x = (i * 137) % w, y = (i * 211) % h, r = 16 + (i * 37) % (w / 5), s = 0.4 + (i % 5) * 0.16;
  return `<ellipse cx="${x}" cy="${y}" rx="${r}" ry="${r * s}" fill="#c9c4ba" opacity="${0.12 + (i % 4) * 0.06}"/>`;
}).join('');

const TEX = {
  // precast concrete of the three leaves: pale, streaked by rain, with faint form-work joints
  maqam_concrete: [512, `<rect width="512" height="512" fill="#dfdbd2"/>${warped(512, 512, 46)}
    <g stroke="#cbc6bc" stroke-width="2" opacity="0.55">${Array.from({ length: 12 }, (_, i) => `<line x1="${(i * 83) % 512}" y1="0" x2="${(i * 83) % 512 + 40}" y2="512"/>`).join('')}</g>
    <g stroke="#bdb8ae" stroke-width="3" opacity="0.5">${Array.from({ length: 7 }, (_, i) => `<line x1="0" y1="${i * 73 + 20}" x2="512" y2="${i * 73 + 22}"/>`).join('')}</g>
    <g opacity="0.35">${Array.from({ length: 14 }, (_, i) => `<rect x="${(i * 149) % 512}" y="${(i * 97) % 512}" width="6" height="6" fill="#a9a49a"/>`).join('')}</g>`],
  // the esplanade: big pale stone slabs
  maqam_stone: [512, `<rect width="512" height="512" fill="#d3ccbd"/>
    <g>${Array.from({ length: 8 }, (_, i) => Array.from({ length: 8 }, (_, k) => `<rect x="${i * 64 + (k % 2) * 6}" y="${k * 64}" width="58" height="62" fill="${['#d9d2c3', '#cdc6b6', '#dcd5c6', '#c9c2b2'][(i * 3 + k) % 4]}"/>`).join('')).join('')}</g>
    ${warped(512, 512, 26)}
    <g stroke="#b8b1a1" stroke-width="2" opacity="0.7">${Array.from({ length: 9 }, (_, i) => `<line x1="0" y1="${i * 64}" x2="512" y2="${i * 64}"/>`).join('')}</g>`],
  // the eternal flame: a hot core that fades to a red edge
  maqam_flame: [128, `<radialGradient id="f" cx="50%" cy="74%" r="62%"><stop offset="0" stop-color="#fffbe8"/><stop offset="0.32" stop-color="#ffd166"/><stop offset="0.62" stop-color="#f0812a"/><stop offset="1" stop-color="#b12c17"/></radialGradient>
    <rect width="128" height="128" fill="#1a0d07"/><ellipse cx="64" cy="70" rx="52" ry="58" fill="url(#f)"/>
    <g opacity="0.5">${Array.from({ length: 10 }, (_, i) => `<ellipse cx="${20 + (i * 37) % 90}" cy="${26 + (i * 23) % 70}" rx="${6 + (i % 3) * 5}" ry="${10 + (i % 4) * 6}" fill="#fff2b8" opacity="0.35"/>`).join('')}</g>`],
  // the green zellige band around the plinth
  maqam_tile: [256, `<rect width="256" height="256" fill="#2f6b57"/>
    <g>${Array.from({ length: 4 }, (_, i) => Array.from({ length: 4 }, (_, k) => `<g transform="translate(${i * 64 + 32},${k * 64 + 32})"><path d="M0 -26 L26 0 L0 26 L-26 0 z" fill="#eceae0"/><path d="M0 -12 L12 0 L0 12 L-12 0 z" fill="#2f6b57"/></g>`).join('')).join('')}</g>
    <g stroke="#1f4c3f" stroke-width="2" opacity="0.7">${Array.from({ length: 5 }, (_, i) => `<line x1="0" y1="${i * 64}" x2="256" y2="${i * 64}"/><line x1="${i * 64}" y1="0" x2="${i * 64}" y2="256"/>`).join('')}</g>`],
  // the Algerian flag on the poles
  maqam_flag: [128, `<rect width="128" height="128" fill="#f4f2ea"/><path d="M0 0 h64 v128 h-64 z" fill="#006233"/><path d="M92 64 a26 26 0 1 1 -18 -25 a20 20 0 1 0 18 25z" fill="#d21034"/><path d="M96 56 l4 10 l10 2 l-10 4 l-4 10 l-4 -10 l-10 -4 l10 -2z" fill="#d21034"/>`],
};

const images = new Map();
async function image(name) {
  if (!images.has(name)) {
    const [size, body] = TEX[name]; const base = await sharp(px(size, size, body)).png().toBuffer();
    images.set(name, name === 'maqam_flag' || name === 'maqam_flame' ? base : await sharp(base).composite([{ input: await grain(size, 0.09, size / 180), blend: 'overlay' }]).png().toBuffer());
  }
  return images.get(name);
}

/* ------------------------------------------------------------------ geometry */
class Mesh {
  constructor(doc) { this.doc = doc; this.parts = new Map(); this.mats = new Map(); this.out = []; }
  async mat(name, texName, opt = {}) {
    if (this.mats.has(name)) return this.mats.get(name);
    const m = this.doc.createMaterial(name).setMetallicFactor(opt.metal ?? 0).setRoughnessFactor(opt.rough ?? 0.8);
    if (texName) { const t = this.doc.createTexture(texName).setImage(await image(texName)).setMimeType('image/png'); t.setURI(texName); m.setBaseColorTexture(t); }
    else m.setBaseColorFactor([...opt.color, 1]);
    if (opt.glow) { m.setEmissiveFactor([1, 0.72, 0.34]); if (texName) m.setEmissiveTexture(m.getBaseColorTexture()); try { m.setEmissiveStrength?.(2.2); } catch { /* older core */ } }
    this.mats.set(name, m); return m;
  }
  list(mat) { if (!this.parts.has(mat)) this.parts.set(mat, { pos: [], nor: [], uv: [], ix: [] }); return this.parts.get(mat); }
  quad(mat, a, b, c, d, uv, double = false) {
    const ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = d[0] - a[0], vy = d[1] - a[1], vz = d[2] - a[2];
    let nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx; const l = Math.hypot(nx, ny, nz) || 1; nx = -nx / l; ny = -ny / l; nz = -nz / l;
    const L = this.list(mat), base = L.pos.length / 3;
    const pts = [[a, uv[0]], [b, uv[1]], [c, uv[2]], [d, uv[3]]];
    for (const [p, q] of pts) { L.pos.push(p[0], p[1], p[2]); L.nor.push(nx, ny, nz); L.uv.push(q[0], q[1]); }
    L.ix.push(base, base + 2, base + 1, base, base + 3, base + 2);
    if (double) this.quad(mat, a, d, c, b, [uv[0], uv[3], uv[2], uv[1]], false);
  }
  /** axis aligned box standing on y, uv in metres per texture repeat */
  box(mat, x, y, z, hx, hy, hz, tile = 4, skipTop = false) {
    const t = y + hy, w = (hx * 2) / tile, dp = (hz * 2) / tile, h = hy / tile;
    const U = (u0, u1, v0, v1) => [[u0, v0], [u1, v0], [u1, v1], [u0, v1]];
    this.quad(mat, [x - hx, t, z + hz], [x + hx, t, z + hz], [x + hx, y, z + hz], [x - hx, y, z + hz], U(0, w, 0, h * 2));
    this.quad(mat, [x + hx, t, z - hz], [x - hx, t, z - hz], [x - hx, y, z - hz], [x + hx, y, z - hz], U(0, w, 0, h * 2));
    this.quad(mat, [x - hx, t, z - hz], [x - hx, t, z + hz], [x - hx, y, z + hz], [x - hx, y, z - hz], U(0, dp, 0, h * 2));
    this.quad(mat, [x + hx, t, z + hz], [x + hx, t, z - hz], [x + hx, y, z - hz], [x + hx, y, z + hz], U(0, dp, 0, h * 2));
    if (!skipTop) this.quad(mat, [x - hx, t, z - hz], [x + hx, t, z - hz], [x + hx, t, z + hz], [x - hx, t, z + hz], U(0, w, 0, dp));
  }
  /** a ring of quads around a centre: r0 at the bottom, r1 at the top */
  ring(mat, cx, y0, cz, r0, r1, h, seg = 16, tile = 4) {
    for (let i = 0; i < seg; i++) {
      const a0 = (i / seg) * Math.PI * 2, a1 = ((i + 1) / seg) * Math.PI * 2;
      const p = (a, r, y) => [cx + Math.cos(a) * r, y, cz + Math.sin(a) * r];
      const u0 = (i / seg) * tile, u1 = ((i + 1) / seg) * tile, v = h / tile;
      this.quad(mat, p(a0, r1, y0 + h), p(a1, r1, y0 + h), p(a1, r0, y0), p(a0, r0, y0), [[u0, 0], [u1, 0], [u1, v], [u0, v]]);
    }
  }
  /** lofted leaf: stations are [cx, cy, cz, halfWidth, halfThick, twist] */
  loft(mat, stations, seg = 7, tile = 6) {
    const ringAt = (s) => {
      const [cx, cy, cz, ra, rb, tw] = s, out = [];
      for (let i = 0; i < seg; i++) { const t = (i / seg) * Math.PI * 2, c = Math.cos(t) * ra, d = Math.sin(t) * rb; out.push([cx + c * Math.cos(tw) - d * Math.sin(tw), cy + d * Math.cos(tw) + c * Math.sin(tw), cz + c * Math.sin(tw) + d * Math.cos(tw)]); }
      return out;
    };
    let prev = ringAt(stations[0]), run = 0;
    for (let k = 1; k < stations.length; k++) {
      const cur = ringAt(stations[k]); const s0 = stations[k - 1], s1 = stations[k];
      run += Math.hypot(s1[0] - s0[0], s1[1] - s0[1], s1[2] - s0[2]) / tile; const v = run;
      for (let i = 0; i < seg; i++) {
        const j = (i + 1) % seg, u0 = (i / seg) * tile, u1 = ((i + 1) / seg) * tile;
        this.quad(mat, prev[i], prev[j], cur[j], cur[i], [[u0, v], [u1, v], [u1, v + 0.05], [u0, v + 0.05]]);
      }
      prev = cur;
    }
  }
  prims() {
    for (const [mat, L] of this.parts) {
      if (!L.ix.length) continue;
      const p = this.doc.createPrimitive().setMaterial(mat);
      p.setAttribute('POSITION', this.doc.createAccessor().setType('VEC3').setArray(new Float32Array(L.pos)));
      p.setAttribute('NORMAL', this.doc.createAccessor().setType('VEC3').setArray(new Float32Array(L.nor)));
      p.setAttribute('TEXCOORD_0', this.doc.createAccessor().setType('VEC2').setArray(new Float32Array(L.uv)));
      p.setIndices(this.doc.createAccessor().setType('SCALAR').setArray(new Uint32Array(L.ix)));
      this.out.push({ p, m: mat });
    }
    return this.out;
  }
}

const P = Math.PI;
async function maqam() {
  const doc = new Document(); doc.createBuffer(); doc.createScene('scene');
  const M = new Mesh(doc);
  const concrete = await M.mat('CONCRETE', 'maqam_concrete', { rough: 0.86 });
  const stone = await M.mat('STONE', 'maqam_stone', { rough: 0.8 });
  const tile = await M.mat('TILE', 'maqam_tile', { rough: 0.36, metal: 0.1 });
  const flame = await M.mat('FLAME', 'maqam_flame', { rough: 0.4, glow: true });
  const flag = await M.mat('FLAG', 'maqam_flag', { rough: 0.85 });
  const pole = await M.mat('POLE', null, { color: [0.36, 0.38, 0.4], metal: 0.85, rough: 0.32 });
  const iron = await M.mat('IRON', null, { color: [0.09, 0.11, 0.12], metal: 0.7, rough: 0.42 });

  /* the esplanade: 46 m square of pale stone, a step down all round, a low wall and a railing on the sea side */
  const E = 23, H = 0.45;
  M.box(stone, 0, -0.6, 0, E, H + 0.6, E, 6);
  /* a green tiled border, then the step down to the pavement, then the four stair runs */
  for (const [x, z, hx, hz] of [[0, E - 0.7, E, 0.7], [0, -E + 0.7, E, 0.7], [E - 0.7, 0, 0.7, E], [-E + 0.7, 0, 0.7, E]]) M.box(tile, x, H, z, hx, 0.02, hz, 3);
  M.box(stone, 0, -0.7, 0, E + 1.2, H + 0.34, E + 1.2, 6, true);
  for (let s = 0; s < 4; s++) {
    const a = (s * Math.PI) / 2, cx = Math.cos(a), cz = Math.sin(a);
    for (let i = 0; i < 3; i++) {
      const d = E + 1.2 + i * 1.1, y = H - 0.34 - i * 0.22;
      M.box(stone, cx * d, y - 0.6, cz * d, Math.abs(cx) * 5 + Math.abs(cz) * 0.55, 0.6, Math.abs(cz) * 5 + Math.abs(cx) * 0.55, 4);
    }
  }
  // the railing: posts and two rails, all round, open at the four stairways
  for (let s = 0; s < 4; s++) {
    const a = (s * P) / 2, cx = Math.cos(a), cz = Math.sin(a);
    for (let i = 1; i < 12; i++) {
      const t = -E + 4 + (i * (2 * E - 8)) / 12; if (Math.abs(t) < 3.4) continue;
      const x = cx * (E - 0.5) - cz * t, z = cz * (E - 0.5) + cx * t;
      M.box(iron, x, H, z, 0.05, 0.52, 0.05, 2);
    }
    for (const y of [0.5, 0.92]) M.box(iron, cx * (E - 0.5), H + y, cz * (E - 0.5), Math.abs(cx) * 0.06 + Math.abs(cz) * (E - 4), 0.035, Math.abs(cz) * 0.06 + Math.abs(cx) * (E - 4), 2);
  }
  /* the octagonal podium: three steps, then the tiled drum, then the ring the flame burns in */
  M.ring(stone, 0, H, 0, 15.4, 15.4, 0.45, 8, 6);
  M.ring(stone, 0, H + 0.45, 0, 12.6, 12.6, 0.45, 8, 6);
  M.ring(tile, 0, H + 0.9, 0, 8.4, 8.4, 1.5, 8, 3);
  M.ring(stone, 0, H + 2.4, 0, 8.4, 7.2, 0.5, 8, 6);
  M.ring(iron, 0, H + 2.9, 0, 4.6, 4.6, 0.8, 12, 3);
  /* the three leaves: 46 m of pale concrete leaning out of one base, their tips curving to the sky */
  const leaves = [-P / 2, -P / 2 + (2 * P) / 3, -P / 2 + (4 * P) / 3];
  for (const a of leaves) {
    const st = []; const steps = 26;
    for (let i = 0; i <= steps; i++) {
      const t = i / steps;
      const lean = 0.06 + t * 0.52; // how far the leaf has fallen away from the axis
      const reach = Math.sin(lean) * (2 + t * 44), lift = Math.cos(lean) * (2 + t * 46);
      const cx = Math.cos(a) * reach, cz = Math.sin(a) * reach;
      const w = 5.2 * (1 - t) ** 0.68 + 0.4, th = 1.9 * (1 - t) ** 0.78 + 0.24;
      st.push([cx, H + lift, cz, w * 0.55, th, a + P / 2 + t * 0.28]);
    }
    M.loft(concrete, st, 7, 7);
  }
  /* the eternal flame in its bowl, and the torches at the foot of the leaves */
  M.ring(iron, 0, H + 3.7, 0, 1.5, 2.1, 0.7, 14, 2);
  M.ring(flame, 0, H + 4.35, 0, 1.35, 0.25, 1.9, 14, 2);
  /* four flag poles on the esplanade corners */
  for (let s = 0; s < 4; s++) {
    const a = P / 4 + (s * P) / 2, x = Math.cos(a) * 17.5, z = Math.sin(a) * 17.5;
    M.ring(pole, x, H, z, 0.13, 0.09, 11, 6, 2);
    M.quad(flag, [x, H + 10.7, z], [x + 3.2, H + 10.7, z], [x + 3.2, H + 8.7, z], [x, H + 8.7, z], [[0, 0], [1, 0], [1, 1], [0, 1]], true);
  }
  /* the museum cube behind the monument and the long wall that carries the names */
  M.box(stone, -13.5, H, -16.5, 6.2, 5.6, 4.6, 5); M.box(iron, -13.5, H, -12.6, 2.2, 2.6, 0.35, 4);
  M.box(tile, -13.5, H + 5.6, -16.5, 6.4, 0.28, 4.8, 3);
  M.box(concrete, 13.8, H, -14.5, 4.6, 4.4, 0.5, 6);
  for (const s of [-1, 1]) {
    M.ring(pole, s * 20, H, 20, 0.09, 0.07, 6.5, 6, 2);
    M.box(iron, s * 20, H + 6.2, 20, 0.42, 0.22, 0.42, 2);
  }

  const prims = M.prims();
  await finish(doc, 'maqam', prims, { t: [3200, 850], err: [0.02, 0.12], tex: 6 });
  await ktxDocument(doc, 512);
  const size = await writeOut(doc, `${OUT}/models/buildings/maqam.glb`);
  const manFile = `${OUT}/models/buildings.json`; const man = JSON.parse(fs.readFileSync(manFile));
  man.maqam = { size: [50, 52, 50], foot: [-23, -23, 23, 23], tris: [0, 0] };
  fs.writeFileSync(manFile, JSON.stringify(man));
  console.log('maqam', (size / 1e6).toFixed(2) + 'MB');
}
await maqam();
