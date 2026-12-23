// Which surface shader every part of every model uses in the phone game. Mirrors World.surface(), buildingMaterial() and CarModel.build() of the web game.
const LEAF = { palm_a: [0.5, 0.58, 0.34], palm_b: [0.55, 0.62, 0.36], beech: [0.5, 0.56, 0.3], elm: [0.5, 0.56, 0.32], bush: [0.42, 0.5, 0.26], grass: [0.5, 0.6, 0.3] };
const MASK = ['Brownstone_Facade_Flr_1', 'Brownstone_Facade_Flr_2', 'Brownstone_Facade_Flr_3', 'Brownstone_Facade_Flr_4', 'Brownstone_Facade_Flr_5', 'Brownstone_Facade_Flr_6', 'Midcity_Facade_FLR_1', 'Brownstone_Firstfloor_1'];
const move = (l, dx, turn) => { for (const p of l) for (let i = 0; i < p.pos.length; i += 3) { p.pos[i] -= dx; if (turn) { p.pos[i] *= -1; p.pos[i + 2] *= -1; p.nor[i] *= -1; p.nor[i + 2] *= -1; } } };
const lin = c => c.slice(0, 3).map(v => Math.round(v * 1e5) / 1e5);
export default {
  parts(name, dir, g) {
    if (dir !== 'cars') { const o = {}; for (const k of ['lod0', 'lod1']) if (g[k]?.length) o[k] = g[k]; if (/^(signal|lamp|lamp_hwy)$/.test(name)) for (const l of Object.values(o)) move(l, name === 'signal' ? 3.73 : name === 'lamp' ? -1.49 : 2.62, name === 'lamp_hwy'); return o; }
    if (/^t_/.test(name)) return { lod0: g.traffic ?? g.body, lod1: g.far };
    const o = { ...g }; delete o.far; delete o.traffic; return o;
  },
  family(name, dir, part, m) {
    const n = m.getName(), has = !!m.getBaseColorTexture(), base = { fam: 'object', color: lin(m.getBaseColorFactor()), rough: m.getRoughnessFactor(), metal: m.getMetallicFactor(), double: m.getDoubleSided() };
    const noMaps = { map: false, nor: false, rm: false }, noRm = { nor: false, rm: false };
    if (dir === 'cars' && /^t_/.test(name)) { const o = { ...base, ...noRm, rough: 0.65, metal: 0.05, double: true }; if (n === 'PAINT') return { ...o, color: has ? base.color : [1, 1, 1], rough: 0.28, metal: 0.25, inst: 1 }; if (n === 'GLASS') return { fam: 'carglassop', double: true, ...noMaps }; if (n === 'LIGHTS') return { ...o, fam: 'lights' }; if (n === 'BUS') return { ...o, rough: 0.4 }; if (n === 'WHEEL') return { ...o, rough: 0.5 }; if (n === 'PLATE') return { ...o, rough: 0.7 }; return o; }
    if (dir === 'cars') {
      if (n === 'PAINT' || /^Paint 1/.test(n)) return { fam: 'paint', ...noMaps }; if (/^Paint 2/.test(n)) return { fam: 'object', color: [0.018, 0.018, 0.02], rough: 0.35, metal: 0.4, double: true, ...noMaps }; if (n === 'GLASS') return { fam: 'carglass', double: true, ...noMaps }; if (n === 'LIGHTS') return { ...base, fam: 'lights', ...noRm };
      const G = { HEAD: 'head', BRAKE: 'brake', SIGNAL: 'signal', DASH: 'dash', MIRROR: 'mirror' }[n]; if (G) return { fam: G, ...noMaps }; if (!has) return { fam: 'flat' }; return { ...base, metal: m.getMetallicRoughnessTexture() ? base.metal : Math.min(0.2, base.metal), double: true };
    }
    if (name in LEAF) { if (/leaf|FLAT|Material\.0|grass/i.test(n)) return { ...base, ...noRm, fam: 'leaf', small: name === 'bush' || name === 'grass' ? 1 : 0, color: LEAF[name], rough: 0.72, metal: 0, double: true }; return { ...base, ...noRm, fam: 'bark', rough: 0.9, metal: 0 }; }
    if (name === 'signal') return n === 'Materia.007' ? { fam: 'lens', ...noMaps } : { fam: 'flat' };
    if (n === 'GLASS') return { fam: 'glass', double: true, ...noMaps }; if (dir === 'buildings' && name === 'oct') return { fam: 'tower', tint: 1, ...noMaps }; if (dir === 'buildings' && name === 'bev') return { fam: 'tower', tint: 0, ...noMaps }; if (!has) return { fam: 'flat' };
    if (dir === 'buildings') {
      const key = n.replace(/\s+/g, '_'), k = MASK.findIndex(x => key.startsWith(x)); if (k >= 0) return { ...base, fam: 'mask', rough: 0.85, metal: 0, rm: false, inst: 1, cell: [k % 4, k >> 2, k >= 6 ? 1 : 0] };
      if (/Emmisive|Lobby/.test(n)) return { ...base, fam: 'lobby', rm: false }; if (/Parralax/.test(n)) return { ...base, fam: 'rooms', rm: false, rough: 0.12, metal: 0.3 }; if (/Windows|Blinds/.test(n)) return { ...base, fam: 'blend', rough: 0.08, rm: false }; return { ...base, metal: Math.min(0.3, base.metal), inst: name.startsWith('brown') ? 1 : 0 };
    }
    const glassy = /glass/i.test(n); return { ...base, metal: Math.min(base.metal, m.getMetallicRoughnessTexture() ? 1 : 0.4), fam: glassy ? (name === 'lamp_park' ? 'lantern' : 'blend') : 'object', ...(part === 'lod1' ? { nor: false } : {}) };
  },
};
