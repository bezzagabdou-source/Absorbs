import * as THREE from 'three';
import { Rig } from './Skeleton.js';
import { Locomotion } from './Locomotion.js';
import { TEAMS } from './config.js';
import { clamp } from './utils.js';

function makeLabel(player, team) {
  const canvas = document.createElement('canvas');
  canvas.width = 256;
  canvas.height = 80;
  const context = canvas.getContext('2d');
  context.fillStyle = 'rgba(5, 18, 14, .82)';
  context.beginPath();
  context.roundRect(8, 8, 240, 62, 22);
  context.fill();
  context.strokeStyle = team.color;
  context.lineWidth = 4;
  context.stroke();
  context.fillStyle = '#ffffff';
  context.font = '700 30px Cairo, Arial';
  context.textAlign = 'center';
  context.textBaseline = 'middle';
  context.fillText(`${player.number}  ${player.name}`, 128, 40);
  const texture = new THREE.CanvasTexture(canvas);
  texture.colorSpace = THREE.SRGBColorSpace;
  const sprite = new THREE.Sprite(new THREE.SpriteMaterial({ map: texture, transparent: true, depthTest: false }));
  sprite.scale.set(1.65, 0.52, 1);
  sprite.position.y = 2.12;
  sprite.renderOrder = 20;
  return sprite;
}

/** Connects a fixed-step Player entity to its real skinned model and mixer. */
export class PlayerView {
  constructor(player, library, scene) {
    this.player = player;
    this.root = new THREE.Group();
    this.root.name = `player-${player.id}`;
    this.visual = new THREE.Group();
    this.root.add(this.visual);
    this.model = library.createPlayerModel(player.team, player.role);
    this.visual.add(this.model);
    this.visual.scale.set(player.bulk, player.height / 1.75, player.bulk);
    this.rig = new Rig(this.model);
    this.locomotion = new Locomotion(this.rig, library.clips);
    this.team = TEAMS[player.team];
    this.label = makeLabel(player, this.team);
    this.root.add(this.label);

    this.ring = new THREE.Mesh(
      new THREE.RingGeometry(0.43, 0.53, 32),
      new THREE.MeshBasicMaterial({ color: 0xf7d774, transparent: true, opacity: 0.9, side: THREE.DoubleSide, depthWrite: false }),
    );
    this.ring.rotation.x = -Math.PI / 2;
    this.ring.position.y = 0.018;
    this.root.add(this.ring);
    scene.add(this.root);
    this.frame = 0;
    this.spinAngle = 0;
  }

  update(dt, ball, controlled, quality, ragdollPose) {
    this.frame += 1;
    const p = this.player;
    this.root.position.set(p.position.x, (p.diveHeight || 0) + ragdollPose.lift, p.position.z);
    this.root.rotation.y = p.facing;
    this.visual.rotation.z = ragdollPose.tilt;
    this.visual.rotation.x = 0;
    this.visual.position.y = 0;
    this.spinAngle = 0;

    const action = p.action;
    if (action?.type === 'dive') {
      const phase = clamp(action.time / action.duration, 0, 1);
      this.visual.rotation.z += Math.sin(phase * Math.PI) * 1.12 * (action.direction || 1);
    }
    if (action?.type === 'tackle') {
      const phase = clamp(action.time / action.duration, 0, 1);
      this.visual.rotation.x = -Math.sin(phase * Math.PI) * 0.48;
      this.visual.position.y = -Math.sin(phase * Math.PI) * 0.28;
    }
    if (action?.type === 'celebration') {
      const id = action.celebration || 'spin';
      const phase = clamp(action.time / action.duration, 0, 1);
      const wave = Math.sin(phase * Math.PI);
      if (id === 'spin') {
        this.spinAngle = phase * Math.PI * 2;
        this.visual.position.y = Math.sin(phase * Math.PI) * 0.82;
      } else if (id === 'slide') {
        this.visual.rotation.x = -wave * 0.88;
        this.visual.position.y = -wave * 0.52;
      } else if (id === 'plane') {
        this.visual.position.y = wave * 0.18;
        this.visual.rotation.x = -wave * 0.15;
      } else if (id === 'dance') {
        this.visual.position.y = Math.abs(Math.sin(action.time * 4.5)) * 0.14;
        this.spinAngle = Math.sin(action.time * 2.2) * 0.35;
      } else if (id === 'sujood') {
        this.visual.rotation.x = wave * 0.32;
        this.visual.position.y = -wave * 0.46;
      } else if (id === 'crowd') {
        this.visual.position.y = Math.abs(Math.sin(action.time * 5.2)) * 0.38;
      } else if (id === 'cradle') {
        this.visual.rotation.z = Math.sin(action.time * 3.2) * 0.055;
      } else if (id === 'windmill') {
        this.visual.position.y = Math.abs(Math.sin(action.time * 7)) * 0.09;
        this.spinAngle = Math.sin(action.time * 2.4) * 0.18;
      } else if (id === 'corner' || id === 'message' || id === 'lens') {
        this.visual.position.y = Math.sin(phase * Math.PI * 2) * 0.025;
      } else if (id === 'anger') {
        this.visual.position.y = Math.abs(Math.sin(action.time * 7)) * 0.08;
      }
    }
    this.visual.rotation.y = this.spinAngle;

    const stride = quality.animationStride || 1;
    if (this.frame % stride === 0 || controlled) {
      this.locomotion.update(dt * stride, p, ball, controlled || stride === 1);
    }
    this.ring.visible = controlled;
    if (controlled) {
      const pulse = 1 + Math.sin(performance.now() * 0.006) * 0.07;
      this.ring.scale.setScalar(pulse);
      this.ring.material.opacity = 0.72 + Math.sin(performance.now() * 0.006) * 0.18;
    }
    this.label.visible = controlled || quality.animationStride === 1;
    this.label.position.y = 2.12 + (p.diveHeight || 0) * 0.25;
  }

  setShadows(enabled) {
    this.model.traverse((object) => {
      if (object.isMesh) {
        object.castShadow = enabled;
        object.receiveShadow = enabled;
      }
    });
    this.ring.visible = false;
  }

  dispose(scene) {
    scene.remove(this.root);
    this.locomotion.mixer.stopAllAction();
    this.ring.geometry.dispose();
    this.ring.material.dispose();
    this.label.material.map?.dispose();
    this.label.material.dispose();
  }
}
