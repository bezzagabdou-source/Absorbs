/**
 * Clean Behavior Tree primitives + Utility scorer for AI bots.
 */
export const BT_STATUS = Object.freeze({
  SUCCESS: 0,
  FAILURE: 1,
  RUNNING: 2,
});

export class Selector {
  constructor(children = []) { this.children = children; }
  tick(ctx) {
    for (let i = 0; i < this.children.length; i++) {
      const s = this.children[i].tick(ctx);
      if (s !== BT_STATUS.FAILURE) return s;
    }
    return BT_STATUS.FAILURE;
  }
}

export class Sequence {
  constructor(children = []) { this.children = children; }
  tick(ctx) {
    for (let i = 0; i < this.children.length; i++) {
      const s = this.children[i].tick(ctx);
      if (s !== BT_STATUS.SUCCESS) return s;
    }
    return BT_STATUS.SUCCESS;
  }
}

export class Condition {
  constructor(fn) { this.fn = fn; }
  tick(ctx) { return this.fn(ctx) ? BT_STATUS.SUCCESS : BT_STATUS.FAILURE; }
}

export class Action {
  constructor(fn) { this.fn = fn; }
  tick(ctx) { return this.fn(ctx); }
}

/**
 * Picks the highest-scoring utility action from an array of { key, score(ctx) }.
 */
export function pickBestUtility(options, ctx) {
  let best = null;
  let bestScore = -Infinity;
  for (let i = 0; i < options.length; i++) {
    const s = options[i].score(ctx);
    if (s > bestScore) {
      bestScore = s;
      best = options[i];
    }
  }
  return { best, score: bestScore };
}
