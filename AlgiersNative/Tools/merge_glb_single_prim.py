#!/usr/bin/env python3
"""
merge_glb_single_prim.py — El Bahdja asset pipeline tool (v20)

Merge a multi-node / multi-material glTF 2.0 car/building GLB into ONE mesh with ONE
baked baseColor atlas (single primitive, single texture), because the engine's streaming
GLB loaders (GlbStreamLoader.java / GlbLoaderIOS.mm) decode exactly
meshes[0].primitives[0] with one albedo texture per slot.

Usage:
  python3 Tools/merge_glb_single_prim.py in.glb out.glb

Dependencies (not required for the game build itself):
  pip install pygltflib Pillow numpy

Notes:
- Positions/normals are transformed to the scene root (node TRS / matrices), normals via
  inverse-transpose. UVs are remapped into their source image's atlas cell (or a solid
  color cell when the source material has a plain baseColorFactor).
- The albedo atlas is written as a JPEG (sRGB, 4096x4096 default, quality 90).
- Output honours the engine decode caps: 160,000 vertices / 520,000 indices
  (checked, aborts otherwise).
- Source assets merged this way so far are all CC0 1.0 (public domain):
    Innerscene 3D Parts Library cars (via Wenhuaren5/car-dna public/models) and
    Spectral GT-RS (via JaronKBragg7337/spectral-gt-rs). See CREDITS.md.
"""
import sys, json, struct, math
import numpy as np
import pygltflib
from PIL import Image
import io

SCALAR, VEC2, VEC3, VEC4 = 'SCALAR', 'VEC2', 'VEC3', 'VEC4'
NCOMP = {SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4}
COMP = {5126: ('<f4', 4, False), 5125: ('<u4', 4, False), 5123: ('<u2', 2, True),
        5121: ('<u1', 1, True), 5122: ('<i2', 2, True), 5120: ('<i1', 1, True)}

def trs_matrix(node):
    if getattr(node, 'matrix', None) and len(node.matrix) == 16:
        return np.array(node.matrix, dtype=np.float64).reshape(4, 4).T  # glTF is column-major
    t = np.array(node.translation or [0, 0, 0], dtype=np.float64)
    r = node.rotation or [0, 0, 0, 1]
    s = np.array(node.scale or [1, 1, 1], dtype=np.float64)
    x, y, z, w = r
    R = np.array([
        [1 - 2 * (y * y + z * z), 2 * (x * y - z * w),     2 * (x * z + y * w)],
        [2 * (x * y + z * w),     1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w),     2 * (y * z + x * w),     1 - 2 * (x * x + y * y)],
    ], dtype=np.float64)
    M = np.eye(4)
    M[:3, :3] = R * s
    M[:3, 3] = t
    return M

def walk(g, node_idx, parent_mat, out):
    node = g.nodes[node_idx]
    mat = parent_mat @ trs_matrix(node)
    if node.mesh is not None:
        out.append((node.mesh, mat))
    for child in (node.children or []):
        walk(g, child, mat, out)

def read_accessor(g, blob, acc_idx):
    acc = g.accessors[acc_idx]
    bv = g.bufferViews[acc.bufferView]
    base = (bv.byteOffset or 0) + (acc.byteOffset or 0)
    ncomp = NCOMP[acc.type]
    fmt, csize, norm = COMP[acc.componentType]
    byte_stride = bv.byteStride if bv.byteStride else csize * ncomp
    arr = np.empty((acc.count, ncomp), dtype=np.float32)
    for i in range(acc.count):
        off = base + i * byte_stride
        vals = np.frombuffer(blob, dtype=fmt, count=ncomp, offset=off).astype(np.float32)
        if norm:
            if acc.componentType == 5122:
                vals = vals / 32767.0
            elif acc.componentType == 5123:
                vals = vals / 65535.0
            elif acc.componentType == 5120:
                vals = np.maximum(vals, -1.0) / 127.0
            elif acc.componentType == 5121:
                vals = vals / 255.0
        arr[i] = vals
    if acc.type == SCALAR:
        return arr[:, 0]
    return arr

def get_image_bytes(g, blob, img_idx):
    img = g.images[img_idx]
    if img.bufferView is not None:
        bv = g.bufferViews[img.bufferView]
        off = bv.byteOffset or 0
        return blob[off:off + bv.byteLength]
    if img.uri and img.uri.startswith('data:'):
        import base64
        return base64.b64decode(img.uri.split(',', 1)[1])
    raise RuntimeError('External images not supported: %r' % (img.uri,))

def basecolor_key(g, prim):
    m = g.materials[prim.material] if prim.material is not None else None
    p = m.pbrMetallicRoughness if m else None
    if p and p.baseColorTexture is not None:
        tex = g.textures[p.baseColorTexture.index]
        if tex.source is not None:
            return ('img', tex.source)
    factor = tuple(p.baseColorFactor) if (p and p.baseColorFactor) else (1.0, 1.0, 1.0, 1.0)
    return ('factor', tuple(round(float(c), 4) for c in factor))

def main(src, dst, atlas_size=4096, jpeg_quality=90):
    g = pygltflib.GLTF2().load(src)
    blob = g.binary_blob()
    scene = g.scenes[g.scene or 0]
    node_mesh = []
    for n in scene.nodes:
        walk(g, n, np.eye(4), node_mesh)
    print(f'meshes placed: {len(node_mesh)}')

    keys = {}
    for mesh_idx, _ in node_mesh:
        for prim in g.meshes[mesh_idx].primitives:
            if prim.attributes.POSITION is None:
                continue
            keys.setdefault(basecolor_key(g, prim), None)
    keys = list(keys.keys())
    print(f'unique baseColor sources: {len(keys)}')

    cell_px = atlas_size // math.ceil(math.sqrt(max(1, len(keys))))
    cols = math.ceil(atlas_size / cell_px)
    atlas = Image.new('RGB', (atlas_size, atlas_size), (128, 128, 128))
    cell_of = {}
    for i, key in enumerate(keys):
        col, row = i % cols, i // cols
        if key[0] == 'factor':
            rgb = tuple(int(max(0.0, min(1.0, c)) * 255) for c in key[1][:3])
            cell = Image.new('RGB', (cell_px, cell_px), rgb)
        else:
            raw = get_image_bytes(g, blob, key[1])
            cell = Image.open(io.BytesIO(raw)).convert('RGB').resize((cell_px, cell_px), Image.LANCZOS)
        atlas.paste(cell, (col * cell_px, row * cell_px))
        cell_of[key] = (col, row)
    rows = math.ceil(len(keys) / cols)
    su, sv = 1.0 / cols, 1.0 / rows
    inset = 0.002

    P, N, UV, IDX = [], [], [], []
    voff = 0
    for mesh_idx, M in node_mesh:
        nm = M[:3, :3]
        det = abs(np.linalg.det(nm))
        nmat = np.linalg.inv(nm).T if det > 1e-12 else nm
        for prim in g.meshes[mesh_idx].primitives:
            if prim.attributes.POSITION is None:
                continue
            pos = read_accessor(g, blob, prim.attributes.POSITION).astype(np.float64)
            pos4 = np.concatenate([pos, np.ones((pos.shape[0], 1))], axis=1) @ M.T
            pos = pos4[:, :3]
            if prim.attributes.NORMAL is not None:
                nrm = read_accessor(g, blob, prim.attributes.NORMAL).astype(np.float64) @ nmat.T
                ln = np.linalg.norm(nrm, axis=1, keepdims=True)
                ln[ln == 0.0] = 1.0
                nrm = nrm / ln
            else:
                nrm = np.tile(np.array([[0.0, 1.0, 0.0]]), (pos.shape[0], 1))
            if prim.attributes.TEXCOORD_0 is not None:
                uv = read_accessor(g, blob, prim.attributes.TEXCOORD_0).astype(np.float64)
            else:
                uv = np.zeros((pos.shape[0], 2), dtype=np.float64)
            col, row = cell_of[basecolor_key(g, prim)]
            uv2 = np.empty_like(uv)
            uv2[:, 0] = (uv[:, 0] % 1.0) * (su * (1.0 - 2 * inset)) + inset * su + col * su
            uv2[:, 1] = (uv[:, 1] % 1.0) * (sv * (1.0 - 2 * inset)) + inset * sv + row * sv
            if prim.indices is not None:
                idx = read_accessor(g, blob, prim.indices).astype(np.int64).reshape(-1)
            else:
                idx = np.arange(pos.shape[0], dtype=np.int64)
            P.append(pos.astype(np.float32))
            N.append(nrm.astype(np.float32))
            UV.append(uv2.astype(np.float32))
            IDX.append(idx + voff)
            voff += pos.shape[0]
    P = np.concatenate(P); N = np.concatenate(N); UV = np.concatenate(UV); IDX = np.concatenate(IDX)
    print(f'merged: verts={P.shape[0]} tris={len(IDX) // 3} indices={len(IDX)}')
    if P.shape[0] > 160000 or len(IDX) > 520000:
        sys.exit('merged mesh exceeds engine decode caps (160k verts / 520k indices)')

    pos_b = P.tobytes(); nrm_b = N.tobytes(); uv_b = UV.tobytes(); idx_b = IDX.astype('<u4').tobytes()
    bio = io.BytesIO()
    atlas.save(bio, 'JPEG', quality=jpeg_quality, optimize=True)
    img_b = bio.getvalue()

    bvs, accs = [], []

    def add_bv(data, target=None):
        off = sum(bv['byteLength'] + (4 - bv['byteLength'] % 4) % 4 for bv in bvs)
        bv = {'buffer': 0, 'byteOffset': off, 'byteLength': len(data)}
        if target:
            bv['target'] = target
        bvs.append(bv)
        return len(bvs) - 1

    bv_pos = add_bv(pos_b, 34962)
    bv_nrm = add_bv(nrm_b, 34962)
    bv_uv = add_bv(uv_b, 34962)
    bv_idx = add_bv(idx_b, 34963)
    bv_img = add_bv(img_b)
    bin_blob = b''.join(c + b'\x00' * ((4 - len(c) % 4) % 4) for c in (pos_b, nrm_b, uv_b, idx_b, img_b))

    def add_acc(bv_i, ctype, count, type_, minmax=None):
        a = {'bufferView': bv_i, 'componentType': ctype, 'count': count, 'type': type_}
        if minmax is not None:
            a['min'], a['max'] = minmax
        accs.append(a)
        return len(accs) - 1

    a_pos = add_acc(bv_pos, 5126, P.shape[0], 'VEC3', (P.min(axis=0).tolist(), P.max(axis=0).tolist()))
    a_nrm = add_acc(bv_nrm, 5126, N.shape[0], 'VEC3')
    a_uv = add_acc(bv_uv, 5126, UV.shape[0], 'VEC2')
    a_idx = add_acc(bv_idx, 5125, len(IDX), 'SCALAR')
    gltf = {
        'asset': {'version': '2.0', 'generator': 'ElBahdja merge_glb_single_prim.py'},
        'scene': 0,
        'scenes': [{'nodes': [0]}],
        'nodes': [{'mesh': 0, 'name': 'MergedMesh'}],
        'meshes': [{'primitives': [{'attributes': {'POSITION': a_pos, 'NORMAL': a_nrm, 'TEXCOORD_0': a_uv},
                                     'indices': a_idx, 'material': 0, 'mode': 4}]}],
        'materials': [{'name': 'baked_basecolor',
                       'pbrMetallicRoughness': {'baseColorTexture': {'index': 0},
                                                'metallicFactor': 0.35, 'roughnessFactor': 0.38},
                       'doubleSided': True, 'alphaMode': 'OPAQUE'}],
        'textures': [{'source': 0, 'sampler': 0}],
        'images': [{'bufferView': bv_img, 'mimeType': 'image/jpeg', 'name': 'atlas.jpg'}],
        'samplers': [{'magFilter': 9729, 'minFilter': 9987, 'wrapS': 10497, 'wrapT': 10497}],
        'accessors': accs,
        'bufferViews': bvs,
        'buffers': [{'byteLength': len(bin_blob)}],
    }
    js = json.dumps(gltf, separators=(',', ':')).encode('utf-8')
    js += b' ' * ((4 - len(js) % 4) % 4)
    total = 12 + 8 + len(js) + 8 + len(bin_blob)
    with open(dst, 'wb') as f:
        f.write(struct.pack('<III', 0x46546C67, 2, total))
        f.write(struct.pack('<II', len(js), 0x4E4F534A))
        f.write(js)
        f.write(struct.pack('<II', len(bin_blob), 0x004E4942))
        f.write(bin_blob)
    print(f'wrote {dst} ({total / 1024 / 1024:.2f} MB)')

if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit('usage: merge_glb_single_prim.py in.glb out.glb')
    main(sys.argv[1], sys.argv[2])
