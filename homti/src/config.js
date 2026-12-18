// HOMTI — central, tunable game configuration.
// Distances are metres, velocities m/s, angles radians and time seconds.

export const FIELD = Object.freeze({
  halfWidth: 15,
  halfLength: 22,
  goalWidth: 5.4,
  goalHeight: 2.25,
  postRadius: 0.065,
  ballRadius: 0.11, // FIFA size 5: approximately 22 cm diameter.
  ballMass: 0.43,  // kilograms.
  playerRadius: 0.34,
});

export const PHYSICS = Object.freeze({
  fixedDt: 1 / 120,
  maxStepsPerFrame: 10,
  gravity: 9.81,
  airDensity: 1.225,
  dragCoefficient: 0.47,
  dragScale: 0.013,
  magnusScale: 0.0018,
  groundRestitution: 0.56,
  postRestitution: 0.74,
  rollingFriction: 0.48,
  spinDamping: 0.32,
  maxBallSpeed: 32,
});

export const MOVEMENT = Object.freeze({
  walkSpeed: 2.5,
  runSpeed: 4.25,
  sprintSpeed: 6.35,
  acceleration: 13.5,
  deceleration: 18,
  turnRate: 10,
  staminaDrain: 0.055,
  staminaRecovery: 0.035,
});

export const QUALITY = Object.freeze({
  low: { pixelRatio: 0.75, shadows: false, shadowSize: 512, buildings: 2, props: 0.45, particles: 24, animationStride: 3 },
  medium: { pixelRatio: 1.1, shadows: true, shadowSize: 1024, buildings: 3, props: 0.75, particles: 70, animationStride: 2 },
  high: { pixelRatio: 1.5, shadows: true, shadowSize: 2048, buildings: 4, props: 1, particles: 140, animationStride: 1 },
});

export const TEAMS = Object.freeze([
  {
    id: 'eagles', short: 'HOM', color: '#00a651', threeColor: 0x00a651,
    secondary: '#f4c542', threeSecondary: 0xf4c542, text: '#ffffff',
    name: { ar: 'نسور الحومة', fr: 'Aigles du Quartier', en: 'Neighbourhood Eagles' },
  },
  {
    id: 'falcons', short: 'DZ', color: '#d71920', threeColor: 0xd71920,
    secondary: '#ffffff', threeSecondary: 0xffffff, text: '#ffffff',
    name: { ar: 'صقور الباب', fr: 'Faucons de la Rue', en: 'Street Falcons' },
  },
]);

export const PLAYER_NAMES = Object.freeze([
  'أمين', 'ياسين', 'رضا', 'مهدي', 'أيوب',
  'بلال', 'أنس', ' وليد', 'إلياس', 'نبيل',
]);

// x/z positions for team 0. Team 1 is mirrored. One goalkeeper + four outfield.
export const FORMATION = Object.freeze([
  { role: 'GK', x: 0, z: -20.2 },
  { role: 'DEF', x: -5.8, z: -10.5 },
  { role: 'DEF', x: 5.8, z: -10.5 },
  { role: 'MID', x: 0, z: -2.5 },
  { role: 'FWD', x: 0, z: 7.5 },
]);

export const CELEBRATIONS = Object.freeze([
  { id: 'spin', icon: 'spin', cost: 0, name: { ar: 'سيو — قفزة النسر', fr: 'Siuuu — saut de l’aigle', en: 'Siuuu — eagle jump' } },
  { id: 'slide', icon: 'slide', cost: 0, name: { ar: 'انزلاق على الركبة', fr: 'Glissade sur le genou', en: 'Knee slide' } },
  { id: 'corner', icon: 'corner', cost: 80, name: { ar: 'راية الركن', fr: 'Drapeau de corner', en: 'Corner flag' } },
  { id: 'cradle', icon: 'cradle', cost: 100, name: { ar: 'تهزيرة البيبي', fr: 'Berceau bébé', en: 'Baby cradle' } },
  { id: 'silent', icon: 'silent', cost: 0, name: { ar: 'النظرة الصامتة', fr: 'Geste silencieux', en: 'Silent gesture' } },
  { id: 'dance', icon: 'dance', cost: 150, name: { ar: 'رقصة الأصحاب', fr: 'Danse du groupe', en: 'Group dance' } },
  { id: 'plane', icon: 'plane', cost: 0, name: { ar: 'الطيارة', fr: 'Avion', en: 'Airplane' } },
  { id: 'shirt', icon: 'shirt', cost: 250, name: { ar: 'تقبيل الشارة والقميص', fr: 'Baiser du blason', en: 'Badge / shirt kiss' } },
  { id: 'message', icon: 'message', cost: 300, name: { ar: 'قميص برسالة', fr: 'Maillot avec message', en: 'Shirt message' } },
  { id: 'sky', icon: 'sky', cost: 0, name: { ar: 'الإشارة إلى السماء', fr: 'Vers le ciel', en: 'Point to the sky' } },
  { id: 'sujood', icon: 'sujood', cost: 120, name: { ar: 'سجود شكر باحترام', fr: 'Soujud respectueux', en: 'Respectful sujood' } },
  { id: 'crowd', icon: 'crowd', cost: 120, name: { ar: 'نطة مع الجمهور', fr: 'Saut avec le public', en: 'Crowd jump' } },
  { id: 'anger', icon: 'anger', cost: 400, name: { ar: 'صرخة الغضب', fr: 'Cri intense', en: 'Fiery roar' } },
  { id: 'lens', icon: 'lens', cost: 180, name: { ar: 'إشارة الكاميرا', fr: 'Geste vers l’objectif', en: 'Camera-lens gesture' } },
  { id: 'windmill', icon: 'windmill', cost: 220, name: { ar: 'جري الطاحونة', fr: 'Course moulinet', en: 'Playful windmill run' } },
]);

export const DEFAULT_SETTINGS = Object.freeze({
  language: 'ar',
  quality: 'medium',
  matchMinutes: 3,
  sound: 0.72,
  crowd: 0.48,
  commentary: true,
  commentaryLanguage: 'ar',
  haptics: true,
  camera: 'broadcast',
  userTeam: 0,
  controlLayout: {},
  controlScale: 1,
  controlOpacity: 0.82,
  tutorialSeen: false,
  coins: 100,
  unlocked: ['spin', 'slide', 'plane', 'silent', 'sky'],
});

export const I18N = Object.freeze({
  ar: {
    dir: 'rtl', game: 'حومتي', tagline: 'الكورة في الشارع… والحومة هي الملعب', quick: 'مباراة سريعة', training: 'تدريب حر',
    setup: 'جهّز ماتش الحومة', yourTeam: 'اختار فريقك', duration: 'مدة الماتش', minutes: 'دقائق', start: 'يلا نلعب', settings: 'الإعدادات',
    how: 'كيفاش نلعب', store: 'المتجر', missions: 'المهام', leaders: 'المتصدرين', language: 'اللغة', quality: 'جودة الرسوم',
    low: 'منخفضة', medium: 'متوسطة', high: 'عالية', sound: 'صوت المؤثرات', crowd: 'صوت الجمهور', commentary: 'تعليق صوتي تجريبي',
    haptics: 'الاهتزاز', camera: 'الكاميرا', broadcast: 'بث', close: 'قريبة', editControls: 'تعديل أزرار اللمس', controlScale: 'حجم الأزرار',
    opacity: 'شفافية الأزرار', save: 'حفظ', resume: 'كمّل', quit: 'خروج للقائمة', pause: 'وقفة', pauseTitle: 'استراحة صغيرة',
    goal: 'goool!', scorer: 'المسجل', chooseCelebration: 'اختار احتفالك — ولا نختارو ليك', rematch: 'ماتش آخر', menu: 'القائمة الرئيسية',
    fulltime: 'صافرة النهاية', stats: 'إحصائيات الماتش', possession: 'الاستحواذ', shots: 'التسديدات', passes: 'التمريرات', fouls: 'الأخطاء',
    reward: 'مكافأة الحومة', playerMatch: 'راجل الماتش', pass: 'باس', shoot: 'تسديد', sprint: 'جري', tackle: 'تدخل', chip: 'لوب',
    stamina: 'الطاقة', loading: 'كنجهّزو الحومة…', tip: 'نصيحة: اضغط مطوّل على التسديد باش تزيد القوة، وحرّك العصا باش توجّه الكورة.',
    tutorial: 'أهلا بيك في حومتي', tutorialBody: 'حرّك بالعصا، مرّر بـ BAS، واضغط مطوّل على التسديد. على الكمبيوتر: WASD + Espace + E.',
    next: 'فهمت، يلا', skip: 'تخطى', rotate: 'دوّر الهاتف أفقًا لأحلى تجربة', continue: 'كمّل على كل',
    locked: 'محتاج عملات', buy: 'افتح', purchased: 'مفتوح', coins: 'عملة', back: 'رجوع', online: 'تشتغل بلا إنترنت',
    demo: 'لعيبة الحومة يتمرنوا', vs: 'مواجهة الحومة', weather: 'عصر جزائري', street: 'شارع باب الواد — تخيّل منّا',
  },
  fr: {
    dir: 'ltr', game: 'HOMTI', tagline: 'Le football dans la rue… le quartier est le stade', quick: 'Match rapide', training: 'Entraînement',
    setup: 'Prépare le match', yourTeam: 'Choisis ton équipe', duration: 'Durée', minutes: 'min', start: 'Jouer', settings: 'Réglages',
    how: 'Comment jouer', store: 'Boutique', missions: 'Missions', leaders: 'Classement', language: 'Langue', quality: 'Qualité',
    low: 'Basse', medium: 'Moyenne', high: 'Haute', sound: 'Effets', crowd: 'Public', commentary: 'Commentaire audio expérimental',
    haptics: 'Vibration', camera: 'Caméra', broadcast: 'Broadcast', close: 'Proche', editControls: 'Modifier les commandes', controlScale: 'Taille',
    opacity: 'Opacité', save: 'Sauver', resume: 'Continuer', quit: 'Quitter', pause: 'Pause', pauseTitle: 'Petite pause',
    goal: 'BUT !', scorer: 'Buteur', chooseCelebration: 'Choisis ta célébration', rematch: 'Revanche', menu: 'Menu principal',
    fulltime: 'Coup de sifflet final', stats: 'Statistiques', possession: 'Possession', shots: 'Tirs', passes: 'Passes', fouls: 'Fautes',
    reward: 'Récompense', playerMatch: 'Homme du match', pass: 'Passe', shoot: 'Tir', sprint: 'Sprint', tackle: 'Tacle', chip: 'Loftée',
    stamina: 'Énergie', loading: 'Le quartier arrive…', tip: 'Maintiens le tir pour la puissance et dirige avec le joystick.',
    tutorial: 'Bienvenue dans HOMTI', tutorialBody: 'Joystick pour courir, PASSE pour passer, maintien du TIR pour frapper. Clavier : WASD + Espace + E.',
    next: 'Compris', skip: 'Passer', rotate: 'Tourne ton téléphone en paysage', continue: 'Continuer quand même',
    locked: 'Pièces requises', buy: 'Débloquer', purchased: 'Débloqué', coins: 'pièces', back: 'Retour', online: 'Fonctionne hors ligne',
    demo: 'Les joueurs du quartier', vs: 'Match du quartier', weather: 'Fin d’après-midi', street: 'Rue imaginaire inspirée d’Alger',
  },
  en: {
    dir: 'ltr', game: 'HOMTI', tagline: 'Street football… the neighbourhood is the stadium', quick: 'Quick match', training: 'Free training',
    setup: 'Set up your street match', yourTeam: 'Choose your team', duration: 'Match length', minutes: 'min', start: 'Let’s play', settings: 'Settings',
    how: 'How to play', store: 'Store', missions: 'Missions', leaders: 'Leaderboard', language: 'Language', quality: 'Graphics quality',
    low: 'Low', medium: 'Medium', high: 'High', sound: 'Effects', crowd: 'Crowd', commentary: 'Experimental voice commentary',
    haptics: 'Haptics', camera: 'Camera', broadcast: 'Broadcast', close: 'Close', editControls: 'Edit touch controls', controlScale: 'Button size',
    opacity: 'Button opacity', save: 'Save', resume: 'Resume', quit: 'Quit to menu', pause: 'Pause', pauseTitle: 'Take a breather',
    goal: 'GOOOL!', scorer: 'Scorer', chooseCelebration: 'Pick your celebration', rematch: 'Rematch', menu: 'Main menu',
    fulltime: 'Full time', stats: 'Match stats', possession: 'Possession', shots: 'Shots', passes: 'Passes', fouls: 'Fouls',
    reward: 'Street reward', playerMatch: 'Player of the match', pass: 'PASS', shoot: 'SHOOT', sprint: 'RUN', tackle: 'TACKLE', chip: 'CHIP',
    stamina: 'Stamina', loading: 'Building the neighbourhood…', tip: 'Hold shoot for power and use the stick to aim your shot.',
    tutorial: 'Welcome to HOMTI', tutorialBody: 'Move with the stick, pass with PASS and hold SHOOT. Keyboard: WASD + Space + E.',
    next: 'Got it', skip: 'Skip', rotate: 'Rotate your phone for the best experience', continue: 'Continue anyway',
    locked: 'Coins required', buy: 'Unlock', purchased: 'Unlocked', coins: 'coins', back: 'Back', online: 'Works offline',
    demo: 'Neighbourhood players training', vs: 'Street matchup', weather: 'Algerian late afternoon', street: 'Imaginary street inspired by Algiers',
  },
});

export function translate(language, key, variables = {}) {
  const table = I18N[language] || I18N.ar;
  let text = table[key] ?? I18N.en[key] ?? key;
  for (const [name, value] of Object.entries(variables)) text = text.replaceAll(`{${name}}`, String(value));
  return text;
}
