/**
 * ALGER HOMTI — the hero controller.
 *
 * Third-person character with:
 *   • physics-driven movement (capsule vs world colliders, slopes, stairs)
 *   • procedural skeletal animation: idle sway, walk/run cycles, jump, land,
 *     strafing lean, smoking pose with the hand to the mouth, knife grip and
 *     a full melee swing — no animation files needed
 *   • cigarette system: light, hold, inhale (ember glow + smoke), exhale burst
 *   • weapon system: kroun d'ari knife and pistol stances
 *   • vehicle mount/dismount, camera hand-off and engine audio
 */

import * as THREE from 'three';
import { clamp, damp, lerp, smoothstep, angleDelta } from '../core/math.js';
import { heightAt, normalAt, insideRoad, SPAWN } from '../world/terrain.js';
import { buildHero } from './models.js';
import { CigaretteSmoke } from './smoke.js';
import { audio } from '../audio/audio.js';

const WALK = 2.4;
const RUN = 6.1;
const GRAVITY = 22;
const JUMP = 6.4;
const TURN_LAMBDA = 11;

export class Player {
  constructor(scene, world, opts = {}) {
    this.scene = scene;
    this.world = world;
    this.radius = 0.42;
    this.height = 1.8;

    const built = buildHero();
    this.model = built.root;
    this.parts = built.parts;
    this.props = built.props;
    this.model.position.set(SPAWN.x, heightAt(SPAWN.x, SPAWN.z) + 0.02, SPAWN.z);
    this.model.rotation.y = SPAWN.heading;
    scene.add(this.model);

    this.position = this.model.position;
    this.velocity = new THREE.Vector3();
    this.heading = SPAWN.heading;
    this.vy = 0;
    this.onGround = true;
    this.groundY = heightAt(SPAWN.x, SPAWN.z);

    this.state = 'idle';
    this.animTime = 0;
    this.walkPhase = 0;
    this.moveAmount = 0;
    this.runT = 0;
    this.turnLean = 0;
    this.jumpT = 0;
    this.landT = 0;

    this.speed = 0;
    this.stamina = 1;
    this.health = 1;
    this.money = 12500;

    this.cigarette = false;
    this.cigLighter = false;
    this.inhaling = 0;
    this.smokeAccum = 0;
    this.smoke = new CigaretteSmoke(scene, { count: opts.particleCount || 46 });

    this.weapon = null; // null | 'knife' | 'pistol'
    this.swingT = 0;

    this.vehicle = null;
    this.cameraYaw = SPAWN.heading + Math.PI;
    this.cameraPitch = 0.12;
    this.cameraDist = opts.camDist || 6.3;

    this.aimAngle = 0;
    this.footAccum = 0;
    this.lastGroundNormal = { x: 0, y: 1, z: 0 };
    this.onFootstep = null;
    this.onAction = null;
  }

  get forward() {
    return new THREE.Vector3(Math.sin(this.heading), 0, Math.cos(this.heading));
  }

  /* ------------------------------------------------------------- inventory */
  setWeapon(w) {
    this.weapon = this.weapon === w ? null : w;
    this.props.knife.visible = this.weapon === 'knife';
    this.props.pistol.visible = this.weapon === 'pistol';
    if (this.weapon) {
      audio.click();
      if (this.weapon === 'knife') audio.knifeShing();
      this.props.cig.visible = false;
      this.cigarette = false;
    }
    return this.weapon;
  }

  toggleCigarette() {
    if (this.cigarette) {
      this.cigarette = false;
      this.props.cig.visible = false;
      return false;
    }
    if (this.weapon) this.setWeapon(this.weapon); // clear weapon first
    this.cigarette = true;
    this.props.cig.visible = true;
    audio.lighter();
    this.inhaling = 1.4;
    return true;
  }

  hit(strength = 1) {
    this.health = clamp(this.health - 0.1 * strength, 0, 1);
    audio.impact(0.8 * strength);
  }

  /* -------------------------------------------------------------- physics */
  _resolveCollisions(pos) {
    const world = this.world;
    const r = this.radius;
    for (const c of world.colliders) {
      if (c.type === 'AABB') {
        if (pos.y > c.height) continue;
        const cx = clamp(pos.x, c.minX, c.maxX);
        const cz = clamp(pos.z, c.minZ, c.maxZ);
        const dx = pos.x - cx;
        const dz = pos.z - cz;
        const d2 = dx * dx + dz * dz;
        if (d2 < r * r) {
          let nx = dx;
          let nz = dz;
          let d = Math.sqrt(d2);
          if (d < 1e-4) {
            // deep inside: push out along the shallowest axis
            const toMinX = Math.abs(pos.x - c.minX);
            const toMaxX = Math.abs(c.maxX - pos.x);
            const toMinZ = Math.abs(pos.z - c.minZ);
            const toMaxZ = Math.abs(c.maxZ - pos.z);
            const m = Math.min(toMinX, toMaxX, toMinZ, toMaxZ);
            if (m === toMinX) nx = -1, nz = 0;
            else if (m === toMaxX) nx = 1, nz = 0;
            else if (m === toMinZ) nx = 0, nz = -1;
            else nx = 0, nz = 1;
            d = 1;
          } else {
            nx /= d;
            nz /= d;
          }
          const push = r - d;
          pos.x += nx * push;
          pos.z += nz * push;
          // kill inward velocity
          const vn = this.velocity.x * nx + this.velocity.z * nz;
          if (vn < 0) {
            this.velocity.x -= nx * vn;
            this.velocity.z -= nz * vn;
          }
        }
      } else if (c.type === 'CYL') {
        if (pos.y > c.height) continue;
        const dx = pos.x - c.x;
        const dz = pos.z - c.z;
        const d = Math.hypot(dx, dz);
        const rr = c.radius + r;
        if (d < rr && d > 1e-4) {
          pos.x = c.x + (dx / d) * rr;
          pos.z = c.z + (dz / d) * rr;
        }
      }
    }
  }

  /* ------------------------------------------------------------- movement */
  update(dt, input, cameraYaw) {
    if (this.vehicle) {
      this._updateMounted(dt, input, cameraYaw);
      return;
    }
    this.animTime += dt;

    // input vector in camera space
    let ix = input.moveX;
    let iy = input.moveY;
    const mag = Math.min(1, Math.hypot(ix, iy));
    const running = input.run && this.stamina > 0.05 && mag > 0.1;
    const targetSpeed = (running ? RUN : WALK) * mag;

    // camera-relative direction
    const cy = cameraYaw;
    const fx = Math.sin(cy);
    const fz = Math.cos(cy);
    const rx = Math.cos(cy);
    const rz = -Math.sin(cy);
    let dx = fx * iy + rx * ix;
    let dz = fz * iy + rz * ix;
    const dl = Math.hypot(dx, dz);
    if (dl > 1e-4) {
      dx /= dl;
      dz /= dl;
    }

    const desiredHeading = dl > 0.05 ? Math.atan2(dx, dz) : this.heading;
    const turn = angleDelta(this.heading, desiredHeading);
    this.heading += clamp(turn, -TURN_LAMBDA * dt, TURN_LAMBDA * dt);
    this.turnLean = damp(this.turnLean, clamp(-turn * 1.6, -0.35, 0.35), 8, dt) * (mag > 0.1 ? 1 : 0.4);

    this.speed = damp(this.speed, targetSpeed * (dl > 0.05 ? 1 : 0), 8, dt);
    this.stamina = clamp(this.stamina + (running ? -0.11 : 0.16) * dt, 0, 1);

    // velocity integration
    this.velocity.x = damp(this.velocity.x, dx * this.speed, 12, dt);
    this.velocity.z = damp(this.velocity.z, dz * this.speed, 12, dt);

    // jump
    if (input.jump && this.onGround) {
      this.vy = JUMP;
      this.onGround = false;
      this.jumpT = 1;
      audio.footstep('stone', 0.6);
    }
    this.vy -= GRAVITY * dt;
    this.position.x += this.velocity.x * dt;
    this.position.z += this.velocity.z * dt;
    this.position.y += this.vy * dt;

    // world bounds
    const lim = 310;
    this.position.x = clamp(this.position.x, -lim, lim);
    this.position.z = clamp(this.position.z, -122, lim);

    this._resolveCollisions(this.position);

    // ground probe
    const g = heightAt(this.position.x, this.position.z);
    this.groundY = g;
    if (this.position.y <= g) {
      if (!this.onGround && this.vy < -3) {
        this.landT = 1;
        audio.footstep('stone', 1.2);
      }
      this.position.y = g;
      this.vy = 0;
      this.onGround = true;
    } else if (this.position.y > g + 0.06) {
      this.onGround = false;
    }
    this.jumpT = Math.max(0, this.jumpT - dt * 3.2);
    this.landT = Math.max(0, this.landT - dt * 3.4);

    // ground normal for slope alignment and lean
    const n = normalAt(this.position.x, this.position.z);
    this.lastGroundNormal = n;
    const slopePitch = Math.atan2(-(n.x * Math.sin(this.heading) + n.z * Math.cos(this.heading)), n.y);

    // state machine
    const moving = this.speed > 0.25;
    if (!this.onGround) this.state = 'air';
    else if (running && moving) this.state = 'run';
    else if (moving) this.state = 'walk';
    else this.state = 'idle';

    this.moveAmount = damp(this.moveAmount, moving ? clamp(this.speed / RUN, 0.25, 1.2) : 0, 9, dt);
    this.walkPhase += dt * (this.speed * (running ? 2.15 : 2.5) + 0.1);

    // footsteps
    if (moving && this.onGround) {
      this.footAccum += dt * this.speed;
      const stride = running ? 1.5 : 1.1;
      if (this.footAccum > stride) {
        this.footAccum = 0;
        const surface = insideRoad(this.position.x, this.position.z) ? 'stone' : 'stone';
        audio.footstep(surface, running ? 0.9 : 0.6);
        this.onFootstep?.(surface);
      }
    }

    this._animate(dt, slopePitch, running);
    this._updateSmoke(dt);
    this._updateWeapon(dt);

    // camera follow target (head height)
    this.headWorld = new THREE.Vector3(this.position.x, this.position.y + 1.58, this.position.z);
  }

  _updateMounted(dt, input, cameraYaw) {
    this.animTime += dt;
    this.position.copy(this.vehicle.position);
    this.heading = this.vehicle.heading;
    this.state = 'drive';
    // seated pose
    const p = this.parts;
    p.legL.hipPivot.rotation.x = -1.15;
    p.legL.knee.rotation.x = 1.5;
    p.legR.hipPivot.rotation.x = -1.15;
    p.legR.knee.rotation.x = 1.5;
    p.armL.shoulderPivot.rotation.x = -1.15;
    p.armL.shoulderPivot.rotation.z = 0.24;
    p.armL.elbow.rotation.x = 0.35;
    p.armR.shoulderPivot.rotation.x = -1.15;
    p.armR.shoulderPivot.rotation.z = -0.24;
    p.armR.elbow.rotation.x = 0.35;
    p.torso.rotation.x = 0.22;
    p.torso.rotation.y = damp(p.torso.rotation.y, -this.vehicle.steer * 0.2, 8, dt);
    p.head.rotation.y = damp(p.head.rotation.y, -this.vehicle.steer * 0.35, 8, dt);
    this._updateSmoke(dt);
    this.headWorld = new THREE.Vector3(this.position.x, this.position.y + 1.9, this.position.z);
  }

  /* ------------------------------------------------------------ animation */
  _animate(dt, slopePitch, running) {
    const p = this.parts;
    const t = this.animTime;
    const mv = this.moveAmount;
    const phase = this.walkPhase;
    const breathe = Math.sin(t * 1.5) * 0.012;

    // reset each frame to a neutral base, then layer
    const hipY = 0.92 + Math.sin(phase * 2) * 0.03 * mv + breathe - this.landT * 0.14 - this.jumpT * 0.04;
    p.hips.position.y = hipY;

    // torso: leaning into the run, counter-rotating shoulders
    p.torso.rotation.x = damp(p.torso.rotation.x, runForward(running, mv) + slopePitch * 0.35, 8, dt);
    p.torso.rotation.y = damp(p.torso.rotation.y, Math.sin(phase) * 0.12 * mv, 8, dt);
    p.torso.rotation.z = damp(p.torso.rotation.z, this.turnLean * 0.5, 8, dt);

    // root lean in turns
    this.model.rotation.z = damp(this.model.rotation.z, this.turnLean * 0.10, 8, dt);
    this.model.rotation.y = this.heading;

    // idle sway should not fight the smoking pose
    const armSwing = Math.sin(phase) * mv * (running ? 0.95 : 0.62);
    const armSwingOpp = -armSwing;

    if (this.cigarette && this.inhaling > 0) {
      // right hand rises to the mouth while drawing
      this.inhaling = Math.max(0, this.inhaling - dt);
      const k = smoothstep(0, 1, Math.min(1, this.inhaling));
      p.armR.shoulderPivot.rotation.x = lerp(-0.2, -1.95, k);
      p.armR.shoulderPivot.rotation.z = lerp(-0.1, -0.55, k);
      p.armR.elbow.rotation.x = lerp(0.2, 1.35, k);
      p.armR.hand.rotation.x = lerp(0, -0.5, k);
    } else if (this.cigarette) {
      p.armR.shoulderPivot.rotation.x = damp(p.armR.shoulderPivot.rotation.x, -0.55 + armSwingOpp * 0.25, 7, dt);
      p.armR.shoulderPivot.rotation.z = damp(p.armR.shoulderPivot.rotation.z, -0.28, 7, dt);
      p.armR.elbow.rotation.x = damp(p.armR.elbow.rotation.x, 1.1 + Math.sin(t * 0.7) * 0.05, 7, dt);
    } else if (this.weapon === 'knife' && this.swingT > 0) {
      // melee swing arc
      const s = 1 - this.swingT;
      const arc = Math.sin(s * Math.PI);
      p.armR.shoulderPivot.rotation.x = -0.4 - arc * 1.7;
      p.armR.shoulderPivot.rotation.z = -0.9 + arc * 1.6;
      p.armR.elbow.rotation.x = 0.3 + arc * 0.7;
      p.torso.rotation.y = lerp(p.torso.rotation.y, -0.5 * arc, 12, dt);
    } else if (this.weapon) {
      // combat-ready stance
      p.armR.shoulderPivot.rotation.x = damp(p.armR.shoulderPivot.rotation.x, -0.9, 9, dt);
      p.armR.shoulderPivot.rotation.z = damp(p.armR.shoulderPivot.rotation.z, -0.3, 9, dt);
      p.armR.elbow.rotation.x = damp(p.armR.elbow.rotation.x, 1.15, 9, dt);
      p.armL.shoulderPivot.rotation.x = damp(p.armL.shoulderPivot.rotation.x, -0.5, 9, dt);
      p.armL.elbow.rotation.x = damp(p.armL.elbow.rotation.x, 0.9, 9, dt);
    } else {
      // natural swing
      p.armR.shoulderPivot.rotation.x = damp(p.armR.shoulderPivot.rotation.x, armSwingOpp * 1.0 - (running ? 0.25 : 0), 10, dt);
      p.armR.shoulderPivot.rotation.z = damp(p.armR.shoulderPivot.rotation.z, -0.08 - mv * 0.05, 10, dt);
      p.armR.elbow.rotation.x = damp(p.armR.elbow.rotation.x, 0.24 + mv * (running ? 0.9 : 0.45), 10, dt);
      p.armR.hand.rotation.x = damp(p.armR.hand.rotation.x, 0, 8, dt);

      p.armL.shoulderPivot.rotation.x = damp(p.armL.shoulderPivot.rotation.x, armSwing * 1.0 - (running ? 0.25 : 0), 10, dt);
      p.armL.shoulderPivot.rotation.z = damp(p.armL.shoulderPivot.rotation.z, 0.08 + mv * 0.05, 10, dt);
      p.armL.elbow.rotation.x = damp(p.armL.elbow.rotation.x, 0.24 + mv * (running ? 0.9 : 0.45), 10, dt);
    }

    // legs: proper contact/passing/lift cycle
    const legAmp = mv * (running ? 0.95 : 0.62);
    if (this.onGround) {
      p.legL.hipPivot.rotation.x = Math.sin(phase) * legAmp;
      p.legR.hipPivot.rotation.x = Math.sin(phase + Math.PI) * legAmp;
      p.legL.knee.rotation.x = Math.max(0, Math.sin(phase - 0.9)) * legAmp * 1.7 + mv * 0.12;
      p.legR.knee.rotation.x = Math.max(0, Math.sin(phase + Math.PI - 0.9)) * legAmp * 1.7 + mv * 0.12;
      p.legL.ankle.rotation.x = -p.legL.knee.rotation.x * 0.4 - p.legL.hipPivot.rotation.x * 0.3;
      p.legR.ankle.rotation.x = -p.legR.knee.rotation.x * 0.4 - p.legR.hipPivot.rotation.x * 0.3;
      // landing squash
      if (this.landT > 0) {
        p.legL.knee.rotation.x += this.landT * 0.7;
        p.legR.knee.rotation.x += this.landT * 0.7;
        p.legL.hipPivot.rotation.x -= this.landT * 0.35;
        p.legR.hipPivot.rotation.x -= this.landT * 0.35;
      }
    } else {
      // airborne tuck
      p.legL.hipPivot.rotation.x = damp(p.legL.hipPivot.rotation.x, -0.85, 8, dt);
      p.legL.knee.rotation.x = damp(p.legL.knee.rotation.x, 1.25, 8, dt);
      p.legR.hipPivot.rotation.x = damp(p.legR.hipPivot.rotation.x, -0.25, 8, dt);
      p.legR.knee.rotation.x = damp(p.legR.knee.rotation.x, 0.55, 8, dt);
    }

    // head look with a little lag
    p.head.rotation.x = damp(p.head.rotation.x, -0.06 + Math.sin(t * 0.6) * 0.02, 6, dt);
    p.head.rotation.y = damp(p.head.rotation.y, Math.sin(t * 0.37) * 0.18, 5, dt);

    // ember pulse while smoking
    if (this.cigarette) {
      const ember = this.props.ember;
      const draw = this.inhaling > 0 ? 1.9 : 1;
      ember.material.emissiveIntensity = (2.2 + Math.sin(t * 3.1) * 0.5) * draw;
      ember.scale.setScalar(1 + (draw - 1) * 0.4);
    }
  }

  _updateSmoke(dt) {
    if (!this.cigarette) return;
    const mouth = new THREE.Vector3();
    this.props.cig.getWorldPosition(mouth);
    mouth.y += 0.04;
    this.smoke.update(dt, this.animTime, mouth, this.forward);
    if (this.inhaling > 0) this.smoke.rate = 0.4;
    else this.smoke.rate = 2.4;
  }

  _updateWeapon(dt) {
    if (this.swingT > 0) {
      this.swingT = Math.max(0, this.swingT - dt * 2.6);
      if (this.swingT === 0) audio.knifeShing();
    }
  }

  attack() {
    if (!this.weapon) return false;
    this.swingT = 1;
    audio.knifeShing();
    return true;
  }

  /* --------------------------------------------------------------- vehicle */
  mount(vehicle) {
    this.vehicle = vehicle;
    vehicle.driver = this;
    this.model.visible = true;
    this.scene.add(this.model);
    this.model.position.copy(vehicle.position);
    this.props.cig.visible = this.cigarette;
    audio.stopEngine();
    audio.startEngine(vehicle.kind);
  }

  dismount() {
    if (!this.vehicle) return;
    const v = this.vehicle;
    v.driver = null;
    const side = new THREE.Vector3(Math.cos(v.heading), 0, -Math.sin(v.heading)).multiplyScalar(1.4);
    this.position.set(v.position.x + side.x, heightAt(v.position.x + side.x, v.position.z + side.z) + 0.1, v.position.z + side.z);
    this.velocity.set(0, 0, 0);
    this.model.rotation.set(0, v.heading, 0);
    this.heading = v.heading;
    this.vehicle = null;
    this.state = 'idle';
    audio.stopEngine();
  }

  /** Third-person camera. Exposed so the HUD can aim / orbit. */
  applyCamera(camera, dt, orbit = null) {
    if (orbit) {
      this.cameraYaw = orbit.yaw;
      this.cameraPitch = orbit.pitch;
    }
    const target = this.vehicle ? new THREE.Vector3(this.position.x, this.position.y + 1.25, this.position.z) : new THREE.Vector3(this.position.x, this.position.y + 1.5, this.position.z);
    const dist = this.vehicle ? this.cameraDist * 1.75 : this.cameraDist;
    const pitch = clamp(this.cameraPitch, -0.5, 1.0);
    const yaw = this.cameraYaw;
    const off = new THREE.Vector3(Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch) + 0.34, Math.cos(yaw) * Math.cos(pitch)).multiplyScalar(dist);
    const desired = target.clone().add(off);
    // keep the camera above terrain...
    const ground = heightAt(desired.x, desired.z) + 0.75;
    if (desired.y < ground) desired.y = ground;
    // ...and pull it in if a building would swallow it
    for (const c of this.world.colliders) {
      if (c.type !== 'AABB') continue;
      if (desired.x > c.minX - 0.5 && desired.x < c.maxX + 0.5 && desired.z > c.minZ - 0.5 && desired.z < c.maxZ + 0.5 && desired.y < c.height) {
        const t = new THREE.Vector3().subVectors(target, desired);
        desired.lerp(target, 0.55);
        if (Math.abs(desired.x) < 999 && t.length() < dist) desired.y = Math.max(desired.y, target.y + 0.2);
        break;
      }
    }
    camera.position.lerp(desired, 1 - Math.exp(-14 * dt));
    const look = target.clone();
    if (!this.vehicle) look.y += 0.15;
    camera.lookAt(look);
    // subtle FOV kick when running / driving fast
    const targetFov = (this.vehicle ? 76 : 68) + (this.vehicle ? this.vehicle.speed * 0.42 : this.speed * 0.22);
    camera.fov = damp(camera.fov, targetFov, 6, dt);
    camera.updateProjectionMatrix();
  }

  teleport(x, z, heading = this.heading) {
    this.position.set(x, heightAt(x, z) + 0.02, z);
    this.heading = heading;
    this.cameraYaw = heading + Math.PI;
    this.velocity.set(0, 0, 0);
    this.vy = 0;
    this.onGround = true;
    this.speed = 0;
    this.moveAmount = 0;
    this.groundY = heightAt(x, z);
    this.headWorld = new THREE.Vector3(x, this.position.y + 1.58, z);
    // smoke must follow the hero, otherwise the old puffs hang in mid-air
    this.smoke?.sys?.relocate(x, this.position.y + 1.55, z);
  }

  serialize() {
    return {
      x: this.position.x,
      z: this.position.z,
      heading: this.heading,
      health: this.health,
      stamina: this.stamina,
      money: this.money,
      cigarette: this.cigarette,
    };
  }

  restore(data) {
    if (!data) return;
    this.teleport(data.x, data.z, data.heading);
    this.health = data.health ?? 1;
    this.stamina = data.stamina ?? 1;
    this.money = data.money ?? 12500;
    if (data.cigarette) {
      this.cigarette = true;
      this.props.cig.visible = true;
    }
  }
}

function runForward(running, mv) {
  return running ? 0.16 * mv : 0.05 * mv;
}
