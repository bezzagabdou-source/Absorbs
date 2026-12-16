import * as THREE from 'three';
import type { CameraPreset, MapDefinition } from '../core/types.ts';
import { clamp, damp } from '../core/math.ts';

/**
 * Adaptive street football camera rig ported from iampopovich/OpenPitchbox
 * (src/game/camera_rig.gd, MIT) with narrow-street building collision clamping,
 * sprint FOV punch, goal slow-mo zoom, live menu orbit, and 2-angle replays.
 */
export class CameraRig {
  readonly camera: THREE.PerspectiveCamera;
  preset: CameraPreset = 'broadcast';
  private focus = new THREE.Vector3(0, 0.5, 0);
  private eye = new THREE.Vector3(-4, 8.2, 13.5);
  private shake = 0;
  private menuOrbitAngle = 0;

  constructor(camera: THREE.PerspectiveCamera) {
    this.camera = camera;
    this.camera.fov = 44;
    this.camera.near = 0.25;
    this.camera.far = 220;
    this.camera.updateProjectionMatrix();
  }

  addShake(amount: number): void {
    this.shake = Math.min(1.0, this.shake + amount);
  }

  cyclePreset(): CameraPreset {
    const order: CameraPreset[] = ['broadcast', 'low', 'end', 'top'];
    const next = order[(order.indexOf(this.preset) + 1) % order.length];
    this.preset = next;
    return next;
  }

  updateMenuOrbit(time: number, map: MapDefinition): void {
    this.menuOrbitAngle = time * 0.14;
    // Iconic hero composition framing the HLM block on left (-Z), street receding to sunset (+X),
    // parked Sandero Stepway, Renault Master van, orange lamps & yellow/white curb!
    const eyeX = -15.5 + Math.sin(this.menuOrbitAngle) * 2.2;
    const eyeY = 3.2 + Math.cos(this.menuOrbitAngle * 0.8) * 0.45;
    const eyeZ = 2.6 + Math.sin(this.menuOrbitAngle * 0.6) * 1.4;
    this.camera.position.set(eyeX, eyeY, clamp(eyeZ, -map.streetHalfZ + 1.8, map.streetHalfZ - 1.2));
    this.camera.fov = 48;
    this.camera.updateProjectionMatrix();
    this.camera.lookAt(8.0, 2.3, -1.2);
  }

  updateGameplay(
    ballX: number,
    ballY: number,
    ballZ: number,
    playerX: number,
    playerZ: number,
    isGoalPunch: boolean,
    isReplay: boolean,
    replayProgress: number,
    isSprinting: boolean,
    reducedMotion: boolean,
    map: MapDefinition,
    dt: number
  ): void {
    const targetX = ballX * 0.72 + playerX * 0.28;
    const targetZ = ballZ * 0.68 + playerZ * 0.32;
    const targetY = clamp(ballY * 0.35 + 0.55, 0.5, 2.2);

    this.focus.x = damp(this.focus.x, clamp(targetX, -map.pitchHalfX + 3.0, map.pitchHalfX - 3.0), 5.5, dt);
    this.focus.y = damp(this.focus.y, targetY, 5.0, dt);
    this.focus.z = damp(this.focus.z, clamp(targetZ, -map.pitchHalfZ + 1.8, map.pitchHalfZ - 1.8), 5.5, dt);

    let desiredX = this.focus.x;
    let desiredY = 8.4;
    let desiredZ = this.focus.z + 10.6;
    let desiredFov = isSprinting ? 49 : 45;

    if (isReplay) {
      // Two dramatic replay angles switching halfway
      if (replayProgress < 0.5) {
        desiredX = this.focus.x - 4.8;
        desiredY = 2.1;
        desiredZ = 5.4;
        desiredFov = 42;
      } else {
        desiredX = this.focus.x + 5.2;
        desiredY = 4.0;
        desiredZ = -4.2;
        desiredFov = 40;
      }
    } else if (isGoalPunch) {
      desiredX = this.focus.x - Math.sign(this.focus.x || 1) * 4.5;
      desiredY = 2.6;
      desiredZ = clamp(this.focus.z + 4.8, 2.8, map.streetHalfZ - 0.8);
      desiredFov = 38;
    } else if (this.preset === 'low') {
      desiredX = this.focus.x - 3.5;
      desiredY = 3.2;
      desiredZ = map.streetHalfZ - 0.65;
      desiredFov = isSprinting ? 52 : 48;
    } else if (this.preset === 'end') {
      desiredX = clamp(this.focus.x - 9.5, -map.streetHalfX + 0.8, map.streetHalfX - 0.8);
      desiredY = 4.6;
      desiredZ = this.focus.z * 0.55;
      desiredFov = 50;
    } else if (this.preset === 'top') {
      desiredX = this.focus.x * 0.85;
      desiredY = 18.5;
      desiredZ = this.focus.z * 0.25 + 4.8;
      desiredFov = 46;
    } else {
      // Default Broadcast street cam — stays clear of the opposite arcade roof/wall!
      desiredX = this.focus.x * 0.92;
      desiredY = 8.6;
      desiredZ = Math.min(map.streetHalfZ + 4.2, this.focus.z * 0.35 + 11.4);
    }

    // Wall safety clamp so camera never clips inside HLM block (-Z) or behind far ends
    desiredX = clamp(desiredX, -map.streetHalfX - 1.5, map.streetHalfX + 1.5);
    desiredZ = clamp(desiredZ, -map.streetHalfZ + 0.9, map.streetHalfZ + 4.6);

    const smooth = isReplay ? 7.5 : 5.0;
    this.eye.x = damp(this.eye.x, desiredX, smooth, dt);
    this.eye.y = damp(this.eye.y, desiredY, smooth, dt);
    this.eye.z = damp(this.eye.z, desiredZ, smooth, dt);

    let sx = 0;
    let sy = 0;
    if (this.shake > 0.005 && !reducedMotion) {
      const t = performance.now() * 0.035;
      sx = Math.sin(t * 2.1) * this.shake * 0.26;
      sy = Math.cos(t * 1.9) * this.shake * 0.18;
      this.shake = Math.max(0, this.shake - dt * 2.6);
    } else {
      this.shake = 0;
    }

    this.camera.position.set(this.eye.x + sx, this.eye.y + sy, this.eye.z);
    if (Math.abs(this.camera.fov - desiredFov) > 0.1) {
      this.camera.fov = damp(this.camera.fov, desiredFov, 4.5, dt);
      this.camera.updateProjectionMatrix();
    }
    this.camera.lookAt(this.focus.x, this.focus.y, this.focus.z);
  }
}
