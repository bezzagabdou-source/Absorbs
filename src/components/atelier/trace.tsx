"use client";

/**
 * ATELIER · سجل التفكير الحي — يعرض ما يفعله الوكيل في اللحظة نفسها:
 * خطة، خطوة/خطوات، نداء أداة، نتيجة، ملفات، نموذج، انتهاء.
 */

import { useEffect, useRef } from "react";
import {
  BrainCircuit, CheckCircle2, CircleDashed, FileDown, Loader2, Package,
  Sparkles, Wrench, XCircle,
} from "lucide-react";
import { cn } from "@/lib/utils";
import type { AtelierEvent } from "@/lib/atelier/types";
import { humanBytes } from "@/lib/atelier/types";

export type TraceLine =
  | { kind: "status"; text: string }
  | { kind: "thought"; text: string }
  | { kind: "step"; n: number; of: number }
  | { kind: "tool"; name: string; args?: Record<string, unknown>; state: "run" | "ok" | "fail"; summary?: string; ms?: number; files?: number }
  | { kind: "model"; name: string }
  | { kind: "artifact"; path: string; bytes: number }
  | { kind: "plan"; steps: string[]; skills: string[] }
  | { kind: "error"; text: string };

export function applyEvent(lines: TraceLine[], e: AtelierEvent): TraceLine[] {
  switch (e.type) {
    case "status":
      return [...lines, { kind: "status", text: e.ar }];
    case "thought":
      return [...lines, { kind: "thought", text: e.text }];
    case "step":
      return [...lines, { kind: "step", n: e.n, of: e.of }];
    case "tool_start":
      return [...lines, { kind: "tool", name: e.tool, args: e.args, state: "run" }];
    case "tool_end": {
      const next = [...lines];
      for (let i = next.length - 1; i >= 0; i--) {
        const l = next[i];
        if (l.kind === "tool" && l.name === e.tool && l.state === "run") {
          next[i] = { kind: "tool", name: e.tool, state: e.ok ? "ok" : "fail", summary: e.summary, ms: e.ms, files: e.files };
          return next;
        }
      }
      return [...next, { kind: "tool", name: e.tool, state: e.ok ? "ok" : "fail", summary: e.summary, ms: e.ms, files: e.files }];
    }
    case "model":
      return [...lines.filter((l) => l.kind !== "model"), { kind: "model", name: e.model }];
    case "artifact":
      return [...lines, { kind: "artifact", path: e.path, bytes: e.bytes }];
    case "plan":
      return [...lines, { kind: "plan", steps: e.steps, skills: e.skills }];
    case "error":
      return [...lines, { kind: "error", text: e.message }];
    default:
      return lines;
  }
}

export function TraceView({ lines, busy }: { lines: TraceLine[]; busy: boolean }) {
  const end = useRef<HTMLDivElement | null>(null);
  useEffect(() => {
    end.current?.scrollIntoView({ behavior: "smooth", block: "nearest" });
  }, [lines.length]);

  if (!lines.length && !busy) return null;

  return (
    <div dir="rtl" className="rounded-2xl border border-white/10 bg-black/20 p-4 text-[13px] leading-6">
      <div className="mb-3 flex items-center gap-2 font-bold text-slate-200">
        <BrainCircuit className="size-4 text-brand-400" />
        سجل التنفيذ
        {busy && <Loader2 className="size-3.5 animate-spin text-brand-400" />}
        <span className="ms-auto text-[11px] font-normal text-slate-500">{lines.length} حدث</span>
      </div>
      <ol className="space-y-1.5">
        {lines.map((l, i) => (
          <li key={i} className="flex items-start gap-2">
            <Icon line={l} />
            <div className="min-w-0 flex-1">
              <Body line={l} />
            </div>
          </li>
        ))}
        {busy && (
          <li className="flex items-center gap-2 text-slate-500">
            <Loader2 className="size-3.5 animate-spin" />
            <span>يعمل…</span>
          </li>
        )}
      </ol>
      <div ref={end} />
    </div>
  );
}

function Icon({ line }: { line: TraceLine }) {
  const c = "size-3.5 mt-1 shrink-0";
  switch (line.kind) {
    case "tool":
      return line.state === "ok" ? <CheckCircle2 className={cn(c, "text-emerald-400")} /> :
        line.state === "fail" ? <XCircle className={cn(c, "text-rose-400")} /> :
        <Loader2 className={cn(c, "animate-spin text-brand-400")} />;
    case "step":
      return <CircleDashed className={cn(c, "text-slate-500")} />;
    case "artifact":
      return <FileDown className={cn(c, "text-gold-400")} />;
    case "model":
      return <Sparkles className={cn(c, "text-aqua-300")} />;
    case "plan":
      return <Package className={cn(c, "text-gold-400")} />;
    case "error":
      return <XCircle className={cn(c, "text-rose-400")} />;
    case "thought":
      return <BrainCircuit className={cn(c, "text-aqua-300")} />;
    default:
      return <Wrench className={cn(c, "text-slate-400")} />;
  }
}

function Body({ line }: { line: TraceLine }) {
  switch (line.kind) {
    case "status":
      return <span className="text-slate-400">{line.text}</span>;
    case "thought":
      return <span className="text-slate-300">{line.text}</span>;
    case "step":
      return <span className="font-mono text-[11px] text-slate-500">خطوة {line.n}/{line.of}</span>;
    case "tool":
      return (
        <div>
          <span className="font-mono text-brand-300">{line.name}</span>
          {line.state === "run" && <span className="ms-2 text-slate-500">قيد التشغيل…</span>}
          {line.summary && <span className={cn("ms-2", line.state === "fail" ? "text-rose-300" : "text-slate-300")}>{line.summary}</span>}
          {typeof line.ms === "number" && <span className="ms-2 text-[11px] text-slate-500">{line.ms}ms</span>}
          {line.files ? <span className="ms-2 rounded bg-gold-500/15 px-1.5 py-0.5 text-[10px] font-bold text-gold-300">{line.files} ملف</span> : null}
          {line.args && Object.keys(line.args).length > 0 && (
            <details className="mt-0.5 text-[11px] text-slate-500">
              <summary className="cursor-pointer select-none">الوسائط</summary>
              <pre className="mt-1 max-h-28 overflow-auto whitespace-pre-wrap break-all rounded-lg bg-black/30 p-2 font-mono text-[10px] text-slate-400">
                {JSON.stringify(line.args, null, 2).slice(0, 900)}
              </pre>
            </details>
          )}
        </div>
      );
    case "artifact":
      return (
        <span className="font-mono text-[12px] text-gold-300">
          {line.path} <span className="text-slate-500">· {humanBytes(line.bytes)}</span>
        </span>
      );
    case "model":
      return <span className="font-mono text-[11px] text-aqua-300">{line.name}</span>;
    case "plan":
      return (
        <div>
          <div className="font-bold text-slate-200">خطة التنفيذ</div>
          <ol className="mt-1 list-decimal space-y-0.5 ps-4 text-slate-400">
            {line.steps.map((s, i) => <li key={i}>{s}</li>)}
          </ol>
          {line.skills.length > 0 && (
            <div className="mt-1 flex flex-wrap gap-1">
              {line.skills.slice(0, 10).map((s) => (
                <span key={s} className="rounded bg-brand-500/15 px-1.5 py-0.5 font-mono text-[10px] text-brand-300">{s}</span>
              ))}
            </div>
          )}
        </div>
      );
    case "error":
      return <span className="text-rose-300">{line.text}</span>;
    default:
      return null;
  }
}
