import type { GoalLogEntry, HudBanner, ShotKind, SurfaceType } from './types.ts';

export type GameEventMap = {
  kick: { power: number; kind: ShotKind; x: number; z: number; scuffed: boolean };
  bounce: { surface: SurfaceType; speed: number; x: number; y: number; z: number };
  wallHit: { speed: number; x: number; y: number; z: number; kind: 'wall' | 'car' | 'bin' | 'curb' | 'crate' | 'prop' | 'moving_car' };
  postHit: { speed: number; x: number; y: number; z: number; metal: boolean };
  tackle: { slide: boolean; x: number; z: number; won: boolean };
  fall: { x: number; z: number; intensity: number };
  save: { x: number; y: number; z: number; power: number };
  goal: { entry: GoalLogEntry };
  foulArgue: { x: number; z: number; phraseKey: string };
  trafficStart: { dir: 1 | -1; carName: string };
  trafficHonk: { x: number; z: number };
  trafficStopPlay: { x: number; z: number };
  trafficEnd: Record<string, never>;
  ballFetch: { x: number; z: number };
  skillMove: { x: number; z: number; move: string; nutmeg: boolean };
  whistle: { end: boolean };
  step: { surface: SurfaceType; sprint: boolean; x: number; z: number };
  callout: { key: string; x: number; z: number };
  banner: { banner: HudBanner };
  matchEnd: { score: [number, number]; won: boolean };
  uiClick: { accent?: boolean };
  unlock: { itemName: string };
};

type Listener<T> = (payload: T) => void;

export class EventBus {
  private listeners = new Map<string, Set<Listener<unknown>>>();

  on<K extends keyof GameEventMap>(event: K, fn: Listener<GameEventMap[K]>): () => void {
    let set = this.listeners.get(event as string);
    if (!set) {
      set = new Set();
      this.listeners.set(event as string, set);
    }
    const wrapped = fn as Listener<unknown>;
    set.add(wrapped);
    return () => {
      set?.delete(wrapped);
    };
  }

  emit<K extends keyof GameEventMap>(event: K, payload: GameEventMap[K]): void {
    const set = this.listeners.get(event as string);
    if (!set) return;
    for (const fn of set) {
      fn(payload);
    }
  }

  clear(): void {
    this.listeners.clear();
  }
}
