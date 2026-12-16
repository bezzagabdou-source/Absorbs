import * as THREE from 'three';
import type { KitColors, PlayerData, PlayerSimState } from '../core/types.ts';
import { createJerseyTexture, createRadialGlowTexture } from './textureAtlas.ts';

/**
 * Articulated procedural humanoid street footballer rig (~1.0k Low / ~1.9k High tris).
 * Hierarchical skeleton: root -> hips -> torso -> head (eyes + blinking + mouth + hair/cap),
 * L/R shoulder -> arm, L/R hip -> leg -> shoe.
 * Supports full blendable pose library, turn lean, head look-at ball, sweat/dirt tint,
 * contact shadow blob, and color-blind safe active-player indicator ring.
 */
export class PlayerRig {
  readonly root = new THREE.Group();
  readonly bodyPivot = new THREE.Group();
  readonly torso = new THREE.Group();
  readonly headGroup = new THREE.Group();
  readonly armL = new THREE.Group();
  readonly armR = new THREE.Group();
  readonly legL = new THREE.Group();
  readonly legR = new THREE.Group();
  readonly eyeL: THREE.Mesh;
  readonly eyeR: THREE.Mesh;
  readonly mouth: THREE.Mesh;
  readonly ringMesh: THREE.Mesh;
  readonly shadowMesh: THREE.Mesh;
  readonly badgeMesh: THREE.Mesh;

  private readonly torsoMat: THREE.MeshStandardMaterial;
  private readonly shortsMat: THREE.MeshStandardMaterial;
  private readonly skinMat: THREE.MeshStandardMaterial;
  private readonly jerseyTex: THREE.CanvasTexture;
  private readonly disposables: Array<{ dispose: () => void }> = [];
  private readonly baseShirtColor = new THREE.Color();
  private readonly dirtTint = new THREE.Color(0x523f2f);
  private readonly baseSkinColor = new THREE.Color();

  constructor(
    data: PlayerData,
    kit: KitColors,
    highPoly: boolean,
    colorBlindMarker = false
  ) {
    const app = data.appearance;
    const h = app.heightScale;
    const b = app.buildScale;

    this.jerseyTex = createJerseyTexture(kit, app.number);
    this.torsoMat = new THREE.MeshStandardMaterial({
      map: this.jerseyTex,
      roughness: 0.72,
      metalness: 0.05,
    });
    this.baseShirtColor.set(0xffffff);
    this.shortsMat = new THREE.MeshStandardMaterial({
      color: app.bottomStyle === 'jeans' ? '#365475' : app.bottomStyle === 'tracksuit' ? '#1f2937' : kit.shorts,
      roughness: 0.82,
    });
    this.skinMat = new THREE.MeshStandardMaterial({ color: app.skinColor, roughness: 0.68 });
    this.baseSkinColor.set(app.skinColor);
    const hairMat = new THREE.MeshStandardMaterial({ color: app.hairColor, roughness: 0.88 });
    const shoeMat = new THREE.MeshStandardMaterial({ color: app.shoeColor, roughness: 0.65 });
    const sockMat = new THREE.MeshStandardMaterial({ color: kit.socks, roughness: 0.78 });
    const eyeWhiteMat = new THREE.MeshBasicMaterial({ color: 0xf9fafb });
    const pupilMat = new THREE.MeshBasicMaterial({ color: 0x111827 });
    const mouthMat = new THREE.MeshBasicMaterial({ color: 0x451a1a });
    this.disposables.push(
      this.jerseyTex,
      this.torsoMat,
      this.shortsMat,
      this.skinMat,
      hairMat,
      shoeMat,
      sockMat,
      eyeWhiteMat,
      pupilMat,
      mouthMat
    );

    const segs = highPoly ? 10 : 6;
    this.bodyPivot.scale.set(b, h, b);
    this.root.add(this.bodyPivot);

    // Contact shadow blob (always crisp even on Low with 0 dynamic shadows!)
    const shTex = createRadialGlowTexture('rgba(8,10,14,0.68)', 'rgba(8,10,14,0.0)');
    const shGeo = new THREE.PlaneGeometry(1.05, 0.78);
    const shMat = new THREE.MeshBasicMaterial({ map: shTex, transparent: true, depthWrite: false });
    this.shadowMesh = new THREE.Mesh(shGeo, shMat);
    this.shadowMesh.rotation.x = -Math.PI * 0.5;
    this.shadowMesh.position.y = 0.02;
    this.root.add(this.shadowMesh);
    this.disposables.push(shTex, shGeo, shMat);

    // Active human player ground ring (+ optional triangle for color-blind accessibility)
    const ringGeo = new THREE.RingGeometry(0.46, 0.59, 20);
    const ringMat = new THREE.MeshBasicMaterial({
      color: colorBlindMarker ? 0x38bdf8 : 0xf5b85b,
      side: THREE.DoubleSide,
      transparent: true,
      opacity: 0.9,
      depthWrite: false,
    });
    this.ringMesh = new THREE.Mesh(ringGeo, ringMat);
    this.ringMesh.rotation.x = -Math.PI * 0.5;
    this.ringMesh.position.y = 0.035;
    this.ringMesh.visible = false;
    this.root.add(this.ringMesh);

    const badgeGeo = new THREE.ConeGeometry(0.14, 0.22, 3);
    badgeGeo.rotateX(Math.PI);
    const badgeMat = new THREE.MeshBasicMaterial({ color: colorBlindMarker ? 0x38bdf8 : 0xf5b85b });
    this.badgeMesh = new THREE.Mesh(badgeGeo, badgeMat);
    this.badgeMesh.position.y = 2.08 * h;
    this.badgeMesh.visible = false;
    this.root.add(this.badgeMesh);
    this.disposables.push(ringGeo, ringMat, badgeGeo, badgeMat);

    // Torso (jersey mesh)
    this.torso.position.set(0, 0.86, 0);
    this.bodyPivot.add(this.torso);

    const chestGeo = new THREE.BoxGeometry(0.40, 0.52, 0.23);
    const chest = new THREE.Mesh(chestGeo, this.torsoMat);
    chest.position.y = 0.26;
    chest.castShadow = highPoly;
    this.torso.add(chest);
    this.disposables.push(chestGeo);

    // Pelvis / shorts waist
    const hipGeo = new THREE.BoxGeometry(0.38, 0.20, 0.22);
    const hip = new THREE.Mesh(hipGeo, this.shortsMat);
    hip.position.y = -0.02;
    this.torso.add(hip);
    this.disposables.push(hipGeo);

    // Head + face (eyes tracking ball, blink scale, mouth shout)
    this.headGroup.position.set(0, 0.58, 0);
    this.torso.add(this.headGroup);

    const headGeo = new THREE.SphereGeometry(0.165, segs, segs);
    const head = new THREE.Mesh(headGeo, this.skinMat);
    head.position.y = 0.14;
    head.castShadow = highPoly;
    this.headGroup.add(head);
    this.disposables.push(headGeo);

    const eyeGeo = new THREE.SphereGeometry(0.024, 5, 5);
    this.eyeL = new THREE.Mesh(eyeGeo, pupilMat);
    this.eyeL.position.set(-0.055, 0.16, 0.145);
    this.eyeR = new THREE.Mesh(eyeGeo, pupilMat);
    this.eyeR.position.set(0.055, 0.16, 0.145);
    this.headGroup.add(this.eyeL, this.eyeR);

    const mouthGeo = new THREE.BoxGeometry(0.075, 0.025, 0.02);
    this.mouth = new THREE.Mesh(mouthGeo, mouthMat);
    this.mouth.position.set(0, 0.085, 0.148);
    this.headGroup.add(this.mouth);
    this.disposables.push(eyeGeo, mouthGeo);

    // Hair / cap styles (authentic street variety)
    if (app.hairStyle === 'cap') {
      const capGeo = new THREE.CylinderGeometry(0.17, 0.175, 0.1, segs);
      const brimGeo = new THREE.BoxGeometry(0.24, 0.025, 0.16);
      const capMat = new THREE.MeshStandardMaterial({ color: kit.accent === '#f4efe6' ? 0x1e293b : kit.accent, roughness: 0.75 });
      const cap = new THREE.Mesh(capGeo, capMat);
      cap.position.y = 0.22;
      const brim = new THREE.Mesh(brimGeo, capMat);
      brim.position.set(0, 0.19, 0.16);
      this.headGroup.add(cap, brim);
      this.disposables.push(capGeo, brimGeo, capMat);
    } else if (app.hairStyle === 'afro') {
      const afroGeo = new THREE.SphereGeometry(0.20, segs, segs);
      const afro = new THREE.Mesh(afroGeo, hairMat);
      afro.position.set(0, 0.21, -0.02);
      this.headGroup.add(afro);
      this.disposables.push(afroGeo);
    } else if (app.hairStyle === 'curly' || app.hairStyle === 'messy') {
      const hGeo = new THREE.SphereGeometry(0.178, segs, segs, 0, Math.PI * 2, 0, Math.PI * 0.58);
      const hMesh = new THREE.Mesh(hGeo, hairMat);
      hMesh.position.set(0, 0.16, -0.01);
      hMesh.scale.set(1.03, app.hairStyle === 'messy' ? 1.18 : 1.05, 1.04);
      this.headGroup.add(hMesh);
      this.disposables.push(hGeo);
    } else {
      const hGeo = new THREE.SphereGeometry(0.169, segs, segs, 0, Math.PI * 2, 0, Math.PI * 0.48);
      const hMesh = new THREE.Mesh(hGeo, hairMat);
      hMesh.position.set(0, 0.15, -0.01);
      this.headGroup.add(hMesh);
      this.disposables.push(hGeo);
    }

    // Arms (shoulder pivot)
    const armGeo = new THREE.BoxGeometry(0.11, 0.22, 0.11);
    const foreGeo = new THREE.BoxGeometry(0.09, 0.26, 0.09);
    this.disposables.push(armGeo, foreGeo);

    this.armL.position.set(-0.26, 0.46, 0);
    const uL = new THREE.Mesh(armGeo, this.torsoMat);
    uL.position.y = -0.09;
    const fL = new THREE.Mesh(foreGeo, this.skinMat);
    fL.position.y = -0.31;
    this.armL.add(uL, fL);

    this.armR.position.set(0.26, 0.46, 0);
    const uR = new THREE.Mesh(armGeo, this.torsoMat);
    uR.position.y = -0.09;
    const fR = new THREE.Mesh(foreGeo, this.skinMat);
    fR.position.y = -0.31;
    this.armR.add(uR, fR);
    this.torso.add(this.armL, this.armR);

    // Legs (hip pivot)
    const thighGeo = new THREE.BoxGeometry(0.145, 0.36, 0.15);
    const calfGeo = new THREE.BoxGeometry(0.115, 0.36, 0.12);
    const shoeGeo =
      app.shoeStyle === 'flipflops'
        ? new THREE.BoxGeometry(0.13, 0.06, 0.24)
        : new THREE.BoxGeometry(0.135, 0.10, 0.25);
    this.disposables.push(thighGeo, calfGeo, shoeGeo);

    const buildLeg = (grp: THREE.Group, x: number) => {
      grp.position.set(x, 0.80, 0);
      const thigh = new THREE.Mesh(thighGeo, app.bottomStyle === 'shorts' ? this.shortsMat : this.shortsMat);
      thigh.position.y = -0.18;
      const calf = new THREE.Mesh(
        calfGeo,
        app.bottomStyle === 'shorts' ? sockMat : this.shortsMat
      );
      calf.position.y = -0.50;
      const shoe = new THREE.Mesh(shoeGeo, shoeMat);
      shoe.position.set(0, -0.74, 0.05);
      shoe.castShadow = highPoly;
      grp.add(thigh, calf, shoe);
      this.bodyPivot.add(grp);
    };

    buildLeg(this.legL, -0.115);
    buildLeg(this.legR, 0.115);
  }

  /** Sync pose, interpolation, face animation, and sweat/dirt tint from simulation state. */
  syncFromSim(
    p: PlayerSimState,
    alpha: number,
    ballX: number,
    ballZ: number,
    isActiveHuman: boolean,
    time: number
  ): void {
    const ix = p.prevX + (p.x - p.prevX) * alpha;
    const iy = p.prevY + (p.y - p.prevY) * alpha;
    const iz = p.prevZ + (p.z - p.prevZ) * alpha;
    this.root.position.set(ix, iy, iz);

    const yaw = Math.atan2(p.facingX, p.facingZ);
    this.root.rotation.y = yaw;

    // Ground ring & arrow
    this.ringMesh.visible = isActiveHuman;
    this.badgeMesh.visible = isActiveHuman;
    if (isActiveHuman) {
      const pulse = 1 + Math.sin(time * 7) * 0.06;
      this.ringMesh.scale.set(pulse, pulse, 1);
      this.badgeMesh.position.y = (2.06 + Math.sin(time * 6) * 0.07) * p.data.appearance.heightScale;
    }

    // Progressive knee dirt / sweat darkening mask (cheap color lerp!)
    this.torsoMat.color.copy(this.baseShirtColor).lerp(this.dirtTint, p.dirt * 0.35 + p.sweat * 0.12);
    this.skinMat.color.copy(this.baseSkinColor).multiplyScalar(1 - p.sweat * 0.09);

    // Blink & shout mouth
    const blinking = p.blinkTimer < 0;
    this.eyeL.scale.y = blinking ? 0.15 : 1;
    this.eyeR.scale.y = blinking ? 0.15 : 1;
    this.mouth.scale.y = p.shoutTimer > 0 || p.state === 'celebrate' ? 2.6 : 0.8;

    // Subtle head look-at ball angle clamped naturally
    const toBallYaw = Math.atan2(ballX - ix, ballZ - iz) - yaw;
    const clampedHeadYaw = Math.max(-0.55, Math.min(0.55, Math.sin(toBallYaw) * 0.8));
    this.headGroup.rotation.y = clampedHeadYaw;

    // Reset base pivot
    this.bodyPivot.rotation.set(0, 0, -p.lean);
    this.bodyPivot.position.set(0, 0, 0);
    this.torso.rotation.set(0, 0, 0);

    const spd = Math.hypot(p.vx, p.vz);
    const ph = p.animPhase;

    switch (p.state) {
      case 'slide': {
        this.bodyPivot.rotation.x = -1.18;
        this.bodyPivot.position.y = 0.24;
        this.legR.rotation.x = 0.25;
        this.legL.rotation.x = -0.85;
        this.armL.rotation.x = -0.6;
        this.armR.rotation.x = 0.5;
        break;
      }
      case 'fall': {
        this.bodyPivot.rotation.x = 1.45;
        this.bodyPivot.position.y = 0.18;
        this.armL.rotation.z = -0.9;
        this.armR.rotation.z = 0.9;
        break;
      }
      case 'dive': {
        this.bodyPivot.rotation.z = -p.diveSide * 1.32;
        this.bodyPivot.position.y = p.diveHigh ? 0.85 : 0.42;
        this.armL.rotation.x = -2.4;
        this.armR.rotation.x = -2.4;
        this.legL.rotation.x = 0.2;
        this.legR.rotation.x = -0.2;
        break;
      }
      case 'kick': {
        this.torso.rotation.x = -0.14;
        this.legR.rotation.x = Math.sin(p.stateTimer * 22) > 0 ? -0.95 : 0.65;
        this.legL.rotation.x = 0.2;
        this.armL.rotation.x = 0.6;
        this.armR.rotation.x = -0.5;
        break;
      }
      case 'skill': {
        this.bodyPivot.rotation.y = Math.sin(p.stateTimer * 18) * 1.4;
        this.legL.rotation.x = Math.sin(ph * 2.5) * 0.65;
        this.legR.rotation.x = -Math.sin(ph * 2.5) * 0.65;
        this.armL.rotation.z = -0.4;
        this.armR.rotation.z = 0.4;
        break;
      }
      case 'celebrate': {
        if (p.celebration === 'knee_slide') {
          this.bodyPivot.rotation.x = -0.25;
          this.bodyPivot.position.y = -0.25;
          this.armL.rotation.z = -1.2;
          this.armR.rotation.z = 1.2;
          this.legL.rotation.x = 0.9;
          this.legR.rotation.x = 0.9;
        } else if (p.celebration === 'airplane') {
          this.torso.rotation.x = 0.22;
          this.armL.rotation.z = -1.45;
          this.armR.rotation.z = 1.45;
          this.legL.rotation.x = Math.sin(ph) * 0.55;
          this.legR.rotation.x = -Math.sin(ph) * 0.55;
        } else if (p.celebration === 'sujud') {
          this.bodyPivot.rotation.x = 1.25;
          this.bodyPivot.position.y = 0.14;
          this.armL.rotation.x = -0.8;
          this.armR.rotation.x = -0.8;
        } else {
          // Fist pump / jump spin
          this.bodyPivot.position.y = Math.abs(Math.sin(ph * 1.4)) * 0.42;
          this.armR.rotation.x = -2.6 + Math.sin(ph * 3) * 0.35;
          this.armL.rotation.x = -1.8;
        }
        break;
      }
      case 'argue': {
        this.armL.rotation.x = -1.2 + Math.sin(ph * 3.5) * 0.4;
        this.armR.rotation.x = -1.2 - Math.sin(ph * 3.5) * 0.4;
        this.armL.rotation.z = -0.5;
        this.armR.rotation.z = 0.5;
        this.headGroup.rotation.y = Math.sin(ph * 4.2) * 0.45;
        break;
      }
      case 'tackle': {
        this.torso.rotation.x = 0.38;
        this.legR.rotation.x = -0.85;
        this.legL.rotation.x = 0.42;
        break;
      }
      default: {
        // Locomotion blend tree (idle -> walk -> jog -> sprint)
        const moveAmp = Math.min(1, spd / 6.5);
        this.torso.rotation.x = moveAmp * 0.18;
        if (spd < 0.25) {
          // Breathing idle / GK ready stance
          const isGk = p.slot === 0;
          const breath = Math.sin(time * 2.8 + p.index) * 0.03;
          this.torso.position.y = (isGk ? 0.80 : 0.86) + breath;
          this.legL.rotation.x = isGk ? 0.18 : 0;
          this.legR.rotation.x = isGk ? -0.18 : 0;
          this.armL.rotation.x = isGk ? -0.55 : breath;
          this.armR.rotation.x = isGk ? -0.55 : -breath;
          this.armL.rotation.z = isGk ? -0.45 : -0.06;
          this.armR.rotation.z = isGk ? 0.45 : 0.06;
        } else {
          const swing = Math.sin(ph) * (0.28 + moveAmp * 0.62);
          this.torso.position.y = 0.86 + Math.abs(Math.cos(ph)) * 0.055 * moveAmp;
          this.legL.rotation.x = swing;
          this.legR.rotation.x = -swing;
          this.armL.rotation.x = -swing * 0.85;
          this.armR.rotation.x = swing * 0.85;
          this.armL.rotation.z = -0.08;
          this.armR.rotation.z = 0.08;
        }
        break;
      }
    }
  }

  dispose(): void {
    for (const d of this.disposables) d.dispose();
  }
}
