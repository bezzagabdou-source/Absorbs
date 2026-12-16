import type { QualityTier } from './types.ts';
import { TIER_PRESETS, type TierPreset } from './constants.ts';
import { clamp } from './math.ts';

export function detectHardwareTier(): QualityTier {
  if (typeof navigator === 'undefined') return 'medium';
  const mem = (navigator as Navigator & { deviceMemory?: number }).deviceMemory ?? 4;
  const cores = navigator.hardwareConcurrency ?? 4;
  const isMobile = /Android|iPhone|iPad|iPod|Mobile/i.test(navigator.userAgent);

  if (mem <= 3 || cores <= 4) return 'low';
  if (isMobile && mem <= 6) return 'medium';
  if (!isMobile && cores >= 6 && mem >= 8) return 'high';
  return 'medium';
}

export function resolveQualityTier(pref: QualityTier | 'auto', benchmarked?: QualityTier): QualityTier {
  if (pref !== 'auto') return pref;
  return benchmarked ?? detectHardwareTier();
}

export function getTierPreset(tier: QualityTier): TierPreset {
  return TIER_PRESETS[tier];
}

/**
 * Lightweight 3-second GPU micro-benchmark measuring actual frame timing.
 * Completes early if enough stable samples arrive or max duration reached.
 */
export function runFrameBenchmark(
  renderTick: () => void,
  durationMs = 2800
): Promise<{ tier: QualityTier; avgMs: number; fps: number }> {
  return new Promise((resolve) => {
    if (typeof performance === 'undefined' || typeof requestAnimationFrame === 'undefined') {
      resolve({ tier: 'medium', avgMs: 16.6, fps: 60 });
      return;
    }

    const start = performance.now();
    let last = start;
    const samples: number[] = [];

    const step = (now: number) => {
      const dt = now - last;
      last = now;
      if (samples.length > 3 && dt > 0 && dt < 200) {
        samples.push(dt);
      } else if (samples.length <= 3) {
        samples.push(16.6);
      }

      renderTick();

      if (now - start >= durationMs || samples.length >= 110) {
        const trimmed = samples.slice(4);
        const avgMs =
          trimmed.length > 0
            ? trimmed.reduce((a, b) => a + b, 0) / trimmed.length
            : 20;
        const fps = Math.round(1000 / Math.max(1, avgMs));
        let tier: QualityTier = 'high';
        if (avgMs > 28) tier = 'low';
        else if (avgMs > 18.5) tier = 'medium';
        resolve({ tier, avgMs: Math.round(avgMs * 10) / 10, fps });
        return;
      }
      requestAnimationFrame(step);
    };
    requestAnimationFrame(step);
  });
}

/**
 * Dynamic DPR scaler targeting steady 30+ fps on Low and 60 fps on Medium/High.
 */
export class DynamicDprScaler {
  private currentDpr: number;
  private tier: QualityTier;
  private frameTimes: number[] = [];
  private cooldown = 0;

  constructor(tier: QualityTier) {
    this.tier = tier;
    const preset = TIER_PRESETS[tier];
    const device = typeof window !== 'undefined' ? window.devicePixelRatio || 1 : 1;
    this.currentDpr = clamp(device, preset.minDpr, preset.maxDpr);
  }

  setTier(tier: QualityTier): number {
    this.tier = tier;
    const preset = TIER_PRESETS[tier];
    const device = typeof window !== 'undefined' ? window.devicePixelRatio || 1 : 1;
    this.currentDpr = clamp(device, preset.minDpr, preset.maxDpr);
    this.frameTimes.length = 0;
    this.cooldown = 1.0;
    return this.currentDpr;
  }

  getDpr(): number {
    return this.currentDpr;
  }

  recordFrame(frameMs: number, dtSecs: number): number | null {
    this.cooldown = Math.max(0, this.cooldown - dtSecs);
    this.frameTimes.push(frameMs);
    if (this.frameTimes.length > 45) this.frameTimes.shift();
    if (this.frameTimes.length < 30 || this.cooldown > 0) return null;

    let sum = 0;
    for (let i = 0; i < this.frameTimes.length; i++) sum += this.frameTimes[i];
    const avg = sum / this.frameTimes.length;

    const preset = TIER_PRESETS[this.tier];
    const device = typeof window !== 'undefined' ? window.devicePixelRatio || 1 : 1;
    const cap = Math.min(device, preset.maxDpr);
    const targetSlow = this.tier === 'low' ? 35 : 22;
    const targetFast = this.tier === 'low' ? 22 : 14;

    if (avg > targetSlow && this.currentDpr > preset.minDpr + 0.04) {
      this.currentDpr = Math.max(preset.minDpr, Math.round((this.currentDpr - 0.12) * 100) / 100);
      this.cooldown = 1.5;
      this.frameTimes.length = 0;
      return this.currentDpr;
    }
    if (avg < targetFast && this.currentDpr < cap - 0.04) {
      this.currentDpr = Math.min(cap, Math.round((this.currentDpr + 0.08) * 100) / 100);
      this.cooldown = 2.0;
      this.frameTimes.length = 0;
      return this.currentDpr;
    }
    return null;
  }
}
