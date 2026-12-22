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

let sharedContactShadow = null;
function contactShadowTexture() {
  if (sharedContactShadow) return sharedContactShadow;
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = 128;
  const context = canvas.getContext('2d');
  const gradient = context.createRadialGradient(64, 64, 5, 64, 64, 62);
  gradient.addColorStop(0, 'rgba(0,0,0,.72)');
  gradient.addColorStop(0.45, 'rgba(0,0,0,.38)');
  gradient.addColorStop(1, 'rgba(0,0,0,0)');
  context.fillStyle = gradient;
  context.fillRect(0, 0, 128, 128);
  sharedContactShadow = new THREE.CanvasTexture(canvas);
  return sharedContactShadow;
}

/** Connects a fixed-step Player entity to its real skinned model and mixer. */
export class PlayerView {
  constructor(player, library, scene) {
    this.player = player;
    this.root = new THREE.Group();
    this.root.name = `player-${player.id}`;
    this.visual = new THREE.Group();
    this.root.add(this.visual);
    this.model = library.createPlayerModel(player.team, player.role, player.number);
    this.visual.add(this.model);
    this.visual.scale.set(player.bulk, player.height / 1.75, player.bulk);
    this.rig = new Rig(this.model);
    this.locomotion = new Locomotion(this.rig, library.clips, library.locomotion);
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
    this.contactShadow = new THREE.Mesh(
      new THREE.PlaneGeometry(1.12, 1.42),
      new THREE.MeshBasicMaterial({
        color: 0x000000, map: contactShadowTexture(), transparent: true,
        opacity: 0.34, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -1,
      }),
    );
    this.contactShadow.rotation.x = -Math.PI / 2;
    this.contactShadow.position.y = 0.012;
    this.contactShadow.renderOrder = 1;
    this.root.add(this.contactShadow);
    scene.add(this.root);
    this.frame = 0;
    this.animationDt = 0;
    this.spinAngle = 0;
  }

  update(dt, ball, controlled, quality, ragdollPose, renderState = null, renderIndex = 0) {
    this.frame += 1;
    const p = this.player;
    const renderPlayer = renderState?.players?.[renderIndex];
    const renderPosition = renderPlayer?.position || p.position;
    const groundOffset = (p.diveHeight || 0) + ragdollPose.lift;
    this.root.position.set(renderPosition.x, (renderPlayer ? renderPosition.y : 0) + groundOffset, renderPosition.z);
    this.root.rotation.y = renderPlayer ? renderPlayer.facing : p.facing;
    this.visual.rotation.z = ragdollPose.tilt;
    this.visual.rotation.x = 0;
    this.visual.position.y = p.role === 'GK' && !p.action ? -Math.min(0.10, (p.readyCrouch || 0) * 0.16) : 0;
    this.contactShadow.position.y = 0.012 - groundOffset;
    this.contactShadow.material.opacity = 0.34 * clamp(1 - groundOffset * 0.65, 0.18, 1);
    this.contactShadow.scale.setScalar(1 + groundOffset * 0.18);
    this.ring.position.y = 0.018 - groundOffset;
    this.spinAngle = 0;

    const action = p.action;
    if (action?.type === 'dive') {
      const phase = clamp(action.time / action.duration, 0, 1);
      this.visual.rotation.z += action.bodyRoll ?? Math.sin(phase * Math.PI) * 1.12 * (action.direction || 1);
    }
    if (['shot', 'finesse', 'power', 'low', 'chip', 'cross', 'clearance'].includes(action?.type)) {
      const contact = Math.max(0, 1 - Math.abs(action.time - action.contactAt) / 0.07);
      const follow = clamp((action.time - action.contactAt) / Math.max(0.01, action.duration - action.contactAt), 0, 1);
      this.visual.rotation.x = -(action.bodyLean || 0.12) * contact + Math.sin(follow * Math.PI) * 0.08;
    }
    if (action?.type === 'feint') this.visual.rotation.z += action.bodyLean || 0;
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
    this.animationDt = Math.min(0.12, this.animationDt + dt);
    const contact = p.animationContact || p.contactPulse > 0;
    if (this.frame % stride === 0 || controlled || contact) {
      // Never throw away elapsed time on a contact frame: physics and the
      // visual striking foot then share the same contact window.
      const step = contact ? this.animationDt : (this.frame % stride === 0 || controlled ? dt * stride : 0);
      if (step > 0) this.locomotion.update(step, p, ball, controlled || stride === 1 || contact);
      this.animationDt = 0;
    }
    this.ring.visible = controlled;
    if (controlled) {
      const pulse = 1 + Math.sin(performance.now() * 0.006) * 0.07;
      this.ring.scale.setScalar(pulse);
      this.ring.material.opacity = 0.72 + Math.sin(performance.now() * 0.006) * 0.18;
    }
    this.label.visible = controlled || quality.animationStride === 1;
    this.label.position.y = 2.12 + ragdollPose.lift * 0.20;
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
    this.contactShadow.geometry.dispose();
    this.contactShadow.material.dispose();
    this.label.material.map?.dispose();
    this.label.material.dispose();
  }
}
