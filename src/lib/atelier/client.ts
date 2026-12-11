"use client";

/**
 * ATELIER · عميل الواجهة — قراءة NDJSON حيًا، رفع ملفات ضخمة، وتشغيل الأدوات.
 * كل الدوال تقبل token (Firebase ID) — لا تضع توكنًا في URL أو localStorage.
 */

import type { AtelierEvent } from "./types";

const authHeader = (token: string) => ({ Authorization: `Bearer ${token}` });

/* ─────────────────────────── تشغيل الوكيل ─────────────────────────── */

export type RunCall = {
  goal: string;
  mode?: string;
  skills?: string[];
  files?: { name: string; text: string }[];
  prefer?: "quality" | "fast" | "cheap";
  offline?: boolean;
  maxSteps?: number;
  token: string;
  signal?: AbortSignal;
  onEvent: (e: AtelierEvent) => void;
};

export async function streamAtelier(o: RunCall): Promise<{ ok: boolean; error?: string }> {
  let res: Response;
  try {
    res = await fetch("/api/atelier/run", {
      method: "POST",
      headers: { "Content-Type": "application/json", ...authHeader(o.token) },
      body: JSON.stringify({
        goal: o.goal,
        mode: o.mode ?? "auto",
        skills: o.skills ?? [],
        files: o.files ?? [],
        prefer: o.prefer ?? "quality",
        offline: o.offline ?? false,
        maxSteps: o.maxSteps,
      }),
      signal: o.signal,
    });
  } catch (e) {
    return { ok: false, error: e instanceof Error ? e.message : "network" };
  }
  if (!res.ok || !res.body) {
    const t = await res.text().catch(() => "");
    return { ok: false, error: `HTTP ${res.status} ${t.slice(0, 160)}` };
  }
  const reader = res.body.getReader();
  const dec = new TextDecoder();
  let buf = "";
  let finalSeen = false;
  for (;;) {
    const { done, value } = await reader.read();
    if (done) break;
    buf += dec.decode(value, { stream: true });
    let idx = buf.indexOf("\n");
    while (idx >= 0) {
      const line = buf.slice(0, idx).trim();
      buf = buf.slice(idx + 1);
      if (line) {
        try {
          const e = JSON.parse(line) as AtelierEvent;
          if (e.type === "final") finalSeen = true;
          o.onEvent(e);
        } catch {
          /* سطر جزئي */
        }
      }
      idx = buf.indexOf("\n");
    }
  }
  if (buf.trim()) {
    try {
      o.onEvent(JSON.parse(buf) as AtelierEvent);
    } catch {
      /* تجاهل */
    }
  }
  return { ok: true, error: finalSeen ? undefined : "انتهى الاتصال قبل الإجابة النهائية" };
}

/* ─────────────────────────── رفع التحف/الأرشيف ─────────────────────────── */

export type UploadResult = {
  ok: boolean;
  name: string;
  format: string;
  formatId: string;
  bytes: number;
  entries: number;
  via: string;
  ms: number;
  warnings: string[];
  error?: string;
  tree: string;
  summary: string;
  corpus: string;
  scan: { stack: string[]; entry: string[]; tests: string[]; docs: string[]; risky: string[]; summary: string } | null;
  docId: string;
  stored: boolean;
};

export async function uploadToAtelier(file: File, token: string, opts: { save?: boolean; signal?: AbortSignal; onProgress?: (loaded: number) => void } = {}): Promise<UploadResult> {
  return new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest();
    xhr.open("POST", "/api/atelier/upload");
    xhr.setRequestHeader("Authorization", `Bearer ${token}`);
    xhr.setRequestHeader("x-file-name", encodeURIComponent(file.name));
    xhr.setRequestHeader("Content-Type", "application/octet-stream");
    if (opts.save === false) xhr.setRequestHeader("x-save", "0");
    xhr.upload.onprogress = (e) => {
      if (e.lengthComputable) opts.onProgress?.(e.loaded);
    };
    xhr.onerror = () => reject(new Error("network"));
    xhr.onabort = () => reject(new Error("aborted"));
    xhr.onload = () => {
      try {
        const data = JSON.parse(xhr.responseText) as UploadResult & { code?: string; message?: string };
        if (xhr.status === 200) resolve(data);
        else reject(new Error(data.message ?? data.code ?? `HTTP ${xhr.status}`));
      } catch {
        reject(new Error(`HTTP ${xhr.status}`));
      }
    };
    opts.signal?.addEventListener("abort", () => xhr.abort(), { once: true });
    xhr.send(file);
  });
}

/* ─────────────────────────── تشغيل أداة مباشرة ─────────────────────────── */

export async function runToolOnce(id: string, args: Record<string, unknown>, token: string): Promise<{
  ok: boolean; summary: string; text: string; ms: number;
  files: { path: string; kind: string; bytes: number; preview: string }[];
}> {
  const res = await fetch("/api/atelier/tools", {
    method: "POST",
    headers: { "Content-Type": "application/json", ...authHeader(token) },
    body: JSON.stringify({ id, args }),
  });
  if (!res.ok) return { ok: false, summary: `HTTP ${res.status}`, text: "", ms: 0, files: [] };
  return (await res.json()) as { ok: boolean; summary: string; text: string; ms: number; files: { path: string; kind: string; bytes: number; preview: string }[] };
}

/* ─────────────────────────── جلب الفهرس ─────────────────────────── */

export type Catalog = {
  tools: { id: string; name: { ar: string; en: string }; desc: { ar: string; en: string }; cat: string; side: string; example: string; args: { name: string; type: string; required: boolean; desc: string }[] }[];
  counts: { tools: number; skills: number; providers: number; providersTotal: number };
  skills: { id: string; cat: string; name: string; does: string; gate: string; repo: string; level: number }[];
  skillCats: { id: string; name: string; emoji: string; count: number }[];
  ecosystem: { repos: number; stars: number; cats: number };
  providers: { id: string; label: string; wired?: string; ready: boolean; model: string; tools: boolean; note?: string }[];
  limits: Record<string, number>;
};

export async function fetchCatalog(): Promise<Catalog | null> {
  try {
    const res = await fetch("/api/atelier/tools", { cache: "no-store" });
    if (!res.ok) return null;
    return (await res.json()) as Catalog;
  } catch {
    return null;
  }
}

export async function fetchEcosystem(live = false, gate?: string): Promise<{
  github: boolean;
  repos: { id: string; name: string; cat: string; stars: number; license: string; what: string; why: string; gates: string[]; risk: string; url: string }[];
  gates: { gate: string; layers: { layer: string; rule: string; repos: { id: string; name: string; license: string; stars: number }[] }[] }[];
  stats: { repos: number; stars: number };
} | null> {
  try {
    const q = new URLSearchParams();
    if (live) q.set("live", "1");
    if (gate) q.set("gate", gate);
    const res = await fetch(`/api/atelier/ecosystem?${q.toString()}`, { cache: "no-store" });
    if (!res.ok) return null;
    return await res.json();
  } catch {
    return null;
  }
}

export async function buildBlueprintApi(goal: string, kind?: string, token?: string): Promise<{ blueprint: unknown; markdown: string } | null> {
  try {
    const res = await fetch("/api/atelier/blueprint", {
      method: "POST",
      headers: { "Content-Type": "application/json", ...(token ? authHeader(token) : {}) },
      body: JSON.stringify({ goal, kind }),
    });
    if (!res.ok) return null;
    return await res.json();
  } catch {
    return null;
  }
}

/* ─────────────────────────── تنزيل مخرجات ─────────────────────────── */

export function downloadText(name: string, content: string, mime = "text/plain;charset=utf-8") {
  const blob = new Blob([content], { type: mime });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = name;
  document.body.appendChild(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 4000);
}

export function downloadBase64Zip(name: string, b64: string) {
  const bin = atob(b64);
  const bytes = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) bytes[i] = bin.charCodeAt(i);
  const blob = new Blob([bytes], { type: "application/zip" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = name.endsWith(".zip") ? name : `${name}.zip`;
  document.body.appendChild(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 4000);
}
