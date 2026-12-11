"use client";

/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  ATELIER STUDIO — الواجهة الكاملة للوكيل
 * ═══════════════════════════════════════════════════════════════════════════
 *  المشروع | المحادثة | المهارات | الأدوات | المستودعات | الملفات
 */

import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import { motion, AnimatePresence } from "framer-motion";
import {
  Archive, ArrowUp, Bot, Boxes, Braces, Check, ChevronLeft, CircleAlert, Download,
  FileCode2, FolderOpen, Gamepad2, GitBranch, Globe2, GraduationCap, Loader2, Play,
  Search, Send, Sparkles, Square, TerminalSquare, Wand2, Wrench, X, Zap,
} from "lucide-react";
import { useAuth } from "@/lib/auth-context";
import { Markdown } from "@/components/markdown";
import { cn } from "@/lib/utils";
import { humanBytes, type AtelierEvent, type RunMode } from "@/lib/atelier/types";
import { SKILL_CATEGORIES, SKILLS } from "@/lib/atelier/skills-data";
import {
  buildBlueprintApi, downloadBase64Zip, downloadText, fetchCatalog, fetchEcosystem,
  runToolOnce, streamAtelier, uploadToAtelier, type Catalog,
} from "@/lib/atelier/client";
import { applyEvent, TraceView, type TraceLine } from "./trace";

/* ─────────────────────────── بيانات ثابتة ─────────────────────────── */

const MODES: { id: RunMode; ar: string; icon: typeof Wand2; hint: string }[] = [
  { id: "auto", ar: "تلقائي", icon: Wand2, hint: "الوكيل يقرر" },
  { id: "research", ar: "بحث", icon: Search, hint: "مصادر وتقارير" },
  { id: "build", ar: "بناء", icon: Braces, hint: "موقع/تطبيق" },
  { id: "game", ar: "لعبة", icon: Gamepad2, hint: "لعبة قابلة للعب" },
  { id: "code", ar: "كود", icon: TerminalSquare, hint: "كتابة وفحص" },
  { id: "data", ar: "بيانات", icon: Boxes, hint: "تحليل ورسوم" },
  { id: "archive", ar: "أرشيف", icon: Archive, hint: "فك وتحليل ملفات" },
  { id: "chat", ar: "سريع", icon: Zap, hint: "إجابة مباشرة" },
];

const IDEAS: { icon: typeof Wand2; text: string; mode: RunMode }[] = [
  { icon: Gamepad2, text: "اصنع لعبة 3D بسيطة بثلاثة أقسام قابلة للعب", mode: "game" },
  { icon: Braces, text: "ابنِ صفحة هبوط لمتجر قهوة جزائري مع أسعار", mode: "build" },
  { icon: Globe2, text: "قارن أفضل 5 مكتبات ألعاب ويب مفتوحة المصدر", mode: "research" },
  { icon: TerminalSquare, text: "راجع هذا الكود وأصلح المشاكل الأمنية", mode: "code" },
  { icon: Archive, text: "حلّل أرشيف مشروع من خلال فكّه وشرح بنيته", mode: "archive" },
  { icon: GraduationCap, text: "اشرح لي كيف يعمل RAG وابنِ نموذجًا مصغرًا", mode: "auto" },
  { icon: Sparkles, text: "اصنع لوحة تحكم لبيانات مبيعاتي اليومية", mode: "build" },
  { icon: Search, text: "ابحث عن أحدث نماذج مفتوحة المصدر 2026", mode: "research" },
];

type ToolRun = { name: string; state: "run" | "ok" | "fail"; summary?: string; ms?: number; fileList?: { path: string; bytes: number; preview: string; kind: string }[] };

/* ═══════════════════════════════════════════════════════════════════════════
 *  الشجرة الرئيسية
 * ═══════════════════════════════════════════════════════════════════════════ */

type Tab = "project" | "chat" | "skills" | "tools" | "ecosystem" | "files";

export function AtelierStudio() {
  const { user, loading } = useAuth();
  const [tab, setTab] = useState<Tab>("project");
  const [catalog, setCatalog] = useState<Catalog | null>(null);
  const [selectedSkills, setSelectedSkills] = useState<string[]>([]);
  const [evidence, setEvidence] = useState<Record<string, { docs: number; code: number; tree: number }>>({
    game: { docs: 2, code: 3, tree: 1 }, web: { docs: 2, code: 3, tree: 1 },
  });
  const [mode, setMode] = useState<RunMode>("auto");
  const [goal, setGoal] = useState("");
  const [busy, setBusy] = useState(false);
  const abort = useRef<AbortController | null>(null);

  const [lines, setLines] = useState<TraceLine[]>([]);
  const [answer, setAnswer] = useState("");
  const [artifacts, setArtifacts] = useState<{ path: string; kind: string; bytes: number; b64?: string; content?: string }[]>([]);
  const [finalMeta, setFinalMeta] = useState<{ steps: number; ms: number; model: string; degraded?: boolean } | null>(null);
  const [toolRuns, setToolRuns] = useState<ToolRun[]>([]);

  const token = useRef<string | null>(null);

  useEffect(() => {
    fetchCatalog().then((c) => {
      setCatalog(c);
      if (c) setSelectedSkills(c.skills.filter((s) => s.level >= 5).slice(0, 8).map((s) => s.id));
    });
  }, []);

  useEffect(() => {
    if (!user) return;
    let alive = true;
    user.getIdToken().then((t) => {
      if (alive) token.current = t;
    });
    return () => {
      alive = false;
    };
  }, [user]);

  const getToken = useCallback(async () => {
    if (!user) return "";
    const t = await user.getIdToken();
    token.current = t;
    return t;
  }, [user]);

  /* ─────────────── التشغيل ─────────────── */
  const run = useCallback(async () => {
    const g = goal.trim();
    if (!g || busy) return;
    const tk = await getToken();
    if (!tk) return;
    setBusy(true);
    setAnswer("");
    setArtifacts([]);
    setFinalMeta(null);
    setLines([]);
    setToolRuns([]);
    setTab("chat");
    const ctl = new AbortController();
    abort.current = ctl;
    const runTools: ToolRun[] = [];
    await streamAtelier({
      goal: g, mode, skills: selectedSkills, token: tk, signal: ctl.signal,
      onEvent: (e: AtelierEvent) => {
        setLines((prev) => applyEvent(prev, e));
        if (e.type === "tool_start") {
          runTools.push({ name: e.tool, state: "run" });
          setToolRuns([...runTools]);
        }
        if (e.type === "tool_end") {
          const i = runTools.findIndex((t) => t.name === e.tool && t.state === "run");
          const row: ToolRun = { name: e.tool, state: e.ok ? "ok" : "fail", summary: e.summary, ms: e.ms };
          if (i >= 0) runTools[i] = row;
          else runTools.push(row);
          setToolRuns([...runTools]);
        }
        if (e.type === "final") {
          setAnswer(e.answer);
          setFinalMeta({ steps: e.steps, ms: e.ms, model: e.model, degraded: e.degraded });
        }
      },
    });
    setBusy(false);
    abort.current = null;
  }, [goal, busy, mode, selectedSkills, getToken]);

  const stop = () => {
    abort.current?.abort();
    setBusy(false);
  };

  const projectReady = goal.trim().length >= 3;

  /* ─────────────── العرض ─────────────── */

  if (loading) {
    return (
      <div className="grid min-h-[60vh] place-items-center">
        <Loader2 className="size-8 animate-spin text-brand-400" />
      </div>
    );
  }

  return (
    <div dir="rtl" className="mx-auto flex w-full max-w-7xl flex-col gap-5 px-3 pb-24 pt-5 md:px-6">
      {/* رأس */}
      <header className="flex flex-wrap items-center gap-3">
        <div className="flex items-center gap-3">
          <span className="grid size-11 place-items-center rounded-2xl bg-gradient-to-br from-brand-500 to-gold-500 shadow-lg shadow-brand-500/30">
            <Bot className="size-6 text-black" />
          </span>
          <div>
            <h1 className="text-xl font-black tracking-tight md:text-2xl">
              ATELIER <span className="text-brand-400">·</span> الوكيل الخارق
            </h1>
            <p className="text-[12px] text-slate-500">
              {catalog ? `${catalog.counts.tools} أداة حية · ${catalog.counts.skills} مهارة · ${catalog.ecosystem.repos} مستودعًا مرجعيًا · ${catalog.counts.providers}/${catalog.counts.providersTotal} مزوّد` : "…"}
            </p>
          </div>
        </div>
        <div className="ms-auto flex flex-wrap items-center gap-2">
          {catalog && (
            <span className={cn("rounded-full px-3 py-1 text-[11px] font-bold", catalog.counts.providers > 0 ? "bg-emerald-500/15 text-emerald-300" : "bg-gold-500/15 text-gold-300")}>
              {catalog.counts.providers > 0 ? "العقل مفعّل" : "وضع حتمي — أضف مفتاح نموذج"}
            </span>
          )}
        </div>
      </header>

      {/* تبويبات */}
      <nav className="flex flex-wrap gap-1.5 rounded-2xl border border-white/10 bg-white/[0.03] p-1.5">
        {([
          ["project", "المشروع", Wand2],
          ["chat", "المحادثة", Send],
          ["skills", `المهارات ${catalog ? `(${catalog.counts.skills})` : ""}`, GraduationCap],
          ["tools", `الأدوات ${catalog ? `(${catalog.counts.tools})` : ""}`, Wrench],
          ["ecosystem", "المستودعات", GitBranch],
          ["files", "الملفات", FolderOpen],
        ] as [Tab, string, typeof Wand2][]).map(([id, label, Icon]) => (
          <button
            key={id}
            onClick={() => setTab(id)}
            className={cn(
              "flex items-center gap-1.5 rounded-xl px-3 py-2 text-[13px] font-bold transition",
              tab === id ? "bg-brand-500 text-black shadow-lg shadow-brand-500/25" : "text-slate-400 hover:bg-white/5 hover:text-slate-200",
            )}
          >
            <Icon className="size-4" />
            {label}
            {id === "files" && artifacts.length > 0 && (
              <span className="rounded-full bg-gold-400 px-1.5 text-[10px] font-black text-black">{artifacts.length}</span>
            )}
          </button>
        ))}
      </nav>

      <AnimatePresence mode="wait">
        <motion.div key={tab} initial={{ opacity: 0, y: 8 }} animate={{ opacity: 1, y: 0 }} exit={{ opacity: 0, y: -6 }} transition={{ duration: 0.18 }}>
          {tab === "project" && (
            <ProjectPanel
              mode={mode} setMode={setMode}
              goal={goal} setGoal={setGoal}
              selectedSkills={selectedSkills}
              onToggleSkill={(id) => setSelectedSkills((s) => (s.includes(id) ? s.filter((x) => x !== id) : [...s, id].slice(0, 20)))}
              onRun={run} busy={busy} onStop={stop} ready={projectReady}
              evidence={evidence} setEvidence={setEvidence}
              onChip={(t, m) => { setGoal(t); setMode(m); }}
              skills={catalog?.skills ?? []}
              skillCats={catalog?.skillCats ?? []}
              onBlueprint={async () => {
                const tk = await getToken();
                const r = await buildBlueprintApi(goal, undefined, tk);
                if (r) {
                  setAnswer(r.markdown);
                  setArtifacts([{ path: "blueprint.md", kind: "md", bytes: r.markdown.length, content: r.markdown }]);
                  setTab("chat");
                }
              }}
            />
          )}

          {tab === "chat" && (
            <div className="grid gap-4 lg:grid-cols-[1fr_340px]">
              <section className="min-w-0 space-y-4">
                <TraceView lines={lines} busy={busy} />
                {(answer || finalMeta) && (
                  <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-4 md:p-5">
                    {finalMeta && (
                      <div className="mb-3 flex flex-wrap items-center gap-2 text-[11px] text-slate-500">
                        <span className="rounded-full bg-white/5 px-2 py-0.5 font-mono">{finalMeta.model || "?"}</span>
                        <span>{finalMeta.steps} خطوة</span>
                        <span>{(finalMeta.ms / 1000).toFixed(1)}s</span>
                        {finalMeta.degraded && <span className="rounded-full bg-gold-500/15 px-2 py-0.5 font-bold text-gold-300">وضع حتمي</span>}
                        <button onClick={() => downloadText("atelier-answer.md", answer, "text/markdown")} className="ms-auto flex items-center gap-1 text-slate-400 hover:text-white">
                          <Download className="size-3.5" /> تنزيل
                        </button>
                      </div>
                    )}
                    <div className="prose-nx max-w-none">
                      <Markdown>{answer}</Markdown>
                    </div>
                  </div>
                )}
                {!busy && !answer && !lines.length && (
                  <EmptyChat onIdea={(t, m) => { setGoal(t); setMode(m); setTab("project"); }} />
                )}
                {busy && (
                  <button onClick={stop} className="flex items-center gap-1.5 rounded-xl border border-rose-500/30 bg-rose-500/10 px-3 py-2 text-[13px] font-bold text-rose-300">
                    <Square className="size-3.5" /> إيقاف
                  </button>
                )}
                <div className="flex items-center gap-2">
                  <input
                    value={goal} onChange={(e) => setGoal(e.target.value)}
                    onKeyDown={(e) => { if (e.key === "Enter") run(); }}
                    placeholder="أضف متابعة… (هدف جديد)"
                    className="min-h-11 flex-1 rounded-xl border border-white/10 bg-black/30 px-4 text-[14px] text-slate-100 outline-none placeholder:text-slate-600 focus:border-brand-400/60"
                  />
                  <button onClick={run} disabled={busy || !goal.trim()} className="grid size-11 place-items-center rounded-xl bg-brand-500 text-black disabled:opacity-40">
                    <ArrowUp className="size-5" />
                  </button>
                </div>
              </section>

              <aside className="space-y-3">
                <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-3">
                  <h3 className="mb-2 flex items-center gap-1.5 text-[13px] font-black text-slate-200"><Wrench className="size-4 text-brand-400" /> الأدوات المُنفَّذة</h3>
                  {toolRuns.length === 0 ? <p className="text-[12px] text-slate-500">لا شيء بعد</p> : (
                    <ul className="space-y-1.5">
                      {toolRuns.map((t, i) => (
                        <li key={i} className="flex items-start gap-2 text-[12px]">
                          {t.state === "run" ? <Loader2 className="mt-0.5 size-3 animate-spin text-brand-400" /> : t.state === "ok" ? <Check className="mt-0.5 size-3 text-emerald-400" /> : <X className="mt-0.5 size-3 text-rose-400" />}
                          <div className="min-w-0">
                            <div className="font-mono text-brand-300">{t.name}</div>
                            {t.summary && <div className="truncate text-slate-500">{t.summary}</div>}
                          </div>
                        </li>
                      ))}
                    </ul>
                  )}
                </div>
                <ArtifactsCard artifacts={artifacts} onUse={(a) => setArtifacts((x) => x)} />
              </aside>
            </div>
          )}

          {tab === "skills" && catalog && (
            <SkillsPanel key="skills-panel"
              catalog={catalog}
              selected={selectedSkills}
              toggle={(id) => setSelectedSkills((s) => (s.includes(id) ? s.filter((x) => x !== id) : [...s, id].slice(0, 20)))}
              onRunWith={() => setTab("project")}
            />
          )}

          {tab === "tools" && catalog && <ToolsPanel catalog={catalog} getToken={getToken} />}
          {tab === "ecosystem" && <EcosystemPanel />}
          {tab === "files" && (
            <div className="space-y-4">
              <UploadPanel getToken={getToken} onCorpus={(text, name) => {
                setGoal((g) => (g ? g : `حلّل الملف المرفق: ${name}`));
                setAnswer((a) => a + `\n\n### محتوى ${name}\n` + text.slice(0, 4000));
              }} />
              <ArtifactsCard artifacts={artifacts} onUse={() => {}} wide />
            </div>
          )}
        </motion.div>
      </AnimatePresence>
    </div>
  );
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Project Panel
 * ═══════════════════════════════════════════════════════════════════════════ */

function ProjectPanel(p: {
  mode: RunMode; setMode: (m: RunMode) => void;
  goal: string; setGoal: (g: string) => void;
  selectedSkills: string[];
  onToggleSkill: (id: string) => void;
  onRun: () => void; busy: boolean; onStop: () => void; ready: boolean;
  evidence: Record<string, { docs: number; code: number; tree: number }>;
  setEvidence: (f: (e: Record<string, { docs: number; code: number; tree: number }>) => Record<string, { docs: number; code: number; tree: number }>) => void;
  onChip: (t: string, m: RunMode) => void;
  skills: Catalog["skills"];
  skillCats: Catalog["skillCats"];
  onBlueprint: () => void;
}) {
  const [cat, setCat] = useState("all");
  const [showAllSkills, setShowAllSkills] = useState(false);
  const ev = p.evidence[p.mode] ?? { docs: 0, code: 0, tree: 0 };
  const filtered = p.skills.filter((s) => cat === "all" || s.cat === cat);
  const visible = showAllSkills ? filtered : filtered.slice(0, 14);

  return (
    <div className="grid gap-4 lg:grid-cols-[1fr_320px]">
      <section className="space-y-4">
        {/* الهدف */}
        <div className="rounded-3xl border border-white/10 bg-gradient-to-b from-white/[0.05] to-transparent p-4 md:p-6">
          <label className="mb-2 block text-[13px] font-bold text-slate-300">هدف المشروع</label>
          <textarea
            value={p.goal}
            onChange={(e) => p.setGoal(e.target.value)}
            rows={4}
            placeholder="مثال: ابنِ متجر قهوة جزائري بواجهة عربية داكنة، صفحة منتجات، وسلة دفع تجريبية — ثم اختبره."
            className="w-full resize-y rounded-2xl border border-white/10 bg-black/30 p-4 text-[15px] leading-7 text-slate-100 outline-none placeholder:text-slate-600 focus:border-brand-400/60"
          />
          <div className="mt-3 flex flex-wrap gap-1.5">
            {IDEAS.map((i, idx) => (
              <button key={idx} onClick={() => p.onChip(i.text, i.mode)} className="flex items-center gap-1.5 rounded-full border border-white/10 bg-white/[0.03] px-3 py-1.5 text-[11px] text-slate-400 transition hover:border-brand-400/40 hover:text-slate-200">
                <i.icon className="size-3" /> {i.text.slice(0, 42)}{i.text.length > 42 ? "…" : ""}
              </button>
            ))}
          </div>
        </div>

        {/* الأوضاع */}
        <div>
          <h3 className="mb-2 text-[13px] font-bold text-slate-300">وضع التشغيل</h3>
          <div className="flex flex-wrap gap-1.5">
            {MODES.map((m) => (
              <button
                key={m.id}
                onClick={() => p.setMode(m.id)}
                className={cn(
                  "flex items-center gap-1.5 rounded-xl border px-3 py-2 text-[12px] font-bold transition",
                  p.mode === m.id ? "border-brand-400/60 bg-brand-500/15 text-brand-200" : "border-white/10 bg-white/[0.03] text-slate-400 hover:text-slate-200",
                )}
                title={m.hint}
              >
                <m.icon className="size-3.5" /> {m.ar}
              </button>
            ))}
          </div>
        </div>

        {/* المهارات */}
        <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-3">
          <div className="mb-2 flex flex-wrap items-center gap-2">
            <h3 className="flex items-center gap-1.5 text-[13px] font-black text-slate-200"><GraduationCap className="size-4 text-gold-400" /> المهارات ({p.selectedSkills.length} مختارة)</h3>
            <button onClick={() => setShowAllSkills((s) => !s)} className="ms-auto text-[11px] font-bold text-brand-300 hover:text-brand-200">
              {showAllSkills ? "أقل" : `كل المهارات (${p.skills.length})`}
            </button>
          </div>
          <div className="mb-2 flex flex-wrap gap-1">
            <Chip active={cat === "all"} onClick={() => setCat("all")}>الكل</Chip>
            {p.skillCats.map((c) => <Chip key={c.id} active={cat === c.id} onClick={() => setCat(c.id)}>{c.emoji} {c.name}</Chip>)}
          </div>
          <div className="grid grid-cols-1 gap-1 sm:grid-cols-2">
            {visible.map((s) => {
              const on = p.selectedSkills.includes(s.id);
              return (
                <button
                  key={s.id}
                  onClick={() => p.onToggleSkill(s.id)}
                  className={cn(
                    "flex items-start gap-2 rounded-xl border p-2 text-start transition",
                    on ? "border-gold-400/40 bg-gold-500/10" : "border-white/5 bg-black/20 hover:border-white/15",
                  )}
                  title={`${s.does}\nبوابة: ${s.gate}${s.repo ? `\n${s.repo}` : ""}`}
                >
                  <span className={cn("mt-0.5 grid size-4 shrink-0 place-items-center rounded border", on ? "border-gold-400 bg-gold-400 text-black" : "border-white/20")}>
                    {on && <Check className="size-3" />}
                  </span>
                  <span className="min-w-0">
                    <span className="block truncate text-[11.5px] font-bold text-slate-200">{s.name}</span>
                    <span className="block truncate text-[10px] text-slate-500">{s.does}</span>
                  </span>
                </button>
              );
            })}
          </div>
        </div>

        {/* التشغيل */}
        <div className="flex flex-wrap items-center gap-2">
          <button
            onClick={p.onRun}
            disabled={p.busy || !p.ready}
            className="flex min-h-12 flex-1 items-center justify-center gap-2 rounded-2xl bg-gradient-to-l from-gold-500 to-brand-500 text-[15px] font-black text-black shadow-xl shadow-brand-500/25 transition hover:brightness-110 disabled:opacity-40"
          >
            {p.busy ? <Loader2 className="size-5 animate-spin" /> : <Play className="size-5" />}
            {p.busy ? "الوكيل يعمل…" : "شغّل الوكيل"}
          </button>
          <button onClick={p.onBlueprint} disabled={!p.ready} className="flex min-h-12 items-center gap-2 rounded-2xl border border-white/15 px-4 text-[13px] font-bold text-slate-300 hover:bg-white/5 disabled:opacity-40">
            <FileCode2 className="size-4" /> بريف فقط
          </button>
          {p.busy && (
            <button onClick={p.onStop} className="flex min-h-12 items-center gap-2 rounded-2xl border border-rose-500/30 bg-rose-500/10 px-4 text-[13px] font-bold text-rose-300">
              <Square className="size-4" /> إيقاف
            </button>
          )}
        </div>
      </section>

      {/* الدليل + التقييم */}
      <aside className="space-y-3">
        <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-3">
          <h3 className="mb-2 flex items-center gap-1.5 text-[13px] font-black text-slate-200"><Sparkles className="size-4 text-aqua-300" /> دليل الجودة</h3>
          {[["docs", "مصادر مقروءة"], ["code", "ملفات كود"], ["tree", "بنية مشروع"]].map(([k, label]) => (
            <label key={k} className="flex items-center gap-2 py-1 text-[12px] text-slate-400">
              <input
                type="checkbox"
                checked={(ev as unknown as Record<string, number>)[k] > 0}
                onChange={(e) => p.setEvidence((all) => ({ ...all, [p.mode]: { ...ev, [k]: e.target.checked ? Math.max(1, (ev as unknown as Record<string, number>)[k]) : 0 } }))}
                className="size-3.5 accent-[#d97757]"
              />
              {label}
            </label>
          ))}
          <div className="mt-2 h-1.5 overflow-hidden rounded-full bg-white/10">
            <div className="h-full rounded-full bg-gradient-to-l from-gold-400 to-brand-400 transition-all" style={{ width: `${(Object.values(ev).filter((v) => v > 0).length / 3) * 100}%` }} />
          </div>
        </div>
        <div className="rounded-2xl border border-white/10 bg-gradient-to-b from-gold-500/10 to-transparent p-3">
          <h3 className="mb-1 text-[13px] font-black text-gold-300">قدرات ATELIER</h3>
          <ul className="space-y-1 text-[11.5px] leading-5 text-slate-400">
            <li>🔎 بحث ويب حي + قراءة صفحات حقيقية</li>
            <li>🧩 114 مهارة ببوابات جودة</li>
            <li>🎮 ألعاب HTML تعمل فورًا</li>
            <li>📦 فك أرشيف حتى 300MB (zip/7z/rar/tar/xz…)</li>
            <li>🌍 75 مستودعًا مرجعيًا مع نجوم حية</li>
            <li>🛡️ فحص أمني + اختبار دخان + حزمة تسليم</li>
          </ul>
        </div>
      </aside>
    </div>
  );
}

function Chip({ active, onClick, children }: { active: boolean; onClick: () => void; children: React.ReactNode }) {
  return (
    <button onClick={onClick} className={cn("rounded-full px-2.5 py-1 text-[10.5px] font-bold transition", active ? "bg-brand-500 text-black" : "bg-white/5 text-slate-400 hover:text-slate-200")}>
      {children}
    </button>
  );
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Chat empty state + artifacts
 * ═══════════════════════════════════════════════════════════════════════════ */

function EmptyChat({ onIdea }: { onIdea: (t: string, m: RunMode) => void }) {
  return (
    <div className="rounded-3xl border border-dashed border-white/10 bg-white/[0.02] p-8 text-center">
      <Bot className="mx-auto mb-3 size-10 text-brand-400/60" />
      <h3 className="text-lg font-black text-slate-200">الوكيل جاهز</h3>
      <p className="mx-auto mt-1 max-w-md text-[13px] leading-6 text-slate-500">
        اشرح ما تريد — سيخطّط، يبحث في الويب والمستودعات، يبني ملفات حقيقية، يفحصها، ويعطيك حزمة جاهزة.
      </p>
      <div className="mx-auto mt-4 grid max-w-xl grid-cols-1 gap-1.5 sm:grid-cols-2">
        {IDEAS.slice(0, 4).map((i, idx) => (
          <button key={idx} onClick={() => onIdea(i.text, i.mode)} className="flex items-center gap-2 rounded-xl border border-white/10 bg-black/20 p-2.5 text-start text-[11.5px] text-slate-400 hover:border-brand-400/40 hover:text-slate-200">
            <i.icon className="size-3.5 shrink-0 text-brand-400" />
            <span className="truncate">{i.text}</span>
          </button>
        ))}
      </div>
    </div>
  );
}

function ArtifactsCard({ artifacts, onUse, wide }: { artifacts: { path: string; kind: string; bytes: number; b64?: string; content?: string }[]; onUse: (a: unknown) => void; wide?: boolean }) {
  void onUse;
  if (!artifacts.length) {
    return (
      <div className="rounded-2xl border border-dashed border-white/10 p-4 text-center text-[12px] text-slate-500">
        <FolderOpen className="mx-auto mb-1.5 size-6 opacity-40" />
        الملفات المُولّدة ستظهر هنا
      </div>
    );
  }
  return (
    <div className={cn("rounded-2xl border border-white/10 bg-white/[0.03] p-3", wide && "max-w-3xl")}>
      <h3 className="mb-2 flex items-center gap-1.5 text-[13px] font-black text-slate-200">
        <FolderOpen className="size-4 text-gold-400" /> المخرجات ({artifacts.length})
      </h3>
      <ul className="space-y-1.5">
        {artifacts.map((a, i) => (
          <li key={i} className="flex items-center gap-2 rounded-xl bg-black/20 p-2">
            <span className="grid size-7 shrink-0 place-items-center rounded-lg bg-white/5 text-[10px] font-black uppercase text-slate-400">{a.kind}</span>
            <div className="min-w-0 flex-1">
              <div className="truncate font-mono text-[11px] text-slate-300">{a.path}</div>
              <div className="text-[10px] text-slate-500">{humanBytes(a.bytes)}</div>
            </div>
            {(a.content || a.b64) && (
              <button
                onClick={() => {
                  if (a.kind === "zip" && a.b64) downloadBase64Zip(a.path, a.b64);
                  else if (a.content) downloadText(a.path.split("/").pop() ?? "file.txt", a.content, "text/plain;charset=utf-8");
                }}
                className="grid size-7 place-items-center rounded-lg bg-white/5 text-slate-400 hover:text-white"
                title="تنزيل"
              >
                <Download className="size-3.5" />
              </button>
            )}
          </li>
        ))}
      </ul>
      {artifacts.some((a) => a.kind === "html" && a.content) && (
        <details className="mt-2">
          <summary className="cursor-pointer text-[11px] font-bold text-brand-300">معاينة HTML</summary>
          <div className="mt-2 overflow-hidden rounded-xl border border-white/10">
            <iframe
              title="preview"
              srcDoc={artifacts.find((a) => a.kind === "html" && a.content)?.content ?? ""}
              className="h-64 w-full bg-white"
              sandbox="allow-scripts"
            />
          </div>
        </details>
      )}
    </div>
  );
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Skills Panel
 * ═══════════════════════════════════════════════════════════════════════════ */

function SkillsPanel(p: { catalog: Catalog; selected: string[]; toggle: (id: string) => void; onRunWith: () => void }) {
  const [q, setQ] = useState("");
  const [cat, setCat] = useState("all");
  const skills = useMemo(() => {
    const qq = q.trim().toLowerCase();
    return p.catalog.skills.filter((s) =>
      (cat === "all" || s.cat === cat) &&
      (!qq || `${s.id} ${s.name} ${s.does} ${s.gate} ${s.repo}`.toLowerCase().includes(qq)),
    );
  }, [p.catalog.skills, q, cat]);

  return (
    <div className="space-y-4">
      <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-3">
        <div className="flex flex-wrap items-center gap-2">
          <div className="flex min-h-10 flex-1 items-center gap-2 rounded-xl border border-white/10 bg-black/30 px-3">
            <Search className="size-4 text-slate-500" />
            <input value={q} onChange={(e) => setQ(e.target.value)} placeholder={`ابحث في ${p.catalog.skills.length} مهارة…`} className="w-full bg-transparent text-[13px] outline-none placeholder:text-slate-600" />
          </div>
          <span className="text-[12px] text-slate-500">{skills.length} نتيجة · {p.selected.length} مختارة</span>
        </div>
        <div className="mt-2 flex flex-wrap gap-1">
          <Chip active={cat === "all"} onClick={() => setCat("all")}>الكل</Chip>
          {p.catalog.skillCats.map((c) => <Chip key={c.id} active={cat === c.id} onClick={() => setCat(c.id)}>{c.emoji} {c.name}</Chip>)}
        </div>
      </div>
      <div className="grid gap-2 md:grid-cols-2 xl:grid-cols-3">
        {skills.map((s) => {
          const on = p.selected.includes(s.id);
          const catMeta = p.catalog.skillCats.find((c) => c.id === s.cat);
          return (
            <button key={s.id} onClick={() => p.toggle(s.id)} className={cn("rounded-2xl border p-3 text-start transition", on ? "border-gold-400/50 bg-gold-500/10" : "border-white/10 bg-white/[0.02] hover:border-white/25")}>
              <div className="flex items-center gap-2">
                <span className="text-lg">{catMeta?.emoji ?? "🧩"}</span>
                <span className="text-[13px] font-black text-slate-100">{s.name}</span>
                {on && <Check className="size-3.5 text-gold-300" />}
                <span className="ms-auto font-mono text-[9px] text-slate-600">{s.id}</span>
              </div>
              <p className="mt-1 line-clamp-2 text-[11.5px] leading-5 text-slate-500">{s.does}</p>
              <p className="mt-1 flex items-center gap-1 text-[10.5px] text-aqua-300/80"><Sparkles className="size-3" /> {s.gate}</p>
              {s.repo && <p className="mt-0.5 font-mono text-[10px] text-slate-600">↗ {s.repo}</p>}
            </button>
          );
        })}
      </div>
      <div className="sticky bottom-4 flex justify-center">
        <button onClick={p.onRunWith} className="rounded-full bg-brand-500 px-6 py-3 text-[13px] font-black text-black shadow-xl shadow-brand-500/30">
          استخدم {p.selected.length} مهارة في مشروع ←
        </button>
      </div>
    </div>
  );
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Tools Panel — Playground مباشر
 * ═══════════════════════════════════════════════════════════════════════════ */

function ToolsPanel(p: { catalog: Catalog; getToken: () => Promise<string> }) {
  const [sel, setSel] = useState<string>(p.catalog.tools[0]?.id ?? "");
  const tool = p.catalog.tools.find((t) => t.id === sel);
  const [args, setArgs] = useState<Record<string, string>>({});
  const [result, setResult] = useState<{ ok: boolean; summary: string; text: string; ms: number; files: { path: string; kind: string; bytes: number; preview: string }[] } | null>(null);
  const [busy, setBusy] = useState(false);
  const [q, setQ] = useState("");

  const pick = (id: string) => {
    setSel(id);
    setArgs({});
    setResult(null);
  };

  const run = async () => {
    if (!tool || busy) return;
    setBusy(true);
    setResult(null);
    const parsed: Record<string, unknown> = {};
    for (const a of tool.args) {
      const v = args[a.name];
      if (v && v.trim()) parsed[a.name] = a.type === "number" ? Number(v) : a.type === "boolean" ? v === "true" : v;
    }
    const tk = await p.getToken();
    const r = await runToolOnce(tool.id, parsed, tk);
    setResult(r);
    setBusy(false);
  };

  const filtered = p.catalog.tools.filter((t) => !q || `${t.id} ${t.name.ar} ${t.desc.ar}`.includes(q));

  return (
    <div className="grid gap-4 lg:grid-cols-[300px_1fr]">
      <aside className="space-y-2">
        <div className="flex min-h-10 items-center gap-2 rounded-xl border border-white/10 bg-black/30 px-3">
          <Search className="size-4 text-slate-500" />
          <input value={q} onChange={(e) => setQ(e.target.value)} placeholder={`ابحث في ${p.catalog.tools.length} أداة`} className="w-full bg-transparent text-[13px] outline-none placeholder:text-slate-600" />
        </div>
        <div className="max-h-[62vh] space-y-1 overflow-y-auto pe-1">
          {filtered.map((t) => (
            <button key={t.id} onClick={() => pick(t.id)} className={cn("w-full rounded-xl border p-2 text-start transition", sel === t.id ? "border-brand-400/60 bg-brand-500/10" : "border-white/5 hover:bg-white/5")}>
              <div className="flex items-center gap-1.5">
                <span className={cn("rounded px-1 text-[9px] font-black uppercase", t.side === "write" ? "bg-gold-500/20 text-gold-300" : "bg-aqua-500/10 text-aqua-300")}>{t.side}</span>
                <span className="font-mono text-[11px] text-slate-300">{t.id}</span>
              </div>
              <div className="truncate text-[11px] text-slate-500">{t.name.ar}</div>
            </button>
          ))}
        </div>
      </aside>

      <section className="space-y-3">
        {tool ? (
          <>
            <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-4">
              <h2 className="font-mono text-[15px] font-black text-brand-300">{tool.id}</h2>
              <p className="mt-1 text-[13px] text-slate-400">{tool.desc.ar}</p>
              <p className="text-[11px] text-slate-600">{tool.desc.en}</p>
              <div className="mt-3 space-y-2">
                {tool.args.length === 0 && <p className="text-[12px] text-slate-500">لا وسائط — شغّلها مباشرة.</p>}
                {tool.args.map((a) => (
                  <label key={a.name} className="block">
                    <span className="mb-1 block text-[11px] font-bold text-slate-400">
                      {a.name} <span className="text-slate-600">({a.type})</span>{a.required && <span className="text-rose-400"> *</span>}
                    </span>
                    {a.desc.length > 90 || a.type === "object" || a.type === "array" ? (
                      <textarea value={args[a.name] ?? ""} onChange={(e) => setArgs((x) => ({ ...x, [a.name]: e.target.value }))} rows={3} placeholder={a.desc} className="w-full rounded-xl border border-white/10 bg-black/30 p-2.5 font-mono text-[12px] outline-none focus:border-brand-400/60" />
                    ) : (
                      <input value={args[a.name] ?? ""} onChange={(e) => setArgs((x) => ({ ...x, [a.name]: e.target.value }))} placeholder={a.desc} className="min-h-10 w-full rounded-xl border border-white/10 bg-black/30 px-3 text-[12px] outline-none focus:border-brand-400/60" />
                    )}
                  </label>
                ))}
              </div>
              <button onClick={run} disabled={busy} className="mt-3 flex min-h-11 w-full items-center justify-center gap-2 rounded-xl bg-brand-500 font-black text-black disabled:opacity-50">
                {busy ? <Loader2 className="size-4 animate-spin" /> : <Play className="size-4" />} {busy ? "جارٍ…" : "شغّل الأداة"}
              </button>
              {tool.example && <p className="mt-2 font-mono text-[10px] text-slate-600">مثال: {tool.example}</p>}
            </div>
            {result && (
              <div className={cn("rounded-2xl border p-4", result.ok ? "border-emerald-500/30 bg-emerald-500/5" : "border-rose-500/30 bg-rose-500/5")}>
                <div className="flex items-center gap-2 text-[13px] font-bold">
                  {result.ok ? <Check className="size-4 text-emerald-400" /> : <CircleAlert className="size-4 text-rose-400" />}
                  {result.summary}
                  <span className="ms-auto text-[11px] text-slate-500">{result.ms}ms</span>
                </div>
                {result.text && (
                  <pre className="mt-2 max-h-80 overflow-auto whitespace-pre-wrap break-words rounded-xl bg-black/40 p-3 text-[12px] leading-6 text-slate-300">{result.text.slice(0, 20_000)}</pre>
                )}
                {result.files.length > 0 && (
                  <div className="mt-2 space-y-1">
                    {result.files.map((f, i) => (
                      <div key={i} className="flex items-center gap-2 rounded-lg bg-black/30 px-2 py-1.5 text-[11px]">
                        <FileCode2 className="size-3.5 text-gold-400" />
                        <span className="font-mono text-slate-300">{f.path}</span>
                        <span className="ms-auto text-slate-500">{humanBytes(f.bytes)}</span>
                      </div>
                    ))}
                  </div>
                )}
              </div>
            )}
          </>
        ) : (
          <p className="text-slate-500">اختر أداة</p>
        )}
      </section>
    </div>
  );
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Ecosystem Panel
 * ═══════════════════════════════════════════════════════════════════════════ */

const GATE_LABEL: Record<string, string> = {
  web: "🌐 ويب", mobile: "📱 جوال", desktop: "🖥️ سطح مكتب", game: "🎮 ألعاب",
  ai: "🧠 ذكاء اصطناعي", data: "📊 بيانات", api: "🔌 API",
};

function EcosystemPanel() {
  const [data, setData] = useState<Awaited<ReturnType<typeof fetchEcosystem>>>(null);
  const [gate, setGate] = useState<string>("game");
  const [live, setLive] = useState(false);
  const [busy, setBusy] = useState(false);
  const [q, setQ] = useState("");

  const load = useCallback(async (l: boolean) => {
    setBusy(true);
    const d = await fetchEcosystem(l, gate);
    setData(d);
    setLive(l);
    setBusy(false);
  }, [gate]);

  useEffect(() => {
    /* جلب غير متزامن فقط — لا setState مباشر داخل الجسم (react-hooks/set-state-in-effect) */
    let alive = true;
    fetchEcosystem(false, gate).then((d) => {
      if (alive) setData(d);
    });
    return () => {
      alive = false;
    };
  }, [gate]);

  const repos = (data?.repos ?? []).filter((r) => !q || `${r.id} ${r.name} ${r.what}`.toLowerCase().includes(q.toLowerCase()));
  const layers = data?.gates.find((g) => g.gate === gate)?.layers ?? [];

  return (
    <div className="space-y-4">
      <div className="flex flex-wrap items-center gap-2">
        <div className="flex min-h-10 flex-1 items-center gap-2 rounded-xl border border-white/10 bg-black/30 px-3">
          <Search className="size-4 text-slate-500" />
          <input value={q} onChange={(e) => setQ(e.target.value)} placeholder={`${data?.stats.repos ?? "…"} مستودعًا — ابحث`} className="w-full bg-transparent text-[13px] outline-none placeholder:text-slate-600" />
        </div>
        <button onClick={() => load(true)} disabled={busy} className="flex min-h-10 items-center gap-1.5 rounded-xl border border-aqua-400/30 bg-aqua-500/10 px-3 text-[12px] font-bold text-aqua-300 disabled:opacity-50">
          {busy ? <Loader2 className="size-4 animate-spin" /> : <GitBranch className="size-4" />}
          {live ? "محدّث ✓" : "تحديث النجوم من GitHub"}
        </button>
      </div>

      <div className="flex flex-wrap gap-1.5">
        {Object.entries(GATE_LABEL).map(([g, label]) => (
          <Chip key={g} active={gate === g} onClick={() => { setGate(g); }}>{label}</Chip>
        ))}
      </div>

      {layers.length > 0 && (
        <div className="rounded-2xl border border-gold-400/20 bg-gold-500/5 p-3">
          <h3 className="mb-2 text-[13px] font-black text-gold-300">جهاز الإقلاع — {GATE_LABEL[gate]}</h3>
          <div className="space-y-2">
            {layers.map((l) => (
              <div key={l.layer} className="rounded-xl bg-black/20 p-2.5">
                <div className="text-[12px] font-black text-slate-200">{l.layer}</div>
                <div className="mt-1 flex flex-wrap gap-1.5">
                  {l.repos.map((r) => (
                    <a key={r.id} href={`https://github.com/${r.id}`} target="_blank" rel="noreferrer" className="group flex items-center gap-1.5 rounded-lg bg-white/5 px-2 py-1 text-[10.5px] text-slate-300 hover:bg-white/10">
                      <GitBranch className="size-3" />
                      <span className="font-mono">{r.name}</span>
                      <span className="text-slate-500">★{(r.stars / 1000).toFixed(r.stars > 10000 ? 0 : 1)}k</span>
                      <span className="text-slate-600">{r.license}</span>
                    </a>
                  ))}
                </div>
                <div className="mt-1 text-[10.5px] text-slate-500">{l.rule}</div>
              </div>
            ))}
          </div>
        </div>
      )}

      <div className="grid gap-2 md:grid-cols-2 xl:grid-cols-3">
        {repos.slice(0, 48).map((r) => (
          <a key={r.id} href={r.url} target="_blank" rel="noreferrer" className="rounded-2xl border border-white/10 bg-white/[0.02] p-3 transition hover:border-brand-400/40">
            <div className="flex items-center gap-2">
              <GitBranch className="size-4 text-slate-400" />
              <span className="truncate text-[12.5px] font-black text-slate-100">{r.name}</span>
              <span className="ms-auto flex items-center gap-1 text-[11px] text-gold-300">★{r.stars > 9999 ? `${(r.stars / 1000).toFixed(0)}k` : r.stars}</span>
            </div>
            <p className="mt-1 line-clamp-2 text-[11px] leading-5 text-slate-500">{r.what}</p>
            <div className="mt-1 flex flex-wrap items-center gap-1">
              <span className="rounded bg-white/5 px-1.5 py-0.5 text-[9px] font-bold text-slate-400">{r.license}</span>
              {r.gates.slice(0, 3).map((g) => <span key={g} className="rounded bg-brand-500/10 px-1.5 py-0.5 text-[9px] text-brand-300">{g === "*" ? "الكل" : g}</span>)}
            </div>
          </a>
        ))}
      </div>
    </div>
  );
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Upload Panel — ملفات ضخمة عبر /api/atelier/upload
 * ═══════════════════════════════════════════════════════════════════════════ */

function UploadPanel(p: { getToken: () => Promise<string>; onCorpus: (text: string, name: string) => void }) {
  const [busy, setBusy] = useState(false);
  const [progress, setProgress] = useState(0);
  const [res, setRes] = useState<Awaited<ReturnType<typeof uploadToAtelier>> | null>(null);
  const [err, setErr] = useState("");
  const [drag, setDrag] = useState(false);
  const input = useRef<HTMLInputElement | null>(null);

  const onFile = async (f: File | null | undefined) => {
    if (!f || busy) return;
    setErr("");
    setRes(null);
    setBusy(true);
    setProgress(0);
    try {
      const tk = await p.getToken();
      const r = await uploadToAtelier(f, tk, {
        onProgress: (loaded) => setProgress(Math.min(99, Math.round((loaded / f.size) * 100))),
      });
      setRes(r);
      if (r.ok && r.corpus) p.onCorpus(r.corpus, f.name);
    } catch (e) {
      setErr(e instanceof Error ? e.message : "فشل الرفع");
    } finally {
      setBusy(false);
      setProgress(100);
    }
  };

  return (
    <div className="space-y-3">
      <div
        onDragOver={(e) => { e.preventDefault(); setDrag(true); }}
        onDragLeave={() => setDrag(false)}
        onDrop={(e) => { e.preventDefault(); setDrag(false); void onFile(e.dataTransfer.files?.[0]); }}
        onClick={() => input.current?.click()}
        className={cn(
          "cursor-pointer rounded-3xl border-2 border-dashed p-8 text-center transition",
          drag ? "border-brand-400 bg-brand-500/10" : "border-white/15 bg-white/[0.02] hover:border-brand-400/50",
        )}
      >
        <input ref={input} type="file" className="hidden" onChange={(e) => void onFile(e.target.files?.[0])} />
        {busy ? (
          <>
            <Loader2 className="mx-auto mb-3 size-10 animate-spin text-brand-400" />
            <div className="mx-auto h-2 max-w-xs overflow-hidden rounded-full bg-white/10">
              <div className="h-full rounded-full bg-gradient-to-l from-gold-400 to-brand-400 transition-all" style={{ width: `${progress}%` }} />
            </div>
            <p className="mt-2 text-[12px] text-slate-400">يرفع ويفك على الخادم… {progress}%</p>
          </>
        ) : (
          <>
            <Archive className="mx-auto mb-3 size-10 text-brand-400/70" />
            <h3 className="text-[15px] font-black text-slate-200">اسحب أي ملف — حتى 300MB</h3>
            <p className="mt-1 text-[12px] leading-6 text-slate-500">
              zip · rar · 7z · tar · gz · xz · bz2 · zst · pdf · docx · csv · كود… يفكّه ويعطيك شجرة + نص + فحص مشروع.
            </p>
          </>
        )}
      </div>

      {err && <div className="rounded-xl border border-rose-500/30 bg-rose-500/10 p-3 text-[12px] text-rose-300">{err}</div>}

      {res && (
        <div className="space-y-3">
          <div className={cn("rounded-2xl border p-3", res.ok ? "border-emerald-500/30 bg-emerald-500/5" : "border-gold-500/30 bg-gold-500/5")}>
            <div className="flex flex-wrap items-center gap-2 text-[13px] font-bold text-slate-200">
              <Archive className="size-4 text-gold-400" />
              {res.name}
              <span className="rounded-full bg-white/10 px-2 py-0.5 text-[10px] font-mono">{res.format}</span>
              <span className="text-[11px] text-slate-500">{humanBytes(res.bytes)} · {res.entries} مدخلًا · {res.ms}ms</span>
            </div>
            {res.error && <p className="mt-1 text-[12px] text-gold-300">{res.error}</p>}
            {res.warnings.length > 0 && <p className="mt-1 text-[11px] text-slate-500">⚠️ {res.warnings.join(" · ")}</p>}
            {res.scan && (
              <div className="mt-2 flex flex-wrap gap-1">
                {res.scan.stack.map((s) => <span key={s} className="rounded bg-brand-500/15 px-2 py-0.5 text-[10.5px] font-bold text-brand-300">{s}</span>)}
                {res.scan.risky.length > 0 && <span className="rounded bg-rose-500/15 px-2 py-0.5 text-[10.5px] font-bold text-rose-300">⚠️ {res.scan.risky.length} ملف حساس</span>}
              </div>
            )}
          </div>
          {res.tree && (
            <details className="rounded-2xl border border-white/10 bg-black/30 p-3" open>
              <summary className="cursor-pointer text-[13px] font-black text-slate-200">شجرة الملفات</summary>
              <pre className="mt-2 max-h-72 overflow-auto whitespace-pre font-mono text-[11px] leading-5 text-slate-400">{res.tree.slice(0, 20_000)}</pre>
            </details>
          )}
          {res.summary && (
            <details className="rounded-2xl border border-white/10 bg-black/30 p-3">
              <summary className="cursor-pointer text-[13px] font-black text-slate-200">التقرير</summary>
              <pre className="mt-2 max-h-72 overflow-auto whitespace-pre-wrap text-[11.5px] leading-6 text-slate-400">{res.summary.slice(0, 20_000)}</pre>
            </details>
          )}
        </div>
      )}
    </div>
  );
}
