import { json } from "@/lib/http";
import { verifyRequest } from "@/lib/server-auth";
import {
  ECOSYSTEM, ECO_CATEGORIES, ecoStats, launchReady, topRepos, refreshTop, githubEnabled, repoHealth,
  type Gate,
} from "@/lib/atelier/ecosystem";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";
export const maxDuration = 60;

const GATES: Gate[] = ["web", "mobile", "desktop", "game", "ai", "data", "api"];

/**
 * GET /api/atelier/ecosystem
 *   ?live=1      → تحديث نجوم/رخص أفضل المستودعات من GitHub (يتطلب GITHUB_TOKEN؛ بلا توكن: rate limit)
 *   ?gate=game   → تصفية بحسب البوابة
 *   ?top=12      → أفضل N
 */
export async function GET(req: Request) {
  const user = await verifyRequest(req);
  if (!user) return json(401, { code: "UNAUTHENTICATED" });

  const u = new URL(req.url);
  const live = u.searchParams.get("live") === "1";
  const gate = GATES.find((g) => g === u.searchParams.get("gate"));
  const top = Math.min(24, Math.max(4, Number(u.searchParams.get("top") ?? 12) || 12));

  let updated: Record<string, { stars: number; license: string; pushedAt: string; fromCache: boolean }> = {};
  let health: { checked: number; offline: boolean; oldestPush: string } | null = null;
  if (live) {
    const list = await refreshTop(gate, Math.min(10, top));
    updated = Object.fromEntries(list.map((r) => [r.id.toLowerCase(), { stars: r.stars, license: r.license, pushedAt: r.pushedAt, fromCache: r.fromCache }]));
    health = await repoHealth();
  }

  return json(200, {
    github: githubEnabled(),
    stats: ecoStats(),
    categories: ECO_CATEGORIES,
    gates: GATES.map((g) => {
      const layers = launchReady(g);
      return {
        gate: g,
        layers: layers.map((l) => ({ layer: l.layer, rule: l.rule, repos: l.pick.map((p) => ({ id: p.id, name: p.name, license: p.license, stars: p.stars })) })),
        top: topRepos(g, 4).map((p) => p.id),
      };
    }),
    repos: ECOSYSTEM.map((r) => ({
      id: r.id, name: r.name, cat: r.cat, stars: updated[r.id.toLowerCase()]?.stars ?? r.stars,
      license: updated[r.id.toLowerCase()]?.license ?? r.license,
      what: r.what, why: r.why, gates: r.gates, risk: r.risk ?? "", url: r.url,
      pushedAt: updated[r.id.toLowerCase()]?.pushedAt ?? "",
    })).sort((a, b) => b.stars - a.stars),
    health,
  });
}
