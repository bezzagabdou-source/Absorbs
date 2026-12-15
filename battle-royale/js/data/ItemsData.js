import { AMMO_TYPE } from '../core/Constants.js';
import { FIREARM_LIST, ATTACHMENT_LIST } from './WeaponsData.js';

/**
 * Complete loot catalog covering weapons, ammo, attachments, armor, helmets,
 * backpacks, medical supplies, throwables, keycards, gas masks, and cash.
 */
export const ITEMS = {
  armor_plate: { id: 'armor_plate', category: 'armor', name: 'Armor Plate', weight: 0.8, maxStack: 8, icon: '🛡', rarity: 1 },
  helmet_1: { id: 'helmet_1', category: 'helmet', name: 'Tactical Helmet L1', level: 1, hsReduction: 0.22, weight: 1.0, maxStack: 1, icon: '⛑', rarity: 0 },
  helmet_2: { id: 'helmet_2', category: 'helmet', name: 'Ballistic Helmet L2', level: 2, hsReduction: 0.36, weight: 1.3, maxStack: 1, icon: '⛑', rarity: 2 },
  helmet_3: { id: 'helmet_3', category: 'helmet', name: 'Juggernaut Helmet L3', level: 3, hsReduction: 0.52, weight: 1.7, maxStack: 1, icon: '⛑', rarity: 4 },
  backpack_1: { id: 'backpack_1', category: 'backpack', name: 'Light Pack L1', level: 1, slots: 10, maxWeight: 28, weight: 0, maxStack: 1, icon: '🎒', rarity: 0 },
  backpack_2: { id: 'backpack_2', category: 'backpack', name: 'Assault Pack L2', level: 2, slots: 14, maxWeight: 42, weight: 0, maxStack: 1, icon: '🎒', rarity: 2 },
  backpack_3: { id: 'backpack_3', category: 'backpack', name: 'Ruck Pack L3', level: 3, slots: 18, maxWeight: 58, weight: 0, maxStack: 1, icon: '🎒', rarity: 3 },
  bandage: { id: 'bandage', category: 'med', name: 'Field Bandage', heal: 25, useTime: 2.2, weight: 0.2, maxStack: 10, icon: '🩹', rarity: 0 },
  medkit: { id: 'medkit', category: 'med', name: 'Medkit', heal: 75, useTime: 4.5, weight: 0.8, maxStack: 3, icon: '➕', rarity: 2 },
  adrenaline: { id: 'adrenaline', category: 'med', name: 'Adrenaline Stim', heal: 40, boost: 12, useTime: 1.8, weight: 0.3, maxStack: 4, icon: '💉', rarity: 3 },
  gas_mask: { id: 'gas_mask', category: 'gear', name: 'Gas Mask', durability: 18, weight: 0.9, maxStack: 1, icon: '😷', rarity: 2 },
  keycard_mil: { id: 'keycard_mil', category: 'key', name: 'Bunker Keycard', weight: 0.05, maxStack: 3, icon: '🔑', rarity: 4 },
  cash_stack: { id: 'cash_stack', category: 'cash', name: 'Cash Stack', value: 500, weight: 0, maxStack: 99, icon: '💵', rarity: 1 },
  cash_gold: { id: 'cash_gold', category: 'cash', name: 'Gold Bar Bundle', value: 1500, weight: 0, maxStack: 99, icon: '💰', rarity: 3 },

  // Throwables
  frag: { id: 'frag', category: 'throwable', name: 'M67 Frag', weight: 0.4, maxStack: 4, icon: '💣', rarity: 1 },
  smoke: { id: 'smoke', category: 'throwable', name: 'M18 Smoke', weight: 0.4, maxStack: 4, icon: '💨', rarity: 1 },
  flashbang: { id: 'flashbang', category: 'throwable', name: 'M84 Flashbang', weight: 0.35, maxStack: 4, icon: '⚡', rarity: 1 },
  stun: { id: 'stun', category: 'throwable', name: 'Stun Grenade', weight: 0.35, maxStack: 4, icon: '✦', rarity: 1 },
  molotov: { id: 'molotov', category: 'throwable', name: 'Molotov', weight: 0.5, maxStack: 3, icon: '🔥', rarity: 2 },

  // Ammo boxes
  ammo_556: { id: 'ammo_556', category: 'ammo', ammoType: AMMO_TYPE.AR_556, count: 45, name: '5.56mm Ammo', weight: 0.015, maxStack: 240, icon: '▪', rarity: 0 },
  ammo_762: { id: 'ammo_762', category: 'ammo', ammoType: AMMO_TYPE.AR_762, count: 36, name: '7.62mm Ammo', weight: 0.02, maxStack: 210, icon: '▪', rarity: 0 },
  ammo_9mm: { id: 'ammo_9mm', category: 'ammo', ammoType: AMMO_TYPE.SMG_9MM, count: 48, name: '9mm Ammo', weight: 0.01, maxStack: 280, icon: '▪', rarity: 0 },
  ammo_45: { id: 'ammo_45', category: 'ammo', ammoType: AMMO_TYPE.SMG_45, count: 36, name: '.45 ACP Ammo', weight: 0.014, maxStack: 200, icon: '▪', rarity: 0 },
  ammo_338: { id: 'ammo_338', category: 'ammo', ammoType: AMMO_TYPE.SNIPER_338, count: 16, name: '.338 Mag Ammo', weight: 0.035, maxStack: 60, icon: '▪', rarity: 1 },
  ammo_12g: { id: 'ammo_12g', category: 'ammo', ammoType: AMMO_TYPE.SHOTGUN_12G, count: 16, name: '12G Shells', weight: 0.03, maxStack: 64, icon: '▪', rarity: 0 },
  ammo_rpg: { id: 'ammo_rpg', category: 'ammo', ammoType: AMMO_TYPE.ROCKET, count: 2, name: 'RPG-7 Rocket', weight: 1.4, maxStack: 6, icon: '🚀', rarity: 3 },
};

// Register all firearms and attachments into ITEMS map automatically
for (const w of FIREARM_LIST) {
  ITEMS[`wpn_${w.id}`] = {
    id: `wpn_${w.id}`,
    weaponId: w.id,
    category: 'weapon',
    name: w.name,
    weight: w.weight,
    maxStack: 1,
    icon: w.category === 'SNIPER' || w.category === 'DMR' ? '◎' : w.category === 'LAUNCHER' ? '🚀' : '▄︻デ══━一',
    rarity: w.category === 'LAUNCHER' || w.id === 'amr' ? 3 : w.category === 'SNIPER' || w.category === 'LMG' ? 2 : 0,
  };
}

for (const a of ATTACHMENT_LIST) {
  ITEMS[`att_${a.id}`] = {
    id: `att_${a.id}`,
    attachmentId: a.id,
    slot: a.slot,
    category: 'attachment',
    name: a.name,
    weight: 0.25,
    maxStack: 1,
    icon: a.slot === 'optic' ? '⊕' : a.slot === 'muzzle' ? '═' : '⊞',
    rarity: a.rarity || 1,
  };
}

export const AMMO_ITEM_BY_TYPE = Object.freeze({
  [AMMO_TYPE.AR_556]: 'ammo_556',
  [AMMO_TYPE.AR_762]: 'ammo_762',
  [AMMO_TYPE.SMG_9MM]: 'ammo_9mm',
  [AMMO_TYPE.SMG_45]: 'ammo_45',
  [AMMO_TYPE.SNIPER_338]: 'ammo_338',
  [AMMO_TYPE.SHOTGUN_12G]: 'ammo_12g',
  [AMMO_TYPE.ROCKET]: 'ammo_rpg',
});

// Weighted rarity probabilities by POI tier (tier 1 = rural/farm, tier 2 = town/industrial, tier 3 = military/high)
export const TIER_RARITY_WEIGHTS = Object.freeze({
  1: [0.58, 0.27, 0.11, 0.035, 0.005],
  2: [0.34, 0.34, 0.21, 0.085, 0.025],
  3: [0.16, 0.26, 0.31, 0.19, 0.08],
  supply: [0.0, 0.0, 0.2, 0.42, 0.38],
});

// Buy-station items & prices
export const BUY_STATION_CATALOG = Object.freeze([
  { id: 'buy_armor_bundle', name: 'Armor Plate x3', price: 1500, itemId: 'armor_plate', count: 3, desc: 'Replenish armor plates' },
  { id: 'buy_medkit', name: 'Medkit', price: 1200, itemId: 'medkit', count: 1, desc: 'Restores 75 HP' },
  { id: 'buy_gas_mask', name: 'Gas Mask', price: 2000, itemId: 'gas_mask', count: 1, desc: 'Blocks safe-zone gas for 18s' },
  { id: 'buy_uav', name: 'UAV Sweep', price: 4000, special: 'uav', desc: 'Reveals nearby enemies for 25s' },
  { id: 'buy_loadout', name: 'Loadout Drop', price: 6500, special: 'loadout', desc: 'Calls an epic weapon crate' },
  { id: 'buy_helmet3', name: 'Ballistic Helmet L3', price: 3000, itemId: 'helmet_3', count: 1, desc: '52% headshot mitigation' },
  { id: 'buy_backpack3', name: 'Ruck Pack L3', price: 2500, itemId: 'backpack_3', count: 1, desc: 'Maximum inventory capacity' },
  { id: 'buy_ammo_box', name: 'Munitions Crate', price: 2200, special: 'ammo_full', desc: 'Refills all weapon ammo' },
]);
