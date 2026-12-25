#!/usr/bin/env python3
"""DZAIR-SHIELD v14.0.0 — Build-Time Asset Integrity Manifest & HMAC Signer.

Scans staged Android assets directory (`assets/`), hashes all critical data JSONs,
3D GLB catalogs/models, and core HD PBR textures with SHA-256, builds a deterministic
sorted root hash, and signs the canonical envelope with HMAC-SHA256 matching
`ElBahdja::Shield::DeriveAssetManifestKey()` in C++20 (`DzairShield.h`).

Outputs: <assets_dir>/data/shield_integrity.json
"""

from __future__ import annotations

import hashlib
import hmac
import json
import os
import sys
from pathlib import Path


def derive_manifest_key() -> bytes:
    sa = [
        0x71, 0xC4, 0x38, 0xE2, 0x19, 0x5B, 0xA6, 0x0D,
        0x8E, 0x42, 0xF5, 0x67, 0x2C, 0xB3, 0x90, 0x4A,
    ]
    sb = [
        0x55, 0x1A, 0x9F, 0x3C, 0xD0, 0x84, 0x6E, 0x27,
        0xB8, 0x03, 0x49, 0xE1, 0x7D, 0xC6, 0x12, 0xAB,
    ]
    buf = bytes([b ^ 0x3D for b in sa] + [b ^ 0xA5 for b in sb])
    return hashlib.sha256(buf).digest()


def sha256_file(path: Path) -> tuple[str, int]:
    h = hashlib.sha256()
    total = 0
    with path.open("rb") as f:
        while True:
            chunk = f.read(1 << 16)
            if not chunk:
                break
            h.update(chunk)
            total += len(chunk)
    return h.hexdigest(), total


def should_include_full_hash(rel: str) -> bool:
    if rel == "data/shield_integrity.json":
        return False
    # All JSON data & manifest descriptors
    if rel.startswith("data/") and rel.endswith(".json"):
        return True
    if rel == "models_hd/manifest.json":
        return True
    if rel == "audio/human/chaabi_playlist.json":
        return True
    # All GitHub CC0 flagship GLBs (slots 96..99 + v20.0.0 slots 100..104)
    if rel.startswith("models_hd/GH_Innerscene_") and rel.endswith(".glb"):
        return True
    if rel == "models_hd/GH_SpectralGTRS.glb":
        return True
    if rel == "models_hd/GH_KhronosCarConcept.glb":
        return True
    # Key gameplay textures (kept crisp so on-device async verify completes in <120 ms!)
    key_tex = {
        "textures/T_Lama_Lacoste_Back.jpg",
        "textures/T_Algeria_Flag_Cloth_D.jpg",
        "textures/T_Hanout_AmmiOmar_D.jpg",
        "textures/T_DGSN_Police_Sign_D.jpg",
        "textures/T_Algerian_Brick_Yajour_D.jpg",
        "textures/T_Dz_Clay_Plaster_D.jpg",
        "textures/T_Dz_Club_Mural_1.jpg",
        "textures/T_Dz_Club_Mural_2.jpg",
        "textures/T_Dz_SidewalkTile.jpg",
        "textures/T_Dz_Houma_Signs_D.jpg",
        "textures/T_Dz_Houma_Signs2_D.jpg",
    }
    return rel in key_tex


def build_manifest(assets_dir: Path, version_str: str = "14.0.0") -> dict:
    entries: list[dict] = []
    total_bytes = 0
    all_glb_count = 0
    all_tex_count = 0

    for root, dirs, files in os.walk(assets_dir):
        dirs.sort()
        for fn in sorted(files):
            full = Path(root) / fn
            rel = full.relative_to(assets_dir).as_posix()
            if rel.startswith("models_hd/") and rel.endswith(".glb"):
                all_glb_count += 1
            elif rel.startswith("textures/") and (rel.endswith(".jpg") or rel.endswith(".png")):
                all_tex_count += 1
            if should_include_full_hash(rel):
                digest, sz = sha256_file(full)
                entries.append({"path": rel, "size": sz, "sha256": digest})
                total_bytes += sz

    entries.sort(key=lambda e: e["path"])

    # Deterministic Merkle/chain root over sorted entries
    root_h = hashlib.sha256()
    for e in entries:
        line = f"{e['path']}|{e['size']}|{e['sha256']}\n".encode("utf-8")
        root_h.update(line)
    merkle_root = root_h.hexdigest()

    canonical = f"DZSHIELD-MANIFEST-V1|{version_str}|{len(entries)}|{total_bytes}|{merkle_root}"
    key = derive_manifest_key()
    sig = hmac.new(key, canonical.encode("utf-8"), hashlib.sha256).hexdigest()

    return {
        "schema": "DZSHIELD-MANIFEST-V1",
        "version": version_str,
        "fileCount": len(entries),
        "totalBytes": total_bytes,
        "glbCount": all_glb_count,
        "texCount": all_tex_count,
        "merkleRoot": merkle_root,
        "canonical": canonical,
        "hmacSha256": sig,
        "files": entries,
    }


def verify_manifest(assets_dir: Path, manifest_path: Path) -> bool:
    doc = json.loads(manifest_path.read_text(encoding="utf-8"))
    entries = doc["files"]
    root_h = hashlib.sha256()
    total_bytes = 0
    for e in entries:
        p = assets_dir / e["path"]
        if not p.is_file():
            print(f"[FAIL] Missing asset: {e['path']}", file=sys.stderr)
            return False
        digest, sz = sha256_file(p)
        if sz != e["size"] or digest != e["sha256"]:
            print(f"[FAIL] Tampered asset: {e['path']}", file=sys.stderr)
            return False
        root_h.update(f"{e['path']}|{sz}|{digest}\n".encode("utf-8"))
        total_bytes += sz
    if root_h.hexdigest() != doc["merkleRoot"] or total_bytes != doc["totalBytes"]:
        print("[FAIL] Merkle root or totalBytes mismatch", file=sys.stderr)
        return False
    canonical = f"DZSHIELD-MANIFEST-V1|{doc['version']}|{len(entries)}|{total_bytes}|{doc['merkleRoot']}"
    expected = hmac.new(derive_manifest_key(), canonical.encode("utf-8"), hashlib.sha256).hexdigest()
    if not hmac.compare_digest(expected, doc["hmacSha256"]):
        print("[FAIL] HMAC signature mismatch", file=sys.stderr)
        return False
    return True


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: generate_integrity_manifest.py <assets_dir> [version] [--verify]")
        return 1
    assets_dir = Path(sys.argv[1])
    out_path = assets_dir / "data" / "shield_integrity.json"
    if "--verify" in sys.argv:
        ok = verify_manifest(assets_dir, out_path)
        print(f"[DZAIR-SHIELD] Manifest verify: {'PASS' if ok else 'FAIL'}")
        return 0 if ok else 2

    version = sys.argv[2] if len(sys.argv) >= 3 and not sys.argv[2].startswith("-") else "14.0.0"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    doc = build_manifest(assets_dir, version)
    out_path.write_text(json.dumps(doc, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    assert verify_manifest(assets_dir, out_path), "Self-verify failed!"
    print(
        f"[DZAIR-SHIELD] Signed {doc['fileCount']} critical assets "
        f"({doc['totalBytes'] // 1024:,} KB | GLBs={doc['glbCount']} | Tex={doc['texCount']}) "
        f"-> {out_path} | root={doc['merkleRoot'][:16]}.. | hmac={doc['hmacSha256'][:16]}.."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
