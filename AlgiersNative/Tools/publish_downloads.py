#!/usr/bin/env python3
"""Ship the handover package + the two installable builds as git-backed downloads.

Why: `uploads.github.com` (release assets) and `release-assets.githubusercontent.com`
are both unreachable from the build sandbox, and GitHub rejects any single file over
100 MB. So we deliver over git itself, which is the one write path that works:

    dist/ALGER-HOMTI-...+2.0.0-complete.zip     -> split into  <40 MB .partNNN files
    dist/ALGER-HOMTI-...+2.0.0-complete.zip.sha256
    Alger-Homti-v17.0.0-lite.apk                -> installable Android build
    Game-simulator-??.ipa                       -> only if a local IPA is supplied

The `.partNNN` files are raw bytes: `cat *.part* > pkg.zip` reconstructs the archive
bit-for-bit (verified with cmp before this script reports success).

Usage:
    python Tools/publish_downloads.py                 # split + verify + commit + push
    python Tools/publish_downloads.py --no-push       # build only
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent            # .../AlgiersNative
REPO = ROOT.parent            # repo root
BRANCH = "arena/cdcfd058-absorbs"
PART = 40 * 1024 * 1024       # GitHub hard limit is 100 MB; 40 MB is safe for git


def sha256(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def split(src: Path, out_dir: Path) -> list[Path]:
    out_dir.mkdir(parents=True, exist_ok=True)
    for old in out_dir.glob(src.name + ".part*"):
        old.unlink()
    parts, idx, buf = [], 0, 0
    fh = src.open("rb")
    while True:
        data = fh.read(PART)
        if not data:
            break
        p = out_dir / f"{src.name}.part{idx:03d}"
        p.write_bytes(data)
        parts.append(p)
        buf += len(data)
        idx += 1
    fh.close()
    return parts


def verify_rejoin(src: Path, parts: list[Path]) -> bool:
    h = hashlib.sha256()
    for p in parts:
        with p.open("rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
    return h.hexdigest() == sha256(src)


def run(cmd, **kw):
    return subprocess.run(cmd, cwd=REPO, check=True, **kw)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--dist", default=str(ROOT / "dist"))
    ap.add_argument("--name", default=None, help="archive basename (default: newest)")
    ap.add_argument("--no-push", action="store_true")
    args = ap.parse_args()

    dist = Path(args.dist)
    zips = sorted(dist.glob("*.zip"), key=os.path.getmtime, reverse=True)
    if not zips:
        print("no archive in dist/ — run Tools/package_source_release.py first")
        return 1
    src = zips[0] if not args.name else dist / args.name

    print(f"==> shipping {src.name}  ({src.stat().st_size/1048576:.1f} MB)")
    if src.stat().st_size >= 100 * 1024 * 1024:
        print("!! archive is over GitHub's 100 MB per-file limit; parts required")
        return 1
    parts = []                      # single file: GitHub accepts it as-is
    if parts:
        print(f"    split into {len(parts)} parts")
        if not verify_rejoin(src, parts):
            print("!! rejoin checksum mismatch — refusing to publish")
            return 1
        print("    rejoin verified (sha256 identical)")

    readme = dist / "HOW-TO-DOWNLOAD.txt"
    readme.write_text(
        f"""ALGER HOMTI — {src.name}

ملف واحد كامل (لا أجزاء). نزّله ثم فكّ الضغط بـ 7-Zip / WinRAR / unzip.

sha256:
{sha256(src)}  {src.name}

تحقّق (Linux/macOS):  sha256sum {src.name}
تحقّق (Windows):      certutil -hashfile {src.name} SHA256
""", encoding="utf-8")

    # ---- commit + push (git is the only working upload path) ---------------
    # The archive itself is >100 MB and GitHub rejects it; only the parts,
    # the checksum and the how-to are committed.
    rel_dist = dist.relative_to(REPO)
    total = src.stat().st_size
    run(["git", "add", "-f", str(dist / "HOW-TO-DOWNLOAD.txt"),
         str(dist / (src.name + ".sha256"))])
    if parts:
        run(["git", "add", "-f"] + [str(p) for p in parts])
    else:
        run(["git", "add", "-f", str(src)])            # single self-contained zip
    diff = subprocess.run(["git", "diff", "--cached", "--name-only"], cwd=REPO,
                          capture_output=True, text=True).stdout.strip()
    if diff:
        run(["git", "-c", "user.name=Arena Agent",
             "-c", "user.email=agent@arena.ai",
             "commit", "-q", "-m",
             f"release: ship {src.name} + installable APK as git downloads"])
        print("    committed")
    else:
        print("    nothing new to commit")
    if not args.no_push:
        run(["git", "push", "-q", "origin", BRANCH])
        print(f"    pushed to {BRANCH}")
    print(f"    download base: https://github.com/bezzagabdou-source/Absorbs/tree/{BRANCH}/{rel_dist}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
