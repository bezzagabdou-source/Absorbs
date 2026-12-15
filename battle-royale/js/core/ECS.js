/**
 * Lightweight, cache-friendly Entity-Component-System (ECS).
 * Entities are integer IDs. Components live in named Map stores.
 * Systems execute in explicit priority order for simulation (60 Hz) and render interpolation.
 */
export class WorldECS {
  constructor() {
    this.nextId = 1;
    this.alive = new Set();
    this.stores = new Map();
    this.tags = new Map();
    this.simSystems = [];
    this.renderSystems = [];
  }

  createEntity(tag = null) {
    const id = this.nextId++;
    this.alive.add(id);
    if (tag) {
      let set = this.tags.get(tag);
      if (!set) {
        set = new Set();
        this.tags.set(tag, set);
      }
      set.add(id);
    }
    return id;
  }

  destroyEntity(id) {
    if (!this.alive.delete(id)) return;
    for (const store of this.stores.values()) {
      store.delete(id);
    }
    for (const set of this.tags.values()) {
      set.delete(id);
    }
  }

  isAlive(id) {
    return this.alive.has(id);
  }

  addComponent(id, name, data) {
    let store = this.stores.get(name);
    if (!store) {
      store = new Map();
      this.stores.set(name, store);
    }
    store.set(id, data);
    return data;
  }

  getComponent(id, name) {
    const store = this.stores.get(name);
    return store ? store.get(id) : undefined;
  }

  hasComponent(id, name) {
    const store = this.stores.get(name);
    return store ? store.has(id) : false;
  }

  removeComponent(id, name) {
    const store = this.stores.get(name);
    if (store) store.delete(id);
  }

  getStore(name) {
    let store = this.stores.get(name);
    if (!store) {
      store = new Map();
      this.stores.set(name, store);
    }
    return store;
  }

  getByTag(tag) {
    return this.tags.get(tag) || new Set();
  }

  /**
   * Returns an array of entity IDs that possess every listed component name.
   * Iterates over the smallest store for minimal overhead.
   */
  query(...names) {
    if (names.length === 0) return Array.from(this.alive);
    const stores = names.map((n) => this.stores.get(n));
    if (stores.some((s) => !s || s.size === 0)) return [];
    let smallest = stores[0];
    for (let i = 1; i < stores.length; i++) {
      if (stores[i].size < smallest.size) smallest = stores[i];
    }
    const result = [];
    for (const id of smallest.keys()) {
      let ok = true;
      for (let i = 0; i < stores.length; i++) {
        if (stores[i] !== smallest && !stores[i].has(id)) {
          ok = false;
          break;
        }
      }
      if (ok) result.push(id);
    }
    return result;
  }

  addSimSystem(name, fn, priority = 0) {
    this.simSystems.push({ name, fn, priority });
    this.simSystems.sort((a, b) => a.priority - b.priority);
  }

  addRenderSystem(name, fn, priority = 0) {
    this.renderSystems.push({ name, fn, priority });
    this.renderSystems.sort((a, b) => a.priority - b.priority);
  }

  stepSim(dt, ctx) {
    for (let i = 0; i < this.simSystems.length; i++) {
      this.simSystems[i].fn(this, dt, ctx);
    }
  }

  stepRender(alpha, dt, ctx) {
    for (let i = 0; i < this.renderSystems.length; i++) {
      this.renderSystems[i].fn(this, alpha, dt, ctx);
    }
  }

  getStats() {
    return {
      entities: this.alive.size,
      components: this.stores.size,
      simSystems: this.simSystems.length,
    };
  }

  reset() {
    this.alive.clear();
    for (const store of this.stores.values()) store.clear();
    for (const set of this.tags.values()) set.clear();
    this.nextId = 1;
  }
}
