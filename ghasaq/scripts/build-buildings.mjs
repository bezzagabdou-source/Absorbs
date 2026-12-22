// Converts source buildings to game-ready GLBs: base plates removed, metres, origin at footprint centre,
// materials merged to a handful of draw calls, two LODs in one file (nodes lod0_* / lod1_*).
import { io, clean, bakeScene, bounds, SRC, OUT, ktxDocument, tris, fs, path, sharp, prune, dedup, weld, simplifyPrimitive, MeshoptSimplifier, MeshoptEncoder, transformMesh, joinPrimitives, Document } from './lib.mjs';
import { EXTMeshoptCompression, KHRMeshQuantization } from '@gltf-transform/extensions';
import { quantize, reorder, compactPrimitive, weldPrimitive } from '@gltf-transform/functions';
const only = process.argv.slice(2);
/** drop: material-name regex to remove; glass: names treated as windows; cut: remove triangles entirely below/above given y; tex: textured materials kept */
const B = {
  atlanta: { f: 'b_atlanta/scene.gltf', drop: /Glass$|Glass_Lobby|Bulb|Billboard|Cube\.008|Trimsheet/, t: [22000, 6000], err: [0.05, 0.9], tex: 8, size: 1024 },
  vertascan: { f: 'b_vertascan/scene.gltf', drop: /GRASS|ROAD|SITE|helipad/, glass: /^glass$/, t: [36000, 9000], err: [0.1, 0.35], far: /mullions/ },
  eco: { f: 'b_eco/scene.gltf', drop: /16711699/, glass: /5147097|7909887|3574671|2584012|3566223|1029322551/, t: [30000, 9000], err: [0.02, 0.12] },
  zig: { f: 'b_zig/object.gltf', drop: /^Metal$|Old_Copper|Brushed_Metal_2/, glass: /^02_/, t: [9000, 2500], tex: 6 },
  marina: { f: 'b_marina/scene.gltf', drop: /Manila|cabbage|Material01|Material_|METALL_most|bassein|MAT8600/, box: [-22, 0.8, 34, 40, 90, 100], glass: /CTECLO/, t: [14000, 3000], tex: 3 },
  apt1: { f: 'b_apt1/scene.gltf', drop: /Material_9$|^wall$/, glass: /Material_6/, t: [26000, 5000], far: /Material_21/, err: [0.03, 0.25] },
  apt2: { f: 'b_apt2/scene.gltf', drop: /11_-_Default|16_-_Matte|24_-_Default/, box: [-10, -6.2, -9, 11, 60, 9], glass: /03_-_Default|04_-_Default|Copper/, t: [30000, 7000], far: /01_-_Default|18_-_Rubber/, err: [0.04, 0.09] },
  oct: { f: 'b_oct/scene.gltf', t: [1e6, 1e6], tex: 1, facade: true }, bev: { f: 'b_bev/scene.gltf', t: [1e6, 1e6], tex: 1, facade: true },
  trio: { f: 'b_jimb/scene.gltf', scale: 0.0254, drop: /edge|Color02/, t: [24000, 12000], err: [0.004, 0.012], tex: 3, size: 1024 },
  villa1: { f: 'h_v1/scene.gltf', glass: /Material_6/, t: [15000, 3500], tex: 7, drop: /Material_309/ },
  villa2: { f: 'h_v2/scene.gltf', drop: /^frame$/, glass: /Material_11|gladd/, t: [9000, 3000], err: [0.02, 0.08] },
  villa3: { f: 'h_v3/scene.gltf', glass: /wave_glass|^Glass$/, t: [6000, 2500], tex: 3 },
  villa4: { f: 'h_v4/scene.gltf', drop: /Material_33|Material_23|Material_3$/, cut: -0.21, glass: /^glass$/, t: [14000, 3500], tex: 7 },
};
const lin = c => c <= 0.04045 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4;
const texAvg = new Map();
async function avg(t) { if (texAvg.has(t)) return texAvg.get(t); const { data } = await sharp(t.getImage()).flatten({ background: '#888' }).resize(1, 1, { fit: 'fill' }).removeAlpha().raw().toBuffer({ resolveWithObject: true }); const v = [lin(data[0] / 255), lin(data[1] / 255), lin(data[2] / 255)]; texAvg.set(t, v); return v; }
const area = p => { const a = p.getAttribute('POSITION').getArray(), ix = p.getIndices(); const n = ix ? ix.getCount() : a.length / 3; let s = 0; for (let i = 0; i < n; i += 3) { const [A, B, C] = [0, 1, 2].map(k => (ix ? ix.getScalar(i + k) : i + k) * 3); const ux = a[B] - a[A], uy = a[B + 1] - a[A + 1], uz = a[B + 2] - a[A + 2], vx = a[C] - a[A], vy = a[C + 1] - a[A + 1], vz = a[C + 2] - a[A + 2]; s += Math.hypot(uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx) / 2; } return s; };
/** keep only triangles whose centroid passes the test */
function filterTris(doc, p, test) {
  const pos = p.getAttribute('POSITION'), a = pos.getArray(); if (!p.getIndices()) p.setIndices(doc.createAccessor().setType('SCALAR').setArray(Uint32Array.from({ length: pos.getCount() }, (_, i) => i)));
  const ix = p.getIndices().getArray(), out = []; for (let i = 0; i + 2 < ix.length; i += 3) { const [A, B, C] = [ix[i] * 3, ix[i + 1] * 3, ix[i + 2] * 3]; if (test((a[A] + a[B] + a[C]) / 3, (a[A + 1] + a[B + 1] + a[C + 1]) / 3, (a[A + 2] + a[B + 2] + a[C + 2]) / 3)) out.push(ix[i], ix[i + 1], ix[i + 2]); }
  p.setIndices(doc.createAccessor().setType('SCALAR').setArray(new Uint32Array(out))); return out.length;
}
export async function finish(doc, name, prims, opt) {
  // prims: [{p, m}] world-space primitives → merged LOD meshes
  const buf = doc.getRoot().listBuffers()[0] || doc.createBuffer(); const scene = doc.getRoot().listScenes()[0]; const res = {};
  const mk = n => doc.createMaterial(n); const plain = mk('PLAIN').setRoughnessFactor(0.75).setMetallicFactor(0), metal = mk('METAL').setRoughnessFactor(0.35).setMetallicFactor(0.85), detail = mk('DETAIL').setRoughnessFactor(0.6).setMetallicFactor(0.2), glass = mk('GLASS').setRoughnessFactor(0.08).setMetallicFactor(0.2);
  const texArea = new Map(); for (const { p, m } of prims) if (m?.getBaseColorTexture() && !(opt.glass?.test(m.getName()))) texArea.set(m, (texArea.get(m) || 0) + area(p));
  const keep = new Set([...texArea.entries()].sort((a, b) => b[1] - a[1]).slice(0, opt.tex ?? 0).map(e => e[0])); const groups = new Map();
  for (const { p, m } of prims) {
    const isGlass = opt.glass?.test(m?.getName() || ''); const tm = isGlass ? glass : opt.far?.test(m?.getName() || '') ? detail : keep.has(m) ? m : (m?.getMetallicFactor() ?? 0) > 0.55 && !m?.getBaseColorTexture() ? metal : plain; const n = p.getAttribute('POSITION').getCount();
    for (const s of p.listSemantics()) if (!['POSITION', 'NORMAL', 'TEXCOORD_0'].includes(s)) p.setAttribute(s, null);
    if (tm === plain || tm === metal || tm === detail) { let c = m ? m.getBaseColorFactor().slice(0, 3) : [0.6, 0.6, 0.6]; if (m?.getBaseColorTexture()) { const a = await avg(m.getBaseColorTexture()); c = c.map((v, i) => v * a[i]); } c = c.map(v => Math.max(v, 0.018)); const col = new Uint8Array(n * 4); for (let i = 0; i < n; i++) { col[i * 4] = c[0] * 255; col[i * 4 + 1] = c[1] * 255; col[i * 4 + 2] = c[2] * 255; col[i * 4 + 3] = 255; } p.setAttribute('COLOR_0', doc.createAccessor().setType('VEC4').setArray(col).setNormalized(true)); p.setAttribute('TEXCOORD_0', null); }
    if (tm === glass) p.setAttribute('TEXCOORD_0', null); else if (keep.has(m) && !p.getAttribute('TEXCOORD_0')) continue;
    if (!p.getAttribute('NORMAL')) { const a = p.getAttribute('POSITION').getArray(), N = new Float32Array(n * 3), ix = p.getIndices()?.getArray() ?? Uint32Array.from({ length: n }, (_, i) => i); for (let i = 0; i < ix.length; i += 3) { const [A, B, C] = [ix[i] * 3, ix[i + 1] * 3, ix[i + 2] * 3]; const u = [a[B] - a[A], a[B + 1] - a[A + 1], a[B + 2] - a[A + 2]], v = [a[C] - a[A], a[C + 1] - a[A + 1], a[C + 2] - a[A + 2]]; const x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]; for (const q of [A, B, C]) for (let k = 0; k < 3; k++) N[q + k] += x[k]; } for (let i = 0; i < n; i++) { const l = Math.hypot(N[i * 3], N[i * 3 + 1], N[i * 3 + 2]) || 1; for (let k = 0; k < 3; k++) N[i * 3 + k] /= l; } p.setAttribute('NORMAL', doc.createAccessor().setType('VEC3').setArray(N)); }
    if (!p.getIndices()) p.setIndices(doc.createAccessor().setType('SCALAR').setArray(Uint32Array.from({ length: n }, (_, i) => i)));
    p.setMaterial(tm); if (!groups.has(tm)) groups.set(tm, []); groups.get(tm).push(p);
  }
  const merged = []; for (const [m, ps] of groups) { for (const p of ps) { compactPrimitive(p); if (!(p.getAttribute('POSITION').getArray() instanceof Float32Array)) p.getAttribute('POSITION').setArray(Float32Array.from(p.getAttribute('POSITION').getArray())); for (const s of ['NORMAL', 'TEXCOORD_0']) { const A = p.getAttribute(s); if (A && !(A.getArray() instanceof Float32Array)) { const e = new Float32Array(A.getCount() * A.getElementSize()), t = []; for (let i = 0; i < A.getCount(); i++) { A.getElement(i, t); e.set(t, i * t.length); } p.setAttribute(s, doc.createAccessor().setType(A.getType()).setArray(e)); } } } merged.push(ps.length > 1 ? joinPrimitives(ps) : ps[0]); }
  const cnt = ps => ps.reduce((a, p) => a + p.getIndices().getCount() / 3, 0); const total = cnt(merged); const lods = [];
  for (const [i, target] of opt.t.entries()) { const me = doc.createMesh(`lod${i}`); const list = merged.map(p => { const q = p.clone(); for (const s of q.listSemantics()) q.setAttribute(s, q.getAttribute(s).clone()); q.setIndices(q.getIndices().clone()); return q; }); let r = Math.min(1, target / total);
    for (const q of list) { q.setAttribute('NORMAL', null); if (i) snap(doc, q, 0.02); await weldPos(doc, q); const e = (opt.err || [0.03, 0.4])[i] / extent(q); let prev = Infinity; for (let k = 1; k <= 4 && cnt(list) > target && prev - q.getIndices().getCount() > 60; k++) { prev = q.getIndices().getCount(); simplifyPrimitive(q, { simplifier: MeshoptSimplifier, ratio: Math.max(0.02, r * 0.7), error: e, lockBorder: false }); } }
    for (const q of list) if (q.getIndices().getCount()) { flatNormals(doc, q); q.setMaterial(q.getMaterial()); compactPrimitive(q); me.addPrimitive(q); } if (i && opt.far) for (const q of me.listPrimitives()) if (q.getMaterial().getName() === 'DETAIL') me.removePrimitive(q); const nd = doc.createNode(`lod${i}`).setMesh(me); scene.addChild(nd); lods.push(cnt(me.listPrimitives()) | 0); }
  res.tris = lods; return res;
}
function extent(q) { const a = q.getAttribute('POSITION').getMin([]), b = q.getAttribute('POSITION').getMax([]); return Math.max(b[0] - a[0], b[1] - a[1], b[2] - a[2]) || 1; }
/** round positions so nearly coincident vertices weld in the distant LOD */
function snap(doc, q, g) { const a = Float32Array.from(q.getAttribute('POSITION').getArray(), v => Math.round(v / g) * g); q.setAttribute('POSITION', doc.createAccessor().setType('VEC3').setArray(a)); }
/** architecture is made of flat faces: split vertices whose faces differ by more than 35° and share the rest */
function flatNormals(doc, q) {
  const pos = q.getAttribute('POSITION').getArray(), ix = q.getIndices().getArray(), nt = ix.length / 3, fn = new Float32Array(nt * 3), vf = new Map();
  for (let t = 0; t < nt; t++) { const [A, B, C] = [0, 1, 2].map(k => ix[t * 3 + k] * 3); const u = [pos[B] - pos[A], pos[B + 1] - pos[A + 1], pos[B + 2] - pos[A + 2]], v = [pos[C] - pos[A], pos[C + 1] - pos[A + 1], pos[C + 2] - pos[A + 2]]; const n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]; fn.set(n, t * 3); for (let k = 0; k < 3; k++) { const i = ix[t * 3 + k]; if (!vf.has(i)) vf.set(i, []); vf.get(i).push(t); } }
  const N = new Float32Array(ix.length * 3); for (let t = 0; t < nt; t++) { const a = [fn[t * 3], fn[t * 3 + 1], fn[t * 3 + 2]], la = Math.hypot(...a) || 1; for (let k = 0; k < 3; k++) { const o = [0, 0, 0]; for (const f of vf.get(ix[t * 3 + k])) { const b = [fn[f * 3], fn[f * 3 + 1], fn[f * 3 + 2]], lb = Math.hypot(...b) || 1; if ((a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) / la / lb > 0.82) for (let c = 0; c < 3; c++) o[c] += b[c]; } const l = Math.hypot(...o) || 1; N.set(o.map(v => v / l), (t * 3 + k) * 3); } }
  for (const s of q.listSemantics()) { const A = q.getAttribute(s), src = A.getArray(), e = A.getElementSize(), out = new src.constructor(ix.length * e); for (let i = 0; i < ix.length; i++) for (let c = 0; c < e; c++) out[i * e + c] = src[ix[i] * e + c]; q.setAttribute(s, doc.createAccessor().setType(A.getType()).setNormalized(A.getNormalized()).setArray(out)); }
  q.setAttribute('NORMAL', doc.createAccessor().setType('VEC3').setArray(N)); q.setIndices(doc.createAccessor().setType('SCALAR').setArray(Uint32Array.from({ length: ix.length }, (_, i) => i))); weldPrimitive(q, { overwrite: true });
}
async function weldPos(doc, q) { weldPrimitive(q, { overwrite: true }); }
export function footprint(prims) { let f = [1e9, 1e9, -1e9, -1e9]; for (const { p } of prims) { const a = p.getAttribute('POSITION').getArray(); for (let i = 0; i < a.length; i += 3) if (a[i + 1] > 0.6 && a[i + 1] < 6) { f[0] = Math.min(f[0], a[i]); f[1] = Math.min(f[1], a[i + 2]); f[2] = Math.max(f[2], a[i]); f[3] = Math.max(f[3], a[i + 2]); } } return f.map(v => +v.toFixed(2)); }
export async function writeOut(doc, file) {
  await doc.transform(prune({ keepAttributes: true }), dedup(), reorder({ encoder: MeshoptEncoder, target: 'size' }), quantize({ quantizePosition: 14, quantizeNormal: 8, quantizeTexcoord: 13, quantizationVolume: 'mesh' }));
  doc.createExtension(EXTMeshoptCompression).setRequired(true).setEncoderOptions({ method: EXTMeshoptCompression.EncoderMethod.QUANTIZE }); fs.mkdirSync(path.dirname(file), { recursive: true }); await io.write(file, doc); return fs.statSync(file).size;
}
const manFile = OUT + '/models/buildings.json'; const man = fs.existsSync(manFile) ? JSON.parse(fs.readFileSync(manFile)) : {};
export async function build(name, o, doc) {
  doc = doc || await io.read(`${SRC}/${o.f}`); if (!o.pre) await clean(doc); const nodes = o.pre || bakeScene(doc); let prims = [];
  for (const n of nodes) for (const p of n.getMesh().listPrimitives()) { const m = p.getMaterial(); if (p.getMode() !== 4 || o.drop?.test(m?.getName() || '')) continue; const s = o.scale || 1; if (s !== 1) { const a = p.getAttribute('POSITION'); a.setArray(Float32Array.from(a.getArray(), v => v * s)); } if (o.box) { const b = o.box; if (!filterTris(doc, p, (x, y, z) => x > b[0] && y > b[1] && z > b[2] && x < b[3] && y < b[4] && z < b[5])) continue; } if (o.cut !== undefined && !filterTris(doc, p, (x, y) => y > o.cut)) continue; prims.push({ p, m }); }
  for (const { p } of prims) if (p.getIndices()) compactPrimitive(p);
  const mn = [1e9, 1e9, 1e9], mx = [-1e9, -1e9, -1e9]; for (const { p } of prims) { const a = p.getAttribute('POSITION').getArray(); for (let i = 0; i < a.length; i++) { const k = i % 3; mn[k] = Math.min(mn[k], a[i]); mx[k] = Math.max(mx[k], a[i]); } }
  const c = [(mn[0] + mx[0]) / 2, mn[1], (mn[2] + mx[2]) / 2]; for (const { p } of prims) { const s = p.getAttribute('POSITION'), a = Float32Array.from(s.getArray()); for (let i = 0; i < a.length; i++) a[i] -= c[i % 3]; p.setAttribute('POSITION', doc.createAccessor().setType('VEC3').setArray(a)); }
  const foot = footprint(prims); for (const n of nodes) n.dispose(); const r = await finish(doc, name, prims, o); await doc.transform(prune({ keepAttributes: true })); await ktxDocument(doc, o.size || 512); const size = await writeOut(doc, `${OUT}/models/buildings/${name}.glb`);
  man[name] = { size: [mx[0] - mn[0], mx[1] - mn[1], mx[2] - mn[2]].map(v => +v.toFixed(2)), foot, tris: r.tris, ...(o.facade ? { facade: 1 } : {}) }; fs.writeFileSync(manFile, JSON.stringify(man)); console.log(name, JSON.stringify(man[name]), (size / 1e6).toFixed(2) + 'MB');
}
const cli = process.argv[1].endsWith("build-buildings.mjs"); if (cli) for (const [k, o] of Object.entries(B)) if (!only.length || only.includes(k)) await build(k, o);
if (cli && (!only.length || only.includes("brown"))) {
  // the brownstone pack is a scene of many separate houses: group touching nodes into one building each
  const read = async () => { const d = await io.read(`${SRC}/b_brown/scene.gltf`); await clean(d); return [d, bakeScene(d)]; }; const [d0, ns0] = await read(); const bs = ns0.map(n => bounds([n])); const par = ns0.map((_, i) => i); const find = i => par[i] === i ? i : par[i] = find(par[i]);
  // split by connected components at triangle level using a coarse xz occupancy grid
  const G = 1.2, occ = new Set(), key = (x, z) => Math.floor(x / G) + ',' + Math.floor(z / G); for (const n of ns0) for (const p of n.getMesh().listPrimitives()) { const a = p.getAttribute('POSITION').getArray(), ix = p.getIndices().getArray(); for (let i = 0; i < ix.length; i += 3) { const T = [0, 1, 2].map(k => [a[ix[i + k] * 3], a[ix[i + k] * 3 + 2]]); const st = Math.ceil(Math.max(Math.hypot(T[0][0] - T[1][0], T[0][1] - T[1][1]), Math.hypot(T[0][0] - T[2][0], T[0][1] - T[2][1])) / G * 1.5) + 1; for (let u = 0; u <= st; u++) for (let v = 0; v <= st - u; v++) { const U = u / st, V = v / st; occ.add(key(T[0][0] + (T[1][0] - T[0][0]) * U + (T[2][0] - T[0][0]) * V, T[0][1] + (T[1][1] - T[0][1]) * U + (T[2][1] - T[0][1]) * V)); } } }
  const lab = new Map(); let L = 0; for (const s of occ) { if (lab.has(s)) continue; const q = [s]; lab.set(s, L); while (q.length) { const [x, z] = q.pop().split(',').map(Number); for (let dx = -1; dx <= 1; dx++) for (let dz = -1; dz <= 1; dz++) { const k = (x + dx) + ',' + (z + dz); if (occ.has(k) && !lab.has(k)) { lab.set(k, L); q.push(k); } } } L++; }
  console.log('brown components', L); const info = []; for (let l = 0; l < L; l++) { const c = [...lab].filter(e => e[1] === l).map(e => e[0].split(',').map(Number)); info.push([l, c.length, Math.min(...c.map(v => v[0])) * G, Math.min(...c.map(v => v[1])) * G, Math.max(...c.map(v => v[0])) * G, Math.max(...c.map(v => v[1])) * G]); } const good = info.filter(i => i[1] > 60 && i[4] - i[2] < 45 && i[5] - i[3] < 45).sort((a, b) => b[1] - a[1]); console.log(good.map(g => g.map(v => Math.round(v)).join(' ')).join(' | '));
  let k = 0; for (const g of good) { if (k >= 11) break; if (info.some(o => o[0] < g[0] && good.includes(o) && o[1] === g[1])) continue; const [d, ns] = await read(); const pre = ns.filter(n => { const me = n.getMesh(); for (const p of me.listPrimitives()) if (!filterTris(d, p, (x, y, z) => lab.get(key(x, z)) === g[0])) me.removePrimitive(p); else compactPrimitive(p); return me.listPrimitives().length > 0; }); await build('brown' + k, { pre, t: [6000, 1500], tex: 6, size: 512 }, d); k++; }
}
