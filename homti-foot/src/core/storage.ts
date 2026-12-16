import type { DailyChallenge, MapId, SaveProfile, SkillChallengeId, UserSettings } from './types.ts';
import { DAILY_REWARDS } from './constants.ts';

const STORAGE_KEY = 'homti_foot_profile_v1';
const DB_NAME = 'homti_foot_db';
const STORE_NAME = 'profile';

export const DEFAULT_SETTINGS: UserSettings = {
  quality: 'auto',
  language: 'en',
  camera: 'broadcast',
  goalStyle: 'stones',
  ballVariant: 'leather',
  chalkLines: true,
  showDebug: false,
  controls: {
    handedness: 'right',
    buttonScale: 1.0,
    buttonOpacity: 0.72,
    offsetX: 0,
    offsetY: 0,
    haptics: true,
  },
  audio: {
    masterVolume: 0.85,
    sfxVolume: 0.9,
    musicVolume: 0.45,
    ambienceVolume: 0.55,
    voicesEnabled: true,
    subtitles: true,
    azanAmbience: false, // opt-in only per spec
  },
  accessibility: {
    colorBlindMarkers: false,
    largeText: false,
    reducedMotion: false,
  },
};

export function todayDateKey(now = new Date()): string {
  const y = now.getFullYear();
  const m = String(now.getMonth() + 1).padStart(2, '0');
  const d = String(now.getDate()).padStart(2, '0');
  return `${y}-${m}-${d}`;
}

export function generateDailyChallenges(dateKey = todayDateKey()): DailyChallenge[] {
  return [
    {
      id: `${dateKey}-goals`,
      dateKey,
      descKey: 'chal_score_5',
      target: 5,
      progress: 0,
      rewardCoins: 90,
      claimed: false,
      metric: 'goals',
    },
    {
      id: `${dateKey}-wall`,
      dateKey,
      descKey: 'chal_wall_2',
      target: 2,
      progress: 0,
      rewardCoins: 110,
      claimed: false,
      metric: 'wall_passes',
    },
    {
      id: `${dateKey}-win`,
      dateKey,
      descKey: 'chal_win_1',
      target: 1,
      progress: 0,
      rewardCoins: 120,
      claimed: false,
      metric: 'wins',
    },
  ];
}

export function createDefaultProfile(): SaveProfile {
  return {
    version: 1,
    coins: 220,
    xp: 0,
    winStreak: 0,
    bestStreak: 0,
    totalMatches: 0,
    totalGoals: 0,
    unlockedItems: ['ball_leather', 'goal_stones', 'kit_dz_green', 'cel_fist_pump', 'shoe_sneakers'],
    unlockedMaps: ['cite', 'casbah'],
    equippedBall: 'leather',
    equippedGoal: 'stones',
    equippedCelebration: 'fist_pump',
    equippedKitId: 'kit_dz_green',
    customPlayer: {
      name: 'Amine',
      number: 10,
      skinColor: '#c9936b',
      hairColor: '#1d1613',
      hairStyle: 'curly',
      shoeStyle: 'sneakers',
      shoeColor: '#f2f0ec',
      shirtColor: '#0e7a43',
      accentColor: '#f4efe6',
    },
    settings: structuredClone(DEFAULT_SETTINGS),
    lastDailyClaimDate: '',
    dailyStreakDay: 0,
    dailyChallenges: generateDailyChallenges(),
    career: {
      playerName: 'Amine',
      reputation: 0,
      tierIndex: 0,
      wins: 0,
      draws: 0,
      losses: 0,
      goalsScored: 0,
      nutmegs: 0,
      wallPasses: 0,
      upgradesAvailable: 2,
      attributes: { pac: 72, sho: 70, pas: 70, dri: 74, def: 64, phy: 66, gk: 58 },
      rivalIndex: 0,
      storyStage: 0,
      unlockedMaps: ['cite', 'casbah'],
    },
    tournament: {
      active: false,
      wilayaOrder: ['cite', 'casbah', 'toits_rouges', 'place', 'village'],
      currentRound: 0,
      teamSize: 3,
      matches: [],
      champion: false,
      playerTeamId: 'dz_houma',
    },
    bestSkills: {
      nutmeg: 0,
      wall_pass: 0,
      target_shot: 0,
      juggling: 0,
    } as Record<SkillChallengeId, number>,
    tutorialDone: false,
  };
}

let memoryFallback: SaveProfile | null = null;

function mergeProfile(raw: unknown): SaveProfile {
  const base = createDefaultProfile();
  if (!raw || typeof raw !== 'object') return base;
  const obj = raw as Partial<SaveProfile>;

  const merged: SaveProfile = {
    ...base,
    ...obj,
    settings: {
      ...base.settings,
      ...(obj.settings ?? {}),
      controls: { ...base.settings.controls, ...(obj.settings?.controls ?? {}) },
      audio: { ...base.settings.audio, ...(obj.settings?.audio ?? {}) },
      accessibility: { ...base.settings.accessibility, ...(obj.settings?.accessibility ?? {}) },
    },
    customPlayer: { ...base.customPlayer, ...(obj.customPlayer ?? {}) },
    career: {
      ...base.career,
      ...(obj.career ?? {}),
      attributes: { ...base.career.attributes, ...(obj.career?.attributes ?? {}) },
    },
    tournament: { ...base.tournament, ...(obj.tournament ?? {}) },
    bestSkills: { ...base.bestSkills, ...(obj.bestSkills ?? {}) },
    unlockedItems: Array.isArray(obj.unlockedItems) && obj.unlockedItems.length > 0 ? obj.unlockedItems : base.unlockedItems,
    unlockedMaps: Array.isArray(obj.unlockedMaps) && obj.unlockedMaps.length > 0 ? (obj.unlockedMaps as MapId[]) : base.unlockedMaps,
    dailyChallenges:
      Array.isArray(obj.dailyChallenges) && obj.dailyChallenges.length > 0 && obj.dailyChallenges[0].dateKey === todayDateKey()
        ? obj.dailyChallenges
        : generateDailyChallenges(),
  };

  if (!Number.isFinite(merged.coins) || merged.coins < 0) merged.coins = base.coins;
  if (!Number.isFinite(merged.xp) || merged.xp < 0) merged.xp = 0;
  return merged;
}

export function loadProfileSync(): SaveProfile {
  try {
    if (typeof localStorage !== 'undefined') {
      const text = localStorage.getItem(STORAGE_KEY);
      if (text) {
        return mergeProfile(JSON.parse(text));
      }
    }
  } catch {
    // Recover gracefully on corrupted storage or private browsing
  }
  return memoryFallback ? mergeProfile(memoryFallback) : createDefaultProfile();
}

export function saveProfileSync(profile: SaveProfile): boolean {
  memoryFallback = profile;
  let saved = false;
  try {
    if (typeof localStorage !== 'undefined') {
      localStorage.setItem(STORAGE_KEY, JSON.stringify(profile));
      saved = true;
    }
  } catch {
    // Memory fallback remains active
  }
  // Best-effort async mirror to IndexedDB
  mirrorToIndexedDB(profile).catch(() => {});
  return saved;
}

function mirrorToIndexedDB(profile: SaveProfile): Promise<void> {
  return new Promise((resolve) => {
    if (typeof indexedDB === 'undefined') {
      resolve();
      return;
    }
    try {
      const req = indexedDB.open(DB_NAME, 1);
      req.onupgradeneeded = () => {
        const db = req.result;
        if (!db.objectStoreNames.contains(STORE_NAME)) {
          db.createObjectStore(STORE_NAME);
        }
      };
      req.onsuccess = () => {
        try {
          const tx = req.result.transaction(STORE_NAME, 'readwrite');
          tx.objectStore(STORE_NAME).put(profile, 'current');
          tx.oncomplete = () => resolve();
          tx.onerror = () => resolve();
        } catch {
          resolve();
        }
      };
      req.onerror = () => resolve();
    } catch {
      resolve();
    }
  });
}

export function serializeProfile(profile: SaveProfile): string {
  return JSON.stringify(profile);
}

export function deserializeProfile(raw: string): SaveProfile {
  try {
    return mergeProfile(JSON.parse(raw));
  } catch {
    return createDefaultProfile();
  }
}

export function canClaimDaily(profile: SaveProfile, dateKey = todayDateKey()): boolean {
  return profile.lastDailyClaimDate !== dateKey;
}

export function claimDailyReward(profile: SaveProfile, dateKey = todayDateKey()): { claimed: boolean; reward: number; day: number } {
  if (!canClaimDaily(profile, dateKey)) {
    return { claimed: false, reward: 0, day: profile.dailyStreakDay };
  }
  const nextDay = (profile.dailyStreakDay % 7) + 1;
  const reward = DAILY_REWARDS[nextDay - 1];
  profile.dailyStreakDay = nextDay;
  profile.lastDailyClaimDate = dateKey;
  profile.coins += reward;
  saveProfileSync(profile);
  return { claimed: true, reward, day: nextDay };
}

export function resetProfile(): SaveProfile {
  const fresh = createDefaultProfile();
  saveProfileSync(fresh);
  return fresh;
}
