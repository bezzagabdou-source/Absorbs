import * as THREE from 'three';
import { STANCE, GRAVITY, WATER_LEVEL, SURFACE } from '../core/Constants.js';
import { clamp, damp, lerp } from '../core/MathUtils.js';
import { terrainMath } from '../world/TerrainMath.js';

/**
 * AAA FPS/TPS Player Controller:
 * walk, sprint (with stamina), crouch, prone, jump, tactical slide, obstacle mantle/vault,
 * ladder climbing, swimming/buoyancy, Q/X camera lean, slope/stair stepping, fall damage,
 * surface-aware footsteps, camera recoil kick, hit flinch, and 1st/3rd-person toggle.
 */
export class PlayerController {
  constructor(camera, playerActor, physics, buildings, water, audio, vfx) {
    this.camera = camera;
    this.actor = playerActor;
    this.physics = physics;
    this.buildings = buildings;
    this.water = water;
    this.audio = audio;
    this.vfx = vfx;

    this.stamina = 100;
    this.slideTimer = 0;
    this.slideCooldown = 0;
    this.eyeY = STANCE.STAND.eyeHeight;
    this.lean = 0;
    this.stepDist = 0;
    this.airPeakY = playerActor.y;
    this.wasGrounded = true;
    this.isThirdPerson = false;
    this.camShake = 0;
    this.hitFlinch = 0;
    this.climbing = false;
    this.swimming = false;
    this.speed = 0;
  }

  triggerShake(amount = 0.25) {
    this.camShake = Math.min(1.0, this.camShake + amount);
  }

  triggerHitFlinch() {
    this.hitFlinch = Math.min(1.0, this.hitFlinch + 0.65);
  }

  update(dt, input, recoilPitchDelta = 0, recoilYawDelta = 0, activeMatch = true) {
    const a = this.actor;
    if (!activeMatch || !a.alive) return { lookDX: 0, lookDY: 0 };

    const { dx: lookDX, dy: lookDY } = input.consumeLookDelta();
    a.yaw -= lookDX + recoilYawDelta;
    a.pitch = clamp(a.pitch - lookDY + recoilPitchDelta, -1.42, 1.42);

    // Perspective toggle (P)
    if (input.wasPressed('perspective')) {
      this.isThirdPerson = !this.isThirdPerson;
    }

    // Movement basis vectors
    const sinY = Math.sin(a.yaw);
    const cosY = Math.cos(a.yaw);
    const fwdX = -sinY, fwdZ = -cosY;
    const rightX = cosY, rightZ = -sinY;

    const axis = input.getMoveAxis();
    const moveWorldX = fwdX * axis.z + rightX * axis.x;
    const moveWorldZ = fwdZ * axis.z + rightZ * axis.x;
    const moving = Math.hypot(axis.x, axis.z) > 0.08;

    // Stance transitions (crouch C, prone Ctrl, sprint Shift -> slide when pressing C while sprinting!)
    this.slideCooldown = Math.max(0, this.slideCooldown - dt);
    if (input.wasPressed('crouch')) {
      if (a.stance === 'stand' && this.speed > 6.8 && this.slideCooldown <= 0 && a.grounded) {
        a.stance = 'slide';
        this.slideTimer = 0.62;
        this.slideCooldown = 1.0;
        a.vx = fwdX * STANCE.SLIDE.speed;
        a.vz = fwdZ * STANCE.SLIDE.speed;
      } else {
        a.stance = a.stance === 'crouch' ? 'stand' : 'crouch';
      }
    }
    if (input.wasPressed('prone')) {
      a.stance = a.stance === 'prone' ? 'stand' : 'prone';
    }
    if (a.stance === 'slide') {
      this.slideTimer -= dt;
      a.vx *= Math.pow(0.28, dt);
      a.vz *= Math.pow(0.28, dt);
      if (this.slideTimer <= 0) a.stance = 'crouch';
    }

    // Check ladder climbing
    const ladder = this.buildings.getLadderAt(a.x, a.y, a.z);
    this.climbing = !!(ladder && (input.isDown('forward') || input.isDown('backward') || input.isDown('jump')));

    // Check swimming state
    this.swimming = this.water.isInWater(a.x, a.y, a.z) && a.y < 180;

    // Determine target speed & stamina
    const sprinting = input.isDown('sprint') && moving && axis.z > 0.2 && this.stamina > 8 && a.stance === 'stand' && !this.climbing;
    if (sprinting) this.stamina = Math.max(0, this.stamina - 16 * dt);
    else this.stamina = Math.min(100, this.stamina + 20 * dt);

    const stanceSpec = STANCE[a.stance.toUpperCase()] || STANCE.STAND;
    a.stanceHeight = stanceSpec.height;
    const baseSpeed = this.swimming
      ? (sprinting ? STANCE.SWIM.sprintSpeed : STANCE.SWIM.speed)
      : (sprinting ? stanceSpec.sprintSpeed : stanceSpec.speed);
    const speedMult = a.stunTimer > 0 ? 0.55 : 1.0;

    if (this.climbing) {
      a.vy = axis.z * 4.4;
      a.vx = moveWorldX * 2.0;
      a.vz = moveWorldZ * 2.0;
      if (input.wasPressed('jump')) {
        a.vy = 7.2;
        this.climbing = false;
      }
    } else if (this.swimming) {
      a.vx = damp(a.vx, moveWorldX * baseSpeed, 6, dt);
      a.vz = damp(a.vz, moveWorldZ * baseSpeed, 6, dt);
      const targetSurfaceY = WATER_LEVEL - 0.85;
      a.vy = damp(a.vy, input.isDown('jump') ? 3.5 : (targetSurfaceY - a.y) * 4.0, 6, dt);
    } else if (a.stance !== 'slide') {
      const accel = a.grounded ? 14.0 : 4.2;
      a.vx = damp(a.vx, moveWorldX * baseSpeed * speedMult, accel, dt);
      a.vz = damp(a.vz, moveWorldZ * baseSpeed * speedMult, accel, dt);
      a.vy += GRAVITY * dt;
      if (input.wasPressed('jump') && a.grounded) {
        a.vy = 8.4;
        a.grounded = false;
        if (a.stance !== 'stand') a.stance = 'stand';
      }
    } else {
      a.vy += GRAVITY * dt;
    }

    // Move capsule through unified physics world
    const pos = { x: a.x, y: a.y, z: a.z };
    const vel = { x: a.vx, y: a.vy, z: a.vz };
    const res = this.physics.moveCapsule(pos, vel, stanceSpec.radius, stanceSpec.height, dt, {
      wasGrounded: a.grounded,
      allowWater: this.swimming,
    });

    // Vault / mantle over waist-to-chest obstacle when pressing jump while pushing forward
    if (res.mantleLedgeY !== null && input.isDown('jump') && moving && !this.climbing) {
      pos.y = Math.max(pos.y, res.mantleLedgeY + 0.08);
      vel.y = 2.0;
      res.grounded = true;
    }

    a.x = pos.x; a.y = pos.y; a.z = pos.z; a.vy = vel.y;

    // Fall damage calculation on hard landings
    if (!res.grounded) {
      if (this.wasGrounded) this.airPeakY = a.y;
      else if (a.y > this.airPeakY) this.airPeakY = a.y;
    } else if (!this.wasGrounded) {
      const drop = this.airPeakY - a.y;
      if (drop > 9.0 && !this.swimming && a.y < 190) {
        const dmg = Math.round((drop - 8.5) * 4.2);
        a.hp = Math.max(0, a.hp - dmg);
        this.triggerShake(0.45);
        this.triggerHitFlinch();
        if (this.audio) this.audio.playFootstep(terrainMath.getSurfaceAt(a.x, a.z), true);
      }
    }
    this.wasGrounded = res.grounded;
    a.grounded = res.grounded;
    this.speed = Math.hypot(a.vx, a.vz);

    // Surface-aware footsteps & dust puffs
    if (a.grounded && this.speed > 0.8 && a.stance !== 'slide') {
      this.stepDist += this.speed * dt;
      const stride = sprinting ? 2.6 : a.stance === 'crouch' ? 1.8 : 2.15;
      if (this.stepDist >= stride) {
        this.stepDist = 0;
        const surf = this.swimming ? SURFACE.WATER : terrainMath.getSurfaceAt(a.x, a.z);
        if (this.audio) this.audio.playFootstep(surf, sprinting);
        if (this.vfx && !this.swimming) this.vfx.spawnFootstepDust(a.x, a.y, a.z, surf);
      }
    }

    // Q/X lean
    const targetLean = (input.isDown('leanRight') ? 1 : 0) - (input.isDown('leanLeft') ? 1 : 0);
    this.lean = damp(this.lean, targetLean, 12, dt);

    // Smooth camera eye height + shake + lean offset
    this.eyeY = damp(this.eyeY, stanceSpec.eyeHeight, 12, dt);
    this.camShake = Math.max(0, this.camShake - dt * 2.8);
    this.hitFlinch = Math.max(0, this.hitFlinch - dt * 3.8);

    const shakeX = (Math.random() - 0.5) * this.camShake * 0.16;
    const shakeY = (Math.random() - 0.5) * this.camShake * 0.16;
    const leanOff = this.lean * 0.42;

    if (this.isThirdPerson) {
      const camBack = 3.6;
      const camX = a.x + sinY * camBack + rightX * 0.7;
      const camZ = a.z + cosY * camBack + rightZ * 0.7;
      const camY = a.y + this.eyeY + 0.65 - Math.sin(a.pitch) * 1.4;
      this.camera.position.set(camX + shakeX, camY + shakeY, camZ);
    } else {
      this.camera.position.set(
        a.x + rightX * leanOff + shakeX,
        a.y + this.eyeY + shakeY,
        a.z + rightZ * leanOff
      );
    }

    const q = new THREE.Euler(a.pitch + this.hitFlinch * 0.04, a.yaw, -this.lean * 0.11, 'YXZ');
    this.camera.quaternion.setFromEuler(q);

    this.physics.registerActor(a);
    return { lookDX, lookDY };
  }
}
