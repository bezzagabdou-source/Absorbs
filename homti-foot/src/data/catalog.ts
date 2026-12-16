import type {
  PlayerAppearance,
  PlayerData,
  ShopItem,
  TeamData,
  VehicleModelSpec,
} from '../core/types.ts';

/**
 * Algerian vehicle fleet specifications (kitbashed stylized low-poly models).
 * License plates carry authentic Algerian wilaya codes (16 Alger, 31 Oran, 25 Constantine, etc.).
 */
export const VEHICLE_FLEET: Record<string, VehicleModelSpec> = {
  sandero_stepway: {
    id: 'sandero_stepway',
    name: 'Dacia Sandero Stepway',
    kind: 'stepway',
    color: '#2e3640',
    length: 4.05,
    width: 1.78,
    height: 1.54,
    wilayaCode: '16',
    plateRearYellow: true,
  },
  grey_hatch: {
    id: 'grey_hatch',
    name: 'Peugeot 206',
    kind: 'hatchback',
    color: '#7e868f',
    length: 3.82,
    width: 1.66,
    height: 1.44,
    wilayaCode: '16',
    plateRearYellow: true,
  },
  renault_master: {
    id: 'renault_master',
    name: 'Renault Master',
    kind: 'van',
    color: '#ebeae4',
    length: 5.2,
    width: 2.02,
    height: 2.38,
    wilayaCode: '16',
    plateRearYellow: true,
  },
  fiat_500: {
    id: 'fiat_500',
    name: 'Fiat 500',
    kind: 'fiat500',
    color: '#232732',
    length: 3.55,
    width: 1.62,
    height: 1.48,
    wilayaCode: '16',
    plateRearYellow: false,
  },
  renault_4: {
    id: 'renault_4',
    name: 'Renault 4',
    kind: 'r4',
    color: '#d4c49c',
    length: 3.66,
    width: 1.52,
    height: 1.55,
    wilayaCode: '31',
    plateRearYellow: true,
  },
  peugeot_403: {
    id: 'peugeot_403',
    name: 'Peugeot 403',
    kind: 'peugeot403',
    color: '#466178',
    length: 4.45,
    width: 1.68,
    height: 1.52,
    wilayaCode: '25',
    plateRearYellow: true,
  },
  symbol_sedan: {
    id: 'symbol_sedan',
    name: 'Renault Symbol',
    kind: 'sedan',
    color: '#9aa4ad',
    length: 4.25,
    width: 1.72,
    height: 1.50,
    wilayaCode: '06',
    plateRearYellow: true,
  },
  hyundai_i10: {
    id: 'hyundai_i10',
    name: 'Hyundai i10',
    kind: 'hatchback',
    color: '#8f2d28',
    length: 3.62,
    width: 1.62,
    height: 1.49,
    wilayaCode: '15',
    plateRearYellow: true,
  },
  pickup_truck: {
    id: 'pickup_truck',
    name: 'Utility Truck',
    kind: 'pickup',
    color: '#c8d1d8',
    length: 4.9,
    width: 1.92,
    height: 2.02,
    wilayaCode: '19',
    plateRearYellow: true,
  },
  moped_dz: {
    id: 'moped_dz',
    name: 'Scooter',
    kind: 'moped',
    color: '#b83227',
    length: 1.85,
    width: 0.65,
    height: 1.15,
    wilayaCode: '16',
  },
};

export const SKIN_TONES = ['#e2b89b', '#d4a079', '#c48b63', '#a9714b', '#8d5837', '#6c422a'] as const;
export const HAIR_COLORS = ['#181311', '#2b1e16', '#3c2a1e', '#523925', '#0e0e10'] as const;
export const HAIR_STYLES: PlayerAppearance['hairStyle'][] = ['buzzed', 'curly', 'short', 'afro', 'cap', 'messy'];

function makePlayer(
  id: string,
  name: string,
  num: number,
  role: PlayerData['role'],
  personality: PlayerData['personality'],
  ratings: [number, number, number, number, number, number, number],
  look: {
    skin: number;
    hair: PlayerAppearance['hairStyle'];
    hairCol?: number;
    h?: number;
    b?: number;
    bottom?: PlayerAppearance['bottomStyle'];
    shoe?: PlayerAppearance['shoeStyle'];
    shoeCol?: string;
  }
): PlayerData {
  return {
    id,
    role,
    personality,
    ratings: {
      pac: ratings[0],
      sho: ratings[1],
      pas: ratings[2],
      dri: ratings[3],
      def: ratings[4],
      phy: ratings[5],
      gk: ratings[6],
    },
    appearance: {
      name,
      number: num,
      skinColor: SKIN_TONES[look.skin % SKIN_TONES.length],
      hairColor: HAIR_COLORS[(look.hairCol ?? 0) % HAIR_COLORS.length],
      hairStyle: look.hair,
      heightScale: look.h ?? 1.0,
      buildScale: look.b ?? 1.0,
      bottomStyle: look.bottom ?? 'shorts',
      shoeStyle: look.shoe ?? 'sneakers',
      shoeColor: look.shoeCol ?? '#eceae4',
    },
  };
}

/** 10 distinct archetype street players usable across teams and character creator. */
export const STREET_ARCHETYPES: PlayerData[] = [
  makePlayer('p_amine', 'AMINE', 10, 'FWD', 'tricky', [84, 78, 76, 86, 52, 66, 48], { skin: 2, hair: 'curly', h: 0.99, b: 0.96, shoeCol: '#f5b85b' }),
  makePlayer('p_karim', 'KARIM', 9, 'FWD', 'aggressive', [80, 84, 68, 74, 54, 78, 44], { skin: 1, hair: 'buzzed', h: 1.05, b: 1.06, shoeCol: '#ffffff' }),
  makePlayer('p_yassine', 'YASSINE', 7, 'MID', 'dribbler', [88, 74, 78, 88, 48, 60, 42], { skin: 3, hair: 'messy', h: 0.92, b: 0.90, shoe: 'high_tops', shoeCol: '#c8372d' }),
  makePlayer('p_walid', 'WALID', 6, 'DEF', 'aggressive', [72, 58, 72, 66, 82, 82, 50], { skin: 2, hair: 'short', h: 1.07, b: 1.09, bottom: 'tracksuit', shoeCol: '#1f2937' }),
  makePlayer('p_sofiane', 'SOFIANE', 1, 'GK', 'balanced', [64, 48, 68, 60, 68, 76, 82], { skin: 1, hair: 'cap', h: 1.03, b: 1.02, bottom: 'tracksuit', shoeCol: '#24292e' }),
  makePlayer('p_redha', 'REDHA', 11, 'FWD', 'tricky', [86, 76, 72, 82, 50, 64, 44], { skin: 4, hair: 'afro', h: 0.96, b: 0.95, shoe: 'flipflops', shoeCol: '#2563eb' }),
  makePlayer('p_mehdi', 'MEHDI', 8, 'MID', 'balanced', [76, 70, 84, 78, 68, 72, 46], { skin: 0, hair: 'short', h: 1.0, b: 1.0, shoeCol: '#0e7a43' }),
  makePlayer('p_farid', 'FARID', 4, 'DEF', 'lazy', [66, 54, 66, 60, 80, 84, 52], { skin: 3, hair: 'buzzed', h: 1.08, b: 1.12, bottom: 'jeans', shoeCol: '#3f3f46' }),
  makePlayer('p_bilal', 'BILAL', 14, 'MID', 'dribbler', [82, 72, 76, 80, 60, 66, 46], { skin: 5, hair: 'curly', h: 0.89, b: 0.88, shoeCol: '#f97316' }),
  makePlayer('p_hichem', 'HICHEM', 5, 'DEF', 'legend', [82, 72, 80, 78, 84, 80, 64], { skin: 2, hair: 'cap', h: 1.04, b: 1.05, shoeCol: '#f4efe6' }),
];

function cloneSquad(offset: number, boost = 0): PlayerData[] {
  const ordered: PlayerData[] = [];
  // Slot 0 = GK, 1 = DEF, 2 = MID/FWD, 3 = FWD, 4 = MID/DEF
  const pickIdx = [4, 3, 0, 2, 1];
  for (let i = 0; i < 5; i++) {
    const src = STREET_ARCHETYPES[(pickIdx[i] + offset) % STREET_ARCHETYPES.length];
    const p: PlayerData = structuredClone(src);
    p.id = `${src.id}_t${offset}_${i}`;
    p.role = i === 0 ? 'GK' : i === 1 ? 'DEF' : i === 2 ? 'MID' : 'FWD';
    if (boost !== 0) {
      p.ratings.pac = Math.max(45, Math.min(96, p.ratings.pac + boost));
      p.ratings.sho = Math.max(45, Math.min(96, p.ratings.sho + boost));
      p.ratings.pas = Math.max(45, Math.min(96, p.ratings.pas + boost));
      p.ratings.dri = Math.max(45, Math.min(96, p.ratings.dri + boost));
      p.ratings.def = Math.max(45, Math.min(96, p.ratings.def + boost));
      p.ratings.phy = Math.max(45, Math.min(96, p.ratings.phy + boost));
      p.ratings.gk = Math.max(45, Math.min(96, p.ratings.gk + boost));
    }
    ordered.push(p);
  }
  return ordered;
}

/**
 * Unbranded neighborhood teams inspired by Algerian wilayas & street palettes.
 * Home palette references modelence/open-soccer's Algeria emerald green / white.
 */
export const TEAMS: TeamData[] = [
  {
    id: 'dz_houma',
    name: 'El-Houma 16',
    abbr: 'H16',
    wilayaCode: '16',
    crestColor: '#0e7a43',
    kit: { shirt: '#0e7a43', accent: '#f4efe6', shorts: '#f4efe6', socks: '#0e7a43', stripe: 'sash' },
    awayKit: { shirt: '#f4efe6', accent: '#0e7a43', shorts: '#0e7a43', socks: '#f4efe6', stripe: 'solid' },
    gkKit: { shirt: '#f5b85b', accent: '#1b2430', shorts: '#1b2430', socks: '#f5b85b', stripe: 'solid' },
    players: cloneSquad(0, 2),
  },
  {
    id: 'bab_el_oued',
    name: 'Bab El-Oued',
    abbr: 'BEO',
    wilayaCode: '16',
    crestColor: '#c8372d',
    kit: { shirt: '#c8372d', accent: '#f4efe6', shorts: '#1d2229', socks: '#c8372d', stripe: 'stripes' },
    awayKit: { shirt: '#1d2229', accent: '#c8372d', shorts: '#1d2229', socks: '#c8372d', stripe: 'hoops' },
    gkKit: { shirt: '#2b95d6', accent: '#0f172a', shorts: '#0f172a', socks: '#2b95d6', stripe: 'solid' },
    players: cloneSquad(2, 0),
  },
  {
    id: 'oran_31',
    name: 'Bahia 31',
    abbr: 'ORN',
    wilayaCode: '31',
    crestColor: '#d97706',
    kit: { shirt: '#e04f3e', accent: '#f4efe6', shorts: '#f4efe6', socks: '#e04f3e', stripe: 'solid' },
    awayKit: { shirt: '#1e3a8a', accent: '#f5b85b', shorts: '#1e3a8a', socks: '#f5b85b', stripe: 'chevron' },
    gkKit: { shirt: '#10b981', accent: '#064e3b', shorts: '#064e3b', socks: '#10b981', stripe: 'solid' },
    players: cloneSquad(4, 1),
  },
  {
    id: 'constantine_25',
    name: 'Cirta 25',
    abbr: 'CST',
    wilayaCode: '25',
    crestColor: '#15803d',
    kit: { shirt: '#111827', accent: '#16a34a', shorts: '#111827', socks: '#16a34a', stripe: 'stripes' },
    awayKit: { shirt: '#16a34a', accent: '#111827', shorts: '#111827', socks: '#16a34a', stripe: 'solid' },
    gkKit: { shirt: '#eab308', accent: '#1f2937', shorts: '#1f2937', socks: '#eab308', stripe: 'solid' },
    players: cloneSquad(6, 3),
  },
  {
    id: 'kabylie_15',
    name: 'Djurdjura 15',
    abbr: 'DJU',
    wilayaCode: '15',
    crestColor: '#eab308',
    kit: { shirt: '#eab308', accent: '#15803d', shorts: '#15803d', socks: '#eab308', stripe: 'hoops' },
    awayKit: { shirt: '#15803d', accent: '#eab308', shorts: '#15803d', socks: '#eab308', stripe: 'sash' },
    gkKit: { shirt: '#ef4444', accent: '#111827', shorts: '#111827', socks: '#ef4444', stripe: 'solid' },
    players: cloneSquad(1, 2),
  },
  {
    id: 'bejaia_06',
    name: 'Yemma Gouraya 06',
    abbr: 'BJA',
    wilayaCode: '06',
    crestColor: '#1d4ed8',
    kit: { shirt: '#1d4ed8', accent: '#f4efe6', shorts: '#1e293b', socks: '#1d4ed8', stripe: 'chevron' },
    awayKit: { shirt: '#f4efe6', accent: '#1d4ed8', shorts: '#1d4ed8', socks: '#f4efe6', stripe: 'solid' },
    gkKit: { shirt: '#f97316', accent: '#1e293b', shorts: '#1e293b', socks: '#f97316', stripe: 'solid' },
    players: cloneSquad(3, 1),
  },
  {
    id: 'setif_19',
    name: 'Ain Fouara 19',
    abbr: 'STF',
    wilayaCode: '19',
    crestColor: '#18181b',
    kit: { shirt: '#18181b', accent: '#f4efe6', shorts: '#f4efe6', socks: '#18181b', stripe: 'stripes' },
    awayKit: { shirt: '#f4efe6', accent: '#18181b', shorts: '#18181b', socks: '#f4efe6', stripe: 'sash' },
    gkKit: { shirt: '#a855f7', accent: '#18181b', shorts: '#18181b', socks: '#a855f7', stripe: 'solid' },
    players: cloneSquad(5, 3),
  },
  {
    id: 'casbah_legends',
    name: 'Casbah Legends',
    abbr: 'CSB',
    wilayaCode: '16',
    crestColor: '#0284c7',
    kit: { shirt: '#f4efe6', accent: '#0284c7', shorts: '#0284c7', socks: '#f4efe6', stripe: 'hoops' },
    awayKit: { shirt: '#0284c7', accent: '#f4efe6', shorts: '#f4efe6', socks: '#0284c7', stripe: 'solid' },
    gkKit: { shirt: '#dc2626', accent: '#111827', shorts: '#111827', socks: '#dc2626', stripe: 'solid' },
    players: cloneSquad(7, 5),
  },
];

export const SHOP_ITEMS: ShopItem[] = [
  { id: 'ball_leather', category: 'ball', nameKey: 'ball_leather', cost: 0, previewColor: '#f3eee4', value: 'leather' },
  { id: 'ball_plastic', category: 'ball', nameKey: 'ball_plastic', cost: 120, previewColor: '#f9d423', value: 'plastic' },
  { id: 'ball_heavy', category: 'ball', nameKey: 'ball_heavy', cost: 160, previewColor: '#0e7a43', value: 'heavy' },
  { id: 'ball_retro', category: 'ball', nameKey: 'ball_retro', cost: 200, previewColor: '#9c5b2f', value: 'retro' },
  { id: 'ball_gold', category: 'ball', nameKey: 'ball_gold', cost: 450, previewColor: '#f0b842', value: 'gold' },

  { id: 'goal_stones', category: 'goal', nameKey: 'goal_stones', cost: 0, previewColor: '#b9b2a4', value: 'stones' },
  { id: 'goal_bricks', category: 'goal', nameKey: 'goal_bricks', cost: 90, previewColor: '#b54a35', value: 'bricks' },
  { id: 'goal_sandals', category: 'goal', nameKey: 'goal_sandals', cost: 110, previewColor: '#2563eb', value: 'sandals' },
  { id: 'goal_backpacks', category: 'goal', nameKey: 'goal_backpacks', cost: 140, previewColor: '#1f4e3d', value: 'backpacks' },

  { id: 'kit_dz_green', category: 'kit', nameKey: 'map_cite', cost: 0, previewColor: '#0e7a43', value: '#0e7a43' },
  { id: 'kit_dz_red', category: 'kit', nameKey: 'map_toits_rouges', cost: 150, previewColor: '#c8372d', value: '#c8372d' },
  { id: 'kit_kabyle', category: 'kit', nameKey: 'map_village', cost: 180, previewColor: '#eab308', value: '#eab308' },
  { id: 'kit_casbah', category: 'kit', nameKey: 'map_casbah', cost: 220, previewColor: '#0284c7', value: '#0284c7' },

  { id: 'cel_fist_pump', category: 'celebration', nameKey: 'btn_skill', cost: 0, previewColor: '#f5b85b', value: 'fist_pump' },
  { id: 'cel_knee_slide', category: 'celebration', nameKey: 'btn_tackle', cost: 140, previewColor: '#0e7a43', value: 'knee_slide' },
  { id: 'cel_airplane', category: 'celebration', nameKey: 'btn_sprint', cost: 160, previewColor: '#c8372d', value: 'airplane' },
  { id: 'cel_sujud', category: 'celebration', nameKey: 'tier_5', cost: 180, previewColor: '#22c55e', value: 'sujud' },

  { id: 'map_toits_rouges', category: 'map', nameKey: 'map_toits_rouges', cost: 200, previewColor: '#b54a35', value: 'toits_rouges' },
  { id: 'map_place', category: 'map', nameKey: 'map_place', cost: 280, previewColor: '#d97706', value: 'place' },
  { id: 'map_village', category: 'map', nameKey: 'map_village', cost: 360, previewColor: '#9c784c', value: 'village' },
];

export const CAREER_STORY_KEYS = [
  'career_story_0',
  'career_story_1',
  'career_story_2',
  'career_story_3',
] as const;

export function getTeamById(id?: string): TeamData {
  return TEAMS.find((tm) => tm.id === id) ?? TEAMS[0];
}
