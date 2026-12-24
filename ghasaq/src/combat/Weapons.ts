import * as THREE from 'three/webgpu'; import { mergeUv, type Assets } from '../core/assets.ts'; import { objectMaterial } from '../render/materials.ts'; import type { Hold } from './Pose.ts';
export type GunId = 'pistol' | 'rifle' | 'sniper';
export interface Gun { id: GunId; name: string; mag: number; /** shots per second */ rate: number; auto: boolean; damage: number; /** cone in radians */ spread: number; kick: number; reload: number; range: number; /** how far it is heard */ loud: number; zoom: number; hold: Hold; muzzle: [number, number, number]; sound: string }
export const GUNS: Record<GunId, Gun> = {
  pistol: { id: 'pistol', name: 'مسدس كاتم', mag: 15, rate: 5.5, auto: false, damage: 36, spread: 0.008, kick: 0.012, reload: 1.3, range: 60, loud: 9, zoom: 46, hold: { long: false, out: 0, left: [0.045, -0.055, -0.05] }, muzzle: [0, 0.072, 0.3], sound: 'pistol' },
  rifle: { id: 'rifle', name: 'رشاش MX', mag: 32, rate: 10.5, auto: true, damage: 27, spread: 0.013, kick: 0.0085, reload: 1.9, range: 130, loud: 65, zoom: 40, hold: { long: true, out: 0.27, left: [0.03, -0.035, 0.2] }, muzzle: [0, 0.07, 0.635], sound: 'rifle' },
  sniper: { id: 'sniper', name: 'قناصة LR', mag: 6, rate: 1.1, auto: false, damage: 150, spread: 0.0012, kick: 0.05, reload: 2.4, range: 260, loud: 40, zoom: 17, hold: { long: true, out: 0.37, left: [0.03, -0.035, 0.19] }, muzzle: [0, 0.06, 1.1], sound: 'sniper' } };
/** the source models are a little larger than life */
const SIZE: Record<GunId, number> = { pistol: 0.8, rifle: 0.84, sniper: 0.86 };
/** the three weapon models, loaded once and shared by everybody who carries one */
export class Armory { private a: Assets; private m = new Map<GunId, Promise<{ geo: THREE.BufferGeometry; mat: THREE.Material }>>(); constructor(a: Assets) { this.a = a; }
  private get(id: GunId) { let p = this.m.get(id); if (!p) this.m.set(id, (p = (async () => { const t = (k: string) => this.a.texture(`models/guns/${id}_${k}.ktx2`); const [g, c, n, r] = await Promise.all([this.a.model(`models/guns/${id}.glb`), t('c'), t('n'), t('r')]); const geo = mergeUv(Object.values(g).flat()); geo.rotateY(Math.PI / 2); geo.scale(SIZE[id], SIZE[id], SIZE[id]); return { geo, mat: objectMaterial({ map: c, nor: n, rm: r, rough: 1, metal: 0.85, fam: 'gun' }) }; })())); return p; }
  async make(id: GunId) { const { geo, mat } = await this.get(id); const m = new THREE.Mesh(geo, mat); m.castShadow = m.receiveShadow = true; m.name = 'gun-' + id; m.frustumCulled = false; m.userData.late = true; return m; } }
