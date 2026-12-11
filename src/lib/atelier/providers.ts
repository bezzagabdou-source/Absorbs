/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  NEXUS ATELIER · محوّل النماذج الموحّد  (Universal Provider Adapter)
 * ═══════════════════════════════════════════════════════════════════════════
 *  يدعم في مسار واحد:
 *    · أي مزوّد متوافق مع OpenAI (APInex · OpenRouter · Groq · Cerebras ·
 *      Together · DeepSeek · xAI …) عبر BASE_URL + KEY
 *    · Gemini الأصلي (generateContent) — بما فيه مفاتيح AQ.* الجديدة
 *    · Anthropic الأصلي (messages)
 *    · استدعاء الدوال (function calling) عند توفرها، مع سقوط نظيف لـ
 *      بروتوكول JSON النصي (ACT/ARGS) حين لا يدعمه مزوّد.
 *
 *  SERVER ONLY. لا SDK: fetch خام + متابعة الأخطاء وتحويلها لرمز موحّد.
 */

export type WireApi = "openai" | "gemini" | "anthropic";

export type ProviderProfile = {
  id: string;
  label: string;
  wire: WireApi;
  /** عنوان كامل لمسار المحادثة */
  url: string;
  /** متغيرات المفتاح بالترتيب */
  keys: string[];
  /** متغيرات تعيين اسم النموذج */
  modelVars: string[];
  models: string[];
  /** الإشارة: هل يدعم tools رسميًا؟ */
  tools: boolean;
  note?: string;
};

const env = (n: string): string => (process.env[n] ?? "").trim();

function firstKey(vars: string[]): string | undefined {
  for (const v of vars) {
    const k = env(v);
    if (k && k.length >= 8 && !/^(your|xxx|changeme|sk-xxx)/i.test(k)) return k;
  }
  return undefined;
}

function pickModel(vars: string[], fallback: string): string {
  for (const v of vars) {
    const m = env(v);
    if (m) return m;
  }
  return fallback;
}

/* ─────────────────────────── الملفات ─────────────────────────── */

export const PROVIDERS: ProviderProfile[] = [
  {
    id: "apinex",
    label: "APInex · بوابة Claude/GPT/Gemini/DeepSeek",
    wire: "openai",
    url: `${(env("APINEX_BASE_URL") || "https://api.apinex.bond/v1").replace(/\/+$/, "")}/chat/completions`,
    keys: ["APINEX_API_KEY", "NEX_API_KEY", "APINEX_KEY"],
    modelVars: ["APINEX_MODEL", "ATELIER_MODEL", "ATELIER_PLANNER_MODEL"],
    models: ["gpt-6.1-sol", "claude-sonnet-5.5", "free/deepseek-v4.1-flash", "gemini-4-argon"],
    tools: true,
    note: "مفاتيح sk-apx — OpenAI-compatible. أي مفتاح صالح هنا يشغّل غالبية نماذج العالم.",
  },
  {
    id: "openrouter",
    label: "OpenRouter · 400+ نموذج",
    wire: "openai",
    url: "https://openrouter.ai/api/v1/chat/completions",
    keys: ["OPENROUTER_API_KEY"],
    modelVars: ["ATELIER_MODEL", "ATELIER_PLANNER_MODEL", "OPENROUTER_MODEL", "OPENROUTER_FALLBACK_MODEL"],
    models: ["anthropic/claude-sonnet-4.5", "deepseek/deepseek-chat-v3.1", "x-ai/grok-4", "qwen/qwen3-coder"],
    tools: true,
  },
  {
    id: "groq",
    label: "Groq · استجابة فائقة السرعة",
    wire: "openai",
    url: "https://api.groq.com/openai/v1/chat/completions",
    keys: ["GROQ_API_KEY", "GROQ_KEY"],
    modelVars: ["ATELIER_FAST_MODEL", "GROQ_MODEL"],
    models: ["llama-3.3-70b-versatile", "moonshotai/kimi-k2-instruct", "qwen/qwen3-32b"],
    tools: true,
  },
  {
    id: "cerebras",
    label: "Cerebras · أسرع استنتاج",
    wire: "openai",
    url: "https://api.cerebras.ai/v1/chat/completions",
    keys: ["CEREBRAS_API_KEY"],
    modelVars: ["CEREBRAS_MODEL"],
    models: ["llama3.1-70b", "qwen-3-32b"],
    tools: true,
  },
  {
    id: "xai",
    label: "xAI · Grok",
    wire: "openai",
    url: "https://api.x.ai/v1/chat/completions",
    keys: ["XAI_API_KEY", "GROK_API_KEY"],
    modelVars: ["ATELIER_MODEL", "GROK_MODEL"],
    models: ["grok-4", "grok-3"],
    tools: true,
  },
  {
    id: "deepseek",
    label: "DeepSeek · استدلال رخيص",
    wire: "openai",
    url: "https://api.deepseek.com/chat/completions",
    keys: ["DEEPSEEK_API_KEY"],
    modelVars: ["DEEPSEEK_MODEL"],
    models: ["deepseek-chat", "deepseek-reasoner"],
    tools: true,
  },
  {
    id: "together",
    label: "Together AI · نماذج مفتوحة",
    wire: "openai",
    url: "https://api.together.xyz/v1/chat/completions",
    keys: ["TOGETHER_API_KEY"],
    modelVars: ["TOGETHER_MODEL"],
    models: ["Qwen/Qwen3-Coder-480B-A35B-Instruct", "meta-llama/Llama-3.3-70B-Instruct-Turbo"],
    tools: true,
  },
  {
    id: "openai",
    label: "OpenAI",
    wire: "openai",
    url: "https://api.openai.com/v1/chat/completions",
    keys: ["OPENAI_API_KEY"],
    modelVars: ["OPENAI_MODEL", "ATELIER_MODEL"],
    models: ["gpt-4o", "gpt-4o-mini", "o3-mini"],
    tools: true,
  },
  {
    id: "gemini",
    label: "Google Gemini · سياق طويل وصور",
    wire: "gemini",
    url: "https://generativelanguage.googleapis.com/v1beta",
    keys: ["GEMINI_API_KEY", "GOOGLE_API_KEY", "GOOGLE_GENERATIVE_AI_API_KEY"],
    modelVars: ["ATELIER_GEMINI_MODEL", "GEMINI_PRO_MODEL", "GEMINI_MODEL"],
    models: ["gemini-2.5-pro", "gemini-2.5-flash", "gemini-3-pro-preview", "gemini-2.0-flash"],
    tools: true,
    note: "مفاتيح AIza… تعمل عبر x-goog-api-key. مفاتيح AQ.* الجديدة تحتاج مفتاح AIza أو بوابة OpenAI-compatible.",
  },
  {
    id: "anthropic",
    label: "Anthropic · Claude الأصلي",
    wire: "anthropic",
    url: "https://api.anthropic.com/v1/messages",
    keys: ["ANTHROPIC_API_KEY", "CLAUDE_API_KEY"],
    modelVars: ["ANTHROPIC_MODEL"],
    models: ["claude-sonnet-4-5", "claude-opus-4-1", "claude-haiku-4-5"],
    tools: true,
  },
  {
    id: "huggingface",
    label: "Hugging Face · نماذج مفتوحة",
    wire: "openai",
    url: "https://router.huggingface.co/v1/chat/completions",
    keys: ["HF_TOKEN", "HUGGINGFACE_API_KEY"],
    modelVars: ["HF_MODEL"],
    models: ["Qwen/Qwen3-Coder-480B-A35B-Instruct", "deepseek-ai/DeepSeek-V3"],
    tools: false,
  },
];

/* ─────────────────────────── حالة المزوّدين ─────────────────────────── */

export type ProviderState = {
  id: string;
  label: string;
  wire: WireApi;
  ready: boolean;
  model: string;
  tools: boolean;
  note?: string;
};

export function providerStates(): ProviderState[] {
  return PROVIDERS.map((p) => {
    const key = firstKey(p.keys);
    return {
      id: p.id,
      label: p.label,
      wire: p.wire,
      ready: Boolean(key),
      model: pickModel(p.modelVars, p.models[0]),
      tools: p.tools,
      note: p.note,
    };
  });
}

export function readyProviders(): ProviderState[] {
  return providerStates().filter((p) => p.ready);
}

export function hasAnyProvider(): boolean {
  return readyProviders().length > 0;
}

/* ─────────────────────────── أنواع الرسائل ─────────────────────────── */

export type AtelierMessage = { role: "system" | "user" | "assistant" | "tool"; content: string; name?: string };

export type ToolCall = { id: string; name: string; args: Record<string, unknown> };

export type FnSchemaLite = {
  name: string;
  description: string;
  parameters: { type: "object"; properties: Record<string, unknown>; required: string[] };
};

export type CallOptions = {
  messages: AtelierMessage[];
  tools?: FnSchemaLite[];
  maxTokens?: number;
  temperature?: number;
  signal?: AbortSignal;
  /** تفضيل المزوّد/النموذج */
  prefer?: "quality" | "fast" | "cheap";
  /** استبعاد مزوّد (بعد فشل) */
  exclude?: string[];
  /** مهلة لكل مزود */
  timeoutMs?: number;
};

export type CallResult = {
  ok: boolean;
  text: string;
  toolCalls: ToolCall[];
  provider: string;
  model: string;
  ms: number;
  /** true إذا سقطنا من function-calling إلى JSON نصي */
  textProtocol?: boolean;
  attempts: { provider: string; status: string; detail?: string }[];
  error?: string;
};

/* ─────────────────────────── التوجيه ─────────────────────────── */

const QUALITY_ORDER = ["apinex", "anthropic", "openrouter", "openai", "xai", "deepseek", "gemini", "groq", "cerebras", "together", "huggingface"];
const FAST_ORDER = ["groq", "cerebras", "apinex", "openrouter", "gemini", "deepseek", "openai", "xai", "anthropic", "together", "huggingface"];
const CHEAP_ORDER = ["groq", "cerebras", "deepseek", "apinex", "openrouter", "gemini", "together", "huggingface", "openai", "anthropic", "xai"];

function providerOrder(prefer: CallOptions["prefer"], exclude: string[] = []): ProviderProfile[] {
  const order = prefer === "fast" ? FAST_ORDER : prefer === "cheap" ? CHEAP_ORDER : QUALITY_ORDER;
  const rank = (id: string) => {
    const i = order.indexOf(id);
    return i === -1 ? 99 : i;
  };
  return PROVIDERS.filter((p) => firstKey(p.keys) && !exclude.includes(p.id)).sort((a, b) => rank(a.id) - rank(b.id));
}

/* ─────────────────────────── الشبكة ─────────────────────────── */

function abortable<T>(signal: AbortSignal | undefined, ms: number): { signal: AbortSignal; done: () => void } {
  const ctl = new AbortController();
  const timer = setTimeout(() => ctl.abort(), ms);
  const onAbort = () => ctl.abort();
  signal?.addEventListener("abort", onAbort, { once: true });
  return {
    signal: ctl.signal,
    done: () => {
      clearTimeout(timer);
      signal?.removeEventListener("abort", onAbort);
    },
  };
}

function stripCodeFences(text: string): string {
  const t = text.trim();
  if (!t.startsWith("```")) return text;
  return t.replace(/^```[a-zA-Z0-9_-]*\n?/, "").replace(/\n?```$/, "");
}

/** استخراج نداءات أداة من نص (بروتوكول ACT أو JSON أو ```tool). */
export function parseTextToolCalls(text: string): { calls: ToolCall[]; clean: string } {
  const calls: ToolCall[] = [];
  let clean = text;

  /* 1) fenced ```tool {"tool": "...", "args": {...}} ``` */
  const fenceRe = /```tool\s*\n([\s\S]*?)```/gi;
  clean = clean.replace(fenceRe, (_m, body: string) => {
    try {
      const obj = JSON.parse(body.trim()) as { tool?: string; name?: string; args?: unknown; arguments?: unknown };
      const name = obj.tool ?? obj.name;
      const args = (obj.args ?? obj.arguments ?? {}) as Record<string, unknown>;
      if (typeof name === "string" && name) calls.push({ id: `txt_${calls.length}`, name, args: typeof args === "object" && args ? args : {} });
    } catch {
      /* تجاهل */
    }
    return "";
  });

  /* 2) سطر ACT: name  + سطر ARGS: {json} */
  const actRe = /ACT:\s*([a-zA-Z0-9_]+)\s*\nARGS:\s*(\{[\s\S]*?\})\s*(?:\n|$)/g;
  clean = clean.replace(actRe, (_m, name: string, argsJson: string) => {
    try {
      const args = JSON.parse(argsJson) as Record<string, unknown>;
      calls.push({ id: `txt_${calls.length}`, name, args });
    } catch {
      /* تجاهل */
    }
    return "";
  });

  /* 3) fenced json يبدو كنداء أداة */
  const jsonFence = /```json\s*\n([\s\S]*?)```/gi;
  clean = clean.replace(jsonFence, (m, body: string) => {
    try {
      const obj = JSON.parse(body.trim()) as Record<string, unknown>;
      const name = (obj.tool ?? obj.name) as string | undefined;
      if (typeof name === "string" && (obj.args || obj.arguments)) {
        calls.push({ id: `txt_${calls.length}`, name, args: (obj.args ?? obj.arguments) as Record<string, unknown> });
        return "";
      }
    } catch {
      /* عادي */
    }
    return m;
  });

  return { calls, clean: clean.trim() };
}

/* ─────────────────────────── OpenAI wire ─────────────────────────── */

function toOpenAiTools(tools: FnSchemaLite[]): unknown[] {
  return tools.map((t) => ({
    type: "function",
    function: { name: t.name, description: t.description, parameters: t.parameters },
  }));
}

function openAiMessages(messages: AtelierMessage[]): unknown[] {
  return messages.map((m) => {
    if (m.role === "tool") return { role: "tool", tool_call_id: m.name ?? "call_0", content: m.content };
    return { role: m.role, content: m.content };
  });
}

async function callOpenAiWire(
  p: ProviderProfile,
  key: string,
  o: CallOptions,
  model: string,
  useTools: boolean,
  timeoutMs: number,
): Promise<{ text: string; toolCalls: ToolCall[] }> {
  const { signal, done } = abortable(o.signal, timeoutMs);
  try {
    const body: Record<string, unknown> = {
      model,
      messages: openAiMessages(o.messages),
      temperature: o.temperature ?? 0.4,
      max_tokens: o.maxTokens ?? 4096,
    };
    if (useTools && o.tools?.length) {
      body.tools = toOpenAiTools(o.tools);
      body.tool_choice = "auto";
    }
    const res = await fetch(p.url, {
      method: "POST",
      headers: {
        "Content-Type": "application/json",
        Authorization: `Bearer ${key}`,
        ...(p.id === "openrouter" ? { "HTTP-Referer": "https://nexus.dz", "X-Title": "Nexus Atelier" } : {}),
      },
      body: JSON.stringify(body),
      signal,
      cache: "no-store",
    });
    if (!res.ok) {
      const raw = await res.text().catch(() => "");
      throw new HttpErr(res.status, raw.slice(0, 500));
    }
    const data = (await res.json()) as {
      choices?: { message?: { content?: string | null; tool_calls?: { id?: string; function?: { name?: string; arguments?: string } }[] }; finish_reason?: string }[];
    };
    const msg = data.choices?.[0]?.message;
    const toolCalls: ToolCall[] = [];
    for (const tc of msg?.tool_calls ?? []) {
      if (!tc.function?.name) continue;
      let args: Record<string, unknown> = {};
      try {
        args = tc.function.arguments ? (JSON.parse(tc.function.arguments) as Record<string, unknown>) : {};
      } catch {
        args = { _raw: tc.function.arguments ?? "" };
      }
      toolCalls.push({ id: tc.id ?? `oc_${toolCalls.length}`, name: tc.function.name, args });
    }
    return { text: stripCodeFences(msg?.content ?? ""), toolCalls };
  } finally {
    done();
  }
}

/* ─────────────────────────── Gemini wire ─────────────────────────── */

async function callGeminiWire(
  p: ProviderProfile,
  key: string,
  o: CallOptions,
  model: string,
  useTools: boolean,
  timeoutMs: number,
): Promise<{ text: string; toolCalls: ToolCall[] }> {
  const { signal, done } = abortable(o.signal, timeoutMs);
  try {
    const sys = o.messages.filter((m) => m.role === "system").map((m) => m.content).join("\n\n");
    const contents = o.messages
      .filter((m) => m.role === "user" || m.role === "assistant")
      .map((m) => ({ role: m.role === "assistant" ? "model" : "user", parts: [{ text: m.content }] }));
    const body: Record<string, unknown> = {
      contents: contents.length ? contents : [{ role: "user", parts: [{ text: "hi" }] }],
      generationConfig: { temperature: o.temperature ?? 0.4, maxOutputTokens: o.maxTokens ?? 4096 },
    };
    if (sys) body.systemInstruction = { parts: [{ text: sys }] };
    if (useTools && o.tools?.length) {
      body.tools = [{ functionDeclarations: o.tools.map((t) => ({ name: t.name, description: t.description, parameters: t.parameters })) }];
    }
    const res = await fetch(`${p.url}/models/${encodeURIComponent(model)}:generateContent`, {
      method: "POST",
      headers: { "Content-Type": "application/json", "x-goog-api-key": key },
      body: JSON.stringify(body),
      signal,
      cache: "no-store",
    });
    if (!res.ok) {
      const raw = await res.text().catch(() => "");
      throw new HttpErr(res.status, raw.slice(0, 500));
    }
    const data = (await res.json()) as {
      candidates?: { content?: { parts?: { text?: string; functionCall?: { name?: string; args?: Record<string, unknown> } }[] } }[];
    };
    const parts = data.candidates?.[0]?.content?.parts ?? [];
    let text = "";
    const toolCalls: ToolCall[] = [];
    for (const part of parts) {
      if (part.text) text += part.text;
      if (part.functionCall?.name) toolCalls.push({ id: `gm_${toolCalls.length}`, name: part.functionCall.name, args: part.functionCall.args ?? {} });
    }
    return { text: stripCodeFences(text), toolCalls };
  } finally {
    done();
  }
}

/* ─────────────────────────── Anthropic wire ─────────────────────────── */

async function callAnthropicWire(
  p: ProviderProfile,
  key: string,
  o: CallOptions,
  model: string,
  useTools: boolean,
  timeoutMs: number,
): Promise<{ text: string; toolCalls: ToolCall[] }> {
  const { signal, done } = abortable(o.signal, timeoutMs);
  try {
    const sys = o.messages.filter((m) => m.role === "system").map((m) => m.content).join("\n\n");
    const messages = o.messages
      .filter((m) => m.role === "user" || m.role === "assistant")
      .map((m) => ({ role: m.role, content: m.content }));
    const body: Record<string, unknown> = {
      model,
      system: sys || undefined,
      messages: messages.length ? messages : [{ role: "user", content: "hi" }],
      max_tokens: o.maxTokens ?? 4096,
      temperature: o.temperature ?? 0.4,
    };
    if (useTools && o.tools?.length) {
      body.tools = o.tools.map((t) => ({ name: t.name, description: t.description, input_schema: t.parameters }));
    }
    const res = await fetch(p.url, {
      method: "POST",
      headers: {
        "Content-Type": "application/json",
        "x-api-key": key,
        "anthropic-version": "2023-06-01",
      },
      body: JSON.stringify(body),
      signal,
      cache: "no-store",
    });
    if (!res.ok) {
      const raw = await res.text().catch(() => "");
      throw new HttpErr(res.status, raw.slice(0, 500));
    }
    const data = (await res.json()) as {
      content?: { type: string; text?: string; name?: string; input?: Record<string, unknown> }[];
    };
    let text = "";
    const toolCalls: ToolCall[] = [];
    for (const block of data.content ?? []) {
      if (block.type === "text" && block.text) text += block.text;
      if (block.type === "tool_use" && block.name) toolCalls.push({ id: `an_${toolCalls.length}`, name: block.name, args: block.input ?? {} });
    }
    return { text: stripCodeFences(text), toolCalls };
  } finally {
    done();
  }
}

/* ─────────────────────────── الخطأ الموحد ─────────────────────────── */

class HttpErr extends Error {
  status: number;
  constructor(status: number, detail: string) {
    super(`HTTP ${status}: ${detail}`);
    this.status = status;
  }
}

function classifyError(e: unknown): { code: "AUTH" | "RATE" | "MODEL" | "TIMEOUT" | "NET" | "UPSTREAM"; detail: string } {
  if (e instanceof HttpErr) {
    if (e.status === 401 || e.status === 403) return { code: "AUTH", detail: e.message.slice(0, 200) };
    if (e.status === 429) return { code: "RATE", detail: "rate limited" };
    if (e.status === 404 || e.status === 400) return { code: "MODEL", detail: e.message.slice(0, 200) };
    return { code: "UPSTREAM", detail: e.message.slice(0, 200) };
  }
  const msg = e instanceof Error ? e.message : String(e);
  if (/abort|timeout/i.test(msg)) return { code: "TIMEOUT", detail: "timeout" };
  if (/fetch failed|ENOTFOUND|ECONN|network/i.test(msg)) return { code: "NET", detail: msg.slice(0, 160) };
  return { code: "UPSTREAM", detail: msg.slice(0, 200) };
}

/* ─────────────────────────── الواجهة الرئيسية ─────────────────────────── */

/**
 * ينفّذ نداءً واحدًا (بدون أدوات) أو نداء مع أدوات + يعيد الاختيار تلقائيًا
 * بين المزوّدين المتاحين. لا يرمي أبدًا: يعيد ok=false مع تفاصيل المحاولات.
 */
export async function callModel(o: CallOptions): Promise<CallResult> {
  const t0 = Date.now();
  const attempts: CallResult["attempts"] = [];
  const timeout = o.timeoutMs ?? 70_000;
  const list = providerOrder(o.prefer, o.exclude);

  if (!list.length) {
    return {
      ok: false, text: "", toolCalls: [], provider: "none", model: "", ms: 0,
      attempts: [{ provider: "none", status: "NO_KEY", detail: "لا يوجد مزوّد مضبوط. أضف APINEX_API_KEY أو GROQ_API_KEY أو GEMINI_API_KEY." }],
      error: "NO_PROVIDER",
    };
  }

  for (const p of list) {
    const key = firstKey(p.keys);
    if (!key) continue;
    const model = pickModel(p.modelVars, p.models[0]);
    const wantsTools = Boolean(o.tools?.length);
    for (const useTools of wantsTools ? [p.tools, false] : [false]) {
      if (useTools && !p.tools) continue;
      try {
        let out: { text: string; toolCalls: ToolCall[] };
        if (p.wire === "gemini") out = await callGeminiWire(p, key, o, model, useTools, timeout);
        else if (p.wire === "anthropic") out = await callAnthropicWire(p, key, o, model, useTools, timeout);
        else out = await callOpenAiWire(p, key, o, model, useTools, timeout);

        /* بعض المزوّدين يردّون نصًا يحتوي نداءات رغم استخدام الأدوات */
        if (!out.toolCalls.length && useTools && out.text) {
          const parsed = parseTextToolCalls(out.text);
          if (parsed.calls.length) {
            out = { text: parsed.clean, toolCalls: parsed.calls };
          }
        }
        if (!out.text && !out.toolCalls.length) throw new HttpErr(502, "empty completion");

        attempts.push({ provider: p.id, status: useTools ? "OK+TOOLS" : "OK" });
        return {
          ok: true, text: out.text, toolCalls: out.toolCalls, provider: p.id, model,
          ms: Date.now() - t0,
          textProtocol: useTools && !p.tools ? true : !useTools && out.toolCalls.length > 0,
          attempts,
        };
      } catch (e) {
        const c = classifyError(e);
        attempts.push({ provider: p.id, status: c.code, detail: c.detail });
        if (c.code === "AUTH") break; // لا نعيد نفس المزود بمفتاح سيّئ
        // موديل غير صالح: جرّب النموذج التالي في نفس المزود إن وجد
        if (c.code === "MODEL" && p.models.length > 1) continue;
      }
    }
  }

  return {
    ok: false, text: "", toolCalls: [], provider: list[0]?.id ?? "none", model: "", ms: Date.now() - t0,
    attempts,
    error: attempts.map((a) => `${a.provider}:${a.status}`).join(" · ") + ` — أضف مفتاحًا صالحًا في Vercel → Environment Variables.`,
  };
}

/** لقطة تشخيصية للواجهة (بلا كشف المفاتيح). */
export function providerDiagnostics(): { ready: number; total: number; states: ProviderState[] } {
  const states = providerStates();
  return { ready: states.filter((s) => s.ready).length, total: states.length, states };
}
