import { AMMO_TYPE } from '../core/Constants.js';

/**
 * Generates deterministic learnable recoil pattern curves (yaw, pitch per shot).
 */
function buildRecoilPattern(shots, upBase, sideAmp, sideFreq, seed) {
  const pattern = [];
  for (let i = 0; i < shots; i++) {
    const t = i / Math.max(1, shots - 1);
    const pitch = upBase * (1.0 - t * 0.28 + Math.sin(i * 0.7 + seed) * 0.12);
    const yaw = Math.sin(i * sideFreq + seed) * sideAmp * (0.4 + t * 0.9);
    pattern.push([yaw, pitch]);
  }
  return pattern;
}

/**
 * Attachment definitions across 7 slots.
 * Each attachment both modifies weapon stats AND renders visually on the weapon mesh.
 */
export const ATTACHMENTS = Object.freeze({
  // Optics
  optic_reddot: { id: 'optic_reddot', slot: 'optic', name: 'M-Dot Red Dot', zoom: 1.32, adsMult: 1.02, swayMult: 0.94, spreadMult: 0.95, type: 'reddot', rarity: 1 },
  optic_holo: { id: 'optic_holo', slot: 'optic', name: 'XR-5 Holographic', zoom: 1.48, adsMult: 1.05, swayMult: 0.92, spreadMult: 0.92, type: 'holo', rarity: 1 },
  optic_4x: { id: 'optic_4x', slot: 'optic', name: 'ACOG 4x Combat', zoom: 3.2, adsMult: 1.15, swayMult: 0.85, spreadMult: 0.84, type: 'acog', rarity: 2 },
  optic_8x: { id: 'optic_8x', slot: 'optic', name: 'Viper 8x Sniper', zoom: 6.4, adsMult: 1.3, swayMult: 0.78, spreadMult: 0.75, type: 'sniper', rttScope: true, rarity: 3 },

  // Muzzles
  muzzle_suppressor: { id: 'muzzle_suppressor', slot: 'muzzle', name: 'Monolithic Suppressor', rangeMult: 1.1, recoilMult: 0.92, velocityMult: 1.04, volumeMult: 0.38, suppressed: true, adsMult: 1.08, rarity: 2 },
  muzzle_compensator: { id: 'muzzle_compensator', slot: 'muzzle', name: 'Tactical Compensator', recoilMult: 0.78, yawRecoilMult: 0.84, adsMult: 1.03, rarity: 1 },
  muzzle_flashhider: { id: 'muzzle_flashhider', slot: 'muzzle', name: 'Flash Hider', recoilMult: 0.9, flashMult: 0.25, spreadMult: 0.95, rarity: 1 },

  // Grips (underbarrel)
  grip_vertical: { id: 'grip_vertical', slot: 'grip', name: 'Vertical Foregrip', recoilMult: 0.82, adsMult: 1.04, spreadMult: 0.92, rarity: 1 },
  grip_angled: { id: 'grip_angled', slot: 'grip', name: 'Angled Grip', adsMult: 0.84, swayMult: 0.88, recoilMult: 0.95, rarity: 2 },

  // Magazines
  mag_extended: { id: 'mag_extended', slot: 'mag', name: 'Extended Mag', magMult: 1.5, reloadMult: 1.12, rarity: 1 },
  mag_drum: { id: 'mag_drum', slot: 'mag', name: 'Drum Magazine', magMult: 2.0, reloadMult: 1.28, adsMult: 1.12, rarity: 3 },

  // Barrels
  barrel_long: { id: 'barrel_long', slot: 'barrel', name: 'Heavy Long Barrel', rangeMult: 1.24, velocityMult: 1.18, recoilMult: 0.88, adsMult: 1.1, rarity: 2 },
  barrel_short: { id: 'barrel_short', slot: 'barrel', name: 'CQB Short Barrel', adsMult: 0.82, rangeMult: 0.88, moveSpeedMult: 1.05, recoilMult: 1.08, rarity: 1 },

  // Stocks
  stock_tactical: { id: 'stock_tactical', slot: 'stock', name: 'Tactical Stock', adsMult: 0.88, swayMult: 0.8, recoilMult: 0.92, rarity: 2 },
  stock_heavy: { id: 'stock_heavy', slot: 'stock', name: 'Heavy Precision Stock', swayMult: 0.65, recoilMult: 0.84, adsMult: 1.08, rarity: 2 },

  // Lasers
  laser_green: { id: 'laser_green', slot: 'laser', name: '5mW Green Laser', hipSpreadMult: 0.72, adsMult: 0.92, color: 0x3dff74, rarity: 1 },
  laser_tac: { id: 'laser_tac', slot: 'laser', name: 'IR/Red Tac Laser', hipSpreadMult: 0.65, adsMult: 0.86, swayMult: 0.82, color: 0xff3b3b, rarity: 2 },
});

export const ATTACHMENT_LIST = Object.values(ATTACHMENTS);

/**
 * 26 distinct procedural weapons covering all requested classes:
 * 4 AR, 3 SMG, 2 LMG, 4 DMR/Sniper, 3 Shotgun, 3 Pistol, 1 Launcher, 1 Melee, 5 Throwables, 1 Tactical (Heartbeat) = 27 total!
 */
export const WEAPONS = Object.freeze({
  // ── ASSAULT RIFLES (4) ─────────────────────────────────────────────────
  ak47: {
    id: 'ak47', name: 'Kastov-47', category: 'AR', slotType: 'primary',
    ammo: AMMO_TYPE.AR_762, damage: 36, headshotMult: 1.85, limbMult: 0.82,
    rpm: 600, magSize: 30, reloadTac: 2.3, reloadEmpty: 2.85,
    velocity: 715, drag: 0.00055, falloffStart: 42, falloffEnd: 115, minDmgRatio: 0.58,
    penetration: 0.78, fireModes: ['auto', 'semi'],
    hipSpread: 0.036, adsSpread: 0.0045, moveSpread: 0.032, adsTime: 0.24, adsZoom: 1.25,
    recoilUp: 0.023, recoilSide: 0.011, recoilRecover: 9.2,
    recoilPattern: buildRecoilPattern(30, 0.022, 0.012, 0.55, 0.4),
    soundClass: 'ar_heavy', weight: 4.1, color: 0x2c2e33, accent: 0x7c4f2b,
    shape: 'ak', barrelLen: 0.56, bodyLen: 0.42, hasWood: true,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'mag', 'barrel', 'stock', 'laser'],
  },
  m4a1: {
    id: 'm4a1', name: 'M4A1 Tactical', category: 'AR', slotType: 'primary',
    ammo: AMMO_TYPE.AR_556, damage: 29, headshotMult: 1.8, limbMult: 0.85,
    rpm: 780, magSize: 30, reloadTac: 2.05, reloadEmpty: 2.5,
    velocity: 880, drag: 0.00042, falloffStart: 46, falloffEnd: 120, minDmgRatio: 0.6,
    penetration: 0.72, fireModes: ['auto', 'burst', 'semi'],
    hipSpread: 0.029, adsSpread: 0.0032, moveSpread: 0.026, adsTime: 0.21, adsZoom: 1.25,
    recoilUp: 0.015, recoilSide: 0.0065, recoilRecover: 11.2,
    recoilPattern: buildRecoilPattern(30, 0.0145, 0.007, 0.62, 1.1),
    soundClass: 'ar_light', weight: 3.4, color: 0x2a2d30, accent: 0x4b5158,
    shape: 'm4', barrelLen: 0.52, bodyLen: 0.4, hasWood: false,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'mag', 'barrel', 'stock', 'laser'],
  },
  fal: {
    id: 'fal', name: 'FN-FAL Battle', category: 'AR', slotType: 'primary',
    ammo: AMMO_TYPE.AR_762, damage: 52, headshotMult: 2.0, limbMult: 0.8,
    rpm: 430, magSize: 20, reloadTac: 2.4, reloadEmpty: 2.95,
    velocity: 840, drag: 0.00038, falloffStart: 62, falloffEnd: 150, minDmgRatio: 0.66,
    penetration: 0.9, fireModes: ['semi', 'auto'],
    hipSpread: 0.04, adsSpread: 0.0024, moveSpread: 0.036, adsTime: 0.26, adsZoom: 1.32,
    recoilUp: 0.03, recoilSide: 0.009, recoilRecover: 8.6,
    recoilPattern: buildRecoilPattern(20, 0.03, 0.009, 0.8, 2.1),
    soundClass: 'ar_heavy', weight: 4.5, color: 0x222528, accent: 0x52564a,
    shape: 'fal', barrelLen: 0.64, bodyLen: 0.44, hasWood: false,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'mag', 'barrel', 'stock', 'laser'],
  },
  aug: {
    id: 'aug', name: 'Steyr AUG-A3', category: 'AR', slotType: 'primary',
    ammo: AMMO_TYPE.AR_556, damage: 31, headshotMult: 1.82, limbMult: 0.84,
    rpm: 710, magSize: 30, reloadTac: 2.25, reloadEmpty: 2.75,
    velocity: 920, drag: 0.0004, falloffStart: 52, falloffEnd: 132, minDmgRatio: 0.62,
    penetration: 0.74, fireModes: ['auto', 'burst'],
    hipSpread: 0.025, adsSpread: 0.0028, moveSpread: 0.022, adsTime: 0.22, adsZoom: 1.45,
    recoilUp: 0.016, recoilSide: 0.0055, recoilRecover: 10.6,
    recoilPattern: buildRecoilPattern(30, 0.0155, 0.0058, 0.5, 0.8),
    soundClass: 'ar_light', weight: 3.6, color: 0x4b533e, accent: 0x232629,
    shape: 'bullpup', barrelLen: 0.52, bodyLen: 0.48, hasWood: false,
    defaultAttachments: { optic: 'optic_reddot' }, compatibleSlots: ['optic', 'muzzle', 'grip', 'mag', 'barrel', 'laser'],
  },

  // ── SMGs (3) ───────────────────────────────────────────────────────────
  mp5: {
    id: 'mp5', name: 'MP5K Spec-Ops', category: 'SMG', slotType: 'primary',
    ammo: AMMO_TYPE.SMG_9MM, damage: 24, headshotMult: 1.65, limbMult: 0.86,
    rpm: 860, magSize: 30, reloadTac: 1.8, reloadEmpty: 2.25,
    velocity: 420, drag: 0.0008, falloffStart: 18, falloffEnd: 54, minDmgRatio: 0.48,
    penetration: 0.35, fireModes: ['auto', 'burst', 'semi'],
    hipSpread: 0.02, adsSpread: 0.005, moveSpread: 0.016, adsTime: 0.16, adsZoom: 1.2,
    recoilUp: 0.011, recoilSide: 0.0055, recoilRecover: 13.0,
    recoilPattern: buildRecoilPattern(30, 0.011, 0.006, 0.72, 1.5),
    soundClass: 'smg', weight: 2.6, color: 0x212428, accent: 0x3b4046,
    shape: 'smg', barrelLen: 0.32, bodyLen: 0.32,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'mag', 'stock', 'laser'],
  },
  vector: {
    id: 'vector', name: 'Vector-45 Blitz', category: 'SMG', slotType: 'primary',
    ammo: AMMO_TYPE.SMG_45, damage: 22, headshotMult: 1.62, limbMult: 0.88,
    rpm: 1120, magSize: 25, reloadTac: 1.85, reloadEmpty: 2.35,
    velocity: 390, drag: 0.0009, falloffStart: 15, falloffEnd: 46, minDmgRatio: 0.45,
    penetration: 0.32, fireModes: ['auto', 'burst'],
    hipSpread: 0.018, adsSpread: 0.0055, moveSpread: 0.014, adsTime: 0.15, adsZoom: 1.18,
    recoilUp: 0.0095, recoilSide: 0.006, recoilRecover: 14.5,
    recoilPattern: buildRecoilPattern(25, 0.0095, 0.007, 0.9, 2.7),
    soundClass: 'smg_fast', weight: 2.7, color: 0x323539, accent: 0x736b59,
    shape: 'vector', barrelLen: 0.25, bodyLen: 0.36,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'mag', 'stock', 'laser'],
  },
  p90: {
    id: 'p90', name: 'FN-P90 Hornet', category: 'SMG', slotType: 'primary',
    ammo: AMMO_TYPE.SMG_9MM, damage: 21, headshotMult: 1.68, limbMult: 0.86,
    rpm: 940, magSize: 50, reloadTac: 2.45, reloadEmpty: 2.95,
    velocity: 510, drag: 0.0007, falloffStart: 22, falloffEnd: 62, minDmgRatio: 0.5,
    penetration: 0.52, fireModes: ['auto'],
    hipSpread: 0.019, adsSpread: 0.0046, moveSpread: 0.015, adsTime: 0.17, adsZoom: 1.24,
    recoilUp: 0.01, recoilSide: 0.0048, recoilRecover: 13.5,
    recoilPattern: buildRecoilPattern(50, 0.01, 0.005, 0.55, 0.3),
    soundClass: 'smg', weight: 2.9, color: 0x393a36, accent: 0x202226,
    shape: 'p90', barrelLen: 0.28, bodyLen: 0.42,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'laser'],
  },

  // ── LMGs (2) ───────────────────────────────────────────────────────────
  m249: {
    id: 'm249', name: 'M249 SAW', category: 'LMG', slotType: 'primary',
    ammo: AMMO_TYPE.AR_556, damage: 30, headshotMult: 1.75, limbMult: 0.84,
    rpm: 790, magSize: 100, reloadTac: 4.1, reloadEmpty: 4.8,
    velocity: 860, drag: 0.00045, falloffStart: 48, falloffEnd: 128, minDmgRatio: 0.58,
    penetration: 0.82, fireModes: ['auto'],
    hipSpread: 0.052, adsSpread: 0.0055, moveSpread: 0.048, adsTime: 0.38, adsZoom: 1.22,
    recoilUp: 0.018, recoilSide: 0.010, recoilRecover: 7.4,
    recoilPattern: buildRecoilPattern(60, 0.017, 0.011, 0.48, 0.9),
    soundClass: 'lmg', weight: 7.2, color: 0x2b2d2a, accent: 0x5c614c,
    shape: 'lmg', barrelLen: 0.58, bodyLen: 0.48,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'barrel', 'stock', 'laser'],
  },
  rpk: {
    id: 'rpk', name: 'RPK-74M Heavy', category: 'LMG', slotType: 'primary',
    ammo: AMMO_TYPE.AR_762, damage: 37, headshotMult: 1.85, limbMult: 0.82,
    rpm: 610, magSize: 75, reloadTac: 3.4, reloadEmpty: 4.1,
    velocity: 745, drag: 0.00048, falloffStart: 50, falloffEnd: 132, minDmgRatio: 0.6,
    penetration: 0.86, fireModes: ['auto'],
    hipSpread: 0.048, adsSpread: 0.0048, moveSpread: 0.042, adsTime: 0.34, adsZoom: 1.25,
    recoilUp: 0.021, recoilSide: 0.011, recoilRecover: 8.0,
    recoilPattern: buildRecoilPattern(50, 0.021, 0.011, 0.5, 1.9),
    soundClass: 'lmg', weight: 6.1, color: 0x272a2e, accent: 0x6f4325,
    shape: 'ak', barrelLen: 0.68, bodyLen: 0.46, hasWood: true,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'mag', 'stock', 'laser'],
  },

  // ── DMRs & SNIPERS (4) ─────────────────────────────────────────────────
  svd: {
    id: 'svd', name: 'SVD Dragunov', category: 'DMR', slotType: 'primary',
    ammo: AMMO_TYPE.SNIPER_338, damage: 68, headshotMult: 2.3, limbMult: 0.78,
    rpm: 240, magSize: 10, reloadTac: 2.55, reloadEmpty: 3.1,
    velocity: 890, drag: 0.00032, falloffStart: 85, falloffEnd: 240, minDmgRatio: 0.72,
    penetration: 1.0, fireModes: ['semi'],
    hipSpread: 0.056, adsSpread: 0.0014, moveSpread: 0.046, adsTime: 0.31, adsZoom: 3.2,
    recoilUp: 0.038, recoilSide: 0.008, recoilRecover: 7.2,
    recoilPattern: buildRecoilPattern(10, 0.038, 0.008, 1.1, 0.6),
    soundClass: 'dmr', weight: 4.8, color: 0x2d3033, accent: 0x70492a,
    shape: 'sniper', barrelLen: 0.76, bodyLen: 0.46, hasWood: true,
    defaultAttachments: { optic: 'optic_4x' }, compatibleSlots: ['optic', 'muzzle', 'mag', 'barrel', 'stock', 'laser'],
  },
  m14: {
    id: 'm14', name: 'M14 EBR Marksman', category: 'DMR', slotType: 'primary',
    ammo: AMMO_TYPE.AR_762, damage: 58, headshotMult: 2.2, limbMult: 0.8,
    rpm: 310, magSize: 20, reloadTac: 2.45, reloadEmpty: 3.0,
    velocity: 870, drag: 0.00034, falloffStart: 75, falloffEnd: 210, minDmgRatio: 0.68,
    penetration: 0.94, fireModes: ['semi'],
    hipSpread: 0.05, adsSpread: 0.0016, moveSpread: 0.04, adsTime: 0.28, adsZoom: 2.2,
    recoilUp: 0.032, recoilSide: 0.007, recoilRecover: 8.2,
    recoilPattern: buildRecoilPattern(20, 0.032, 0.007, 0.9, 1.3),
    soundClass: 'dmr', weight: 5.0, color: 0x3b3d3a, accent: 0x625a47,
    shape: 'fal', barrelLen: 0.7, bodyLen: 0.45,
    defaultAttachments: { optic: 'optic_4x' }, compatibleSlots: ['optic', 'muzzle', 'grip', 'mag', 'barrel', 'stock', 'laser'],
  },
  bolt_sniper: {
    id: 'bolt_sniper', name: 'SP-R 208 Bolt', category: 'SNIPER', slotType: 'primary',
    ammo: AMMO_TYPE.SNIPER_338, damage: 112, headshotMult: 2.65, limbMult: 0.72,
    rpm: 52, magSize: 5, reloadTac: 2.9, reloadEmpty: 3.55,
    velocity: 1080, drag: 0.00024, falloffStart: 130, falloffEnd: 380, minDmgRatio: 0.78,
    penetration: 1.2, fireModes: ['semi'], boltAction: true,
    hipSpread: 0.072, adsSpread: 0.0004, moveSpread: 0.055, adsTime: 0.42, adsZoom: 6.4,
    recoilUp: 0.058, recoilSide: 0.006, recoilRecover: 5.8,
    recoilPattern: buildRecoilPattern(5, 0.058, 0.005, 1.4, 0.1),
    soundClass: 'sniper', weight: 5.8, color: 0x343a31, accent: 0x1d2023,
    shape: 'sniper', barrelLen: 0.84, bodyLen: 0.48,
    defaultAttachments: { optic: 'optic_8x' }, compatibleSlots: ['optic', 'muzzle', 'mag', 'barrel', 'stock', 'laser'],
  },
  amr: {
    id: 'amr', name: 'HDR-50 Anti-Mat', category: 'SNIPER', slotType: 'primary',
    ammo: AMMO_TYPE.SNIPER_338, damage: 156, headshotMult: 3.0, limbMult: 0.75,
    rpm: 38, magSize: 5, reloadTac: 3.6, reloadEmpty: 4.3,
    velocity: 1240, drag: 0.00018, falloffStart: 190, falloffEnd: 520, minDmgRatio: 0.85,
    penetration: 1.8, fireModes: ['semi'], boltAction: true,
    hipSpread: 0.088, adsSpread: 0.0003, moveSpread: 0.07, adsTime: 0.5, adsZoom: 6.8,
    recoilUp: 0.082, recoilSide: 0.009, recoilRecover: 4.6,
    recoilPattern: buildRecoilPattern(5, 0.082, 0.009, 1.2, 2.5),
    soundClass: 'sniper_heavy', weight: 10.5, color: 0x26292d, accent: 0x766c55,
    shape: 'amr', barrelLen: 0.98, bodyLen: 0.54,
    defaultAttachments: { optic: 'optic_8x' }, compatibleSlots: ['optic', 'muzzle', 'mag', 'stock', 'laser'],
  },

  // ── SHOTGUNS (3) ───────────────────────────────────────────────────────
  pump_shotgun: {
    id: 'pump_shotgun', name: 'Model 870 Pump', category: 'SHOTGUN', slotType: 'primary',
    ammo: AMMO_TYPE.SHOTGUN_12G, damage: 18, pellets: 8, headshotMult: 1.5, limbMult: 0.85,
    rpm: 74, magSize: 8, reloadTac: 2.8, reloadEmpty: 3.3,
    velocity: 385, drag: 0.0014, falloffStart: 9, falloffEnd: 28, minDmgRatio: 0.25,
    penetration: 0.22, fireModes: ['semi'],
    hipSpread: 0.068, adsSpread: 0.044, moveSpread: 0.02, adsTime: 0.23, adsZoom: 1.15,
    recoilUp: 0.064, recoilSide: 0.014, recoilRecover: 7.5,
    recoilPattern: buildRecoilPattern(8, 0.064, 0.014, 0.8, 0.7),
    soundClass: 'shotgun', weight: 3.6, color: 0x24272a, accent: 0x6f472c,
    shape: 'shotgun', barrelLen: 0.56, bodyLen: 0.36, hasWood: true,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'stock', 'laser'],
  },
  auto_shotgun: {
    id: 'auto_shotgun', name: 'Benelli M4 Semi', category: 'SHOTGUN', slotType: 'primary',
    ammo: AMMO_TYPE.SHOTGUN_12G, damage: 15, pellets: 8, headshotMult: 1.45, limbMult: 0.85,
    rpm: 225, magSize: 7, reloadTac: 2.75, reloadEmpty: 3.25,
    velocity: 370, drag: 0.0015, falloffStart: 8, falloffEnd: 24, minDmgRatio: 0.22,
    penetration: 0.2, fireModes: ['semi'],
    hipSpread: 0.076, adsSpread: 0.05, moveSpread: 0.022, adsTime: 0.22, adsZoom: 1.15,
    recoilUp: 0.052, recoilSide: 0.016, recoilRecover: 8.2,
    recoilPattern: buildRecoilPattern(7, 0.052, 0.016, 0.9, 1.8),
    soundClass: 'shotgun', weight: 3.8, color: 0x2b2e31, accent: 0x4b4e52,
    shape: 'shotgun', barrelLen: 0.52, bodyLen: 0.38,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'grip', 'stock', 'laser'],
  },
  double_barrel: {
    id: 'double_barrel', name: '725 Double-Barrel', category: 'SHOTGUN', slotType: 'primary',
    ammo: AMMO_TYPE.SHOTGUN_12G, damage: 22, pellets: 8, headshotMult: 1.55, limbMult: 0.85,
    rpm: 190, magSize: 2, reloadTac: 1.9, reloadEmpty: 2.2,
    velocity: 420, drag: 0.0012, falloffStart: 12, falloffEnd: 34, minDmgRatio: 0.28,
    penetration: 0.28, fireModes: ['semi'],
    hipSpread: 0.058, adsSpread: 0.036, moveSpread: 0.018, adsTime: 0.2, adsZoom: 1.2,
    recoilUp: 0.078, recoilSide: 0.012, recoilRecover: 7.0,
    recoilPattern: buildRecoilPattern(2, 0.078, 0.012, 1.5, 0.2),
    soundClass: 'shotgun_heavy', weight: 3.4, color: 0x352c26, accent: 0x7a4c2d,
    shape: 'shotgun_db', barrelLen: 0.64, bodyLen: 0.32, hasWood: true,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'stock', 'laser'],
  },

  // ── PISTOLS (3) ────────────────────────────────────────────────────────
  glock: {
    id: 'glock', name: 'X16 Tactical', category: 'PISTOL', slotType: 'secondary',
    ammo: AMMO_TYPE.SMG_9MM, damage: 24, headshotMult: 1.7, limbMult: 0.86,
    rpm: 460, magSize: 17, reloadTac: 1.45, reloadEmpty: 1.8,
    velocity: 380, drag: 0.0009, falloffStart: 14, falloffEnd: 40, minDmgRatio: 0.45,
    penetration: 0.26, fireModes: ['semi'],
    hipSpread: 0.022, adsSpread: 0.0055, moveSpread: 0.016, adsTime: 0.13, adsZoom: 1.15,
    recoilUp: 0.018, recoilSide: 0.006, recoilRecover: 14.5,
    recoilPattern: buildRecoilPattern(17, 0.018, 0.006, 0.8, 0.5),
    soundClass: 'pistol', weight: 0.9, color: 0x26292e, accent: 0x3c4047,
    shape: 'pistol', barrelLen: 0.16, bodyLen: 0.2,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'mag', 'laser'],
  },
  revolver: {
    id: 'revolver', name: '.357 Magnum', category: 'PISTOL', slotType: 'secondary',
    ammo: AMMO_TYPE.SMG_45, damage: 64, headshotMult: 2.25, limbMult: 0.8,
    rpm: 145, magSize: 6, reloadTac: 2.45, reloadEmpty: 2.8,
    velocity: 480, drag: 0.0006, falloffStart: 22, falloffEnd: 58, minDmgRatio: 0.52,
    penetration: 0.58, fireModes: ['semi'],
    hipSpread: 0.032, adsSpread: 0.003, moveSpread: 0.024, adsTime: 0.17, adsZoom: 1.2,
    recoilUp: 0.056, recoilSide: 0.01, recoilRecover: 9.0,
    recoilPattern: buildRecoilPattern(6, 0.056, 0.01, 1.1, 1.2),
    soundClass: 'deagle', weight: 1.35, color: 0x9aa2aa, accent: 0x4b2f1c,
    shape: 'revolver', barrelLen: 0.22, bodyLen: 0.2, hasWood: true,
    defaultAttachments: {}, compatibleSlots: ['optic', 'barrel', 'laser'],
  },
  deagle: {
    id: 'deagle', name: '.50 GS Desert', category: 'PISTOL', slotType: 'secondary',
    ammo: AMMO_TYPE.SMG_45, damage: 58, headshotMult: 2.15, limbMult: 0.82,
    rpm: 210, magSize: 7, reloadTac: 1.95, reloadEmpty: 2.35,
    velocity: 470, drag: 0.00065, falloffStart: 20, falloffEnd: 54, minDmgRatio: 0.5,
    penetration: 0.62, fireModes: ['semi'],
    hipSpread: 0.034, adsSpread: 0.0036, moveSpread: 0.026, adsTime: 0.18, adsZoom: 1.2,
    recoilUp: 0.052, recoilSide: 0.012, recoilRecover: 8.8,
    recoilPattern: buildRecoilPattern(7, 0.052, 0.012, 1.0, 2.2),
    soundClass: 'deagle', weight: 1.85, color: 0xb7bdc4, accent: 0x202327,
    shape: 'deagle', barrelLen: 0.22, bodyLen: 0.24,
    defaultAttachments: {}, compatibleSlots: ['optic', 'muzzle', 'mag', 'laser'],
  },

  // ── LAUNCHER (1) ───────────────────────────────────────────────────────
  rpg7: {
    id: 'rpg7', name: 'RPG-7 Launcher', category: 'LAUNCHER', slotType: 'primary',
    ammo: AMMO_TYPE.ROCKET, damage: 240, splashRadius: 9.5, headshotMult: 1.0, limbMult: 1.0,
    rpm: 24, magSize: 1, reloadTac: 3.1, reloadEmpty: 3.1,
    velocity: 115, drag: 0.0002, falloffStart: 999, falloffEnd: 999, minDmgRatio: 1.0,
    penetration: 0.0, fireModes: ['semi'], explosive: true,
    hipSpread: 0.018, adsSpread: 0.004, moveSpread: 0.02, adsTime: 0.48, adsZoom: 1.6,
    recoilUp: 0.09, recoilSide: 0.015, recoilRecover: 5.0,
    recoilPattern: [[0, 0.09]],
    soundClass: 'rpg', weight: 7.0, color: 0x3b4135, accent: 0x6e4729,
    shape: 'rpg', barrelLen: 0.92, bodyLen: 0.56, hasWood: true,
    defaultAttachments: {}, compatibleSlots: [],
  },

  // ── MELEE (1) ──────────────────────────────────────────────────────────
  knife: {
    id: 'knife', name: 'Combat Knife', category: 'MELEE', slotType: 'melee',
    ammo: AMMO_TYPE.NONE, damage: 55, range: 2.6, rpm: 95, magSize: 0,
    soundClass: 'melee', weight: 0.4, color: 0x2f3439, accent: 0x8b959e,
    shape: 'knife', barrelLen: 0.2, bodyLen: 0.14,
    defaultAttachments: {}, compatibleSlots: [],
  },

  // ── THROWABLES (5) ─────────────────────────────────────────────────────
  frag: { id: 'frag', name: 'M67 Frag Grenade', category: 'THROWABLE', slotType: 'throwable', throwType: 'frag', damage: 185, splashRadius: 8.5, fuseTime: 3.4, soundClass: 'throw', weight: 0.4 },
  smoke: { id: 'smoke', name: 'M18 Smoke', category: 'THROWABLE', slotType: 'throwable', throwType: 'smoke', duration: 15.0, splashRadius: 9.0, fuseTime: 1.8, soundClass: 'throw', weight: 0.4 },
  flashbang: { id: 'flashbang', name: 'M84 Flashbang', category: 'THROWABLE', slotType: 'throwable', throwType: 'flash', duration: 4.0, splashRadius: 14.0, fuseTime: 1.5, soundClass: 'throw', weight: 0.35 },
  stun: { id: 'stun', name: 'Concussion Stun', category: 'THROWABLE', slotType: 'throwable', throwType: 'stun', duration: 4.5, splashRadius: 10.5, fuseTime: 1.6, soundClass: 'throw', weight: 0.35 },
  molotov: { id: 'molotov', name: 'Molotov Cocktail', category: 'THROWABLE', slotType: 'throwable', throwType: 'molotov', damage: 28, duration: 7.5, splashRadius: 5.5, fuseTime: 0.2, soundClass: 'throw', weight: 0.5 },

  // ── TACTICAL (1) ───────────────────────────────────────────────────────
  heartbeat: { id: 'heartbeat', name: 'Heartbeat Sensor', category: 'TACTICAL', slotType: 'tactical', range: 50, pulseCooldown: 2.2, soundClass: 'ui', weight: 0.6 },
});

export const WEAPON_LIST = Object.values(WEAPONS);
export const FIREARM_LIST = WEAPON_LIST.filter((w) => ['AR', 'SMG', 'LMG', 'DMR', 'SNIPER', 'SHOTGUN', 'PISTOL', 'LAUNCHER'].includes(w.category));
export const THROWABLE_LIST = WEAPON_LIST.filter((w) => w.category === 'THROWABLE');
