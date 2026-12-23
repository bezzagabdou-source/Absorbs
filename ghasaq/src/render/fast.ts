import type * as THREE from 'three/webgpu'; import type { N } from './env.ts';
/** Short road from "this mesh is visible" to the graphics chip.
 *  three re-checks every property, node and buffer of every object in every pass. The city never changes any of them: only which copies are visible, and that lives in the instance buffers. So once a mesh has been drawn in a pass, its prepared draw is kept and replayed. */
let epoch = 1; /** something global changed (time of day, weather, quality): prepare everything once more */ export const refreshAll = () => { epoch++; };
/** Getting a mesh ready for its first picture (shader, textures, shape) is slow. Only so many milliseconds of it fit in a frame; the rest wait for the next one, so nothing new can ever freeze the picture. */
export const intake = { budget: 5, spent: 0, waiting: 0, late: false };
interface Slot { ctx: unknown; mat: unknown; src: unknown; lights: unknown; pass: unknown; ro: N; mon: N; epoch: number; mv: number }
export function installFastPath(renderer: THREE.WebGPURenderer) {
  const r = renderer as N, slow = r._renderObjectDirect as (...a: N[]) => void; const seen = new WeakMap<object, number>(); let warm = 0;
  /* the driver links the shader on its own thread; three skips the mesh until it is done instead of standing still */
  const P = r._pipelines, get = P.getForRender.bind(P); P.getForRender = (ro: N, p: N = null) => get(ro, p ?? (intake.late ? [] : null));
  const fast = function (object: N, material: N, scene: N, camera: N, lights: N, group: N, clip: N, pass: N) {
    const quick = object.userData.fast === true; if ((!quick && object.userData.late !== true) || r._currentRenderBundle !== null) return slow.call(r, object, material, scene, camera, lights, group, clip, pass); const src = r._currentSourceMaterial, ctx = r._currentRenderContext; const list: Slot[] = (object.__slots ??= []); let s: Slot | undefined; for (let i = 0; i < list.length; i++) { const q = list[i]; if (q.ctx === ctx && q.mat === material && q.src === src && q.lights === lights && q.pass === pass) { s = q; break; } }
    const mv = (src ?? material).version; if (quick && s && s.epoch === epoch && s.mv === mv) { const ro = s.ro, id = r._nodes.nodeFrame.renderId; ro.camera = camera; /* values shared by the whole frame are refreshed by the first draw of each shader in a pass */ if (seen.get(s.mon) !== id) { seen.set(s.mon, id); r._nodes.updateBefore(ro); r._nodes.updateForRender(ro); r._bindings.updateSharedForRender(ro); } r.backend.draw(ro, r.info); return; }
    if (!s && intake.spent >= intake.budget) { intake.waiting++; return; } const t0 = performance.now();
    const was = intake.late; intake.late = true; try { slow.call(r, object, material, scene, camera, lights, group, clip, pass); } finally { intake.late = was; } if (!s) intake.spent += performance.now() - t0; const ro = r._objects.get(object, material, scene, camera, lights, ctx, clip, pass); if (!r._pipelines.isReady(ro)) { intake.waiting++; return; } if (s && !quick) return; const mon = ro.getMonitor(); if (s) { s.ro = ro; s.mon = mon; s.epoch = epoch; s.mv = mv; } else list.push({ ctx, mat: material, src, lights, pass, ro, mon, epoch, mv }); warm++; };
  r._renderObjectDirect = fast; r._handleObjectFunction = r._handleObjectFunction === slow ? fast : r._handleObjectFunction;
}
/** sends a changed instance buffer to the graphics chip; the fast path no longer looks for changes itself */
export function upload(renderer: THREE.WebGPURenderer, a: THREE.BufferAttribute) { const d = (renderer as N)._attributes; if (d.get(a).version === undefined) return; d.update(a, 1); }
