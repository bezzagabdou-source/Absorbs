import * as THREE from 'three';
import { clamp, damp } from './utils.js';

const _desired = new THREE.Vector3();
const _look = new THREE.Vector3();

/** Broadcast, close-follow, menu orbit and goal cinematic cameras. */
export class CameraDirector {
  constructor(camera) {
    this.camera = camera;
    this.mode = 'broadcast';
    this.shake = 0;
    this.menuAngle = 0;
    this.currentLook = new THREE.Vector3(0, 0, 0);
    this.camera.position.set(22, 15, -28);
  }

  update(dt, match, celebration = null) {
    this.menuAngle += dt * 0.075;
      if (match.state === 'demo' || match.state === 'menu') {
      const radius = 30;
      _desired.set(Math.sin(this.menuAngle) * radius, 13.5, Math.cos(this.menuAngle) * radius);
      _look.set(0, 1.1, 0);
    } else if (match.state === 'goal' && celebration) {
      const scorer = celebration.scorer || match.controlledPlayer || match.players[4];
      const side = match.userTeam === 0 ? 1 : -1;
      _desired.set(scorer.position.x + 4.2 * side, 2.65, scorer.position.z - 5.4 * side);
      _look.set(scorer.position.x, 1.25 + (scorer.diveHeight || 0), scorer.position.z);
      this.shake = Math.max(this.shake, 0.055);
    } else {
      const ball = match.ball.position;
      const controlled = match.controlledPlayer;
      const side = match.userTeam === 0 ? 1 : -1;
      if (this.mode === 'close' && controlled) {
        _desired.set(controlled.position.x * 0.65, 8.2, controlled.position.z - side * 10.5);
        _look.set(controlled.position.x, 0.85, controlled.position.z + side * 3.2);
      } else {
        _desired.set(clamp(ball.x * 0.38, -8, 8), 23.5, clamp(ball.z * 0.28, -8, 8) - side * 31.5);
        _look.set(clamp(ball.x * 0.55, -7, 7), 0.3, clamp(ball.z * 0.62, -10, 10) + side * 2.5);
      }
    }
    const positionLambda = match.state === 'goal' ? 2.8 : 4.2;
    this.camera.position.x = damp(this.camera.position.x, _desired.x, positionLambda, dt);
    this.camera.position.y = damp(this.camera.position.y, _desired.y, positionLambda, dt);
    this.camera.position.z = damp(this.camera.position.z, _desired.z, positionLambda, dt);
    this.currentLook.x = damp(this.currentLook.x, _look.x, 5.5, dt);
    this.currentLook.y = damp(this.currentLook.y, _look.y, 5.5, dt);
    this.currentLook.z = damp(this.currentLook.z, _look.z, 5.5, dt);
    this.shake = Math.max(0, this.shake - dt * 0.12);
    if (this.shake > 0) {
      this.camera.position.x += (Math.random() - 0.5) * this.shake;
      this.camera.position.y += (Math.random() - 0.5) * this.shake * 0.55;
    }
    this.camera.lookAt(this.currentLook);
  }
}
