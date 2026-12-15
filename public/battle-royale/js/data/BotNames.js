/**
 * Realistic tactical callsigns, camo variants, faction palettes,
 * AI personalities, and 4 tuned difficulty presets.
 */

export const BOT_NAMES = [
  'Ghost_77', 'ViperSix', 'Kestrel', 'Nomad_9', 'Cinder', 'RaptorZero', 'Frostbite', 'Warden',
  'Spectre', 'Blackout', 'Cobalt_2', 'DeltaFox', 'Harbinger', 'Jackal', 'Maverick', 'Sable',
  'Bishop_X', 'Rook', 'Paladin', 'Outlaw_13', 'Talon', 'Crossfire', 'Ash_Actual', 'Reaper_K',
  'Banshee', 'Strider', 'Ironclad', 'Valkyrie', 'EchoFour', 'Sierra', 'Tango_08', 'Coyote',
  'Hawkeye', 'Phantom', 'Striker', 'Tempest', 'Avalanche', 'Bastion', 'Caliber', 'Deadeye',
  'Eclipse', 'Falconer', 'Goliath', 'Horizon', 'Inferno', 'Javelin', 'Kodiak', 'Longbow',
  'Mercenary', 'Nightfall', 'Obsidian', 'Sentinel', 'Overwatch', 'Pathfinder', 'Quicksilver', 'Riptide',
  'Scythe', 'Titan_6', 'Vanguard', 'Wildcard', 'Xiphos', 'Zephyr', 'AlphaWolf', 'BravoLead',
  'Charlie9', 'Dagger_1', 'Enforcer', 'Firebrand', 'Grim_S', 'Huntsman', 'Iceman', 'Jester',
  'Kraken', 'Lynx_04', 'Monarch', 'Nautilus', 'Onyx_Two', 'Pioneer', 'Quarry', 'Ranger_V',
  'Shadow_3', 'Thorn', 'Umbra', 'Vector99', 'Warhawk', 'Xeno', 'Yankee', 'ZeroHour',
  'Aegis', 'Bolt_12', 'Cipher', 'Dune', 'Ember', 'Flint', 'Garrison', 'Havoc',
  'Invictus', 'Junco', 'Kilo_7', 'Lancer', 'Mirage', 'Nebula', 'Oracle', 'Pulse',
];

export const BOT_CALLOUTS = {
  contact: ['Contact front!', 'Enemy spotted!', 'Eyes on hostile!', 'Tango moving!'],
  reload: ['Reloading, cover me!', 'Changing mag!', 'Dry! Reloading!'],
  frag: ['Frag out!', 'Sending grenade!', 'Clear the room!'],
  hurt: ['Taking fire!', 'Armor cracked!', 'I need cover!'],
  kill: ['Target neutralized.', 'Hostile down.', 'Clean shot.'],
  zone: ['Gas is moving, rotate!', 'Push inside the circle!'],
};

export const CAMO_PALETTES = [
  { name: 'Woodland', uniform: 0x3b4d32, gear: 0x2a3126, helmet: 0x36442f, accent: 0x5c694a },
  { name: 'Desert', uniform: 0xa68e68, gear: 0x6b5c42, helmet: 0x8f7b58, accent: 0xc2ab85 },
  { name: 'Urban', uniform: 0x4b5159, gear: 0x25282c, helmet: 0x393f47, accent: 0x6e7680 },
  { name: 'Arctic', uniform: 0xc4ccd1, gear: 0x48535c, helmet: 0xadb8bf, accent: 0x6c7a86 },
  { name: 'NightOps', uniform: 0x1e2228, gear: 0x14171c, helmet: 0x232930, accent: 0x3d4854 },
  { name: 'Ranger', uniform: 0x4f4635, gear: 0x2d2922, helmet: 0x453e31, accent: 0x736347 },
  { name: 'Multicam', uniform: 0x636647, gear: 0x444232, helmet: 0x54563d, accent: 0x88815f },
  { name: 'SquadBlue', uniform: 0x35536b, gear: 0x223342, helmet: 0x2f4b61, accent: 0x58a2d6 },
];

export const AI_PERSONALITIES = {
  rusher: { key: 'rusher', preferredCats: ['SMG', 'SHOTGUN', 'AR'], engageDist: 42, aggression: 0.9, lootFocus: 0.45, coverWeight: 0.4, campChance: 0.05 },
  sniper: { key: 'sniper', preferredCats: ['SNIPER', 'DMR', 'AR'], engageDist: 175, aggression: 0.45, lootFocus: 0.55, coverWeight: 0.8, campChance: 0.55 },
  camper: { key: 'camper', preferredCats: ['SHOTGUN', 'LMG', 'AR'], engageDist: 65, aggression: 0.3, lootFocus: 0.65, coverWeight: 0.95, campChance: 0.72 },
  looter: { key: 'looter', preferredCats: ['AR', 'SMG', 'LMG'], engageDist: 58, aggression: 0.4, lootFocus: 0.92, coverWeight: 0.65, campChance: 0.2 },
  tactician: { key: 'tactician', preferredCats: ['AR', 'DMR', 'SMG'], engageDist: 92, aggression: 0.72, lootFocus: 0.7, coverWeight: 0.85, campChance: 0.22 },
};

export const PERSONALITY_LIST = Object.values(AI_PERSONALITIES);

// Tuned human-like AI difficulties (no wallhacks, realistic reaction ms and spread!)
export const AI_DIFFICULTIES = {
  rookie: { key: 'rookie', reactionMs: 600, aimErrorDeg: 5.6, burstLen: 3, recoilControl: 0.38, visionRange: 105, hearingMult: 0.75, decisionScore: 0.55, healThreshold: 40, flankChance: 0.15, grenadeChance: 0.05 },
  regular: { key: 'regular', reactionMs: 400, aimErrorDeg: 3.4, burstLen: 5, recoilControl: 0.6, visionRange: 135, hearingMult: 1.0, decisionScore: 0.75, healThreshold: 55, flankChance: 0.35, grenadeChance: 0.14 },
  veteran: { key: 'veteran', reactionMs: 260, aimErrorDeg: 2.0, burstLen: 7, recoilControl: 0.78, visionRange: 165, hearingMult: 1.2, decisionScore: 0.88, healThreshold: 65, flankChance: 0.55, grenadeChance: 0.24 },
  elite: { key: 'elite', reactionMs: 160, aimErrorDeg: 1.15, burstLen: 9, recoilControl: 0.9, visionRange: 195, hearingMult: 1.38, decisionScore: 0.98, healThreshold: 72, flankChance: 0.72, grenadeChance: 0.36 },
};
