import * as THREE from 'three';
import { clamp, smoothstep } from './utils.js';

/** Selects and blends the real Idle/Run clips from continuous velocity. */
export class MotionMatcher {
  match(speed, actionType = null) {
    if (actionType === 'dive' || actionType === 'celebration') return { idle: 0.25, run: 0, timeScale: 0.7, clip: 'Idle' };
    const run = smoothstep(0.22, 1.65, speed);
    return {
      idle: 1 - run,
      run,
      timeScale: clamp(speed / 4.1, 0.62, 1.62),
      clip: run > 0.5 ? 'Run' : 'Idle',
    };
  }
}

/** Animation blending plus additive football/celebration poses on the imported rig. */
export class Locomotion {
  constructor(rig, clips) {
    this.rig = rig;
    this.matcher = new MotionMatcher();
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
  }

  update(dt, player, ball, allowIK = true) {
    this.rig.restoreAnimatedPose();
    const speed = Math.hypot(player.velocity.x, player.velocity.z);
    const actionType = player.action?.type;
    const match = this.matcher.match(speed, actionType);
    this.currentClip = match.clip;
    if (this.actions.Idle) {
      this.actions.Idle.setEffectiveWeight(match.idle);
      this.actions.Idle.setEffectiveTimeScale(0.85 + player.skill * 0.2);
    }
    if (this.actions.Run) {
      this.actions.Run.setEffectiveWeight(match.run);
      // Stride frequency follows ground speed to reduce visual foot skating.
      this.actions.Run.setEffectiveTimeScale(match.timeScale);
    }
    this.mixer.update(dt);
    this.rig.captureAnimatedPose();

    if (player.action) this._actionPose(player.action, player, dt);
    if (!['celebration', 'dive'].includes(actionType)) this.rig.lookAtBall(ball.position, player.position, player.facing, 0.8);

    const moving = speed > 0.22 || !!player.action;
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

  _actionPose(action, player, dt) {
    const phase = clamp(action.time / (action.duration || 1), 0, 1);
    const wave = Math.sin(phase * Math.PI);
    switch (action.type) {
      case 'shot':
      case 'chip':
      case 'cross':
      case 'clearance': {
        const swing = Math.sin(phase * Math.PI * 1.25);
        this.rig.additive('RightUpLeg', -1.18 * swing, 0, -0.12 * wave);
        this.rig.additive('RightLeg', 1.45 * Math.max(0, 0.55 - phase) * wave, 0, 0);
        this.rig.additive('RightFoot', -0.42 * wave, 0, 0);
        this.rig.additive('LeftUpLeg', 0.28 * wave, 0, 0.08 * wave);
        this.rig.additive('LeftArm', 0.65 * wave, 0, -0.42 * wave);
        this.rig.additive('RightArm', -0.48 * wave, 0, 0.5 * wave);
        this.rig.additive('Spine', 0.12 * wave, -0.18 * wave, 0);
        break;
      }
      case 'pass':
      case 'through': {
        this.rig.additive('RightUpLeg', -0.72 * wave, 0, -0.08 * wave);
        this.rig.additive('RightLeg', 0.65 * (1 - phase) * wave, 0, 0);
        this.rig.additive('LeftArm', 0.35 * wave, 0, -0.25 * wave);
        this.rig.additive('RightArm', -0.28 * wave, 0, 0.25 * wave);
        break;
      }
      case 'tackle': {
        this.rig.additive('RightUpLeg', -1.32 * wave, 0, 0);
        this.rig.additive('LeftUpLeg', -0.72 * wave, 0, 0);
        this.rig.additive('RightLeg', 0.85 * wave, 0, 0);
        this.rig.additive('LeftArm', 0.8 * wave, 0, -0.65 * wave);
        this.rig.additive('RightArm', 0.65 * wave, 0, 0.65 * wave);
        break;
      }
      case 'dive': {
        const direction = action.direction || 1;
        this.rig.additive('LeftArm', 0, 0, -1.42 * wave * direction);
        this.rig.additive('RightArm', 0, 0, -1.42 * wave * direction);
        this.rig.additive('LeftUpLeg', 0.38 * wave, 0, 0.2 * direction);
        this.rig.additive('RightUpLeg', -0.28 * wave, 0, 0.2 * direction);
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
