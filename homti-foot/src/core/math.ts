/**
 * Pure stateless math, geometry, and deterministic PRNG helpers.
 * Adapted from modelence/open-soccer (src/client/game/math.ts, MIT).
 */

export function clamp(v: number, lo: number, hi: number): number {
  return v < lo ? lo : v > hi ? hi : v;
}

export function lerp(a: number, b: number, t: number): number {
  return a + (b - a) * t;
}

export function damp(a: number, b: number, lambda: number, dt: number): number {
  return lerp(a, b, 1 - Math.exp(-lambda * dt));
}

export function len2(x: number, z: number): number {
  return Math.hypot(x, z);
}

export function dist2(ax: number, az: number, bx: number, bz: number): number {
  return Math.hypot(ax - bx, az - bz);
}

export function dist3(
  ax: number,
  ay: number,
  az: number,
  bx: number,
  by: number,
  bz: number
): number {
  return Math.hypot(ax - bx, ay - by, az - bz);
}

export function normalize2(x: number, z: number): [number, number] {
  const l = Math.hypot(x, z);
  if (l < 1e-6) return [0, 0];
  return [x / l, z / l];
}

export function dot2(ax: number, az: number, bx: number, bz: number): number {
  return ax * bx + az * bz;
}

export function distToSegment2(
  px: number,
  pz: number,
  ax: number,
  az: number,
  bx: number,
  bz: number
): number {
  const abx = bx - ax;
  const abz = bz - az;
  const abLenSq = abx * abx + abz * abz;
  if (abLenSq < 1e-8) return Math.hypot(px - ax, pz - az);
  const t = clamp(((px - ax) * abx + (pz - az) * abz) / abLenSq, 0, 1);
  return Math.hypot(px - (ax + abx * t), pz - (az + abz * t));
}

export function wrapAngle(a: number): number {
  while (a > Math.PI) a -= Math.PI * 2;
  while (a < -Math.PI) a += Math.PI * 2;
  return a;
}

export function angleDiff(from: number, to: number): number {
  return wrapAngle(to - from);
}

export function dampAngle(from: number, to: number, lambda: number, dt: number): number {
  return from + angleDiff(from, to) * (1 - Math.exp(-lambda * dt));
}

export function shadeHex(hex: string, f: number): string {
  const clean = hex.startsWith('#') ? hex.slice(1) : hex;
  const n = parseInt(clean, 16);
  const r = clamp(Math.round(((n >> 16) & 255) * f), 0, 255);
  const g = clamp(Math.round(((n >> 8) & 255) * f), 0, 255);
  const b = clamp(Math.round((n & 255) * f), 0, 255);
  return `#${((1 << 24) + (r << 16) + (g << 8) + b).toString(16).slice(1)}`;
}

/** Deterministic Mulberry32 PRNG for reproducible physics, maps, and replays. */
export class SeededRng {
  private s: number;

  constructor(seed: number) {
    this.s = (seed | 0) || 19620705;
  }

  next(): number {
    this.s = (this.s + 0x6d2b79f5) | 0;
    let t = Math.imul(this.s ^ (this.s >>> 15), 1 | this.s);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  }

  range(lo: number, hi: number): number {
    return lo + (hi - lo) * this.next();
  }

  int(lo: number, hi: number): number {
    return Math.floor(this.range(lo, hi + 1));
  }

  pick<T>(arr: readonly T[]): T {
    return arr[Math.floor(this.next() * arr.length) % arr.length];
  }

  chance(p: number): boolean {
    return this.next() < p;
  }
}

export function isFiniteNumber(v: number): boolean {
  return Number.isFinite(v) && !Number.isNaN(v);
}

/** Formats seconds as MM:SS */
export function formatClock(secs: number): string {
  const s = Math.max(0, Math.floor(secs));
  const m = Math.floor(s / 60);
  const rem = s % 60;
  return `${m}:${rem < 10 ? '0' : ''}${rem}`;
}

/** Safe joystick response curve with radial deadzone. */
export function applyStickCurve(
  rawX: number,
  rawZ: number,
  deadzone: number
): [number, number, number] {
  const mag = Math.hypot(rawX, rawZ);
  if (mag <= deadzone) return [0, 0, 0];
  const clamped = Math.min(1, mag);
  const norm = (clamped - deadzone) / (1 - deadzone);
  // Subtle quadratic curve for crisp micro-dribbling + full sprint speed
  const curved = norm * (0.68 + 0.32 * norm);
  return [(rawX / mag) * curved, (rawZ / mag) * curved, curved];
}
