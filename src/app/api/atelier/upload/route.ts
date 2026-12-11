import { json } from "@/lib/http";
import { verifyRequest } from "@/lib/server-auth";
import { rateLimit } from "@/lib/rate-limit";
import { after } from "next/server";
import { pool } from "@/db";
import { ensureSchema } from "@/db/ensure-schema";
import { readArchive, archiveSummary, scanProject, formatLabel, sniffFormat } from "@/lib/atelier/archive";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";
export const maxDuration = 300;

/**
 * POST /api/atelier/upload — رفع ملف/أرشيف حتى 300MB وفكّه على الخادم.
 *
 * لماذا هنا وليس في السيرفر أكشن؟ Server Actions محدودة بحجم body ~4.5MB على
 * Vercel؛ Route Handler يستقبل حتى 300MB (حد Hobby) ويمرر البايتات كما هي.
 *
 * الاستجابة: تقرير فوري (شجرة/نصوص/تكلفة) + معرّف المستند المحفوظ.
 */

const MB = 1024 * 1024;

function maxBytes(): number {
  const env = Number(process.env.ATELIER_ARCHIVE_MAX_MB);
  const mb = Number.isFinite(env) && env >= 10 ? Math.min(env, 500) : 300;
  return mb * MB;
}

export async function POST(req: Request) {
  const user = await verifyRequest(req);
  if (!user) return json(401, { code: "UNAUTHENTICATED" });
  if (!rateLimit(`atelier-up:${user.uid}`, 12, 60_000).ok) return json(429, { code: "RATE" });

  const limit = maxBytes();
  const declared = Number(req.headers.get("content-length") || 0);
  if (declared > limit + 2 * MB) {
    return json(413, {
      code: "TOO_BIG",
      message: `الحد الحالي ${Math.round(limit / MB)}MB. ارفع ATELIER_ARCHIVE_MAX_MB في Vercel (حتى 500) أو قسّم الملف.`,
    });
  }

  const name = decodeURIComponent(req.headers.get("x-file-name") ?? "upload.bin").slice(0, 240);
  let buf: ArrayBuffer;
  try {
    buf = await req.arrayBuffer();
  } catch {
    return json(400, { code: "READ_FAILED" });
  }
  const bytes = new Uint8Array(buf);
  if (!bytes.length) return json(400, { code: "EMPTY" });
  if (bytes.length > limit) return json(413, { code: "TOO_BIG", maxMb: Math.round(limit / MB) });

  const t0 = Date.now();
  const report = await readArchive(bytes, name, {
    maxCorpus: 1_500_000,
    maxPerFile: 60_000,
    maxEntries: 6000,
    maxFiles: 160,
    maxBytes: limit,
  });

  const scan = report.ok ? scanProject(report.entries.map((e) => e.path)) : null;
  const summary = archiveSummary(report);
  const payload = {
    ok: report.ok,
    name,
    format: formatLabel(report.format),
    formatId: sniffFormat(bytes, name),
    bytes: bytes.length,
    entries: report.entriesCount,
    via: report.via,
    ms: report.ms,
    warnings: report.warnings,
    error: report.error,
    tree: report.tree.slice(0, 40_000),
    summary: summary.slice(0, 60_000),
    corpus: report.corpus.slice(0, 400_000),
    scan,
    docId: "",
    stored: false,
  };

  /* حفظ المستند لاستخدامه لاحقًا في المحادثة (نص + شجرة + تقرير) */
  const saveId = req.headers.get("x-save") !== "0";
  if (report.ok && saveId) {
    try {
      await ensureSchema();
      const r = await pool.query(
        `insert into barq.atelier_docs (user_id, name, format, bytes, entries, summary, tree, corpus, report)
         values ($1,$2,$3,$4,$5,$6,$7,$8,$9) returning id`,
        [
          user.uid,
          name,
          report.format,
          bytes.length,
          report.entriesCount,
          summary.slice(0, 60_000),
          report.tree.slice(0, 60_000),
          report.corpus.slice(0, 400_000),
          JSON.stringify({ warnings: report.warnings, via: report.via, ms: report.ms, format: report.format }),
        ],
      );
      payload.docId = String((r.rows[0] as { id: string }).id);
      payload.stored = true;
    } catch (e) {
      console.error("[atelier/upload] store failed:", e instanceof Error ? e.message : e);
    }
  }

  /* تنظيف معرّفات قديمة (أكثر من 60 مستندًا) — بلا حجب الاستجابة */
  if (payload.stored) {
    after(async () => {
      try {
        await pool.query(
          `delete from barq.atelier_docs where user_id = $1 and id not in (
             select id from barq.atelier_docs where user_id = $1 order by created_at desc limit 60
           )`,
          [user.uid],
        );
      } catch {
        /* غير حرج */
      }
    });
  }

  console.log(`[atelier/upload] ${name} ${(bytes.length / MB).toFixed(1)}MB → ${report.format}/${report.entriesCount} in ${Date.now() - t0}ms`);
  return json(200, payload);
}

/** GET — آخر المستندات المرفوعة. */
export async function GET(req: Request) {
  const user = await verifyRequest(req);
  if (!user) return json(401, { code: "UNAUTHENTICATED" });
  try {
    await ensureSchema();
    const r = await pool.query(
      `select id, name, format, bytes, entries, created_at
       from barq.atelier_docs where user_id = $1 order by created_at desc limit 30`,
      [user.uid],
    );
    return json(200, { docs: r.rows });
  } catch (e) {
    console.error("[atelier/upload] list:", e instanceof Error ? e.message : e);
    return json(200, { docs: [] });
  }
}

/** DELETE ?id=… — حذف مستند (أو الكل بـ ?all=1). */
export async function DELETE(req: Request) {
  const user = await verifyRequest(req);
  if (!user) return json(401, { code: "UNAUTHENTICATED" });
  const u = new URL(req.url);
  const all = u.searchParams.get("all") === "1";
  const id = u.searchParams.get("id") ?? "";
  if (!all && !/^[0-9a-f-]{36}$/i.test(id)) return json(400, { code: "BAD_ID" });
  try {
    await ensureSchema();
    if (all) await pool.query(`delete from barq.atelier_docs where user_id = $1`, [user.uid]);
    else await pool.query(`delete from barq.atelier_docs where user_id = $1 and id = $2`, [user.uid, id]);
    return json(200, { ok: true });
  } catch (e) {
    console.error("[atelier/upload] delete:", e instanceof Error ? e.message : e);
    return json(500, { code: "DELETE_FAILED" });
  }
}
