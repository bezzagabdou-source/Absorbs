import type { InputState } from './types.ts';
import { JOYSTICK_DEADZONE } from './constants.ts';
import { applyStickCurve } from './math.ts';

/**
 * Unified input layer combining virtual touch controls, keyboard, and Gamepad API.
 * Mirrors Godot multi-touch pointer isolation & OpenPitchbox VirtualPads design.
 */
export class InputManager {
  private keys = new Set<string>();
  private touchStickX = 0;
  private touchStickZ = 0;
  private touchSprint = false;
  private touchShootHeld = false;
  private edgePass = false;
  private edgeShootPress = false;
  private edgeShootRelease = false;
  private edgeLob = false;
  private edgeSkill = false;
  private edgeSkillSwipeX = 0;
  private edgeSkillSwipeZ = 0;
  private edgeTackle = false;
  private edgeSwitch = false;
  private edgePause = false;
  private edgeCamera = false;
  private prevGpShoot = false;
  private prevGpPass = false;
  private prevGpLob = false;
  private prevGpSkill = false;
  private prevGpSwitch = false;
  private prevGpPause = false;
  private boundKeyDown: (e: KeyboardEvent) => void;
  private boundKeyUp: (e: KeyboardEvent) => void;
  private boundBlur: () => void;

  private readonly state: InputState = {
    moveX: 0,
    moveZ: 0,
    sprint: false,
    shootHeld: false,
    shootPressed: false,
    shootReleased: false,
    passPressed: false,
    lobPressed: false,
    skillPressed: false,
    skillSwipeX: 0,
    skillSwipeZ: 0,
    tacklePressed: false,
    switchPressed: false,
    pausePressed: false,
    cameraPressed: false,
  };

  constructor() {
    this.boundKeyDown = (e) => this.onKeyDown(e);
    this.boundKeyUp = (e) => this.onKeyUp(e);
    this.boundBlur = () => this.resetAll();
  }

  attach(): void {
    if (typeof window === 'undefined') return;
    window.addEventListener('keydown', this.boundKeyDown, { passive: false });
    window.addEventListener('keyup', this.boundKeyUp);
    window.addEventListener('blur', this.boundBlur);
  }

  detach(): void {
    if (typeof window === 'undefined') return;
    window.removeEventListener('keydown', this.boundKeyDown);
    window.removeEventListener('keyup', this.boundKeyUp);
    window.removeEventListener('blur', this.boundBlur);
  }

  private onKeyDown(e: KeyboardEvent): void {
    const code = e.code;
    if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'Space'].includes(code)) {
      e.preventDefault();
    }
    if (this.keys.has(code)) return;
    this.keys.add(code);

    if (code === 'KeyJ' || code === 'KeyZ' || code === 'Enter') this.edgePass = true;
    if (code === 'KeyK' || code === 'Space' || code === 'KeyX') {
      this.edgeShootPress = true;
      this.touchShootHeld = true;
    }
    if (code === 'KeyL') this.edgeLob = true;
    if (code === 'KeyI' || code === 'KeyF') {
      this.edgeSkill = true;
      this.edgeSkillSwipeX = 0;
      this.edgeSkillSwipeZ = 0;
    }
    if (code === 'KeyE') this.edgeTackle = true;
    if (code === 'KeyQ' || code === 'Tab') {
      e.preventDefault();
      this.edgeSwitch = true;
    }
    if (code === 'Escape' || code === 'KeyP') this.edgePause = true;
    if (code === 'KeyC') this.edgeCamera = true;
  }

  private onKeyUp(e: KeyboardEvent): void {
    const code = e.code;
    this.keys.delete(code);
    if (code === 'KeyK' || code === 'Space' || code === 'KeyX') {
      this.edgeShootRelease = true;
      this.touchShootHeld = false;
    }
  }

  setTouchStick(rawX: number, rawZ: number): void {
    const [cx, cz] = applyStickCurve(rawX, rawZ, JOYSTICK_DEADZONE);
    this.touchStickX = cx;
    this.touchStickZ = cz;
  }

  setTouchSprint(active: boolean): void {
    this.touchSprint = active;
  }

  triggerPass(): void {
    this.edgePass = true;
  }

  triggerShootDown(): void {
    this.edgeShootPress = true;
    this.touchShootHeld = true;
  }

  triggerShootUp(): void {
    if (this.touchShootHeld) {
      this.edgeShootRelease = true;
      this.touchShootHeld = false;
    }
  }

  triggerLob(): void {
    this.edgeLob = true;
  }

  triggerSkill(swipeX = 0, swipeZ = 0): void {
    this.edgeSkill = true;
    this.edgeSkillSwipeX = swipeX;
    this.edgeSkillSwipeZ = swipeZ;
  }

  triggerTackle(): void {
    this.edgeTackle = true;
  }

  triggerSwitch(): void {
    this.edgeSwitch = true;
  }

  triggerPause(): void {
    this.edgePause = true;
  }

  triggerCamera(): void {
    this.edgeCamera = true;
  }

  resetAll(): void {
    this.keys.clear();
    this.touchStickX = 0;
    this.touchStickZ = 0;
    this.touchSprint = false;
    this.touchShootHeld = false;
    this.edgePass = false;
    this.edgeShootPress = false;
    this.edgeShootRelease = false;
    this.edgeLob = false;
    this.edgeSkill = false;
    this.edgeTackle = false;
    this.edgeSwitch = false;
    this.edgePause = false;
    this.edgeCamera = false;
  }

  consumeFrame(): InputState {
    let kx = 0;
    let kz = 0;
    if (this.keys.has('KeyA') || this.keys.has('ArrowLeft')) kx -= 1;
    if (this.keys.has('KeyD') || this.keys.has('ArrowRight')) kx += 1;
    if (this.keys.has('KeyW') || this.keys.has('ArrowUp')) kz -= 1;
    if (this.keys.has('KeyS') || this.keys.has('ArrowDown')) kz += 1;

    let moveX = this.touchStickX;
    let moveZ = this.touchStickZ;
    if (kx !== 0 || kz !== 0) {
      const kl = Math.hypot(kx, kz);
      moveX = kx / kl;
      moveZ = kz / kl;
    }

    let sprint = this.touchSprint || this.keys.has('ShiftLeft') || this.keys.has('ShiftRight');

    // Poll first connected Gamepad
    if (typeof navigator !== 'undefined' && navigator.getGamepads) {
      const pads = navigator.getGamepads();
      const gp = pads?.[0];
      if (gp) {
        const gx = gp.axes[0] ?? 0;
        const gz = gp.axes[1] ?? 0;
        if (Math.hypot(gx, gz) > JOYSTICK_DEADZONE) {
          const [cx, cz] = applyStickCurve(gx, gz, JOYSTICK_DEADZONE);
          moveX = cx;
          moveZ = cz;
        }
        const a = gp.buttons[0]?.pressed ?? false; // Pass
        const b = gp.buttons[1]?.pressed ?? false; // Shoot
        const x = gp.buttons[2]?.pressed ?? false; // Skill
        const y = gp.buttons[3]?.pressed ?? false; // Lob
        const lb = gp.buttons[4]?.pressed ?? false; // Switch
        const rt = (gp.buttons[7]?.value ?? 0) > 0.35; // Sprint
        const start = gp.buttons[9]?.pressed ?? false;
        if (rt) sprint = true;
        if (a && !this.prevGpPass) this.edgePass = true;
        if (b && !this.prevGpShoot) {
          this.edgeShootPress = true;
          this.touchShootHeld = true;
        }
        if (!b && this.prevGpShoot) {
          this.edgeShootRelease = true;
          this.touchShootHeld = false;
        }
        if (y && !this.prevGpLob) this.edgeLob = true;
        if (x && !this.prevGpSkill) this.edgeSkill = true;
        if (lb && !this.prevGpSwitch) this.edgeSwitch = true;
        if (start && !this.prevGpPause) this.edgePause = true;
        this.prevGpPass = a;
        this.prevGpShoot = b;
        this.prevGpLob = y;
        this.prevGpSkill = x;
        this.prevGpSwitch = lb;
        this.prevGpPause = start;
      }
    }

    this.state.moveX = moveX;
    this.state.moveZ = moveZ;
    this.state.sprint = sprint;
    this.state.shootHeld = this.touchShootHeld;
    this.state.shootPressed = this.edgeShootPress;
    this.state.shootReleased = this.edgeShootRelease;
    this.state.passPressed = this.edgePass;
    this.state.lobPressed = this.edgeLob;
    this.state.skillPressed = this.edgeSkill;
    this.state.skillSwipeX = this.edgeSkillSwipeX;
    this.state.skillSwipeZ = this.edgeSkillSwipeZ;
    this.state.tacklePressed = this.edgeTackle;
    this.state.switchPressed = this.edgeSwitch;
    this.state.pausePressed = this.edgePause;
    this.state.cameraPressed = this.edgeCamera;

    this.edgePass = false;
    this.edgeShootPress = false;
    this.edgeShootRelease = false;
    this.edgeLob = false;
    this.edgeSkill = false;
    this.edgeSkillSwipeX = 0;
    this.edgeSkillSwipeZ = 0;
    this.edgeTackle = false;
    this.edgeSwitch = false;
    this.edgePause = false;
    this.edgeCamera = false;

    return this.state;
  }

  /** Lightweight haptic pulse on supported phones. */
  static vibrate(ms: number | number[], enabled: boolean): void {
    if (!enabled || typeof navigator === 'undefined' || !navigator.vibrate) return;
    try {
      navigator.vibrate(ms);
    } catch {
      // Ignore blocked vibration policies
    }
  }
}
