import { json } from "@/lib/http";
import { verifyRequest } from "@/lib/server-auth";
import { rateLimit } from "@/lib/rate-limit";
import { runAtelier } from "@/lib/atelier/agent";
import type { AtelierEvent, RunMode } from "@/lib/atelier/types";
import { ATELIER_LIMITS } from "@/lib/atelier/types";
import { pool } from "@/db";
import { ensureSchema } from "@/db/ensure-schema";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";
export const maxDuration = 300;

const enc = new TextEncoder();
const MODES: RunMode[] = ["auto", "research", "build", "game", "code", "data", "archive", "chat"];

/**
 * POST /api/atelier/run — يشغّل وكيل ATELIER ويعيد NDJSON حيًا.
 *
 * body: { goal, mode?, skills?, files?, prefer?, maxSteps?, offline?, save? }
 * lines: {"type":"hello"|"plan"|"status"|"step"|"tool_start"|"tool_end"|"model"|"artifact"|"final"|"error", …}
 */
export async function POST(req: Request) {
  const user = await verifyRequest(req);
  if (!user) return json(401, { code: "UNAUTHENTICATED" });
  if (!rateLimit(`atelier:${user.uid}`, 10, 60_000).ok) return json(429, { code: "RATE" });

  let body: Record<string, unknown>;
  try {
    body = (await req.json()) as Record<string, unknown>;
  } catch {
    return json(400, { code: "BAD_BODY" });
  }

  const goal = typeof body.goal === "string" ? body.goal.trim().slice(0, ATELIER_LIMITS.maxGoal) : "";
  if (goal.length < 2) return json(400, { code: "BAD_GOAL" });

  const mode = MODES.includes(body.mode as RunMode) ? (body.mode as RunMode) : "auto";
  const skills = Array.isArray(body.skills) ? (body.skills as unknown[]).filter((s): s is string => typeof s === "string").slice(0, 24) : [];
  const files = Array.isArray(body.files)
    ? (body.files as unknown[])
        .filter((f): f is { name: string; text: string } => !!f && typeof f === "object" && typeof (f as { name?: unknown }).name === "string" && typeof (f as { text?: unknown }).text === "string")
        .slice(0, 8)
        .map((f) => ({ name: f.name.slice(0, 240), text: f.text.slice(0, ATELIER_LIMITS.maxFileText) }))
    : [];
  const prefer = body.prefer === "fast" || body.prefer === "cheap" ? body.prefer : "quality";
  const offline = body.offline === true;
  const maxSteps = typeof body.maxSteps === "number" ? body.maxSteps : undefined;
  const save = body.save !== false;

  const ctl = new AbortController();
  req.signal.addEventListener("abort", () => ctl.abort(), { once: true });

  const stream = new ReadableStream<Uint8Array>({
    async start(c) {
      const send = (e: AtelierEvent | Record<string, unknown>) => {
        try {
          c.enqueue(enc.encode(JSON.stringify(e) + "\n"));
        } catch {
          /* العميل أغلق الاتصال */
        }
      };
      const t0 = Date.now();
      try {
        const result = await runAtelier({
          goal, mode, skills, files, prefer, offline, maxSteps,
          userId: user.uid,
          signal: ctl.signal,
          jobId: `${Date.now().toString(36)}`,
          emit: (e) => {
            send(e);
            if (e.type === "final") {
              // حُفظ أدناه
            }
          },
        });

        if (save) {
          try {
            await ensureSchema();
            await pool.query(
              `insert into barq.atelier_runs (user_id, goal, mode, ok, degraded, steps, model, ms, artifacts, skills, answer, trace)
               values ($1,$2,$3,$4,$5,$6,$7,$8,$9,$10,$11,$12)`,
              [
                user.uid,
                goal.slice(0, 4000),
                mode,
                result.answer.length > 0,
                result.degraded,
                result.steps,
                result.model.slice(0, 120),
                result.ms,
                result.artifacts.length,
                skills.length,
                result.answer.slice(0, 120_000),
                JSON.stringify(result.trace.slice(0, 60)),
              ],
            );
          } catch (e) {
            console.error("[atelier] save run failed:", e instanceof Error ? e.message : e);
          }
        }

        /* بعض المسارات الحتمية لا ترسل final — نضمن حدث نهاية واحدًا للعميل */
        send({ type: "final", answer: result.answer, steps: result.steps, ms: result.ms, model: result.model, artifacts: result.artifacts.length, degraded: result.degraded });
        void t0;
      } catch (e) {
        const message = e instanceof Error ? e.message.slice(0, 240) : "atelier crashed";
        console.error("[atelier] run error:", message);
        send({ type: "error", message });
      } finally {
        try {
          c.close();
        } catch {
          /* مغلق */
        }
      }
    },
  });

  return new Response(stream, {
    headers: {
      "Content-Type": "application/x-ndjson; charset=utf-8",
      "Cache-Control": "no-cache, no-transform",
      Connection: "keep-alive",
      "X-Accel-Buffering": "no",
    },
  });
}
