#!/usr/bin/env python3
"""
Phase 0 — External asset integrity & budget gate (ALGER HOMTI v15.1.0).

Single point-of-failure hardening for build-time fetched assets
(cdn.mint.gg GLB models, Poly Haven PBR, downloaded audio):

  record   <assets_dir> <manifest>   Hash every external asset (sha256+size)
                                     and write a machine-readable manifest.
  prune    <assets_dir> <manifest>   Delete cached files whose hash/size does
                                     not match the manifest (forces a clean
                                     re-download instead of shipping corrupt
                                     partial files from an interrupted cache).
  gate     <assets_dir> <manifest>   Re-verify after fetch: every manifest entry
                                     must exist with a matching hash, texture
                                     dimensions must fit the mobile budget
                                     (<= 4096 px, warn above 2048 px), and GLB
                                     files must carry a valid glTF 2.0 header.

Exit codes: 0 = OK, 1 = violation found (fails the CI budget job).
"""
from __future__ import annotations

import hashlib
import json
import struct
import sys
from pathlib import Path

# Mobile texture budget (Phase 2 target: hero <=2048, props <=512; hard cap 4096)
MAX_TEX_DIM = 4096
WARN_TEX_DIM = 2048
MIN_GLB_COUNT = 70  # APK verify gate mirrors this number

HASH_GROUPS = ("models_hd", "textures", "audio")


def iter_files(assets: Path):
    for group in HASH_GROUPS:
        root = assets / group
        if not root.is_dir():
            continue
        for p in sorted(root.rglob("*")):
            if p.is_file() and not p.name.startswith("."):
                yield p


def sha256_of(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def rel(p: Path, assets: Path) -> str:
    return p.relative_to(assets).as_posix()


def image_max_dim(p: Path) -> int:
    """Best-effort max dimension without hard Pillow dependency."""
    try:
        from PIL import Image  # type: ignore

        with Image.open(p) as im:
            return max(im.size)
    except Exception:
        data = p.read_bytes()
        # PNG IHDR
        if data[:8] == b"\x89PNG\r\n\x1a\n" and len(data) >= 24:
            w, h = struct.unpack_from(">II", data, 16)
            return max(w, h)
        # JPEG SOF scan
        if data[:2] == b"\xff\xd8":
            i = 2
            while i + 9 < len(data):
                if data[i] != 0xFF:
                    i += 1
                    continue
                marker = data[i + 1]
                if marker in (0xC0, 0xC1, 0xC2, 0xC3, 0xC5, 0xC6, 0xC7,
                              0xC9, 0xCA, 0xCB, 0xCD, 0xCE, 0xCF):
                    h, w = struct.unpack_from(">HH", data, i + 5)
                    return max(w, h)
                if marker in (0xD8, 0x01) or 0xD0 <= marker <= 0xD7:
                    i += 2
                    continue
                seglen = struct.unpack_from(">H", data, i + 2)[0]
                i += 2 + seglen
        return 0
    return 0


def glb_ok(p: Path) -> bool:
    try:
        with p.open("rb") as f:
            head = f.read(12)
        if len(head) < 12 or head[:4] != b"glTF":
            return False
        version, total = struct.unpack_from("<II", head, 4)
        return version == 2 and total == p.stat().st_size
    except OSError:
        return False


def cmd_record(assets: Path, manifest: Path) -> int:
    entries = []
    for p in iter_files(assets):
        entries.append({
            "path": rel(p, assets),
            "bytes": p.stat().st_size,
            "sha256": sha256_of(p),
        })
    doc = {
        "version": 1,
        "tool": "asset_integrity.py",
        "count": len(entries),
        "totalBytes": sum(e["bytes"] for e in entries),
        "entries": entries,
    }
    manifest.parent.mkdir(parents=True, exist_ok=True)
    manifest.write_text(json.dumps(doc, indent=1), encoding="utf-8")
    print(f"[asset-integrity] recorded {len(entries)} files "
          f"({doc['totalBytes'] / 1048576:.1f} MB) -> {manifest}")
    return 0


def cmd_prune(assets: Path, manifest: Path) -> int:
    if not manifest.is_file():
        print("[asset-integrity] no manifest yet — nothing to prune (first build).")
        return 0
    doc = json.loads(manifest.read_text(encoding="utf-8"))
    pruned = 0
    for e in doc.get("entries", []):
        p = assets / e["path"]
        if not p.is_file():
            continue
        if p.stat().st_size != e["bytes"] or sha256_of(p) != e["sha256"]:
            print(f"[asset-integrity][PRUNE] corrupt/stale cached file: {e['path']}")
            p.unlink(missing_ok=True)
            pruned += 1
    print(f"[asset-integrity] pruned {pruned} corrupt cached file(s); "
          "they will be re-downloaded by the fetch steps.")
    return 0


def cmd_gate(assets: Path, manifest: Path) -> int:
    violations = 0
    if not manifest.is_file():
        print("[asset-integrity][FAIL] manifest missing — record step did not run.")
        return 1
    doc = json.loads(manifest.read_text(encoding="utf-8"))
    by_path = {e["path"]: e for e in doc.get("entries", [])}

    # 1. Every recorded file must exist and hash-match (no corruption in-flight)
    for path, e in by_path.items():
        p = assets / path
        if not p.is_file():
            print(f"[asset-integrity][FAIL] missing asset: {path}")
            violations += 1
        elif p.stat().st_size != e["bytes"] or sha256_of(p) != e["sha256"]:
            print(f"[asset-integrity][FAIL] hash mismatch: {path}")
            violations += 1

    # 2. Texture dimension budget
    tex_root = assets / "textures"
    if tex_root.is_dir():
        for p in sorted(tex_root.rglob("*")):
            if p.suffix.lower() not in (".jpg", ".jpeg", ".png"):
                continue
            dim = image_max_dim(p)
            if dim > MAX_TEX_DIM:
                print(f"[asset-integrity][FAIL] texture {rel(p, assets)} is {dim}px "
                      f"> {MAX_TEX_DIM}px budget")
                violations += 1
            elif dim > WARN_TEX_DIM:
                print(f"[asset-integrity][warn] texture {rel(p, assets)} is {dim}px "
                      f"> {WARN_TEX_DIM}px (Phase 2 will compress)")

    # 3. GLB sanity + minimum count (mirrors APK verify gate)
    glb_root = assets / "models_hd"
    glbs = sorted(glb_root.glob("*.glb")) if glb_root.is_dir() else []
    bad = [g.name for g in glbs if not glb_ok(g)]
    for name in bad:
        print(f"[asset-integrity][FAIL] invalid GLB header/length: {name}")
        violations += 1
    if len(glbs) - len(bad) < MIN_GLB_COUNT:
        print(f"[asset-integrity][FAIL] only {len(glbs)} GLBs staged, "
              f"budget requires >= {MIN_GLB_COUNT}")
        violations += 1

    total_mb = sum(e["bytes"] for e in by_path.values()) / 1048576
    print(f"[asset-integrity] gate: {len(by_path)} files ({total_mb:.1f} MB), "
          f"{len(glbs)} GLBs, {violations} violation(s)")
    return 1 if violations else 0


def main(argv) -> int:
    if len(argv) < 4 or argv[1] not in ("record", "prune", "gate"):
        print(__doc__)
        return 2
    cmd, assets_s, manifest_s = argv[1], argv[2], argv[3]
    assets = Path(assets_s)
    manifest = Path(manifest_s)
    if not assets.is_dir():
        print(f"[asset-integrity][FAIL] assets dir not found: {assets}")
        return 1
    if cmd == "record":
        return cmd_record(assets, manifest)
    if cmd == "prune":
        return cmd_prune(assets, manifest)
    return cmd_gate(assets, manifest)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
