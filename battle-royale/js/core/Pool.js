/**
 * Generic object pool to eliminate GC pauses for bullets, tracers, particles,
 * shell casings, decals, and floating damage numbers.
 */
export class ObjectPool {
  constructor(factory, resetFn, initialSize = 0, maxSize = 1024) {
    this.factory = factory;
    this.resetFn = resetFn;
    this.maxSize = maxSize;
    this.freeList = [];
    this.active = [];
    for (let i = 0; i < initialSize; i++) {
      this.freeList.push(this.factory());
    }
  }

  acquire(...args) {
    let obj;
    if (this.freeList.length > 0) {
      obj = this.freeList.pop();
    } else if (this.active.length < this.maxSize) {
      obj = this.factory();
    } else {
      // Recycle oldest active item when pool cap is reached
      obj = this.active.shift();
    }
    if (this.resetFn) this.resetFn(obj, ...args);
    this.active.push(obj);
    return obj;
  }

  releaseAt(index) {
    const obj = this.active[index];
    const last = this.active.length - 1;
    this.active[index] = this.active[last];
    this.active.pop();
    this.freeList.push(obj);
    return obj;
  }

  release(obj) {
    const idx = this.active.indexOf(obj);
    if (idx !== -1) this.releaseAt(idx);
  }

  clear() {
    while (this.active.length > 0) {
      this.freeList.push(this.active.pop());
    }
  }

  get activeCount() {
    return this.active.length;
  }
}
