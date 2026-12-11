#!/usr/bin/env node
/**
 * ATELIER smoke test — يشتغل بلا شبكة وبلا مفاتيح.
 *
 *   npm run smoke:atelier
 *
 * يفحص: المهارات (114)، الأدوات (28)، البريف، الأرشيف الحقيقي لكل صيغة،
 * الفحص الأمني، مصنع الألعاب، مصنع المواقع، ومسار الوكيل الحتمي كاملًا.
 */

import { readFileSync, writeFileSync, mkdirSync } from "node:fs";
import { execSync } from "node:child_process";
import { join } from "node:path";

const results = [];
const ok = (name, detail = "") => results.push({ ok: true, name, detail });
const bad = (name, detail = "") => results.push({ ok: false, name, detail });

function expect(cond, name, detail) {
  if (cond) ok(name, detail);
  else bad(name, detail);
}

const S = await import("../src/lib/atelier/skills-data.ts");
const B = await import("../src/lib/atelier/blueprint.ts");
const A = await import("../src/lib/atelier/archive.ts");
const T = await import("../src/lib/atelier/tools.ts");
const E = await import("../src/lib/atelier/ecosystem.ts");
const G = await import("../src/lib/atelier/agent.ts");
const GF = await import("../src/lib/atelier/templates/games.ts");
const TOOLS = await import("../src/lib/atelier/tools.ts");
const SF = await import("../src/lib/atelier/templates/sites.ts");

/* ─────────── 1 · المهارات ─────────── */
try {
  expect(S.SKILLS.length >= 108, `المهارات: ${S.SKILLS.length}`, S.SKILLS.length < 108 ? "أقل من 108" : "≥108");
  const ids = new Set(S.SKILLS.map((s) => s.id));
  expect(ids.size === S.SKILLS.length, "معرّفات المهارات فريدة", `${ids.size}/${S.SKILLS.length}`);
  const badGate = S.SKILLS.filter((s) => !s.gate || s.gate.length < 8);
  expect(badGate.length === 0, "كل مهارة لها بوابة جودة", badGate.map((s) => s.id).join(",") || "OK");
  const suggested = S.suggestSkills("game", "اصنع لعبة fps ثلاثية الأبعاد", 12);
  expect(suggested.length >= 6 && suggested.some((id) => id.startsWith("game") || id === "game-loop" || id === "physics-tune"), "اقتراح مهارات للعبة", suggested.join(","));
  const block = S.skillsPromptBlock(suggested);
  expect(block.includes("GATE") && block.includes("SKILL PLAYBOOK"), "كتلة برومبت المهارات", `${block.length} حرفًا`);
} catch (e) {
  bad("قسم المهارات", e.message);
}

/* ─────────── 2 · الأدوات ─────────── */
try {
  expect(T.ATELIER_TOOLS.length >= 26, `الأدوات: ${T.ATELIER_TOOLS.length}`);
  const schemas = T.toolSchemas();
  expect(schemas.length === T.ATELIER_TOOLS.length, "مخططات function-calling", `${schemas.length}`);
  const broken = schemas.filter((s) => !s.name || !s.description || s.parameters.type !== "object");
  expect(broken.length === 0, "مخططات صالحة", broken.map((b) => b.name).join(",") || "OK");
  const stats = T.toolStats();
  expect(stats.tools === T.ATELIER_TOOLS.length && stats.write >= 5, "إحصاء الأدوات", JSON.stringify(stats));
  const ids = new Set(T.ATELIER_TOOLS.map((t) => t.id));
  expect(ids.size === T.ATELIER_TOOLS.length, "معرّفات الأدوات فريدة");
} catch (e) {
  bad("قسم الأدوات", e.message);
}

/* ─────────── 3 · البريف ─────────── */
try {
  const bp = B.buildBlueprint("اصنع لعبة سباق سيارات بثلاثة مسارات ونظام صدارة");
  expect(bp.kind === "game-racing", "كشف نوع البريف (سباق)", bp.kind);
  expect(bp.sections.length >= 8, "أقسام البريف", `${bp.sections.length}`);
  const md = B.blueprintMarkdown(bp);
  expect(md.includes("معايير القبول") && md.includes("المخاطر") && md.includes("P50"), "Markdown البريف", `${md.length} حرفًا`);
  const kinds = ["ecommerce", "dashboard", "api", "rag-chat", "mobile", "portfolio", "landing", "tool", "social", "education", "crud", "generic"];
  const allGood = kinds.every((k) => {
    const b = B.buildBlueprint("مشروع " + k, k);
    return b.sections.length > 5 && b.acceptance.length > 0;
  });
  expect(allGood, "كل أنواع البريف تعمل", `${kinds.length} نوعًا`);
} catch (e) {
  bad("قسم البريف", e.message);
}

/* ─────────── 4 · الأرشيف الحقيقي ─────────── */
const dir = "/tmp/atelier-smoke";
try {
  mkdirSync(dir, { recursive: true });
  const mk = (name, content) => {
    writeFileSync(join(dir, name), content);
    return join(dir, name);
  };
  mk("readme.txt", "مرحبًا من ATELIER smoke\nsecond line");
  mk("app.js", "console.log('hi');\nfunction ok() { return 42; }");
  execSync(`cd ${dir} && rm -f *.zip *.tar* *.gz *.xz *.bz2 *.zst *.7z *.rar 2>/dev/null || true`, { shell: "/bin/bash" });
  execSync(`cd ${dir} && zip -q test.zip readme.txt app.js`, { shell: "/bin/bash" });
  execSync(`cd ${dir} && tar -cf test.tar readme.txt app.js`, { shell: "/bin/bash" });
  execSync(`cd ${dir} && gzip -kf readme.txt`, { shell: "/bin/bash" });
  execSync(`cd ${dir} && xz -kf app.js`, { shell: "/bin/bash" });
  execSync(`cd ${dir} && bzip2 -kf readme.txt`, { shell: "/bin/bash" });

  const cases = [
    ["test.zip", "zip"],
    ["test.tar", "tar"],
    ["readme.txt.gz", "gz"],
    ["app.js.xz", "xz"],
    ["readme.txt.bz2", "bz2"],
  ];
  for (const [file, fmt] of cases) {
    const buf = readFileSync(join(dir, file));
    const r = await A.readArchive(new Uint8Array(buf), file);
    expect(r.ok && r.format === fmt && (r.corpus.length > 5 || r.format === "gz"), `فك ${fmt}`, `ok=${r.ok} fmt=${r.format} entries=${r.entriesCount} corpus=${r.corpusBytes} via=${r.via}`);
  }

  // gz للملف النصي
  const gz = await A.readArchive(new Uint8Array(readFileSync(join(dir, "readme.txt.gz"))), "readme.txt.gz");
  expect(gz.corpus.includes("مرحبًا"), "gz يعيد النص", gz.corpus.slice(0, 40));

  // 7z
  const sz = await A.readArchive(new Uint8Array(readFileSync(join(dir, "test.zip"))), "test.zip");
  expect(sz.ok && sz.entriesCount === 2, "zip مدخلان", `${sz.entriesCount}`);

  // كشف البصمة بامتداد خاطئ
  const misnamed = await A.readArchive(new Uint8Array(readFileSync(join(dir, "test.zip"))), "photo.jpg");
  expect(misnamed.ok && misnamed.format === "zip", "كشف البصمة رغم الامتداد الخاطئ", misnamed.format);

  // ملف ثنائي عادي
  const bin = new Uint8Array([0, 1, 2, 3, 250, 251, 252, 0, 0, 9]);
  const br = await A.readArchive(bin, "data.bin");
  expect(br.ok && br.format === "plain", "ملف ثنائي عادي", br.via);

  // فحص مشروع
  const scan = A.scanProject(["package.json", "next.config.ts", "app/page.tsx", "src/lib/x.ts", "tests/a.test.ts", ".env"]);
  expect(scan.stack.includes("Node.js") && scan.stack.includes("Next.js") && scan.risky.length === 1, "فحص مشروع", scan.summary);
} catch (e) {
  bad("قسم الأرشيف", e.message);
}

/* ─────────── 5 · تحليل الكود ─────────── */
try {
  const f = T.analyzeCode("const x = eval('1+1');\nfetch('http://x.y');\ntry { a() } catch (e) {}\n", "js");
  expect(f.some((x) => x.rule === "no-eval"), "كشف eval", f.map((x) => x.rule).join(","));
  const sqli = T.analyzeCode("DELETE FROM users;", "sql");
  expect(sqli.some((x) => x.rule === "sql/destructive"), "كشف حذف بلا WHERE");
  const good = T.analyzeCode("export const add = (a: number, b: number) => a + b;\n", "ts");
  expect(good.length === 0, "كود نظيف بلا ملاحظات", JSON.stringify(good));
} catch (e) {
  bad("تحليل الكود", e.message);
}

/* ─────────── 6 · مصانع الملفات ─────────── */
try {
  const g1 = GF.gameTemplateById("neon-runner");
  const html = g1.build("TEST", "#d97757");
  expect(html.includes("<canvas") && html.includes("localStorage") && html.includes("pointerdown"), "قالب لعبة يعمل", `${html.length} حرفًا`);
  const all = GF.GAME_TEMPLATES.map((t) => t.build("X", "#22d3ee"));
  expect(all.every((h) => h.includes("</html>") && h.length > 3000), "3 قوالب ألعاب مكتملة", all.map((h) => h.length).join(","));
  const idx = GF.arcadeIndex("Arcade", [{ name: "a", file: "a.html", desc: "d" }]);
  expect(idx.includes("a.html"), "فهرس الأركيد");

  const site = SF.landingSite({ title: "Demo", tagline: "أفضل تجربة", accent: "#d97757", lang: "ar" });
  expect(site.length === 4 && site[0].path === "site/index.html" && site[0].content.includes("dir=\"rtl\""), "موقع هبوط RTL", `${site.length} ملفات`);
  const dash = SF.dashboardSite({ title: "Demo", tagline: "T", accent: "#22d3ee", lang: "ar" });
  expect(dash[0].content.includes("<canvas") && dash[0].content.includes("roundRect"), "لوحة تحكم برسوم");
  const api = SF.apiScaffold({ title: "Demo", tagline: "t", accent: "#fff", lang: "ar" });
  expect(api.some((f) => f.path === "api/server.ts") && api.some((f) => f.path === "api/openapi.yaml"), "API scaffold");
} catch (e) {
  bad("مصانع الملفات", e.message);
}

/* ─────────── 7 · النظام البيئي ─────────── */
try {
  const stats = E.ecoStats();
  expect(stats.repos >= 60 && stats.stars > 2_000_000, "خريطة المستودعات", `${stats.repos} مستودعًا · ${(stats.stars / 1e6).toFixed(1)}M نجمة`);
  const layers = E.launchReady("game");
  expect(layers.length >= 3 && layers.every((l) => l.pick.length > 0), "جهاز إقلاع ألعاب", layers.map((l) => l.layer).join(","));
  const prompt = E.bootstrapPrompt("web");
  expect(prompt.includes("Next.js") || prompt.includes("Vite"), "برومبت مكدس الويب");
  const top = E.topRepos("ai", 5);
  expect(top.length === 5 && top[0].stars > 10000, "أفضل مستودعات AI", top.map((t) => t.id).join(","));
} catch (e) {
  bad("النظام البيئي", e.message);
}

/* ─────────── 8 · الوكيل الحتمي (بلا مفاتيح) ─────────── */
try {
  const events = [];
  const result = await G.runAtelier({
    goal: "اصنع لعبة منصات صغيرة واختبرها",
    mode: "game",
    userId: "",
    emit: (e) => events.push(e),
    maxSteps: 4,
  });
  expect(result.answer.length > 200, "إجابة حتمية غير فارغة", `${result.answer.length} حرفًا`);
  expect(result.degraded === true || result.model.includes("/"), "وضع/نموذج محدد", result.model);
  expect(result.artifacts.length >= 2, "ملفات مولّدة", result.artifacts.map((a) => a.path).join(","));
  expect(result.artifacts.some((a) => a.kind === "zip" || /games\/.*\.html$/.test(a.path)), "لعبة + حزمة", result.artifacts.map((a) => a.path).join(","));
  expect(events.some((e) => e.type === "plan"), "أحداث الخطة تُبثّ", `${events.length} حدث`);
  expect(events.some((e) => e.type === "tool_end" && e.ok), "أدوات نُفّذت بنجاح");
} catch (e) {
  bad("تشغيل الوكيل", e.message);
}

/* ─────────── 9 · استخراج ملفات النموذج ─────────── */
try {
  const ans = "هذه الخطة:\n```index.html\n<html><body>hi</body></html>\n```\nو```src/app.ts\nexport const a = 1;\n```";
  const files = G.extractCodeFiles(ans);
  expect(files.length === 2 && files[0].path === "generated/index.html" && files[1].kind === "txt", "استخراج ملفات من النموذج", files.map((f) => f.path).join(","));
} catch (e) {
  bad("استخراج الملفات", e.message);
}

/* ─────────── 10 · المختبر العام (صفحة + API آمن) ─────────── */
try {
  const fs2 = await import("node:fs/promises");
  const page = await fs2.readFile("src/app/atelier/page.tsx", "utf8").catch(() => "");
  expect(page.length > 3000, "صفحة /atelier العامة موجودة", `${Math.round(page.length / 1024)}KB`);
  expect(/CURATED/.test(page) && /api\/atelier\/public/.test(page), "الصفحة تتصل بالمختبر العام");

  const route = await fs2.readFile("src/app/api/atelier/public/route.ts", "utf8").catch(() => "");
  expect(route.length > 1000, "مسار /api/atelier/public موجود");
  expect(/PUBLIC_TOOLS/.test(route) && /rateLimit\(/.test(route), "قائمة أدوات آمنة + حد معدّل");
  expect(/LOGIN_REQUIRED/.test(route), "منع الأدوات الخطرة في الوضع العام");

  // كل أداة معلنة للعامة يجب أن تكون موجودة فعلًا في السجل
  const ids = [...route.matchAll(/^\s{2}"([a-z_]+)",$/gm)].map((m) => m[1]);
  const missing = ids.filter((id) => !TOOLS.ATELIER_TOOLS.some((t) => t.id === id));
  expect(ids.length >= 12 && missing.length === 0, "أدوات المختبر العام كلها حقيقية", `${ids.length} أداة${missing.length ? ` · مفقود: ${missing.join(",")}` : ""}`);

  // الأدوات الخطرة يجب ألا تكون مكشوفة
  const dangerous = ["run_code", "shell", "github_push", "deploy_bundle"];
  const leaked = dangerous.filter((d) => ids.includes(d));
  expect(leaked.length === 0, "لا تسريب لأدوات التنفيذ للعامة", leaked.join(",") || "لا شيء");
} catch (e) {
  bad("المختبر العام", e.message);
}

/* ─────────── 11 · APInex داخل عقل المحادثة (لا الستوديو فقط) ─────────── */
try {
  const fs3 = await import("node:fs/promises");
  const gem = await fs3.readFile("src/lib/gemini.ts", "utf8");
  expect(
    /const apxKey = clean\(env\.APINEX_API_KEY\)/.test(gem) && /name: "apinex"/.test(gem),
    "APInex ينضم لفريق المحادثة تلقائيًا",
  );
  expect(
    /function fallbackProviders|\(\): Compat\[\]/.test(fs3 ? gem : "") && gem.indexOf('name: "apinex"') > gem.indexOf("function fallbackProviders"),
    "APInex داخل fallbackProviders (المستخدم في streamGemini)",
  );

  const tr = await fs3.readFile("src/lib/task-router.ts", "utf8");
  expect(/\| "apinex"/.test(tr), "EngineName يشمل apinex");
  expect(/apinex: "بوابة واحدة/.test(tr) && /apinex:\n/.test(tr), "apinex له تخصص ودور");
  const orders = [...tr.matchAll(/^\s+(code|reasoning|creative|vision|writing|quick|general): \[([^\]]+)\]/gm)];
  expect(orders.length === 7 && orders.every((m) => m[2].includes('"apinex"')), "apinex في كل مسارات المهام السبعة", `${orders.length}/7`);

  const hlt = await fs3.readFile("src/app/api/health/route.ts", "utf8");
  expect(/apinex: has\("APINEX_API_KEY"/.test(hlt), "الصحة تُبلّغ عن APInex");
} catch (e) {
  bad("APInex في العقل", e.message);
}

/* ─────────── النتائج ─────────── */
const pass = results.filter((r) => r.ok).length;
const fail = results.length - pass;
console.log("\n══════════ ATELIER SMOKE ══════════");
for (const r of results) {
  console.log(`${r.ok ? "✅" : "❌"} ${r.name}${r.detail ? ` — ${r.detail}` : ""}`);
}
console.log(`\n${pass}/${results.length} نجحت${fail ? ` · ${fail} فشلت` : ""}`);
process.exit(fail ? 1 : 0);
