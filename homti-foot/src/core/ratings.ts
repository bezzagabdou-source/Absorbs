import type { PlayerRatings } from './types.ts';
import { clamp } from './math.ts';

/**
 * Attribute multiplier helpers ported from modelence/open-soccer
 * (src/client/game/ratings.ts, MIT License).
 * Baseline 75 = average street player (1.0x multiplier).
 */

const BASELINE = 75;

function attrMul(rating: number, spread: number): number {
  return 1 + ((rating - BASELINE) / 100) * spread;
}

export function paceMul(r: PlayerRatings): number {
  return attrMul(r.pac, 0.48);
}

export function paceAccelMul(r: PlayerRatings): number {
  return attrMul(r.pac, 0.32);
}

export function shotPowerMul(r: PlayerRatings): number {
  return attrMul(r.sho, 0.38);
}

export function shotSpreadMul(r: PlayerRatings): number {
  return clamp(1 - ((r.sho - BASELINE) / 100) * 0.72, 0.42, 1.75);
}

export function passPowerMul(r: PlayerRatings): number {
  return attrMul(r.pas, 0.20);
}

export function passSpreadMul(r: PlayerRatings): number {
  return clamp(1 - ((r.pas - BASELINE) / 100) * 0.80, 0.38, 1.8);
}

export function dribbleKeepMul(r: PlayerRatings, baseMult: number): number {
  return clamp(baseMult + ((r.dri - BASELINE) / 100) * 0.28, 0.64, 0.98);
}

export function dribbleTurnMul(r: PlayerRatings): number {
  return attrMul(r.dri, 0.48);
}

export function tackleReachMul(r: PlayerRatings): number {
  return attrMul(r.def, 0.42);
}

export function duelRate(challenger: PlayerRatings, carrier: PlayerRatings): number {
  return clamp(1 + (challenger.phy - carrier.phy) / 100, 0.45, 1.85);
}

/** Goalkeeper reaction delay in seconds (higher GK = faster anticipation). */
export function gkReactDelay(r: PlayerRatings): number {
  return clamp(0.24 - ((r.gk - 50) / 50) * 0.14, 0.08, 0.30);
}

/** Goalkeeper shot-read lateral error in metres (adapted from OpenPitchbox). */
export function gkReadErrorMax(r: PlayerRatings): number {
  return clamp(1.15 - ((r.gk - 50) / 50) * 0.78, 0.18, 1.35);
}

export function overallRating(r: PlayerRatings, isGk = false): number {
  if (isGk) {
    return Math.round(r.gk * 0.55 + r.pac * 0.12 + r.phy * 0.15 + r.pas * 0.1 + r.def * 0.08);
  }
  return Math.round((r.pac + r.sho + r.pas + r.dri + r.def + r.phy) / 6);
}
