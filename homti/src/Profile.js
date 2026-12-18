import { safeStorage } from './utils.js';

const KEY = 'homti.profile.v1';
const DEFAULT_PROFILE = Object.freeze({ matches: 0, wins: 0, draws: 0, losses: 0, goals: 0, xp: 0, history: [] });

export function loadProfile() {
  try {
    const value = JSON.parse(safeStorage().getItem(KEY) || '{}');
    return { ...DEFAULT_PROFILE, ...value, history: Array.isArray(value.history) ? value.history.slice(0, 12) : [] };
  } catch {
    return { ...DEFAULT_PROFILE, history: [] };
  }
}

export function saveProfile(profile) {
  profile.history = profile.history.slice(0, 12);
  safeStorage().setItem(KEY, JSON.stringify(profile));
}

export function recordFulltime(profile, { userTeam, score, mode, goals = 0 }) {
  if (mode === 'training') return 0;
  const own = score[userTeam];
  const opponent = score[1 - userTeam];
  const result = own > opponent ? 'win' : own === opponent ? 'draw' : 'loss';
  profile.matches += 1;
  profile[`${result === 'win' ? 'wins' : result === 'draw' ? 'draws' : 'losses'}`] += 1;
  profile.goals += Math.max(0, goals);
  const reward = result === 'win' ? 60 : result === 'draw' ? 30 : 15;
  profile.xp += 40 + own * 15 + (result === 'win' ? 30 : 0);
  profile.history.unshift({ date: new Date().toISOString(), own, opponent, result, mode });
  saveProfile(profile);
  return reward;
}
