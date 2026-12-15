#!/usr/bin/env node
/**
 * ALGER HOMTI Phase 2 — models_hd GLB optimizer (safe for GlbStreamLoader.java).
 *
 * GlbStreamLoader only ever consumes: meshes[0].primitives[0] attributes
 * POSITION / NORMAL / TEXCOORD_0, its indices, the primitive's material and
 * that material's baseColorTexture image (decoded via BitmapFactory).
 * Everything else in a fetched CC0 GLB is invisible to the game at runtime:
 *
 *   - primitive attributes beyond POSITION/NORMAL/TEXCOORD_0 (TANGENTS,
 *     COLOR_*, TEXCOORD_1+, JOINTS/WEIGHTS, ...) are dropped
 *   - material texture slots other than baseColorTexture (normal / AO /
 *     emissive / metallic-roughness maps) are cleared — the loader applies
 *     per-model metallic/roughness scalars from manifest.json instead
 *   - then lossless-for-us passes: dedup(), weld() (exact duplicates only)
 *     and prune() to drop orphaned accessors/bufferViews/textures/images
 *
 * Structure (nodes/meshes/primitives) is preserved so glTF validity and the
 * asset_integrity glTF header gate stay intact.
 *
 * Usage: node optimize_glb.mjs <input.glb> <output.glb>
 * Exit:  0 on success (output written), 1 on read/write failure (caller keeps
 *        the original file).
 */
import { NodeIO } from '@gltf-transform/core';
import { ALL_EXTENSIONS } from '@gltf-transform/extensions';
import { dedup, prune, weld } from '@gltf-transform/functions';
import * as fs from 'node:fs';

const [inp, outp] = process.argv.slice(2);
if (!inp || !outp) {
  console.error('[GLBOPT] usage: optimize_glb.mjs <in.glb> <out.glb>');
  process.exit(2);
}

const KEEP_SEMANTICS = new Set(['POSITION', 'NORMAL', 'TEXCOORD_0']);

const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
let doc;
try {
  doc = await io.read(inp);
} catch (err) {
  console.error(`[GLBOPT] READ_FAIL ${inp}: ${err.message}`);
  process.exit(1);
}

const root = doc.getRoot();
let attrDropped = 0;
let texCleared = 0;

for (const mesh of root.listMeshes()) {
  for (const prim of mesh.listPrimitives()) {
    for (const sem of prim.listSemantics()) {
      if (!KEEP_SEMANTICS.has(sem)) {
        prim.setAttribute(sem, null);
        attrDropped++;
      }
    }
  }
}

for (const mat of root.listMaterials()) {
  if (mat.getNormalTexture()) { mat.setNormalTexture(null); texCleared++; }
  if (mat.getOcclusionTexture()) { mat.setOcclusionTexture(null); texCleared++; }
  if (mat.getEmissiveTexture()) { mat.setEmissiveTexture(null); texCleared++; }
  if (mat.getMetallicRoughnessTexture()) { mat.setMetallicRoughnessTexture(null); texCleared++; }
}

try {
  await doc.transform(dedup(), weld(), prune());
} catch (err) {
  console.error(`[GLBOPT] TRANSFORM_FAIL ${inp}: ${err.message}`);
  process.exit(1);
}

const before = fs.statSync(inp).size;
try {
  await io.write(outp, doc);
} catch (err) {
  console.error(`[GLBOPT] WRITE_FAIL ${outp}: ${err.message}`);
  process.exit(1);
}
const after = fs.statSync(outp).size;
console.log(
  `[GLBOPT] ${inp.split('/').pop()} ${before} -> ${after} bytes ` +
  `(-${(((before - after) / before) * 100).toFixed(1)}%) attrs_dropped=${attrDropped} tex_slots_cleared=${texCleared}`
);
