import * as THREE from 'three';
import { GOALKEEPER } from './config.js';
import { clamp, smoothstep } from './utils.js';

export const EXPERIMENTAL_JUMP_FADE_SECONDS = 0.12;

/** Selects and blends the real Idle/Run clips from continuous velocity. */
export class MotionMatcher {
  constructor({ walkSpeed = 0, runSpeed = 4.1 } = {}) {
    this.walkSpeed = walkSpeed;
    this.runSpeed = runSpeed;
  }

  match(speed, actionType = null, turn = 0) {
    const turnScale = 1 + Math.min(0.8, turn) * 0.12;
    if (actionType === 'dive' || actionType === 'celebration') {
      return { idle: 0.25, walk: 0, run: 0, timeScale: 0.7, walkTimeScale: 0.7, runTimeScale: 0.7, clip: 'Idle', turn: 0 };
    }
    if (this.walkSpeed > 0) {
      const idle = 1 - smoothstep(0.12, 0.42, speed);
      const run = smoothstep(1.35, 2.35, speed);
      const walk = Math.max(0, 1 - idle - run);
      const walkTimeScale = clamp(speed / this.walkSpeed, 0.62, 1.62) * turnScale;
      const runTimeScale = clamp(speed / this.runSpeed, 0.62, 1.62) * turnScale;
      return {
        idle, walk, run, timeScale: run > 0.5 ? runTimeScale : walkTimeScale,
        walkTimeScale, runTimeScale,
        clip: run > 0.5 ? 'Run' : (walk > 0.5 ? 'Walk' : 'Idle'),
        turn: clamp(turn, 0, 1),
      };
    }
    const run = smoothstep(0.22, 1.65, speed);
    const timeScale = clamp(speed / this.runSpeed, 0.62, 1.62) * turnScale;
    return {
      idle: 1 - run, walk: 0, run, timeScale, walkTimeScale: timeScale, runTimeScale: timeScale,
      clip: run > 0.5 ? 'Run' : 'Idle',
      turn: clamp(turn, 0, 1),
    };
  }
}

/** Animation blending plus additive football/celebration poses on the imported rig. */
export class Locomotion {
  constructor(rig, clips, options = {}) {
    this.rig = rig;
    this.matcher = new MotionMatcher(options);
    this.mixer = new THREE.AnimationMixer(rig.model);
    this.actions = {};
    for (const clip of clips) {
      const action = this.mixer.clipAction(clip);
      action.play();
      action.setEffectiveWeight(clip.name === 'Idle' ? 1 : 0);
      if (clip.name === 'Jump') {
        action.setLoop(THREE.LoopOnce, 1);
        action.clampWhenFinished = true;
      }
      this.actions[clip.name] = action;
    }
    this.footTargets = null;
    this.wasMoving = false;
    this.currentClip = 'Idle';
    this.jumpEnabled = Boolean(options.jumpEnabled && this.actions.Jump);
    this.jumpActive = false;
    this.jumpTime = 0;
    this.jumpWeight = 0;
    if (this.jumpEnabled) this.actions.Jump.paused = true;
  }

  /** Starts the opt-in visual overlay without changing the authoritative player. */
  triggerJump() {
    if (!this.jumpEnabled || this.jumpActive || this.jumpWeight > 0) return false;
    const action = this.actions.Jump;
    action.reset().play();
    action.setLoop(THREE.LoopOnce, 1);
    action.clampWhenFinished = true;
    action.paused = true;
    action.time = 0;
    action.setEffectiveWeight(0);
    this.jumpActive = true;
    this.jumpTime = 0;
    this.jumpWeight = 0;
    this.footTargets = null;
    return true;
  }

  _updateJump(dt) {
    const action = this.actions.Jump;
    if (!this.jumpEnabled || !action) return 0;
    const duration = action.getClip().duration;
    if (this.jumpActive) {
      this.jumpTime = Math.min(duration, this.jumpTime + dt);
      if (this.jumpTime >= duration) this.jumpActive = false;
    }
    const target = this.jumpActive ? 1 : 0;
    const difference = target - this.jumpWeight;
    const step = Math.max(0, dt) / EXPERIMENTAL_JUMP_FADE_SECONDS;
    this.jumpWeight = clamp(this.jumpWeight + Math.sign(difference) * Math.min(Math.abs(difference), step), 0, 1);
    // Manual time keeps LoopOnce from disabling the action before its weight
    // has faded in, and holds the final pose throughout the fade back.
    action.time = this.jumpTime;
    action.paused = true;
    action.setEffectiveWeight(this.jumpWeight);
    return this.jumpWeight;
  }

  update(dt, player, ball, allowIK = true) {
    this.rig.restoreAnimatedPose();
    const speed = Math.hypot(player.velocity.x, player.velocity.z);
    const actionType = player.action?.type;
    const match = this.matcher.match(speed, actionType, player.turnAmount || 0);
    const jumpWeight = this._updateJump(dt);
    const locomotionWeight = 1 - jumpWeight;
    this.currentClip = jumpWeight > 0 ? 'Jump' : match.clip;
    if (this.actions.Idle) {
      this.actions.Idle.setEffectiveWeight(match.idle * locomotionWeight);
      this.actions.Idle.setEffectiveTimeScale(0.85 + player.skill * 0.2);
    }
    if (this.actions.Walk) {
      this.actions.Walk.setEffectiveWeight((match.walk || 0) * locomotionWeight);
      this.actions.Walk.setEffectiveTimeScale(match.walkTimeScale ?? match.timeScale);
    }
    if (this.actions.Run) {
      this.actions.Run.setEffectiveWeight(match.run * locomotionWeight);
      // Calibrated stance speeds follow ground speed to reduce visual foot skating.
      this.actions.Run.setEffectiveTimeScale(match.runTimeScale ?? match.timeScale);
    }
    this.mixer.update(dt);
    this.rig.captureAnimatedPose();

    const jumpPose = jumpWeight > 0;
    if (!jumpPose) {
      if (player.action) this._actionPose(player.action, player, dt);
      else if (player.role === 'GK') this._readyPose(player);
      if (!player.action && player.contactPulse > 0) this._dribbleContactPose(player);
      if (match.turn > 0.02 && !player.action) {
        const direction = player.turnDirection || 1;
        this.rig.additive('Spine', 0, direction * match.turn * 0.16, direction * match.turn * 0.08);
        this.rig.additive('Hips', 0, direction * match.turn * 0.10, 0);
      }
      if (!['celebration', 'dive'].includes(actionType)) this.rig.lookAtBall(ball.position, player.position, player.facing, 0.8);
    }

    const moving = speed > 0.22 || !!player.action || jumpPose;
    if (allowIK && !moving && !this.wasMoving) {
      if (!this.footTargets) {
        this.footTargets = {
          Left: this.rig.footWorldPosition('Left'),
          Right: this.rig.footWorldPosition('Right'),
        };
      }
      const pole = new THREE.Vector3(Math.sin(player.facing), 0.25, Math.cos(player.facing)).multiplyScalar(3).add(player.position);
      this.rig.solveLegIK('Left', this.footTargets.Left, pole);
      this.rig.solveLegIK('Right', this.footTargets.Right, pole);
    } else if (moving) this.footTargets = null;
    this.wasMoving = moving;
  }

  diagnostics() {
    return {
      enabled: this.jumpEnabled,
      active: this.jumpActive,
      time: this.jumpTime,
      duration: this.actions.Jump?.getClip().duration || 0,
      weight: this.jumpWeight,
      fadeSeconds: EXPERIMENTAL_JUMP_FADE_SECONDS,
      currentClip: this.currentClip,
      weights: Object.fromEntries(Object.entries(this.actions).map(([name, action]) => [name, action.getEffectiveWeight()])),
    };
  }

  _dribbleContactPose(player) {
    const side = player.contactSide === 'Left' ? 'Left' : 'Right';
    const pulse = clamp(player.contactPulse || 0, 0, 1);
    const wave = Math.sin(pulse * Math.PI);
    this.rig.additive(`${side}UpLeg`, -0.42 * wave, 0, side === 'Left' ? 0.08 : -0.08);
    this.rig.additive(`${side}Leg`, 0.34 * wave, 0, 0);
    this.rig.additive(`${side}Foot`, -0.20 * wave, 0, 0);
    this.rig.additive('Spine', 0.04 * wave, 0, 0);
  }

  _readyPose(player) {
    const crouch = clamp(player.readyCrouch || 0, 0, GOALKEEPER.lowReadyCrouch);
    const bend = crouch * 1.65;
    this.rig.additive('LeftUpLeg', -bend * 0.55, 0, -0.08);
    this.rig.additive('RightUpLeg', -bend * 0.55, 0, 0.08);
    this.rig.additive('LeftLeg', bend, 0, 0);
    this.rig.additive('RightLeg', bend, 0, 0);
    this.rig.additive('LeftFoot', -bend * 0.42, 0, 0);
    this.rig.additive('RightFoot', -bend * 0.42, 0, 0);
    this.rig.additive('Spine', bend * 0.24, 0, 0);
    this.rig.additive('LeftArm', -0.32 - bend * 0.25, 0, -0.42);
    this.rig.additive('RightArm', -0.32 - bend * 0.25, 0, 0.42);
    this.rig.additive('LeftForeArm', -0.42, 0, 0);
    this.rig.additive('RightForeArm', -0.42, 0, 0);
  }

  _actionPose(action, player, dt) {
    const phase = clamp(action.time / (action.duration || 1), 0, 1);
    const wave = Math.sin(phase * Math.PI);
    switch (action.type) {
      case 'shot':
      case 'finesse':
      case 'power':
      case 'low':
      case 'chip':
      case 'cross':
      case 'clearance': {
        const preparation = smoothstep(0, action.plantAt, action.time)
          * (1 - smoothstep(action.plantAt, action.contactAt, action.time));
        const plant = smoothstep(action.plantAt * 0.65, action.plantAt, action.time)
          * (1 - smoothstep(action.contactAt, action.contactAt + 0.12, action.time));
        const contact = Math.max(0, 1 - Math.abs(action.time - action.contactAt) / 0.07);
        const follow = smoothstep(action.contactAt, action.duration, action.time);
        const followWave = Math.sin(follow * Math.PI);
        const scale = ['shot', 'power', 'finesse', 'low'].includes(action.type) ? 1 : 0.72;
        const striking = action.foot === 'Left' ? 'Left' : 'Right';
        const planted = striking === 'Left' ? 'Right' : 'Left';
        this.rig.additive(`${striking}UpLeg`, -(0.35 * preparation + 1.15 * contact + 0.55 * followWave) * scale, 0, striking === 'Left' ? 0.12 * wave : -0.12 * wave);
        this.rig.additive(`${striking}Leg`, (0.25 * preparation + 0.55 * contact + 0.85 * followWave) * scale, 0, 0);
        this.rig.additive(`${striking}Foot`, -0.42 * contact - 0.18 * followWave, 0, 0);
        this.rig.additive(`${planted}UpLeg`, 0.28 * plant, 0, planted === 'Left' ? 0.08 * plant : -0.08 * plant);
        this.rig.additive(`${planted}Leg`, 0.38 * plant, 0, 0);
        this.rig.additive('LeftArm', 0.65 * wave, 0, -0.42 * wave);
        this.rig.additive('RightArm', -0.48 * wave, 0, 0.5 * wave);
        this.rig.additive('Spine', (action.bodyLean || 0.12) * contact + 0.12 * followWave, -0.18 * wave, 0);
        break;
      }
      case 'pass':
      case 'through': {
        const striking = action.foot === 'Left' ? 'Left' : 'Right';
        this.rig.additive(`${striking}UpLeg`, -0.72 * wave, 0, striking === 'Left' ? 0.08 * wave : -0.08 * wave);
        this.rig.additive(`${striking}Leg`, 0.65 * (1 - phase) * wave, 0, 0);
        this.rig.additive('LeftArm', 0.35 * wave, 0, -0.25 * wave);
        this.rig.additive('RightArm', -0.28 * wave, 0, 0.25 * wave);
        break;
      }
      case 'tackle': {
        const striking = action.foot === 'Left' ? 'Left' : 'Right';
        const other = striking === 'Left' ? 'Right' : 'Left';
        this.rig.additive(`${striking}UpLeg`, -1.32 * wave, 0, 0);
        this.rig.additive(`${other}UpLeg`, -0.72 * wave, 0, 0);
        this.rig.additive(`${striking}Leg`, 0.85 * wave, 0, 0);
        this.rig.additive('LeftArm', 0.8 * wave, 0, -0.65 * wave);
        this.rig.additive('RightArm', 0.65 * wave, 0, 0.65 * wave);
        break;
      }
      case 'dive': {
        const direction = action.direction || 1;
        const height = action.high ? 1 : 0.62;
        const reflex = action.reflex ? 1.18 : 1;
        this.rig.additive('LeftArm', action.high ? -0.32 * wave : 0.18 * wave, 0, -1.42 * wave * direction * height * reflex);
        this.rig.additive('RightArm', action.high ? -0.32 * wave : 0.18 * wave, 0, -1.42 * wave * direction * height * reflex);
        this.rig.additive('LeftForeArm', -0.28 * wave * reflex, 0, 0);
        this.rig.additive('RightForeArm', -0.28 * wave * reflex, 0, 0);
        this.rig.additive('LeftUpLeg', 0.38 * wave, 0, 0.2 * direction);
        this.rig.additive('RightUpLeg', -0.28 * wave, 0, 0.2 * direction);
        this.rig.additive('Spine', 0, 0, (action.bodyRoll || 0) * 0.28);
        break;
      }
      case 'feint': {
        const lean = action.bodyLean || 0;
        this.rig.additive('Spine', 0.08 * wave, 0, lean);
        this.rig.additive('Hips', 0, lean * 0.8, -lean * 0.45);
        this.rig.additive('LeftArm', 0.42 * wave, 0, -0.55 * wave);
        this.rig.additive('RightArm', -0.42 * wave, 0, 0.55 * wave);
        this.rig.additive('LeftUpLeg', -0.28 * wave, 0, lean * 0.5);
        this.rig.additive('RightUpLeg', 0.28 * wave, 0, lean * 0.5);
        break;
      }
      case 'celebration':
        this._celebrationPose(action, phase, player);
        break;
      default:
        break;
    }
  }

  _celebrationPose(action, phase, player) {
    const id = action.celebration || 'spin';
    const wave = Math.sin(phase * Math.PI);
    const rhythm = Math.sin(action.time * 9);
    if (id === 'spin') {
      this.rig.additive('LeftArm', 0, 0, -1.18 * wave);
      this.rig.additive('RightArm', 0, 0, 1.18 * wave);
      this.rig.additive('LeftUpLeg', -0.42 * wave, 0, -0.18 * wave);
      this.rig.additive('RightUpLeg', 0.42 * wave, 0, 0.18 * wave);
      this.rig.additive('LeftLeg', 0.72 * wave, 0, 0);
      this.rig.additive('RightLeg', 0.72 * wave, 0, 0);
    } else if (id === 'slide') {
      this.rig.additive('LeftUpLeg', -1.12 * wave, 0, -0.2);
      this.rig.additive('RightUpLeg', 0.62 * wave, 0, 0.25);
      this.rig.additive('LeftLeg', 1.35 * wave, 0, 0);
      this.rig.additive('LeftArm', 0, 0, -1.25 * wave);
      this.rig.additive('RightArm', 0, 0, 1.25 * wave);
    } else if (id === 'plane') {
      this.rig.additive('LeftArm', 0, 0, -1.48);
      this.rig.additive('RightArm', 0, 0, 1.48);
      this.rig.additive('Spine', 0.18 * wave, rhythm * 0.08, rhythm * 0.08);
    } else if (id === 'silent') {
      this.rig.additive('RightArm', -1.18 * wave, 0, 0.18);
      this.rig.additive('RightForeArm', -1.72 * wave, 0, 0);
      this.rig.additive('Head', 0.12 * wave, 0, 0.08 * wave);
    } else if (id === 'sky') {
      this.rig.additive('RightArm', -0.35, 0, 2.5 * wave);
      this.rig.additive('RightForeArm', -0.18 * wave, 0, 0);
      this.rig.additive('Head', -0.38 * wave, 0, 0);
    } else if (id === 'dance') {
      this.rig.additive('LeftArm', rhythm * 0.45, 0, -0.85 - rhythm * 0.25);
      this.rig.additive('RightArm', -rhythm * 0.45, 0, 0.85 - rhythm * 0.25);
      this.rig.additive('Hips', 0, rhythm * 0.22, rhythm * 0.12);
      this.rig.additive('LeftUpLeg', rhythm * 0.28, 0, 0);
      this.rig.additive('RightUpLeg', -rhythm * 0.28, 0, 0);
    } else if (id === 'shirt') {
      this.rig.additive('LeftArm', -1.15 * wave, 0, -0.32 * wave);
      this.rig.additive('RightArm', -1.15 * wave, 0, 0.32 * wave);
      this.rig.additive('LeftForeArm', -1.55 * wave, 0, 0);
      this.rig.additive('RightForeArm', -1.55 * wave, 0, 0);
      this.rig.additive('Head', 0.28 * wave, 0, 0);
    } else if (id === 'corner') {
      this.rig.additive('RightArm', -0.35 * wave, 0, 2.25 * wave);
      this.rig.additive('LeftArm', 0.35 * wave, 0, -0.55 * wave);
      this.rig.additive('Spine', 0.08 * wave, 0.28 * wave, 0);
      this.rig.additive('RightUpLeg', -0.38 * wave, 0, 0);
    } else if (id === 'cradle') {
      this.rig.additive('LeftArm', -0.92 * wave, 0, -0.58 * wave);
      this.rig.additive('RightArm', -0.92 * wave, 0, 0.58 * wave);
      this.rig.additive('LeftForeArm', -1.12 * wave, 0, rhythm * 0.12);
      this.rig.additive('RightForeArm', -1.12 * wave, 0, -rhythm * 0.12);
      this.rig.additive('Hips', 0, rhythm * 0.08, rhythm * 0.05);
    } else if (id === 'message') {
      const reveal = smoothstep(0.32, 0.62, phase);
      this.rig.additive('LeftArm', -1.1 * (1 - reveal) * wave - 0.85 * reveal, 0, -0.3 * wave);
      this.rig.additive('RightArm', -1.1 * (1 - reveal) * wave - 0.85 * reveal, 0, 0.3 * wave);
      this.rig.additive('LeftForeArm', -1.45 * (1 - reveal) * wave, 0, 0);
      this.rig.additive('RightForeArm', -1.45 * (1 - reveal) * wave, 0, 0);
      this.rig.additive('Head', 0.18 * (1 - reveal) * wave, 0, 0);
    } else if (id === 'sujood') {
      this.rig.additive('Hips', 0.38 * wave, 0, 0);
      this.rig.additive('Spine', 0.52 * wave, 0, 0);
      this.rig.additive('Head', 0.22 * wave, 0, 0);
      this.rig.additive('LeftUpLeg', -1.05 * wave, 0, -0.12 * wave);
      this.rig.additive('RightUpLeg', -1.05 * wave, 0, 0.12 * wave);
      this.rig.additive('LeftLeg', 1.42 * wave, 0, 0);
      this.rig.additive('RightLeg', 1.42 * wave, 0, 0);
      this.rig.additive('LeftArm', -0.72 * wave, 0, -0.28 * wave);
      this.rig.additive('RightArm', -0.72 * wave, 0, 0.28 * wave);
    } else if (id === 'crowd') {
      this.rig.additive('LeftArm', -0.25 * wave, 0, -2.35 * wave);
      this.rig.additive('RightArm', -0.25 * wave, 0, 2.35 * wave);
      this.rig.additive('LeftUpLeg', -0.32 * wave, 0, 0);
      this.rig.additive('RightUpLeg', -0.32 * wave, 0, 0);
      this.rig.additive('LeftLeg', 0.55 * wave, 0, 0);
      this.rig.additive('RightLeg', 0.55 * wave, 0, 0);
    } else if (id === 'lens') {
      this.rig.additive('LeftArm', -1.12 * wave, 0, -0.38 * wave);
      this.rig.additive('RightArm', -1.12 * wave, 0, 0.38 * wave);
      this.rig.additive('LeftForeArm', -1.82 * wave, 0, 0.25 * wave);
      this.rig.additive('RightForeArm', -1.82 * wave, 0, -0.25 * wave);
      this.rig.additive('Head', -0.12 * wave, rhythm * 0.05, 0);
    } else if (id === 'windmill') {
      this.rig.additive('LeftArm', rhythm * 0.8, 0, -1.35 - rhythm * 0.65);
      this.rig.additive('RightArm', -rhythm * 0.8, 0, 1.35 - rhythm * 0.65);
      this.rig.additive('LeftForeArm', rhythm * 0.35, 0, 0);
      this.rig.additive('RightForeArm', -rhythm * 0.35, 0, 0);
      this.rig.additive('LeftUpLeg', rhythm * 0.72, 0, 0);
      this.rig.additive('RightUpLeg', -rhythm * 0.72, 0, 0);
      this.rig.additive('LeftLeg', Math.max(0, -rhythm) * 0.85, 0, 0);
      this.rig.additive('RightLeg', Math.max(0, rhythm) * 0.85, 0, 0);
    } else if (id === 'anger') {
      this.rig.additive('LeftArm', -0.4 * wave, 0, -1.12 * wave);
      this.rig.additive('RightArm', -0.4 * wave, 0, 1.12 * wave);
      this.rig.additive('Head', -0.28 * wave, rhythm * 0.08, 0);
      this.rig.additive('Spine', -0.12 * wave, 0, 0);
    }
  }
}
