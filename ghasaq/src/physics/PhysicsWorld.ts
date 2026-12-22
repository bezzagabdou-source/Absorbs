import RAPIER from '@dimforge/rapier3d-compat';
import earcut from 'three/src/extras/lib/earcut.js';
import { G, Vehicle } from './Vehicle.ts';
import type { City, Placement, V2 } from '../world/layout.ts';
export const STEP = 1 / 120; const LIGHT: Record<string, [number, number, number, number]> = { can: [0.3, 0.49, 0.27, 14], bin_green: [0.32, 0.55, 0.27, 16], bin_blue: [0.32, 0.55, 0.27, 16], trashbag: [0.36, 0.38, 0.4, 7], cone: [0.14, 0.26, 0.14, 4] };
export interface Loose { place: Placement; body: RAPIER.RigidBody; h: number; moved: boolean }
export interface Hit { force: number; x: number; y: number; z: number; other: 'solid' | 'car' | 'prop' }
export class PhysicsWorld {
  world!: RAPIER.World; loose: Loose[] = []; hits: Hit[] = []; private queue!: RAPIER.EventQueue; private grid = new Map<number, V2[][]>(); readonly R = RAPIER; private city: City;
  private constructor(city: City) { this.city = city; }
  static async create(city: City) { await RAPIER.init(); const p = new PhysicsWorld(city); p.build(); return p; }
  private build() {
    const R = RAPIER, w = (this.world = new R.World({ x: 0, y: -9.81, z: 0 })); w.timestep = STEP; w.integrationParameters.numSolverIterations = 6; this.queue = new R.EventQueue(true); const fix = w.createRigidBody(R.RigidBodyDesc.fixed());
    w.createCollider(R.ColliderDesc.cuboid(900, 5, 900).setTranslation(0, -5, 0).setFriction(0.7).setCollisionGroups(G.ground), fix);
    // pavements: a flat top 14 cm above the road with a sloped kerb face, so wheels climb instead of snagging
    const slab = (loop: V2[], hole?: V2[]) => { const n = loop.length; const flat = [...loop, ...(hole ?? [])].flat(); const tri = earcut(flat, hole ? [n] : undefined, 2) as number[]; const pos: number[] = []; for (const p of [...loop, ...(hole ?? [])]) pos.push(p[0], 0.14, p[1]); const idx: number[] = []; for (let i = 0; i < tri.length; i += 3) { const [a, b, c] = [tri[i], tri[i + 1], tri[i + 2]]; const s = (pos[b * 3] - pos[a * 3]) * (pos[c * 3 + 2] - pos[a * 3 + 2]) - (pos[b * 3 + 2] - pos[a * 3 + 2]) * (pos[c * 3] - pos[a * 3]); if (s > 0) idx.push(a, c, b); else idx.push(a, b, c); }
      const skirt = (l: V2[], out: number, base: number) => { const s0 = pos.length / 3; l.forEach((p, i) => { const a = l[(i + l.length - 1) % l.length], b = l[(i + 1) % l.length], dx = b[0] - a[0], dz = b[1] - a[1], m = Math.hypot(dx, dz) || 1; pos.push(p[0] + (dz / m) * out, -0.02, p[1] - (dx / m) * out); }); for (let i = 0; i < l.length; i++) { const j = (i + 1) % l.length; idx.push(base + i, base + j, s0 + i, base + j, s0 + j, s0 + i); } }; skirt(loop, hole ? -0.22 : 0.22, 0); w.createCollider(R.ColliderDesc.trimesh(new Float32Array(pos), new Uint32Array(idx), R.TriMeshFlags.FIX_INTERNAL_EDGES).setFriction(0.7).setCollisionGroups(G.ground), fix); };
    for (const b of this.city.blocks) { slab(b.outer); if (b.district === 'residential' || b.district === 'park') { const k = b.i * 16 + b.j; this.grid.set(k, [b.inner]); } }
    slab(outward(this.city.outline, 40), this.city.outline);
    for (const s of this.city.solids) { const d = s.kind === 'pole' ? R.ColliderDesc.cylinder(s.h / 2, Math.min(s.hx, 0.45)) : R.ColliderDesc.cuboid(s.hx, s.h / 2 + 1, s.hz); w.createCollider(d.setTranslation(s.x, s.kind === 'pole' ? s.h / 2 : s.h / 2 - 1 + 0.14, s.z).setRotation({ x: 0, y: Math.sin(s.ry / 2), z: 0, w: Math.cos(s.ry / 2) }).setFriction(0.18).setRestitution(0.12).setCollisionGroups(G.solid), fix); }
    // second, taller wall behind the outer barriers: the edge of the world can never be crossed
    const o = outward(this.city.outline, 13.4); for (let i = 0; i < o.length; i++) { const a = o[i], b = o[(i + 1) % o.length], dx = b[0] - a[0], dz = b[1] - a[1], m = Math.hypot(dx, dz); if (m < 0.05) continue; const yaw = Math.atan2(-dz, dx); w.createCollider(R.ColliderDesc.cuboid(m / 2 + 0.4, 6, 0.5).setTranslation((a[0] + b[0]) / 2, 6, (a[1] + b[1]) / 2).setRotation({ x: 0, y: Math.sin(yaw / 2), z: 0, w: Math.cos(yaw / 2) }).setFriction(0.1).setCollisionGroups(G.solid), fix); }
    for (const p of this.city.places) { const l = LIGHT[p.type]; if (!l) continue; const b = w.createRigidBody(R.RigidBodyDesc.dynamic().setTranslation(p.x, p.y + l[1] + 0.01, p.z).setRotation({ x: 0, y: Math.sin(p.ry / 2), z: 0, w: Math.cos(p.ry / 2) }).setSleeping(true).setLinearDamping(0.35).setAngularDamping(0.8).setCcdEnabled(false)); w.createCollider(R.ColliderDesc.cuboid(l[0], l[1], l[2]).setMass(l[3]).setFriction(0.6).setRestitution(0.2).setCollisionGroups(G.prop), b); this.loose.push({ place: p, body: b, h: l[1], moved: false }); }
    w.step();
  }
  isGrass = (x: number, z: number) => { for (const [k, ls] of this.grid) { const b = this.city.blocks[(k & 15) * 6 + (k >> 4)]; if (Math.abs(b.c[0] - x) > 110 || Math.abs(b.c[1] - z) > 110) continue; for (const l of ls) if (inside(l, x, z)) return true; } return false; };
  step(player: Vehicle | null) {
    this.world.step(this.queue); this.queue.drainContactForceEvents(e => { if (!player) return; const c1 = this.world.getCollider(e.collider1()), c2 = this.world.getCollider(e.collider2()); if (!c1 || !c2) return; const pb = player.body.handle; const h1 = c1.parent()?.handle, h2 = c2.parent()?.handle; if (h1 !== pb && h2 !== pb) return; const o = h1 === pb ? c2 : c1; const g = o.collisionGroups() >>> 16; if (g & 1) return; const f = e.maxForceDirection(); const t = player.body.translation(); const s = (h1 === pb ? 1 : -1) * 1.2; this.hits.push({ force: e.maxForceMagnitude() / player.spec.mass, x: t.x + f.x * s, y: t.y + 0.6, z: t.z + f.z * s, other: g & 4 ? 'car' : g & 8 ? 'prop' : 'solid' }); });
  }
  /** distance a camera may move from a to b before touching a wall */
  clear(a: { x: number; y: number; z: number }, b: { x: number; y: number; z: number }) { const d = { x: b.x - a.x, y: b.y - a.y, z: b.z - a.z }; const L = Math.hypot(d.x, d.y, d.z) || 1; const h = this.world.castRay(new RAPIER.Ray(a, { x: d.x / L, y: d.y / L, z: d.z / L }), L + 0.4, true, undefined, G.cam); return h ? Math.max(0.25, (h.timeOfImpact - 0.4) / L) : 1; }
}
export function outward(l: V2[], d: number): V2[] { const n = l.length; return l.map((p, i) => { const a = l[(i + n - 1) % n], b = l[(i + 1) % n]; const dx = b[0] - a[0], dz = b[1] - a[1], m = Math.hypot(dx, dz) || 1; return [p[0] + (dz / m) * d, p[1] - (dx / m) * d] as V2; }); }
export function inside(l: V2[], x: number, z: number) { let c = false; for (let i = 0, j = l.length - 1; i < l.length; j = i++) if (l[i][1] > z !== l[j][1] > z && x < ((l[j][0] - l[i][0]) * (z - l[i][1])) / (l[j][1] - l[i][1]) + l[i][0]) c = !c; return c; }
