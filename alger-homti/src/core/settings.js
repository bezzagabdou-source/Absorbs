/**
 * ALGER HOMTI — settings, quality tiers and localisation.
 * Everything persists to localStorage so a phone keeps its setup between runs.
 */

export const QUALITY_TIERS = ['ultra', 'high', 'medium', 'low'];

export const QUALITY_PRESETS = {
  ultra: {
    label: 'ULTRA',
    pixelRatio: 2.0,
    shadowMap: 2048,
    shadowSoft: true,
    shadows: true,
    drawDistance: 320,
    fogNear: 90,
    fogFar: 430,
    bloom: true,
    bloomStrength: 0.72,
    bloomRadius: 0.55,
    bloomRes: 0.5,
    particles: 1.0,
    traffic: 1.0,
    pedestrians: 1.0,
    anisotropy: 8,
    msaa: 4,
    textureScale: 1,
    fov: 68,
  },
  high: {
    label: 'HIGH',
    pixelRatio: 1.6,
    shadowMap: 1024,
    shadowSoft: true,
    shadows: true,
    drawDistance: 250,
    fogNear: 75,
    fogFar: 360,
    bloom: true,
    bloomStrength: 0.55,
    bloomRadius: 0.5,
    bloomRes: 0.4,
    particles: 0.72,
    traffic: 0.7,
    pedestrians: 0.7,
    anisotropy: 4,
    msaa: 2,
    textureScale: 1,
    fov: 68,
  },
  medium: {
    label: 'MEDIUM',
    pixelRatio: 1.25,
    shadowMap: 512,
    shadowSoft: false,
    shadows: true,
    drawDistance: 180,
    fogNear: 55,
    fogFar: 280,
    bloom: false,
    bloomStrength: 0,
    bloomRadius: 0,
    bloomRes: 0.35,
    particles: 0.45,
    traffic: 0.45,
    pedestrians: 0.45,
    anisotropy: 2,
    msaa: 0,
    textureScale: 0.75,
    fov: 66,
  },
  low: {
    label: 'LOW',
    pixelRatio: 1.0,
    shadowMap: 0,
    shadowSoft: false,
    shadows: false,
    drawDistance: 120,
    fogNear: 40,
    fogFar: 190,
    bloom: false,
    bloomStrength: 0,
    bloomRadius: 0,
    bloomRes: 0,
    particles: 0.22,
    traffic: 0.25,
    pedestrians: 0.25,
    anisotropy: 1,
    msaa: 0,
    textureScale: 0.5,
    fov: 64,
  },
};

export const LANGS = {
  ar: {
    dir: 'rtl',
    name: 'العربية',
    play: 'ابدأ اللعب',
    playHint: 'عالم مفتوح',
    resume: 'متابعة الرحلة',
    resumeHint: 'آخر موقع محفوظ',
    settings: 'الإعدادات',
    settingsHint: 'جودة · صوت · تحكم',
    about: 'عن اللعبة',
    aboutHint: 'مصادر مفتوحة',
    subtitle: 'الجزائر العاصمة — قصبة، باب الوادي، ومقام الشهيد',
    settingsTitle: 'إعدادات اللعبة',
    settingsSub: 'كل شيء قابل للتعديل — الجودة الافتراضية ULTRA',
    quality: 'مستوى الجودة',
    qualityNote: 'ULTRA: ظلال ناعمة، انعكاسات، جسيمات كاملة. LOW: أداء أقصى على الهواتف القديمة.',
    shadows: 'الظلال',
    drawDistance: 'مدى الرؤية',
    bloom: 'التوهج',
    particles: 'الجسيمات',
    master: 'الصوت العام',
    music: 'الموسيقى',
    sfx: 'المؤثرات والأصوات',
    sens: 'حساسية النظر',
    lang: 'اللغة',
    voice: 'الأصوات الجزائرية (دارجة)',
    optMusic: 'موسيقى المدينة',
    fps: 'عرض عداد الإطارات',
    leftHand: 'أزرار التحكم على اليسار',
    reset: 'استعادة الافتراضي',
    apply: 'تطبيق',
    paused: 'إيقاف مؤقت',
    resumePlay: 'متابعة',
    saveGame: 'حفظ اللعبة',
    quitMenu: 'الخروج للقائمة',
    health: 'الصحة',
    stamina: 'الطاقة',
    mission: 'المهمة',
  },
  fr: {
    dir: 'ltr',
    name: 'Français',
    play: 'JOUER',
    playHint: 'Monde ouvert',
    resume: 'CONTINUER',
    resumeHint: 'Dernière sauvegarde',
    settings: 'RÉGLAGES',
    settingsHint: 'Qualité · Audio · Contrôles',
    about: 'À PROPOS',
    aboutHint: 'Open source',
    subtitle: 'Alger — Casbah, Bab El Oued et Maqam Echahid',
    settingsTitle: 'Réglages du jeu',
    settingsSub: 'Tout est réglable — qualité par défaut ULTRA',
    quality: 'Qualité graphique',
    qualityNote: 'ULTRA : ombres douces, bloom, particules. LOW : performance maximale.',
    shadows: 'Ombres',
    drawDistance: 'Distance de vue',
    bloom: 'Bloom',
    particles: 'Particules',
    master: 'Volume général',
    music: 'Musique',
    sfx: 'Effets & voix',
    sens: 'Sensibilité',
    lang: 'Langue',
    voice: 'Voix algériennes (darija)',
    optMusic: 'Musique de la ville',
    fps: 'Compteur de FPS',
    leftHand: 'Boutons à gauche',
    reset: 'Par défaut',
    apply: 'APPLIQUER',
    paused: 'PAUSE',
    resumePlay: 'Reprendre',
    saveGame: 'Sauvegarder',
    quitMenu: 'Menu principal',
    health: 'VIE',
    stamina: 'ENDURANCE',
    mission: 'MISSION',
  },
  en: {
    dir: 'ltr',
    name: 'English',
    play: 'PLAY',
    playHint: 'Open world',
    resume: 'CONTINUE',
    resumeHint: 'Last save',
    settings: 'SETTINGS',
    settingsHint: 'Quality · Audio · Controls',
    about: 'ABOUT',
    aboutHint: 'Open source',
    subtitle: 'Algiers — Casbah, Bab El Oued and Maqam Echahid',
    settingsTitle: 'Game settings',
    settingsSub: 'Everything is adjustable — default quality ULTRA',
    quality: 'Graphics quality',
    qualityNote: 'ULTRA: soft shadows, bloom, full particles. LOW: maximum performance.',
    shadows: 'Shadows',
    drawDistance: 'Draw distance',
    bloom: 'Bloom',
    particles: 'Particles',
    master: 'Master volume',
    music: 'Music',
    sfx: 'SFX & voice',
    sens: 'Look sensitivity',
    lang: 'Language',
    voice: 'Algerian voices (darija)',
    optMusic: 'City music',
    fps: 'FPS counter',
    leftHand: 'Buttons on the left',
    reset: 'Defaults',
    apply: 'APPLY',
    paused: 'PAUSED',
    resumePlay: 'Resume',
    saveGame: 'Save game',
    quitMenu: 'Main menu',
    health: 'HEALTH',
    stamina: 'STAMINA',
    mission: 'OBJECTIVE',
  },
};

export const DEFAULT_SETTINGS = {
  quality: 'ultra',
  shadows: 3, // 0 off, 1 512, 2 1024, 3 2048
  draw: 3,
  bloom: 2, // 0 off, 1 low, 2 full
  particles: 3,
  master: 0.8,
  music: 0.55,
  sfx: 0.85,
  sens: 1.0,
  lang: 'ar',
  voice: true,
  musicOn: true,
  showFps: false,
  leftHand: false,
};

const KEY = 'alger-homti:settings:v1';

function clamp(v, a, b) {
  return v < a ? a : v > b ? b : v;
}

export function loadSettings() {
  let raw = null;
  try {
    raw = JSON.parse(localStorage.getItem(KEY) || 'null');
  } catch {
    raw = null;
  }
  const s = { ...DEFAULT_SETTINGS, ...(raw || {}) };
  if (!QUALITY_TIERS.includes(s.quality)) s.quality = 'ultra';
  s.shadows = clamp(Number(s.shadows) || 0, 0, 3);
  s.draw = clamp(Number(s.draw) || 0, 0, 3);
  s.bloom = clamp(Number(s.bloom) || 0, 0, 2);
  s.particles = clamp(Number(s.particles) || 0, 0, 3);
  s.master = clamp(Number(s.master), 0, 1);
  s.music = clamp(Number(s.music), 0, 1);
  s.sfx = clamp(Number(s.sfx), 0, 1);
  s.sens = clamp(Number(s.sens) || 1, 0.3, 2.2);
  return s;
}

export function saveSettings(s) {
  try {
    localStorage.setItem(KEY, JSON.stringify(s));
  } catch {
    /* private mode — ignore */
  }
}

/**
 * Turns the user's slider positions into a concrete render preset.
 * Quality tier sets the baseline; the individual sliders then override
 * only the feature they control, so a player can run ULTRA with no shadows
 * on a weak GPU.
 */
export function resolvePreset(s) {
  const base = QUALITY_PRESETS[s.quality] || QUALITY_PRESETS.ultra;
  const shadowSizes = [0, 512, 1024, 2048];
  const drawScales = [0.55, 0.75, 1.0, 1.25];
  const particleScales = [0.0, 0.3, 0.65, 1.0];
  const bloomScales = [0, 0.5, 1];

  const shadowsWanted = s.shadows > 0;
  const shadowMap = Math.min(shadowSizes[s.shadows] || 0, base.shadowMap || 0) || (base.shadows ? shadowSizes[s.shadows] : 0);
  const drawDistance = Math.round(base.drawDistance * drawScales[s.draw]);
  const particles = base.particles * particleScales[s.particles];
  const bloomOn = base.bloom && s.bloom > 0;

  return {
    ...base,
    shadows: shadowsWanted && shadowMap > 0,
    shadowMap,
    drawDistance,
    fogNear: Math.round(base.fogNear * drawScales[s.draw]),
    fogFar: Math.round(base.fogFar * drawScales[s.draw]),
    bloom: bloomOn,
    bloomStrength: base.bloomStrength * bloomScales[s.bloom],
    particles,
    traffic: base.traffic,
    pedestrians: base.pedestrians,
    anisotropy: base.anisotropy,
    fov: base.fov,
    tier: s.quality,
  };
}

export function pickLang(code) {
  return LANGS[code] || LANGS.ar;
}

export const money = (n) =>
  'دج ' + Math.round(n).toLocaleString('fr-FR').replace(/\u202f/g, ' ');

/** Studio / credit block shown in the About screen and README. */
export const STUDIO = {
  name: 'Absorbs Studio',
  game: 'ALGER HOMTI',
  version: '1.0.0',
  openSource: [
    { name: 'Three.js', license: 'MIT', use: '3D renderer, geometry, post-processing' },
    { name: 'esbuild', license: 'MIT', use: 'bundling' },
    { name: 'IBM Plex Sans Arabic', license: 'OFL-1.1', use: 'Arabic UI typography' },
    { name: 'Anton', license: 'OFL-1.1', use: 'display typography' },
    { name: 'WebAudio API', license: 'W3C', use: 'procedural music, ambience, voices' },
    { name: 'Android WebView + Gradle', license: 'Apache-2.0', use: 'native APK shell' },
  ],
};
