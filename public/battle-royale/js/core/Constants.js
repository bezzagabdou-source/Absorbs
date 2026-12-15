/**
 * Global constants for BLACKZONE: WARFRONT (4km x 4km Tactical Battle Royale).
 * Shared across main thread, Web Workers, physics, rendering, AI, and UI.
 */

export const GAME_TITLE = 'BLACKZONE: WARFRONT';
export const GAME_VERSION = '1.0.0-phase1';

// Fixed deterministic world seed so the 4km map is identical every match
export const WORLD_SEED = 0x5A7E3C19;

// Playable map dimensions (meters): -2048 .. +2048 on X and Z
export const MAP_SIZE = 4096;
export const MAP_HALF = MAP_SIZE * 0.5;
export const CHUNK_SIZE = 128;
export const CHUNKS_PER_SIDE = MAP_SIZE / CHUNK_SIZE; // 32 x 32 = 1024 chunks

// Sea level & terrain elevation bounds
export const WATER_LEVEL = 0.0;
export const MIN_TERRAIN_HEIGHT = -26.0;
export const MAX_TERRAIN_HEIGHT = 172.0;

// Fixed simulation timestep (60 Hz)
export const FIXED_DT = 1 / 60;
export const MAX_FRAME_DT = 0.05; // Clamp frame spikes to prevent spiral of death

// Biome IDs
export const BIOME = Object.freeze({
  OCEAN: 0,
  BEACH: 1,
  GRASSLAND: 2,
  PINE_FOREST: 3,
  DECIDUOUS_FOREST: 4,
  MOUNTAIN: 5,
  SNOW: 6,
  DESERT_CANYON: 7,
  SWAMP: 8,
});

export const BIOME_NAMES = [
  'Ocean',
  'Coastline',
  'Dry Grassland',
  'Pine Forest',
  'Deciduous Forest',
  'Rocky Mountains',
  'Snow Peaks',
  'Desert Canyon',
  'Swamp Marsh',
];

// Surface material IDs for audio footsteps, bullet impacts, penetration, decals
export const SURFACE = Object.freeze({
  GRASS: 0,
  DIRT: 1,
  SAND: 2,
  ROCK: 3,
  SNOW: 4,
  WATER: 5,
  WOOD: 6,
  METAL: 7,
  CONCRETE: 8,
  ASPHALT: 9,
  GLASS: 10,
  BRICK: 11,
  MUD: 12,
  FLESH: 13,
});

// Penetration thickness multipliers & damage retention per surface
export const SURFACE_PENETRATION = Object.freeze({
  [SURFACE.WOOD]: { canPenetrate: true, cost: 0.35, retention: 0.72 },
  [SURFACE.GLASS]: { canPenetrate: true, cost: 0.08, retention: 0.92 },
  [SURFACE.METAL]: { canPenetrate: true, cost: 0.55, retention: 0.58 },
  [SURFACE.BRICK]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.CONCRETE]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.ROCK]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.DIRT]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.GRASS]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.SAND]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.SNOW]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.ASPHALT]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.MUD]: { canPenetrate: false, cost: 2.0, retention: 0.0 },
  [SURFACE.WATER]: { canPenetrate: true, cost: 0.5, retention: 0.5 },
  [SURFACE.FLESH]: { canPenetrate: false, cost: 1.0, retention: 0.0 },
});

// Rarity tiers with vivid AAA color coding
export const RARITY = Object.freeze({
  COMMON: { id: 0, key: 'common', label: 'Common', color: '#b9c2c9', hex: 0xb9c2c9, mult: 1.0 },
  UNCOMMON: { id: 1, key: 'uncommon', label: 'Uncommon', color: '#45d483', hex: 0x45d483, mult: 1.06 },
  RARE: { id: 2, key: 'rare', label: 'Rare', color: '#3b9eff', hex: 0x3b9eff, mult: 1.12 },
  EPIC: { id: 3, key: 'epic', label: 'Epic', color: '#b86dff', hex: 0xb86dff, mult: 1.18 },
  LEGENDARY: { id: 4, key: 'legendary', label: 'Legendary', color: '#ffb020', hex: 0xffb020, mult: 1.26 },
});
export const RARITY_LIST = [RARITY.COMMON, RARITY.UNCOMMON, RARITY.RARE, RARITY.EPIC, RARITY.LEGENDARY];

// Ammo caliber categories
export const AMMO_TYPE = Object.freeze({
  AR_556: '5.56mm',
  AR_762: '7.62mm',
  SMG_9MM: '9mm',
  SMG_45: '.45 ACP',
  SNIPER_338: '.338 Mag',
  SHOTGUN_12G: '12 Gauge',
  ROCKET: 'RPG-7',
  NONE: 'none',
});

// Safe-zone 7 phases (radius in meters, wait seconds, shrink seconds, DPS)
export const ZONE_PHASES = Object.freeze([
  { phase: 1, radius: 1550, waitTime: 55, shrinkTime: 50, dps: 1.0, label: 'Zone 1' },
  { phase: 2, radius: 1050, waitTime: 45, shrinkTime: 45, dps: 2.0, label: 'Zone 2' },
  { phase: 3, radius: 660, waitTime: 38, shrinkTime: 40, dps: 3.5, label: 'Zone 3' },
  { phase: 4, radius: 390, waitTime: 32, shrinkTime: 35, dps: 5.5, label: 'Zone 4' },
  { phase: 5, radius: 210, waitTime: 26, shrinkTime: 30, dps: 8.5, label: 'Zone 5' },
  { phase: 6, radius: 95, waitTime: 22, shrinkTime: 25, dps: 12.0, label: 'Zone 6' },
  { phase: 7, radius: 0, waitTime: 18, shrinkTime: 22, dps: 18.0, label: 'Final Zone' },
]);

// Time-of-day presets
export const TIME_PRESETS = Object.freeze({
  dawn: { label: 'Dawn', elevation: 8, azimuth: 112, sunColor: 0xffb380, sunIntensity: 2.2, skyTurbidity: 6, rayleigh: 2.4, ambient: 0x5d6e8f, ambientInt: 0.62, fogColor: 0xcfa58e, fogDensity: 0.00055, stars: 0.15, night: 0.25 },
  noon: { label: 'Noon', elevation: 62, azimuth: 150, sunColor: 0xfff5e4, sunIntensity: 3.4, skyTurbidity: 2.6, rayleigh: 1.35, ambient: 0x99bce0, ambientInt: 0.72, fogColor: 0xaec8df, fogDensity: 0.00032, stars: 0.0, night: 0.0 },
  golden: { label: 'Golden Hour', elevation: 14, azimuth: 248, sunColor: 0xffbd6d, sunIntensity: 3.0, skyTurbidity: 4.5, rayleigh: 2.1, ambient: 0x8d82a3, ambientInt: 0.6, fogColor: 0xd9a87c, fogDensity: 0.00042, stars: 0.05, night: 0.08 },
  dusk: { label: 'Dusk', elevation: 3, azimuth: 264, sunColor: 0xff7b4d, sunIntensity: 1.4, skyTurbidity: 8.5, rayleigh: 3.1, ambient: 0x4b4c73, ambientInt: 0.48, fogColor: 0x6e5975, fogDensity: 0.00062, stars: 0.5, night: 0.55 },
  night: { label: 'Night', elevation: -14, azimuth: 205, sunColor: 0x7ea5d9, sunIntensity: 0.62, skyTurbidity: 1.8, rayleigh: 0.8, ambient: 0x26354d, ambientInt: 0.42, fogColor: 0x101826, fogDensity: 0.00068, stars: 1.0, night: 1.0 },
});

// Weather presets
export const WEATHER_PRESETS = Object.freeze({
  clear: { label: 'Clear', fogMult: 1.0, cloudCover: 0.38, rain: 0.0, wetness: 0.0, wind: 1.0, snow: 0.0, sunMult: 1.0 },
  overcast: { label: 'Overcast', fogMult: 1.35, cloudCover: 0.82, rain: 0.0, wetness: 0.15, wind: 1.4, snow: 0.0, sunMult: 0.62 },
  rain: { label: 'Rain', fogMult: 1.75, cloudCover: 0.9, rain: 1.0, wetness: 0.85, wind: 2.1, snow: 0.15, sunMult: 0.46 },
  fog: { label: 'Heavy Fog', fogMult: 3.1, cloudCover: 0.68, rain: 0.0, wetness: 0.25, wind: 0.7, snow: 0.1, sunMult: 0.55 },
  snow: { label: 'Mountain Snow', fogMult: 1.65, cloudCover: 0.78, rain: 0.0, wetness: 0.3, wind: 1.8, snow: 1.0, sunMult: 0.75 },
});

// Quality presets controlling LOD, shadows, textures, post-processing, particles
export const QUALITY_PRESETS = Object.freeze({
  low: {
    name: 'Low',
    pixelRatio: 0.85,
    textureSize: 256,
    viewDistance: 680,
    chunkLod0: 150,
    chunkLod1: 320,
    chunkLod2: 650,
    shadowCascades: 1,
    shadowMapSize: 1024,
    shadowsEnabled: true,
    useAO: false,
    useBloom: false,
    useFXAA: false,
    useSMAA: false,
    useMotionBlur: false,
    useGodRays: false,
    treeCount: 900,
    grassCount: 1600,
    bushCount: 600,
    rockCount: 450,
    rainParticles: 900,
    maxDecals: 40,
    maxParticles: 180,
    waterResolution: 48,
    terrainSegmentsLod0: 24,
    terrainSegmentsLod1: 12,
    terrainSegmentsLod2: 6,
    aiFullRange: 100,
    useRTTScope: false,
  },
  medium: {
    name: 'Medium',
    pixelRatio: 1.0,
    textureSize: 512,
    viewDistance: 980,
    chunkLod0: 220,
    chunkLod1: 480,
    chunkLod2: 960,
    shadowCascades: 2,
    shadowMapSize: 1024,
    shadowsEnabled: true,
    useAO: false,
    useBloom: true,
    useFXAA: true,
    useSMAA: false,
    useMotionBlur: false,
    useGodRays: true,
    treeCount: 2200,
    grassCount: 4500,
    bushCount: 1400,
    rockCount: 900,
    rainParticles: 2200,
    maxDecals: 80,
    maxParticles: 340,
    waterResolution: 72,
    terrainSegmentsLod0: 32,
    terrainSegmentsLod1: 16,
    terrainSegmentsLod2: 8,
    aiFullRange: 130,
    useRTTScope: true,
  },
  high: {
    name: 'High',
    pixelRatio: 1.25,
    textureSize: 512,
    viewDistance: 1350,
    chunkLod0: 300,
    chunkLod1: 680,
    chunkLod2: 1320,
    shadowCascades: 3,
    shadowMapSize: 2048,
    shadowsEnabled: true,
    useAO: false, // Screen-space GTAO available as Ultra toggle for stable 60 FPS on mid-range GPUs
    useBloom: true,
    useFXAA: false,
    useSMAA: true,
    useMotionBlur: false,
    useGodRays: true,
    treeCount: 3800,
    grassCount: 9000,
    bushCount: 2400,
    rockCount: 1400,
    rainParticles: 4000,
    maxDecals: 140,
    maxParticles: 520,
    waterResolution: 96,
    terrainSegmentsLod0: 40,
    terrainSegmentsLod1: 20,
    terrainSegmentsLod2: 10,
    aiFullRange: 150,
    useRTTScope: true,
  },
  ultra: {
    name: 'Ultra',
    pixelRatio: 1.5,
    textureSize: 1024,
    viewDistance: 1850,
    chunkLod0: 380,
    chunkLod1: 860,
    chunkLod2: 1750,
    shadowCascades: 4,
    shadowMapSize: 2048,
    shadowsEnabled: true,
    useAO: true,
    useBloom: true,
    useFXAA: false,
    useSMAA: true,
    useMotionBlur: true,
    useGodRays: true,
    treeCount: 5400,
    grassCount: 14000,
    bushCount: 3600,
    rockCount: 2000,
    rainParticles: 6500,
    maxDecals: 220,
    maxParticles: 800,
    waterResolution: 128,
    terrainSegmentsLod0: 48,
    terrainSegmentsLod1: 24,
    terrainSegmentsLod2: 12,
    aiFullRange: 180,
    useRTTScope: true,
  },
});

// Match states
export const MATCH_STATE = Object.freeze({
  LOADING: 'loading',
  MENU: 'menu',
  PLANE: 'plane',
  FREEFALL: 'freefall',
  PARACHUTE: 'parachute',
  ACTIVE: 'active',
  GULAG: 'gulag',
  SPECTATE: 'spectate',
  VICTORY: 'victory',
  DEFEAT: 'defeat',
});

// Player stance dimensions (meters)
export const STANCE = Object.freeze({
  STAND: { id: 0, height: 1.82, eyeHeight: 1.66, radius: 0.36, speed: 5.4, sprintSpeed: 8.6 },
  CROUCH: { id: 1, height: 1.24, eyeHeight: 1.08, radius: 0.36, speed: 3.1, sprintSpeed: 3.9 },
  PRONE: { id: 2, height: 0.52, eyeHeight: 0.38, radius: 0.38, speed: 1.45, sprintSpeed: 1.45 },
  SLIDE: { id: 3, height: 0.92, eyeHeight: 0.76, radius: 0.36, speed: 10.2, sprintSpeed: 10.2 },
  SWIM: { id: 4, height: 1.4, eyeHeight: 0.28, radius: 0.38, speed: 3.8, sprintSpeed: 5.2 },
});

// Match rules defaults
export const TOTAL_PARTICIPANTS = 100;
export const GRAVITY = -23.5; // Tuned for snappy FPS jump feel
export const PLAYER_MAX_HP = 100;
export const ARMOR_PER_PLATE = 50;
export const MAX_ARMOR_PLATES = 3; // 150 max armor
export const DEFAULT_KEYBINDS = Object.freeze({
  forward: 'KeyW',
  backward: 'KeyS',
  left: 'KeyA',
  right: 'KeyD',
  jump: 'Space',
  sprint: 'ShiftLeft',
  crouch: 'KeyC',
  prone: 'ControlLeft',
  reload: 'KeyR',
  interact: 'KeyE',
  leanLeft: 'KeyQ',
  leanRight: 'KeyX',
  map: 'KeyM',
  inventory: 'Tab',
  grenade: 'KeyG',
  melee: 'KeyV',
  fireMode: 'KeyB',
  armorPlate: 'Digit4',
  heal: 'Digit5',
  inspect: 'KeyI',
  perspective: 'KeyP',
  slot1: 'Digit1',
  slot2: 'Digit2',
  slot3: 'Digit3',
  debug: 'F3',
  buyStation: 'KeyF',
  heartbeat: 'KeyH',
});

// Collision layer bitmasks
export const LAYER = Object.freeze({
  TERRAIN: 1 << 0,
  WORLD: 1 << 1,
  PROP: 1 << 2,
  DOOR: 1 << 3,
  ACTOR: 1 << 4,
  TRIGGER: 1 << 5,
});

// Gulag arena center (high underground/remote box well outside the main island)
export const GULAG_CENTER = Object.freeze({ x: 0, y: 260, z: 0 });
