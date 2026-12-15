/**
 * Lightweight decoupled publish/subscribe EventBus for inter-system communication.
 */
export class EventBus {
  constructor() {
    this._listeners = new Map();
  }

  on(event, handler) {
    let list = this._listeners.get(event);
    if (!list) {
      list = [];
      this._listeners.set(event, list);
    }
    list.push(handler);
    return () => this.off(event, handler);
  }

  once(event, handler) {
    const wrapped = (payload) => {
      this.off(event, wrapped);
      handler(payload);
    };
    return this.on(event, wrapped);
  }

  off(event, handler) {
    const list = this._listeners.get(event);
    if (!list) return;
    const idx = list.indexOf(handler);
    if (idx !== -1) list.splice(idx, 1);
  }

  emit(event, payload) {
    const list = this._listeners.get(event);
    if (!list || list.length === 0) return;
    // Copy slice if listeners might unsubscribe during emit
    for (let i = 0; i < list.length; i++) {
      const fn = list[i];
      if (fn) fn(payload);
    }
  }

  clear() {
    this._listeners.clear();
  }
}
