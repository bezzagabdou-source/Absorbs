// Shared helpers for the asset pipeline (glTF-Transform based).
import { NodeIO, getBounds, Document } from '@gltf-transform/core';
import { ALL_EXTENSIONS, KHRTextureBasisu } from '@gltf-transform/extensions';
import { dedup, flatten, join, weld, simplifyPrimitive, metalRough, palette, prune, quantize, meshopt, textureCompress, unpartition, dequantize, clearNodeTransform, unweld, joinPrimitives, transformMesh, compactPrimitive } from '@gltf-transform/functions';
import { MeshoptDecoder, MeshoptEncoder, MeshoptSimplifier } from 'meshoptimizer';
import draco from 'draco3dgltf';
import sharp from 'sharp';
import { encodeToKTX2 } from 'ktx2-encoder';
import fs from 'fs';
import path from 'path';
export const SRC = process.env.ASSET_SRC || path.resolve(import.meta.dirname, '../.assets/src');
export const OUT = process.env.ASSET_OUT || path.resolve(import.meta.dirname, '../public'); fs.mkdirSync(OUT, { recursive: true });
/** the phone app keeps the photos at a higher resolution than the web page: TEX_SCALE=2 */
const TS = +(process.env.TEX_SCALE || 1), TQ = +(process.env.TEX_QUALITY || 0);
await MeshoptDecoder.ready; await MeshoptEncoder.ready; await MeshoptSimplifier.ready;
export const io = new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({
  'meshopt.decoder': MeshoptDecoder, 'meshopt.encoder': MeshoptEncoder,
  'draco3d.decoder': await draco.createDecoderModule(),
});
const kcache = path.resolve(SRC, '../ktxcache'); fs.mkdirSync(kcache, { recursive: true });
const hash = b => { let h = 0xcbf29ce484222325n; for (let i = 0; i < b.length; i += 1 + (b.length >> 14)) h = BigInt.asUintN(64, (h ^ BigInt(b[i])) * 0x100000001b3n); return h.toString(16); };
/** Encode an image buffer to KTX2 (ETC1S or UASTC) at a bounded power-of-two size. */
export async function ktx(buf, { size = 1024, uastc = false, srgb = true, normal = false, quality = 160, alpha = true } = {}) {
  const meta = await sharp(buf).metadata();
  const po2 = v => Math.max(4, 2 ** Math.round(Math.log2(Math.min(v, size))));
  const w = po2(meta.width), h = po2(meta.height);
  const key = path.join(kcache, `${hash(buf)}_${buf.length}_${w}x${h}_${+uastc}${+srgb}${+normal}${quality}${+alpha}.ktx2`);
  if (fs.existsSync(key)) return fs.readFileSync(key);
  let im = sharp(buf).resize(w, h, { fit: 'fill' }); im = alpha ? im.ensureAlpha() : im.removeAlpha().ensureAlpha();
  const png = await im.png().toBuffer();
  const out = await encodeToKTX2(png, {
    isUASTC: uastc, generateMipmap: true, isPerceptual: srgb, isSetKTX2SRGBTransferFunc: srgb, isNormalMap: normal, qualityLevel: quality, needSupercompression: uastc, enableDebug: false,
    imageDecoder: async b => { const { data, info } = await sharp(b).ensureAlpha().raw().toBuffer({ resolveWithObject: true }); return { data: new Uint8Array(data), width: info.width, height: info.height }; },
  });
  fs.writeFileSync(key, out); return Buffer.from(out);
}
/** Convert every texture of a document to KTX2. */
export async function ktxDocument(doc, size = 1024, sizes = {}) {
  const root = doc.getRoot(); const ext = doc.createExtension(KHRTextureBasisu).setRequired(true); let n = 0;
  for (const t of root.listTextures()) {
    const slots = new Set(); for (const m of root.listMaterials()) { if (m.getBaseColorTexture() === t) slots.add('c'); if (m.getEmissiveTexture() === t) slots.add('e'); if (m.getNormalTexture() === t) slots.add('n'); if (m.getMetallicRoughnessTexture() === t || m.getOcclusionTexture() === t) slots.add('r'); }
    const img = t.getImage(); if (img && t.getMimeType() === 'image/ktx2') n++; if (!img || t.getMimeType() === 'image/ktx2') continue;
    const srgb = slots.has('c') || slots.has('e'), normal = slots.has('n') && !srgb;
    const st = await sharp(img).stats(); const alpha = srgb && !st.isOpaque;
    const max = TS * (sizes[t.getName()] ?? (normal || !srgb ? Math.min(size, 1024) / (size > 512 ? 2 : 1) : size));
    /* RAW_TEX=1: photographs stay photographs, the phone build compresses them itself */ if (process.env.RAW_TEX) { const meta = await sharp(img).metadata(); const p2 = v => Math.max(4, 2 ** Math.round(Math.log2(Math.min(v, max)))); let im = sharp(img).resize(p2(meta.width), p2(meta.height), { fit: 'fill', kernel: 'lanczos3' }); im = alpha ? im.ensureAlpha() : im.flatten({ background: '#000' }).removeAlpha(); t.setImage(new Uint8Array(await im.png({ compressionLevel: 3 }).toBuffer())).setMimeType('image/png'); n++; continue; }
    t.setImage(new Uint8Array(await ktx(Buffer.from(img), { size: max, srgb, normal, alpha, quality: TQ || (normal ? 200 : 150) }))).setMimeType('image/ktx2'); n++;
  }
  if (!n || process.env.RAW_TEX) ext.dispose();
}
export const tris = doc => doc.getRoot().listMeshes().reduce((a, m) => a + m.listPrimitives().reduce((b, p) => b + (p.getIndices()?.getCount() ?? p.getAttribute('POSITION').getCount()) / 3, 0), 0);
export const clean = async doc => { await doc.transform(dequantize(), unpartition(), metalRough(), dedup({ keepUniqueNames: true }), prune({ keepAttributes: false, keepLeaves: false })); };
/** Apply a world matrix so vertices are baked, all nodes become root children with identity transforms. */
export function bakeScene(doc) {
  const scene = doc.getRoot().listScenes()[0]; const jobs = [];
  scene.traverse(n => { if (n.getMesh()) jobs.push([n, n.getWorldMatrix(), n.getMesh()]); });
  for (const s of doc.getRoot().listSkins()) s.dispose();
  for (const j of jobs) { // every node gets its own copy first: instances share meshes and must not be transformed twice
    const me = j[2].clone(); for (const p of me.listPrimitives()) { me.removePrimitive(p); const q = p.clone(); for (const k of q.listSemantics()) q.setAttribute(k, q.getAttribute(k).clone()); if (q.getIndices()) q.setIndices(q.getIndices().clone()); me.addPrimitive(q); } j[0]._baked = me; }
  for (const [n, m] of jobs) transformMesh(n._baked, m);
  const out = []; for (const c of scene.listChildren()) scene.removeChild(c);
  for (const [n, , ] of jobs) { const k = doc.createNode(n.getName() || n.getParentNode?.()?.getName?.() || 'n').setMesh(n._baked); k.setExtras({ path: pathOf(n) }); scene.addChild(k); out.push(k); }
  return out;
}
function pathOf(n) { const p = []; let c = n; while (c && c.getName) { p.push(c.getName()); c = c.getParentNode?.(); } return p.join('/'); }
export function bounds(nodes) { const b = { min: [1e9, 1e9, 1e9], max: [-1e9, -1e9, -1e9] }; for (const n of nodes) { const q = getBounds(n); for (let i = 0; i < 3; i++) { b.min[i] = Math.min(b.min[i], q.min[i]); b.max[i] = Math.max(b.max[i], q.max[i]); } } return b; }
export { getBounds, Document, dedup, flatten, join, weld, simplifyPrimitive, metalRough, palette, prune, quantize, meshopt, textureCompress, unpartition, dequantize, unweld, joinPrimitives, transformMesh, compactPrimitive, MeshoptSimplifier, MeshoptEncoder, sharp, fs, path };
