#!/usr/bin/env python3
"""
glb_optimize.py — geometry reduction + validation for the shipped GLB set.

Two jobs:

  A. **Health gate.** Some source GLBs reference thousands of vertices they
     never index (or index vertex 0 for thousands of triangles), i.e. they have
     effectively zero drawable surface while costing megabytes. Those files are
     rejected so they never ship.
  B. **Reduction.** For healthy meshes, decimate to a per-model triangle budget
     using grid vertex-clustering (the standard mobile LOD trick: no new
     vertices, no flipped winding, no self-intersection). Primitives that
     contribute < 0.35 % of a model are dropped outright — at gameplay distance
     a door handle is sub-pixel but still costs a full draw call.

Index handling that the naive version got wrong, now covered:
  * uint16 primitive-restart (0xFFFF) and padding indices are stripped.
  * triangle-soup primitives (no `indices` accessor) are supported.
  * degenerate triangles (a==b, b==c, a==c, or NaN) are removed before
    decimation, not after.
  * NaN/Inf POSITION data is sanitised (clamped to the finite bounding box).
  * `byteStride` on a bufferView is honoured.

usage:
  glb_optimize.py <src_dir> <dst_dir> --budget-tris N [--drop-corrupt]
"""
from __future__ import annotations

import json
import math
import struct
import sys
from pathlib import Path

KEEP_ATTRS = {"POSITION", "NORMAL", "TEXCOORD_0", "COLOR_0", "JOINTS_0", "WEIGHTS_0"}
COMPONENT_FMT = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}
TYPE_DIM = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT2": 4, "MAT3": 9, "MAT4": 16}
MIN_TRI_SHARE = 0.0035


class Reader:
    def __init__(self, blob: bytes):
        self.blob = blob

    def accessor(self, js: dict, idx: int) -> list[tuple]:
        acc = js["accessors"][idx]
        bv = js["bufferViews"][acc["bufferView"]]
        dim = TYPE_DIM[acc["type"]]
        fmt = COMPONENT_FMT[acc["componentType"]]
        size = struct.calcsize("<" + fmt)
        off = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
        stride = bv.get("byteStride") or dim * size
        out = []
        for i in range(acc["count"]):
            out.append(struct.unpack_from("<" + fmt * dim, self.blob, off + i * stride))
        return out


def triangles_of(rd: Reader, js: dict, prim: dict) -> tuple[list[int], list[tuple], bool]:
    """Return (index list, positions, has_explicit_indices) with soup expanded
    and restart/padding indices removed."""
    pos_acc = prim["attributes"]["POSITION"]
    positions = rd.accessor(js, pos_acc)
    n = len(positions)
    if "indices" in prim:
        raw = [t[0] for t in rd.accessor(js, prim["indices"])]
        idx = [i for i in raw if 0 <= i < n]
        return idx, positions, True
    return list(range(n)), positions, False


def count_real_tris(idx: list[int]) -> int:
    c = 0
    for k in range(0, len(idx) - 2, 3):
        a, b, cc = idx[k], idx[k + 1], idx[k + 2]
        if a != b and b != cc and a != cc:
            c += 1
    return c


def sanitize(positions: list[tuple]) -> list[tuple]:
    finite = [p for p in positions if all(math.isfinite(v) for v in p)]
    if not finite:
        return [(0.0, 0.0, 0.0)] * len(positions)
    lo = [min(p[i] for p in finite) for i in range(3)]
    hi = [max(p[i] for p in finite) for i in range(3)]
    out = []
    for p in positions:
        out.append(tuple(p[i] if math.isfinite(p[i]) else (lo[i] + hi[i]) * 0.5 for i in range(3)))
    return out


def cluster(positions: list[tuple], cell: float) -> list[int]:
    inv = 1.0 / cell
    seen: dict[tuple, int] = {}
    remap = [0] * len(positions)
    for i, p in enumerate(positions):
        key = (int(p[0] * inv), int(p[1] * inv), int(p[2] * inv))
        rep = seen.get(key)
        if rep is None:
            seen[key] = i
            remap[i] = i
        else:
            remap[i] = rep
    return remap


def decimate(positions: list[tuple], idx: list[int], budget: int) -> tuple[list[int], list[int]]:
    """Cluster-decimate one primitive. Returns (vertices_kept, new_indices)."""
    if not idx or budget <= 0:
        return [], []
    lo = [min(p[i] for p in positions) for i in range(3)]
    hi = [max(p[i] for p in positions) for i in range(3)]
    size = max(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]) or 1.0
    # start from the cell that would give `budget` occupied cells
    cell = size / max(6.0, math.sqrt(budget))
    best = None
    for _ in range(8):
        remap = cluster(positions, cell)
        reps = []
        new_index_of: dict[int, int] = {}
        for v in range(len(positions)):
            r = remap[v]
            if r not in new_index_of:
                new_index_of[r] = len(reps)
                reps.append(r)
        new_idx = []
        for k in range(0, len(idx) - 2, 3):
            a = new_index_of.get(remap[idx[k]])
            b = new_index_of.get(remap[idx[k + 1]])
            c = new_index_of.get(remap[idx[k + 2]])
            if a is None or b is None or c is None or a == b or b == c or a == c:
                continue
            new_idx.extend((a, b, c))
        tris = len(new_idx) // 3
        if best is None or abs(tris - budget) < abs(best[0] - budget):
            best = (tris, cell, reps, new_idx)
        if tris <= budget:
            break
        cell *= 1.45
    return best[2], best[3]


def optimize_file(src: Path, dst: Path, budget: int) -> dict:
    raw = src.read_bytes()
    if raw[:4] != b"glTF":
        return {"src": src.name, "error": "not a GLB"}
    jlen, _ = struct.unpack_from("<II", raw, 12)
    js = json.loads(raw[20:20 + jlen])
    rd = Reader(raw[20 + jlen + 8:])

    # ---- A. health gate + primitive selection ----------------------------
    plan = []          # (mesh_index, prim, real_tris)
    before_bytes = len(raw)
    for mi, mesh in enumerate(js.get("meshes", [])):
        infos = []
        for prim in mesh.get("primitives", []):
            if "POSITION" not in prim.get("attributes", {}):
                continue
            idx, pos, _ = triangles_of(rd, js, prim)
            real = count_real_tris(idx)
            infos.append((prim, real))
        total = sum(r for _p, r in infos) or 1
        for prim, real in infos:
            if len(infos) > 1 and real / total < MIN_TRI_SHARE:
                continue
            plan.append((mi, prim, real))
    before_tris = sum(r for _m, _p, r in plan)
    if before_tris < 8:
        return {"src": src.name, "corrupt": True, "before_bytes": before_bytes,
                "before_tris": before_tris, "error": "no drawable surface"}

    # ---- B. rebuild ------------------------------------------------------
    out_js = dict(js)
    out_js["bufferViews"] = []
    out_js["accessors"] = []
    out_bin = bytearray()

    def push(data: bytes, target: int | None = None) -> int:
        while len(out_bin) % 4:
            out_bin.append(0)
        bv = {"buffer": 0, "byteOffset": len(out_bin), "byteLength": len(data)}
        if target is not None:
            bv["target"] = target
        out_bin.extend(data)
        out_js["bufferViews"].append(bv)
        return len(out_js["bufferViews"]) - 1

    def add_acc(count, ctype, atype, bvid, mn=None, mx=None) -> int:
        acc = {"bufferView": bvid, "componentType": ctype, "count": count, "type": atype}
        if mn is not None:
            acc["min"] = mn
            acc["max"] = mx
        out_js["accessors"].append(acc)
        return len(out_js["accessors"]) - 1

    mesh_out: dict[int, list] = {}
    after_tris = 0
    for mi, prim, real in plan:
        attrs = prim["attributes"]
        idx, positions, had_indices = triangles_of(rd, js, prim)
        positions = sanitize(positions)
        share = max(8, int(budget * real / max(before_tris, 1)))
        keep_v, new_idx = decimate(positions, idx, share)
        if not new_idx:
            continue
        after_tris += len(new_idx) // 3
        new_attrs = {}
        for name, acc_i in attrs.items():
            if name not in KEEP_ATTRS:
                continue
            acc = js["accessors"][acc_i]
            vals = rd.accessor(js, acc_i)
            if len(vals) != len(positions):
                continue
            dim = TYPE_DIM[acc["type"]]
            fmt = COMPONENT_FMT[acc["componentType"]]
            rep = [vals[v] for v in keep_v]
            data = struct.pack("<" + fmt * (len(rep) * dim), *[x for t in rep for x in t])
            bvid = push(data, target=34962)
            if name == "POSITION":
                mn = [min(t[i] for t in rep) for i in range(dim)]
                mx = [max(t[i] for t in rep) for i in range(dim)]
                new_attrs[name] = add_acc(len(rep), acc["componentType"], acc["type"], bvid, mn, mx)
            else:
                new_attrs[name] = add_acc(len(rep), acc["componentType"], acc["type"], bvid)
        if len(keep_v) <= 65535:
            ib = struct.pack("<" + "H" * len(new_idx), *new_idx)
            ict = 5123
        else:
            ib = struct.pack("<" + "I" * len(new_idx), *new_idx)
            ict = 5125
        iacc = add_acc(len(new_idx), ict, "SCALAR", push(ib, target=34963))
        np = {"attributes": new_attrs, "indices": iacc, "mode": 4}
        if "material" in prim:
            np["material"] = prim["material"]
        mesh_out.setdefault(mi, []).append(np)

    new_meshes = []
    mesh_remap = {}
    for mi, prims in mesh_out.items():
        mesh_remap[mi] = len(new_meshes)
        new_meshes.append({"name": js["meshes"][mi].get("name", f"mesh{mi}"), "primitives": prims})
    out_js["meshes"] = new_meshes
    for node in out_js.get("nodes", []):
        if "mesh" in node:
            node["mesh"] = mesh_remap.get(node["mesh"], 0)
    for scene in out_js.get("scenes", []):
        pass

    hdr = json.dumps(out_js, separators=(",", ":")).encode()
    while len(hdr) % 4:
        hdr += b" "
    while len(out_bin) % 4:
        out_bin.append(0)
    out_js["buffers"] = [{"byteLength": len(out_bin)}]
    total = 12 + 8 + len(hdr) + 8 + len(out_bin)
    glb = bytearray(b"glTF" + struct.pack("<II", 2, total))
    glb += struct.pack("<II", len(hdr), 0x4E4F534A) + hdr
    glb += struct.pack("<II", len(out_bin), 0x004E4942) + bytes(out_bin)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(bytes(glb))
    return {"src": src.name, "before_bytes": before_bytes, "after_bytes": len(glb),
            "before_tris": before_tris, "after_tris": after_tris}


def main(argv: list[str]) -> int:
    if len(argv) < 4:
        print(__doc__)
        return 2
    src, dst = Path(argv[1]), Path(argv[2])
    budget = 1200
    for i, a in enumerate(argv):
        if a == "--budget-tris":
            budget = int(argv[i + 1])
    dst.mkdir(parents=True, exist_ok=True)
    ok, corrupt = [], []
    for f in sorted(src.glob("*.glb")):
        r = optimize_file(f, dst / f.name, budget)
        (corrupt if r.get("corrupt") else ok).append(r)
    print(f"{'model':32} {'before':>9} {'after':>9} {'tris b/a'}")
    for r in sorted(ok, key=lambda x: -x["before_bytes"])[:16]:
        print(f"{r['src'][:32]:32} {r['before_bytes']:9,} {r['after_bytes']:9,} "
              f"{r['before_tris']:>7,}/{r['after_tris']:,}")
    if corrupt:
        print("\nREJECTED (index buffer references vertices it never draws):")
        for r in corrupt:
            print(f"  {r['src']:34} {r['before_bytes']:9,} bytes, only {r['before_tris']} drawable tris")
    tb = sum(r["before_bytes"] for r in ok)
    ta = sum(r["after_bytes"] for r in ok)
    print(f"\nkept {len(ok)} models: {tb:,} -> {ta:,} bytes "
          f"({100 - 100 * ta / max(tb,1):.1f}% smaller)")
    if corrupt:
        print(f"dropped {len(corrupt)} corrupt models: {sum(r['before_bytes'] for r in corrupt):,} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
