/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  NEXUS ATELIER · حلقة الوكيل  (The Agent Loop)  —  v20
 * ═══════════════════════════════════════════════════════════════════════════
 *  plan → call → observe → plan → … → final، مع ميزانية خطواتٍ وزمن،
 *  trace حي، جمع ملفات حقيقية، و«وضع حتمي» (Deterministic Fallback) يعمل
 *  حتى بلا أي مفتاح نموذج: بريف + ملفات + فحص + حزمة — بلا كلام فارغ.
 *
 *  SERVER ONLY.
 */

import {
  ATELIER_LIMITS, humanBytes,
  type Artifact, type AtelierEmit, type AtelierEvent, type RunMode, type RunOptions, type RunResult,
  type ToolContext,
} from "./types";
import { buildSystemPrompt, degradedPlan } from "./prompt";
import { suggestSkills } from "./skills-index-bridge";
import { callModel, hasAnyProvider, parseTextToolCalls, type AtelierMessage, type ToolCall } from "./providers";
import { ATELIER_TOOLS, TOOL_MAP, toolSchemas } from "./tools";
import { bootstrapPrompt, type Gate } from "./ecosystem";
import { buildBlueprint, detectBlueprintKind, KIND_LABEL } from "./blueprint";

/* ─────────────────────────── اختيار البوابة ─────────────────────────── */

function gateFor(goal: string, mode: RunMode): Gate {
  if (mode === "game" || /لعبة|game|jeu|fps|rpg|سباق|racing|بازل|puzzle/i.test(goal)) return "game";
  if (mode === "data" || /بيانات|data|csv|تحليل|dashboard|لوحة/i.test(goal)) return "data";
  if (/أندرويد|android|apk|جوال|موبايل|pwa/i.test(goal)) return "mobile";
  if (/سطح المكتب|desktop|tauri|electron|ويندوز/i.test(goal)) return "desktop";
  if (/api|backend|خادم|endpoint|microservice/i.test(goal)) return "api";
  if (/ai|ذكاء|نموذج|llm|rag|وكيل|prompt|مصنف/i.test(goal)) return "ai";
  return "web";
}

/* ─────────────────────────── sanitizer ─────────────────────────── */

function sanitizeArgs(toolId: string, raw: Record<string, unknown>): { args: Record<string, unknown>; note?: string } {
  const def = TOOL_MAP.get(toolId);
  if (!def) return { args: raw };
  const out: Record<string, unknown> = {};
  for (const a of def.args) {
    const v = raw[a.name];
    if (v === undefined || v === null) {
      if (a.default !== undefined) out[a.name] = a.default;
      continue;
    }
    if (a.type === "number") {
      const n = Number(v);
      out[a.name] = Number.isFinite(n) ? n : a.default ?? 0;
    } else if (a.type === "boolean") {
      out[a.name] = v === true || v === "true";
    } else if (a.type === "object" || a.type === "array") {
      if (typeof v === "object") out[a.name] = v;
      else {
        try {
          out[a.name] = JSON.parse(String(v));
        } catch {
          /* تجاهل */
        }
      }
    } else {
      out[a.name] = String(v).slice(0, 6_000_000);
    }
  }
  return { args: out };
}

/* ─────────────────────────── تنفيذ أداة واحدة ─────────────────────────── */

const CONTEXTUAL_SKIP = new Set(["deploy_bundle"]); // تُنفّذ في التسليم فقط

async function runTool(
  toolId: string,
  rawArgs: Record<string, unknown>,
  ctx: ToolContext,
): Promise<{ ok: boolean; summary: string; text: string; ms: number; files: Artifact[] }> {
  const t0 = Date.now();
  const def = TOOL_MAP.get(toolId);
  if (!def) {
    return { ok: false, summary: `أداة غير معروفة: ${toolId}`, text: `لا توجد أداة بالمعرّف ${toolId}. الأدوات المتاحة: ${ATELIER_TOOLS.map((t) => t.id).join(", ")}`, ms: 0, files: [] };
  }
  const { args } = sanitizeArgs(toolId, rawArgs);
  try {
    const res = await Promise.race([
      Promise.resolve(def.run(args, ctx)),
      new Promise<never>((_, rej) => setTimeout(() => rej(new Error(`timeout ${toolId}`)), 95_000)),
    ]);
    const files = res.files ?? [];
    for (const f of files) {
      if (ctx.artifacts.length >= ATELIER_LIMITS.maxArtifacts) break;
      if (f.bytes > 0) ctx.artifacts.push(f);
    }
    return {
      ok: res.ok,
      summary: res.summary,
      text: (res.text ?? "").slice(0, ctx.maxOut),
      ms: Date.now() - t0,
      files,
    };
  } catch (e) {
    const msg = e instanceof Error ? e.message : "unknown";
    ctx.log("error", `${toolId}: ${msg}`);
    return { ok: false, summary: `${toolId} فشلت`, text: `خطأ أثناء التشغيل: ${msg}\nجرّب وسائط مختلفة أو أداة أخرى.`, ms: Date.now() - t0, files: [] };
  }
}

/* ─────────────────────────── الملفات السياقية ─────────────────────────── */

function contextualObservation(artifacts: Artifact[]): string {
  if (!artifacts.length) return "";
  return `\n\n[ARTIFACTS] ${artifacts.length} ملف مُولّد:\n${artifacts.slice(-12).map((a) => `- ${a.path} · ${a.kind} · ${humanBytes(a.bytes)}`).join("\n")}`;
}

/* ─────────────────────────── الأنماط: نسخ ملفات النموذج ─────────────────────────── */

/** يلتقط كتل ```الاسم.الامتداد …``` من نص النموذج ويحوّلها ملفات. */
export function extractCodeFiles(answer: string): Artifact[] {
  const out: Artifact[] = [];
  const re = /```([a-zA-Z0-9_./-]+\.[a-zA-Z0-9]{1,12})\n([\s\S]*?)```/g;
  let m: RegExpExecArray | null;
  let i = 0;
  while ((m = re.exec(answer)) && i < 24) {
    const path = m[1].replace(/^\.?\//, "");
    const content = m[2];
    if (content.length < 8) continue;
    const ext = path.split(".").pop()?.toLowerCase() ?? "txt";
    const kind: Artifact["kind"] =
      ext === "html" ? "html" : ext === "svg" ? "svg" : ext === "json" ? "json" : ["md", "mdx"].includes(ext) ? "md" : ext === "csv" ? "csv" : ["ts", "tsx", "js", "jsx", "py", "css", "sql", "sh", "yml", "yaml", "toml", "go", "rs", "kt", "java", "c", "cpp", "h", "lua", "gd", "txt"].includes(ext) ? "txt" : "txt";
    out.push({ path: `generated/${path}`, content, kind, bytes: content.length });
    i++;
  }
  return out;
}

/* ─────────────────────────── نهاية التشغيل ─────────────────────────── */

/* ═══════════════════════════════════════════════════════════════════════════
 *  الاحتياط الحتمي — يعمل دائمًا حتى بلا مزوّد
 * ═══════════════════════════════════════════════════════════════════════════ */

async function deterministicRun(o: RunOptions, emit: AtelierEmit, ctx: ToolContext, mode: RunMode): Promise<RunResult> {
  const t0 = Date.now();
  let steps = 0;
  const trace: RunResult["trace"] = [];
  const sk = suggestSkills(mode, o.goal, 10);
  const plan = degradedPlan(o.goal, mode);
  emit({ type: "plan", steps: plan.steps, skills: sk });

  const call = async (toolId: string, args: Record<string, unknown>) => {
    steps++;
    emit({ type: "step", n: steps, of: plan.steps.length + 2 });
    emit({ type: "tool_start", n: steps, tool: toolId, args });
    const r = await runTool(toolId, args, ctx);
    emit({ type: "tool_end", n: steps, tool: toolId, ok: r.ok, ms: r.ms, summary: r.summary, files: r.files.length });
    trace.push({ n: steps, tool: toolId, ok: r.ok, summary: r.summary, ms: r.ms });
    return r;
  };

  emit({ type: "status", ar: "وضع حتمي: أبني المخرجات بدون نموذج خارجي" });

  /* 1 · بريف */
  const bp = buildBlueprint(o.goal || "مشروع جديد");
  const bpRun = await call("blueprint", { goal: o.goal, kind: bp.kind });
  void bpRun;

  /* 2 · بناء حسب الوضع */
  if (mode === "game") {
    const g = buildGameArgs(o.goal);
    await call("game_forge", g);
  } else if (mode === "build" || mode === "auto" || mode === "code") {
    const kind = bp.kind === "dashboard" ? "dashboard" : bp.kind === "api" ? "api" : "landing";
    await call("forge", { kind, title: bp.title, tagline: bp.summaryAr.slice(0, 180), accent: "#d97757", lang: "ar" });
    if (/أندرويد|android|pwa|جوال/i.test(o.goal)) await call("android_env", { title: bp.title });
  } else if (mode === "data") {
    await call("chart_build", {
      kind: "bar", title: `ملخص ${bp.title}`,
      labels: "الميزة الأولى,الميزة الثانية,الميزة الثالثة,الميزة الرابعة",
      values: "40,30,20,10",
    });
  } else if (mode === "archive") {
    ctx.log("warn", "وضع الأرشيف بدون نموذج: ارفع الملف عبر صفحة المستندات لفكّه.");
  }

  /* 3 · فحص */
  if (ctx.artifacts.some((a) => a.kind === "html")) await call("smoke_test", {});
  await call("release_checklist", { what: bp.title });

  /* 4 · حزمة */
  if (ctx.artifacts.length) await call("deploy_bundle", { title: bp.title });

  const answer = renderDeterministicAnswer(o, mode, bp, ctx.artifacts, sk);
  return {
    answer, steps, ms: Date.now() - t0, model: "deterministic/atelier", artifacts: ctx.artifacts,
    trace, degraded: true,
  };
}

function buildGameArgs(goal: string): Record<string, unknown> {
  const title = (/["«“](.{2,40})["»”]/.exec(goal)?.[1] ?? "NEON").toUpperCase();
  return { title, accent: "#d97757", all: /كل|جميع|all/i.test(goal) };
}

function renderDeterministicAnswer(
  o: RunOptions, mode: RunMode, bp: ReturnType<typeof buildBlueprint>, artifacts: Artifact[], skills: string[],
): string {
  const files = artifacts.map((a) => `- \`${a.path}\` · ${a.kind} · ${humanBytes(a.bytes)}`).join("\n");
  const step = bp.sections.find((s) => s.id === "m1")?.items[0] ?? "ابدأ بأصغر شيء يعمل";
  return [
    `# ${bp.title} — ${bp.kindLabel}`,
    "",
    `> تم التشغيل في **الوضع الحتمي** (لا يوجد مفتاح نموذج مضبوط). المخرجات حقيقية وقابلة للاستخدام، لكن الجانب التحليلي/اللغوي محدود. أضف \`APINEX_API_KEY\` أو \`GROQ_API_KEY\` إلى متغيرات Vercel لتفعيل العقل الكامل.`,
    "",
    bp.summaryAr,
    "",
    "## ما تم توليده فعليًا",
    files || "- (لا ملفات — جرّب وضع build/game)",
    "",
    "## الخطوة التالية",
    `1. ${step}`,
    "2. راجع البريف في `blueprint.md` — عدّل خارج النطاق.",
    "3. أعد التشغيل مع نموذج مفعّل لخطط أعمق وتنفيذ ذكي.",
    "",
    "## المهارات المطبّقة",
    skills.map((s) => `\`${s}\``).join(" · "),
    "",
    mode === "game" ? "## اللعب\nافتح `games/*.html` مباشرة في المتصفح (لمس/كيبورد)." : "",
  ].filter(Boolean).join("\n");
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  الحلقة الرئيسية
 * ═══════════════════════════════════════════════════════════════════════════ */

export async function runAtelier(o: RunOptions): Promise<RunResult> {
  const t0 = Date.now();
  const emit: AtelierEmit = o.emit ?? (() => {});
  const mode: RunMode = o.mode ?? "auto";
  const goal = o.goal.trim().slice(0, ATELIER_LIMITS.maxGoal);
  const maxSteps = Math.min(o.maxSteps ?? ATELIER_LIMITS.steps, ATELIER_LIMITS.maxSteps);
  const budget = Math.min(o.budgetMs ?? ATELIER_LIMITS.budgetMs, ATELIER_LIMITS.maxBudgetMs);

  const ctx: ToolContext = {
    user_id: o.userId,
    signal: o.signal,
    artifacts: [],
    log: () => {},
    maxOut: ATELIER_LIMITS.maxToolOut,
  };
  const trace: RunResult["trace"] = [];

  if (!goal) {
    return { answer: "أرسل هدفًا واضحًا.", steps: 0, ms: 0, model: "none", artifacts: [], trace, degraded: true };
  }

  /* مفاتيح لا نموذج؟ اذهب للوضع الحتمي مباشرة */
  if (!hasAnyProvider()) {
    emit({ type: "hello", protocol: "nexus-atelier/1.0", job: o.jobId ?? "" });
    return deterministicRun(o, emit, ctx, mode);
  }

  emit({ type: "hello", protocol: "nexus-atelier/1.0", job: o.jobId ?? "" });

  /* ذاكرة المستخدم (إن وُجدت) */
  let memoryBlock = "";
  if (o.userId) {
    try {
      const { buildMemoryContext } = await import("@/lib/memory");
      memoryBlock = await Promise.race([
        buildMemoryContext(o.userId, goal, { topK: 6 }),
        new Promise<string>((res) => setTimeout(() => res(""), 4000)),
      ]);
    } catch {
      memoryBlock = "";
    }
  }

  const gate = gateFor(goal, mode);
  const skills = (o.skills?.length ? o.skills : suggestSkills(mode, goal, 12)).slice(0, 16);
  const system = buildSystemPrompt({
    goal, mode, skills, gate,
    offline: o.offline,
    fileNames: o.files?.map((f) => f.name),
    memoryBlock,
  });

  const messages: AtelierMessage[] = [{ role: "system", content: system }];

  /* المرفقات النصية */
  if (o.files?.length) {
    const blocks = o.files.slice(0, 8).map((f) => `### FILE: ${f.name}\n\`\`\`\n${f.text.slice(0, ATELIER_LIMITS.maxFileText)}\n\`\`\``);
    messages.push({ role: "user", content: `الهدف:\n${goal}\n\nمرفقات (${o.files.length}):\n${blocks.join("\n\n")}` });
    const archive = o.files.find((f) => /\.(zip|7z|rar|tar|gz|xz|bz2|zst|tgz)$/i.test(f.name) && /^[A-Za-z0-9+/=\s]{100,}$/.test(f.text.slice(0, 400)));
    if (archive) {
      emit({ type: "status", ar: `أفكّ الأرشيف المرفق: ${archive.name}` });
      const r = await runTool("archive_read", { base64: archive.text, name: archive.name }, ctx);
      messages.push({ role: "user", content: `[observation archive_read]\n${r.text || r.summary}` });
      trace.push({ n: 0, tool: "archive_read", ok: r.ok, summary: r.summary, ms: r.ms });
    }
  } else {
    messages.push({ role: "user", content: goal });
  }

  const envMs = Math.max(20_000, Math.min(Number(process.env.ATELIER_BUDGET_MS) || ATELIER_LIMITS.budgetMs, ATELIER_LIMITS.maxBudgetMs));
  const budgetEnd = t0 + (o.maxSteps ? budget : envMs);

  let steps = 0;
  let answer = "";
  let model = "";
  let callsWithoutTool = 0;
  const schemas = toolSchemas();

  const plan = degradedPlan(goal, mode);
  emit({ type: "plan", steps: plan.steps, skills });
  emit({ type: "status", ar: `الوضع: ${mode} · البوابة: ${gate} · ${skills.length} مهارة` });

  while (steps < maxSteps && Date.now() < budgetEnd) {
    if (o.signal?.aborted) break;
    steps++;
    emit({ type: "step", n: steps, of: maxSteps });

    const res = await callModel({
      messages,
      tools: schemas,
      maxTokens: 8192,
      temperature: 0.35,
      prefer: o.prefer ?? "quality",
      signal: o.signal,
      timeoutMs: 75_000,
    });

    if (!res.ok) {
      /* فشل كل المزوّدين: لا نتوقف — احتياط حتمي */
      emit({ type: "status", ar: "تعذر الوصول للنموذج — التحول للوضع الحتمي" });
      const det = await deterministicRun(o, emit, ctx, mode);
      det.trace = [...trace, ...det.trace];
      det.ms = Date.now() - t0;
      det.steps = steps + det.steps;
      return det;
    }

    model = `${res.provider}/${res.model}`;
    emit({ type: "model", model });

    /* نداءات أدوات */
    const calls: ToolCall[] = res.toolCalls.length ? res.toolCalls : parseTextToolCalls(res.text).calls;
    if (calls.length) {
      if (res.text.trim()) messages.push({ role: "assistant", content: res.text.slice(0, 2000) });
      for (const c of calls.slice(0, 4)) {
        emit({ type: "tool_start", n: steps, tool: c.name, args: c.args });
        const r = await runTool(c.name, c.args, ctx);
        emit({ type: "tool_end", n: steps, tool: c.name, ok: r.ok, ms: r.ms, summary: r.summary, files: r.files.length });
        for (const f of r.files) emit({ type: "artifact", path: f.path, kind: f.kind, bytes: f.bytes });
        trace.push({ n: steps, tool: c.name, ok: r.ok, summary: r.summary, ms: r.ms });
        messages.push({
          role: "user",
          content: `[OBSERVATION · ${c.name} · ${r.ok ? "ok" : "failed"}]\n${r.text || r.summary}${contextualObservation(ctx.artifacts)}`,
        });
      }
      continue;
    }

    /* رد نصي: هل هو نهائي؟ */
    answer = res.text.trim();
    callsWithoutTool++;
    const wantsMore = /ACT:|```tool|\[TOOL\]/i.test(answer);
    if (wantsMore && callsWithoutTool < 3) {
      messages.push({ role: "assistant", content: answer.slice(0, 6000) });
      messages.push({ role: "user", content: "إن كنت تحتاج أداة فأصدر نداءها الآن بالبروتوكول الصحيح؛ وإلا فقدّم الإجابة النهائية." });
      continue;
    }
    break;
  }

  /* نسخ ملفات من رد النموذج */
  if (answer) {
    const extracted = extractCodeFiles(answer);
    for (const a of extracted) {
      if (ctx.artifacts.length >= ATELIER_LIMITS.maxArtifacts) break;
      if (!ctx.artifacts.some((x) => x.path === a.path && x.content === a.content)) ctx.artifacts.push(a);
    }
    for (const a of extracted) emit({ type: "artifact", path: a.path, kind: a.kind, bytes: a.bytes });
  }

  /* تجميع تسليم إن توجد ملفات ولم يُجمع بعد */
  if (ctx.artifacts.length && !ctx.artifacts.some((a) => a.kind === "zip") && ctx.artifacts.length > 1) {
    const r = await runTool("deploy_bundle", { title: "atelier-delivery" }, ctx);
    if (r.ok) {
      for (const f of r.files) emit({ type: "artifact", path: f.path, kind: f.kind, bytes: f.bytes });
      trace.push({ n: steps, tool: "deploy_bundle", ok: r.ok, summary: r.summary, ms: r.ms });
    }
  }

  if (!answer) {
    const det = await deterministicRun(o, emit, ctx, mode);
    return { ...det, trace: [...trace, ...det.trace], steps: steps + det.steps, ms: Date.now() - t0, artifacts: det.artifacts.length ? det.artifacts : ctx.artifacts };
  }

  const filesLine = ctx.artifacts.length ? `\n\n---\n**الملفات (${ctx.artifacts.length}):**\n${ctx.artifacts.slice(0, 14).map((a) => `- \`${a.path}\``).join("\n")}` : "";
  const finalAnswer = !/##\s*الملفات|الملفات \(/i.test(answer) ? answer + filesLine : answer;

  return {
    answer: finalAnswer, steps, ms: Date.now() - t0, model, artifacts: ctx.artifacts, trace, degraded: false,
  };
}

/* أدوات داخلية يحتاجها الاحتياط الحتمي مباشرة */
export const ATELIER_INTERNAL = { bootstrapPrompt, detectBlueprintKind, KIND_LABEL, buildSystemPrompt };
