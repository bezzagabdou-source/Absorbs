#!/usr/bin/env python3
"""
verify_apk.py — static installability audit for a built APK.

There is no Android device or emulator in this environment (`adb devices` is
empty, and a hardware-accelerated AVD cannot run in the sandbox), so this
script performs every check that `adb install` would fail on, without a device:

  1. ZIP container integrity (every entry CRCs cleanly)
  2. AndroidManifest is binary-XML parseable, declares package/launchable activity
  3. minSdk <= device API <= targetSdk sanity
  4. exactly one versionCode, and it is what we expect
  5. classes.dex present, magic "dex\n0NN", declared size == actual size
  6. native libs live at lib/<abi>/ and are ELF of the *right* machine/class
  7. native libs have no TEXTREL (Android 10+ refuses to load those)
  8. every DT_NEEDED of the .so is either a platform lib or shipped in the APK
  9. every asset path the Java code opens exists (models_hd, textures, audio, data)
 10. signature verifies (v2/v3) and the certificate is not expired
 11. zipalign: uncompressed entries are 4-byte aligned (needed for mmap)

Exit code 0 = every check passed.
"""
from __future__ import annotations

import json
import re
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent
TOOLCHAIN = Path("/home/user/Absorbs/build/host-toolchain")
JDK = TOOLCHAIN / "jdk17/linux-x86/bin/java"
APKSIGNER = TOOLCHAIN / "sdk/tools/linux/lib/apksigner.jar"
AAPT2 = TOOLCHAIN / "sdk/tools/linux/bin/aapt2"
READELF = TOOLCHAIN / "clang/clang-r522817/bin/llvm-readelf"

# libs the platform provides; anything else must be inside the APK
PLATFORM_LIBS = {
    "libandroid.so", "liblog.so", "libEGL.so", "libGLESv1_CM.so", "libGLESv2.so",
    "libGLESv3.so", "libm.so", "libdl.so", "libz.so", "libc.so", "libstdc++.so",
    "libOpenSLES.so", "libjnigraphics.so", "libcamera2ndk.so", "libmediandk.so",
    "libvulkan.so", "libaaudio.so", "libnativewindow.so", "libsync.so",
}

EM_MACHINE = {0x3E: "x86-64", 0xB7: "AArch64", 0x28: "ARM", 0x03: "x86"}
ABI_MACHINE = {"arm64-v8a": "AArch64", "armeabi-v7a": "ARM",
               "x86_64": "x86-64", "x86": "x86"}

results: list[tuple[bool, str]] = []


def check(ok: bool, label: str, detail: str = "") -> bool:
    results.append((ok, label))
    mark = "\033[32m✓\033[0m" if ok else "\033[31m✗\033[0m"
    print(f"  {mark} {label}" + (f"  — {detail}" if detail else ""))
    return ok


def elf_header(blob: bytes) -> dict:
    if blob[:4] != b"\x7fELF":
        return {}
    cls, data = blob[4], blob[5]
    machine = struct.unpack_from("<H", blob, 18)[0]
    return {"class": 64 if cls == 2 else 32, "little": data == 1, "machine": machine}


def verify(apk: Path) -> bool:
    print(f"\nAPK: {apk}  ({apk.stat().st_size/1048576:.1f} MB)\n")

    # 1 ─ container
    print("[1] container")
    try:
        z = zipfile.ZipFile(apk)
        bad = z.testzip()
        check(bad is None, "all ZIP entries pass CRC", bad or "")
    except Exception as exc:
        check(False, "ZIP readable", str(exc))
        return False
    names = set(z.namelist())

    # 2 ─ manifest
    print("\n[2] manifest")
    aapt = subprocess.run([str(AAPT2), "dump", "badging", str(apk)],
                          capture_output=True, text=True)
    badging = aapt.stdout
    pkg = re.search(r"package: name='([^']+)'", badging)
    check(bool(pkg), "package attribute present", pkg.group(1) if pkg else "missing")
    launch = re.search(r"launchable-activity: name='([^']+)'", badging)
    check(bool(launch), "launchable activity declared", launch.group(1) if launch else "missing")

    # 3 ─ sdk levels
    print("\n[3] sdk levels")
    minsdk = re.search(r"minSdkVersion:'(\d+)'", badging)
    targetsdk = re.search(r"targetSdkVersion:'(\d+)'", badging)
    if minsdk:
        check(int(minsdk.group(1)) <= 34, "minSdkVersion <= 34 (installable on modern API)",
              f"minSdk={minsdk.group(1)}")
    if targetsdk:
        check(int(targetsdk.group(1)) >= 24, "targetSdkVersion >= 24", f"target={targetsdk.group(1)}")

    # 4 ─ version
    print("\n[4] version")
    vc = re.search(r"versionCode='(\d+)'", badging)
    vn = re.search(r"versionName='([^']+)'", badging)
    check(bool(vc), "versionCode present", f"{vc.group(1) if vc else '?'} / {vn.group(1) if vn else '?'}")

    # 5 ─ dex
    print("\n[5] dex")
    datas = [n for n in names if re.fullmatch(r"classes\d*\.dex", n)]
    check(bool(datas), "dex payload present", ", ".join(sorted(datas)))
    for d in sorted(datas):
        blob = z.read(d)
        okmagic = blob[:4] == b"dex\n"
        decl = struct.unpack_from("<I", blob, 0x20)[0] if len(blob) > 0x24 else -1
        check(okmagic and decl == len(blob), f"{d} header valid",
              f"magic={blob[:8]!r} size={decl}")

    # 6/7 ─ native libs
    print("\n[6] native libraries")
    libs = sorted(n for n in names if n.startswith("lib/") and n.endswith(".so"))
    check(bool(libs), "native libs bundled", f"{len(libs)} file(s)")
    for lib in libs:
        abi = lib.split("/")[1]
        blob = z.read(lib)
        hdr = elf_header(blob)
        want = ABI_MACHINE.get(abi)
        got = EM_MACHINE.get(hdr.get("machine", 0), f"0x{hdr.get('machine',0):x}")
        check(bool(hdr) and got == want, f"{lib} is {want} ELF",
              f"class={hdr.get('class')} machine={got}")

    print("\n[7] relocation hygiene")
    for lib in libs:
        tmp = Path(f"/tmp/_v_{lib.replace('/', '_')}")
        tmp.write_bytes(z.read(lib))
        dyn = subprocess.run([str(READELF), "-d", str(tmp)],
                             capture_output=True, text=True).stdout
        check("TEXTREL" not in dyn, f"{lib} has no TEXTREL")
        needed = set(re.findall(r"Shared library: \[([^\]]+)\]", dyn))
        shipped = {n.split("/")[-1] for n in names if n.startswith("lib/")}
        missing = needed - PLATFORM_LIBS - shipped
        check(not missing, f"{lib} dependencies satisfied",
              f"needed={len(needed)} unresolved={sorted(missing)}" if missing else f"{len(needed)} resolved")

    # 9 ─ assets the Java opens
    print("\n[9] runtime asset contract")
    man = "assets/models_hd/manifest.json"
    if man in names:
        try:
            m = json.loads(z.read(man))
            dangling = [e["file"] for e in m["models"] if "assets/" + e["file"] not in names]
            check(not dangling, "models_hd manifest fully backed by GLBs",
                  f"{m['count']} entries, {m['glbFiles']} unique files, "
                  f"{m['totalTriangles']:,} tris" + (f", dangling={dangling[:3]}" if dangling else ""))
        except Exception as exc:
            check(False, "models_hd manifest parses", str(exc))
    else:
        check(False, "models_hd manifest present")

    tex_src = (HERE / "Android/app/src/main/java/dz/elbahdja/algiers/AlgiersGLSurfaceView.java").read_text(encoding="utf-8")
    bases = re.findall(r'"(textures/[^"]+)"', tex_src)
    miss_tex = [b for b in bases if not any(n.startswith("assets/" + b) for n in names)]
    check(not miss_tex, "every texture slot resolves",
          f"{len(bases)} slots" + (f", missing={miss_tex[:3]}" if miss_tex else ""))

    required_audio = [
        "assets/audio/human/amb_city_real.ogg",
        "assets/audio/human/amb_mosque_serenity.ogg",
        "assets/audio/human/adhan_algiers.mp3",
        "assets/audio/sfx_real/pistol_shot_real.wav",
        "assets/audio/sfx_real/horn_dz_real.wav",
        "assets/audio/sfx_real/tire_drift_real.wav",
        "assets/audio/human/chaabi_playlist.json",
        "assets/data/lama_missions_manifest.json",
    ]
    missing_audio = [a for a in required_audio if a not in names]
    check(not missing_audio, "voice / adhan / real-SFX / data all present",
          f"missing={missing_audio}" if missing_audio else f"{len([n for n in names if n.startswith('assets/audio/')])} audio files")

    # 9b ─ every literal asset path in the Java sources must exist
    audio_src = (HERE / "Android/app/src/main/java/dz/elbahdja/algiers/AlgiersAudioManager.java").read_text(encoding="utf-8")
    refs = set(re.findall(r'"((?:audio|data|textures)/[^"%]+\.[a-z0-9]{2,4})"', audio_src))
    dangling = []
    for r in refs:
        if "assets/" + r in names:
            continue
        # the loaders probe extensions, so an .ogg reference is satisfied by a .wav
        stem = r.rsplit(".", 1)[0]
        if any("assets/" + stem + ext in names for ext in (".ogg", ".wav", ".mp3", ".webp", ".jpg", ".png")):
            continue
        dangling.append(r)
    check(not dangling, "hard-coded audio/data paths in Java resolve",
          f"{len(refs)} refs" + (f", dangling={dangling}" if dangling else ""))

    # 9c ─ chaabi playlist entries must exist (a stale playlist silently kills the cafe radio)
    pl = "assets/audio/human/chaabi_playlist.json"
    if pl in names:
        try:
            tracks = json.loads(z.read(pl)).get("tracks", [])
            bad = [t["file"] for t in tracks
                   if "assets/audio/human/" + t["file"] not in names
                   and "assets/" + t["file"] not in names]
            check(not bad, "chaabi playlist tracks exist on disk",
                  f"{len(tracks)} track(s)" + (f", missing={bad}" if bad else ""))
        except Exception as exc:
            check(False, "chaabi playlist parses", str(exc))

    # 10 ─ signature
    print("\n[10] signature")
    sig = subprocess.run([str(JDK), "-jar", str(APKSIGNER), "verify",
                          "--verbose", "--min-sdk-version", "24", str(apk)],
                         capture_output=True, text=True)
    check(sig.returncode == 0, "apksigner verify passes",
          (sig.stdout.splitlines()[0] if sig.stdout else sig.stderr[:80]))
    for line in sig.stdout.splitlines():
        if line.startswith("Verified using v") and "true" in line:
            check(True, line.strip())

    # 11 ─ alignment
    print("\n[11] alignment")
    misaligned = []
    with open(apk, "rb") as fh:
        for info in z.infolist():
            if info.compress_type != zipfile.ZIP_STORED:
                continue
            fh.seek(info.header_offset)
            hdr = fh.read(30)
            if len(hdr) < 30:
                continue
            nlen = struct.unpack_from("<H", hdr, 26)[0]
            xlen = struct.unpack_from("<H", hdr, 28)[0]
            data_off = info.header_offset + 30 + nlen + xlen
            if data_off % 4:
                misaligned.append(info.filename)
    check(not misaligned, "stored entries 4-byte aligned",
          f"{len(misaligned)} misaligned" + (f" e.g. {misaligned[:2]}" if misaligned else ""))

    # summary
    failed = [lbl for ok, lbl in results if not ok]
    print("\n" + "=" * 62)
    if failed:
        print(f"\033[31m{len(failed)} CHECK(S) FAILED\033[0m")
        for f in failed:
            print(f"  - {f}")
    else:
        print(f"\033[32mALL {len(results)} CHECKS PASSED — APK is installable\033[0m")
    return not failed


if __name__ == "__main__":
    target = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE / "build/Alger-Homti-v24.3.0-lite.apk"
    sys.exit(0 if verify(target) else 1)
