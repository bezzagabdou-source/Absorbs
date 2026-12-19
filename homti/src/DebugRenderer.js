import * as THREE from 'three';
import { DRIBBLING, FIELD } from './config.js';

const MAX_VERTICES = 12000;
const PATH_POINTS = 25;
const LABEL_INTERVAL = 0.1;
const _color = new THREE.Color();

/** Pooled 3D tactical/debug lines; no per-frame geometry or material allocation. */
export class DebugRenderer {
  constructor(scene, match) {
    this.match = match;
    this.enabled = false;
    this.root = new THREE.Group();
    this.root.name = 'HOMTI-tactical-debug';
    this.root.visible = false;
    this.positions = new Float32Array(MAX_VERTICES * 3);
    this.colors = new Float32Array(MAX_VERTICES * 3);
    this.geometry = new THREE.BufferGeometry();
    this.geometry.setAttribute('position', new THREE.BufferAttribute(this.positions, 3).setUsage(THREE.DynamicDrawUsage));
    this.geometry.setAttribute('color', new THREE.BufferAttribute(this.colors, 3).setUsage(THREE.DynamicDrawUsage));
    this.geometry.setDrawRange(0, 0);
    this.lines = new THREE.LineSegments(this.geometry, new THREE.LineBasicMaterial({
      vertexColors: true, transparent: true, opacity: 0.92, depthTest: false, depthWrite: false,
    }));
    this.lines.frustumCulled = false;
    this.lines.renderOrder = 80;
    this.root.add(this.lines);
    this.count = 0;
    this.labelTimer = LABEL_INTERVAL;
    this.controlLabel = this._makeLabel();
    this.root.add(this.controlLabel.sprite);
    this.keeperLabels = [];
    this.keeperLabel = null;
    this.pathPoints = Array.from({ length: PATH_POINTS }, () => new THREE.Vector3());
    this._ensureKeeperLabels(match);
    scene.add(this.root);
  }

  _makeLabel() {
    const canvas = document.createElement('canvas');
    canvas.width = 512; canvas.height = 112;
    const texture = new THREE.CanvasTexture(canvas);
    texture.colorSpace = THREE.SRGBColorSpace;
    const sprite = new THREE.Sprite(new THREE.SpriteMaterial({ map: texture, transparent: true, depthTest: false, depthWrite: false }));
    sprite.scale.set(3.8, 0.83, 1);
    sprite.renderOrder = 81;
    sprite.visible = false;
    return { canvas, context: canvas.getContext('2d'), texture, sprite, text: '', playerId: null, decision: null };
  }

  _ensureKeeperLabels(match) {
    const count = match.players.reduce((total, player) => total + (player.role === 'GK' ? 1 : 0), 0);
    while (this.keeperLabels.length < count) {
      const label = this._makeLabel();
      this.keeperLabels.push(label);
      this.root.add(label.sprite);
    }
    for (let index = count; index < this.keeperLabels.length; index += 1) this.keeperLabels[index].sprite.visible = false;
    this.keeperLabel = this.keeperLabels[0] || null;
  }

  setVisible(value) {
    this.enabled = Boolean(value);
    this.root.visible = this.enabled;
    if (!this.enabled) {
      this.controlLabel.sprite.visible = false;
      for (const label of this.keeperLabels) label.sprite.visible = false;
    }
  }

  toggle() { this.setVisible(!this.enabled); return this.enabled; }

  _vertex(x, y, z, color) {
    if (this.count >= MAX_VERTICES) return;
    const index = this.count * 3;
    this.positions[index] = x; this.positions[index + 1] = y; this.positions[index + 2] = z;
    _color.set(color);
    this.colors[index] = _color.r; this.colors[index + 1] = _color.g; this.colors[index + 2] = _color.b;
    this.count += 1;
  }

  _line(a, b, color) {
    this._vertex(a.x, a.y, a.z, color);
    this._vertex(b.x, b.y, b.z, color);
  }

  _circle(center, radius, color, y = 0.035, segments = 32) {
    let previousX = center.x + radius;
    let previousZ = center.z;
    for (let index = 1; index <= segments; index += 1) {
      const angle = index / segments * Math.PI * 2;
      const x = center.x + Math.cos(angle) * radius;
      const z = center.z + Math.sin(angle) * radius;
      this._vertex(previousX, y, previousZ, color);
      this._vertex(x, y, z, color);
      previousX = x; previousZ = z;
    }
  }

  _setLabel(label, text, position, visible = true, updateText = true) {
    if (!label) return;
    label.sprite.visible = visible;
    if (!visible) return;
    label.sprite.position.set(position.x, position.y, position.z);
    if (!updateText || label.text === text) return;
    label.text = text;
    const ctx = label.context;
    ctx.clearRect(0, 0, 512, 112);
    ctx.fillStyle = 'rgba(4,18,13,.88)';
    ctx.fillRect(4, 4, 504, 104);
    ctx.strokeStyle = '#f4c542'; ctx.lineWidth = 3; ctx.strokeRect(4, 4, 504, 104);
    ctx.fillStyle = '#f7f5ed'; ctx.font = '600 25px Arial, sans-serif';
    ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
    const lines = String(text).split('\n');
    lines.slice(0, 3).forEach((line, index) => ctx.fillText(line, 256, 34 + index * 30, 480));
    label.texture.needsUpdate = true;
  }

  update(match, dt = 1 / 60) {
    if (!this.enabled) return;
    this.match = match;
    this._ensureKeeperLabels(match);
    this.count = 0;
    this.labelTimer += dt;
    const updateLabels = this.labelTimer >= LABEL_INTERVAL;
    if (updateLabels) this.labelTimer = 0;
    const ball = match.ball;
    const owner = match.ballOwner || match.controlledPlayer;
    // Player zones and formation/steering anchors.
    for (const player of match.players) {
      if (player.role === 'GK') continue;
      const color = player.team === 0 ? 0x19d47c : 0xf04b52;
      const radius = player.role === 'DEF' ? 1.5 : player.role === 'MID' ? 1.9 : 2.3;
      this._circle(player.position, radius, color, 0.028, 20);
      if (player.desired.lengthSq() > 0.01) {
        const target = { x: player.position.x + player.desired.x * 0.42, y: 0.08, z: player.position.z + player.desired.z * 0.42 };
        this._line({ x: player.position.x, y: 0.08, z: player.position.z }, target, color);
      }
    }
    if (owner) {
      const forward = { x: Math.sin(owner.facing), z: Math.cos(owner.facing) };
      const right = { x: Math.cos(owner.facing), z: -Math.sin(owner.facing) };
      const footSide = owner.action?.foot === 'Left' || (!owner.action && owner.preferredFoot === 'Left') ? -1 : 1;
      const foot = {
        x: owner.position.x + forward.x * 0.43 + right.x * footSide * 0.16,
        y: 0.13,
        z: owner.position.z + forward.z * 0.43 + right.z * footSide * 0.16,
      };
      this._circle(owner.position, DRIBBLING.innerControlRadius, 0xf4c542, 0.04, 24);
      this._circle(owner.position, DRIBBLING.controlRadius, match.ballOwner ? 0x19d47c : 0xf4c542, 0.04, 40);
      this._line(foot, ball.position, match.ballOwner ? 0x19d47c : 0xf04b52);
      const distance = Math.hypot(foot.x - ball.position.x, foot.z - ball.position.z);
      this._setLabel(this.controlLabel,
        `${match.ballOwner ? 'POSSESSION' : 'LOOSE BALL'} · #${owner.id} T${owner.team}\nFOOT–BALL ${distance.toFixed(2)} m · ${owner.controlState || 'RECOVER'}`,
        { x: owner.position.x, y: 2.65, z: owner.position.z }, true, updateLabels);
      const passes = match.shooting.passOptions(owner, match).slice(0, 4);
      for (const option of passes) {
        this._line({ x: owner.position.x, y: 0.18, z: owner.position.z },
          { x: option.player.position.x, y: 0.18, z: option.player.position.z }, option.laneClear > 0.45 ? 0x19d47c : 0xf04b52);
      }
    } else this._setLabel(this.controlLabel, '', ball.position, false);

    // Predicted ball path uses the same native predictor as the keeper. The
    // optional target keeps this debug view from allocating 24 vectors/frame.
    let previous = this.pathPoints[0].copy(ball.position);
    for (let index = 1; index < PATH_POINTS; index += 1) {
      const point = ball.predict(index * 0.065, this.pathPoints[index]);
      this._line(previous, point, 0xf4c542);
      previous = point;
    }
    let keeperIndex = 0;
    for (const keeper of match.players) {
      if (keeper.role !== 'GK') continue;
      const label = this.keeperLabels[keeperIndex];
      const ownGoalZ = keeper.team === 0 ? -FIELD.halfLength : FIELD.halfLength;
      const intersection = ball.predictGoal(ownGoalZ, 1.8);
      // Show the current threat, not a stale save result after the ball has
      // gone out of approach. Save/contact results remain in match events.
      const decision = keeper.keeperState?.reachability || null;
      const target = intersection?.position || ball.position;
      this._line({ x: keeper.position.x, y: 1.1, z: keeper.position.z }, target, decision?.reachable ? 0x19d47c : 0xf4c542);
      this._circle({ x: 0, z: ownGoalZ }, FIELD.goalWidth / 2, 0xf4c542, 0.05, 24);
      const required = Number(decision?.requiredReach);
      const available = Number(decision?.availableReach);
      const reachText = decision && Number.isFinite(required) && Number.isFinite(available)
        ? `${decision.reachable ? 'REACHABLE' : 'BEATEN'} · reach ${required.toFixed(2)}/${available.toFixed(2)}`
        : 'READING TRAJECTORY';
      label.playerId = keeper.id;
      label.decision = decision;
      this._setLabel(label,
        `GK #${keeper.id} · ${keeper.keeperStance || 'READY'}\n${reachText}`,
        { x: keeper.position.x, y: 2.65, z: keeper.position.z },
        true, updateLabels);
      keeperIndex += 1;
    }
    for (let index = keeperIndex; index < this.keeperLabels.length; index += 1) this.keeperLabels[index].sprite.visible = false;
    this.geometry.setDrawRange(0, this.count);
    this.geometry.attributes.position.needsUpdate = true;
    this.geometry.attributes.color.needsUpdate = true;
  }

  diagnostics() {
    return {
      enabled: this.enabled,
      vertices: this.count,
      controlLabel: this.controlLabel.text,
      keeperLabel: this.keeperLabel?.text || '',
      keepers: this.keeperLabels.map((label) => ({
        playerId: label.playerId,
        text: label.text,
        reachability: label.decision ? {
          reachable: Boolean(label.decision.reachable),
          requiredReach: label.decision.requiredReach,
          availableReach: label.decision.availableReach,
        } : null,
      })),
    };
  }

  dispose(scene) {
    scene.remove(this.root);
    this.geometry.dispose(); this.lines.material.dispose();
    for (const label of [this.controlLabel, ...this.keeperLabels]) {
      label.texture.dispose(); label.sprite.material.dispose();
    }
    this.keeperLabels = [];
    this.keeperLabel = null;
  }
}
