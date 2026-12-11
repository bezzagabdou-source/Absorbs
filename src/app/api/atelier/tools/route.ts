import { json } from "@/lib/http";
import { verifyRequest } from "@/lib/server-auth";
import { rateLimit } from "@/lib/rate-limit";
import { ATELIER_TOOLS, toolById } from "@/lib/atelier/tools";
import { SKILLS, SKILL_COUNT, groupedSkills } from "@/lib/atelier/skills-index-bridge";
import { ECO_CATEGORIES, ecoStats, launchReady, type Gate } from "@/lib/atelier/ecosystem";
import { providerDiagnostics } from "@/lib/atelier/providers";
import { ATELIER_LIMITS, type ToolContext } from "@/lib/atelier/types";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";
export const maxDuration = 60;

/**
 * GET /api/atelier/tools — كل شيء يحتاجه المستكشف في الواجهة:
 *   tools · skills (114) · ecosystem stats · providers · limits
 *
 * POST /api/atelier/tools — تشغيل أداة واحدة مباشرة (Playground):
 *   { id, args } → { ok, summary, text, files }
 */

export async function GET() {
  const toolCount = ATELIER_TOOLS.length;
  const states = providerDiagnostics();
  const skillsCats = groupedSkills().map((g) => ({
    id: g.cat.id, name: g.cat.name.ar, emoji: g.cat.emoji, count: g.skills.length,
  }));
  return json(200, {
    tools: ATELIER_TOOLS.map((t) => ({
      id: t.id, name: t.name, desc: t.desc, cat: t.cat, side: t.side, example: t.example ?? "",
      args: t.args.map((a) => ({ name: a.name, type: a.type, required: Boolean(a.required), desc: a.desc })),
    })),
    counts: { tools: toolCount, skills: SKILL_COUNT, providers: states.ready, providersTotal: states.total },
    skills: SKILLS.map((s) => ({ id: s.id, cat: s.cat, name: s.name.ar, does: s.does, gate: s.gate, repo: s.repo ?? "", level: s.level ?? 3 })),
    skillCats: skillsCats,
    ecosystem: { ...ecoStats(), categories: ECO_CATEGORIES },
    launch: (["web", "mobile", "desktop", "game", "ai", "data", "api"] as Gate[]).map((g) => ({
      gate: g,
      layers: launchReady(g).map((l) => ({ layer: l.layer, rule: l.rule, repos: l.pick.map((p) => p.id) })),
    })),
    providers: states.states,
    limits: ATELIER_LIMITS,
  });
}

export async function POST(req: Request) {
  const user = await verifyRequest(req);
  if (!user) return json(401, { code: "UNAUTHENTICATED" });
  if (!rateLimit(`atelier-tool:${user.uid}`, 20, 60_000).ok) return json(429, { code: "RATE" });

  let body: { id?: unknown; args?: unknown };
  try {
    body = (await req.json()) as { id?: unknown; args?: unknown };
  } catch {
    return json(400, { code: "BAD_BODY" });
  }
  const id = typeof body.id === "string" ? body.id : "";
  const def = toolById(id);
  if (!def) return json(404, { code: "NO_TOOL", tools: ATELIER_TOOLS.map((t) => t.id) });
  if (def.side === "write" && def.id === "deploy_bundle") {
    /* مسموح: الحزمة تُبنى من مخرجات الجلسة — لكن في Playground لا مخرجات، فتُنشئ ZIP فارغًا */
  }

  const ctx: ToolContext = {
    user_id: user.uid,
    artifacts: [],
    log: () => {},
    maxOut: ATELIER_LIMITS.maxToolOut,
  };

  const t0 = Date.now();
  try {
    const res = await def.run((body.args ?? {}) as Record<string, unknown>, ctx);
    return json(200, {
      ok: res.ok,
      summary: res.summary,
      text: (res.text ?? "").slice(0, 60_000),
      ms: res.ms ?? Date.now() - t0,
      files: (res.files ?? []).map((f) => ({ path: f.path, kind: f.kind, bytes: f.bytes, preview: f.content.slice(0, 1200) })),
    });
  } catch (e) {
    return json(200, { ok: false, summary: "أداة فشلت", text: e instanceof Error ? e.message : "unknown", ms: Date.now() - t0, files: [] });
  }
}
