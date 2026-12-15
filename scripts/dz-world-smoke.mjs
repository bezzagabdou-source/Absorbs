// npm run smoke:world — static verification of the offline DZ World 3D bundle (public/dz-world)
// 1) every file the entry imports exists and the import-map targets resolve
// 2) every module passes a JS syntax check (ES module)
// 3) no external http(s) URLs are required (the world runs fully offline)
import { readFileSync, existsSync, readdirSync, statSync } from "node:fs";
import { join, dirname, resolve } from "node:path";
import { execFileSync } from "node:child_process";

const ROOT = resolve("public/dz-world");
const problems = [], notes = [];
const ok = (m) => notes.push("OK   " + m);
const bad = (m) => problems.push("FAIL " + m);

for (const f of ["index.html", "style.css", "src/main.js", "vendor/three/three.module.js", "vendor/three/three.core.js", "fonts/plex-arabic-700.woff2"]) {
  (existsSync(join(ROOT, f)) ? ok : bad)(`exists: ${f}`);
}

// import map targets
const html = readFileSync(join(ROOT, "index.html"), "utf8");
const mapMatch = html.match(/"three"\s*:\s*"([^"]+)"[\s\S]*?"three\/addons\/"\s*:\s*"([^"]+)"/);
if (!mapMatch) bad("import map (three + three/addons/) not found in index.html");
else {
  ok(`import map → ${mapMatch[1]} , ${mapMatch[2]}`);
  if (!existsSync(resolve(ROOT, mapMatch[1]))) bad(`import map target missing: ${mapMatch[1]}`);
  if (!existsSync(resolve(ROOT, mapMatch[2]))) bad(`import map target missing: ${mapMatch[2]}`);
}

// walk src/*.js: imports resolve, syntax ok, no remote URLs in code
const files = readdirSync(join(ROOT, "src")).filter((f) => f.endsWith(".js"));
let totalLines = 0;
for (const f of files) {
  const full = join(ROOT, "src", f);
  const code = readFileSync(full, "utf8");
  totalLines += code.split("\n").length;
  for (const m of code.matchAll(/^\s*import\b[^;\n]*?["']([^"']+)["']/gm)) {
    const spec = m[1];
    if (spec === "three" || spec.startsWith("three/addons/")) continue;
    if (spec.startsWith(".")) {
      const target = resolve(dirname(full), spec);
      if (!existsSync(target)) bad(`${f}: broken import ${spec}`);
    } else bad(`${f}: unexpected bare import ${spec}`);
  }
  // fetch() / remote asset usage would break offline
  if (/\bfetch\s*\(/.test(code)) bad(`${f}: uses fetch() — must stay offline`);
  if (/https?:\/\/(?!127\.0\.0\.1|localhost)/.test(code.replace(/\/\/[^\n]*/g, "").replace(/\/\*[\s\S]*?\*\//g, ""))) bad(`${f}: contains a remote URL`);
}
ok(`${files.length} modules checked, ${totalLines} lines`);

// syntax check via node
for (const f of [...files.map((x) => join(ROOT, "src", x)), join(ROOT, "vendor/three/BufferGeometryUtils.js")]) {
  try {
    execFileSync(process.execPath, ["--input-type=module", "--check"], { input: readFileSync(f), stdio: ["pipe", "pipe", "pipe"] });
  } catch (e) {
    bad(`${f}: syntax error — ${String(e.stderr || e.message).split("\n")[0]}`);
  }
}
ok("ES module syntax check passed");

// vendor sanity
const three = readFileSync(join(ROOT, "vendor/three/three.module.js"), "utf8");
if (!/from '\.\/three\.core\.js'/.test(three)) bad("three.module.js does not import ./three.core.js (incomplete vendor copy)");
const bgu = readFileSync(join(ROOT, "vendor/three/BufferGeometryUtils.js"), "utf8");
if (!/from 'three'/.test(bgu)) bad("BufferGeometryUtils.js does not import bare 'three'");
ok(`three.js vendored (${Math.round((statSync(join(ROOT, "vendor/three/three.module.js")).size + statSync(join(ROOT, "vendor/three/three.core.js")).size) / 1024)} KB)`);

for (const n of notes) console.log(n);
if (problems.length) { for (const p of problems) console.error(p); process.exit(1); }
console.log("\nDZ World bundle is self-contained and offline-ready.");
