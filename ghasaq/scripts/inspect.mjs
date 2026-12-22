// node scripts/inspect.mjs file... : per-material triangle counts, bounds and textures of a model in world space
import { io, clean, bakeScene, bounds, getBounds } from './lib.mjs';
for (const f of process.argv.slice(2)) {
  const d = await io.read(f); await clean(d); const ns = bakeScene(d); const b = bounds(ns); const r = v => v.map(x => +x.toFixed(1)).join(',');
  console.log(`\n## ${f.split('/').slice(-2).join('/')} [${r(b.min)}]..[${r(b.max)}] nodes ${ns.length}`); const by = new Map();
  for (const n of ns) for (const p of n.getMesh().listPrimitives()) { const m = p.getMaterial(); const k = m?.getName() + '|' + p.getMode(); const e = by.get(k) || { m, t: 0, n: 0, min: [1e9, 1e9, 1e9], max: [-1e9, -1e9, -1e9] }; by.set(k, e); e.t += (p.getIndices()?.getCount() ?? p.getAttribute('POSITION').getCount()) / 3; e.n++; const mn = p.getAttribute('POSITION').getMin([]), mx = p.getAttribute('POSITION').getMax([]); for (let i = 0; i < 3; i++) { e.min[i] = Math.min(e.min[i], mn[i]); e.max[i] = Math.max(e.max[i], mx[i]); } }
  for (const [k, e] of by) console.log(' ', k.padEnd(30).slice(0, 30), String(e.t | 0).padStart(7), 'n' + e.n, `[${r(e.min)}]..[${r(e.max)}]`, e.m ? r(e.m.getBaseColorFactor()) + ` ${e.m.getAlphaMode()[0]} r${e.m.getRoughnessFactor().toFixed(2)} m${e.m.getMetallicFactor().toFixed(1)} em${r(e.m.getEmissiveFactor())}` : '', e.m?.getBaseColorTexture() ? 'TEX ' + (e.m.getBaseColorTexture().getSize() || '').toString() : '', e.m?.getNormalTexture() ? 'N' : '');
}
