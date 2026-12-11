import { json } from "@/lib/http";
import { rateLimit } from "@/lib/rate-limit";
import { toolById } from "@/lib/atelier/tools";
import { ATELIER_LIMITS, type ToolContext } from "@/lib/atelier/types";
import { ATELIER_TOOLS } from "@/lib/atelier/tools";
import { providerDiagnostics } from "@/lib/atelier/providers";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";
export const maxDuration = 60;

/**
 * POST /api/atelier/public — مختبر حيّ بدون حساب (Demo Playground)
 *
 * لماذا: المشروع كان محميًا بالكامل خلف تسجيل الدخول، فلا يمكن لأي زائر
 * أن يرى الوكيل يعمل. هذا المسار يعرض القدرة الحقيقية (أدوات حقيقية، مخرجات
 * حقيقية) بقيود صارمة:
 *
 *  · الأدوات الجنوبية فقط (قراءة/توليد Content-Type) — لا تنفيذ أوامر ولا كتابة.
 *  · حد معدّل بالـ IP: 12 عملية / 10 دقائق، وحجم مخرجات أصغر.
 *  · لا مفاتيح ولا أسرار في الرد: `providers` أسماء الحالة فقط.
 *
 * GET — بطاقة القدرات (counts + المزوّدات) بلا أي عملية.
 */

/** أدوات آمنة يمكن كشفها للعامة — لا كتابة على القرص ولا شبكة خاصة. */
const PUBLIC_TOOLS = new Set([
  "blueprint",
  "plan_todo",
  "kb_search",
  "architecture",
  "forge",
  "game_forge",
  "doc_build",
  "android_env",
  "desktop_env",
  "code_analyze",
  "code_check",
  "data_tools",
  "chart_build",
  "ecosystem_scout",
  "read_page",
  "web_search",
]);

function clientIp(req: Request): string {
  const f = req.headers.get("x-forwarded-for") ?? "";
  const first = f.split(",")[0]?.trim();
  return first || req.headers.get("x-real-ip")?.trim() || "anon";
}

export async function GET() {
  const d = providerDiagnostics();
  return json(200, {
    ok: true,
    public: true,
    publicTools: ATELIER_TOOLS.filter((t) => PUBLIC_TOOLS.has(t.id)).length,
    totalTools: ATELIER_TOOLS.length,
    providers: { ready: d.ready, total: d.total, states: d.states.map((s) => ({ id: s.id, ready: s.ready })) },
    limits: { maxOut: Math.min(ATELIER_LIMITS.maxToolOut, 12_000), maxFiles: 4 },
  });
}

export async function POST(req: Request) {
  const ip = clientIp(req);
  const rl = rateLimit(`atelier-public:${ip}`, 12, 10 * 60_000);
  if (!rl.ok) return json(429, { code: "RATE", retryAfter: rl.retryAfter, hint: "جرّب بعد قليل أو سجّل الدخول لمعدل أعلى." });

  let body: { id?: unknown; args?: unknown };
  try {
    body = (await req.json()) as { id?: unknown; args?: unknown };
  } catch {
    return json(400, { code: "BAD_BODY" });
  }

  const id = typeof body.id === "string" ? body.id : "";
  const def = toolById(id);
  if (!def) return json(404, { code: "NO_TOOL" });
  if (!PUBLIC_TOOLS.has(def.id)) {
    return json(403, { code: "LOGIN_REQUIRED", hint: "هذه الأداة تحتاج حسابًا — المختبر العام يعرض الأدوات الآمنة فقط." });
  }

  const ctx: ToolContext = {
    user_id: `public:${ip}`,
    artifacts: [],
    log: () => {},
    maxOut: Math.min(ATELIER_LIMITS.maxToolOut, 12_000),
  };

  const t0 = Date.now();
  try {
    const res = await def.run((body.args ?? {}) as Record<string, unknown>, ctx);
    return json(200, {
      ok: res.ok,
      summary: res.summary,
      text: (res.text ?? "").slice(0, 20_000),
      ms: res.ms ?? Date.now() - t0,
      files: (res.files ?? []).slice(0, 4).map((f) => ({
        path: f.path,
        kind: f.kind,
        bytes: f.bytes,
        preview: f.content.slice(0, 900),
      })),
    });
  } catch (e) {
    return json(200, {
      ok: false,
      summary: "الأداة تعذّرت",
      text: e instanceof Error ? e.message : "unknown",
      ms: Date.now() - t0,
      files: [],
    });
  }
}
