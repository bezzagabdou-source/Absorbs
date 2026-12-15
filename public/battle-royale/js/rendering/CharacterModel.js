import * as THREE from 'three';

/**
 * Procedural tactical humanoid character builder & hierarchical skeletal-style animator.
 * Includes proper proportions, ballistic helmet + visor, armored plate carrier vest,
 * tactical backpack, boots, knees, shoulder pads, camo palette variants, and weapon mount.
 * Supports: idle, walk, run, sprint, crouch, prone, jump, slide, climb, swim, aim, shoot,
 * reload, melee, hit-react, and ragdoll-lite death collapse.
 */
const _shared = {};
function geo(key, factory) {
  if (!_shared[key]) _shared[key] = factory();
  return _shared[key];
}

export class CharacterModel {
  constructor(palette, isSquadmate = false) {
    this.root = new THREE.Group();
    this.palette = palette;
    this.isSquadmate = isSquadmate;

    const uniformMat = new THREE.MeshStandardMaterial({ color: palette.uniform, roughness: 0.9, metalness: 0.0 });
    const gearMat = new THREE.MeshStandardMaterial({ color: palette.gear, roughness: 0.72, metalness: 0.25 });
    const helmetMat = new THREE.MeshStandardMaterial({ color: palette.helmet, roughness: 0.58, metalness: 0.35 });
    const skinMat = new THREE.MeshStandardMaterial({ color: 0xc99c7b, roughness: 0.78 });
    const bootMat = new THREE.MeshStandardMaterial({ color: 0x1e1d1b, roughness: 0.8 });

    // Pelvis / hip root (animated vertically for crouch/prone/slide/death)
    this.pelvis = new THREE.Group();
    this.pelvis.position.y = 0.94;
    this.root.add(this.pelvis);

    const hipMesh = new THREE.Mesh(geo('hip', () => new THREE.BoxGeometry(0.32, 0.16, 0.22)), gearMat);
    hipMesh.castShadow = true;
    this.pelvis.add(hipMesh);

    // Torso / chest + armored plate carrier vest + backpack
    this.torso = new THREE.Group();
    this.torso.position.y = 0.12;
    this.pelvis.add(this.torso);

    const chest = new THREE.Mesh(geo('chest', () => new THREE.BoxGeometry(0.38, 0.46, 0.24)), uniformMat);
    chest.position.y = 0.26;
    chest.castShadow = true;
    this.torso.add(chest);

    const vest = new THREE.Mesh(geo('vest', () => new THREE.BoxGeometry(0.41, 0.38, 0.28)), gearMat);
    vest.position.y = 0.26;
    vest.castShadow = true;
    this.torso.add(vest);

    const backpack = new THREE.Mesh(geo('pack', () => new THREE.BoxGeometry(0.28, 0.34, 0.15)), gearMat);
    backpack.position.set(0, 0.28, -0.2);
    backpack.castShadow = true;
    this.torso.add(backpack);

    // Head + ballistic helmet + tactical visor
    this.head = new THREE.Group();
    this.head.position.y = 0.56;
    this.torso.add(this.head);

    const skull = new THREE.Mesh(geo('head', () => new THREE.SphereGeometry(0.115, 10, 8)), skinMat);
    skull.position.y = 0.08;
    skull.castShadow = true;
    this.head.add(skull);

    const helmet = new THREE.Mesh(geo('helmet', () => new THREE.SphereGeometry(0.132, 10, 8, 0, Math.PI * 2, 0, Math.PI * 0.6)), helmetMat);
    helmet.position.y = 0.1;
    helmet.castShadow = true;
    this.head.add(helmet);

    const visor = new THREE.Mesh(geo('visor', () => new THREE.BoxGeometry(0.18, 0.055, 0.08)), new THREE.MeshStandardMaterial({ color: 0x16222c, roughness: 0.2, metalness: 0.85 }));
    visor.position.set(0, 0.095, 0.1);
    this.head.add(visor);

    // Friendly squadmate floating diamond chevron
    if (isSquadmate) {
      const marker = new THREE.Mesh(
        geo('squadMarker', () => new THREE.OctahedronGeometry(0.11, 0)),
        new THREE.MeshBasicMaterial({ color: 0x38d399 })
      );
      marker.position.y = 0.45;
      this.head.add(marker);
    }

    // Arms (hierarchical upper + forearm pivots)
    const armUpperGeo = geo('armU', () => new THREE.CapsuleGeometry(0.055, 0.22, 4, 6));
    const armLowerGeo = geo('armL', () => new THREE.CapsuleGeometry(0.048, 0.2, 4, 6));

    this.leftArm = new THREE.Group();
    this.leftArm.position.set(-0.26, 0.44, 0);
    const lU = new THREE.Mesh(armUpperGeo, uniformMat); lU.position.y = -0.14; lU.castShadow = true;
    this.leftArm.add(lU);
    const lL = new THREE.Mesh(armLowerGeo, gearMat); lL.position.set(0, -0.34, 0.06); lL.rotation.x = -0.4;
    this.leftArm.add(lL);
    this.torso.add(this.leftArm);

    this.rightArm = new THREE.Group();
    this.rightArm.position.set(0.26, 0.44, 0);
    const rU = new THREE.Mesh(armUpperGeo, uniformMat); rU.position.y = -0.14; rU.castShadow = true;
    this.rightArm.add(rU);
    const rL = new THREE.Mesh(armLowerGeo, gearMat); rL.position.set(0, -0.34, 0.06); rL.rotation.x = -0.4;
    this.rightArm.add(rL);
    this.torso.add(this.rightArm);

    // Weapon mount anchored to right hand
    this.weaponMount = new THREE.Group();
    this.weaponMount.position.set(0.02, -0.26, 0.26);
    this.weaponMount.rotation.y = Math.PI; // Barrel faces forward (+Z in character local)
    this.rightArm.add(this.weaponMount);

    // Legs + tactical boots
    const legUpperGeo = geo('legU', () => new THREE.CapsuleGeometry(0.072, 0.3, 4, 6));
    const legLowerGeo = geo('legL', () => new THREE.CapsuleGeometry(0.062, 0.28, 4, 6));
    const bootGeo = geo('boot', () => new THREE.BoxGeometry(0.11, 0.1, 0.2));

    this.leftLeg = new THREE.Group();
    this.leftLeg.position.set(-0.1, -0.04, 0);
    const llU = new THREE.Mesh(legUpperGeo, uniformMat); llU.position.y = -0.22; llU.castShadow = true;
    this.leftLeg.add(llU);
    const llL = new THREE.Mesh(legLowerGeo, gearMat); llL.position.y = -0.58;
    this.leftLeg.add(llL);
    const lb = new THREE.Mesh(bootGeo, bootMat); lb.position.set(0, -0.82, 0.04);
    this.leftLeg.add(lb);
    this.pelvis.add(this.leftLeg);

    this.rightLeg = new THREE.Group();
    this.rightLeg.position.set(0.1, -0.04, 0);
    const rlU = new THREE.Mesh(legUpperGeo, uniformMat); rlU.position.y = -0.22; rlU.castShadow = true;
    this.rightLeg.add(rlU);
    const rlL = new THREE.Mesh(legLowerGeo, gearMat); rlL.position.y = -0.58;
    this.rightLeg.add(rlL);
    const rb = new THREE.Mesh(bootGeo, bootMat); rb.position.set(0, -0.82, 0.04);
    this.rightLeg.add(rb);
    this.pelvis.add(this.rightLeg);

    // Simple parachute canopy shown during aerial drop
    this.chute = new THREE.Mesh(
      geo('chute', () => new THREE.SphereGeometry(2.6, 12, 6, 0, Math.PI * 2, 0, Math.PI * 0.45)),
      new THREE.MeshStandardMaterial({ color: isSquadmate ? 0x2a88c8 : palette.accent, side: THREE.DoubleSide, roughness: 0.9 })
    );
    this.chute.position.y = 3.2;
    this.chute.visible = false;
    this.root.add(this.chute);

    // Animation state
    this.animPhase = Math.random() * 10;
    this.hitReact = 0;
    this.shootRecoil = 0;
    this.meleeSwing = 0;
    this.deadTimer = 0;
    this.ragdollDir = 1;
    this.currentWeaponMesh = null;
  }

  setWeaponMesh(mesh) {
    if (this.currentWeaponMesh) this.weaponMount.remove(this.currentWeaponMesh);
    this.currentWeaponMesh = mesh;
    if (mesh) {
      mesh.scale.setScalar(0.88);
      this.weaponMount.add(mesh);
    }
  }

  triggerHitReact() {
    this.hitReact = 1.0;
  }

  triggerShoot() {
    this.shootRecoil = 1.0;
  }

  triggerMelee() {
    this.meleeSwing = 1.0;
  }

  update(dt, state) {
    const speed = state.speed || 0;
    const alive = state.alive !== false;
    const stance = state.stance || 'stand';
    const aiming = !!state.aiming;
    const reloading = !!state.reloading;
    const grounded = state.grounded !== false;
    const swimming = !!state.swimming;
    const climbing = !!state.climbing;
    const parachute = !!state.parachute;

    this.chute.visible = parachute;

    if (!alive) {
      // Ragdoll-lite death collapse & settle onto ground
      this.deadTimer = Math.min(1.0, this.deadTimer + dt * 2.8);
      const ease = 1 - Math.pow(1 - this.deadTimer, 3);
      this.pelvis.position.y = THREE.MathUtils.lerp(0.94, 0.22, ease);
      this.torso.rotation.x = THREE.MathUtils.lerp(0, -1.45 * this.ragdollDir, ease);
      this.leftLeg.rotation.x = THREE.MathUtils.lerp(0, -0.3, ease);
      this.rightLeg.rotation.x = THREE.MathUtils.lerp(0, 0.25, ease);
      this.leftArm.rotation.x = THREE.MathUtils.lerp(0, -0.9, ease);
      this.rightArm.rotation.x = THREE.MathUtils.lerp(0, -0.6, ease);
      return;
    }

    this.deadTimer = 0;
    this.hitReact = Math.max(0, this.hitReact - dt * 6);
    this.shootRecoil = Math.max(0, this.shootRecoil - dt * 9);
    this.meleeSwing = Math.max(0, this.meleeSwing - dt * 4.5);

    const walkFreq = speed > 6.5 ? 12.5 : 8.5;
    this.animPhase += dt * (speed > 0.2 ? walkFreq : 2.1);

    // Base posture by stance
    if (stance === 'prone') {
      this.pelvis.position.y = 0.26;
      this.torso.rotation.x = 1.42;
      this.leftLeg.rotation.x = -1.4;
      this.rightLeg.rotation.x = -1.4;
    } else if (stance === 'slide') {
      this.pelvis.position.y = 0.52;
      this.torso.rotation.x = -0.42;
      this.leftLeg.rotation.x = 1.0;
      this.rightLeg.rotation.x = 0.35;
    } else if (stance === 'crouch') {
      this.pelvis.position.y = 0.66;
      this.torso.rotation.x = 0.2;
      const swing = speed > 0.2 ? Math.sin(this.animPhase) * 0.42 : 0;
      this.leftLeg.rotation.x = -0.48 + swing;
      this.rightLeg.rotation.x = -0.48 - swing;
    } else if (swimming) {
      this.pelvis.position.y = 0.52;
      this.torso.rotation.x = 0.95;
      this.leftLeg.rotation.x = Math.sin(this.animPhase * 1.4) * 0.45;
      this.rightLeg.rotation.x = -Math.sin(this.animPhase * 1.4) * 0.45;
    } else if (climbing) {
      this.pelvis.position.y = 0.94;
      this.torso.rotation.x = 0.1;
      this.leftLeg.rotation.x = Math.sin(this.animPhase) * 0.6;
      this.rightLeg.rotation.x = -Math.sin(this.animPhase) * 0.6;
    } else if (!grounded) {
      this.pelvis.position.y = 0.94;
      this.torso.rotation.x = 0.12;
      this.leftLeg.rotation.x = 0.35;
      this.rightLeg.rotation.x = -0.25;
    } else {
      const amp = Math.min(0.85, speed * 0.095);
      const bob = speed > 0.3 ? Math.abs(Math.cos(this.animPhase)) * 0.055 : Math.sin(this.animPhase) * 0.014;
      this.pelvis.position.y = 0.94 + bob;
      this.torso.rotation.x = (speed > 6.5 ? 0.18 : 0.04) - this.hitReact * 0.22;
      this.leftLeg.rotation.x = Math.sin(this.animPhase) * amp;
      this.rightLeg.rotation.x = -Math.sin(this.animPhase) * amp;
    }

    // Arms & weapon aim pose
    const aimPitch = aiming ? -1.35 : -0.95;
    if (reloading) {
      this.rightArm.rotation.x = -1.05 + Math.sin(this.animPhase * 2) * 0.22;
      this.leftArm.rotation.x = -1.15 - Math.sin(this.animPhase * 2) * 0.28;
    } else if (this.meleeSwing > 0) {
      this.rightArm.rotation.x = -1.4 + this.meleeSwing * 1.1;
      this.leftArm.rotation.x = -0.5;
    } else if (climbing) {
      this.leftArm.rotation.x = -2.2 + Math.sin(this.animPhase) * 0.45;
      this.rightArm.rotation.x = -2.2 - Math.sin(this.animPhase) * 0.45;
    } else {
      this.rightArm.rotation.x = aimPitch - this.shootRecoil * 0.18;
      this.leftArm.rotation.x = aiming ? -1.25 : -0.65 + (speed > 0.3 ? -Math.sin(this.animPhase) * 0.32 : 0);
    }

    // Hit-react twist
    this.head.rotation.x = (state.pitch || 0) * 0.55 - this.hitReact * 0.28;
    this.torso.rotation.z = this.hitReact * 0.12;
  }
}
