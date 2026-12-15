import { DEFAULT_KEYBINDS } from './Constants.js';

const STORAGE_KEY = 'blackzone_warfront_settings_v1';

/**
 * Auto-detects a sensible default quality preset based on device hardware hints.
 */
export function detectQualityPreset() {
  try {
    const cores = navigator.hardwareConcurrency || 4;
    const mem = navigator.deviceMemory || 8;
    const isMobile = /Mobi|Android|iPhone|iPad/i.test(navigator.userAgent || '');
    if (isMobile) return 'low';
    if (cores >= 12 && mem >= 16) return 'high';
    if (cores >= 6 && mem >= 8) return 'medium';
    return 'low';
  } catch {
    return 'medium';
  }
}

export function getDefaultSettings() {
  const isTouch = typeof window !== 'undefined' &&
    (('ontouchstart' in window && navigator.maxTouchPoints > 0) || /Mobi|Android/i.test(navigator.userAgent || ''));
  return {
    quality: detectQualityPreset(),
    fov: 78,
    sensitivity: 1.0,
    invertY: false,
    masterVolume: 0.78,
    sfxVolume: 0.9,
    ambienceVolume: 0.55,
    language: 'en',
    touchMode: !!isTouch,
    motionBlur: false,
    damageNumbers: true,
    autoPickupAmmo: true,
    perspective: 'fp',
    timeOfDay: 'golden',
    weather: 'clear',
    mode: 'solo',
    difficulty: 'regular',
    gulagEnabled: true,
    contractsEnabled: true,
    keybinds: { ...DEFAULT_KEYBINDS },
  };
}

export function loadSettings() {
  const defaults = getDefaultSettings();
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    if (!raw) return defaults;
    const parsed = JSON.parse(raw);
    return {
      ...defaults,
      ...parsed,
      keybinds: { ...DEFAULT_KEYBINDS, ...(parsed.keybinds || {}) },
    };
  } catch {
    return defaults;
  }
}

export function saveSettings(settings) {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(settings));
  } catch {
    // Ignore quota/privacy errors
  }
}
