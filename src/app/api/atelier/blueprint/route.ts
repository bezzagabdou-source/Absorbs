import { json } from "@/lib/http";
import { verifyRequest } from "@/lib/server-auth";
import { buildBlueprint, blueprintMarkdown, detectBlueprintKind, KIND_LABEL, type BlueprintKind } from "@/lib/atelier/blueprint";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";
export const maxDuration = 60;

/**
 * POST /api/atelier/blueprint — يولّد بريفًا تنفيذيًا deterministic من طلب حر.
 * body: { goal, kind? } → { blueprint, markdown }
 */
export async function POST(req: Request) {
  const user = await verifyRequest(req);
  if (!user) return json(401, { code: "UNAUTHENTICATED" });
  let body: { goal?: unknown; kind?: unknown };
  try {
    body = (await req.json()) as { goal?: unknown; kind?: unknown };
  } catch {
    return json(400, { code: "BAD_BODY" });
  }
  const goal = typeof body.goal === "string" ? body.goal.trim().slice(0, 4000) : "";
  if (!goal) return json(400, { code: "BAD_GOAL" });
  const kinds = Object.keys(KIND_LABEL) as BlueprintKind[];
  const kind = kinds.find((k) => k === body.kind) ?? detectBlueprintKind(goal);
  const bp = buildBlueprint(goal, kind);
  return json(200, { blueprint: bp, markdown: blueprintMarkdown(bp) });
}

export async function GET() {
  return json(200, { kinds: KIND_LABEL });
}
