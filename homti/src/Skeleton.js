import * as THREE from 'three';
import { clamp, angleDelta } from './utils.js';
import { ROCKETBOX_LOGICAL_BONES, ROCKETBOX_LOGICAL_AXES, ROCKETBOX_UNSUPPORTED_LOGICAL_BONES } from './RocketboxCharacter.js';

const _euler = new THREE.Euler();
const _quaternion = new THREE.Quaternion();
const _parentQuaternion = new THREE.Quaternion();
const _worldQuaternion = new THREE.Quaternion();
const _v1 = new THREE.Vector3();
const _v2 = new THREE.Vector3();
const _v3 = new THREE.Vector3();
const _axis = new THREE.Quaternion();
const _axisInverse = new THREE.Quaternion();
const _axisDelta = new THREE.Quaternion();

// Additive poses are clamped around the real animation pose. Kenney's own clips
// already contain valid keyframes; we never overwrite their skin weights.
export const JOINT_LIMITS = Object.freeze({
  LeftLeg: { x: [-2.25, 0.18], y: [-0.12, 0.12], z: [-0.12, 0.12] },
  RightLeg: { x: [-2.25, 0.18], y: [-0.12, 0.12], z: [-0.12, 0.12] },
  LeftForeArm: { x: [-2.35, 0.12], y: [-0.15, 0.15], z: [-0.15, 0.15] },
  RightForeArm: { x: [-2.35, 0.12], y: [-0.15, 0.15], z: [-0.15, 0.15] },
  Neck: { x: [-0.48, 0.55], y: [-0.72, 0.72], z: [-0.35, 0.35] },
  Head: { x: [-0.55, 0.62], y: [-0.82, 0.82], z: [-0.38, 0.38] },
  Default: { x: [-2.7, 2.7], y: [-2.7, 2.7], z: [-2.7, 2.7] },
});

/** Wrapper around the imported humanoid skeleton and its logical joint profile. */
export class Rig {
  constructor(model) {
    this.model = model;
    this.profile = model.userData.characterProfile === 'rocketbox' ? 'rocketbox' : 'kenney';
    this.bones = new Map();
    this.logicalBones = new Map();
    this.logicalAxes = new Map();
    this.unsupportedLogicalBones = this.profile === 'rocketbox' ? Object.keys(ROCKETBOX_UNSUPPORTED_LOGICAL_BONES) : [];
    this.animatedPose = new Map();
    model.traverse((object) => {
      if (object.isBone) this.bones.set(object.name, object);
    });
    if (this.profile === 'rocketbox') {
      for (const [logical, native] of Object.entries(ROCKETBOX_LOGICAL_BONES)) {
        const bone = this.bones.get(native);
        if (bone) this.logicalBones.set(logical, bone);
        if (ROCKETBOX_LOGICAL_AXES[logical]) this.logicalAxes.set(logical, new THREE.Quaternion(...ROCKETBOX_LOGICAL_AXES[logical]).normalize());
      }
    }
    this.captureAnimatedPose();
  }

  get(name) {
    return this.logicalBones.get(name) || this.bones.get(name) || null;
  }

  captureAnimatedPose() {
    for (const [name, bone] of this.bones) {
      const pose = this.animatedPose.get(name) || { quaternion: new THREE.Quaternion(), position: new THREE.Vector3(), scale: new THREE.Vector3() };
      pose.quaternion.copy(bone.quaternion);
      pose.position.copy(bone.position);
      pose.scale.copy(bone.scale);
      this.animatedPose.set(name, pose);
    }
  }

  restoreAnimatedPose() {
    for (const [name, bone] of this.bones) {
      const pose = this.animatedPose.get(name);
      if (!pose) continue;
      bone.quaternion.copy(pose.quaternion);
      bone.position.copy(pose.position);
      bone.scale.copy(pose.scale);
    }
  }

  additive(name, x = 0, y = 0, z = 0) {
    const bone = this.get(name);
    if (!bone) return;
    const limits = JOINT_LIMITS[name] || JOINT_LIMITS.Default;
    _euler.set(
      clamp(x, limits.x[0], limits.x[1]),
      clamp(y, limits.y[0], limits.y[1]),
      clamp(z, limits.z[0], limits.z[1]),
      'XYZ',
    );
    _quaternion.setFromEuler(_euler);
    const axis = this.logicalAxes.get(name);
    if (axis) {
      _axis.copy(axis); _axisInverse.copy(axis).invert();
      _axisDelta.copy(_axis).multiply(_quaternion).multiply(_axisInverse).normalize();
      bone.quaternion.multiply(_axisDelta).normalize();
    } else bone.quaternion.multiply(_quaternion);
  }

  lookAtBall(ballPosition, playerPosition, facing, strength = 1) {
    const dx = ballPosition.x - playerPosition.x;
    const dz = ballPosition.z - playerPosition.z;
    const horizontal = Math.hypot(dx, dz);
    if (horizontal > 14) return;
    const worldYaw = Math.atan2(dx, dz);
    const localYaw = clamp(angleDelta(facing, worldYaw), -0.9, 0.9) * strength;
    const pitch = clamp(Math.atan2(ballPosition.y - 1.45, Math.max(0.5, horizontal)), -0.5, 0.5) * strength;
    if (this.profile === 'rocketbox') {
      // Bip01_Neck also parents both clavicles. Use the head alone for the
      // combined look instead of aliasing Neck and Head to the same bone.
      this.additive('Head', -pitch * 0.57, localYaw * 0.80, 0);
      return;
    }
    this.additive('Neck', -pitch * 0.22, localYaw * 0.32, 0);
    this.additive('Head', -pitch * 0.35, localYaw * 0.48, 0);
  }

  footWorldPosition(side, target = new THREE.Vector3()) {
    const foot = this.get(`${side}Foot`);
    if (!foot) return target.set(0, 0, 0);
    this.model.updateWorldMatrix(true, false);
    return foot.getWorldPosition(target);
  }

  /**
   * Analytic two-bone leg IK. Targets are world-space. A pole vector keeps the
   * knee pointing forward; reach is clamped to prevent hyperextension.
   */
  solveLegIK(side, targetWorld, poleWorld) {
    const upper = this.get(`${side}UpLeg`);
    const lower = this.get(`${side}Leg`);
    const foot = this.get(`${side}Foot`);
    if (!upper || !lower || !foot || !upper.parent) return false;
    this.model.updateWorldMatrix(true, true);
    const root = upper.getWorldPosition(new THREE.Vector3());
    const middle = lower.getWorldPosition(new THREE.Vector3());
    const end = foot.getWorldPosition(new THREE.Vector3());
    const l1 = root.distanceTo(middle);
    const l2 = middle.distanceTo(end);
    if (l1 < 0.0001 || l2 < 0.0001) return false;
    const toTarget = _v1.copy(targetWorld).sub(root);
    let distance = toTarget.length();
    if (distance < 0.0001) return false;
    distance = clamp(distance, Math.abs(l1 - l2) + 0.001, l1 + l2 - 0.001);
    const direction = toTarget.normalize();
    const pole = _v2.copy(poleWorld).sub(root).normalize();
    const axis = _v3.crossVectors(direction, pole);
    if (axis.lengthSq() < 0.0001) axis.set(1, 0, 0);
    axis.normalize();
    const cosA = clamp((l1 * l1 + distance * distance - l2 * l2) / (2 * l1 * distance), -1, 1);
    const upperDirection = direction.clone().applyAxisAngle(axis, Math.acos(cosA)).normalize();
    const currentUpper = middle.clone().sub(root).normalize();
    this._rotateWorld(upper, new THREE.Quaternion().setFromUnitVectors(currentUpper, upperDirection));
    this.model.updateWorldMatrix(true, true);

    const newMiddle = lower.getWorldPosition(new THREE.Vector3());
    const newEnd = foot.getWorldPosition(new THREE.Vector3());
    const clampedTarget = root.clone().addScaledVector(direction, distance);
    const currentLower = newEnd.sub(newMiddle).normalize();
    const desiredLower = clampedTarget.sub(newMiddle).normalize();
    this._rotateWorld(lower, new THREE.Quaternion().setFromUnitVectors(currentLower, desiredLower));
    this.model.updateWorldMatrix(true, true);
    return true;
  }

  _rotateWorld(bone, worldDelta) {
    bone.parent.getWorldQuaternion(_parentQuaternion);
    bone.getWorldQuaternion(_worldQuaternion);
    // local' = parent^-1 * worldDelta * parent * local
    _quaternion.copy(_parentQuaternion).invert().multiply(worldDelta).multiply(_parentQuaternion);
    bone.quaternion.premultiply(_quaternion);
    bone.updateWorldMatrix(true, false);
  }

  diagnostics() {
    return {
      profile: this.profile,
      boneCount: this.bones.size,
      bones: [...this.bones.keys()],
      logicalBones: Object.fromEntries([...this.logicalBones].map(([name, bone]) => [name, bone.name])),
      unsupportedLogicalBones: [...this.unsupportedLogicalBones],
      duplicateLogicalBones: [...this.logicalBones.values()].map((bone) => bone.name)
        .filter((name, index, names) => names.indexOf(name) !== index),
      hasSkinnedMesh: (() => { let found = false; this.model.traverse((o) => { if (o.isSkinnedMesh) found = true; }); return found; })(),
    };
  }
}
