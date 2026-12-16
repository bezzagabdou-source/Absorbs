import type { QualityTier } from './types.ts';

/**
 * Single source of truth for simulation physics and street proportions.
 * Adapted from iampopovich/OpenPitchbox (src/core/consts.gd, MIT) and
 * modelence/open-soccer (src/client/game/constants.ts, MIT).
 */

export const TICK_HZ = 60;
export const TICK_DT = 1 / TICK_HZ;
export const MAX_FRAME_DT = 0.1;
export const AI_DECISION_HZ = 10;
export const AI_DECISION_DT = 1 / AI_DECISION_HZ;

// Ball physics
export const BALL_R = 0.135; // Slightly readable street size-5 ball on small phone screens
export const GRAVITY = 15.2;
export const BALL_AIR_DRAG = 0.18;
export const BALL_MAGNUS_K = 0.24;
export const BALL_SPIN_DECAY = 0.65;
export const BALL_MAX_SPEED = 36.0;
export const BALL_CCD_MAX_STEP = 0.08; // Sub-stepping ceiling to prevent tunneling

// Surface physics properties: roll decel (m/s^2), bounce restitution, tangential grip, jitter
export const SURFACE_PARAMS = {
  asphalt: { rollDecel: 3.1, restitution: 0.62, grip: 0.94, jitter: 0.0 },
  concrete: { rollDecel: 2.8, restitution: 0.66, grip: 0.95, jitter: 0.0 },
  cobble: { rollDecel: 3.8, restitution: 0.56, grip: 0.91, jitter: 0.08 },
  dirt: { rollDecel: 4.5, restitution: 0.44, grip: 0.88, jitter: 0.04 },
  grass: { rollDecel: 3.9, restitution: 0.50, grip: 0.90, jitter: 0.01 },
  puddle: { rollDecel: 8.8, restitution: 0.28, grip: 0.78, jitter: 0.0 },
} as const;

// Ball variant multipliers
export const BALL_VARIANTS = {
  leather: { dragMul: 1.0, magnusMul: 1.0, restMul: 1.0, rollMul: 1.0, powerMul: 1.0, color: '#f3eee4', patch: '#1d2228' },
  plastic: { dragMul: 1.48, magnusMul: 1.85, restMul: 1.24, rollMul: 1.25, powerMul: 0.94, color: '#f9d423', patch: '#e2462f' },
  heavy: { dragMul: 0.82, magnusMul: 0.72, restMul: 0.85, rollMul: 0.82, powerMul: 1.06, color: '#e6e8ec', patch: '#0e7a43' },
  retro: { dragMul: 1.04, magnusMul: 0.95, restMul: 0.92, rollMul: 1.06, powerMul: 1.0, color: '#9c5b2f', patch: '#4d270e' },
  gold: { dragMul: 0.9, magnusMul: 1.15, restMul: 1.04, rollMul: 0.92, powerMul: 1.05, color: '#f0b842', patch: '#103e27' },
} as const;

// Player kinematics & duels
export const PLAYER_R = 0.40;
export const BASE_SPEED = 4.9;
export const SPEED_PER_RATING = 0.036; // PAC 50 -> 6.7, PAC 75 -> 7.6, PAC 95 -> 8.32 m/s
export const SPRINT_MUL = 1.24;
export const CARRY_SPEED_MUL = 0.84;
export const BASE_ACCEL = 29.0;
export const BASE_DECEL = 24.0;
export const SHARP_TURN_DOT = -0.35; // cos(~110°) sharp pivot lean/decel
export const CONTROL_DIST = 0.76;
export const CONTROL_MAX_Y = 0.96;
export const DRIBBLE_OFFSET = 0.56;
export const TOUCH_COOLDOWN = 0.24;
export const STEAL_DIST = 0.92;
export const STEAL_BASE_RATE = 2.6;
export const SLIDE_SPEED = 10.6;
export const SLIDE_DURATION = 0.48;
export const SLIDE_RECOVER = 0.36;
export const STAND_TACKLE_DURATION = 0.28;
export const STAND_TACKLE_SPEED = 7.4;
export const SKILL_DURATION = 0.34;
export const FALL_DURATION = 0.92;
export const GETUP_DURATION = 0.42;
export const AERIAL_REACH = 1.55;
export const AERIAL_MIN_Y = 0.42;
export const AERIAL_MAX_Y = 2.35;

// Input ergonomics
export const JOYSTICK_DEADZONE = 0.14;
export const INPUT_BUFFER_TIME = 0.40;
export const CHARGE_FULL_TIME = 0.58;
export const SWITCH_COOLDOWN = 0.22;

// Goal / stone marker dimensions default
export const STONE_POST_R = 0.22;
export const STONE_POST_H = 0.32;
export const WALL_RESTITUTION = 0.74;
export const CAR_RESTITUTION = 0.70;

// Timing
export const INTRO_DURATION = 1.5;
export const KICKOFF_DURATION = 1.1;
export const GOAL_CELEBRATE_DURATION = 2.6;
export const REPLAY_DURATION = 3.2;
export const FOUL_ARGUE_DURATION = 2.0;
export const BALL_FETCH_DURATION = 1.6;
export const REPLAY_BUFFER_FRAMES = 300; // 5s at 60 Hz

// Traffic
export const TRAFFIC_MIN_INTERVAL = 40;
export const TRAFFIC_MAX_INTERVAL = 75;
export const TRAFFIC_SPEED = 8.4;

// Quality tier configs
export interface TierPreset {
  maxDpr: number;
  minDpr: number;
  shadows: boolean;
  shadowSize: number;
  textureSize: 512 | 1024;
  maxPointLights: number;
  particleCount: number;
  highPolyPlayer: boolean;
  puddleSheen: boolean;
  sunBloom: boolean;
  fogEnabled: boolean;
  starsCount: number;
  cloudsCount: number;
  insects: boolean;
  anisotropy: number;
}

export const TIER_PRESETS: Record<QualityTier, TierPreset> = {
  low: {
    maxDpr: 1.0,
    minDpr: 0.75,
    shadows: false,
    shadowSize: 0,
    textureSize: 512,
    maxPointLights: 0,
    particleCount: 44,
    highPolyPlayer: false,
    puddleSheen: false,
    sunBloom: false,
    fogEnabled: true,
    starsCount: 45,
    cloudsCount: 4,
    insects: false,
    anisotropy: 1,
  },
  medium: {
    maxDpr: 1.5,
    minDpr: 1.0,
    shadows: true,
    shadowSize: 1024,
    textureSize: 512,
    maxPointLights: 1,
    particleCount: 110,
    highPolyPlayer: true,
    puddleSheen: true,
    sunBloom: true,
    fogEnabled: true,
    starsCount: 95,
    cloudsCount: 7,
    insects: false,
    anisotropy: 2,
  },
  high: {
    maxDpr: 2.0,
    minDpr: 1.25,
    shadows: true,
    shadowSize: 2048,
    textureSize: 1024,
    maxPointLights: 2,
    particleCount: 210,
    highPolyPlayer: true,
    puddleSheen: true,
    sunBloom: true,
    fogEnabled: true,
    starsCount: 180,
    cloudsCount: 10,
    insects: true,
    anisotropy: 4,
  },
};

export const REPUTATION_TIERS = [
  { nameKey: 'tier_1', minXp: 0 },
  { nameKey: 'tier_2', minXp: 250 },
  { nameKey: 'tier_3', minXp: 700 },
  { nameKey: 'tier_4', minXp: 1500 },
  { nameKey: 'tier_5', minXp: 3000 },
] as const;

export const DAILY_REWARDS = [60, 85, 110, 140, 180, 230, 350] as const;

export const COLOR_ALGERIA_GREEN = '#0e7a43';
export const COLOR_ALGERIA_RED = '#c8372d';
export const COLOR_ALGERIA_GOLD = '#f5b85b';
export const COLOR_SODIUM_AMBER = '#ff9432';
export const COLOR_CHALK_WHITE = '#f4efe6';
