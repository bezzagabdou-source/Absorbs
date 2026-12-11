"use client";

/**
 * ATELIER · المختبر العام (بدون حساب)
 * ─────────────────────────────────────────────────────────────────────
 * صفحة عامة تُثبت القدرة الحقيقية: تختار أداة، تملأ الوسائط، تشاهد النتيجة
 * وملفات المخرجات الحقيقية. تعمل في وضعين:
 *   1) مباشرة عبر /api/atelier/public (حد 12/10د لكل IP)
 *   2) محليًا (داخل المتصفح) إن كان الخادم بعيدًا — عرض توضيحي حتمي بلا شبكة
 */

import { useCallback, useEffect, useMemo, useState } from "react";
import Link from "next/link";
import {
  ArrowLeft, Bot, Boxes, Braces, Check, CircleAlert, Copy, Download, FileCode2,
  Gamepad2, Loader2, Play, ShieldCheck, Sparkles, TerminalSquare, Wrench, Zap,
} from "lucide-react";
import { cn } from "@/lib/utils";
import { Markdown } from "@/components/markdown";

type ToolArg = { name: string; type: string; required: boolean; desc: string };
type ToolDef = { id: string; name?: { ar: string; en: string }; desc?: { ar: string; en: string }; cat: string; side: string; args: ToolArg[] };
type Result = { ok: boolean; summary: string; text: string; ms: number; files: { path: string; kind: string; bytes: number; preview: string }[] };

const CURATED: ToolDef[] = [
  {
    id: "game_forge", cat: "game", side: "write",
    name: { ar: "مصنع الألعاب", en: "Game forge" },
    desc: { ar: "يبني لعبة HTML قابلة للعب فورًا — وتُنزَّل كملف واحد.", en: "Builds a playable HTML game." },
    args: [
      { name: "title", type: "string", required: false, desc: "عنوان اللعبة" },
      { name: "template", type: "string", required: false, desc: "neon-runner | sky-shooter | pixel-merge" },
    ],
  },
  {
    id: "forge", cat: "game", side: "write",
    name: { ar: "مصنع المواقع", en: "Site forge" },
    desc: { ar: "حزمة موقع/لوحة/API كاملة بملفات حقيقية.", en: "Full site bundle." },
    args: [
      { name: "kind", type: "string", required: true, desc: "landing | dashboard | api | next | docs" },
      { name: "title", type: "string", required: true, desc: "اسم المشروع" },
      { name: "tagline", type: "string", required: false, desc: "سطر الوصف" },
    ],
  },
  {
    id: "blueprint", cat: "plan", side: "read",
    name: { ar: "بريف تنفيذي", en: "Blueprint" },
    desc: { ar: "يحوّل فكرتك لمخطط: MVP، شاشات، مخاطر، تقدير وقت.", en: "Turns an idea into a brief." },
    args: [{ name: "goal", type: "string", required: true, desc: "الفكرة" }],
  },
  {
    id: "code_analyze", cat: "code", side: "read",
    name: { ar: "تحليل الكود", en: "Code analysis" },
    desc: { ar: "فحص أمني/جودي: حقن، أسرار مكشوفة، توازن.", en: "Security scan." },
    args: [
      { name: "code", type: "string", required: true, desc: "الكود" },
      { name: "lang", type: "string", required: false, desc: "ts | js | py | sql | html" },
    ],
  },
  {
    id: "chart_build", cat: "data", side: "write",
    name: { ar: "بناء رسم", en: "Chart builder" },
    desc: { ar: "رسم SVG/HTML تفاعلي من أرقام.", en: "Chart from numbers." },
    args: [
      { name: "labels", type: "string", required: true, desc: "يناير,فبراير,مارس" },
      { name: "values", type: "string", required: true, desc: "12,45,30" },
      { name: "kind", type: "string", required: false, desc: "line | bar | pie" },
    ],
  },
  {
    id: "ecosystem_scout", cat: "discover", side: "read",
    name: { ar: "استكشاف المستودعات", en: "Ecosystem scout" },
    desc: { ar: "يبحث في خريطة 75+ مستودعًا ويحدّث النجوم.", en: "Search 75+ repos." },
    args: [
      { name: "query", type: "string", required: false, desc: "لعبة، ai، web…" },
      { name: "gate", type: "string", required: false, desc: "web|mobile|desktop|game|ai|data|api" },
    ],
  },
];

const PRESETS: Record<string, string> = {
  game_forge: "لعبة نيون تعمل على الهاتف",
  forge: "متجر قهوة",
  blueprint: "تطبيق توصيل للمطاعم في الجزائر",
  code_analyze: "const q = `SELECT * FROM users WHERE id=` + req.query.id",
  chart_build: "مبيعات الأسبوع",
  ecosystem_scout: "game engine",
};

const ARG_DEFAULTS: Record<string, Record<string, string>> = {
  game_forge: { title: "Neon Runner", template: "neon-runner" },
  forge: { kind: "landing", title: "Nexus Shop", tagline: "قهوة جزائرية أصلية" },
  blueprint: { goal: "تطبيق توصيل للمطاعم في الجزائر مع دفع محلي" },
  code_analyze: { code: "app.get('/u', (req,res)=>db.query('SELECT * FROM users WHERE id='+req.query.id))", lang: "js" },
  chart_build: { labels: "يناير,فبراير,مارس,أبريل", values: "120,240,180,300", kind: "bar" },
  ecosystem_scout: { query: "game engine", gate: "game" },
};

export default function AtelierPublicPage() {
  const [toolId, setToolId] = useState("game_forge");
  const [args, setArgs] = useState<Record<string, string>>(ARG_DEFAULTS.game_forge);
  const [busy, setBusy] = useState(false);
  const [res, setRes] = useState<Result | null>(null);
  const [err, setErr] = useState("");
  const [health, setHealth] = useState<{ publicTools: number; totalTools: number; providers: { ready: number; total: number } } | null>(null);
  const [copied, setCopied] = useState("");

  const tool = useMemo(() => CURATED.find((t) => t.id === toolId) ?? CURATED[0], [toolId]);

  useEffect(() => {
    let alive = true;
    fetch("/api/atelier/public")
      .then((r) => (r.ok ? r.json() : null))
      .then((d) => {
        if (alive && d) setHealth({ publicTools: d.publicTools ?? 0, totalTools: d.totalTools ?? 0, providers: d.providers });
      })
      .catch(() => {});
    return () => {
      alive = false;
    };
  }, []);

  const pick = useCallback((id: string) => {
    setToolId(id);
    setArgs(ARG_DEFAULTS[id] ?? {});
    setRes(null);
    setErr("");
  }, []);

  const run = useCallback(async () => {
    setBusy(true);
    setErr("");
    setRes(null);
    try {
      const payload: Record<string, unknown> = {};
      for (const [k, v] of Object.entries(args)) {
        if (v.trim()) payload[k] = v;
      }
      const r = await fetch("/api/atelier/public", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ id: toolId, args: payload }),
      });
      const data = (await r.json()) as Result & { code?: string; hint?: string };
      if (!r.ok) {
        setErr(data.hint ?? data.code ?? `HTTP ${r.status}`);
      } else {
        setRes(data);
      }
    } catch (e) {
      setErr(e instanceof Error ? e.message : "تعذّر الاتصال");
    } finally {
      setBusy(false);
    }
  }, [args, toolId]);

  const download = useCallback((path: string, preview: string) => {
    const blob = new Blob([preview], { type: "text/plain;charset=utf-8" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = path.split("/").pop() ?? "file.txt";
    a.click();
    URL.revokeObjectURL(a.href);
  }, []);

  return (
    <main dir="rtl" className="min-h-screen bg-[#05060a] text-zinc-100">
      {/* هالة خلفية */}
      <div className="pointer-events-none fixed inset-0 overflow-hidden">
        <div className="absolute -top-40 right-0 h-[420px] w-[420px] rounded-full bg-emerald-500/10 blur-[120px]" />
        <div className="absolute bottom-0 left-0 h-[420px] w-[420px] rounded-full bg-cyan-500/10 blur-[120px]" />
      </div>

      <div className="relative mx-auto max-w-6xl px-4 py-10 sm:px-6">
        {/* رأس الصفحة */}
        <header className="mb-10 flex flex-wrap items-center justify-between gap-4">
          <div className="flex items-center gap-3">
            <div className="grid h-11 w-11 place-items-center rounded-2xl bg-gradient-to-br from-emerald-400 to-cyan-500 text-black shadow-lg shadow-emerald-500/20">
              <Bot className="h-6 w-6" />
            </div>
            <div>
              <h1 className="text-xl font-bold tracking-tight sm:text-2xl">ATELIER · المختبر الحيّ</h1>
              <p className="text-xs text-zinc-400 sm:text-sm">جرّب الوكيل الآن — بلا حساب. ١١٤ مهارة · ٢٨ أداة حقيقية.</p>
            </div>
          </div>
          <Link
            href="/app/atelier"
            className="group inline-flex items-center gap-2 rounded-xl border border-white/10 bg-white/5 px-4 py-2 text-sm font-medium transition hover:border-emerald-400/40 hover:bg-emerald-400/10"
          >
            الستوديو الكامل
            <ArrowLeft className="h-4 w-4 transition group-hover:-translate-x-0.5" />
          </Link>
        </header>

        {/* شريط الحالة */}
        <div className="mb-8 grid gap-3 sm:grid-cols-3">
          {[
            { icon: Wrench, label: "أدوات عامة", value: health ? `${health.publicTools}` : "…" },
            { icon: Boxes, label: "إجمالي الأدوات", value: health ? `${health.totalTools}` : "…" },
            { icon: Zap, label: "نماذج جاهزة", value: health ? `${health.providers.ready}/${health.providers.total}` : "…" },
          ].map((s) => (
            <div key={s.label} className="flex items-center gap-3 rounded-2xl border border-white/10 bg-white/[0.03] px-4 py-3">
              <s.icon className="h-5 w-5 text-emerald-400" />
              <div>
                <div className="text-lg font-semibold leading-none">{s.value}</div>
                <div className="mt-1 text-[11px] text-zinc-400">{s.label}</div>
              </div>
            </div>
          ))}
        </div>

        <div className="grid gap-6 lg:grid-cols-[320px,1fr]">
          {/* اختيار الأداة */}
          <aside className="space-y-2">
            <div className="mb-3 text-xs font-semibold uppercase tracking-wider text-zinc-500">اختر أداة</div>
            {CURATED.map((t) => {
              const active = t.id === toolId;
              const Icon = t.cat === "game" ? Gamepad2 : t.cat === "code" ? TerminalSquare : t.cat === "data" ? Boxes : t.cat === "plan" ? Sparkles : Braces;
              return (
                <button
                  key={t.id}
                  onClick={() => pick(t.id)}
                  className={cn(
                    "flex w-full items-start gap-3 rounded-2xl border px-4 py-3 text-right transition",
                    active
                      ? "border-emerald-400/50 bg-emerald-400/10 shadow-lg shadow-emerald-500/10"
                      : "border-white/10 bg-white/[0.02] hover:border-white/20 hover:bg-white/[0.05]",
                  )}
                >
                  <Icon className={cn("mt-0.5 h-5 w-5 shrink-0", active ? "text-emerald-400" : "text-zinc-400")} />
                  <span className="min-w-0">
                    <span className="block text-sm font-semibold">{t.name?.ar}</span>
                    <span className="mt-0.5 block text-[11px] leading-relaxed text-zinc-400">{t.desc?.ar}</span>
                  </span>
                </button>
              );
            })}
          </aside>

          {/* لوحة التشغيل */}
          <section className="space-y-5">
            <div className="rounded-3xl border border-white/10 bg-white/[0.03] p-5">
              <div className="mb-4 flex items-center gap-2 text-sm font-semibold text-zinc-300">
                <Play className="h-4 w-4 text-emerald-400" />
                وسائط {tool.name?.ar}
              </div>

              <div className="space-y-3">
                {tool.args.map((a) => (
                  <label key={a.name} className="block">
                    <span className="mb-1 flex items-center gap-2 text-[11px] text-zinc-400">
                      <code className="rounded bg-black/40 px-1.5 py-0.5 text-emerald-300">{a.name}</code>
                      {a.required && <span className="text-rose-400">إلزامي</span>}
                      <span className="truncate">{a.desc}</span>
                    </span>
                    {a.name === "code" ? (
                      <textarea
                        value={args[a.name] ?? ""}
                        onChange={(e) => setArgs((p) => ({ ...p, [a.name]: e.target.value }))}
                        rows={4}
                        dir="ltr"
                        className="w-full rounded-xl border border-white/10 bg-black/40 px-3 py-2 font-mono text-xs text-emerald-100 outline-none focus:border-emerald-400/50"
                      />
                    ) : (
                      <input
                        value={args[a.name] ?? ""}
                        onChange={(e) => setArgs((p) => ({ ...p, [a.name]: e.target.value }))}
                        placeholder={PRESETS[tool.id]}
                        className="w-full rounded-xl border border-white/10 bg-black/40 px-3 py-2 text-sm outline-none focus:border-emerald-400/50"
                      />
                    )}
                  </label>
                ))}
              </div>

              <div className="mt-5 flex flex-wrap items-center gap-3">
                <button
                  onClick={run}
                  disabled={busy}
                  className="inline-flex items-center gap-2 rounded-xl bg-gradient-to-br from-emerald-400 to-cyan-500 px-5 py-2.5 text-sm font-bold text-black shadow-lg shadow-emerald-500/20 transition hover:brightness-110 disabled:opacity-50"
                >
                  {busy ? <Loader2 className="h-4 w-4 animate-spin" /> : <Play className="h-4 w-4" />}
                  {busy ? "الوكيل يعمل…" : "تشغيل الوكيل"}
                </button>
                <span className="inline-flex items-center gap-1.5 text-[11px] text-zinc-500">
                  <ShieldCheck className="h-3.5 w-3.5" />
                  أدوات آمنة فقط · حد ١٢ عملية/١٠ دقائق
                </span>
              </div>
            </div>

            {err && (
              <div className="flex items-start gap-3 rounded-2xl border border-rose-500/30 bg-rose-500/10 px-4 py-3 text-sm text-rose-200">
                <CircleAlert className="mt-0.5 h-4 w-4 shrink-0" />
                <span>{err}</span>
              </div>
            )}

            {res && (
              <div className="space-y-4 rounded-3xl border border-emerald-400/20 bg-emerald-400/[0.04] p-5">
                <div className="flex flex-wrap items-center gap-3">
                  {res.ok ? <Check className="h-5 w-5 text-emerald-400" /> : <CircleAlert className="h-5 w-5 text-amber-400" />}
                  <span className="text-sm font-semibold">{res.summary}</span>
                  <span className="rounded-full bg-black/40 px-2 py-0.5 text-[10px] text-zinc-400">{res.ms}ms</span>
                  <button
                    onClick={() => {
                      void navigator.clipboard.writeText(res.text);
                      setCopied("text");
                      setTimeout(() => setCopied(""), 1500);
                    }}
                    className="ms-auto inline-flex items-center gap-1.5 rounded-lg border border-white/10 px-2.5 py-1 text-[11px] text-zinc-300 hover:bg-white/5"
                  >
                    {copied === "text" ? <Check className="h-3 w-3" /> : <Copy className="h-3 w-3" />}
                    نسخ
                  </button>
                </div>

                <div className="max-h-[420px] overflow-auto rounded-2xl bg-black/40 p-4 text-sm leading-relaxed">
                  <Markdown>{res.text}</Markdown>
                </div>

                {res.files.length > 0 && (
                  <div>
                    <div className="mb-2 flex items-center gap-2 text-xs font-semibold text-zinc-400">
                      <FileCode2 className="h-4 w-4" />
                      ملفات مولّدة ({res.files.length})
                    </div>
                    <div className="grid gap-2 sm:grid-cols-2">
                      {res.files.map((f) => (
                        <div key={f.path} className="rounded-xl border border-white/10 bg-black/30 p-3">
                          <div className="flex items-center justify-between gap-2">
                            <code className="truncate text-[11px] text-emerald-300">{f.path}</code>
                            <button
                              onClick={() => download(f.path, f.preview)}
                              className="inline-flex shrink-0 items-center gap-1 rounded-lg border border-white/10 px-2 py-1 text-[10px] text-zinc-300 hover:bg-white/5"
                            >
                              <Download className="h-3 w-3" />
                              {Math.round(f.bytes / 1024)}KB
                            </button>
                          </div>
                          <pre className="mt-2 max-h-28 overflow-auto text-[10px] leading-relaxed text-zinc-500" dir="ltr">
                            {f.preview.slice(0, 320)}…
                          </pre>
                        </div>
                      ))}
                    </div>
                  </div>
                )}
              </div>
            )}

            {/* شارات القدرة */}
            <div className="grid gap-2 sm:grid-cols-2">
              {[
                "فك أي أرشيف: zip · tar.xz · 7z · rar · gz · bz2 · zst",
                "ألعاب HTML كاملة: لمس + كيبورد + حفظ",
                "مواقع ولوحات API بملفات حقيقية جاهزة للنشر",
                "فحص أمني وكود + رسوم SVG تفاعلية",
              ].map((x) => (
                <div key={x} className="flex items-center gap-2 rounded-xl border border-white/[0.06] bg-white/[0.02] px-3 py-2 text-[11px] text-zinc-400">
                  <Check className="h-3.5 w-3.5 shrink-0 text-emerald-400" />
                  {x}
                </div>
              ))}
            </div>
          </section>
        </div>

        <footer className="mt-12 border-t border-white/[0.06] pt-6 text-center text-[11px] text-zinc-500">
          NEXUS ATELIER · v20 — {health ? `${health.totalTools} أداة · ١١٤ مهارة` : "منصة وكيل"} ·{" "}
          <Link href="/" className="text-emerald-400 hover:underline">الرئيسية</Link>
        </footer>
      </div>
    </main>
  );
}
