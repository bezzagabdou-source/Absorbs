import * as THREE from 'three';
import { CAMERA, FIELD } from './config.js';
import { clamp, damp } from './utils.js';

const _desired = new THREE.Vector3();
const _look = new THREE.Vector3();
const _ballFocus = new THREE.Vector3();
const _velocityLook = new THREE.Vector3();

/** Stable attack-relative follow, broadcast, menu orbit and goal cameras. */
export class CameraDirector {
  constructor(camera) {
    this.camera = camera;
    this.camera.near = 0.08;
    this.camera.far = Math.max(220, FIELD.halfLength * 5);
    this.camera.updateProjectionMatrix();
    this.mode = 'close';
    this.zoom = 1;
    this.shake = 0;
    this.menuAngle = 0;
    this.currentLook = new THREE.Vector3(0, 0.6, 0);
    this.currentDistance = CAMERA.closeDistance;
    this.targetDistance = CAMERA.closeDistance;
    this.targetHeight = CAMERA.closeHeight;
    this.targetFov = CAMERA.closeFov;
    this.snapNext = true;
    this.lastState = null;
    this.replayShot = null;
    this.experimentalJumpPreview = null;
    this.controlSide = 1;
    this.camera.position.set(0, CAMERA.closeHeight, -CAMERA.closeDistance);
  }

  setZoom(value) {
    this.zoom = clamp(Number(value) || 1, CAMERA.minZoom, CAMERA.maxZoom);
  }

  prepareForMatch() {
    // A single intentional cut at kickoff; no mid-play yaw snapping.
    this.snapNext = true;
  }

  sideFor(userTeam) {
    return userTeam === 0 ? 1 : -1;
  }

  update(dt, match, celebration = null, renderState = null, experimentalJumpPreview = null) {
    const step = clamp(dt, 0, 0.05);
    this.experimentalJumpPreview = experimentalJumpPreview?.view && match.mode === 'demo' ? experimentalJumpPreview : null;
    if (match.state === 'countdown' && this.lastState !== 'countdown') this.snapNext = true; // cut to the kickoff close-up
    this.lastState = match.state;
    this.menuAngle += step * 0.045;
    this.controlSide = this.sideFor(match.userTeam);
    const side = this.controlSide;
    let positionLambda = CAMERA.positionDamping;
    let lookLambda = CAMERA.lookDamping;
    this.targetDistance = CAMERA.closeDistance;
    this.targetHeight = CAMERA.closeHeight;
    this.targetFov = CAMERA.closeFov;

    if (experimentalJumpPreview?.view && match.mode === 'demo') {
      // Opt-in visual preview only: frame the jumping player without changing
      // controlledId, match state, physics or the authoritative camera model.
      const view = experimentalJumpPreview.view;
      const renderPlayer = renderState?.players?.[experimentalJumpPreview.index];
      const position = renderPlayer?.position || view.player.position;
      _desired.set(position.x + 3.4 * side, 2.55, position.z - 4.8 * side);
      _look.set(position.x, 1.15 + (position.y || 0), position.z);
      this.targetDistance = 4.8;
      this.targetHeight = 2.55;
      this.targetFov = 55;
      positionLambda = 5;
      lookLambda = 5;
    } else if (match.state === 'demo' || match.state === 'menu') {
      const radius = FIELD.halfLength + 10;
      _desired.set(Math.sin(this.menuAngle) * radius, 22, Math.cos(this.menuAngle) * radius);
      _look.set(0, 1.0, 0);
      this.targetDistance = radius;
      this.targetHeight = 22;
      this.targetFov = CAMERA.broadcastFov;
      positionLambda = 1.8;
      lookLambda = 2.2;
    } else if (match.state === 'goal' && celebration) {
      const scorer = celebration.scorer || match.controlledPlayer || match.players[4];
      _desired.set(scorer.position.x + 3.4 * side, 2.55, scorer.position.z - 4.8 * side);
      _look.set(scorer.position.x, 1.15 + (scorer.diveHeight || 0), scorer.position.z);
      this.targetDistance = 4.8;
      this.targetHeight = 2.55;
      this.targetFov = 55;
      this.shake = Math.max(this.shake, 0.035);
      positionLambda = 3.2;
    } else {
      const ball = renderState?.ballPosition || match.ball.position;
      const controlled = match.controlledPlayer;
      const renderControlled = controlled ? renderState?.players?.[match.players.indexOf(controlled)] : null;
      const controlledPosition = renderControlled?.position || controlled?.position;
      const ballSpeed = match.ball.velocity.length();
      if (this.mode === 'close' && controlled) {
        const dribbling = match.ballOwner === controlled;
        const ballDistance = Math.hypot(ball.x - controlledPosition.x, ball.z - controlledPosition.z);
        const shooting = ['shot', 'chip', 'cross'].includes(controlled.action?.type)
          || (ballSpeed > 11 && ballDistance < 9);
        const fastAttack = ballSpeed > 8.5 && match.ball.velocity.z * side > 3;
        const highBall = ball.y > 2.1;
        const focus = dribbling ? 0.62 : 0.34;
        const baseX = controlledPosition.x * (1 - focus) + ball.x * focus;
        const baseZ = controlledPosition.z * (1 - focus) + ball.z * focus;
        // Gameplay distance stays stable: shots and fast attacks must not pump
        // the zoom or whip the view away from the player's stick input.
        let distance = CAMERA.closeDistance * (dribbling ? 0.97 : 1) * this.zoom;
        let height = CAMERA.closeHeight * (dribbling ? 0.97 : 1) * this.zoom;
        const fov = CAMERA.closeFov;
        if (highBall) {
          distance += CAMERA.highBallDistance * this.zoom;
          height += CAMERA.highBallHeight * this.zoom;
        }
        this.targetDistance = distance;
        this.targetHeight = height;
        this.targetFov = fov;
        _desired.set(
          clamp(baseX * 0.90 + ball.x * 0.10, -CAMERA.maxX, CAMERA.maxX),
          Math.max(CAMERA.minHeight, height + Math.max(0, ball.y) * 0.08),
          clamp(baseZ - side * distance, -CAMERA.maxZ, CAMERA.maxZ),
        );

        _velocityLook.copy(match.ball.velocity).multiplyScalar(CAMERA.velocityLookAhead);
        if (_velocityLook.length() > CAMERA.maxVelocityLookAhead) _velocityLook.setLength(CAMERA.maxVelocityLookAhead);
        const attackLook = dribbling ? 1.25 : CAMERA.goalLookAhead;
        _look.set(
          baseX * 0.72 + ball.x * 0.28 + _velocityLook.x,
          dribbling ? 0.48 : 0.75,
          baseZ + side * attackLook + _velocityLook.z,
        );
        if (highBall) _look.y = Math.max(_look.y, ball.y * 0.55 + 0.45);
        _ballFocus.set(ball.x, Math.max(0.42, ball.y), ball.z);
        // Light ball/goal look-ahead, never a hard lock that whips the camera.
        _look.lerp(_ballFocus, shooting ? 0.48 : dribbling ? 0.24 : 0.12);
        if (shooting || fastAttack) positionLambda = CAMERA.positionDamping + 0.6;
      } else {
        const distance = CAMERA.broadcastDistance * this.zoom;
        const height = CAMERA.broadcastHeight * this.zoom;
        this.targetDistance = distance;
        this.targetHeight = height;
        this.targetFov = CAMERA.broadcastFov;
        _desired.set(
          clamp(ball.x * 0.42, -CAMERA.maxX, CAMERA.maxX),
          height,
          clamp(ball.z * 0.35 - side * distance, -CAMERA.maxZ, CAMERA.maxZ),
        );
        _look.set(clamp(ball.x * 0.58, -FIELD.halfWidth * 0.65, FIELD.halfWidth * 0.65), Math.max(0.45, ball.y * 0.35), clamp(ball.z * 0.65 + side * 2.2, -FIELD.halfLength * 0.75, FIELD.halfLength * 0.75));
        positionLambda = 3.4;
      }
    }

    // Countdown uses the exact same playable camera as live play. The former
    // 1 m / 33° FOV orbit caused a disorienting zoom jump on every restart.

    if (this.snapNext) {
      this.camera.position.copy(_desired);
      this.currentLook.copy(_look);
      this.currentDistance = this.targetDistance;
      this.camera.fov = this.targetFov;
      this.camera.updateProjectionMatrix();
      this.snapNext = false;
    } else {
      this.camera.position.x = damp(this.camera.position.x, _desired.x, positionLambda, step);
      this.camera.position.y = damp(this.camera.position.y, _desired.y, positionLambda, step);
      this.camera.position.z = damp(this.camera.position.z, _desired.z, positionLambda, step);
      this.currentLook.x = damp(this.currentLook.x, _look.x, lookLambda, step);
      this.currentLook.y = damp(this.currentLook.y, _look.y, lookLambda, step);
      this.currentLook.z = damp(this.currentLook.z, _look.z, lookLambda, step);
      this.currentDistance = damp(this.currentDistance, this.targetDistance, positionLambda, step);
      this.camera.fov = damp(this.camera.fov, this.targetFov, CAMERA.fovDamping, step);
      this.camera.updateProjectionMatrix();
    }
    this.shake = Math.max(0, this.shake - step * 0.12);
    if (this.shake > 0) {
      const phase = match.time * 47;
      this.camera.position.x += Math.sin(phase) * this.shake;
      this.camera.position.y += Math.cos(phase * 1.37) * this.shake * 0.45;
    }
    this.camera.lookAt(this.currentLook);
  }

  /** Replay cameras: wide side TV angle, then goal-line / close-up angle. */
  updateReplay(dt, match, renderState, replay) {
    const step = clamp(dt, 0, 0.05);
    const ball = renderState.ballPosition;
    const wide = replay.progress < 0.58;
    const shot = wide ? 'wide' : replay.kind;
    let snap = false;
    if (shot !== this.replayShot) { this.replayShot = shot; snap = true; }
    let lambda = 5;
    if (wide) {
      const sideX = replay.focus && replay.focus.x > 0 ? -1 : 1;
      _desired.set(sideX * (FIELD.halfWidth + 8), 10.5, clamp(ball.z * 0.92, -FIELD.halfLength + 4, FIELD.halfLength - 4));
      _look.set(ball.x * 0.7, 0.8, ball.z);
      this.targetFov = 44;
    } else if (replay.kind === 'goal') {
      _desired.set(clamp(ball.x * 0.4, -4, 4), 1.8, (replay.goalSign || 1) * (FIELD.halfLength + 4.5));
      _look.set(ball.x, 0.9, ball.z);
      this.targetFov = 36;
      lambda = 7;
    } else {
      const f = replay.focus || ball;
      _desired.set(f.x + 4.3, 1.6, f.z - 4.6);
      _look.set(f.x, 0.95, f.z);
      this.targetFov = 40;
      lambda = 3;
    }
    if (snap) {
      this.camera.position.copy(_desired);
      this.currentLook.copy(_look);
      this.camera.fov = this.targetFov;
    } else {
      this.camera.position.x = damp(this.camera.position.x, _desired.x, lambda, step);
      this.camera.position.y = damp(this.camera.position.y, _desired.y, lambda, step);
      this.camera.position.z = damp(this.camera.position.z, _desired.z, lambda, step);
      this.currentLook.x = damp(this.currentLook.x, _look.x, lambda + 2, step);
      this.currentLook.y = damp(this.currentLook.y, _look.y, lambda + 2, step);
      this.currentLook.z = damp(this.currentLook.z, _look.z, lambda + 2, step);
      this.camera.fov = damp(this.camera.fov, this.targetFov, CAMERA.fovDamping, step);
    }
    this.camera.updateProjectionMatrix();
    this.camera.lookAt(this.currentLook);
  }

  endReplay() { this.replayShot = null; this.snapNext = true; }

  diagnostics() {
    return {
      mode: this.mode,
      zoom: this.zoom,
      distance: this.currentDistance,
      targetDistance: this.targetDistance,
      height: this.camera.position.y,
      targetHeight: this.targetHeight,
      positionDamping: CAMERA.positionDamping,
      lookDamping: CAMERA.lookDamping,
      fov: this.camera.fov,
      controlSide: this.controlSide,
      lookAt: this.currentLook.toArray(),
      experimentalJumpPreview: Boolean(this.experimentalJumpPreview),
    };
  }
}
