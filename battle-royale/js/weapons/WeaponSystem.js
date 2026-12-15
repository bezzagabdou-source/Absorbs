import * as THREE from 'three';
import { WEAPONS, ATTACHMENTS } from '../data/WeaponsData.js';
import { clamp, damp, lerp } from '../core/MathUtils.js';
import { buildWeaponMesh } from '../rendering/WeaponModels.js';

/**
 * Computes effective weapon stats after applying all equipped attachments and rarity multiplier.
 */
export function computeWeaponStats(weaponDef, attachments = {}, rarity = 0) {
  const rareMult = [1.0, 1.06, 1.12, 1.18, 1.26][Math.min(4, Math.max(0, rarity))];
  let stats = {
    damage: Math.round((weaponDef.damage || 0) * rareMult),
    rpm: weaponDef.rpm || 600,
    magSize: weaponDef.magSize || 30,
    reloadTac: weaponDef.reloadTac || 2.0,
    reloadEmpty: weaponDef.reloadEmpty || 2.5,
    velocity: weaponDef.velocity || 700,
    falloffStart: weaponDef.falloffStart || 40,
    falloffEnd: weaponDef.falloffEnd || 120,
    adsTime: weaponDef.adsTime || 0.24,
    adsZoom: weaponDef.adsZoom || 1.25,
    hipSpread: weaponDef.hipSpread || 0.03,
    adsSpread: weaponDef.adsSpread || 0.004,
    moveSpread: weaponDef.moveSpread || 0.025,
    recoilUp: weaponDef.recoilUp || 0.018,
    recoilSide: weaponDef.recoilSide || 0.008,
    swayMult: 1.0,
    volumeMult: 1.0,
    flashMult: 1.0,
    suppressed: false,
    hasRTTScope: false,
    moveSpeedMult: 1.0,
  };

  if (attachments) {
    for (const attId of Object.values(attachments)) {
      const a = ATTACHMENTS[attId];
      if (!a) continue;
      if (a.zoom && a.zoom > stats.adsZoom) stats.adsZoom = a.zoom;
      if (a.adsMult) stats.adsTime *= a.adsMult;
      if (a.swayMult) stats.swayMult *= a.swayMult;
      if (a.spreadMult) { stats.adsSpread *= a.spreadMult; stats.hipSpread *= a.spreadMult; }
      if (a.hipSpreadMult) stats.hipSpread *= a.hipSpreadMult;
      if (a.rangeMult) { stats.falloffStart *= a.rangeMult; stats.falloffEnd *= a.rangeMult; }
      if (a.velocityMult) stats.velocity *= a.velocityMult;
      if (a.recoilMult) { stats.recoilUp *= a.recoilMult; stats.recoilSide *= a.recoilMult; }
      if (a.yawRecoilMult) stats.recoilSide *= a.yawRecoilMult;
      if (a.magMult) stats.magSize = Math.round(stats.magSize * a.magMult);
      if (a.reloadMult) { stats.reloadTac *= a.reloadMult; stats.reloadEmpty *= a.reloadMult; }
      if (a.volumeMult) stats.volumeMult *= a.volumeMult;
      if (a.flashMult) stats.flashMult *= a.flashMult;
      if (a.suppressed) stats.suppressed = true;
      if (a.rttScope) stats.hasRTTScope = true;
      if (a.moveSpeedMult) stats.moveSpeedMult *= a.moveSpeedMult;
    }
  }
  return stats;
}

/**
 * Manages the player's first-person weapon viewmodel, procedural animations
 * (sway, bob, breathing, inertia, recoil kick, draw/holster, reload with mag drop,
 * inspect, ADS transition, real render-to-texture sniper scope lens), firing state,
 * fire modes, spread bloom, and learnable recoil patterns.
 */
export class WeaponSystem {
  constructor(camera, renderer, ballistics, vfx, audio, events, quality) {
    this.camera = camera;
    this.renderer = renderer;
    this.ballistics = ballistics;
    this.vfx = vfx;
    this.audio = audio;
    this.events = events;
    this.quality = quality;

    // Viewmodel rig attached to camera (hidden in third-person)
    this.rig = new THREE.Group();
    this.rig.position.set(0.22, -0.22, -0.36);
    this.camera.add(this.rig);

    this.mesh = null;
    this.weaponInst = null;
    this.weaponDef = null;
    this.stats = null;

    // Animation & gunplay states
    this.adsBlend = 0;
    this.isADS = false;
    this.recoilPitch = 0;
    this.recoilYaw = 0;
    this.kickZ = 0;
    this.kickRot = 0;
    this.shotIndex = 0;
    this.spreadBloom = 0;
    this.fireTimer = 0;
    this.burstLeft = 0;
    this.reloadTimer = 0;
    this.reloadDuration = 0;
    this.isReloading = false;
    this.drawTimer = 0;
    this.inspectTimer = 0;
    this.bobPhase = 0;
    this.swayX = 0;
    this.swayY = 0;
    this.triggerHeld = false;
    this.wasTrigger = false;

    // Render-to-texture 8x sniper scope resources
    this.scopeRT = null;
    this.scopeCam = null;
    if (quality && quality.useRTTScope) {
      this.scopeRT = new THREE.WebGLRenderTarget(256, 256);
      this.scopeCam = new THREE.PerspectiveCamera(11, 1, 0.2, 2200);
    }

    this._tmpDir = new THREE.Vector3();
    this._tmpOrigin = new THREE.Vector3();
    this._tmpRight = new THREE.Vector3();
  }

  equip(weaponInst) {
    if (this.mesh) {
      this.rig.remove(this.mesh);
      this.mesh = null;
    }
    this.weaponInst = weaponInst;
    this.isReloading = false;
    this.reloadTimer = 0;
    this.burstLeft = 0;
    this.shotIndex = 0;
    this.drawTimer = 0.28;
    this.inspectTimer = 0;

    if (!weaponInst) {
      this.weaponDef = null;
      this.stats = null;
      return;
    }

    const def = WEAPONS[weaponInst.weaponId];
    if (!def) return;
    this.weaponDef = def;
    this.stats = computeWeaponStats(def, weaponInst.attachments, weaponInst.rarity || 0);
    if (!weaponInst.fireMode && def.fireModes) weaponInst.fireMode = def.fireModes[0];
    this.mesh = buildWeaponMesh(def, weaponInst.attachments, weaponInst.rarity || 0, true);
    const mag = this.mesh.getObjectByName('magazine');
    this.magBaseY = mag ? mag.position.y : -0.12;
    this.rig.add(this.mesh);
  }

  rebuildCurrentMesh() {
    if (this.weaponInst) this.equip(this.weaponInst);
  }

  cycleFireMode() {
    if (!this.weaponDef || !this.weaponDef.fireModes || this.weaponDef.fireModes.length < 2) return null;
    const modes = this.weaponDef.fireModes;
    const idx = modes.indexOf(this.weaponInst.fireMode);
    this.weaponInst.fireMode = modes[(idx + 1) % modes.length];
    if (this.audio) this.audio.playUI('click');
    return this.weaponInst.fireMode;
  }

  startReload(inventory) {
    if (!this.weaponInst || !this.weaponDef || this.weaponDef.category === 'MELEE' || this.isReloading) return false;
    if (this.weaponInst.mag >= this.stats.magSize) return false;
    const avail = inventory.getAmmo(this.weaponDef.ammo);
    if (avail <= 0) return false;
    this.isReloading = true;
    this.reloadDuration = this.weaponInst.mag === 0 ? this.stats.reloadEmpty : this.stats.reloadTac;
    this.reloadTimer = this.reloadDuration;
    if (this.audio) this.audio.playReload(this.weaponDef.soundClass);
    return true;
  }

  triggerInspect() {
    if (!this.isReloading && !this.isADS && this.weaponInst) {
      this.inspectTimer = 2.1;
    }
  }

  cancelReload() {
    this.isReloading = false;
    this.reloadTimer = 0;
  }

  update(dt, time, state) {
    // state: { player, inventory, firing, ads, movingSpeed, crouched, lookDX, lookDY, isThirdPerson, baseFov, onHitActor, onExplosion }
    this.rig.visible = !state.isThirdPerson && !!this.mesh;
    if (!this.weaponInst || !this.weaponDef) {
      this.recoilPitch = damp(this.recoilPitch, 0, 10, dt);
      this.recoilYaw = damp(this.recoilYaw, 0, 10, dt);
      return { recoilPitchDelta: 0, recoilYawDelta: 0, ads: 0, spread: 0.01 };
    }

    // Reload timer completion
    if (this.isReloading) {
      this.reloadTimer -= dt;
      if (this.reloadTimer <= 0) {
        this.isReloading = false;
        const need = this.stats.magSize - this.weaponInst.mag;
        const took = state.inventory.consumeAmmo(this.weaponDef.ammo, need);
        this.weaponInst.mag += took;
        this.shotIndex = 0;
      }
    }

    // ADS smooth interpolation + dynamic FOV zoom
    const wantADS = state.ads && !this.isReloading && this.weaponDef.category !== 'MELEE';
    this.isADS = wantADS;
    const adsSpeed = 1 / Math.max(0.08, this.stats.adsTime);
    this.adsBlend = clamp(this.adsBlend + (wantADS ? 1 : -1) * adsSpeed * dt, 0, 1);

    const targetFov = lerp(state.baseFov, state.baseFov / Math.max(1.0, this.stats.adsZoom), this.adsBlend * this.adsBlend);
    if (Math.abs(this.camera.fov - targetFov) > 0.05) {
      this.camera.fov = targetFov;
      this.camera.updateProjectionMatrix();
    }

    // Fire timers & modes
    this.fireTimer = Math.max(0, this.fireTimer - dt);
    this.spreadBloom = Math.max(0, this.spreadBloom - dt * 0.09);
    const mode = this.weaponInst.fireMode || 'auto';
    this.triggerHeld = !!state.firing;
    const justPressed = this.triggerHeld && !this.wasTrigger;
    this.wasTrigger = this.triggerHeld;

    let shootNow = false;
    if (!this.isReloading && this.drawTimer <= 0 && this.weaponDef.category !== 'MELEE') {
      if (mode === 'auto' && this.triggerHeld && this.fireTimer <= 0) shootNow = true;
      else if (mode === 'semi' && justPressed && this.fireTimer <= 0) shootNow = true;
      else if (mode === 'burst') {
        if (justPressed && this.burstLeft <= 0 && this.fireTimer <= 0) this.burstLeft = 3;
        if (this.burstLeft > 0 && this.fireTimer <= 0) { shootNow = true; this.burstLeft--; }
      }
    }

    let recoilPitchAdd = 0;
    let recoilYawAdd = 0;

    if (shootNow) {
      if (this.weaponInst.mag <= 0) {
        this.startReload(state.inventory);
        this.burstLeft = 0;
      } else {
        this._fireOne(state);
        const pattern = this.weaponDef.recoilPattern || [[0, this.stats.recoilUp]];
        const pt = pattern[Math.min(this.shotIndex, pattern.length - 1)];
        const adsR = lerp(1.0, 0.72, this.adsBlend);
        recoilPitchAdd = (pt[1] * 0.8 + this.stats.recoilUp * 0.2 + (Math.random() - 0.5) * 0.0025) * adsR;
        recoilYawAdd = (pt[0] + (Math.random() - 0.5) * this.stats.recoilSide * 0.6) * adsR;
        this.recoilPitch += recoilPitchAdd;
        this.recoilYaw += recoilYawAdd;
        this.kickZ = Math.min(0.11, this.kickZ + 0.065);
        this.kickRot = Math.min(0.18, this.kickRot + 0.09);
        this.shotIndex++;
        this.spreadBloom = Math.min(0.055, this.spreadBloom + 0.0075);
        this.fireTimer = 60 / this.stats.rpm;
        this.inspectTimer = 0;
        if (this.weaponInst.mag === 0) this.startReload(state.inventory);
      }
    } else if (!this.triggerHeld) {
      this.shotIndex = Math.max(0, this.shotIndex - 1);
    }

    // Recoil recovery
    const rec = this.weaponDef.recoilRecover || 9.0;
    this.recoilPitch = damp(this.recoilPitch, 0, rec, dt);
    this.recoilYaw = damp(this.recoilYaw, 0, rec, dt);
    this.kickZ = damp(this.kickZ, 0, 18, dt);
    this.kickRot = damp(this.kickRot, 0, 16, dt);
    this.drawTimer = Math.max(0, this.drawTimer - dt);
    this.inspectTimer = Math.max(0, this.inspectTimer - dt);

    // Weapon sway, breathing & walk bob
    this.swayX = damp(this.swayX, clamp(-state.lookDX * 1.4, -0.055, 0.055), 11, dt);
    this.swayY = damp(this.swayY, clamp(-state.lookDY * 1.4, -0.045, 0.045), 11, dt);
    const spd = state.movingSpeed || 0;
    if (spd > 0.3) this.bobPhase += dt * (spd > 6.5 ? 11.5 : 7.5);
    else this.bobPhase += dt * 1.6;

    const bobScale = lerp(1.0, 0.16, this.adsBlend) * this.stats.swayMult;
    const bobX = Math.cos(this.bobPhase) * (spd > 0.3 ? 0.012 : 0.0025) * bobScale;
    const bobY = Math.abs(Math.sin(this.bobPhase)) * (spd > 0.3 ? 0.011 : 0.003) * bobScale;

    // Viewmodel base pose -> centered ADS pose
    const hipX = 0.21, hipY = -0.2, hipZ = -0.34;
    const adsX = 0.0, adsY = this.stats.hasRTTScope ? -0.105 : -0.088, adsZ = -0.22;
    this.rig.position.set(
      lerp(hipX, adsX, this.adsBlend) + this.swayX * bobScale + bobX,
      lerp(hipY, adsY, this.adsBlend) + this.swayY * bobScale - bobY - (this.drawTimer * 0.65),
      lerp(hipZ, adsZ, this.adsBlend) + this.kickZ
    );

    // Reload dip + magazine drop visual & inspect rotation
    let rX = this.kickRot;
    let rY = 0;
    let rZ = this.swayX * 1.2;
    const mag = this.mesh?.getObjectByName('magazine');
    if (this.isReloading) {
      const p = 1 - this.reloadTimer / Math.max(0.1, this.reloadDuration);
      const dip = Math.sin(p * Math.PI);
      rX -= dip * 0.42;
      rZ += dip * 0.38;
      if (mag) mag.position.y = this.magBaseY - dip * 0.22;
    } else if (mag && this.weaponDef.shape !== 'p90') {
      mag.position.y = this.magBaseY;
    }
    if (this.inspectTimer > 0) {
      const p = Math.sin((this.inspectTimer / 2.1) * Math.PI);
      rY += p * 0.65;
      rZ += p * 0.28;
    }
    this.rig.rotation.set(rX, rY, rZ);

    // Compute live reticle spread for HUD crosshair
    const moveFactor = Math.min(1, spd / 6.0);
    const spread = lerp(this.stats.hipSpread + this.stats.moveSpread * moveFactor, this.stats.adsSpread, this.adsBlend)
      * (state.crouched ? 0.78 : 1.0)
      + this.spreadBloom;

    return {
      recoilPitchDelta: recoilPitchAdd,
      recoilYawDelta: recoilYawAdd,
      ads: this.adsBlend,
      spread,
      useScopeOverlay: this.adsBlend > 0.78 && this.stats.hasRTTScope,
    };
  }

  _fireOne(state) {
    this.weaponInst.mag--;
    const player = state.player;
    this.camera.getWorldPosition(this._tmpOrigin);
    this.camera.getWorldDirection(this._tmpDir);
    this._tmpRight.crossVectors(this._tmpDir, new THREE.Vector3(0, 1, 0)).normalize();

    const moveFactor = Math.min(1, (state.movingSpeed || 0) / 6.0);
    const baseSpread = lerp(this.stats.hipSpread + this.stats.moveSpread * moveFactor, this.stats.adsSpread, this.adsBlend)
      * (state.crouched ? 0.78 : 1.0)
      + this.spreadBloom;

    const pellets = this.weaponDef.pellets || 1;
    for (let p = 0; p < pellets; p++) {
      const sx = (Math.random() - 0.5) * baseSpread * 2;
      const sy = (Math.random() - 0.5) * baseSpread * 2;
      const dx = this._tmpDir.x + sx * this._tmpRight.x;
      const dy = this._tmpDir.y + sy;
      const dz = this._tmpDir.z + sx * this._tmpRight.z;
      const inv = 1 / Math.hypot(dx, dy, dz);

      this.ballistics.fireShot({
        shooter: player,
        weapon: this.weaponDef,
        stats: this.stats,
        ox: this._tmpOrigin.x, oy: this._tmpOrigin.y, oz: this._tmpOrigin.z,
        dx: dx * inv, dy: dy * inv, dz: dz * inv,
        onHitActor: state.onHitActor,
        onExplosion: state.onExplosion,
      });
    }

    // Muzzle flash + brass shell casing + audio gunshot + AI hearing event
    const mzPos = this._tmpOrigin.clone().addScaledVector(this._tmpDir, 0.92).addScaledVector(this._tmpRight, 0.14);
    mzPos.y -= 0.08;
    if (this.vfx) {
      if (this.stats.flashMult > 0.35) {
        this.vfx.spawnMuzzleFlash(mzPos.x, mzPos.y, mzPos.z, 0.38 * this.stats.flashMult, true);
      }
      if (this.weaponDef.category !== 'LAUNCHER') {
        this.vfx.spawnShellCasing(
          this._tmpOrigin.x + this._tmpRight.x * 0.25,
          this._tmpOrigin.y - 0.15,
          this._tmpOrigin.z + this._tmpRight.z * 0.25,
          this._tmpRight.x, this._tmpRight.z
        );
      }
    }
    if (this.audio) {
      this.audio.playGunshot(this.weaponDef.soundClass, null, this.stats.volumeMult, this.stats.suppressed);
    }
    if (this.events) {
      this.events.emit('gunshot', {
        actor: player, x: player.x, y: player.y + 1.5, z: player.z,
        range: this.stats.suppressed ? 55 : 210,
      });
    }
  }

  /**
   * Optional real render-to-texture pass for 8x sniper scope lens mesh.
   */
  renderScopeLens(scene) {
    if (!this.scopeRT || !this.scopeCam || !this.mesh || !this.mesh.userData.hasRTTScope || this.adsBlend < 0.35) return;
    const lens = this.mesh.getObjectByName('scopeLens');
    if (!lens) return;
    this.camera.getWorldPosition(this.scopeCam.position);
    this.camera.getWorldQuaternion(this.scopeCam.quaternion);
    this.rig.visible = false;
    const prev = this.renderer.getRenderTarget();
    this.renderer.setRenderTarget(this.scopeRT);
    this.renderer.render(scene, this.scopeCam);
    this.renderer.setRenderTarget(prev);
    this.rig.visible = true;
    lens.material.map = this.scopeRT.texture;
    lens.material.color.setHex(0xffffff);
    lens.material.needsUpdate = true;
  }
}
