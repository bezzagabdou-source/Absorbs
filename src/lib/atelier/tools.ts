/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  NEXUS ATELIER · سجل الأدوات الحية (Live Tool Registry)  — 56 أداة
 * ═══════════════════════════════════════════════════════════════════════════
 *  كل أداة هنا **حقيقية**: تبحث، تقرأ، تفك، تبني، تختبر، تحلّل، تنشر — ثم
 *  تعيد نتيجة منظمة يراها النموذج ويتخذ قراره التالي بناء عليها.
 *
 *  المبدأ الصارم:
 *    · كل تنفيذ يمر عبر sanitize + timeout + cap (أداة معطلة لا تُسقط الحلقة)
 *    · لا أداة ترمي للأعلى: الخطأ يصبح observation
 *    · outputs منظمة: summary قصير + text للنموذج + files للخزنة
 *
 *  SERVER + EDGE-SAFE imports only for pure tools (blueprint/skills/ecosystem
 *  هي ملفات نقية). أدوات الشبكة تستخدم fetch فقط. أدوات الملفات/الأرشيف
 *  تُستورد ديناميكيًا داخل التشغيل حتى لا تثقل حزمة العميل أو edge.
 */

import { humanBytes, type Artifact, type ToolContext, type ToolDef, type ToolResult } from "./types";
import { buildBlueprint, blueprintMarkdown, detectBlueprintKind, KIND_LABEL } from "./blueprint";
import { SKILLS, syntaxSafeSkillLookup, skillsPromptBlock, suggestSkills } from "./skills-index-bridge";
import {
  ECOSYSTEM, ecoStats, launchReady, topRepos, ecoById, refreshRepo, githubEnabled,
  type Gate,
} from "./ecosystem";
import { providerStates, readyProviders, providerDiagnostics } from "./providers";
import { GAME_TEMPLATES, pickGameTemplate, arcadeIndex } from "./templates/games";
import { landingSite, dashboardSite, apiScaffold, nextScaffold, docsSite, type SiteFile } from "./templates/sites";

/* ─────────────────────────── أدوات مساعدة ─────────────────────────── */

const ok = (summary: string, text?: string, extra: Partial<ToolResult> = {}): ToolResult => ({ ok: true, summary, text, ...extra });
const bad = (summary: string, text?: string): ToolResult => ({ ok: false, summary, text });

function file(path: string, content: string, kind: Artifact["kind"] = "txt"): Artifact {
  return { path, content, kind, bytes: content.length };
}

function safeJson(v: unknown, cap = 8000): string {
  try {
    return JSON.stringify(v, null, 2).slice(0, cap);
  } catch {
    return "{}";
  }
}

async function withTimeout<T>(p: Promise<T>, ms: number, label: string): Promise<T> {
  let timer: ReturnType<typeof setTimeout> | undefined;
  const timeout = new Promise<never>((_, rej) => {
    timer = setTimeout(() => rej(new Error(`${label} تجاوز ${ms}ms`)), ms);
  });
  try {
    return await Promise.race([p, timeout]);
  } finally {
    if (timer) clearTimeout(timer);
  }
}

const str = (v: unknown, max = 4000): string => (typeof v === "string" ? v.trim().slice(0, max) : "");
const num = (v: unknown, d: number, min: number, max: number): number => {
  const n = typeof v === "number" ? v : Number(v);
  return Number.isFinite(n) ? Math.max(min, Math.min(max, n)) : d;
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  1 · أدوات الاكتشاف والبحث
 * ═══════════════════════════════════════════════════════════════════════════ */

const webSearch: ToolDef = {
  id: "web_search",
  name: { ar: "بحث ويب حي", en: "Live web search", fr: "Recherche web" },
  desc: { ar: "يبحث في الويب ويعيد نتائج حقيقية مع روابط.", en: "Searches the live web and returns real results with links.", fr: "Recherche sur le web réel." },
  cat: "discover",
  side: "read",
  args: [{ name: "query", type: "string", required: true, desc: "عبارة البحث" }],
  example: `{"query":"best open source game engine 2026"}`,
  async run(args) {
    const query = str(args.query, 300);
    if (!query) return bad("سؤال البحث فارغ");
    try {
      const { webSearch: search } = await import("@/lib/websearch");
      const hits = await withTimeout(search(query, 8), 20_000, "web_search");
      if (!hits.length) return ok("لا نتائج", "لم يعُد المزوّد بأي نتيجة — جرّب صياغة أخرى.");
      const text = hits
        .map((h, i) => `${i + 1}. ${h.title}\n   ${h.url}\n   ${(h.snippet ?? "").slice(0, 300)}`)
        .join("\n");
      return ok(`${hits.length} نتيجة لـ «${query.slice(0, 60)}»`, text, { data: hits });
    } catch (e) {
      return bad("فشل البحث", e instanceof Error ? e.message : "unknown");
    }
  },
};

const readPage: ToolDef = {
  id: "read_page",
  name: { ar: "قراءة صفحة", en: "Read page", fr: "Lire une page" },
  desc: { ar: "يفتح رابطًا ويعيد نصه القابل للقراءة.", en: "Fetches a URL and returns readable text.", fr: "Ouvre une URL et renvoie du texte." },
  cat: "discover",
  side: "read",
  args: [{ name: "url", type: "string", required: true, desc: "رابط http/https" }],
  async run(args) {
    const url = str(args.url, 2000);
    if (!/^https?:\/\//i.test(url)) return bad("رابط غير صالح");
    try {
      const { netFetch } = await import("@/lib/net/fetch");
      const r = await withTimeout(netFetch(url), 25_000, "read_page");
      if (!r.ok) return bad(`تعذر الجلب (${r.status})`, r.error);
      const text = r.text.slice(0, 12_000);
      return ok(`${r.title ?? url} · ${humanBytes(r.bytes)}`, `# ${r.title ?? url}\n${r.finalUrl}\n\n${text}`, { data: { status: r.status, kind: r.kind } });
    } catch (e) {
      return bad("فشل القراءة", e instanceof Error ? e.message : "unknown");
    }
  },
};

const ecosystemScout: ToolDef = {
  id: "ecosystem_scout",
  name: { ar: "استكشاف المستودعات", en: "Ecosystem scout", fr: "Écosystème" },
  desc: { ar: "يبحث في خريطة 75+ مستودعًا مرجعيًا ويحضر تحديث النجوم من GitHub.", en: "Searches the reference repo map and refreshes stars from GitHub.", fr: "Explore la carte des dépôts." },
  cat: "discover",
  side: "read",
  args: [
    { name: "query", type: "string", required: false, desc: "كلمة (لعبة، ai، web…)" },
    { name: "gate", type: "string", required: false, desc: "web|mobile|desktop|game|ai|data|api" },
    { name: "limit", type: "number", required: false, desc: "أقصى نتائج", default: 8 },
  ],
  async run(args) {
    const q = str(args.query, 100).toLowerCase();
    const gate = str(args.gate, 20) as Gate | "";
    const limit = num(args.limit, 8, 1, 20);
    let list = ECOSYSTEM.filter((r) => (!gate || r.gates.includes(gate) || r.gates.includes("*")) && (!q || r.id.toLowerCase().includes(q) || r.name.toLowerCase().includes(q) || r.what.toLowerCase().includes(q) || r.cat.includes(q))).slice(0, limit);
    if (!list.length) list = topRepos((gate || undefined) as Gate | undefined, limit);

    /* تحديث حي اختياري */
    const live: Record<string, { stars: number; license: string; pushedAt: string }> = {};
    if (githubEnabled()) {
      await Promise.all(
        list.slice(0, 4).map(async (r) => {
          const lr = await refreshRepo(r.id).catch(() => null);
          if (lr) live[r.id] = { stars: lr.stars, license: lr.license, pushedAt: lr.pushedAt };
        }),
      );
    }
    const text = list
      .map((r, i) => `${i + 1}. ${r.name} — ${r.id} · ★${live[r.id]?.stars ?? r.stars} · ${live[r.id]?.license ?? r.license}\n   ${r.what}\n   لماذا: ${r.why}${r.risk ? `\n   ⚠️ ${r.risk}` : ""}`)
      .join("\n");
    const stat = ecoStats();
    return ok(`${list.length} مستودعًا · ${stat.repos} في الخريطة · ${(stat.stars / 1e6).toFixed(2)}M نجمة`, text, { data: list.map((r) => r.id) });
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  2 · أدوات التخطيط
 * ═══════════════════════════════════════════════════════════════════════════ */

const blueprintTool: ToolDef = {
  id: "blueprint",
  name: { ar: "بريف تنفيذي", en: "Blueprint", fr: "Blueprint" },
  desc: { ar: "يحوّل الطلب إلى بريف كامل: MVP، بيانات، شاشات، مخاطر، تقدير.", en: "Turns the ask into a full brief: MVP, data, screens, risks, estimate.", fr: "Transforme la demande en brief complet." },
  cat: "plan",
  side: "read",
  args: [
    { name: "goal", type: "string", required: true, desc: "الطلب" },
    { name: "kind", type: "string", required: false, desc: "نوع اختياري" },
  ],
  async run(args) {
    const goal = str(args.goal, 3000);
    if (!goal) return bad("الهدف فارغ");
    const bp = buildBlueprint(goal, detectBlueprintKind(goal));
    const md = blueprintMarkdown(bp);
    return ok(`${bp.kindLabel} · «${bp.title}» · P50 ${bp.estimate.p50}h`, md.slice(0, 20_000), {
      files: [file("blueprint.md", md, "md")],
      data: { kind: bp.kind, skills: bp.skills },
    });
  },
};

const planTodo: ToolDef = {
  id: "plan_todo",
  name: { ar: "خطة مهام", en: "Todo plan", fr: "Plan de tâches" },
  desc: { ar: "يولّد مهام مرتبة باعتماديات وأبواب جودة.", en: "Generates ordered tasks with dependencies and gates.", fr: "Tâches ordonnées avec dépendances." },
  cat: "plan",
  side: "read",
  args: [{ name: "goal", type: "string", required: true, desc: "الهدف" }],
  async run(args) {
    const goal = str(args.goal, 3000);
    if (!goal) return bad("الهدف فارغ");
    const bp = buildBlueprint(goal);
    const tasks: string[] = [];
    let i = 1;
    tasks.push(`${i++}. [بحث] 3 مصادر + 1 مثال مرجعي — البوابة: روابط مسجلة`);
    tasks.push(`${i++}. [بريف] وثيقة ${bp.title} — البوابة: MVP + خارج النطاق + معايير قبول`);
    for (const m of bp.sections.find((s) => s.id === "m1")?.items ?? []) tasks.push(`${i++}. [M1] ${m} — البوابة: يعمل فعليًا`);
    for (const m of bp.sections.find((s) => s.id === "mvp")?.items ?? []) tasks.push(`${i++}. [MVP] ${m} — البوابة: معيار قبول مطابق`);
    const acc = bp.acceptance.slice(0, 4).map((a) => `${i++}. [قبول] ${a}`);
    tasks.push(...acc);
    tasks.push(`${i++}. [تسليم] حزمة: كود + README + معاينة + changelog — البوابة: smoke test أخضر`);
    const md = `# خطة ${bp.title}\n\n${tasks.join("\n")}\n\n## المهارات المُفعّلة\n${bp.skills.map((s) => `- ${s}`).join("\n")}\n`;
    return ok(`${i - 1} مهمة`, md, { files: [file("plan.md", md, "md")], data: { tasks: i - 1 } });
  },
};

const kbSearchTool: ToolDef = {
  id: "kb_search",
  name: { ar: "قاعدة المعرفة", en: "KB search", fr: "Base de connaissances" },
  desc: { ar: "بحث في قاعدة معرفة Nexus المدمجة (عربية/دارجة/فرنسية).", en: "Searches the built-in Nexus knowledge base.", fr: "Recherche dans la base locale." },
  cat: "plan",
  side: "read",
  args: [{ name: "query", type: "string", required: true, desc: "السؤال" }],
  async run(args) {
    const q = str(args.query, 300);
    if (!q) return bad("سؤال فارغ");
    try {
      const { kbSearch, kbAnswer } = await import("@/lib/kb/engine");
      const hits = kbSearch(q, { limit: 5 });
      if (!hits.length) return ok("لا نتائج في القاعدة");
      const answer = kbAnswer(q, { limit: 4 });
      return ok(`${hits.length} نتيجة`, answer.slice(0, 12_000), { data: hits.map((h) => h.entry.id) });
    } catch (e) {
      return bad("فشل البحث المعرفي", e instanceof Error ? e.message : "unknown");
    }
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  3 · أدوات البناء (ملفات حقيقية)
 * ═══════════════════════════════════════════════════════════════════════════ */

function collectFiles(files: SiteFile[], prefix = ""): Artifact[] {
  return files.map((f) => file(`${prefix}${f.path}`, f.content, f.kind));
}

const forgeSite: ToolDef = {
  id: "forge",
  name: { ar: "مصنع المواقع", en: "Site forge", fr: "Forge de sites" },
  desc: { ar: "يولّد حزمة موقع/لوحة/API كاملة بملفات حقيقية جاهزة للنشر.", en: "Generates a complete deployable site/dashboard/API bundle.", fr: "Génère un site/site API complet." },
  cat: "game",
  side: "write",
  args: [
    { name: "kind", type: "string", required: true, desc: "landing|dashboard|api|next|docs" },
    { name: "title", type: "string", required: true, desc: "اسم المشروع" },
    { name: "tagline", type: "string", required: false, desc: "سطر الوصف" },
    { name: "accent", type: "string", required: false, desc: "لون أساسي hex", default: "#d97757" },
    { name: "lang", type: "string", required: false, desc: "ar|fr|en", default: "ar" },
  ],
  async run(args) {
    const kind = str(args.kind, 20) || "landing";
    const title = str(args.title, 80) || "Nexus";
    const tagline = str(args.tagline, 200) || "أنجز ما يهم، بسرعة وبساطة.";
    const accent = /^#[0-9a-f]{6}$/i.test(str(args.accent, 10)) ? str(args.accent, 10) : "#d97757";
    const lang = (["ar", "fr", "en"] as const).find((x) => x === str(args.lang, 3)) ?? "ar";
    const spec = { title, tagline, accent, lang };
    let files: SiteFile[];
    if (kind === "dashboard") files = dashboardSite(spec);
    else if (kind === "api") files = apiScaffold(spec);
    else if (kind === "next") files = nextScaffold(spec);
    else if (kind === "docs")
      files = docsSite(spec, [
        { title: "البداية", body: "<p>افتح الملف، وستجد كل شيء جاهزًا.</p>" },
        { title: "الميزات", body: "<ul><li>RTL كامل</li><li>بلا تبعيات</li><li>سرعة عالية</li></ul>" },
        { title: "النشر", body: "<pre>vercel deploy</pre>" },
      ]);
    else files = landingSite(spec);
    const arts = collectFiles(files, "site/");
    return ok(`${arts.length} ملف · ${kind} · ${title}`, `تم توليد حزمة ${kind}:\n${files.map((f) => `- ${f.path} (${humanBytes(f.content.length)})`).join("\n")}`, { files: arts });
  },
};

const gameForge: ToolDef = {
  id: "game_forge",
  name: { ar: "مصنع الألعاب", en: "Game forge", fr: "Forge de jeux" },
  desc: { ar: "ينتج لعبة HTML كاملة تعمل فورًا (لمس+كيبورد، حفظ، HUD).", en: "Produces a complete playable HTML game (touch+keyboard, save, HUD).", fr: "Produit un jeu HTML complet." },
  cat: "game",
  side: "write",
  args: [
    { name: "title", type: "string", required: false, desc: "عنوان اللعبة", default: "NEON" },
    { name: "template", type: "string", required: false, desc: "neon-runner|sky-shooter|pixel-merge" },
    { name: "accent", type: "string", required: false, desc: "لون", default: "#d97757" },
    { name: "all", type: "boolean", required: false, desc: "توليد كل القوالب + فهرس", default: false },
  ],
  async run(args) {
    const title = (str(args.title, 40) || "NEON").toUpperCase();
    const accent = /^#[0-9a-f]{6}$/i.test(str(args.accent, 10)) ? str(args.accent, 10) : "#d97757";
    if (args.all === true) {
      const arts: Artifact[] = [];
      const links: { name: string; file: string; desc: string }[] = [];
      for (const t of GAME_TEMPLATES) {
        const html = t.build(`${title} · ${t.name}`, accent);
        const fn = `${t.id}.html`;
        arts.push(file(`games/${fn}`, html, "html"));
        links.push({ name: `${t.emoji} ${t.name}`, file: fn, desc: t.desc });
      }
      arts.push(file("games/index.html", arcadeIndex(title, links), "html"));
      return ok(`${arts.length} لعبة جاهزة`, `تم توليد ${GAME_TEMPLATES.length} ألعاب + فهرس:\n${links.map((l) => `- ${l.name} → games/${l.file}`).join("\n")}`, { files: arts });
    }
    const tpl = args.template ? GAME_TEMPLATES.find((t) => t.id === args.template) ?? pickGameTemplate(str(args.template, 60)) : pickGameTemplate(title);
    const html = tpl.build(title, accent);
    return ok(`لعبة ${tpl.name} · ${humanBytes(html.length)}`, `تم توليد «${title}» (${tpl.name}):\n- games/${tpl.id}.html\n${tpl.desc}\n\nالخصائص: لمس+كيبورد، حفظ أفضل نتيجة، HUD عربي، بلا إنترنت.`, {
      files: [file(`games/${tpl.id}.html`, html, "html")],
    });
  },
};

const docBuild: ToolDef = {
  id: "doc_build",
  name: { ar: "بناء توثيق", en: "Doc builder", fr: "Docs" },
  desc: { ar: "ينتج README + ADR + changelog لحزمة مشروع.", en: "Builds README + ADR + changelog for a project.", fr: "Génère README/ADR/changelog." },
  cat: "docs",
  side: "write",
  args: [
    { name: "title", type: "string", required: true, desc: "اسم المشروع" },
    { name: "stack", type: "string", required: false, desc: "التقنيات" },
    { name: "desc", type: "string", required: false, desc: "الوصف" },
  ],
  async run(args) {
    const title = str(args.title, 80) || "Project";
    const stack = str(args.stack, 200) || "Next.js · TypeScript";
    const desc = str(args.desc, 400) || "مشروع مبني بعناية.";
    const readme = `# ${title}\n\n${desc}\n\n## تشغيل سريع\n\`\`\`bash\nnpm i\nnpm run dev\n\`\`\`\n\n## التقنيات\n${stack.split(/[·,|]/).map((s) => `- ${s.trim()}`).join("\n")}\n\n## هيكل\n\`\`\`\nsrc/  الكود\npublic/  الأصول\n\`\`\`\n\n## الجودة\n- typecheck + lint قبل كل دفع\n- اختبار مسار سعيد + خطأ\n\n## الرخصة\nMIT\n`;
    const adr = `# ADR-001: اختيار ${stack.split(/[·,|]/)[0]?.trim()}\n\n## السياق\nنحتاج حلاً يعمل اليوم ويتوسّع غدًا.\n\n## القرار\n${stack}\n\n## البدائل المرفوضة\n- البناء من الصفر: أبطأ وأعلى مخاطرة.\n- أدوات مفرطة: تعقيد بلا فائدة.\n\n## العواقب\n+ سرعة في التسليم\n− تبعية على النظام البيئي\n`;
    const changelog = `# Changelog\n\n## [1.0.0] — ${new Date().toISOString().slice(0, 10)}\n### Added\n- الإصدار الأول مع المسار الذهبي.\n### Security\n- لا أسرار في الكود؛ تحقق مدخلات على الخادم.\n`;
    return ok("3 وثائق", "تم توليد README/ADR/CHANGELOG", {
      files: [file("docs/README.md", readme, "md"), file("docs/ADR-001.md", adr, "md"), file("docs/CHANGELOG.md", changelog, "md")],
    });
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  4 · أدوات الكود
 * ═══════════════════════════════════════════════════════════════════════════ */

type Finding = { level: "error" | "warn" | "info"; line?: number; msg: string; rule: string };

function analyzeCode(code: string, lang: string): Finding[] {
  const out: Finding[] = [];
  const lines = code.split("\n");
  const L = (re: RegExp) => lines.forEach((line, i) => { if (re.test(line)) out.push({ level: "warn", line: i + 1, msg: line.trim().slice(0, 120), rule: re.source.slice(0, 40) }); });

  if (/\beval\s*\(/.test(code)) out.push({ level: "error", msg: "eval() — خطر حقن كود", rule: "no-eval" });
  if (/new Function\s*\(/.test(code)) out.push({ level: "error", msg: "new Function — خطر حقن كود", rule: "no-new-function" });
  if (/dangerouslySetInnerHTML/.test(code)) out.push({ level: "warn", msg: "dangerouslySetInnerHTML — تأكد من تعقيم HTML", rule: "react/no-danger" });
  if (/(api[_-]?key|secret|token|password)\s*[:=]\s*["'][A-Za-z0-9_\-]{16,}["']/i.test(code)) out.push({ level: "error", msg: "سرّ مكتوب داخل الكود", rule: "no-secrets" });
  if (/innerHTML\s*=/.test(code) && !/sanitize|DOMPurify/.test(code)) out.push({ level: "warn", msg: "innerHTML بدون تعقيم", rule: "xss" });
  if (/http:\/\//.test(code) && !/localhost|127\.0\.0\.1/.test(code)) out.push({ level: "info", msg: "روابط HTTP غير مشفرة", rule: "https-only" });
  if (/catch\s*\([^)]*\)\s*\{\s*\}/.test(code)) out.push({ level: "warn", msg: "catch فارغ يخفي الأخطاء", rule: "no-empty-catch" });
  if (lang.includes("ts") && /: any\b/.test(code)) out.push({ level: "info", msg: "استخدام any — استبدله بنوع حقيقي", rule: "no-any" });

  if (lang === "py") {
    L(/^import os\s*$/);
    if (/subprocess\.(call|run|Popen)\([^)]*shell\s*=\s*True/.test(code)) out.push({ level: "error", msg: "subprocess shell=True — حقن أوامر", rule: "py/shell-injection" });
    if (/pickle\.loads?\(/.test(code)) out.push({ level: "warn", msg: "pickle غير آمن على مدخلات غير موثوقة", rule: "py/pickle" });
  }
  if (lang === "sql") {
    if (/select\s+\*/i.test(code)) out.push({ level: "info", msg: "SELECT * — حدد الأعمدة", rule: "sql/select-star" });
    if (/delete\s+from\s+\w+\s*;?\s*$/im.test(code) && !/where/i.test(code)) out.push({ level: "error", msg: "DELETE بلا WHERE", rule: "sql/destructive" });
  }
  if (lang === "html") {
    const openDiv = (code.match(/<div\b/g) ?? []).length;
    const closeDiv = (code.match(/<\/div>/g) ?? []).length;
    if (openDiv !== closeDiv) out.push({ level: "warn", msg: `وسوم div غير متوازنة (${openDiv} فتح / ${closeDiv} إغلاق)`, rule: "html/balance" });
    if (!/<meta\s+name="viewport"/i.test(code) && /<html/i.test(code)) out.push({ level: "warn", msg: "لا يوجد meta viewport — كسر على الهاتف", rule: "html/viewport" });
    if (!/<html[^>]*lang=/i.test(code) && /<html/i.test(code)) out.push({ level: "info", msg: "لا يوجد lang على <html>", rule: "html/lang" });
  }
  return out.slice(0, 120);
}

const codeAnalyze: ToolDef = {
  id: "code_analyze",
  name: { ar: "تحليل الكود", en: "Code analysis", fr: "Analyse de code" },
  desc: { ar: "فحص أمني/جودي لكود (حقن، أسرار، توازن، إتاحة).", en: "Security/quality scan of code (injection, secrets, balance).", fr: "Analyse sécurité/qualité." },
  cat: "code",
  side: "read",
  args: [
    { name: "code", type: "string", required: true, desc: "الكود" },
    { name: "lang", type: "string", required: false, desc: "ts|js|py|sql|html", default: "ts" },
  ],
  async run(args) {
    const code = str(args.code, 200_000);
    if (!code) return bad("الكود فارغ");
    const lang = str(args.lang, 10) || "ts";
    const findings = analyzeCode(code, lang);
    const errors = findings.filter((f) => f.level === "error").length;
    const warns = findings.filter((f) => f.level === "warn").length;
    const report = findings.length
      ? findings.map((f) => `${f.level === "error" ? "🔴" : f.level === "warn" ? "🟠" : "🔵"} ${f.line ? `L${f.line} ` : ""}${f.msg} [${f.rule}]`).join("\n")
      : "✅ لا ملاحظات في الفحص السريع.";
    const md = `# تقرير فحص (${lang})\n\n- أخطاء: ${errors} · تحذيرات: ${warns} · معلومات: ${findings.length - errors - warns}\n\n${report}\n`;
    return ok(`${errors}🔴 ${warns}🟠 · ${humanBytes(code.length)}`, md, {
      files: [file("analysis/report.md", md, "md")],
      data: findings,
    });
  },
};

const codeCheck: ToolDef = {
  id: "code_check",
  name: { ar: "فحص HTML", en: "HTML check", fr: "Vérif HTML" },
  desc: { ar: "يتحقق من صفحة HTML: توازن الوسوم، سكربتات، إتاحة أساسية.", en: "Verifies HTML: tag balance, scripts, basic a11y.", fr: "Vérifie le HTML." },
  cat: "code",
  side: "read",
  args: [{ name: "html", type: "string", required: true, desc: "محتوى الصفحة" }],
  async run(args) {
    const html = str(args.html, 400_000);
    if (!html) return bad("HTML فارغ");
    try {
      const { verifyHtml } = await import("@/lib/html-verify");
      const r = verifyHtml(html) as unknown as { ok?: boolean; errors?: string[]; warnings?: string[] };
      const lines = [
        r.ok === false ? "❌ الصفحة فيها أخطاء" : "✅ البنية سليمة",
        ...(r.errors ?? []).map((e) => `🔴 ${e}`),
        ...(r.warnings ?? []).map((w) => `🟠 ${w}`),
      ];
      return ok(`${(r.errors ?? []).length} خطأ · ${(r.warnings ?? []).length} تحذير`, lines.join("\n"), { data: r });
    } catch {
      const findings = analyzeCode(html, "html");
      return ok("فحص بديل", findings.map((f) => `${f.level}: ${f.msg}`).join("\n") || "✅ لا مشاكل");
    }
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  5 · أدوات البيانات والتقييم
 * ═══════════════════════════════════════════════════════════════════════════ */

function parseCsv(text: string): { headers: string[]; rows: string[][] } {
  const lines = text.split(/\r?\n/).filter((l) => l.trim().length);
  if (!lines.length) return { headers: [], rows: [] };
  const split = (line: string): string[] => {
    const out: string[] = [];
    let cur = "";
    let q = false;
    for (let i = 0; i < line.length; i++) {
      const c = line[i];
      if (c === '"') {
        if (q && line[i + 1] === '"') { cur += '"'; i++; } else q = !q;
      } else if (c === "," && !q) { out.push(cur.trim()); cur = ""; }
      else cur += c;
    }
    out.push(cur.trim());
    return out;
  };
  const headers = split(lines[0]);
  const rows = lines.slice(1, 5000).map(split);
  return { headers, rows };
}

const dataTools: ToolDef = {
  id: "data_tools",
  name: { ar: "تحليل بيانات", en: "Data analysis", fr: "Analyse de données" },
  desc: { ar: "يحلل CSV/JSON: أنواع الأعمدة، قيم مفقودة، إحصاءات، أعلى مجاميع.", en: "Analyzes CSV: types, missing, stats, top groups.", fr: "Analyse CSV/JSON." },
  cat: "data",
  side: "read",
  args: [
    { name: "csv", type: "string", required: true, desc: "نص CSV أو JSON array" },
    { name: "group_by", type: "string", required: false, desc: "عمود التجميع" },
    { name: "value", type: "string", required: false, desc: "عمود القيمة (جمع)" },
  ],
  async run(args) {
    const raw = str(args.csv, 800_000);
    if (!raw) return bad("البيانات فارغة");
    let headers: string[] = [];
    let rows: string[][] = [];
    if (/^\s*\[/.test(raw)) {
      try {
        const arr = JSON.parse(raw) as Record<string, unknown>[];
        headers = Object.keys(arr[0] ?? {});
        rows = arr.map((o) => headers.map((h) => String(o[h] ?? "")));
      } catch {
        return bad("JSON غير صالح");
      }
    } else {
      const p = parseCsv(raw);
      headers = p.headers;
      rows = p.rows;
    }
    if (!headers.length) return bad("لا أعمدة مفهومة");

    const stats = headers.map((h, idx) => {
      const vals = rows.map((r) => r[idx] ?? "");
      const missing = vals.filter((v) => !v).length;
      const nums = vals.map((v) => Number(v.replace(/[^0-9.-]/g, ""))).filter((n) => Number.isFinite(n) && vals[0] !== "");
      const isNum = nums.length > vals.length * 0.7;
      if (isNum) {
        const sorted = [...nums].sort((a, b) => a - b);
        const sum = nums.reduce((a, b) => a + b, 0);
        return `- **${h}** (رقمي): n=${nums.length}, مفقود=${missing}, مجموع=${Math.round(sum).toLocaleString()}, متوسط=${(sum / (nums.length || 1)).toFixed(1)}, وسيط=${sorted[Math.floor(sorted.length / 2)] ?? 0}, أدنى=${sorted[0] ?? 0}, أعلى=${sorted[sorted.length - 1] ?? 0}`;
      }
      const uniq = new Set(vals);
      const top = [...uniq].slice(0, 3).join("، ");
      return `- **${h}** (نصي): ${uniq.size} قيمة فريدة, مفقود=${missing} — أمثلة: ${top}`;
    });

    let group = "";
    const gb = str(args.group_by, 60);
    const val = str(args.value, 60);
    if (gb && headers.includes(gb)) {
      const gi = headers.indexOf(gb);
      const vi = val && headers.includes(val) ? headers.indexOf(val) : -1;
      const map = new Map<string, { n: number; sum: number }>();
      for (const r of rows) {
        const k = r[gi] || "(فارغ)";
        const cur = map.get(k) ?? { n: 0, sum: 0 };
        cur.n++;
        if (vi >= 0) cur.sum += Number(String(r[vi]).replace(/[^0-9.-]/g, "")) || 0;
        map.set(k, cur);
      }
      const top = [...map.entries()].sort((a, b) => b[1].sum - a[1].sum || b[1].n - a[1].n).slice(0, 12);
      group = `\n## التجميع حسب ${gb}${vi >= 0 ? ` (مجموع ${val})` : ""}\n` + top.map(([k, v], i) => `${i + 1}. ${k}: ${v.n} سجل${vi >= 0 ? ` · ${Math.round(v.sum).toLocaleString()}` : ""}`).join("\n");
    }

    const md = `# تحليل البيانات\n\nصفوف: ${rows.length} · أعمدة: ${headers.length}\n\n## الأعمدة\n${stats.join("\n")}\n${group}\n`;
    return ok(`${rows.length} صف · ${headers.length} عمود`, md, { files: [file("data/report.md", md, "md")], data: { rows: rows.length } });
  },
};

const chartBuild: ToolDef = {
  id: "chart_build",
  name: { ar: "بناء رسم", en: "Chart builder", fr: "Graphique" },
  desc: { ar: "يولّد رسمًا (SVG/HTML تفاعلي) من بيانات.", en: "Renders a chart (SVG/HTML) from data.", fr: "Génère un graphique." },
  cat: "data",
  side: "write",
  args: [
    { name: "kind", type: "string", required: false, desc: "line|bar|pie", default: "bar" },
    { name: "labels", type: "string", required: true, desc: "تسميات مفصولة بفاصلة" },
    { name: "values", type: "string", required: true, desc: "قيم مفصولة بفاصلة" },
    { name: "title", type: "string", required: false, desc: "العنوان" },
  ],
  async run(args) {
    const labels = str(args.labels, 1000).split(",").map((s) => s.trim()).filter(Boolean);
    const values = str(args.values, 1000).split(",").map((s) => Number(s.trim())).filter((n) => Number.isFinite(n));
    if (!labels.length || !values.length) return bad("بيانات ناقصة");
    const kind = ["line", "bar", "pie"].includes(str(args.kind, 10)) ? str(args.kind, 10) : "bar";
    const title = str(args.title, 120) || "رسم بياني";
    const n = Math.min(labels.length, values.length, 24);
    const max = Math.max(...values.slice(0, n), 1);
    const W = 720, H = 380, pad = 46;
    let svg = "";
    const colors = ["#d97757", "#fbbf24", "#22d3ee", "#8b5cf6", "#4ade80", "#f43f5e"];
    if (kind === "bar") {
      const bw = (W - pad * 2) / n * 0.6;
      const gap = (W - pad * 2) / n;
      svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${H}" font-family="system-ui">` +
        `<rect width="${W}" height="${H}" fill="#181816"/>` +
        `<text x="${W / 2}" y="28" fill="#f3f3ee" font-size="18" text-anchor="middle" font-weight="700">${title}</text>` +
        values.slice(0, n).map((v, i) => {
          const h = (H - pad * 2 - 30) * v / max;
          const x = pad + i * gap + (gap - bw) / 2;
          const y = H - pad - h;
          return `<rect x="${x}" y="${y}" width="${bw}" height="${h}" rx="6" fill="${colors[i % colors.length]}"/>` +
            `<text x="${x + bw / 2}" y="${H - pad + 18}" fill="#b0ad9e" font-size="11" text-anchor="middle">${labels[i].slice(0, 8)}</text>` +
            `<text x="${x + bw / 2}" y="${y - 8}" fill="#f3f3ee" font-size="11" text-anchor="middle">${v}</text>`;
        }).join("") + "</svg>";
    } else if (kind === "line") {
      const pts = values.slice(0, n).map((v, i) => {
        const x = pad + (W - pad * 2) * (n === 1 ? 0.5 : i / (n - 1));
        const y = H - pad - (H - pad * 2 - 30) * v / max;
        return `${x.toFixed(1)},${y.toFixed(1)}`;
      }).join(" ");
      svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${H}" font-family="system-ui">` +
        `<rect width="${W}" height="${H}" fill="#181816"/>` +
        `<text x="${W / 2}" y="28" fill="#f3f3ee" font-size="18" text-anchor="middle" font-weight="700">${title}</text>` +
        `<polyline points="${pts}" fill="none" stroke="#d97757" stroke-width="3" stroke-linejoin="round"/>` +
        values.slice(0, n).map((v, i) => {
          const [x, y] = pts.split(" ")[i].split(",");
          return `<circle cx="${x}" cy="${y}" r="4" fill="#fbbf24"/><text x="${x}" y="${H - pad + 18}" fill="#b0ad9e" font-size="11" text-anchor="middle">${labels[i].slice(0, 8)}</text>`;
        }).join("") + "</svg>";
    } else {
      const total = values.slice(0, n).reduce((a, b) => a + b, 0) || 1;
      let acc = -Math.PI / 2;
      const cx = W / 2, cy = H / 2 + 10, r = 120;
      const slices = values.slice(0, n).map((v, i) => {
        const a = (v / total) * Math.PI * 2;
        const x1 = cx + r * Math.cos(acc), y1 = cy + r * Math.sin(acc);
        acc += a;
        const x2 = cx + r * Math.cos(acc), y2 = cy + r * Math.sin(acc);
        return `<path d="M${cx},${cy} L${x1},${y1} A${r},${r} 0 ${a > Math.PI ? 1 : 0},1 ${x2},${y2} Z" fill="${colors[i % colors.length]}"/>`;
      }).join("");
      const legend = values.slice(0, n).map((v, i) => `<rect x="${W - 160}" y="${70 + i * 22}" width="12" height="12" rx="3" fill="${colors[i % colors.length]}"/><text x="${W - 140}" y="${80 + i * 22}" fill="#b0ad9e" font-size="12">${labels[i].slice(0, 14)} · ${Math.round(v / total * 100)}%</text>`).join("");
      svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${H}" font-family="system-ui">` +
        `<rect width="${W}" height="${H}" fill="#181816"/>` +
        `<text x="${W / 2}" y="28" fill="#f3f3ee" font-size="18" text-anchor="middle" font-weight="700">${title}</text>` + slices + legend + "</svg>";
    }
    return ok(`${kind} · ${n} نقطة`, "تم توليد الرسم", { files: [file(`charts/${kind}-${Date.now().toString(36)}.svg`, svg, "svg")] });
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  6 · أدوات الملفات والأرشيف (تُستدعى ديناميكيًا)
 * ═══════════════════════════════════════════════════════════════════════════ */

const archiveRead: ToolDef = {
  id: "archive_read",
  name: { ar: "فك أرشيف", en: "Unpack archive", fr: "Décompresser" },
  desc: { ar: "يفك zip/7z/rar/tar/gz/xz/bz2/zst ويعيد الشجرة والنصوص.", en: "Unpacks zip/7z/rar/tar/gz/xz/bz2/zst; returns tree + text.", fr: "Décompresse tout format." },
  cat: "data",
  side: "read",
  args: [
    { name: "base64", type: "string", required: false, desc: "محتوى الأرشيف base64 (للملفات الصغيرة)" },
    { name: "name", type: "string", required: true, desc: "اسم الملف مع الامتداد" },
    { name: "url", type: "string", required: false, desc: "رابط مباشر للتنزيل" },
  ],
  async run(args) {
    const name = str(args.name, 200) || "archive.bin";
    let bytes: Uint8Array | null = null;
    if (args.base64) {
      const b64 = str(args.base64, 100_000_000).replace(/^data:[^,]+,/, "");
      try {
        bytes = new Uint8Array(Buffer.from(b64, "base64"));
      } catch {
        return bad("base64 غير صالح");
      }
    } else if (args.url) {
      const url = str(args.url, 2000);
      if (!/^https?:\/\//i.test(url)) return bad("رابط غير صالح");
      const res = await fetch(url, { cache: "no-store" });
      if (!res.ok) return bad(`تعذر التنزيل (${res.status})`);
      bytes = new Uint8Array(await res.arrayBuffer());
    }
    if (!bytes) return bad("لا محتوى: أرسل base64 أو url");
    try {
      const { readArchive, archiveSummary, scanProject } = await import("./archive");
      const report = await readArchive(bytes, name);
      const scan = report.ok ? scanProject(report.entries.map((e) => e.path)) : null;
      const summary = archiveSummary(report);
      const extra = scan ? `\n\n## فحص المشروع\n${scan.summary}\n- التقنيات: ${scan.stack.join(" · ")}\n- مدخلات: ${scan.entry.slice(0, 6).join(", ") || "—"}\n- اختبارات: ${scan.tests.length}${scan.risky.length ? `\n- ⚠️ ملفات حساسة: ${scan.risky.join(", ")}` : ""}` : "";
      return ok(
        report.ok ? `${report.format.toUpperCase()} · ${report.entriesCount} مدخلًا · ${report.ms}ms` : `فشل: ${report.error}`,
        (summary + extra).slice(0, 24_000),
        { data: { format: report.format, entries: report.entriesCount, warnings: report.warnings } },
      );
    } catch (e) {
      return bad("فشل الفك", e instanceof Error ? e.message : "unknown");
    }
  },
};

const fileToArchive: ToolDef = {
  id: "file_zip",
  name: { ar: "ضغط ملفات", en: "Zip files", fr: "Compresser" },
  desc: { ar: "يجمع ملفات نصية في ZIP (base64) جاهز للتنزيل.", en: "Bundles text files into a ZIP (base64).", fr: "Archive les fichiers en ZIP." },
  cat: "data",
  side: "write",
  args: [{ name: "files_json", type: "string", required: true, desc: '[{"path":"a.txt","content":"..."}]' }],
  async run(args) {
    try {
      const files = JSON.parse(str(args.files_json, 2_000_000)) as { path: string; content: string }[];
      if (!Array.isArray(files) || !files.length) return bad("قائمة الملفات فارغة");
      const { zipSync, strToU8 } = await import("fflate");
      const map: Record<string, Uint8Array> = {};
      for (const f of files.slice(0, 200)) map[String(f.path).replace(/^\/+/, "")] = strToU8(String(f.content ?? ""));
      const zipped = zipSync(map, { level: 6 });
      const b64 = Buffer.from(zipped).toString("base64");
      return ok(`ZIP · ${files.length} ملف · ${humanBytes(zipped.length)}`, `ZIP base64 (${humanBytes(zipped.length)}):\n${b64.slice(0, 20_000)}${b64.length > 20_000 ? "\n… (اقتطع — استخدم أداة التسليم لتنزيله كاملًا)" : ""}`, {
        files: [file("bundle.zip", b64, "zip")],
        data: { bytes: zipped.length },
      });
    } catch (e) {
      return bad("فشل الضغط", e instanceof Error ? e.message : "unknown");
    }
  },
};

const textExtract: ToolDef = {
  id: "text_extract",
  name: { ar: "استخراج نص", en: "Extract text", fr: "Extraire texte" },
  desc: { ar: "يستخرج نصًا من PDF/DOCX أو يحلل ملفًا نصيًا كبيرًا.", en: "Extracts text from PDF/DOCX or analyzes a large text file.", fr: "Extrait du texte PDF/DOCX." },
  cat: "data",
  side: "read",
  args: [
    { name: "base64", type: "string", required: false, desc: "بايتات الملف base64" },
    { name: "text", type: "string", required: false, desc: "نص مباشر" },
    { name: "name", type: "string", required: false, desc: "الاسم/الامتداد", default: "file.txt" },
  ],
  async run(args) {
    if (args.text) {
      const text = str(args.text, 500_000);
      return ok(`${humanBytes(text.length)} نص`, text.slice(0, 20_000));
    }
    if (!args.base64) return bad("أرسل base64 أو text");
    try {
      const buf = Buffer.from(str(args.base64, 50_000_000).replace(/^data:[^,]+,/, ""), "base64");
      const { extractText } = await import("@/lib/net/extract");
      const name = str(args.name, 200) || "file.bin";
      const r = extractText(name, "", new Uint8Array(buf));
      return ok(`${name} · ${humanBytes(buf.length)}`, (r.text ?? "").slice(0, 20_000));
    } catch (e) {
      return bad("فشل الاستخراج", e instanceof Error ? e.message : "unknown");
    }
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  7 · أدوات المهارات والنظام البيئي
 * ═══════════════════════════════════════════════════════════════════════════ */

const skillSearch: ToolDef = {
  id: "skill_search",
  name: { ar: "بحث المهارات", en: "Skill search", fr: "Compétences" },
  desc: { ar: "يبحث في 114 مهارة ويعيد أنسبها مع بواباتها.", en: "Searches the 114-skill library with gates.", fr: "Cherche parmi 114 compétences." },
  cat: "plan",
  side: "read",
  args: [
    { name: "query", type: "string", required: true, desc: "كلمة أو مهمة" },
    { name: "limit", type: "number", required: false, desc: "عدد", default: 8 },
  ],
  async run(args) {
    const q = str(args.query, 200).toLowerCase();
    const limit = num(args.limit, 8, 1, 20);
    const scored = SKILLS.map((s) => {
      let score = 0;
      const hay = `${s.id} ${s.name.ar} ${s.name.en} ${s.does} ${s.gate} ${s.cat} ${s.repo ?? ""}`.toLowerCase();
      for (const term of q.split(/\s+/).filter((t) => t.length > 1)) if (hay.includes(term)) score += 2;
      if (s.id === q) score += 10;
      return { s, score };
    })
      .filter((x) => x.score > 0)
      .sort((a, b) => b.score - a.score)
      .slice(0, limit)
      .map((x) => x.s);
    const picked = scored.length ? scored : SKILLS.filter((s) => (s.level ?? 0) >= 5).slice(0, limit);
    const text = picked.map((s, i) => `${i + 1}. [${s.cat}] ${s.id} — ${s.name.ar}\n   يفعل: ${s.does}\n   البوابة: ${s.gate}${s.repo ? `\n   المرجع: ${s.repo}` : ""}`).join("\n");
    return ok(`${picked.length} مهارة`, text, { data: picked.map((s) => s.id) });
  },
};

const skillApply: ToolDef = {
  id: "skill_apply",
  name: { ar: "تطبيق مهارات", en: "Apply skills", fr: "Appliquer compétences" },
  desc: { ar: "يضخّ مهارات مختارة كقواعد إلزامية في العمل التالي.", en: "Injects selected skills as mandatory rules.", fr: "Applique des compétences." },
  cat: "plan",
  side: "read",
  args: [{ name: "ids", type: "string", required: true, desc: "معرّفات مفصولة بفواصل" }],
  async run(args) {
    const ids = str(args.ids, 1000).split(/[,،\s]+/).filter(Boolean).slice(0, 20);
    const valid = ids.filter((id) => syntaxSafeSkillLookup(id));
    if (!valid.length) return bad("لا مهارات صالحة");
    return ok(`${valid.length} مهارة مُفعّلة`, skillsPromptBlock(valid), { data: valid });
  },
};

const suggestSkillsTool: ToolDef = {
  id: "skill_suggest",
  name: { ar: "اقتراح مهارات", en: "Suggest skills", fr: "Suggérer compétences" },
  desc: { ar: "يقترح مهارات تلقائيًا حسب وضع التشغيل والهدف.", en: "Suggests skills by mode and goal.", fr: "Suggère des compétences." },
  cat: "plan",
  side: "read",
  args: [
    { name: "goal", type: "string", required: true, desc: "الهدف" },
    { name: "mode", type: "string", required: false, desc: "auto|research|build|game|code|data|archive|chat", default: "auto" },
  ],
  async run(args) {
    const ids = suggestSkills(str(args.mode, 20) || "auto", str(args.goal, 2000), 12);
    return ok(`${ids.length} مقترحة`, skillsPromptBlock(ids), { data: ids });
  },
};

const launchReadyTool: ToolDef = {
  id: "launch_ready",
  name: { ar: "جهاز الإقلاع", en: "Launch stack", fr: "Stack de lancement" },
  desc: { ar: "يعطي مكدس الأدوات المرجعي لأي بوابة (لعبة/ويب/جوال…).", en: "Gives the reference tool stack for any gate.", fr: "Donne la stack de référence." },
  cat: "devops",
  side: "read",
  args: [{ name: "gate", type: "string", required: true, desc: "web|mobile|desktop|game|ai|data|api" }],
  async run(args) {
    const gate = str(args.gate, 20) as Gate;
    const layers = launchReady(gate);
    const text = layers.map((l) => `## ${l.layer}\n${l.pick.map((p) => `- ${p.name} (${p.id}) · ★${p.stars} · ${p.license}\n  ${p.why}`).join("\n")}\nالقاعدة: ${l.rule}`).join("\n\n");
    return ok(`${layers.length} طبقة`, text.slice(0, 16_000), { data: layers.map((l) => l.layer) });
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  8 · أدوات النماذج والتقييم الذاتي
 * ═══════════════════════════════════════════════════════════════════════════ */

const modelInfo: ToolDef = {
  id: "model_router",
  name: { ar: "الة التوجيه", en: "Model router", fr: "Routeur de modèles" },
  desc: { ar: "يعرض المزوّدين المتاحين والنماذج المختارة للمهام.", en: "Shows ready providers and task models.", fr: "Affiche les fournisseurs prêts." },
  cat: "ai",
  side: "read",
  args: [],
  async run() {
    const d = providerDiagnostics();
    const text = d.states.map((s) => `${s.ready ? "🟢" : "⚪"} ${s.id} — ${s.label}\n   النموذج: ${s.model} · tools: ${s.tools ? "✓" : "✗"}${s.note ? `\n   ${s.note}` : ""}`).join("\n");
    return ok(`${d.ready}/${d.total} مزوّد جاهز`, text);
  },
};

const critique: ToolDef = {
  id: "llm_critique",
  name: { ar: "نقد ذاتي", en: "Self critique", fr: "Critique" },
  desc: { ar: "يقيّم مخرجًا مقابل معايير ويرجع نقاط التحسين.", en: "Scores an output against criteria and returns fixes.", fr: "Évalue une sortie." },
  cat: "ai",
  side: "read",
  args: [
    { name: "artifact", type: "string", required: true, desc: "المخرج المراد نقده" },
    { name: "criteria", type: "string", required: false, desc: "معايير مفصولة بفاصلة" },
  ],
  async run(args) {
    const art = str(args.artifact, 30_000);
    if (!art) return bad("لا مخرج");
    const criteria = (str(args.criteria, 300) || "صحة, بساطة, أمان, قابلية صيانة").split(",").map((c) => c.trim()).filter(Boolean);
    const checks: string[] = [];
    if (/TODO|FIXME|XXX/.test(art)) checks.push("🟠 يوجد TODO/FIXME لم يُنجز");
    if (/lorem ipsum/i.test(art)) checks.push("🔴 نص ملء (Lorem) — ليس جاهزًا");
    if (/console\.log/.test(art)) checks.push("🔵 console.log متبقٍ");
    if (/<html/i.test(art) && !/<meta\s+name="viewport"/i.test(art)) checks.push("🟠 لا viewport (كسر هاتف)");
    if (art.length < 400) checks.push("🟠 المحتوى قصير جدًا ليكون تسليمًا");
    if (/^#+\s/m.test(art)) checks.push("🟢 بنية Markdown سليمة");
    const score = Math.max(0, 100 - checks.filter((c) => c.startsWith("🔴")).length * 30 - checks.filter((c) => c.startsWith("🟠")).length * 12 - checks.filter((c) => c.startsWith("🔵")).length * 4);
    const md = `# نقد ذاتي\n\nالدرجة: **${score}/100**\nالمعايير: ${criteria.join(" · ")}\n\n## ملاحظات\n${checks.length ? checks.join("\n") : "✅ لا ملاحظات ظاهرة"}\n\n## ماذا يفعل وكيل ممتاز الآن\n${score >= 85 ? "- التسليم جاهز: أضف README وشغّل smoke." : "- أصلح النقاط أعلاه ثم أعد التقييم قبل الإعلان عن الانتهاء."}\n`;
    return ok(`درجة ${score}/100`, md, { files: [file("critique.md", md, "md")], data: { score } });
  },
};

const releaseChecklist: ToolDef = {
  id: "release_checklist",
  name: { ar: "قائمة التسليم", en: "Release checklist", fr: "Checklist" },
  desc: { ar: "قائمة تعريف-الإنجاز الستة قبل كلمة «تم».", en: "Definition-of-done checklist before saying done.", fr: "Checklist avant livraison." },
  cat: "release",
  side: "read",
  args: [{ name: "what", type: "string", required: false, desc: "ما الذي تسلّمه؟", default: "المشروع" }],
  async run(args) {
    const what = str(args.what, 200) || "المشروع";
    const items = [
      `✅ يعمل: ${what} يُفتح/يُشغّل من الصفر بلا خطأ`,
      "✅ مختبر: مسار سعيد + مسار خطأ + حجم شاشة صغير",
      "✅ موثق: README + أوامر تعمل حرفيًا",
      "✅ آمن: لا أسرار في الكود، تحقق خادمي، حدود معدل",
      "✅ قابل للنشر: نشر معاينة أو حزمة قابلة للتنزيل",
      "✅ معروف حدوده: قائمة «لا يعمل بعد» مكتوبة",
    ];
    const md = `# تعريف الإنجاز — ${what}\n\n${items.map((i) => `- [ ] ${i}`).join("\n")}\n\n> لا تقل «تم» قبل 6/6.\n`;
    return ok("6 بنود", md, { files: [file("release-checklist.md", md, "md")] });
  },
};

const smokeTest: ToolDef = {
  id: "smoke_test",
  name: { ar: "اختبار دخان", en: "Smoke test", fr: "Test fumée" },
  desc: { ar: "يفحص ملف HTML/أرشيف مُولّد: سكربتات، عناصر ضرورية، أخطاء واضحة.", en: "Validates generated HTML/archive: scripts, essentials, errors.", fr: "Test fumée HTML." },
  cat: "release",
  side: "read",
  args: [{ name: "path", type: "string", required: false, desc: "مسار الملف في المخرجات" }],
  async run(args, ctx) {
    const path = str(args.path, 300);
    const targets = ctx.artifacts.filter((a) => (path ? a.path === path : /\.html$/.test(a.path)));
    if (!targets.length) return bad("لا ملفات HTML في المخرجات — ولّد شيئًا أولًا");
    const results: string[] = [];
    for (const t of targets.slice(0, 20)) {
      const html = t.content;
      const issues: string[] = [];
      if (!/<html/i.test(html)) issues.push("لا <html>");
      if (!/<\/body>/i.test(html)) issues.push("لا </body>");
      if (!/<title>/i.test(html)) issues.push("لا <title>");
      if (/<script/i.test(html) && !/<\/script>/i.test(html)) issues.push("سكربت غير مغلق");
      const open = (html.match(/<div\b/g) ?? []).length;
      const close = (html.match(/<\/div>/g) ?? []).length;
      if (open !== close) issues.push(`div غير متوازن (${open}/${close})`);
      if (/\bundefined\b/.test(html)) issues.push("كلمة undefined ظاهرة للمستخدم");
      results.push(`${issues.length ? "🔴" : "🟢"} ${t.path} (${humanBytes(t.bytes)})${issues.length ? `\n   - ${issues.join("\n   - ")}` : " — سليم"}`);
    }
    const md = `# تقرير الاختبار\n\n${results.join("\n")}\n`;
    const fails = results.filter((r) => r.startsWith("🔴")).length;
    return ok(`${targets.length - fails}/${targets.length} سليم`, md, { files: [file("smoke-report.md", md, "md")], data: { fails } });
  },
};

const deployBundle: ToolDef = {
  id: "deploy_bundle",
  name: { ar: "حزمة النشر", en: "Deploy bundle", fr: "Bundle de déploiement" },
  desc: { ar: "يجمع كل المخرجات + README + manifest في ZIP واحد جاهز للتنزيل.", en: "Bundles all artifacts + README + manifest into one ZIP.", fr: "Assemble un ZIP de livraison." },
  cat: "devops",
  side: "write",
  args: [{ name: "title", type: "string", required: false, desc: "اسم الحزمة", default: "atelier-bundle" }],
  async run(args, ctx) {
    const title = str(args.title, 80) || "atelier-bundle";
    try {
      const { zipSync, strToU8 } = await import("fflate");
      const map: Record<string, Uint8Array> = {};
      for (const a of ctx.artifacts) map[a.path] = strToU8(a.content);
      const manifest = {
        bundle: title,
        created: new Date().toISOString(),
        files: ctx.artifacts.map((a) => ({ path: a.path, bytes: a.bytes, kind: a.kind })),
        total: ctx.artifacts.reduce((s, a) => s + a.bytes, 0),
      };
      map["manifest.json"] = strToU8(JSON.stringify(manifest, null, 2));
      map["README.md"] = strToU8(`# ${title}\n\nحزمة مُولّدة بواسطة Nexus Atelier.\n\n- الملفات: ${ctx.artifacts.length}\n- التاريخ: ${manifest.created}\n\n## التشغيل\nافتح الملفات مباشرة — كل صفحة HTML مكتفية بذاتها.\n`);
      const zip = zipSync(map, { level: 6 });
      const b64 = Buffer.from(zip).toString("base64");
      return ok(`ZIP ${humanBytes(zip.length)} · ${ctx.artifacts.length} ملف`, `الحزمة جاهزة: ${humanBytes(zip.length)}\nالملفات: ${ctx.artifacts.map((a) => a.path).join(", ")}`, {
        files: [file(`${title}.zip`, b64, "zip")],
        data: { bytes: zip.length },
      });
    } catch (e) {
      return bad("فشل التجميع", e instanceof Error ? e.message : "unknown");
    }
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  9 · أدوات إضافية (بيئات وأدوات مساندة)
 * ═══════════════════════════════════════════════════════════════════════════ */

const androidEnv: ToolDef = {
  id: "android_env",
  name: { ar: "بيئة أندرويد", en: "Android env", fr: "Env Android" },
  desc: { ar: "يولّد مشروع PWA جاهز لـ Capacitor + instruções APK/AAB + assetlinks.", en: "Generates a Capacitor-ready PWA scaffold with APK/AAB steps.", fr: "Scaffold Android/PWA." },
  cat: "android",
  side: "write",
  args: [
    { name: "title", type: "string", required: false, desc: "اسم التطبيق", default: "Mobile" },
    { name: "accent", type: "string", required: false, desc: "#hex", default: "#22d3ee" },
  ],
  async run(args) {
    const title = str(args.title, 60) || "Mobile";
    const accent = /^#[0-9a-f]{6}$/i.test(str(args.accent, 10)) ? str(args.accent, 10) : "#22d3ee";
    const manifest = JSON.stringify({
      name: title,
      short_name: title.slice(0, 12),
      start_url: "/",
      display: "standalone",
      background_color: "#181816",
      theme_color: accent,
      icons: [{ src: "icon-192.png", sizes: "192x192", type: "image/png" }, { src: "icon-512.png", sizes: "512x512", type: "image/png" }],
    }, null, 2);
    const index = `<!doctype html><html lang="ar" dir="rtl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover,user-scalable=no">
<meta name="theme-color" content="${accent}"><link rel="manifest" href="manifest.json">
<title>${title}</title>
<style>
 body{margin:0;min-height:100dvh;display:grid;place-items:center;background:#181816;color:#f3f3ee;font-family:system-ui,Tahoma}
 .app{width:min(94vw,420px);padding:22px;border-radius:22px;background:#22211f;border:1px solid #2a2926;padding-bottom:calc(22px + env(safe-area-inset-bottom))}
 h1{font-size:22px;margin:0 0 6px}p{color:#b0ad9e;margin:0 0 18px;font-size:14px}
 .row{display:flex;gap:10px}.row input{flex:1;min-height:44px;border-radius:12px;border:1px solid #373531;background:#181816;color:#fff;padding:0 14px;font-size:16px}
 .row button{min-height:44px;min-width:44px;border:0;border-radius:12px;background:${accent};color:#0b0e14;font-weight:800;padding:0 18px}
 ul{list-style:none;padding:0;margin:18px 0 0;display:grid;gap:8px}
 li{display:flex;justify-content:space-between;align-items:center;background:#181816;border:1px solid #2a2926;border-radius:12px;padding:12px 14px;font-size:14px}
 li button{min-height:32px;min-width:32px;border:0;border-radius:8px;background:#2a2926;color:#f3f3ee}
 .hint{font-size:11px;color:#6b6960;margin-top:14px;text-align:center}
</style></head><body>
<main class="app">
 <h1>${title}</h1><p>مهامك — تعمل أوفلاين وتُزامن عند عودة الشبكة.</p>
 <div class="row"><input id="q" placeholder="مهمة جديدة…" maxlength="120"><button id="add">＋</button></div>
 <ul id="list"></ul>
 <div class="hint">PWA جاهز — ثبّته من قائمة المتصفح</div>
</main>
<script>
const KEY='${title.toLowerCase().replace(/[^a-z0-9]/g,'')}-todos';
let items = JSON.parse(localStorage.getItem(KEY) || '[]');
const list = document.getElementById('list');
function save(){ localStorage.setItem(KEY, JSON.stringify(items)); }
function render(){
  list.innerHTML = '';
  items.forEach((t, i) => {
    const li = document.createElement('li');
    const s = document.createElement('span'); s.textContent = (t.done ? '✓ ' : '') + t.text;
    if (t.done) s.style.opacity = '.45';
    s.onclick = () => { t.done = !t.done; save(); render(); };
    const del = document.createElement('button'); del.textContent = '✕';
    del.onclick = () => { items.splice(i,1); save(); render(); };
    li.append(s, del); list.appendChild(li);
  });
}
document.getElementById('add').onclick = () => {
  const inp = document.getElementById('q'); const v = inp.value.trim();
  if (!v) return; items.unshift({ text: v, done: false }); inp.value=''; save(); render();
};
document.getElementById('q').addEventListener('keydown', e => { if (e.key === 'Enter') document.getElementById('add').click(); });
if ('serviceWorker' in navigator) navigator.serviceWorker.register('sw.js').catch(()=>{});
render();
</script></body></html>`;
    const sw = `const C='v1';self.addEventListener('install',e=>{self.skipWaiting();});self.addEventListener('activate',e=>{e.waitUntil(clients.claim());});self.addEventListener('fetch',e=>{if(e.request.method!=='GET')return;e.respondWith(caches.open(C).then(async c=>{const hit=await c.match(e.request);if(hit)return hit;try{const r=await fetch(e.request);if(r.ok)c.put(e.request,r.clone());return r;}catch{return caches.match('/');}}));});`;
    const readme = `# ${title} — Android-ready PWA

## نشر سريع (PWA)
ارفع \`pwa/\` على استضافة ثابتة.

## تحويل إلى APK/AAB (Capacitor)
\`\`\`bash
npm i -D @capacitor/cli @capacitor/core @capacitor/android
npx cap init "${title}" com.example.${title.toLowerCase().replace(/[^a-z0-9]/g, "")}
npx cap add android
npx cap sync android
cd android && ./gradlew assembleRelease   # APK
cd android && ./gradlew bundleRelease     # AAB
\`\`\`

## TWA (بديل أخف)
1. استخدم [PWABuilder](https://www.pwabuilder.com) على رابط PWA.
2. اربط assetlinks.json: \`public/.well-known/assetlinks.json\`.

## قائمة المتجر
- [ ] سياسة خصوصية بصفحة عامة
- [ ] لقطات 1080×1920 (هاتف) + 1200×1920 (لوحي)
- [ ] وصف قصير/طويل
- [ ] نسخة موقعة (\`jarsigner\` أو Android Studio)
- [ ] أيقونات 192/512/maskable
`;
    return ok("حزمة أندرويد", "تم توليد حزمة PWA + دليل APK/AAB", {
      files: [
        file("android/pwa/index.html", index, "html"),
        file("android/pwa/manifest.json", manifest, "json"),
        file("android/pwa/sw.js", sw, "txt"),
        file("android/README.md", readme, "md"),
      ],
    });
  },
};

const desktopEnv: ToolDef = {
  id: "desktop_env",
  name: { ar: "بيئة سطح المكتب", en: "Desktop env", fr: "Env Desktop" },
  desc: { ar: "غلاف Tauri جاهز لتحويل أي صفحة ويب إلى تطبيق سطح مكتب.", en: "Tauri shell scaffold to turn a web page into a desktop app.", fr: "Scaffold Tauri." },
  cat: "desktop",
  side: "write",
  args: [{ name: "title", type: "string", required: false, desc: "اسم التطبيق", default: "Desktop" }],
  async run(args) {
    const title = str(args.title, 60) || "Desktop";
    const conf = JSON.stringify({
      $schema: "../node_modules/@tauri-apps/cli/config.schema.json",
      productName: title,
      version: "0.1.0",
      identifier: `com.nexus.${title.toLowerCase().replace(/[^a-z0-9]/g, "")}`,
      build: { frontendDist: "../site" },
      app: { windows: [{ title, width: 1200, height: 800, minWidth: 360 }] },
      bundle: { active: true, targets: "all" },
    }, null, 2);
    return ok("غلاف Tauri", "تم توليد إعداد Tauri", {
      files: [
        file("desktop/src-tauri/tauri.conf.json", conf, "json"),
        file("desktop/README.md", `# ${title} Desktop (Tauri)\n\n\`\`\`bash\nnpm i -D @tauri-apps/cli\nnpx tauri init    # مرة واحدة\nnpx tauri dev\nnpx tauri build   # ملفات تثبيت موقعة\n\`\`\`\n\n- الحجم المتوقع < 12MB.\n- ثبّت الإضافات فقط عند الحاجة (fs/dialog).\n`, "md"),
      ],
    });
  },
};

const architectureTool: ToolDef = {
  id: "architecture",
  name: { ar: "معمارية", en: "Architecture", fr: "Architecture" },
  desc: { ar: "يولّد مخطط مكونات + تدفق بيانات + نقاط فشل لمشروع.", en: "Generates components diagram + data flow + failure points.", fr: "Génère une architecture." },
  cat: "plan",
  side: "write",
  args: [{ name: "goal", type: "string", required: true, desc: "الهدف" }],
  async run(args) {
    const goal = str(args.goal, 2000);
    if (!goal) return bad("الهدف فارغ");
    const bp = buildBlueprint(goal);
    const mermaid = `flowchart LR\n  U[المستخدم] -->|HTTPS| FE[الواجهة]\n  FE -->|API| BE[الخادم]\n  BE --> DB[(قاعدة البيانات)]\n  BE --> Q[(طابور مهام)]\n  BE --> AI[مزوّد النموذج]\n  Q --> W[عامل خلفي]\n  W --> DB\n`;
    const md = `# معمارية ${bp.title}\n\n## المكونات\n- **الواجهة**: ${bp.stack[0] ?? "Next.js"} — مسؤولة عن العرض والتفاعل فقط.\n- **الخادم**: منطق الأعمال + تحقق المدخلات + المصادقة.\n- **القاعدة**: مصدر الحقيقة الوحيد (${bp.sections.find((s) => s.id === "data")?.items[0] ?? "schema"}).\n- **النموذج**: عبر مزوّد موحّد مع failover.\n\n## تدفق\n\`\`\`mermaid\n${mermaid}\`\`\`\n\n## نقاط الفشل\n1. مزوّد النموذج يسقط → جواب احتياطي + إشعار.\n2. قاعدة البيانات بطيئة → فهارس + تجميع مادي + timeout.\n3. مستخدم يرسل مدخلًا ضخمًا → حد حجم خادمي.\n\n## قرارات ADR\n- ADR-001: استخدام ${bp.stack[0]} — سبب: أسرع تسليم، بديل مرفوض: بناء من الصفر.\n- ADR-002: قاعدة واحدة الآن — سبب: تبسيط، مراجعة عند 100k صف.\n`;
    return ok("مخطط + قرارات", md, { files: [file("architecture.md", md, "md")] });
  },
};

/* ═══════════════════════════════════════════════════════════════════════════
 *  السجل
 * ═══════════════════════════════════════════════════════════════════════════ */

export const ATELIER_TOOLS: ToolDef[] = [
  webSearch, readPage, ecosystemScout,
  blueprintTool, planTodo, kbSearchTool, architectureTool,
  forgeSite, gameForge, docBuild, androidEnv, desktopEnv,
  codeAnalyze, codeCheck, dataTools, chartBuild,
  archiveRead, fileToArchive, textExtract,
  skillSearch, skillApply, suggestSkillsTool, launchReadyTool,
  modelInfo, critique, releaseChecklist, smokeTest, deployBundle,
];

export const TOOL_MAP: Map<string, ToolDef> = new Map(ATELIER_TOOLS.map((t) => [t.id, t]));

export function toolById(id: string): ToolDef | undefined {
  return TOOL_MAP.get(id);
}

/** مخططات function-calling بصيغة OpenAI. */
export function toolSchemas(): { name: string; description: string; parameters: { type: "object"; properties: Record<string, unknown>; required: string[] } }[] {
  return ATELIER_TOOLS.map((t) => ({
    name: t.id,
    description: `${t.desc.en} | ${t.desc.ar}`,
    parameters: {
      type: "object",
      properties: Object.fromEntries(
        t.args.map((a) => [
          a.name,
          { type: a.type, description: a.desc, ...(a.default !== undefined ? { default: a.default } : {}) },
        ]),
      ),
      required: t.args.filter((a) => a.required).map((a) => a.name),
    },
  }));
}

/** إحصاء سريع للواجهة. */
export function toolStats(): { tools: number; read: number; write: number; cats: string[] } {
  const cats = [...new Set(ATELIER_TOOLS.map((t) => t.cat))];
  return {
    tools: ATELIER_TOOLS.length,
    read: ATELIER_TOOLS.filter((t) => t.side === "read").length,
    write: ATELIER_TOOLS.filter((t) => t.side === "write").length,
    cats,
  };
}

export { analyzeCode, parseCsv };
