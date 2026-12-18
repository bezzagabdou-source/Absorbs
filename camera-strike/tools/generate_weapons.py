#!/usr/bin/env python3
"""Camera Strike — procedural weapon & prop model generator.

Generates original, stylized sci-fi blaster models as glTF 2.0 binary
(.glb) files. Everything in this file is authored from scratch for this
project (see ASSET_LICENSES.md) — no third-party geometry is used.

Usage:
    python3 tools/generate_weapons.py

Output:
    app/src/main/assets/weapons/*.glb   (12 weapons + training target)

Design notes
------------
* Weapons are built from axis-aligned boxes and Z-aligned cylinders —
  a deliberate "toy / energy blaster" silhouette, never a real firearm.
* Every model faces -Z (the Filament camera's forward direction) with
  the grip near the origin, so the view-model can be parented directly
  to the camera entity.
* One small shared PBR material palette; gltfio caches compiled
  materials across all models at load time.
"""

from __future__ import annotations

import json
import math
import os
import struct
import sys

# ---------------------------------------------------------------------------
# Material palette: name -> (baseColor, emissive, metallic, roughness)
# ---------------------------------------------------------------------------
PALETTE = {
    "dark":    ((0.10, 0.11, 0.16, 1.0), (0.00, 0.00, 0.00), 0.15, 0.55),
    "steel":   ((0.42, 0.45, 0.52, 1.0), (0.00, 0.00, 0.00), 0.85, 0.35),
    "cyan":    ((0.00, 0.55, 0.65, 1.0), (0.00, 0.85, 1.00), 0.10, 0.30),
    "magenta": ((0.60, 0.05, 0.30, 1.0), (1.00, 0.15, 0.55), 0.10, 0.30),
    "gold":    ((0.75, 0.50, 0.05, 1.0), (1.00, 0.75, 0.15), 0.30, 0.35),
    "white":   ((0.85, 0.90, 0.95, 1.0), (0.10, 0.12, 0.14), 0.20, 0.40),
    "red":     ((0.70, 0.06, 0.12, 1.0), (1.00, 0.18, 0.25), 0.10, 0.40),
    "green":   ((0.05, 0.65, 0.30, 1.0), (0.15, 1.00, 0.50), 0.10, 0.40),
}

# Part tuples:
#   ("box",  center, size, material)
#   ("cyl",  center, radius, length, material)   # aligned with Z axis


class MeshBuilder:
    """Accumulates non-indexed triangle lists grouped into primitives."""

    def __init__(self) -> None:
        self.positions: list[tuple[float, float, float]] = []
        self.normals: list[tuple[float, float, float]] = []
        self.primitives: list[tuple[int, int, int]] = []  # (material, first, count)

    def _tri(self, a, b, c, n) -> None:
        self.positions.extend((a, b, c))
        self.normals.extend((n, n, n))

    def _quad(self, a, b, c, d, n) -> None:
        self._tri(a, b, c, n)
        self._tri(a, c, d, n)

    def box(self, center, size, material: int) -> None:
        cx, cy, cz = center
        hx, hy, hz = size[0] / 2, size[1] / 2, size[2] / 2
        first = len(self.positions)
        p = [
            (cx - hx, cy - hy, cz - hz), (cx + hx, cy - hy, cz - hz),
            (cx + hx, cy + hy, cz - hz), (cx - hx, cy + hy, cz - hz),
            (cx - hx, cy - hy, cz + hz), (cx + hx, cy - hy, cz + hz),
            (cx + hx, cy + hy, cz + hz), (cx - hx, cy + hy, cz + hz),
        ]
        self._quad(p[3], p[2], p[1], p[0], (0, 0, -1))
        self._quad(p[4], p[5], p[6], p[7], (0, 0, 1))
        self._quad(p[0], p[4], p[7], p[3], (-1, 0, 0))
        self._quad(p[1], p[2], p[6], p[5], (1, 0, 0))
        self._quad(p[0], p[1], p[5], p[4], (0, -1, 0))
        self._quad(p[3], p[7], p[6], p[2], (0, 1, 0))
        self.primitives.append((material, first, len(self.positions) - first))

    def cylinder_z(self, center, radius: float, length: float,
                   material: int, segments: int = 16) -> None:
        cx, cy, cz = center
        z0 = cz - length / 2
        z1 = cz + length / 2
        first = len(self.positions)
        for i in range(segments):
            a0 = 2 * math.pi * i / segments
            a1 = 2 * math.pi * (i + 1) / segments
            x0, y0 = cx + radius * math.cos(a0), cy + radius * math.sin(a0)
            x1, y1 = cx + radius * math.cos(a1), cy + radius * math.sin(a1)
            # side quad with placeholder normals, fixed up right after
            self._quad((x0, y0, z0), (x1, y1, z0), (x1, y1, z1), (x0, y0, z1),
                       (0.0, 0.0, 0.0))
            for idx in range(len(self.positions) - 6, len(self.positions)):
                px, py, _ = self.positions[idx]
                nx, ny = px - cx, py - cy
                ln = math.hypot(nx, ny) or 1.0
                self.normals[idx] = (nx / ln, ny / ln, 0.0)
            # caps
            self._tri((cx, cy, z0), (x1, y1, z0), (x0, y0, z0), (0, 0, -1))
            self._tri((cx, cy, z1), (x0, y0, z1), (x1, y1, z1), (0, 0, 1))
        self.primitives.append((material, first, len(self.positions) - first))


# ---------------------------------------------------------------------------
# Weapon recipes (each entry: one assembly; twins use two assemblies)
# ---------------------------------------------------------------------------
def pistol_parts():
    return [
        ("box", (0, 0.02, -0.04), (0.05, 0.075, 0.17), "dark"),
        ("box", (0, -0.055, 0.035), (0.04, 0.095, 0.05), "steel"),
        ("cyl", (0, 0.03, -0.16), 0.014, 0.14, "steel"),
        ("cyl", (0, 0.03, -0.235), 0.02, 0.03, "cyan"),
        ("box", (0, 0.065, -0.02), (0.03, 0.018, 0.1), "cyan"),
    ]


def smg_assembly():
    return [
        ("box", (0, 0.02, -0.08), (0.055, 0.08, 0.26), "dark"),
        ("box", (0, -0.06, 0.01), (0.04, 0.1, 0.05), "steel"),
        ("box", (0, -0.085, -0.06), (0.035, 0.12, 0.045), "steel"),
        ("cyl", (0, 0.03, -0.24), 0.013, 0.14, "steel"),
        ("cyl", (0, 0.03, -0.32), 0.022, 0.04, "magenta"),
        ("box", (0, 0.067, -0.07), (0.032, 0.02, 0.16), "magenta"),
    ]


def rifle_parts():
    return [
        ("box", (0, 0.02, -0.1), (0.055, 0.085, 0.34), "dark"),
        ("box", (0, -0.06, -0.02), (0.04, 0.1, 0.05), "steel"),
        ("box", (0, -0.08, -0.12), (0.035, 0.11, 0.05), "steel"),
        ("cyl", (0, 0.03, -0.33), 0.014, 0.16, "steel"),
        ("cyl", (0, 0.03, -0.42), 0.023, 0.05, "cyan"),
        ("box", (0, 0.07, -0.1), (0.034, 0.024, 0.22), "cyan"),
        ("box", (0, 0.02, 0.11), (0.05, 0.07, 0.1), "dark"),
    ]


def burst_parts():
    return [
        ("box", (0, 0.02, -0.09), (0.05, 0.08, 0.3), "dark"),
        ("box", (0, -0.058, 0.0), (0.04, 0.1, 0.05), "steel"),
        ("box", (0, -0.078, -0.1), (0.035, 0.1, 0.045), "steel"),
        ("cyl", (0, 0.03, -0.3), 0.016, 0.18, "steel"),
        ("cyl", (0, 0.03, -0.4), 0.024, 0.04, "gold"),
        ("box", (0, 0.068, -0.06), (0.03, 0.02, 0.14), "gold"),
        ("box", (0, 0.02, 0.1), (0.048, 0.065, 0.09), "dark"),
    ]


def shotgun_parts():
    return [
        ("box", (0, 0.02, -0.08), (0.07, 0.085, 0.28), "dark"),
        ("box", (0, -0.058, 0.01), (0.042, 0.1, 0.05), "steel"),
        ("cyl", (-0.017, 0.035, -0.28), 0.016, 0.2, "steel"),
        ("cyl", (0.017, 0.035, -0.28), 0.016, 0.2, "steel"),
        ("box", (0, 0.07, -0.05), (0.036, 0.02, 0.14), "red"),
        ("box", (0, 0.02, 0.115), (0.055, 0.07, 0.1), "dark"),
        ("cyl", (-0.017, 0.035, -0.39), 0.02, 0.03, "red"),
        ("cyl", (0.017, 0.035, -0.39), 0.02, 0.03, "red"),
    ]


def sniper_parts():
    return [
        ("box", (0, 0.02, -0.12), (0.05, 0.08, 0.4), "dark"),
        ("box", (0, -0.058, -0.02), (0.04, 0.1, 0.05), "steel"),
        ("box", (0, -0.078, -0.14), (0.035, 0.1, 0.05), "steel"),
        ("cyl", (0, 0.03, -0.42), 0.013, 0.24, "steel"),
        ("cyl", (0, 0.03, -0.56), 0.026, 0.06, "gold"),
        ("cyl", (0, 0.09, -0.12), 0.024, 0.2, "dark"),
        ("cyl", (0, 0.09, -0.23), 0.027, 0.02, "gold"),
        ("box", (0, 0.02, 0.14), (0.05, 0.07, 0.14), "dark"),
    ]


def launcher_parts():
    return [
        ("box", (0, 0.02, -0.06), (0.08, 0.1, 0.3), "dark"),
        ("box", (0, -0.06, 0.02), (0.045, 0.11, 0.055), "steel"),
        ("cyl", (0, 0.035, -0.26), 0.038, 0.2, "steel"),
        ("cyl", (0, 0.035, -0.37), 0.045, 0.04, "magenta"),
        ("box", (0, 0.078, -0.04), (0.05, 0.03, 0.14), "magenta"),
        ("box", (0, 0.02, 0.12), (0.06, 0.08, 0.1), "dark"),
    ]


def minigun_parts():
    parts = [
        ("box", (0, 0.0, 0.0), (0.1, 0.12, 0.22), "dark"),
        ("box", (0, -0.075, 0.04), (0.045, 0.11, 0.055), "steel"),
        ("cyl", (0, 0.0, -0.02), 0.075, 0.05, "steel"),
    ]
    for i in range(3):
        a = 2 * math.pi * i / 3
        parts.append(("cyl", (0.028 * math.cos(a), 0.028 * math.sin(a), -0.26),
                      0.014, 0.42, "steel"))
    parts += [
        ("cyl", (0, 0, -0.47), 0.05, 0.03, "magenta"),
        ("box", (0, 0.07, -0.02), (0.04, 0.024, 0.12), "magenta"),
    ]
    return parts


def railgun_parts():
    return [
        ("box", (0, 0.02, -0.1), (0.07, 0.08, 0.36), "dark"),
        ("box", (0, -0.06, 0.0), (0.04, 0.1, 0.05), "steel"),
        ("box", (-0.025, 0.055, -0.24), (0.014, 0.05, 0.34), "cyan"),
        ("box", (0.025, 0.055, -0.24), (0.014, 0.05, 0.34), "cyan"),
        ("box", (0, 0.055, -0.42), (0.06, 0.05, 0.06), "white"),
        ("box", (0, 0.085, -0.08), (0.03, 0.02, 0.16), "white"),
        ("box", (0, 0.02, 0.12), (0.055, 0.07, 0.12), "dark"),
    ]


def grenade_parts():
    return [
        ("box", (0, 0.02, -0.06), (0.06, 0.09, 0.26), "dark"),
        ("box", (0, -0.06, 0.02), (0.042, 0.1, 0.05), "steel"),
        ("cyl", (0, 0.03, -0.24), 0.03, 0.16, "steel"),
        ("cyl", (0, 0.03, -0.33), 0.036, 0.03, "green"),
        ("cyl", (0, 0.075, -0.06), 0.045, 0.04, "green"),
        ("box", (0, 0.02, 0.1), (0.05, 0.07, 0.09), "dark"),
    ]


def sword_parts():
    return [
        ("box", (0, 0.0, -0.36), (0.03, 0.14, 0.66), "cyan"),
        ("box", (0, 0.0, -0.7), (0.018, 0.09, 0.06), "white"),
        ("box", (0, 0.0, -0.02), (0.05, 0.05, 0.14), "dark"),
        ("box", (0, 0.0, 0.07), (0.11, 0.035, 0.035), "gold"),
        ("box", (0, 0.0, 0.15), (0.045, 0.045, 0.04), "magenta"),
    ]


def legendary_parts():
    return [
        ("box", (0, 0.02, -0.1), (0.06, 0.09, 0.36), "dark"),
        ("box", (0, -0.06, -0.01), (0.042, 0.1, 0.05), "gold"),
        ("box", (0, -0.08, -0.12), (0.036, 0.11, 0.05), "gold"),
        ("cyl", (0, 0.03, -0.34), 0.015, 0.18, "gold"),
        ("cyl", (0, 0.03, -0.44), 0.026, 0.05, "gold"),
        ("box", (-0.04, 0.06, -0.1), (0.012, 0.05, 0.2), "magenta"),
        ("box", (0.04, 0.06, -0.1), (0.012, 0.05, 0.2), "magenta"),
        ("box", (0, 0.075, -0.08), (0.03, 0.02, 0.18), "cyan"),
        ("box", (0, 0.02, 0.12), (0.055, 0.075, 0.12), "dark"),
    ]


def target_parts():
    return [
        ("box", (0, 0.06, 0), (0.44, 0.12, 0.44), "dark"),
        ("box", (0, 0.62, 0), (0.1, 1.0, 0.1), "steel"),
        ("box", (0, 1.1, 0), (0.58, 0.72, 0.16), "dark"),
        ("box", (0, 1.12, 0.09), (0.3, 0.3, 0.03), "magenta"),
        ("box", (0, 1.62, 0), (0.28, 0.28, 0.24), "gold"),
        ("box", (0, 1.62, 0.13), (0.14, 0.14, 0.03), "white"),
        ("box", (-0.36, 1.2, 0), (0.1, 0.5, 0.12), "steel"),
        ("box", (0.36, 1.2, 0), (0.1, 0.5, 0.12), "steel"),
    ]


# ---------------------------------------------------------------------------
# GLB writer
# ---------------------------------------------------------------------------
def build_glb(parts_lists) -> bytes:
    mat_index = {name: i for i, name in enumerate(PALETTE)}
    bin_chunks: list[bytes] = []
    buffer_views = []
    accessors = []
    json_meshes = []
    json_nodes = []
    offset = 0

    def add_view(data: bytes) -> int:
        nonlocal offset
        pad = (4 - len(data) % 4) % 4
        buffer_views.append({
            "buffer": 0, "byteOffset": offset, "byteLength": len(data),
            "target": 34962,
        })
        bin_chunks.append(data + b"\x00" * pad)
        offset += len(data) + pad
        return len(buffer_views) - 1

    for pi, parts in enumerate(parts_lists):
        local = MeshBuilder()
        for part in parts:
            if part[0] == "box":
                _, center, size, mat = part
                local.box(center, size, mat_index[mat])
            elif part[0] == "cyl":
                _, center, radius, length, mat = part
                local.cylinder_z(center, radius, length, mat_index[mat])
            else:
                raise ValueError(f"unknown part kind: {part[0]}")

        prims_json = []
        for (mi, first, count) in local.primitives:
            pos = b"".join(struct.pack("<3f", *local.positions[i])
                           for i in range(first, first + count))
            nrm = b"".join(struct.pack("<3f", *local.normals[i])
                           for i in range(first, first + count))
            pos_view = add_view(pos)
            nrm_view = add_view(nrm)
            xs = [local.positions[i][0] for i in range(first, first + count)]
            ys = [local.positions[i][1] for i in range(first, first + count)]
            zs = [local.positions[i][2] for i in range(first, first + count)]
            pos_acc = len(accessors)
            accessors.append({
                "bufferView": pos_view, "componentType": 5126,
                "count": count, "type": "VEC3",
                "min": [min(xs), min(ys), min(zs)],
                "max": [max(xs), max(ys), max(zs)],
            })
            nrm_acc = len(accessors)
            accessors.append({
                "bufferView": nrm_view, "componentType": 5126,
                "count": count, "type": "VEC3",
            })
            prims_json.append({
                "attributes": {"POSITION": pos_acc, "NORMAL": nrm_acc},
                "material": mi, "mode": 4,
            })
        json_meshes.append({"name": f"mesh_{pi}", "primitives": prims_json})
        json_nodes.append({"name": f"node_{pi}", "mesh": pi})

    bin_blob = b"".join(bin_chunks)

    json_doc = {
        "asset": {"version": "2.0", "generator": "camera-strike-gen"},
        "scene": 0,
        "scenes": [{"nodes": list(range(len(json_nodes)))}],
        "nodes": json_nodes,
        "meshes": json_meshes,
        "materials": [
            {
                "name": name,
                "pbrMetallicRoughness": {
                    "baseColorFactor": list(vals[0]),
                    "metallicFactor": vals[2],
                    "roughnessFactor": vals[3],
                },
                "emissiveFactor": list(vals[1]),
            }
            for name, vals in PALETTE.items()
        ],
        "accessors": accessors,
        "bufferViews": buffer_views,
        "buffers": [{"byteLength": len(bin_blob)}],
    }

    json_bytes = json.dumps(json_doc, separators=(",", ":")).encode("utf-8")
    json_bytes += b" " * ((4 - len(json_bytes) % 4) % 4)
    bin_blob += b"\x00" * ((4 - len(bin_blob) % 4) % 4)

    total = 12 + 8 + len(json_bytes) + 8 + len(bin_blob)
    out = bytearray()
    out += struct.pack("<III", 0x46546C67, 2, total)
    out += struct.pack("<II", len(json_bytes), 0x4E4F534A)
    out += json_bytes
    out += struct.pack("<II", len(bin_blob), 0x004E4942)
    out += bin_blob
    return bytes(out)


def mirror_x(parts):
    """Mirror an assembly across the YZ plane (parts are convex & centered)."""
    out = []
    for p in parts:
        if p[0] == "box":
            _, c, s, m = p
            out.append(("box", (-c[0], c[1], c[2]), s, m))
        else:
            _, c, r, length, m = p
            out.append(("cyl", (-c[0], c[1], c[2]), r, length, m))
    return out


WEAPONS = {
    "pulse_pistol": [pistol_parts()],
    "twin_smg": [smg_assembly(), mirror_x(smg_assembly())],
    "assault_rifle": [rifle_parts()],
    "burst_rifle": [burst_parts()],
    "shotgun_blaster": [shotgun_parts()],
    "sniper": [sniper_parts()],
    "plasma_launcher": [launcher_parts()],
    "minigun": [minigun_parts()],
    "railgun": [railgun_parts()],
    "energy_sword": [sword_parts()],
    "grenade_launcher": [grenade_parts()],
    "legendary": [legendary_parts()],
}


def main() -> int:
    out_dir = os.path.join(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
        "app", "src", "main", "assets", "weapons",
    )
    os.makedirs(out_dir, exist_ok=True)

    written = 0
    for name, lists in WEAPONS.items():
        data = build_glb(lists)
        with open(os.path.join(out_dir, f"{name}.glb"), "wb") as fh:
            fh.write(data)
        print(f"wrote {name}.glb ({len(data)} bytes)")
        written += 1

    data = build_glb([target_parts()])
    with open(os.path.join(out_dir, "training_target.glb"), "wb") as fh:
        fh.write(data)
    print(f"wrote training_target.glb ({len(data)} bytes)")
    written += 1

    print(f"{written} models generated")
    return 0


if __name__ == "__main__":
    sys.exit(main())
