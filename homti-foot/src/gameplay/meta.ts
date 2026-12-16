import type {
  BallVariant,
  CelebrationKind,
  GoalMarkerStyle,
  MapId,
  MatchStats,
  PlayerRatings,
  SaveProfile,
  ShopItem,
  TournamentMatch,
  TournamentState,
} from '../core/types.ts';
import { REPUTATION_TIERS } from '../core/constants.ts';
import { SHOP_ITEMS, TEAMS } from '../data/catalog.ts';
import { saveProfileSync } from '../core/storage.ts';

/**
 * Meta-progression, Shop economy, Daily Challenges, Career upgrades,
 * and Coupe de la Houma knockout tournament bracket.
 */

export function purchaseOrEquipItem(
  profile: SaveProfile,
  itemId: string
): { ok: boolean; status: 'equipped' | 'bought' | 'insufficient' | 'not_found' } {
  const item: ShopItem | undefined = SHOP_ITEMS.find((s) => s.id === itemId);
  if (!item) return { ok: false, status: 'not_found' };

  const owned =
    item.category === 'map'
      ? profile.unlockedMaps.includes(item.value as MapId)
      : profile.unlockedItems.includes(item.id);

  if (!owned) {
    if (profile.coins < item.cost) return { ok: false, status: 'insufficient' };
    profile.coins -= item.cost;
    if (item.category === 'map') {
      profile.unlockedMaps.push(item.value as MapId);
      if (!profile.career.unlockedMaps.includes(item.value as MapId)) {
        profile.career.unlockedMaps.push(item.value as MapId);
      }
    } else {
      profile.unlockedItems.push(item.id);
    }
    applyEquip(profile, item);
    saveProfileSync(profile);
    return { ok: true, status: 'bought' };
  }

  applyEquip(profile, item);
  saveProfileSync(profile);
  return { ok: true, status: 'equipped' };
}

function applyEquip(profile: SaveProfile, item: ShopItem): void {
  if (item.category === 'ball') {
    profile.equippedBall = item.value as BallVariant;
    profile.settings.ballVariant = item.value as BallVariant;
  } else if (item.category === 'goal') {
    profile.equippedGoal = item.value as GoalMarkerStyle;
    profile.settings.goalStyle = item.value as GoalMarkerStyle;
  } else if (item.category === 'celebration') {
    profile.equippedCelebration = item.value as CelebrationKind;
  } else if (item.category === 'kit') {
    profile.equippedKitId = item.id;
    profile.customPlayer.shirtColor = item.value;
  }
}

export function awardMatchRewards(
  profile: SaveProfile,
  score: [number, number],
  stats: MatchStats,
  isCareer: boolean
): { coinsEarned: number; xpEarned: number; rankedUp: boolean } {
  const won = score[0] > score[1];
  const draw = score[0] === score[1];
  const coinsEarned =
    (won ? 75 : draw ? 40 : 25) +
    score[0] * 12 +
    stats.wallPasses[0] * 10 +
    stats.nutmegs[0] * 15;
  const xpEarned = (won ? 80 : draw ? 45 : 25) + score[0] * 10 + stats.nutmegs[0] * 12;

  const oldTier = getReputationTierIndex(profile.xp);
  profile.coins += coinsEarned;
  profile.xp += xpEarned;
  profile.totalMatches++;
  profile.totalGoals += score[0];

  if (won) {
    profile.winStreak++;
    profile.bestStreak = Math.max(profile.bestStreak, profile.winStreak);
  } else if (!draw) {
    profile.winStreak = 0;
  }

  // Update daily challenges
  for (const ch of profile.dailyChallenges) {
    if (ch.claimed) continue;
    if (ch.metric === 'goals') ch.progress = Math.min(ch.target, ch.progress + score[0]);
    if (ch.metric === 'wall_passes') ch.progress = Math.min(ch.target, ch.progress + stats.wallPasses[0]);
    if (ch.metric === 'wins' && won) ch.progress = Math.min(ch.target, ch.progress + 1);
    if (ch.metric === 'matches') ch.progress = Math.min(ch.target, ch.progress + 1);
    if (ch.metric === 'clean_sheets' && score[1] === 0 && won) ch.progress = Math.min(ch.target, ch.progress + 1);
    if (ch.metric === 'nutmegs') ch.progress = Math.min(ch.target, ch.progress + stats.nutmegs[0]);
  }

  // Career progression
  if (isCareer) {
    profile.career.reputation += xpEarned;
    profile.career.goalsScored += score[0];
    profile.career.nutmegs += stats.nutmegs[0];
    profile.career.wallPasses += stats.wallPasses[0];
    if (won) {
      profile.career.wins++;
      profile.career.upgradesAvailable += 1;
      profile.career.storyStage = Math.min(3, profile.career.storyStage + 1);
      profile.career.rivalIndex = (profile.career.rivalIndex + 1) % TEAMS.length;
    } else if (draw) {
      profile.career.draws++;
    } else {
      profile.career.losses++;
    }
    profile.career.tierIndex = getReputationTierIndex(profile.career.reputation);
  }

  const newTier = getReputationTierIndex(profile.xp);
  saveProfileSync(profile);
  return { coinsEarned, xpEarned, rankedUp: newTier > oldTier };
}

export function getReputationTierIndex(xp: number): number {
  let idx = 0;
  for (let i = 0; i < REPUTATION_TIERS.length; i++) {
    if (xp >= REPUTATION_TIERS[i].minXp) idx = i;
  }
  return idx;
}

export function claimChallengeReward(profile: SaveProfile, id: string): number {
  const ch = profile.dailyChallenges.find((c) => c.id === id);
  if (!ch || ch.claimed || ch.progress < ch.target) return 0;
  ch.claimed = true;
  profile.coins += ch.rewardCoins;
  saveProfileSync(profile);
  return ch.rewardCoins;
}

export function upgradeCareerAttribute(
  profile: SaveProfile,
  attr: keyof PlayerRatings
): boolean {
  if (profile.career.upgradesAvailable <= 0) return false;
  if (profile.career.attributes[attr] >= 95) return false;
  profile.career.upgradesAvailable--;
  profile.career.attributes[attr] = Math.min(95, profile.career.attributes[attr] + 2);
  saveProfileSync(profile);
  return true;
}

export function createTournament(playerTeamId = 'dz_houma', teamSize: 2 | 3 | 4 | 5 = 3): TournamentState {
  const pool = TEAMS.map((t) => t.id).filter((id) => id !== playerTeamId);
  const picked = [playerTeamId, ...pool.slice(0, 7)];

  const matches: TournamentMatch[] = [
    // Round 0: Quarter-finals (4 matches)
    { round: 0, slot: 0, homeId: picked[0], awayId: picked[1], played: false },
    { round: 0, slot: 1, homeId: picked[2], awayId: picked[3], played: false },
    { round: 0, slot: 2, homeId: picked[4], awayId: picked[5], played: false },
    { round: 0, slot: 3, homeId: picked[6], awayId: picked[7], played: false },
  ];

  return {
    active: true,
    wilayaOrder: ['cite', 'casbah', 'toits_rouges', 'place', 'village'],
    currentRound: 0,
    teamSize,
    matches,
    champion: false,
    playerTeamId,
  };
}

export function getCurrentPlayerTournamentMatch(t: TournamentState): TournamentMatch | null {
  if (!t.active || t.champion) return null;
  return (
    t.matches.find(
      (m) => m.round === t.currentRound && !m.played && (m.homeId === t.playerTeamId || m.awayId === t.playerTeamId)
    ) ?? null
  );
}

export function recordTournamentMatchResult(
  profile: SaveProfile,
  score: [number, number]
): { champion: boolean; eliminated: boolean; unlockedMap: MapId | null } {
  const t = profile.tournament;
  const cur = getCurrentPlayerTournamentMatch(t);
  if (!cur) return { champion: false, eliminated: false, unlockedMap: null };

  const playerIsHome = cur.homeId === t.playerTeamId;
  const won = playerIsHome ? score[0] >= score[1] : score[1] > score[0];
  cur.played = true;
  cur.score = [score[0], score[1]];
  cur.winnerId = won ? t.playerTeamId : (playerIsHome ? cur.awayId : cur.homeId);

  // Auto-resolve sibling matches in the same round
  const roundMatches = t.matches.filter((m) => m.round === t.currentRound);
  for (const m of roundMatches) {
    if (!m.played) {
      m.played = true;
      const a = 2 + (m.slot % 3);
      const b = 1 + ((m.slot + 1) % 2);
      m.score = [a, b];
      m.winnerId = a >= b ? m.homeId : m.awayId;
    }
  }

  let unlockedMap: MapId | null = null;
  if (!won) {
    t.active = false;
    saveProfileSync(profile);
    return { champion: false, eliminated: true, unlockedMap: null };
  }

  // Unlock next map on progress
  const mapCandidate = t.wilayaOrder[Math.min(t.currentRound + 1, t.wilayaOrder.length - 1)];
  if (!profile.unlockedMaps.includes(mapCandidate)) {
    profile.unlockedMaps.push(mapCandidate);
    unlockedMap = mapCandidate;
  }

  if (t.currentRound >= 2) {
    t.champion = true;
    t.active = false;
    profile.coins += 300;
    saveProfileSync(profile);
    return { champion: true, eliminated: false, unlockedMap };
  }

  // Spawn next round bracket
  const winners = roundMatches.map((m) => m.winnerId ?? m.homeId);
  const nextRound = t.currentRound + 1;
  for (let i = 0; i < winners.length; i += 2) {
    t.matches.push({
      round: nextRound,
      slot: i / 2,
      homeId: winners[i],
      awayId: winners[i + 1] ?? winners[i],
      played: false,
    });
  }
  t.currentRound = nextRound;
  saveProfileSync(profile);
  return { champion: false, eliminated: false, unlockedMap };
}
