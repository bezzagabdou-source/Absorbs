/** Keyboard, touch joystick and action buttons with edge-triggered actions. */
export class InputController {
  constructor(root, onAction = () => {}) {
    this.root = root;
    this.keys = new Set();
    this.presses = new Set();
    this.releases = new Set();
    this.pressDirections = new Map();
    this.touch = { moveX: 0, moveZ: 0, sprint: false, chip: false, jockey: false, shield: false };
    this.joystick = { id: null, centerX: 0, centerY: 0, radius: 58, deadzone: 0.07 };
    this.enabled = true;
    this.onAction = onAction;
    this._bindKeyboard();
    this._bindTouch();
  }

  _aim() {
    const left = this.keys.has('KeyA') || this.keys.has('ArrowLeft');
    const right = this.keys.has('KeyD') || this.keys.has('ArrowRight');
    const up = this.keys.has('KeyW') || this.keys.has('ArrowUp');
    const down = this.keys.has('KeyS') || this.keys.has('ArrowDown');
    let x = (right ? 1 : 0) - (left ? 1 : 0) + this.touch.moveX;
    let z = (up ? 1 : 0) - (down ? 1 : 0) + this.touch.moveZ;
    const length = Math.hypot(x, z);
    if (length > 1) { x /= length; z /= length; }
    return { x, z };
  }

  _captureAim(action) {
    if (!this.pressDirections.has(action)) this.pressDirections.set(action, this._aim());
  }

  _bindKeyboard() {
    const controlled = new Set(['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'Space', 'KeyW', 'KeyA', 'KeyS', 'KeyD', 'KeyE', 'KeyQ', 'KeyC', 'KeyL', 'KeyF', 'KeyR', 'KeyT', 'KeyB', 'KeyX', 'KeyZ', 'KeyV', 'KeyG', 'KeyH', 'F3', 'Backquote', 'Escape', 'KeyP', 'ShiftLeft', 'ShiftRight', 'Digit1', 'Digit2', 'Digit3', 'Digit4', 'Digit5']);
    window.addEventListener('keydown', (event) => {
      // Never steal typing or form navigation from settings/menu controls.
      if (event.target?.matches?.('input, select, textarea, [contenteditable="true"]')) return;
      if (controlled.has(event.code)) event.preventDefault();
      if (event.repeat) return;
      this.keys.add(event.code);
      const map = { Space: 'shoot', KeyE: 'pass', KeyQ: 'tackle', KeyC: 'switch', KeyL: 'chip', KeyF: 'feint', KeyV: 'skill' };
      if (map[event.code]) { this.presses.add(map[event.code]); this._captureAim(map[event.code]); }
      const playerKey = /^Digit([1-5])$/.exec(event.code);
      if (playerKey) this.onAction('select-player', { playerIndex: Number(playerKey[1]) - 1, source: 'keyboard' });
      if (event.code === 'Escape' || event.code === 'KeyP') this.onAction('pause');
      if (event.code === 'F3' || event.code === 'Backquote') this.onAction('debug');
      // R/T are optional finesse/power shot modifiers while Space is held.
      if (event.code === 'KeyR') this.presses.add('finesse');
      if (event.code === 'KeyT') this.presses.add('power');
    });
    window.addEventListener('keyup', (event) => {
      this.keys.delete(event.code);
      if (event.code === 'Space') this.releases.add('shoot');
    });
    window.addEventListener('blur', () => this.clear());
  }

  _bindTouch() {
    const stick = this.root.querySelector('#joystick');
    const knob = this.root.querySelector('#joystick-knob');
    if (stick && knob) {
      const update = (event) => {
        const rect = stick.getBoundingClientRect();
        const cx = rect.left + rect.width / 2, cy = rect.top + rect.height / 2;
        let dx = event.clientX - cx, dy = event.clientY - cy;
        const length = Math.hypot(dx, dy);
        const max = rect.width * 0.34;
        if (length > max) { dx *= max / length; dy *= max / length; }
        knob.style.transform = `translate(${dx}px, ${dy}px)`;
        const rawX = dx / max;
        const rawZ = -dy / max;
        const magnitude = Math.hypot(rawX, rawZ);
        if (magnitude <= this.joystick.deadzone) {
          this.touch.moveX = 0;
          this.touch.moveZ = 0;
        } else {
          // A small deadzone gives precise close control without changing the
          // full-stick speed or the direction captured by action buttons.
          const response = Math.min(1, (magnitude - this.joystick.deadzone) / (1 - this.joystick.deadzone)) / magnitude;
          this.touch.moveX = rawX * response;
          this.touch.moveZ = rawZ * response;
        }
      };
      stick.addEventListener('pointerdown', (event) => {
        if (!this.enabled || this.joystick.id !== null) return;
        event.preventDefault(); stick.setPointerCapture(event.pointerId);
        this.joystick.id = event.pointerId; update(event);
      });
      stick.addEventListener('pointermove', (event) => { if (event.pointerId === this.joystick.id) update(event); });
      const end = (event) => {
        if (event.pointerId !== this.joystick.id) return;
        this.joystick.id = null; this.touch.moveX = this.touch.moveZ = 0;
        knob.style.transform = 'translate(0,0)';
      };
      stick.addEventListener('pointerup', end);
      stick.addEventListener('pointercancel', end);
      stick.addEventListener('lostpointercapture', end);
    }

    for (const button of this.root.querySelectorAll('[data-control]')) {
      const name = button.dataset.control;
      button.addEventListener('pointerdown', (event) => {
        if (!this.enabled || button._activePointer != null) return;
        event.preventDefault();
        button._activePointer = event.pointerId;
        button.setPointerCapture(event.pointerId);
        button.classList.add('pressed');
        this.presses.add(name);
        this._captureAim(name);
        if (['sprint', 'chip', 'jockey', 'shield'].includes(name)) this.touch[name] = true;
        this.onAction(name);
      });
      const release = (event) => {
        if (button._activePointer !== event.pointerId) return;
        button._activePointer = null;
        button.classList.remove('pressed');
        if (name === 'shoot') this.releases.add('shoot');
        if (['sprint', 'chip', 'jockey', 'shield'].includes(name)) this.touch[name] = false;
      };
      button.addEventListener('pointerup', release);
      button.addEventListener('pointercancel', release);
      button.addEventListener('lostpointercapture', release);
    }
  }

  snapshot() {
    const aim = this._aim();
    const switchAim = this.pressDirections.get('switch');
    const passAim = this.pressDirections.get('pass');
    const snapshot = {
      moveX: aim.x,
      moveZ: aim.z,
      switchAimX: switchAim?.x,
      switchAimZ: switchAim?.z,
      passAimX: passAim?.x,
      passAimZ: passAim?.z,
      sprint: this.keys.has('ShiftLeft') || this.keys.has('ShiftRight') || this.touch.sprint,
      chip: this.touch.chip,
      jockey: this.keys.has('KeyX') || this.touch.jockey, shield: this.keys.has('KeyZ') || this.touch.shield,
      skillPressed: this.presses.has('skill'),
      finesse: this.keys.has('KeyR'), power: this.keys.has('KeyT'), low: this.keys.has('KeyB'),
      through: this.keys.has('KeyG'), cross: this.keys.has('KeyH'),
      shootPressed: this.presses.has('shoot'), shootReleased: this.releases.has('shoot'),
      passPressed: this.presses.has('pass'), tacklePressed: this.presses.has('tackle'),
      switchPressed: this.presses.has('switch'), chipPressed: this.presses.has('chip'),
      feintPressed: this.presses.has('feint'),
    };
    this.presses.clear();
    this.releases.clear();
    this.pressDirections.clear();
    return snapshot;
  }

  clear() {
    this.keys.clear(); this.presses.clear(); this.releases.clear(); this.pressDirections.clear();
    this.touch.moveX = this.touch.moveZ = 0;
    this.touch.sprint = this.touch.chip = this.touch.jockey = this.touch.shield = false;
    const stick = this.root.querySelector('#joystick');
    const joystickId = this.joystick.id;
    this.joystick.id = null;
    if (stick && joystickId !== null && stick.hasPointerCapture?.(joystickId)) stick.releasePointerCapture(joystickId);
    const knob = this.root.querySelector('#joystick-knob');
    if (knob) knob.style.transform = 'translate(0,0)';
    for (const button of this.root.querySelectorAll('[data-control]')) {
      const pointerId = button._activePointer;
      button._activePointer = null;
      if (pointerId != null && button.hasPointerCapture?.(pointerId)) button.releasePointerCapture(pointerId);
      button.classList.remove('pressed');
    }
  }
}
