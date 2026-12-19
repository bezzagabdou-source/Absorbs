/** Keyboard, touch joystick and action buttons with edge-triggered actions. */
export class InputController {
  constructor(root, onAction = () => {}) {
    this.root = root;
    this.keys = new Set();
    this.presses = new Set();
    this.releases = new Set();
    this.touch = { moveX: 0, moveZ: 0, sprint: false, chip: false };
    this.joystick = { id: null, centerX: 0, centerY: 0, radius: 58 };
    this.enabled = true;
    this.onAction = onAction;
    this._bindKeyboard();
    this._bindTouch();
  }

  _bindKeyboard() {
    const controlled = new Set(['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'Space', 'KeyW', 'KeyA', 'KeyS', 'KeyD', 'KeyE', 'KeyQ', 'KeyC', 'KeyL', 'KeyF', 'KeyR', 'KeyT', 'KeyB', 'KeyG', 'KeyH', 'F3', 'Backquote', 'Escape', 'KeyP', 'ShiftLeft', 'ShiftRight']);
    window.addEventListener('keydown', (event) => {
      if (controlled.has(event.code)) event.preventDefault();
      if (event.repeat) return;
      this.keys.add(event.code);
      const map = { Space: 'shoot', KeyE: 'pass', KeyQ: 'tackle', KeyC: 'switch', KeyL: 'chip', KeyF: 'feint' };
      if (map[event.code]) this.presses.add(map[event.code]);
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
    window.addEventListener('blur', () => { this.keys.clear(); this.touch.moveX = this.touch.moveZ = 0; });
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
        this.touch.moveX = dx / max;
        this.touch.moveZ = -dy / max;
      };
      stick.addEventListener('pointerdown', (event) => {
        if (!this.enabled) return;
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
    }

    for (const button of this.root.querySelectorAll('[data-control]')) {
      const name = button.dataset.control;
      button.addEventListener('pointerdown', (event) => {
        if (!this.enabled) return;
        event.preventDefault();
        button.setPointerCapture(event.pointerId);
        button.classList.add('pressed');
        this.presses.add(name);
        if (name === 'sprint' || name === 'chip') this.touch[name] = true;
        this.onAction(name);
      });
      const release = () => {
        button.classList.remove('pressed');
        if (name === 'shoot') this.releases.add('shoot');
        if (name === 'sprint' || name === 'chip') this.touch[name] = false;
      };
      button.addEventListener('pointerup', release);
      button.addEventListener('pointercancel', release);
      button.addEventListener('lostpointercapture', release);
    }
  }

  snapshot() {
    const left = this.keys.has('KeyA') || this.keys.has('ArrowLeft');
    const right = this.keys.has('KeyD') || this.keys.has('ArrowRight');
    const up = this.keys.has('KeyW') || this.keys.has('ArrowUp');
    const down = this.keys.has('KeyS') || this.keys.has('ArrowDown');
    const snapshot = {
      moveX: (right ? 1 : 0) - (left ? 1 : 0) + this.touch.moveX,
      moveZ: (up ? 1 : 0) - (down ? 1 : 0) + this.touch.moveZ,
      sprint: this.keys.has('ShiftLeft') || this.keys.has('ShiftRight') || this.touch.sprint,
      chip: this.touch.chip,
      finesse: this.keys.has('KeyR'), power: this.keys.has('KeyT'), low: this.keys.has('KeyB'),
      through: this.keys.has('KeyG'), cross: this.keys.has('KeyH'),
      shootPressed: this.presses.has('shoot'), shootReleased: this.releases.has('shoot'),
      passPressed: this.presses.has('pass'), tacklePressed: this.presses.has('tackle'),
      switchPressed: this.presses.has('switch'), chipPressed: this.presses.has('chip'),
      feintPressed: this.presses.has('feint'),
    };
    const length = Math.hypot(snapshot.moveX, snapshot.moveZ);
    if (length > 1) { snapshot.moveX /= length; snapshot.moveZ /= length; }
    this.presses.clear();
    this.releases.clear();
    return snapshot;
  }

  clear() {
    this.keys.clear(); this.presses.clear(); this.releases.clear();
    this.touch.moveX = this.touch.moveZ = 0;
    this.touch.sprint = this.touch.chip = false;
  }
}
