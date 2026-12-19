// HOMTI — central, tunable game configuration.
// Distances are metres, velocities m/s, angles radians and time seconds.

export const FIELD = Object.freeze({
  // A 50 × 80 m neighbourhood pitch: almost twice the old playing area,
  // while remaining compact enough for readable 5v5 football on a phone.
  halfWidth: 25,
  halfLength: 40,
  goalWidth: 5.4,
  goalHeight: 2.25,
  postRadius: 0.065,
  ballRadius: 0.11, // Regulation size-5 physics diameter: 22 cm.
  ballMass: 0.43,  // kilograms.
  playerRadius: 0.34,
  centerCircleRadius: 4.5,
  penaltyBoxWidth: 20,
  penaltyBoxDepth: 10,
  goalAreaWidth: 10,
  goalAreaDepth: 3.5,
  penaltySpotDistance: 7.2,
});

export const PHYSICS = Object.freeze({
  fixedDt: 1 / 120,
  maxStepsPerFrame: 10,
  gravity: 9.81,
  airDensity: 1.225,       // kg/m³
  dragCoefficient: 0.47,  // dimensionless; area and 0.43 kg mass are applied in C++
  dragScale: 0.55,        // calibration multiplier on the physical quadratic-drag equation
  magnusScale: 0.0018,    // omega × v acceleration coefficient
  groundRestitution: 0.56,
  postRestitution: 0.74,
  rollingFriction: 0.48,  // legacy JavaScript fallback only
  grassFriction: 0.62,    // exponential rolling damping inside the turf, 1/s
  asphaltFriction: 1.10,  // faster energy loss on the surrounding street, 1/s
  rollingResistance: 0.32,// constant deceleration at ground contact, m/s²
  spinDamping: 0.32,
  netDepth: 1.05,
  netRestitution: 0.12,
  netDamping: 0.68,
  moisture: 0.18,         // 0..1; increases turf rolling damping by up to 25%
  maxBallSpeed: 32,
  lowSpeedRestitution: 0.22, // fraction of groundRestitution at very low impact
  sleepSpeed: 0.035,         // m/s; linear sleep threshold
  sleepSpin: 0.12,           // rad/s; angular sleep threshold
  sleepTime: 0.30,           // continuous seconds below both thresholds
  maxSubstepDistance: 0.045, // metres; native CCD travel per substep
  spinDrag: 0.0012,          // extra horizontal drag from backspin
  playerRestitution: 0.38,   // loose-ball/leg contact, within the requested 0.3..0.5
});

export const MOVEMENT = Object.freeze({
  walkSpeed: 2.5,
  runSpeed: 4.25,
  sprintSpeed: 6.35,
  acceleration: 13.5,
  deceleration: 18,
  turnRate: 10,
  sprintAcceleration: 10.5,
  fatigueAcceleration: 0.65,
  lungeImpulse: 1.65,
  separationRadius: 0.92,
  separationStrength: 2.4,
  staminaDrain: 0.055,
  staminaRecovery: 0.035,
});

export const SHOOTING = Object.freeze({
  phases: Object.freeze({
    shot: Object.freeze({ duration: 0.82, plantAt: 0.14, contactAt: 0.27 }),
    finesse: Object.freeze({ duration: 0.82, plantAt: 0.14, contactAt: 0.27 }),
    power: Object.freeze({ duration: 0.88, plantAt: 0.15, contactAt: 0.29 }),
    low: Object.freeze({ duration: 0.76, plantAt: 0.13, contactAt: 0.25 }),
    pass: Object.freeze({ duration: 0.58, plantAt: 0.12, contactAt: 0.18 }),
    through: Object.freeze({ duration: 0.62, plantAt: 0.13, contactAt: 0.20 }),
    chip: Object.freeze({ duration: 0.78, plantAt: 0.14, contactAt: 0.25 }),
    cross: Object.freeze({ duration: 0.80, plantAt: 0.15, contactAt: 0.25 }),
    clearance: Object.freeze({ duration: 0.68, plantAt: 0.13, contactAt: 0.20 }),
    tackle: Object.freeze({ duration: 0.66, plantAt: 0.14, contactAt: 0.22 }),
    feint: Object.freeze({ duration: 0.44, plantAt: 0.12, contactAt: 0.20 }),
  }),
  shotSpeedMin: 10,
  shotSpeedMax: 25,
  passSpeedMin: 8,
  passSpeedMax: 14,
  contactReach: 1.18,
  contactEfficiencyRange: 2.0, // falloff denominator multiplier from boot contact
  idealContactDistance: 0.48, // player-to-ball reference for tuning/diagnostics
  idealBootDistance: 0.12,   // anatomical boot-to-ball contact reference
  skillError: 0.07,
  speedError: 0.008,
  pressureError: 0.035,
  fatigueError: 0.09,
  staminaPower: 0.18,
  pressurePower: 0.08,
  curveAtContact: 0.35,
  footMass: 1.10,          // kg; effective striking-foot mass
  contactTime: 0.12,       // seconds; impulse = force × mass × contact factor
  shotForce: 80,
  passForce: 42,
  chipForce: 38,
  contactPointSpin: 0.32,
  aimAssist: 0.22,         // bounded correction toward the intended target
  finesseForce: 54,
  drivenForce: 72,
});

export const DRIBBLING = Object.freeze({
  // Force-based close control: the ball is never parented to the player.
  spring: 30,
  skillSpring: 7,
  damping: 10.5,
  maxAcceleration: 38,
  maxForce: 38,
  controlRadius: 1.12,
  innerControlRadius: 0.26,
  touchAhead: 0.36,
  speedTouchAhead: 0.026,
  touchSide: 0.10,
  footOffset: 0.12,
  targetDamping: 18,
  maxTouchAhead: 0.60,
  touchImpulse: 0.72,      // bounded foot-contact impulse, not per frame
  baseTouchInterval: 0.30,
  speedTouchInterval: 0.010,
  minTouchInterval: 0.22,
  maxTouchInterval: 0.38,
  captureRadius: 0.98,
  captureHeight: 0.90,
  maxCaptureSpeed: 13.5,
  firstTouchAbsorb: 0.76,  // remove 76%; retain about 24% before skill/pressure tuning
  releaseDistance: 1.50,
  releaseSeconds: 0.60,
  recoveryMargin: 0.25,
  recoverySpring: 42,
  recoveryDamping: 13,
  maxRecoverySpeed: 7.5,
  ballSpeedRatio: 1.04,
  // Heading used for the touch target: blend of stick direction and current
  // velocity, so the ball is pushed where the user is steering (not where the
  // body was facing a few frames ago).
  steerBlend: 0.78,
  cutAssist: 30,           // extra lateral pull (m/s²) while the heading changes quickly
  contactRadius: 0.16,
  contactHeight: 0.65,
  turnDeceleration: 7.0,
  skillError: 0.045,       // deterministic formula coefficients, not dice rolls
  speedError: 0.006,
  pressureError: 0.035,
  fatigueError: 0.065,
  heavyTouchPressure: 0.04,
  heavyTouchFatigue: 0.05,
  heavyTouchDistance: 0.08,
  firstTouchTime: 0.22,
  feintGrace: 0.35,
  feintErrorReduction: 0.55,
});

export const AI = Object.freeze({
  decisionInterval: 0.1, // authoritative team decisions at exactly 10 Hz
  decisionJitterSkill: 0, // reserved for deterministic per-player phase, never RNG
  switchHysteresis: 0.12,
  maxPressers: 2,
  width: 18,
  depth: 11,
  lineCompactness: 0.72,
  defensiveLineZ: 18,
  offsideMargin: 0.35,
  separationRadius: 1.15,
  steeringDamping: 7,
  shotWeight: 1.0,
  passWeight: 0.92,
  dribbleWeight: 0.82,
  shotRange: 26,
  tackleGrace: 0.55,
  tackleRange: 1.32,
  tackleMinDistance: 0.60,
  pressSpeedRatio: 0.84,
});

// Deterministic user-control rules (no randomness anywhere in switching).
export const CONTROL = Object.freeze({
  // Manual-only invariant: no pass, touch, proximity or AI score may change
  // controlledId. The only transitions are direct selection and fixed-order
  // cycle requests made explicitly by the user.
  autoSwitch: false,
  followPass: false,
  switchMargin: 1.6,      // retained for save-game/config compatibility
  switchCooldown: 0.75,   // retained for save-game/config compatibility
  manualHold: 1.6,        // diagnostic settle timer; never enables auto-switch
  passCone: 0.95,         // rad (~54 deg) around stick/facing for pass target selection
  passMaxDistance: 36,
  switchCone: 1.1,        // retained for save-game/config compatibility
});

// Pro-control extras (all deterministic).
export const PRO = Object.freeze({
  jockeySpeed: 3.0,        // m/s while jockeying (contain stance)
  jockeyAgility: 1.7,      // acceleration multiplier while jockeying
  jockeyTurn: 14,          // facing turn rate toward the ball carrier
  shieldSpeed: 2.7,        // m/s max while shielding the ball
  shieldSide: 0.30,        // m the ball is kept on the far side from the nearest opponent
  shieldRadius: 3.2,       // opponents closer than this make the shield active
  skillCooldown: 0.65,
  skillTime: 0.30,         // s during which the skill impulse is free of the soft cap
  dragBackSpeed: 2.8,
  sidestepBall: 2.4,
  sidestepBody: 2.2,
  knockOnBall: 3.4,
  knockOnBody: 1.1,
});

export const FORMATIONS = Object.freeze({
  '5v5': Object.freeze([
    { role: 'GK', line: 0, lane: 0 },
    { role: 'DEF', line: 1, lane: -0.65 }, { role: 'DEF', line: 1, lane: 0.65 },
    { role: 'MID', line: 2, lane: 0 }, { role: 'FWD', line: 3, lane: 0 },
  ]),
  // Full eleven-player reference formations for the tactical solver/debug view.
  '4-3-3': Object.freeze([
    { role: 'GK', line: 0, lane: 0 },
    ...[-0.75, -0.25, 0.25, 0.75].map((lane) => ({ role: 'DEF', line: 1, lane })),
    ...[-0.55, 0, 0.55].map((lane) => ({ role: 'MID', line: 2, lane })),
    ...[-0.65, 0, 0.65].map((lane) => ({ role: 'FWD', line: 3, lane })),
  ]),
  '4-4-2': Object.freeze([
    { role: 'GK', line: 0, lane: 0 },
    ...[-0.75, -0.25, 0.25, 0.75].map((lane) => ({ role: 'DEF', line: 1, lane })),
    ...[-0.75, -0.25, 0.25, 0.75].map((lane) => ({ role: 'MID', line: 2, lane })),
    ...[-0.3, 0.3].map((lane) => ({ role: 'FWD', line: 3, lane })),
  ]),
  '3-5-2': Object.freeze([
    { role: 'GK', line: 0, lane: 0 },
    ...[-0.6, 0, 0.6].map((lane) => ({ role: 'DEF', line: 1, lane })),
    ...[-0.85, -0.45, 0, 0.45, 0.85].map((lane) => ({ role: 'MID', line: 2, lane })),
    ...[-0.3, 0.3].map((lane) => ({ role: 'FWD', line: 3, lane })),
  ]),
});

export const CAMERA = Object.freeze({
  closeDistance: 7.8,
  closeHeight: 4.35,
  broadcastDistance: 34,
  broadcastHeight: 22,
  shotDistance: 7.4,
  shotHeight: 4.0,
  attackDistance: 7.4,
  attackHeight: 4.0,
  highBallHeight: 1.4,
  highBallDistance: 1.2,
  positionDamping: 4.6,
  lookDamping: 6.0,
  fovDamping: 5.0,
  closeFov: 60,
  shotFov: 60,
  broadcastFov: 54,
  ballLookAhead: 0.65,
  goalLookAhead: 1.8,
  velocityLookAhead: 0.12,
  maxVelocityLookAhead: 2.0,
  minHeight: 2.4,
  maxX: 23,
  maxZ: 52,
  minZoom: 0.78,
  maxZoom: 1.55,
});

export const GOALKEEPER = Object.freeze({
  reactionMin: 0.15,
  reactionMax: 0.35,
  reactionError: 0.38,       // deterministic prediction-bias coefficient
  speedError: 0.008,
  maxPredictionError: 0.65,
  shuffleSpeed: 4.6,
  readyCrouch: 0.12,
  lowReadyCrouch: 0.48,
  readyGloveForward: 0.30,
  lowGloveForward: 0.10,
  readyGloveWidth: 0.14,
  gloveWidthBallFactor: 0.12,
  gloveWidthExtraMax: 0.24,
  armLength: 0.58,
  gloveRadius: 0.11,
  shoulderWidth: 0.40,
  diveSpeed: 7.2,
  diveRecovery: 0.48,
  predictiveDiveReach: 0.28, // metres of anticipated dive reach per (m/s · s)
  maxPredictiveDiveBonus: 1.25,
  predictiveVerticalReach: 0.55,
  predictiveSpeedReach: 0.025,
  predictiveGoalDistanceReach: 0.008,
  catchSpeed: 5.8,
  catchDirectSpeed: 2.2,
  catchSpin: 8,
  catchBaseChance: 0.55,     // kept as reachability coefficients, not probabilities
  catchSkillChance: 0.35,
  parryStrength: 0.42,
  parryBaseSpeed: 2.8,
  parryMaxSpeed: 12,
  parryLift: 1.4,
});

export const RENDER = Object.freeze({
  saturation: 1.08,
  contrast: 1.06,
  exposure: 1.08,
  gamma: 2.2,
  fogDensity: 0.012,
  fogNear: 38,
  fogFar: 118,
  sunIntensity: 3.0,
  hemisphereIntensity: 1.25,
  fillIntensity: 0.55,
  floodlightIntensity: 18,
  bloomStrength: 0.18,
  bloomRadius: 0.35,
  bloomThreshold: 0.92,
  aoIntensity: 0.82,
  // Slightly enlarged only in the renderer for phone readability. Physics,
  // contacts and the regulation 0.11 m radius remain unchanged.
  ballVisualScale: 1.18,
  ballMarkerDistance: 5.5,
});

export const DUST = Object.freeze({
  density: 0.72,
  maxParticles: 240,
  lifetime: 0.55,
  lifetimeVariation: 0.25,
  riseSpeed: 0.32,
  spread: 0.42,
  speedThreshold: 1.2,
  emissionRate: 18,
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
  'بلال', 'أنس', 'وليد', 'إلياس', 'نبيل',
  'كريم', 'سامي', 'آدم', 'مروان', 'إيهاب',
  'ضياء', 'مراد', 'سفيان', 'أنيس', 'هشام',
  'رياض', 'جلال', 'نسيم', 'وسيم', 'فارس',
  'إسلام', 'يوسف',
]);

// x/z positions for team 0. Team 1 is mirrored. One goalkeeper + four outfield.
export const FORMATION = Object.freeze([
  { role: 'GK', x: 0, z: -38.2 },
  { role: 'DEF', x: -11.7, z: -19.2 },
  { role: 'DEF', x: 11.7, z: -19.2 },
  { role: 'MID', x: 0, z: -3.2 },
  { role: 'FWD', x: 0, z: 15.2 },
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
  camera: 'close',
  cameraZoom: 1,
  debug: false,
  formation: '5v5',
  resolutionScale: 1,
  saturation: RENDER.saturation,
  contrast: RENDER.contrast,
  exposure: RENDER.exposure,
  gamma: RENDER.gamma,
  fogDensity: RENDER.fogDensity,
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
    haptics: 'الاهتزاز', camera: 'الكاميرا', cameraZoom: 'تقريب وبُعد الكاميرا', broadcast: 'بث', close: 'قريبة', editControls: 'تعديل أزرار اللمس', controlScale: 'حجم الأزرار',
    graphics: 'صورة وإضاءة', exposure: 'التعريض', saturation: 'تشبع الألوان', contrast: 'التباين', fogDensity: 'ضباب الشارع', resolutionScale: 'دقة الرندر',
    opacity: 'شفافية الأزرار', save: 'حفظ', resume: 'كمّل', quit: 'خروج للقائمة', pause: 'وقفة', pauseTitle: 'استراحة صغيرة',
    goal: 'goool!', scorer: 'المسجل', chooseCelebration: 'اختار احتفالك — ولا نختارو ليك', rematch: 'ماتش آخر', menu: 'القائمة الرئيسية',
    fulltime: 'صافرة النهاية', stats: 'إحصائيات الماتش', possession: 'الاستحواذ', shots: 'التسديدات', passes: 'التمريرات', fouls: 'الأخطاء',
    reward: 'مكافأة الحومة', playerMatch: 'راجل الماتش', pass: 'باس', replay: 'إعادة', replaySkip: 'المس الشاشة للتخطي', skill: 'مهارة', jockey: 'ثبات', shield: 'حماية', shoot: 'تسديد', sprint: 'جري', tackle: 'تدخل', chip: 'لوب',
    stamina: 'الطاقة', loading: 'كنجهّزو الحومة…', tip: 'نصيحة: اضغط مطوّل على التسديد باش تزيد القوة، وحرّك العصا باش توجّه الكورة.',
    tutorial: 'أهلا بيك في حومتي', tutorialBody: 'حرّك بالعصا، مرّر بـ BAS، واضغط مطوّل على التسديد. اختار أي لاعب من شريط أرقام الفريق، أو استعمل زر التبديل للانتقال بالترتيب. التحكم ما يتبدلش وحدو. كمبيوتر: WASD + Espace + E والأرقام 1–5.',
    squad: 'لعيبتك — اختار بيدك', needBall: 'الكورة ماشي عند اللاعب هذا — اختار اللاعب اللي عندو الكورة من شريط الفريق.',
    manualHelp: '<b>التحكم اليدوي فقط:</b> الباس والاستحواذ والذكاء الاصطناعي ما يبدلوش اللاعب المختار. اختار من شريط الفريق أو استعمل زر التبديل.',
    next: 'فهمت، يلا', skip: 'تخطى', rotate: 'دوّر الهاتف أفقًا لأحلى تجربة', continue: 'كمّل على كل',
    locked: 'محتاج عملات', buy: 'افتح', purchased: 'مفتوح', coins: 'عملة', back: 'رجوع', online: 'تشتغل بلا إنترنت',
    demo: 'لعيبة الحومة يتمرنوا', vs: 'مواجهة الحومة', weather: 'عصر جزائري', street: 'شارع باب الواد — تخيّل منّا',
  },
  fr: {
    dir: 'ltr', game: 'HOMTI', tagline: 'Le football dans la rue… le quartier est le stade', quick: 'Match rapide', training: 'Entraînement',
    setup: 'Prépare le match', yourTeam: 'Choisis ton équipe', duration: 'Durée', minutes: 'min', start: 'Jouer', settings: 'Réglages',
    how: 'Comment jouer', store: 'Boutique', missions: 'Missions', leaders: 'Classement', language: 'Langue', quality: 'Qualité',
    low: 'Basse', medium: 'Moyenne', high: 'Haute', sound: 'Effets', crowd: 'Public', commentary: 'Commentaire audio expérimental',
    haptics: 'Vibration', camera: 'Caméra', cameraZoom: 'Zoom de la caméra', broadcast: 'Broadcast', close: 'Proche', editControls: 'Modifier les commandes', controlScale: 'Taille',
    graphics: 'Image et lumière', exposure: 'Exposition', saturation: 'Saturation', contrast: 'Contraste', fogDensity: 'Brouillard', resolutionScale: 'Échelle de rendu',
    opacity: 'Opacité', save: 'Sauver', resume: 'Continuer', quit: 'Quitter', pause: 'Pause', pauseTitle: 'Petite pause',
    goal: 'BUT !', scorer: 'Buteur', chooseCelebration: 'Choisis ta célébration', rematch: 'Revanche', menu: 'Menu principal',
    fulltime: 'Coup de sifflet final', stats: 'Statistiques', possession: 'Possession', shots: 'Tirs', passes: 'Passes', fouls: 'Fautes',
    reward: 'Récompense', playerMatch: 'Homme du match', pass: 'Passe', replay: 'Ralenti', replaySkip: 'Touchez pour passer', skill: 'Dribble', jockey: 'Contenir', shield: 'Protéger', shoot: 'Tir', sprint: 'Sprint', tackle: 'Tacle', chip: 'Loftée',
    stamina: 'Énergie', loading: 'Le quartier arrive…', tip: 'Maintiens le tir pour la puissance et dirige avec le joystick.',
    tutorial: 'Bienvenue dans HOMTI', tutorialBody: 'Joystick pour courir, PASSE pour passer, maintien du TIR pour frapper. Choisis un joueur dans la barre du squad ou utilise SWITCH dans l’ordre. Aucun changement automatique. Clavier : WASD + Espace + E et touches 1–5.',
    squad: 'Ton squad — choix manuel', needBall: 'Le ballon n’est pas à ce joueur — sélectionne le porteur dans la barre du squad.',
    manualHelp: '<b>Contrôle manuel uniquement :</b> les passes, la possession et l’IA ne changent jamais le joueur sélectionné. Choisis dans la barre du squad ou utilise SWITCH.',
    next: 'Compris', skip: 'Passer', rotate: 'Tourne ton téléphone en paysage', continue: 'Continuer quand même',
    locked: 'Pièces requises', buy: 'Débloquer', purchased: 'Débloqué', coins: 'pièces', back: 'Retour', online: 'Fonctionne hors ligne',
    demo: 'Les joueurs du quartier', vs: 'Match du quartier', weather: 'Fin d’après-midi', street: 'Rue imaginaire inspirée d’Alger',
  },
  en: {
    dir: 'ltr', game: 'HOMTI', tagline: 'Street football… the neighbourhood is the stadium', quick: 'Quick match', training: 'Free training',
    setup: 'Set up your street match', yourTeam: 'Choose your team', duration: 'Match length', minutes: 'min', start: 'Let’s play', settings: 'Settings',
    how: 'How to play', store: 'Store', missions: 'Missions', leaders: 'Leaderboard', language: 'Language', quality: 'Graphics quality',
    low: 'Low', medium: 'Medium', high: 'High', sound: 'Effects', crowd: 'Crowd', commentary: 'Experimental voice commentary',
    haptics: 'Haptics', camera: 'Camera', cameraZoom: 'Camera zoom', broadcast: 'Broadcast', close: 'Close', editControls: 'Edit touch controls', controlScale: 'Button size',
    graphics: 'Graphics and lighting', exposure: 'Exposure', saturation: 'Saturation', contrast: 'Contrast', fogDensity: 'Street fog', resolutionScale: 'Render scale',
    opacity: 'Button opacity', save: 'Save', resume: 'Resume', quit: 'Quit to menu', pause: 'Pause', pauseTitle: 'Take a breather',
    goal: 'GOOOL!', scorer: 'Scorer', chooseCelebration: 'Pick your celebration', rematch: 'Rematch', menu: 'Main menu',
    fulltime: 'Full time', stats: 'Match stats', possession: 'Possession', shots: 'Shots', passes: 'Passes', fouls: 'Fouls',
    reward: 'Street reward', playerMatch: 'Player of the match', pass: 'PASS', replay: 'REPLAY', replaySkip: 'Tap to skip', skill: 'SKILL', jockey: 'JOCKEY', shield: 'SHIELD', shoot: 'SHOOT', sprint: 'RUN', tackle: 'TACKLE', chip: 'CHIP',
    stamina: 'Stamina', loading: 'Building the neighbourhood…', tip: 'Hold shoot for power and use the stick to aim your shot.',
    tutorial: 'Welcome to HOMTI', tutorialBody: 'Move with the stick, pass with PASS and hold SHOOT. Pick any player from the squad bar or use SWITCH to cycle in order. Control never switches automatically. Keyboard: WASD + Space + E and number keys 1–5.',
    squad: 'Your squad — manual select', needBall: 'This player does not have the ball — select the carrier from the squad bar.',
    manualHelp: '<b>Manual-only control:</b> passing, possession and AI never change your selected player. Use the squad bar or SWITCH yourself.',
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
