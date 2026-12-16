export type QualityTier = 'low' | 'medium' | 'high';
export type Language = 'en' | 'fr' | 'ar';
export type MapId = 'cite' | 'casbah' | 'toits_rouges' | 'place' | 'village';
export type GoalMarkerStyle = 'stones' | 'bricks' | 'sandals' | 'backpacks';
export type BallVariant = 'leather' | 'plastic' | 'heavy' | 'retro' | 'gold';
export type GameMode = 'quick' | 'tournament' | 'career' | 'skills' | 'penalty' | 'tutorial';
export type TeamSide = 0 | 1;
export type DifficultyLevel = 'easy' | 'medium' | 'hard' | 'legend';
export type PlayerPersonality = 'balanced' | 'aggressive' | 'dribbler' | 'lazy' | 'tricky' | 'legend';
export type PlayerRole = 'GK' | 'DEF' | 'MID' | 'FWD';
export type SurfaceType = 'asphalt' | 'dirt' | 'cobble' | 'concrete' | 'grass' | 'puddle';
export type CameraPreset = 'broadcast' | 'low' | 'end' | 'top';
export type TimeOfDay = 'afternoon' | 'golden' | 'sunset' | 'dusk';

export type SkillMoveType = 'none' | 'feint_l' | 'feint_r' | 'stepover' | 'dragback' | 'roulette' | 'nutmeg';
export type ShotKind = 'pass' | 'through' | 'lob' | 'power' | 'placed' | 'chip' | 'knuckle' | 'outside' | 'volley' | 'header' | 'bicycle';
export type CelebrationKind = 'knee_slide' | 'fist_pump' | 'airplane' | 'jump_spin' | 'sujud';

export type PlayerActionState =
  | 'run'
  | 'hold'
  | 'kick'
  | 'slide'
  | 'tackle'
  | 'skill'
  | 'aerial'
  | 'dive'
  | 'fall'
  | 'getup'
  | 'celebrate'
  | 'argue'
  | 'fetch';

export type MatchPhase =
  | 'intro'
  | 'kickoff'
  | 'playing'
  | 'goal'
  | 'replay'
  | 'foul_argue'
  | 'traffic_stop'
  | 'ball_fetch'
  | 'penalty_setup'
  | 'ended';

export type BufferedAction = 'none' | 'pass' | 'shoot' | 'lob' | 'skill' | 'tackle' | 'switch' | 'sprint';

export interface Vec2 {
  x: number;
  z: number;
}

export interface Vec3 {
  x: number;
  y: number;
  z: number;
}

export interface PlayerRatings {
  pac: number; // 1..99
  sho: number;
  pas: number;
  dri: number;
  def: number;
  phy: number;
  gk: number;
}

export interface PlayerAppearance {
  skinColor: string;
  hairColor: string;
  hairStyle: 'buzzed' | 'curly' | 'short' | 'afro' | 'cap' | 'messy';
  heightScale: number; // 0.86 (kid) .. 1.08 (tall adult)
  buildScale: number;  // 0.86 .. 1.12
  bottomStyle: 'shorts' | 'tracksuit' | 'jeans';
  shoeStyle: 'sneakers' | 'flipflops' | 'high_tops';
  shoeColor: string;
  number: number;
  name: string;
}

export interface KitColors {
  shirt: string;
  accent: string;
  shorts: string;
  socks: string;
  stripe: 'solid' | 'hoops' | 'stripes' | 'sash' | 'chevron';
}

export interface PlayerData {
  id: string;
  appearance: PlayerAppearance;
  ratings: PlayerRatings;
  personality: PlayerPersonality;
  role: PlayerRole;
  isCaptain?: boolean;
}

export interface TeamData {
  id: string;
  name: string;
  abbr: string;
  wilayaCode: string;
  crestColor: string;
  kit: KitColors;
  awayKit: KitColors;
  gkKit: KitColors;
  players: PlayerData[];
}

export interface HouseRules {
  oneTouchOnly: boolean;
  rushKeeper: boolean;
  noKeeper: boolean;
  nextGoalWins: boolean;
  winnerStays: boolean;
  disputedFouls: boolean;
  trafficEvents: boolean;
  chalkLines: boolean;
  whistleAudio: boolean;
}

export interface MatchConfig {
  mode: GameMode;
  mapId: MapId;
  teamSize: 2 | 3 | 4 | 5;
  goalLimit: 0 | 3 | 5 | 7; // 0 = no limit (timed)
  durationSecs: 0 | 45 | 180 | 300; // 0 = untimed (first to goals)
  difficulty: DifficultyLevel;
  ballVariant: BallVariant;
  goalStyle: GoalMarkerStyle;
  rules: HouseRules;
  homeTeamId?: string;
  awayTeamId?: string;
  seed?: number;
  skillChallengeId?: SkillChallengeId;
}

export interface ControlSettings {
  handedness: 'right' | 'left';
  buttonScale: number; // 0.75..1.35
  buttonOpacity: number; // 0.3..0.95
  offsetX: number; // px nudge
  offsetY: number;
  haptics: boolean;
}

export interface AudioSettings {
  masterVolume: number;
  sfxVolume: number;
  musicVolume: number;
  ambienceVolume: number;
  voicesEnabled: boolean;
  subtitles: boolean;
  azanAmbience: boolean;
}

export interface AccessibilitySettings {
  colorBlindMarkers: boolean;
  largeText: boolean;
  reducedMotion: boolean;
}

export interface UserSettings {
  quality: QualityTier | 'auto';
  language: Language;
  camera: CameraPreset;
  goalStyle: GoalMarkerStyle;
  ballVariant: BallVariant;
  chalkLines: boolean;
  showDebug: boolean;
  controls: ControlSettings;
  audio: AudioSettings;
  accessibility: AccessibilitySettings;
}

export interface RectCollider {
  id: string;
  minX: number;
  maxX: number;
  minZ: number;
  maxZ: number;
  height: number;
  restitution: number;
  kind: 'wall' | 'car' | 'bin' | 'curb' | 'crate' | 'prop' | 'moving_car';
}

export interface SurfaceZone {
  minX: number;
  maxX: number;
  minZ: number;
  maxZ: number;
  type: SurfaceType;
}

export interface VehicleModelSpec {
  id: string;
  name: string;
  kind: 'stepway' | 'hatchback' | 'van' | 'fiat500' | 'r4' | 'peugeot403' | 'sedan' | 'pickup' | 'moped';
  color: string;
  length: number;
  width: number;
  height: number;
  wilayaCode: string;
  plateRearYellow?: boolean;
}

export interface ParkedCarPlacement {
  x: number;
  z: number;
  yaw: number;
  spec: VehicleModelSpec;
  playableObstacle: boolean;
}

export interface MapDefinition {
  id: MapId;
  nameKey: string;
  wilayaCode: string;
  wilayaName: string;
  timeOfDay: TimeOfDay;
  pitchHalfX: number;
  pitchHalfZ: number;
  streetHalfX: number;
  streetHalfZ: number;
  goalHalfW: number;
  goalHeight: number;
  goalDepth: number;
  baseSurface: SurfaceType;
  surfaceZones: SurfaceZone[];
  parkedCars: ParkedCarPlacement[];
  lampsEnabled: boolean;
  fogColor: string;
  fogDensity: number;
  unlockCostCoins: number;
  palette: {
    skyTop: string;
    skyMid: string;
    skyHorizon: string;
    sunColor: string;
    sunElevation: number;
    sunAzimuth: number;
    groundBase: string;
    curbA: string;
    curbB: string;
    buildingPrimary: string;
    buildingSecondary: string;
    accentColor: string;
    ambientColor: string;
    ambientIntensity: number;
    keyColor: string;
    keyIntensity: number;
  };
}

export interface PlayerSimState {
  index: number;
  team: TeamSide;
  slot: number;
  data: PlayerData;
  isHuman: boolean;
  x: number;
  z: number;
  y: number;
  prevX: number;
  prevZ: number;
  prevY: number;
  vx: number;
  vz: number;
  vy: number;
  facingX: number;
  facingZ: number;
  lean: number; // turning bank angle
  stamina: number; // 0..1
  sweat: number;   // 0..1
  dirt: number;    // 0..1
  state: PlayerActionState;
  stateTimer: number;
  animTime: number;
  animPhase: number;
  touchCooldown: number;
  stealGuard: number;
  kickWindup: number;
  chargeRatio: number; // 0..1
  skillMove: SkillMoveType;
  celebration: CelebrationKind;
  diveSide: -1 | 0 | 1;
  diveHigh: boolean;
  shoutTimer: number;
  lookBall: boolean;
  blinkTimer: number;
  pendingShot: { vx: number; vy: number; vz: number; sx: number; sy: number; sz: number; kind: ShotKind; power: number } | null;
  bufferedAction: BufferedAction;
  bufferedTimer: number;
  bufferedDirX: number;
  bufferedDirZ: number;
  aiThinkTimer: number;
  aiTargetX: number;
  aiTargetZ: number;
  aiRole: 'presser' | 'cover' | 'support' | 'striker' | 'gk';
  lastTouchWasPass: boolean;
  goals: number;
  assists: number;
  shots: number;
  tackles: number;
  saves: number;
  nutmegs: number;
  wallPasses: number;
}

export interface BallSimState {
  x: number;
  y: number;
  z: number;
  prevX: number;
  prevY: number;
  prevZ: number;
  vx: number;
  vy: number;
  vz: number;
  spinX: number; // rad/s
  spinY: number;
  spinZ: number;
  rollAngleX: number;
  rollAngleZ: number;
  owner: number; // player index or -1
  lastTouch: number;
  lastTouchTeam: TeamSide | -1;
  prevTouch: number;
  prevTouchTeam: TeamSide | -1;
  lastTouchWall: boolean;
  lastTouchFirstTime: boolean;
  inGoal: -1 | 0 | 1;
  inBoxSide: -1 | 0 | 1;
  scuff: number;
  surface: SurfaceType;
  shotId: number;
  lastShotPower: number;
}

export interface TrafficEventState {
  active: boolean;
  x: number;
  z: number;
  vx: number;
  dir: 1 | -1;
  spec: VehicleModelSpec;
  wheelAngle: number;
  honked: boolean;
  stoppedPlay: boolean;
  pauseTimer: number;
}

export interface GoalLogEntry {
  team: TeamSide;
  scorerIndex: number;
  scorerName: string;
  scorerNumber: number;
  assistName: string | null;
  timeSecs: number;
  ownGoal: boolean;
  kind: ShotKind | 'tapin';
  viaWall: boolean;
  speedKmh: number;
}

export interface ReplayFrame {
  ball: { x: number; y: number; z: number; rx: number; rz: number };
  players: Array<{ x: number; y: number; z: number; fx: number; fz: number; state: PlayerActionState; lean: number; phase: number; diveSide: -1 | 0 | 1; diveHigh: boolean }>;
  traffic: { active: boolean; x: number; z: number; dir: 1 | -1 };
}

export interface MatchStats {
  shots: [number, number];
  onTarget: [number, number];
  passes: [number, number];
  tackles: [number, number];
  saves: [number, number];
  possessionTicks: [number, number];
  wallPasses: [number, number];
  nutmegs: [number, number];
}

export interface InputState {
  moveX: number; // -1..1 screen/stick axis
  moveZ: number; // -1..1 screen/stick axis (+z down on screen)
  sprint: boolean;
  shootHeld: boolean;
  shootPressed: boolean;
  shootReleased: boolean;
  passPressed: boolean;
  lobPressed: boolean;
  skillPressed: boolean;
  skillSwipeX: number;
  skillSwipeZ: number;
  tacklePressed: boolean;
  switchPressed: boolean;
  pausePressed: boolean;
  cameraPressed: boolean;
}

export interface HudBanner {
  id: number;
  title: string;
  subtitle?: string;
  variant: 'goal' | 'traffic' | 'foul' | 'rule' | 'callout' | 'save' | 'skill' | 'fetch';
  color?: string;
  duration: number;
}

export interface HudSnapshot {
  phase: MatchPhase;
  mode: GameMode;
  score: [number, number];
  clockSecs: number;
  elapsedSecs: number;
  goalLimit: number;
  homeName: string;
  homeAbbr: string;
  homeColor: string;
  awayName: string;
  awayAbbr: string;
  awayColor: string;
  chargeRatio: number;
  isCharging: boolean;
  stamina: number;
  humanHasBall: boolean;
  contextAction: 'none' | 'volley' | 'header' | 'chip' | 'cross' | 'tackle' | 'switch';
  activeRuleBadge: string;
  banner: HudBanner | null;
  lastGoal: GoalLogEntry | null;
  replayProgress: number;
  subtitle: string;
  winStreak: number;
  penaltyScore?: [boolean[], boolean[]];
  penaltyRound?: number;
  skillScore?: number;
  skillTarget?: number;
  skillLabel?: string;
  muted: boolean;
  paused: boolean;
}

export type SkillChallengeId = 'nutmeg' | 'wall_pass' | 'target_shot' | 'juggling';

export interface DailyChallenge {
  id: string;
  dateKey: string;
  descKey: string;
  target: number;
  progress: number;
  rewardCoins: number;
  claimed: boolean;
  metric: 'goals' | 'wins' | 'wall_passes' | 'nutmegs' | 'matches' | 'clean_sheets';
}

export interface ShopItem {
  id: string;
  category: 'kit' | 'ball' | 'goal' | 'shoe' | 'celebration' | 'map';
  nameKey: string;
  cost: number;
  previewColor: string;
  value: string;
}

export interface TournamentMatch {
  round: number; // 0 = QF/R1, 1 = SF, 2 = Final
  slot: number;
  homeId: string;
  awayId: string;
  played: boolean;
  score?: [number, number];
  winnerId?: string;
}

export interface TournamentState {
  active: boolean;
  wilayaOrder: MapId[];
  currentRound: number;
  teamSize: 2 | 3 | 4 | 5;
  matches: TournamentMatch[];
  champion: boolean;
  playerTeamId: string;
}

export interface CareerState {
  playerName: string;
  reputation: number; // XP
  tierIndex: number;
  wins: number;
  draws: number;
  losses: number;
  goalsScored: number;
  nutmegs: number;
  wallPasses: number;
  upgradesAvailable: number;
  attributes: PlayerRatings;
  rivalIndex: number;
  storyStage: number;
  unlockedMaps: MapId[];
}

export interface CustomPlayerProfile {
  name: string;
  number: number;
  skinColor: string;
  hairColor: string;
  hairStyle: PlayerAppearance['hairStyle'];
  shoeStyle: PlayerAppearance['shoeStyle'];
  shoeColor: string;
  shirtColor: string;
  accentColor: string;
}

export interface SaveProfile {
  version: number;
  coins: number;
  xp: number;
  winStreak: number;
  bestStreak: number;
  totalMatches: number;
  totalGoals: number;
  unlockedItems: string[];
  unlockedMaps: MapId[];
  equippedBall: BallVariant;
  equippedGoal: GoalMarkerStyle;
  equippedCelebration: CelebrationKind;
  equippedKitId: string;
  customPlayer: CustomPlayerProfile;
  settings: UserSettings;
  lastDailyClaimDate: string;
  dailyStreakDay: number; // 1..7
  dailyChallenges: DailyChallenge[];
  career: CareerState;
  tournament: TournamentState;
  bestSkills: Record<SkillChallengeId, number>;
  tutorialDone: boolean;
}

export interface PerfMetrics {
  fps: number;
  frameMs: number;
  simMs: number;
  drawCalls: number;
  triangles: number;
  geometries: number;
  textures: number;
  tier: QualityTier;
  dpr: number;
  ballSpeedKmh: number;
  poolActive: number;
}
