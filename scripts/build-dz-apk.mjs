#!/usr/bin/env node
/**
 * build-dz-apk.mjs — builds public/dz-world/DZ-World-3D.apk (the Android app for the DZ World game)
 * without Android Studio or the Android SDK.
 *
 * How it works
 *   The app is a thin WebView shell (scripts/apk-assets/base-shell.apk) that loads a web URL.
 *   The shell is byte-patched **in place** (every replacement has the exact same length, so the
 *   DEX string table stays sorted, the AXML string pool offsets stay valid and the ARSC chunk
 *   sizes stay intact):
 *     classes.dex        https://marketplace-fixed.vercel.app/  -> https://maqam-dz-world-3d.vercel.app/
 *                        marketplace-fixed.vercel.app          -> maqam-dz-world-3d.vercel.app
 *                        (+ DEX SHA-1 signature + Adler-32 checksum recomputed)
 *     AndroidManifest    android:label "DZ Exchange" -> "DZ World 3D"
 *                        package app.dzexchange.marketplace -> app.maqam.dz.world.algeria
 *     resources.arsc     package name  app.dzexchange.marketplace -> app.maqam.dz.world.algeria
 *                        ic_launcher_background #ff0f766e -> #ff024728 (matches the new icon)
 *   The PNG launcher icons (res/*.png) are replaced with the DZ World icon set
 *   (scripts/apk-assets/icons/<density>-ic_launcher*.png).
 *   A fresh ZIP is written with 4-byte alignment for stored entries (resources.arsc, *.png),
 *   then signed with the official Android apksigner (JAR v1 + APK Signature Scheme v2 + v3).
 *
 * Signing key: scripts/apk-assets/signing/dzworld.p12 (PKCS#12, alias "dzworld", password dzworld123 — override with DZ_KS_PASS).
 *   The certificate is self-signed: CN=DZ World 3D, O=DZ World, C=DZ, RSA 2048, valid until 2054. Keep it: Android only
 *   installs updates signed with the same key.
 *
 * Requirements
 *   APKSIGNER_JAR  path to apksigner.jar  (AOSP build-tools; e.g. npm i @postar/apktool-node → node_modules/@postar/apktool-node/lib/apksigner.jar)
 *   JAVA_BIN       path to a Java 11+ executable (e.g. pip install jdk4py → <site-packages>/jdk4py/java-runtime/bin/java)
 *   If either is missing the script exits with code 2 and leaves the APK unsigned (still buildable with SKIP_SIGN=1).
 *
 * Usage
 *   node scripts/build-dz-apk.mjs                 # build + sign  -> public/dz-world/DZ-World-3D.apk
 *   SKIP_SIGN=1 node scripts/build-dz-apk.mjs     # unsigned        -> public/dz-world/DZ-World-3D-unsigned.apk
 */
import { readFileSync, writeFileSync, existsSync, readdirSync, mkdtempSync, rmSync } from "node:fs";
import { join, resolve, dirname } from "node:path";
import { tmpdir } from "node:os";
import { execFileSync } from "node:child_process";
import zlib from "node:zlib";
import crypto from "node:crypto";

const ROOT = resolve(".");
const ASSETS = join(ROOT, "scripts/apk-assets");
const SHELL = join(ASSETS, "base-shell.apk");
const ICONS = join(ASSETS, "icons");
const KEYSTORE = join(ASSETS, "signing/dzworld.p12"); // PKCS#12 keystore (alias "dzworld"), made with openssl from dzworld-cert.pem + dzworld-key.pem
const KS_PASS = process.env.DZ_KS_PASS || "dzworld123";
const OUT_SIGNED = join(ROOT, "public/dz-world/DZ-World-3D.apk");
const OUT_UNSIGNED = join(ROOT, "public/dz-world/DZ-World-3D-unsigned.apk");

const PATCH = {
  host: ["marketplace-fixed.vercel.app", "maqam-dz-world-3d.vercel.app"], // 28 chars each
  url: ["https://marketplace-fixed.vercel.app/", "https://maqam-dz-world-3d.vercel.app/"], // 36 chars each
  label: ["DZ Exchange", "DZ World 3D"], // 11 UTF-16 units each
  pkg: ["app.dzexchange.marketplace", "app.maqam.dz.world.algeria"], // 26 chars each
  color: [Buffer.from("6e760fff", "hex"), Buffer.from("284702ff", "hex")], // #ff0f766e -> #ff024728 (LE ARGB)
};

// icon resource file (from the shell's resource table) -> new PNG
const ICON_FILES = {
  "res/9w.png": "mdpi-ic_launcher.png", "res/QZ.png": "mdpi-ic_launcher_foreground.png", "res/zR.png": "mdpi-ic_launcher_round.png",
  "res/yn.png": "hdpi-ic_launcher.png", "res/zr.png": "hdpi-ic_launcher_foreground.png", "res/8c.png": "hdpi-ic_launcher_round.png",
  "res/FS.png": "xhdpi-ic_launcher.png", "res/Em.png": "xhdpi-ic_launcher_foreground.png", "res/wb.png": "xhdpi-ic_launcher_round.png",
  "res/RJ.png": "xxhdpi-ic_launcher.png", "res/Lf.png": "xxhdpi-ic_launcher_foreground.png", "res/fO.png": "xxhdpi-ic_launcher_round.png",
  "res/o-.png": "xxxhdpi-ic_launcher.png", "res/as.png": "xxxhdpi-ic_launcher_foreground.png", "res/Gc.png": "xxxhdpi-ic_launcher_round.png",
};

const fail = (m) => { console.error("✗ " + m); process.exit(1); };
const ok = (m) => console.log("✓ " + m);

if (!existsSync(SHELL)) fail("missing " + SHELL);
for (const [a, b] of [PATCH.host, PATCH.url, PATCH.label, PATCH.pkg]) {
  if (a.length !== b.length) fail(`length mismatch: "${a}" vs "${b}"`);
}
if (PATCH.color[0].length !== PATCH.color[1].length) fail("color length mismatch");

// ───────────────────────────── ZIP read ─────────────────────────────
function readZip(buf) {
  // locate EOCD
  let eocd = -1;
  for (let i = buf.length - 22; i >= Math.max(0, buf.length - 65557); i--) {
    if (buf.readUInt32LE(i) === 0x06054b50) { eocd = i; break; }
  }
  if (eocd < 0) throw new Error("EOCD not found");
  const count = buf.readUInt16LE(eocd + 10);
  let p = buf.readUInt32LE(eocd + 16);
  const entries = [];
  for (let k = 0; k < count; k++) {
    if (buf.readUInt32LE(p) !== 0x02014b50) throw new Error("bad central dir at " + p);
    const method = buf.readUInt16LE(p + 10);
    const crc = buf.readUInt32LE(p + 16);
    const csize = buf.readUInt32LE(p + 20);
    const usize = buf.readUInt32LE(p + 24);
    const nameLen = buf.readUInt16LE(p + 28);
    const extraLen = buf.readUInt16LE(p + 30);
    const commentLen = buf.readUInt16LE(p + 32);
    const localOff = buf.readUInt32LE(p + 42);
    const name = buf.toString("utf8", p + 46, p + 46 + nameLen);
    // local header
    if (buf.readUInt32LE(localOff) !== 0x04034b50) throw new Error("bad local header: " + name);
    const lNameLen = buf.readUInt16LE(localOff + 26);
    const lExtraLen = buf.readUInt16LE(localOff + 28);
    const dataOff = localOff + 30 + lNameLen + lExtraLen;
    const raw = buf.subarray(dataOff, dataOff + csize);
    const data = method === 0 ? Buffer.from(raw) : zlib.inflateRawSync(raw);
    if (data.length !== usize) throw new Error("size mismatch: " + name);
    entries.push({ name, method, data });
    p += 46 + nameLen + extraLen + commentLen;
  }
  return entries;
}

// ───────────────────────────── ZIP write (with alignment) ─────────────────────────────
function buildZip(entries) {
  const chunks = [];
  const central = [];
  let offset = 0;
  for (const e of entries) {
    const name = Buffer.from(e.name, "utf8");
    const crc = zlib.crc32(e.data) >>> 0;
    let method = e.method, payload = e.data, extra = Buffer.alloc(0);
    if (method === 8) {
      const deflated = zlib.deflateRawSync(e.data, { level: 9 });
      if (deflated.length < e.data.length) payload = deflated; else method = 0; // don't grow
    }
    if (method === 0) {
      // align stored data to 4 bytes (needed for resources.arsc and memory-mapped PNGs)
      const base = (offset + 30 + name.length) % 4;
      let pad = (4 - base) % 4;
      if (pad > 0) {
        const total = pad < 4 ? pad + 4 : pad; // extra field = 4-byte header + payload
        extra = Buffer.alloc(total, 0);
        extra.writeUInt16LE(0xd935, 0); extra.writeUInt16LE(total - 4, 2); // Android ZIP alignment extra field
      }
      payload = e.data;
    }
    const lh = Buffer.alloc(30);
    lh.writeUInt32LE(0x04034b50, 0); lh.writeUInt16LE(20, 4); lh.writeUInt16LE(0x0800, 6); // utf-8 names
    lh.writeUInt16LE(method, 8); lh.writeUInt32LE(crc, 14);
    lh.writeUInt32LE(payload.length, 18); lh.writeUInt32LE(e.data.length, 22);
    lh.writeUInt16LE(name.length, 26); lh.writeUInt16LE(extra.length, 28);
    chunks.push(lh, name, extra, payload);
    const cd = Buffer.alloc(46);
    cd.writeUInt32LE(0x02014b50, 0); cd.writeUInt16LE(0x031e, 4); cd.writeUInt16LE(20, 6);
    cd.writeUInt16LE(0x0800, 8); cd.writeUInt16LE(method, 10); cd.writeUInt32LE(crc, 16);
    cd.writeUInt32LE(payload.length, 20); cd.writeUInt32LE(e.data.length, 24);
    cd.writeUInt16LE(name.length, 28); cd.writeUInt16LE(extra.length, 30);
    cd.writeUInt32LE((0o100644 << 16) >>> 0, 38); cd.writeUInt32LE(offset, 42);
    central.push(cd, name, extra);
    offset += lh.length + name.length + extra.length + payload.length;
  }
  const cdBuf = Buffer.concat(central);
  const eocd = Buffer.alloc(22);
  eocd.writeUInt32LE(0x06054b50, 0); eocd.writeUInt16LE(entries.length, 8); eocd.writeUInt16LE(entries.length, 10);
  eocd.writeUInt32LE(cdBuf.length, 12); eocd.writeUInt32LE(offset, 16);
  return Buffer.concat([...chunks, cdBuf, eocd]);
}

// ───────────────────────────── same-length patchers ─────────────────────────────
function patchAsciiOnce(buf, from, to, what) {
  const a = Buffer.from(from, "ascii"), b = Buffer.from(to, "ascii");
  const i = buf.indexOf(a);
  if (i < 0) throw new Error("not found: " + what);
  if (buf.indexOf(a, i + 1) >= 0) throw new Error("not unique: " + what);
  b.copy(buf, i);
  return i;
}
function patchUtf16Once(buf, from, to, what) {
  const a = Buffer.from(from, "utf16le"), b = Buffer.from(to, "utf16le");
  if (a.length !== b.length) throw new Error("length mismatch: " + what);
  const i = buf.indexOf(a);
  if (i < 0) throw new Error("not found: " + what);
  if (buf.indexOf(a, i + 1) >= 0) throw new Error("not unique: " + what);
  b.copy(buf, i);
  return i;
}

// ───────────────────────────── main ─────────────────────────────
console.log("DZ World APK builder");
const entries = readZip(readFileSync(SHELL));
ok(`shell: ${entries.length} entries (${(readFileSync(SHELL).length / 1024).toFixed(0)} KB)`);

// 1) classes.dex — URL + host (the URL string last; it sorts between "https" and "ic_launcher", the host between "m$3" and "mipmap")
{
  const e = entries.find((x) => x.name === "classes.dex");
  if (!e) fail("classes.dex missing");
  let dex = e.data;
  // exactly one standalone URL, two host occurrences (one inside the URL)
  const urlBuf = Buffer.from(PATCH.url[0], "ascii");
  if (dex.indexOf(urlBuf) !== dex.lastIndexOf(urlBuf)) fail("URL not unique");
  patchAsciiOnce(dex, PATCH.url[0], PATCH.url[1], "START_URL");
  const hostCount = (dex.toString("latin1").split(PATCH.host[0]).length - 1);
  if (hostCount !== 1) fail("expected 1 remaining host occurrence, got " + hostCount);
  patchAsciiOnce(dex, PATCH.host[0], PATCH.host[1], "APP_HOST");
  // recompute DEX signature (SHA-1 of bytes 32..end) and checksum (Adler-32 of bytes 12..end)
  const sha1 = crypto.createHash("sha1").update(dex.subarray(32)).digest();
  sha1.copy(dex, 12);
  const adler = zlib.adler32 !== undefined ? zlib.adler32(dex.subarray(12)) >>> 0 : null;
  let chk;
  if (adler !== null) chk = adler;
  else { chk = 1; for (let i = 12; i < dex.length; i++) { chk = (chk + dex[i]) % 65521; if (chk >= 65521) chk -= 65521; } }
  // proper adler32 (a + b<<16)
  { let a = 1, b = 0; for (let i = 12; i < dex.length; i++) { a = (a + dex[i]) % 65521; b = (b + a) % 65521; } chk = ((b << 16) | a) >>> 0; }
  dex.writeUInt32LE(chk, 8);
  e.data = dex; e.method = 8;
  ok(`classes.dex: URL -> ${PATCH.url[1]} ; host -> ${PATCH.host[1]} ; sha1/adler32 recomputed`);
}

// 2) AndroidManifest.xml — label + package (only the package attr, NOT the fully-qualified activity name)
{
  const e = entries.find((x) => x.name === "AndroidManifest.xml");
  if (!e) fail("AndroidManifest.xml missing");
  e.data = Buffer.from(e.data);
  patchUtf16Once(e.data, PATCH.label[0], PATCH.label[1], "manifest label");
  patchUtf16Once(e.data, PATCH.pkg[0] + "\0", PATCH.pkg[1] + "\0", "manifest package");
  e.method = 8;
  ok(`AndroidManifest.xml: label -> "${PATCH.label[1]}" ; package -> ${PATCH.pkg[1]} (activity class kept fully-qualified)`);
}

// 3) resources.arsc — package name + launcher background colour
{
  const e = entries.find((x) => x.name === "resources.arsc");
  if (!e) fail("resources.arsc missing");
  e.data = Buffer.from(e.data);
  patchUtf16Once(e.data, PATCH.pkg[0], PATCH.pkg[1], "arsc package");
  const ci = e.data.indexOf(PATCH.color[0]);
  if (ci < 0 || e.data.indexOf(PATCH.color[0], ci + 1) >= 0) fail("launcher background colour entry not unique");
  PATCH.color[1].copy(e.data, ci);
  e.method = 0;
  ok(`resources.arsc: package -> ${PATCH.pkg[1]} ; background colour -> #ff024728`);
}

// 4) icons
let iconCount = 0;
for (const [resName, iconFile] of Object.entries(ICON_FILES)) {
  const e = entries.find((x) => x.name === resName);
  const src = join(ICONS, iconFile);
  if (!e) fail("icon resource missing in shell: " + resName);
  if (!existsSync(src)) fail("icon asset missing: " + src);
  e.data = readFileSync(src); e.method = 0; iconCount++;
}
ok(`${iconCount} launcher icon PNGs replaced (mdpi → xxxhdpi · square / round / adaptive foreground)`);

// 5) drop old signature entries (apksigner strips them anyway)
const cleaned = entries.filter((e) => !e.name.startsWith("META-INF/"));
const unsigned = buildZip(cleaned);
ok(`zip rebuilt: ${cleaned.length} entries, ${(unsigned.length / 1024).toFixed(1)} KB, stored entries 4-byte aligned`);

// 6) sign with the official apksigner
const javaBin = process.env.JAVA_BIN || ["/tmp/jdk4py_pkg/jdk4py/java-runtime/bin/java"].find(existsSync);
const apksignerJar = process.env.APKSIGNER_JAR || [
  "/tmp/tools/node_modules/@postar/apktool-node/lib/apksigner.jar",
  join(ROOT, "node_modules/@postar/apktool-node/lib/apksigner.jar"),
].find(existsSync);

if (process.env.SKIP_SIGN === "1" || !javaBin || !apksignerJar) {
  writeFileSync(OUT_UNSIGNED, unsigned);
  ok(`unsigned APK written: ${OUT_UNSIGNED} (${(unsigned.length / 1024).toFixed(1)} KB)`);
  if (process.env.SKIP_SIGN !== "1") {
    console.error("! SKIPPED SIGNING — set JAVA_BIN and APKSIGNER_JAR to sign (see docs/DZ-APK.md)");
    process.exit(2);
  }
  process.exit(0);
}

if (!existsSync(KEYSTORE)) fail(`signing keystore missing: ${KEYSTORE} — restore it from your backup (it is kept out of git on purpose)`);
const tmp = mkdtempSync(join(tmpdir(), "dzapk-"));
const inFile = join(tmp, "in.apk");
writeFileSync(inFile, unsigned);
try {
  execFileSync(javaBin, [
    "-jar", apksignerJar, "sign",
    "--ks", KEYSTORE, "--ks-pass", "pass:" + KS_PASS, "--ks-key-alias", "dzworld",
    "--min-sdk-version", "23",
    "--v1-signing-enabled", "true", "--v2-signing-enabled", "true", "--v3-signing-enabled", "true",
    "--v4-signing-enabled", "false",
    "--out", OUT_SIGNED, inFile,
  ], { stdio: ["ignore", "pipe", "pipe"] });
  ok("apksigner: signed (v1 JAR + v2 + v3)");
  const verify = execFileSync(javaBin, ["-jar", apksignerJar, "verify", "--verbose", "--print-certs", OUT_SIGNED], { encoding: "utf8", stdio: ["ignore", "pipe", "pipe"] });
  const lines = verify.split("\n").filter((l) => /Verifies|Verified using|Signer #1 certificate (DN|SHA-256)/.test(l));
  for (const l of lines) console.log("   " + l.trim());
  if (!/Verified using v1 scheme \(JAR signing\): true/.test(verify) || !/Verified using v2 scheme \(APK Signature Scheme v2\): true/.test(verify)) {
    fail("apksigner verification did not report v1+v2 OK");
  }
  const buf = readFileSync(OUT_SIGNED);
  console.log(`\nAPK ready → ${OUT_SIGNED}`);
  console.log(`size ${(buf.length / 1024).toFixed(1)} KB · sha256 ${crypto.createHash("sha256").update(buf).digest("hex")}`);
} catch (err) {
  console.error(String(err.stderr || err.message).slice(0, 1500));
  fail("apksigner failed");
} finally {
  rmSync(tmp, { recursive: true, force: true });
}
