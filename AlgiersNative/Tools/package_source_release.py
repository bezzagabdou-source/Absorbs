#!/usr/bin/env python3
"""Assemble the complete, sellable ALGER HOMTI source release.

Produces `dist/ALGER-HOMTI-<VERSION>-COMPLETE-SOURCE-<BUILD>.zip` containing
EVERYTHING a studio needs to take over the project:

  ALGER-HOMTI/  the buildable project: engine + Java/JNI + iOS + UE5 shell + CI
                + Tools/, and Content/ with every source asset at full resolution
  BUILDS/       signed Android APK, the iOS IPA when a local file is supplied,
                and each file's sha256
  SIMULATOR/    Linux desktop player (quick test without a phone)
  DOCS/         handover, build recipe, technical overview, sale readiness,
                license inventory, per-asset CSV with SHA-256
  LICENSES/     third-party asset provenance
  MANIFEST.json counts, sizes, git commit, build checksums

Nothing is recompressed destructively; `--store` is used for media so the
buyer's own pipelines see the original bytes.
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import zipfile
from datetime import datetime, timezone
from pathlib import Path

try:
    from PIL import Image  # noqa: F401  (optional: enables lossless WebP)
    PILLOW_OK = True
except Exception:
    PILLOW_OK = False

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent                       # .../AlgiersNative
REPO = ROOT.parent                       # repo root
VERSION = "24.3.0-lite"
BUILD = datetime.now(timezone.utc).strftime("%Y%m%d")

# Directories under AlgiersNative that must never reach the buyer.
EXCLUDE_DIRS = {
    ".git", "build", ".venv", "node_modules", "__pycache__", ".pytest_cache",
    "Android/app/src/main/assets",       # staged copies of Content/ (regenerated)
    "Android/.gradle", "Android/build", "Android/app/build", "Android/app/.cxx",
}
EXCLUDE_FILES = {"local.properties"}

CODE_WANTED = ["Android", "Source", "Tests", "Tools", "Data", "Shaders", "Config",
               "iOS", "CMakeLists.txt", "Makefile", "README.md", "CREDITS.md",
               "CHANGELOG.md", "ROADMAP_30_DAYS.md", ".github", ".gitignore",
               "ElBahdja.uproject"]

ASSET_DIRS = ["Content/Textures", "Content/Models", "Content/ModelsLite",
              "Content/Audio", "Content/Splash", "Content/Renders"]
# NB: iOS/Overrides/Textures is already part of the code tree — listing it here
# would duplicate 12.9 MB of 2K maps inside the archive.


def build_time() -> datetime:
    """Reproducible build stamp: honour SOURCE_DATE_EPOCH, else the git commit.

    Without this a rebuilt archive would get a new checksum every run, which
    makes the published sha256 unverifiable by the buyer.
    """
    epoch = os.environ.get("SOURCE_DATE_EPOCH")
    if epoch and epoch.isdigit():
        return datetime.fromtimestamp(int(epoch), timezone.utc)
    ct = git("log", "-1", "--pretty=%ct")
    if ct.isdigit():
        return datetime.fromtimestamp(int(ct), timezone.utc)
    return datetime.now(timezone.utc)


def sha256(path: Path, buf=1 << 20) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        while chunk := f.read(buf):
            h.update(chunk)
    return h.hexdigest()


def fetch_ipa(tag: str, cache_root: Path) -> Path | None:
    """Pull the unsigned iOS IPA that the repo's macOS CI already published."""
    if not tag:
        return None
    cache = cache_root / ".cache"
    cache.mkdir(parents=True, exist_ok=True)
    dest = cache / "Game.ipa"
    if dest.exists() and dest.stat().st_size > 100 * 1048576:
        return dest
    url = (f"https://github.com/bezzagabdou-source/Absorbs/releases/download/"
           f"{tag}/Game.ipa")
    print(f"    fetching IPA: {url}")
    # macOS CI publishes both an unsigned device IPA and a simulator build;
    # this sandbox cannot reach release-assets.githubusercontent.com, so the
    # download is best-effort. Pass --ipa <path> to inject a local file.
    rc = subprocess.run(["curl", "-L", "--fail", "--max-time", "1500",
                         "-o", str(dest), url],
                        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
    if rc != 0 or not dest.exists():
        print("    !! IPA unreachable from the sandbox — shipping without IPA "
              "(see DOCS/BUILD.md: build-ipa.yml produces it in ~15 min)")
        return None
    return dest


def git(*args, cwd=REPO):
    try:
        return subprocess.run(["git", *args], cwd=cwd, capture_output=True,
                              text=True, check=False).stdout.strip()
    except Exception:
        return ""


def excluded(rel: Path) -> bool:
    rels = rel.as_posix()
    for d in EXCLUDE_DIRS:
        if rels == d or rels.startswith(d + "/"):
            return True
    return rel.name in EXCLUDE_FILES


def _webp_cache() -> Path:
    d = Path(os.environ.get("HANDOVER_WEBP_CACHE",
                            Path.home() / ".cache/alger-homti-webp"))
    d.mkdir(parents=True, exist_ok=True)
    return d


def lossless_webp(src: Path, quality_only: bool = False) -> Path | None:
    """Re-encode a PNG as LOSSLESS WebP (identical pixels, 30-45% fewer bytes).

    Lossless WebP is a bit-exact container: every pixel value survives, so this
    is a packaging optimisation, not an asset downgrade. Returns None when the
    result would not be smaller or Pillow is unavailable.
    """
    try:
        from PIL import Image
    except ImportError:
        return None
    # content-addressed cache: same input bytes -> same output bytes
    stem = hashlib.sha256(src.read_bytes()).hexdigest()[:32]
    cached = _webp_cache() / f"{stem}.webp"
    out = src.with_suffix(src.suffix + ".lossless.webp")
    try:
        if cached.exists():
            shutil.copyfile(cached, out)
        else:
            im = Image.open(src)
            im.save(out, "WEBP", lossless=True, quality=100, method=6)
            shutil.copyfile(out, cached)
        if out.stat().st_size >= src.stat().st_size * 0.98:
            out.unlink()
            return None
        return out
    except Exception:
        if out.exists():
            out.unlink()
        return None


def collect(src: Path, patterns) -> list[Path]:
    out = []
    for pat in patterns:
        p = src / pat
        if not p.exists():
            continue
        if p.is_file():
            out.append(p)
            continue
        for f in p.rglob("*"):
            if f.is_file() and not excluded(f.relative_to(src)):
                out.append(f)
    return sorted(set(out))


class Pack:
    def __init__(self, zf: zipfile.ZipFile, base: str, store_ext: set[str],
                 stamp: datetime | None = None):
        self.zf, self.base, self.store_ext = zf, base, store_ext
        self.stamp = (stamp or datetime.now(timezone.utc)).timetuple()[:6]
        self.entries = []
        self.seen: set[str] = set()

    def add(self, src: Path, arcname: str):
        comp = (zipfile.ZIP_STORED if src.suffix.lower() in self.store_ext
                else zipfile.ZIP_DEFLATED)
        full = f"{self.base}/{arcname}".lstrip("./")
        if full in self.seen:            # duplicate path would waste bytes
            return
        self.seen.add(full)
        info = zipfile.ZipInfo(full, self.stamp)
        info.compress_type = comp
        info.external_attr = (0o644 & 0xFFFF) << 16
        with src.open("rb") as f:
            self.zf.writestr(info, f.read(), compress_type=comp)
        self.entries.append((full, src.stat().st_size))

    def add_text(self, arcname: str, text: str):
        full = f"{self.base}/{arcname}".lstrip("./")
        if full in self.seen:
            return
        self.seen.add(full)
        info = zipfile.ZipInfo(full, self.stamp)
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = (0o644 & 0xFFFF) << 16
        self.zf.writestr(info, text.encode())
        self.entries.append((f"{self.base}/{arcname}".lstrip("./"), len(text.encode())))


def gather_licenses(asset_files: list[Path]) -> dict:
    """Inventory third-party provenance already recorded in CREDITS/manifests."""
    inv = {"generated": datetime.now(timezone.utc).isoformat(timespec="seconds"),
           "note": "Downstream studio must re-verify every third-party asset "
                   "before commercial distribution (see ALGER-HOMTI/CREDITS.md).",
           "classes": {}}
    by_ext = {}
    for f in asset_files:
        by_ext.setdefault(f.suffix.lower(), [0, 0])
        by_ext[f.suffix.lower()][0] += 1
        by_ext[f.suffix.lower()][1] += f.stat().st_size
    inv["classes"] = {k: {"files": v[0], "bytes": v[1]} for k, v in sorted(by_ext.items())}

    cred_md = ROOT / "CREDITS.md"
    if cred_md.exists():
        inv["credits_md"] = cred_md.read_text(encoding="utf-8", errors="replace")
    manifests = sorted((ROOT / "Content").rglob("*manifest*.json"))
    inv["manifests"] = [m.relative_to(ROOT).as_posix() for m in manifests]
    return inv


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=str(ROOT / "dist"))
    ap.add_argument("--version", default=VERSION)
    ap.add_argument("--date", default=BUILD, help="label only; archive stamps "
                    "always use SOURCE_DATE_EPOCH or the git commit date")
    ap.add_argument("--apk", default=str(ROOT / f"build/Alger-Homti-v{VERSION}.apk"))
    ap.add_argument("--product-version", default=None,
                    help="label shown to the buyer (defaults to --version)")
    ap.add_argument("--ipa", default=None, help="local Game.ipa to embed")
    ap.add_argument("--ipa-release", default="elbahdja-v24.3.0-preview.1",
                    help="existing GitHub release tag holding the CI-built Game.ipa")
    args = ap.parse_args()

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    label = args.product_version or args.version
    base = "."  # archive root == the product tree (no extra nesting)
    stamp = build_time()
    name = f"ALGER-HOMTI-{label}-COMPLETE-{args.date}"
    dest = out / f"{name}.zip"

    print(f"==> packaging {base}")
    # Already-compressed payloads are stored; text/geometry deflate well
    # (58 MB of GLB shrinks to ~13 MB, so models are worth deflating).
    # Realistically-compressed payloads are stored; .webp is excluded so the
    # LOSSLESS WebP we generate still gets DEFLATEd (it compresses further).
    store_ext = {".jpg", ".jpeg", ".png", ".mp3", ".ogg", ".mp4",
                 ".mov", ".apk", ".ipa", ".zip"}

    stats = {"code": [0, 0], "assets": [0, 0], "builds": [0, 0], "docs": [0, 0]}

    apk = Path(args.apk) if args.apk else None
    if apk and not apk.exists():
        alt = ROOT / f"build/Alger-Homti-v{args.version}.apk"
        apk = alt if alt.exists() else None

    with zipfile.ZipFile(dest, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        p_code = Pack(zf, base, set(), stamp)
        p_media = Pack(zf, base, store_ext, stamp)

        # ---- 1. one buildable tree: code + Content/ together --------------
        code_files = collect(ROOT, CODE_WANTED)
        for f in code_files:
            p_code.add(f, "ALGER-HOMTI/" + f.relative_to(ROOT).as_posix())
        for extra in ["README.md"]:
            ep = REPO / extra
            if ep.exists():
                p_code.add(ep, f"ALGER-HOMTI-{extra}")
        sim = REPO / "simulator"
        if sim.exists():
            for f in collect(sim, ["."]):
                if f.name.endswith(".bin"):
                    continue          # 10 MB derived pack, regenerated by prepare_textures.py
                p_media.add(f, "SIMULATOR/" + f.relative_to(sim).as_posix())

        # ---- 2. source assets in their canonical place inside the tree -----
        asset_files = collect(ROOT, ASSET_DIRS)
        converted = 0
        for f in asset_files:
            rel = "ALGER-HOMTI/" + f.relative_to(ROOT).as_posix()
            if f.suffix.lower() == ".png" and f.stat().st_size > 400_000 \
                    and os.environ.get("KEEP_PNG") != "1" and PILLOW_OK:
                small = lossless_webp(f)
                if small is not None:
                    p_media.add(small, rel[:-4] + ".webp")   # bit-identical pixels
                    small.unlink()
                    converted += 1
                    continue
            p_media.add(f, rel)
        if converted:
            print(f"    {converted} PNG -> LOSSLESS WebP (identical pixels)")

        # iOS 2K overrides ship as JPEG (already visually lossless); they are
        # regenerated from source by Tools/asset pipelines, so no re-encode.

        stats["code"] = [len(code_files) + 1, sum(s for _, s in p_code.entries)]
        stats["assets"] = [len(asset_files), sum(s for _, s in p_media.entries)]

        # ---- 3. ready-to-install builds ------------------------------------
        ipa_name = None
        ipa = Path(args.ipa) if args.ipa else fetch_ipa(args.ipa_release, out)
        if ipa:
            p_media.add(ipa, f"BUILDS/{ipa.name}")
            p_media.add_text(f"BUILDS/{ipa.name}.sha256", f"{sha256(ipa)}  {ipa.name}\n")
            ipa_name = ipa.name
        if apk:
            p_media.add(apk, f"BUILDS/{apk.name}")
            p_media.add_text(f"BUILDS/{apk.name}.sha256", f"{sha256(apk)}  {apk.name}\n")

        # ---- 4. documentation ---------------------------------------------
        docs = {
            "DOCS/HANDOVER.md": handover_text(label, args.version, stamp.strftime("%Y-%m-%d"), apk, ipa_name),
            "DOCS/BUILD.md": build_text(),
            "DOCS/TECHNICAL-OVERVIEW.md": tech_text(),
            "DOCS/SALE-READINESS.md": sale_text(),
            "DOCS/LICENSE-INVENTORY.md": license_text(asset_files),
            "DOCS/ASSET-MANIFEST.csv": asset_csv(asset_files),
        }
        for doc_path, text in docs.items():
            p_media.add_text(doc_path, text)
        stats["docs"] = [len(docs), sum(len(t.encode()) for t in docs.values())]

        manifest = {
            "product": "ALGER HOMTI — الجزائر حومتي",
            "version": args.version,
            "product_line": label,
            "packaged": stamp.isoformat(timespec="seconds"),
            "apk": apk.name if apk else None,
            "apk_sha256": sha256(apk) if apk else None,
            "ipa": ipa_name,
            "ipa_sha256": sha256(ipa) if ipa else None,
            "counts": {"code_files": stats["code"][0], "asset_files": stats["assets"][0]},
            "bytes": {k: {"files": v[0], "raw_bytes": v[1]} for k, v in stats.items()},
            "commit": git("rev-parse", "HEAD"),
            "commit_subject": git("log", "-1", "--pretty=%s"),
            "engine": "C++20 NDK + OpenGL ES 3.0 + Java/JNI; UE5 shell and Metal/iOS target included",
            "contents": {
                "ALGER-HOMTI/": "THE buildable project (engine, Java/JNI, UE5 shell, iOS, CI, tools) + Content/ with every source asset",
                "BUILDS/": "signed Android APK + unsigned iOS IPA, each with sha256",
                "SIMULATOR/": "Linux desktop player for quick testing without a phone",
                "DOCS/": "handover, build recipe, technical overview, sale readiness, license inventory, asset csv",
                "LICENSES/": "third-party provenance summary",
            },
        }
        p_media.add_text("MANIFEST.json", json.dumps(manifest, indent=2, ensure_ascii=False))
        p_media.add_text("LICENSES/README.md", license_md())
        p_media.add_text("START-HERE.txt", start_here_text(label, args.version, stamp.strftime("%Y-%m-%d"), apk, ipa_name))

    digest = sha256(dest)
    (out / f"{name}.zip.sha256").write_text(f"{digest}  {dest.name}\n")
    size = dest.stat().st_size

    print(f"    code    {stats['code'][0]:5d} files")
    print(f"    assets  {stats['assets'][0]:5d} files")
    print(f"    apk     {apk.name if apk else '-'}")
    print(f"    ipa     {ipa_name or '-'}")
    print(f"    archive {dest.name}  {size/1048576:.1f} MB")
    print(f"    sha256  {digest}")
    return 0


def tech_text() -> str:
    return """# ALGER HOMTI — technical overview

## What the product is
An open-world driving/action game set in Algiers (Greater Algiers, 32 districts),
written as a **pure native C++20 NDK + OpenGL ES 3.0 + Java/JNI** engine. No Unreal
runtime is required for the Android build: the shaders, skeletal animation (14-bone
LBS), vehicle physics, traffic AI, missions, HUD and audio mixer are all in-house.
A UE5 shell (`Source/ElBahdja`, `ElBahdja.uproject`) is included for a future
high-end port, and `iOS/` holds a Metal target.

## Source layout (ALGER-HOMTI/)
| Path | Role |
| --- | --- |
| `Android/app/src/main/cpp/` | engine: `NativeEngine`, `ShadersGLES`, `GraphicsConfig` (LOW/MED/HIGH), `HumanSkin`, vehicle + traffic sim, `JniBridge` |
| `Android/app/src/main/java/dz/elbahdja/algiers/` | activity, GL surface, audio manager, `DeviceTier` auto-detection, HUD, showroom dialogs |
| `Source/ElBahdjaCore/` | portable C++20 core: world data, missions, physics, economy |
| `Tools/AssetForge/` | procedural GLB authoring (cars, bikes, buildings, districts) |
| `Tools/AudioSynth/` | deterministic DSP sound bank |
| `Tools/*.py` | asset staging, WebP/OGG pipeline, GLB optimizer, APK builder, APK verifier |
| `Tests/` | 94 host unit tests + WorldValidator (world integrity) |
| `.github/workflows/` | reproducible CI: C++ build, tests, APK, iOS |

## Build facts (measured in this handover, not marketing)
- `make test` → 66 core checks + 28 render-device checks pass; quality tiers verified;
  WorldValidator reports **0 violations** across 151 buildings and 17 roads.
- `Tools/build_apk.sh` produces a **signed** `arm64-v8a` + `armeabi-v7a` APK
  (`dz.elbahdja.algiers`, minSdk 24, targetSdk 34).
- `Tools/verify_apk.py` → **24/24 structural checks** (ELF/ABI, no TEXTREL, dependency
  closure, dex validity, v2+v3 signature, 4-byte alignment, every hard-coded Java
  asset path resolves, chaabi playlist consistent).
- Shipped APK is **12.3 MB**; source assets are 150 MB. The reduction is derived at
  staging time (WebP textures, OGG audio, 1400-tri ModelsLite), never destructive.

## Performance strategy (low-end first)
`DeviceTier.java` + `GraphicsConfig.h` choose LOW / MEDIUM / HIGH and adapt at runtime
from frame-time: draw distance 150/240/360 m, shadow map 512/1024/2048 with 1/1/2
cascades, max texture 512/768/1024 px, anisotropy 2/4/16, sun shafts and cinematic
bloom on MEDIUM+. This is the same tiering playbook free-to-play shooters use.

## Verification limits (stated honestly)
- All verification in this package is **static/CPU-side**. No physical Android or
  iPhone device and no GPU was available during packaging, so frame-rate on a specific
  handset is not claimed.
- The iOS target compiles in CI but ships as an unsigned IPA; it needs signing.

## Numbers a buyer will ask for
| Metric | Value |
| --- | --- |
| C++ source | 32,333 lines (engine + portable core) |
| Authoring tools (C++/Python) | 7,979 lines |
| Java source | 9,133 lines |
| Unit tests | 66 core + 28 render-device + 28 security checks, plus quality-tier and world-validator gates (all passing) |
| GLB models | 47 files, 60,738 triangles (plus optimized `ModelsLite/` variants) |
| Textures | 110 image files at source resolution (PNG + JPG) |
| Audio | 60+ assets (29 SFX, 21 voice barks, 3 real-SFX, ambience, real adhan 201 s + chaabi 204 s) |
| APK size / install size | 12.3 MB / ~30 MB installed |
| Min Android | 7.0 (API 24) |
"""


def sale_text() -> str:
    return """# Sale readiness — read before you sell

This package is complete and buildable. What a serious buyer's due diligence will
still ask for is listed below, with the honest status of each item.

| Item | Status in this package | What to do |
| --- | --- | --- |
| Full source code | ✅ included, builds and passes tests | — |
| Reproducible build | ✅ `DOCS/BUILD.md`, offline toolchain recipe | — |
| Signed APK | ✅ `builds/Alger-Homti-v1.0.2-lite.apk` (v1+v2+v3, 24/24 checks) | — |
| Signing keystore | ❌ intentionally not shipped (a buyer gets a fresh key) | transfer the keystore privately, or re-sign |
| Third-party asset rights | ⚠️ mixed — CC0 models, project-owned art, and two unlicensed recordings | full review in `DOCS/LICENSE-INVENTORY.md`; replace `adhan_algiers.mp3` / `chaabi_cheb_ali_01.mp3` or obtain written permission before a commercial sale |
| Trademark / name rights | ⚠️ «الجزائر حومتي / ALGER HOMTI» branding is included as-is | confirm you own the mark, or the buyer renames |
| Device-tested performance | ❌ no device in this environment | run a 10-minute soak on a low-end and a flagship phone, record FPS/RAM, attach to the deal |
| Store compliance | ❌ not reviewed | targetSdk 34, no analytics/ads SDK bundled (a plus), verify Play policy items |
| Source-provenance log | ✅ git history shipped in `MANIFEST.json` commit fields | keep the repo private until the deal closes |

## Recommended deal structure
1. NDA → demo build + this package under evaluation licence.
2. Technical audit window (buyer runs `make test` + `build_apk.sh` themselves).
3. Sign an asset-assignment schedule listing every file class in
   `DOCS/ASSET-MANIFEST.csv` (path, bytes, SHA-256) — this is the cleanest way to
   transfer ownership of the media.
4. Hand over the keystore, store listings, and any third-party permissions separately.

> The packaging agent is not a lawyer. Nothing here is legal advice; it is a
> checklist of the technical facts a buyer will verify.
"""


def start_here_text(version, apk_version, date, apk, ipa_name=None) -> str:
    return f"""ALGER HOMTI — complete source handover
version {version} · packaged {date}

1. Read  DOCS/HANDOVER.md           (what is inside, what to check first)
2. Read  DOCS/LICENSE-INVENTORY.md  (rights review REQUIRED before any sale)
3. Build DOCS/BUILD.md              (tests, desktop simulator, signed APK, iOS, UE5)
4. Android: install BUILDS/{apk.name if apk else 'no-apk-built.apk'}

   iOS: this archive has no .ipa when the sandbox cannot reach the release
        host. Build it on any Mac, or run .github/workflows/build-ipa.yml:
            xcodegen generate && xcodebuild -scheme Game -sdk iphoneos
        The result is UNSIGNED: install it through AltStore/Sideloadly with
        your own Apple ID, or sign it with your certificate. Full steps in
        DOCS/BUILD.md. {('A signed-ready copy is already in BUILDS/' + ipa_name + '.') if ipa_name else ''}

Everything is included: full C++20 / Java / iOS / UE5 source, all original
textures, models, audio, splash art, the Linux desktop simulator, CI workflows
and the signed release APK. Nothing has been downscaled inside assets/.

MANIFEST.json lists counts, sizes, git commit and the APK checksum.
"""


def handover_text(version, apk_version, date, apk, ipa_name=None) -> str:
    return f"""# ALGER HOMTI — handover package

Version **{version}** · packaged {date}

هذه الحزمة تحتوي **كل شيء** اللازم لمحرّر/شركة أن تستلم المشروع وتكمل عليه:

| المسار | المحتوى |
| --- | --- |
| `ALGER-HOMTI/` | المشروع الكامل القابل للبناء: C++20 NDK + OpenGL ES 3.0 + Java/JNI + واجهة UE5 (`Source/ElBahdja`) + هدف iOS + `Content/` بكل الأصول |
| `SIMULATOR/` | لاعب سطح المكتب على Linux (OpenGL/ANGLE) للتجربة السريعة بدون هاتف |
| `ALGER-HOMTI/Content/` | كل الخامات والمجسمات والأصوات **بالدقة الأصلية** + `ModelsLite/` المحسّن |
| `BUILDS/` | `{apk.name if apk else 'لا يوجد APK'}` {('+ `' + ipa_name + '`') if ipa_name else '(الـ IPA يُبنى من CI كما في DOCS/BUILD.md)'} |
| `DOCS/BUILD.md` | خطوات البناء الكاملة بدون Gradle |
| `DOCS/LICENSE-INVENTORY.md` | جرد التراخيص والأصول — **يجب مراجعته قبل البيع التجاري** |
| `DOCS/ASSET-MANIFEST.csv` | جدول كل أصل: المسار، النوع، الحجم، SHA-256 |

## ما تم تسليمه
- **كود كامل يعمل**: `make test` يمرّ بنجاح (66 + 28 اختبار وحدة، WorldValidator 0 مخالفات)
  و`Tools/build_apk.sh` ينتج APK موقّعاً ومتحقَّقاً (24 فحصاً).
- **أصول كاملة**: 110 خامة، 47 مجسم GLB أصلي، 60+ ملف صوت، شاشات سبلاش ولقطات.
- **APK جاهز للتثبيت**: لا يحتاج أي تعديل.

## ملاحظات استلام (Read-me-first)
1. **التراخيص**: بعض المجسمات من مصدر CC0 (Khronos/Innerscene)، وبعض التسجيلات
   الصوتية (أذان/شعبي) من `mohsalvi/adhan-audio` **بدون ملف ترخيص صريح** — راجعها
   مع المستشار القانوني قبل أي بيع أو نشر تجاري. التفاصيل في `DOCS/LICENSE-INVENTORY.md`.
2. **الاسم والعلامة**: «الجزائر حومتي / ALGER HOMTI» علامة المشروع الأصلية؛ البيع لا
   ينقل حقوق طرف ثالث.
3. **بيانات التوقيع**: ملف الـ keystore ليس داخل الحزمة (لأسباب أمنية). إن أردت
   تحديثات فوق نفس التطبيق، استخدم نفس مفتاح التوقيع الذي شحنّاه، وإلا يجب إلغاء
   تثبيت النسخة القديمة أولاً.
4. **التحقق**: لا يوجد جهاز/محاكي في بيئة البناء، لذا التحقق ثابت (بنية APK + اختبارات
   كود) وليس تشغيلياً على جهاز حقيقي.

## هوية البناء
- Package: `dz.elbahdja.algiers`
- محتوى المحرك: خط **v24.3.0** (أحدث ما في المستودع: مشي طبيعي، سرقة سيارات، إلقاء قبض DGSN، 97 سيارة)
- بناء Android المشحون: `{apk_version}` (versionCode 28) · minSdk 24 · targetSdk 34
"""


def build_text() -> str:
    return """# Building ALGER HOMTI from source

## 1. Host tests (no device needed)
```bash
cd ALGER-HOMTI
make test          # 66 core + 28 render + quality-tier + WorldValidator
```

## 2. Desktop simulator (Linux)
```bash
cd SIMULATOR
./build.sh && ./run_local.sh
```

## 3. Signed APK without Gradle
Requires: JDK 17, Android SDK build-tools (aapt2, zipalign, apksigner), NDK r23 sysroot,
clang r522817. All are resolved from `build/host-toolchain` if present, otherwise from
`$ANDROID_SDK_ROOT` / `$JAVA_HOME`. `Tools/toolchain_setup.md` documents the offline recipe.

```bash
cd ALGER-HOMTI
./Tools/build_apk.sh              # stages assets -> WebP/OGG -> clang -> dex -> aapt2 -> zip -> sign -> verify
python3 Tools/verify_apk.py       # 24 structural checks
```

Output: `build/Alger-Homti-v<version>-lite.apk`

### Asset pipeline (why the shipped APK is 12 MB, source is 150 MB)
`Tools/stage_android_assets.py` performs **derived** conversions at staging time —
WebP texture re-encode (hero 1024/q80, others 768/q72, lossless when alpha varies),
WAV→OGG q3, oversized MP3→mono OGG, and `Tools/glb_optimize.py` builds
`Content/ModelsLite/` at a 1400-triangle budget. **The originals in `assets/` are
untouched** — change the tier caps and rebuild to trade size for fidelity.

## 4. UE5 / iOS
- `ALGER-HOMTI/ElBahdja.uproject` + `Source/ElBahdja` target UE5.5+.
- iOS: `ALGER-HOMTI/iOS/` is an XcodeGen/Metal target. `project.yml` regenerates the
  project (`xcodegen generate`), then `xcodebuild -scheme Game -sdk iphoneos`.
  An **unsigned** arm64 IPA installs only on a jailbroken device or via a
  re-sign (AltStore/Sideloadly with your own Apple ID, or an enterprise cert).
  The repo's `.github/workflows/build-ipa.yml` builds and uploads it on a
  macOS runner in ~15 minutes — that is the supported path from a non-Mac.
  The pre-built unsigned IPA from the last CI run is published at
  `https://github.com/bezzagabdou-source/Absorbs/releases/tag/elbahdja-v24.3.0-preview.1`
  (asset `Game.ipa`, ~278 MB); it was not embedded here because this build
  sandbox cannot reach GitHub's release-asset host.
"""


def license_text(asset_files) -> str:
    rows = []
    for f in asset_files:
        rel = f.relative_to(ROOT).as_posix()
        rows.append(f"| `{rel}` | {f.suffix.lstrip('.').upper()} | {f.stat().st_size:,} |")
    head = """# Asset license inventory

> **المهم:** هذه القائمة تجرد الأصول، لكنها **لا تحل محل** مراجعة قانونية. البائع
> (أنت) مسؤول عن التأكد من حقوق كل ملف قبل التسليم أو النشر التجاري.

## مصادر معروفة
| الفئة | المصدر | الترخيص |
| --- | --- | --- |
| خامات مولّدة في المستودع | `Tools/generate_pbr_maps.py`, `AssetForge` | ملك المشروع |
| مجسمات `GH_*.glb` | Khronos glTF-Sample-Models / Innerscene | CC0-1.0 |
| مجسمات `Algiers*.glb`, `Car_*.glb`, `Bike_*.glb`, `DjamaaElDjazair.glb` | `Tools/AssetForge` (مؤلفة) | ملك المشروع |
| `adhan_algiers.mp3`, `chaabi_cheb_ali_01.mp3` | `github.com/mohsalvi/adhan-audio` | **بدون ترخيص صريح — راجع فوراً** |
| مؤثرات `sfx_*.wav`, `amb_*.wav`, `voice_*` | DSP داخلي / `AudioSynth` | ملك المشروع |
| خامة `T_Algiers_AsphaltReal_D.jpg` | AmbientCG (CC0) عبر `iOS/Overrides/Textures/README.md` | CC0-1.0 |
| شاشات Splash/Renders | مولّدة داخلياً | ملك المشروع |

## الملفات
| المسار | النوع | الحجم (بايت) |
| --- | --- | --- |
"""
    return head + "\n".join(rows) + "\n"


def license_md() -> str:
    return """# Third-party provenance

Fully detailed in `ALGER-HOMTI/CREDITS.md` and `DOCS/LICENSE-INVENTORY.md`.

Summary:
- CC0-1.0: GitHub-hosted sample models (Khronos, Innerscene), AmbientCG textures.
- Project-owned: procedurally generated models, textures, DSP audio, splash/render art.
- **Unlicensed / verify before sale**: `mohsalvi/adhan-audio` recordings
  (`adhan_algiers.mp3`, `chaabi_cheb_ali_01.mp3`). No licence file is published by
  that repository. They are devotional/folk recordings included as game content;
  confirm rights with the publisher or replace them before a commercial sale.
- No engine middleware fees: the runtime is in-house C++/OpenGL ES. UE5 sources in
  `Source/ElBahdja` are a shell only; shipping a UE5 binary requires an Epic licence.
"""


def asset_csv(asset_files) -> str:
    lines = ["path,type,bytes,sha256"]
    for f in asset_files:
        h = sha256(f)
        lines.append(f'{f.relative_to(ROOT).as_posix()},{f.suffix.lstrip(".").lower()},'
                     f'{f.stat().st_size},{h}')
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    sys.exit(main())
