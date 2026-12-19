import * as THREE from 'three';

export const clamp = (value, min, max) => Math.max(min, Math.min(max, value));
export const lerp = (a, b, t) => a + (b - a) * t;
export const damp = (a, b, lambda, dt) => lerp(a, b, 1 - Math.exp(-lambda * dt));
export const smoothstep = (min, max, value) => {
  const x = clamp((value - min) / (max - min || 1), 0, 1);
  return x * x * (3 - 2 * x);
};
export const distance2D = (a, b) => Math.hypot(a.x - b.x, a.z - b.z);
export const flatDistance = (a, b) => distance2D(a, b);

/**
 * Convert stick/screen directions to the deterministic world grid.
 * The playable camera sits at -side Z and looks toward +side Z, so screen
 * right is -side X while screen up is +side Z. Keeping this in one function
 * prevents movement and kick aiming from developing opposite sign conventions.
 */
export function screenDirectionToWorld(x, z, team) {
  const side = team === 0 ? 1 : -1;
  return { x: -(x || 0) * side, z: (z || 0) * side };
}

export function shouldRegisterServiceWorker(locationLike, secureContext) {
  if (!secureContext || !/^https?:$/.test(locationLike?.protocol || '')) return false;
  // WebViewAssetLoader already provides an offline https origin. Registering a
  // second worker there can intercept its virtual assets and break the APK.
  return locationLike.hostname !== 'appassets.androidplatform.net';
}

export function angleDelta(from, to) {
  return Math.atan2(Math.sin(to - from), Math.cos(to - from));
}

export function dampAngle(from, to, lambda, dt) {
  return from + angleDelta(from, to) * (1 - Math.exp(-lambda * dt));
}

export function seededRandom(seed = 0x48d17) {
  let state = seed >>> 0;
  return () => {
    state += 0x6D2B79F5;
    let t = state;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

export function horizontal(vector) {
  return new THREE.Vector3(vector.x, 0, vector.z);
}

export function safeStorage() {
  try {
    const key = '__homti_storage_test__';
    localStorage.setItem(key, '1');
    localStorage.removeItem(key);
    return localStorage;
  } catch {
    const memory = new Map();
    return {
      getItem: (key) => memory.get(key) ?? null,
      setItem: (key, value) => memory.set(key, String(value)),
      removeItem: (key) => memory.delete(key),
    };
  }
}

export function loadSettings(defaults) {
  const storage = safeStorage();
  try {
    const saved = JSON.parse(storage.getItem('homti.settings.v1') || '{}');
    return {
      ...defaults,
      ...saved,
      unlocked: [...new Set([...defaults.unlocked, ...(Array.isArray(saved.unlocked) ? saved.unlocked : [])])],
    };
  } catch {
    return { ...defaults, unlocked: [...defaults.unlocked] };
  }
}

export function saveSettings(settings) {
  safeStorage().setItem('homti.settings.v1', JSON.stringify(settings));
}

export function formatClock(seconds, duration = 90 * 60) {
  const safeDuration = Number.isFinite(duration) && duration > 0 ? duration : 1;
  const matchSeconds = clamp(seconds / safeDuration, 0, 1) * 90 * 60;
  const minutes = Math.floor(matchSeconds / 60);
  const secs = Math.floor(matchSeconds % 60);
  return `${String(minutes).padStart(2, '0')}:${String(secs).padStart(2, '0')}`;
}

export function disposeObject(root) {
  const geometries = new Set();
  const materials = new Set();
  const textures = new Set();
  root?.traverse?.((object) => {
    if (object.geometry) geometries.add(object.geometry);
    for (const material of Array.isArray(object.material) ? object.material : [object.material]) {
      if (!material) continue;
      materials.add(material);
      for (const value of Object.values(material)) if (value?.isTexture) textures.add(value);
    }
  });
  geometries.forEach((geometry) => geometry.dispose());
  materials.forEach((material) => material.dispose());
  textures.forEach((texture) => texture.dispose());
}
