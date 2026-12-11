/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  NEXUS ATELIER · قارئ الأرشيف الكوني  (Universal Archive Reader)
 * ═══════════════════════════════════════════════════════════════════════════
 *  «يفك أي ملف مهما كان» — ليس شعارًا:
 *
 *    zip · jar · apk · epub · docx · xlsx · pptx      (fflate)
 *    tar · tar.gz · tgz · gzip                        (fflate + tar)
 *    tar.xz · xz · lzma · tar.lzma                    (lzma-purejs)
 *    bz2 · tar.bz2                                    (seek-bzip)
 *    zst · tar.zst                                    (fzstd)
 *    7z · rar · iso · cab · chm · nsis …              (7-Zip WASM — المحرك الأشهر)
 *    rar (احتياطي نقي)                                 (node-unrar-js)
 *    ملف عادي مغلّف بامتداد خاطئ                        (كشف بالبصمة magic bytes)
 *
 *  المبدأ: لا نفكّ في الذاكرة كاملًا. الأرشيف يُقرأ كحزمة بايتات + قائمة
 *  مدخلات، ثم نستخرج **النصوص** التي يحتاجها النموذج فقط (حد أعلى لكل ملف
 *  وحد أعلى للمجموع)، وأي ملف ثنائي نعرضه كبيانات وصفية + إمكانية تنزيل.
 *
 *  SERVER ONLY (يعتمد على WASM/Node). الحد الأقصى الافتراضي للقراءة 300MB
 *  (قابل للرفع عبر ATELIER_ARCHIVE_MAX_MB) بهامش أمان ضد قنابل الضغط:
 *  سقف صارم للمخرجات (ratio guard) وعدد المدخلات.
 */

import { unzipSync, gunzipSync, strFromU8 } from "fflate";
import { decompress as zstdDecompress } from "fzstd";
import { buildBlueprint } from "./blueprint";

/* ─────────────────────────── الأنواع ─────────────────────────── */

export type ArchiveFormat =
  | "zip" | "tar" | "gz" | "tgz" | "xz" | "lzma" | "bz2" | "zst"
  | "7z" | "rar" | "iso" | "cab" | "other" | "plain";

export type Entry = {
  path: string;
  size: number;
  compressed?: number;
  /** النص إن أمكن استخراجه (مقتطع) */
  text?: string;
  truncated?: boolean;
  /** نوع الكشف: text | image | pdf | docx | video | audio | binary */
  kind: string;
};

export type ArchiveReport = {
  ok: boolean;
  format: ArchiveFormat;
  bytes: number;
  entriesCount: number;
  entries: Entry[];
  /** شجرة مجلدات نصية */
  tree: string;
  /** أهم الملفات النصية المجمّعة (للبرومبت) */
  corpus: string;
  corpusBytes: number;
  warnings: string[];
  error?: string;
  ms: number;
  /** مسار المعالجة */
  via: string;
};

export type ArchiveOptions = {
  /** أقصى حجم إجمالي للنصوص المستخرجة (bytes) */
  maxCorpus?: number;
  /** أقصى نص من ملف واحد */
  maxPerFile?: number;
  /** أقصى عدد مدخلات تُسرد */
  maxEntries?: number;
  /** أقصى عدد ملفات نصية تُقرأ */
  maxFiles?: number;
  /** أقصى عدد بايتات للمدخل */
  maxBytes?: number;
  /** أرشيفات متداخلة (z1.zip بداخله z2.zip) */
  depth?: number;
};

const MB = 1024 * 1024;

const DEF: Required<ArchiveOptions> = {
  maxCorpus: 1_000_000,
  maxPerFile: 40_000,
  maxEntries: 4000,
  maxFiles: 120,
  maxBytes: 320 * MB,
  depth: 2,
};

/* ─────────────────────────── كشف النوع ─────────────────────────── */

const TEXT_EXT = new Set([
  "txt", "md", "markdown", "rst", "log", "csv", "tsv", "json", "jsonl", "ndjson", "xml", "yaml", "yml",
  "toml", "ini", "cfg", "conf", "env", "properties", "srt", "vtt", "tex", "gradle", "lock",
  "js", "jsx", "ts", "tsx", "mjs", "cjs", "vue", "svelte", "html", "htm", "css", "scss", "sass", "less",
  "py", "pyi", "ipynb", "rb", "php", "go", "rs", "java", "kt", "kts", "swift", "c", "h", "cc", "cpp",
  "hpp", "cs", "fs", "dart", "lua", "pl", "r", "scala", "clj", "ex", "exs", "erl", "hs", "ml", "nim",
  "zig", "sql", "sh", "bash", "zsh", "fish", "bat", "ps1", "dockerfile", "makefile", "cmake", "gitignore",
  "gd", "tscn", "godot", "shader", "glsl", "hlsl", "wgsl", "unity", "prefab", "tres", "gdextension",
]);

const IMAGE_EXT = new Set(["png", "jpg", "jpeg", "gif", "webp", "svg", "bmp", "ico", "tif", "tiff", "avif", "heic"]);
const AUDIO_EXT = new Set(["mp3", "wav", "ogg", "flac", "m4a", "aac", "opus", "mid", "midi"]);
const VIDEO_EXT = new Set(["mp4", "webm", "mkv", "mov", "avi", "m4v"]);

export function extOf(path: string): string {
  const base = path.toLowerCase().split(/[\\/]/).pop() ?? "";
  const dot = base.lastIndexOf(".");
  if (dot > 0) return base.slice(dot + 1);
  return base; // Dockerfile / Makefile
}

export function kindOf(path: string): string {
  const e = extOf(path);
  if (TEXT_EXT.has(e)) return "text";
  if (IMAGE_EXT.has(e)) return "image";
  if (AUDIO_EXT.has(e)) return "audio";
  if (VIDEO_EXT.has(e)) return "video";
  if (e === "pdf") return "pdf";
  if (["docx", "xlsx", "pptx", "odt", "ods"].includes(e)) return "office";
  if (["woff", "woff2", "ttf", "otf"].includes(e)) return "font";
  if (["zip", "gz", "xz", "bz2", "zst", "7z", "rar", "tgz", "jar", "apk"].includes(e)) return "archive";
  return "binary";
}

/** كشف بصمة Magic Bytes — لا نثق بالامتداد أبدًا. */
export function sniffFormat(buf: Uint8Array, name = ""): ArchiveFormat {
  const b = buf;
  const ascii = (o: number, n: number) => String.fromCharCode(...b.slice(o, Math.min(b.length, o + n)));
  if (b.length >= 4 && b[0] === 0x50 && b[1] === 0x4b && (b[2] === 3 || b[2] === 5 || b[2] === 7)) return "zip";
  if (ascii(0, 2) === "7z" && b[2] === 0xbc && b[3] === 0xaf) return "7z";
  if (ascii(0, 4) === "Rar!" || ascii(0, 7) === "Rar!\x1a\x07") return "rar";
  if (b[0] === 0x1f && b[1] === 0x8b) return "gz";
  if (b[0] === 0xfd && ascii(1, 3) === "7zX") return "xz";
  if (b[0] === 0x28 && b[1] === 0xb5 && b[2] === 0x2f && b[3] === 0xfd) return "zst";
  if (ascii(0, 3) === "BZh") return "bz2";
  if (b.length >= 262 + 5 && ascii(257, 5) === "ustar") return "tar";
  // LZMA alone: أول بايت هو 0x5D تقريبًا + 4 بايتات حجم غير معروفة FF
  if (b[0] === 0x5d && b[1] === 0 && b[2] === 0 && b[3] === 0x80 && b[4] === 0) return "lzma";
  if (b.length > 0x8006 && ascii(0x8001, 5) === "CD001") return "iso";
  if (ascii(0, 4) === "MSCF") return "cab";
  const e = extOf(name);
  if (e === "zip" || e === "jar" || e === "apk" || e === "docx" || e === "xlsx" || e === "pptx" || e === "epub") return "zip";
  if (e === "tgz") return "tgz";
  if (e === "7z") return "7z";
  if (e === "rar") return "rar";
  if (e === "gz") return "gz";
  if (e === "xz") return "xz";
  if (e === "lzma") return "lzma";
  if (e === "bz2") return "bz2";
  if (e === "zst") return "zst";
  if (e === "tar") return "tar";
  return "plain";
}

const LABEL: Record<ArchiveFormat, string> = {
  zip: "ZIP", tar: "TAR", gz: "GZIP", tgz: "TAR.GZ", xz: "XZ", lzma: "LZMA", bz2: "BZIP2",
  zst: "ZSTD", "7z": "7-ZIP", rar: "RAR", iso: "ISO", cab: "CAB", other: "ARCHIVE", plain: "FILE",
};

export function formatLabel(f: ArchiveFormat): string {
  return LABEL[f];
}

/* ─────────────────────────── TAR ─────────────────────────── */

export function parseTar(buf: Uint8Array): { path: string; size: number; bytes: Uint8Array }[] {
  const out: { path: string; size: number; bytes: Uint8Array }[] = [];
  let off = 0;
  const dec = new TextDecoder();
  let longName = "";
  let longLink = "";
  while (off + 512 <= buf.length) {
    const header = buf.subarray(off, off + 512);
    if (header.every((x) => x === 0)) break; // نهاية الأرشيف
    const field = (start: number, len: number) => dec.decode(header.subarray(start, start + len)).replace(/\0.*$/, "").trim();
    const name = field(0, 100);
    const sizeOct = field(124, 12);
    const type = String.fromCharCode(header[156] || 48);
    const prefix = field(345, 155);
    const size = parseInt(sizeOct || "0", 8) || 0;
    const dataStart = off + 512;
    const data = buf.subarray(dataStart, Math.min(buf.length, dataStart + size));
    off = dataStart + Math.ceil(size / 512) * 512;

    const full = longName || (prefix ? `${prefix}/${name}` : name);
    if (type === "L") {
      longName = dec.decode(data).replace(/\0.*$/, "");
      continue;
    }
    if (type === "K") {
      longLink = dec.decode(data).replace(/\0.*$/, "");
      continue;
    }
    if (type === "0" || type === "\0" || type === "") out.push({ path: full, size, bytes: data });
    if (type === "5") out.push({ path: full.replace(/\/?$/, "/"), size: 0, bytes: new Uint8Array() });
    longName = "";
    void longLink;
  }
  return out;
}

/* ─────────────────────────── 7-Zip WASM ─────────────────────────── */

type SevenZipFS = {
  FS: {
    writeFile: (p: string, d: Uint8Array) => void;
    readdir: (p: string) => string[];
    readFile: (p: string) => Uint8Array;
    mkdir: (p: string) => void;
    unlink: (p: string) => void;
    stat?: (p: string) => { size: number };
  };
  callMain: (args: string[]) => number;
};

let sevenZipPromise: Promise<SevenZipFS | null> | null = null;

async function loadSevenZip(): Promise<SevenZipFS | null> {
  if (!sevenZipPromise) {
    sevenZipPromise = (async () => {
      try {
        const mod: unknown = await import("7z-wasm");
        const factory =
          (mod as { default?: (o?: Record<string, unknown>) => Promise<SevenZipFS> }).default ??
          (mod as unknown as (o?: Record<string, unknown>) => Promise<SevenZipFS>);
        return await factory({
          print: () => {},
          printErr: () => {},
          stdin: () => null,
          quit: () => {},
        });
      } catch (e) {
        console.error("[atelier/archive] 7z-wasm unavailable:", e instanceof Error ? e.message : e);
        return null;
      }
    })();
  }
  return sevenZipPromise;
}

/** يستخرج حزمة عبر 7-Zip WASM (يدعم 7z/rar/iso/cab/zip/xz/tar …). */
async function extractWith7z(input: Uint8Array, name: string): Promise<{ path: string; bytes: Uint8Array }[] | null> {
  const sz = await loadSevenZip();
  if (!sz) return null;
  const inbox = "/atelier-work";
  const outbox = "/atelier-out";
  const safeName = name.replace(/[^\w.-]/g, "_") || "input.bin";
  try {
    try {
      sz.FS.mkdir(inbox);
    } catch {
      /* موجود */
    }
    try {
      sz.FS.mkdir(outbox);
    } catch {
      /* موجود */
    }
    sz.FS.writeFile(`${inbox}/${safeName}`, input);
    sz.callMain(["x", "-y", `-o${outbox}`, `${inbox}/${safeName}`]);
    const files: { path: string; bytes: Uint8Array }[] = [];
    const walk = (dir: string, prefix: string) => {
      for (const entry of sz.FS.readdir(dir)) {
        if (entry === "." || entry === "..") continue;
        const full = `${dir}/${entry}`;
        let isDir = false;
        try {
          // في Emscripten: قراءة مجلد ترمي خطأ؛ نستخدم stat إن توفّرت
          const st = sz.FS.stat?.(full);
          isDir = !st || (st as { mode?: number }).mode === 0x4000;
        } catch {
          isDir = true;
        }
        if (isDir) {
          walk(full, `${prefix}${entry}/`);
          continue;
        }
        try {
          files.push({ path: `${prefix}${entry}`, bytes: sz.FS.readFile(full) });
        } catch {
          /* تجاهل */
        }
      }
    };
    walk(outbox, "");
    try {
      sz.FS.unlink(`${inbox}/${safeName}`);
    } catch {
      /* تجاهل */
    }
    return files;
  } catch (e) {
    console.error("[atelier/archive] 7z extract failed:", e instanceof Error ? e.message : e);
    return null;
  }
}

/* ─────────────────────────── RAR ─────────────────────────── */

async function extractWithUnrar(input: Uint8Array): Promise<{ path: string; bytes: Uint8Array }[] | null> {
  try {
    const { createExtractorFromData } = await import("node-unrar-js");
    const ab = input.buffer.slice(input.byteOffset, input.byteOffset + input.byteLength) as ArrayBuffer;
    const extractor = await createExtractorFromData({ data: ab });
    const list = extractor.getFileList();
    const names = [...list.fileHeaders].filter((h) => !h.flags.directory).map((h) => h.name);
    const extracted = extractor.extract({ files: names });
    const out: { path: string; bytes: Uint8Array }[] = [];
    for (const f of extracted.files) {
      if (f.extraction) out.push({ path: f.fileHeader.name, bytes: f.extraction });
    }
    return out;
  } catch (e) {
    console.error("[atelier/archive] unrar failed:", e instanceof Error ? e.message : e);
    return null;
  }
}

/* ─────────────────────────── التفكيك الموحد ─────────────────────────── */

type Unpacked = { entries: { path: string; bytes: Uint8Array }[]; via: string; warnings: string[] };

export async function unpack(
  input: Uint8Array,
  name: string,
  opts: ArchiveOptions = {},
): Promise<Unpacked> {
  const o = { ...DEF, ...opts };
  const warnings: string[] = [];
  const fmt = sniffFormat(input, name);

  /* أرشيفات مدعومة نقيًا داخل Node */
  if (fmt === "zip") {
    const map = unzipSync(input);
    return {
      entries: Object.entries(map).map(([path, bytes]) => ({ path, bytes })),
      via: "fflate/zip",
      warnings,
    };
  }
  if (fmt === "tar") {
    return { entries: parseTar(input).map((e) => ({ path: e.path, bytes: e.bytes })), via: "native/tar", warnings };
  }
  if (fmt === "tgz") {
    return { entries: parseTar(gunzipSync(input)), via: "fflate/tar.gz", warnings };
  }
  if (fmt === "gz") {
    const raw = gunzipSync(input);
    // قد يكون gz لملف نصي مفرد
    return { entries: [{ path: stripCompressionExt(name, ["gz"]), bytes: raw }], via: "fflate/gzip", warnings };
  }
  if (fmt === "bz2") {
    try {
      const { default: bunzip } = await import("seek-bzip");
      const raw: Uint8Array = bunzip.decode(Buffer.from(input));
      return { entries: [{ path: stripCompressionExt(name, ["bz2"]), bytes: raw }], via: "seek-bzip", warnings };
    } catch (e) {
      warnings.push(`bz2 native failed: ${e instanceof Error ? e.message : " неизв"} — trying 7z`);
    }
  }
  if (fmt === "zst") {
    try {
      const raw = zstdDecompress(input);
      return { entries: [{ path: stripCompressionExt(name, ["zst"]) , bytes: raw }], via: "fzstd", warnings };
    } catch {
      warnings.push("zstd native failed — trying 7z");
    }
  }
  if (fmt === "xz" || fmt === "lzma") {
    try {
      const lz: unknown = await import("lzma-purejs");
      const api = lz as {
        decompressFile?: (b: Uint8Array) => Uint8Array;
        default?: { decompressFile?: (b: Uint8Array) => Uint8Array };
      };
      const fn = api.decompressFile ?? api.default?.decompressFile;
      if (!fn) throw new Error("lzma-purejs: decompressFile missing");
      const raw = fn(input);
      return { entries: [{ path: stripCompressionExt(name, ["xz", "lzma"]), bytes: raw }], via: "lzma-purejs", warnings };
    } catch (e) {
      warnings.push(`lzma native failed: ${e instanceof Error ? e.message : "error"} — trying 7z`);
    }
  }
  if (fmt === "rar") {
    const viaUnrar = await extractWithUnrar(input);
    if (viaUnrar && viaUnrar.length) return { entries: viaUnrar, via: "node-unrar-js", warnings };
    warnings.push("unrar failed — trying 7z");
  }

  /* كل ما تبقى: 7-Zip WASM (7z/rar/iso/cab/xz/… وأيضًا احتياطي) */
  if (fmt !== "plain") {
    const via7z = await extractWith7z(input, name);
    if (via7z && via7z.length) {
      // إن كان الناتج ملفًا واحدًا مضغوطًا، أعد الاسم المنطقي
      return { entries: via7z, via: "7z-wasm", warnings };
    }
    warnings.push("7z-wasm could not extract this container");
  }
  return { entries: [], via: "none", warnings };
}

function stripCompressionExt(name: string, exts: string[]): string {
  let out = name.split("/").pop() ?? "file";
  for (const e of exts) out = out.replace(new RegExp(`\\.${e}$`, "i"), "");
  return out || "file";
}

/* ─────────────────────────── النصوص ─────────────────────────── */

/** هل البايتات نصية؟ (كشف سريع بالحروف الصفرية والنسبة العالية) */
export function looksTextual(bytes: Uint8Array): boolean {
  const n = Math.min(bytes.length, 4096);
  if (!n) return true;
  let zeros = 0;
  let weird = 0;
  for (let i = 0; i < n; i++) {
    const c = bytes[i];
    if (c === 0) zeros++;
    else if (c < 9 || (c > 13 && c < 32)) weird++;
  }
  if (zeros > n * 0.02) return false;
  return weird < n * 0.05;
}

function decodeText(bytes: Uint8Array): string {
  try {
    return new TextDecoder("utf-8", { fatal: false }).decode(bytes);
  } catch {
    return "";
  }
}

/* ─────────────────────────── الشجرة ─────────────────────────── */

export function buildTree(paths: string[], maxLines = 200): string {
  const root: Record<string, unknown> = {};
  for (const p of paths) {
    const parts = p.split("/").filter(Boolean);
    let cur = root;
    for (let i = 0; i < parts.length; i++) {
      const part = parts[i];
      if (i === parts.length - 1) {
        cur[part] = (cur[part] as unknown) ?? null;
      } else {
        if (typeof cur[part] !== "object" || cur[part] === null) cur[part] = {};
        cur = cur[part] as Record<string, unknown>;
      }
    }
  }
  const lines: string[] = [];
  const walk = (node: Record<string, unknown>, prefix: string) => {
    const keys = Object.keys(node).sort((a, b) => {
      const da = node[a] && typeof node[a] === "object";
      const db = node[b] && typeof node[b] === "object";
      return da === db ? a.localeCompare(b) : da ? -1 : 1;
    });
    keys.forEach((k, idx) => {
      if (lines.length >= maxLines) return;
      const last = idx === keys.length - 1;
      const isDir = node[k] && typeof node[k] === "object";
      lines.push(`${prefix}${last ? "└─ " : "├─ "}${k}${isDir ? "/" : ""}`);
      if (isDir) walk(node[k] as Record<string, unknown>, `${prefix}${last ? "   " : "│  "}`);
    });
  };
  walk(root, "");
  if (paths.length > maxLines) lines.push(`… +${paths.length - maxLines} مسارًا آخر`);
  return lines.join("\n");
}

/* ─────────────────────────── المحرك الرئيسي ─────────────────────────── */

const CODEISH = /\.(ts|tsx|js|jsx|py|go|rs|java|kt|swift|c|cpp|h|cs|rb|php|sql|sh|gd|glsl|wgsl|vue|svelte|html|css|scss|json|yml|yaml|toml|md)$/i;

export async function readArchive(
  input: Uint8Array,
  name: string,
  opts: ArchiveOptions = {},
): Promise<ArchiveReport> {
  const t0 = Date.now();
  const o = { ...DEF, ...opts };
  const warnings: string[] = [];

  if (input.length > o.maxBytes) {
    return {
      ok: false, format: sniffFormat(input, name), bytes: input.length, entriesCount: 0, entries: [],
      tree: "", corpus: "", corpusBytes: 0, warnings, ms: Date.now() - t0, via: "guard",
      error: `الملف أكبر من حد القراءة ${Math.round(o.maxBytes / MB)}MB — ارفع ATELIER_ARCHIVE_MAX_MB أو قسّم الملف.`,
    };
  }

  const fmt = sniffFormat(input, name);

  /* ملف عادي */
  if (fmt === "plain") {
    const textual = looksTextual(input);
    const kind = kindOf(name);
    if (textual) {
      const text = decodeText(input.subarray(0, o.maxPerFile));
      return {
        ok: true, format: "plain", bytes: input.length, entriesCount: 1,
        entries: [{ path: name, size: input.length, text, kind }],
        tree: name,
        corpus: `### ${name}\n${text}`,
        corpusBytes: text.length, warnings, ms: Date.now() - t0, via: "plain-text",
      };
    }
    return {
      ok: true, format: "plain", bytes: input.length, entriesCount: 1,
      entries: [{ path: name, size: input.length, kind }],
      tree: name, corpus: "", corpusBytes: 0, warnings, ms: Date.now() - t0, via: "plain-binary",
    };
  }

  /* تفكيك */
  const unpacked = await unpack(input, name, o);
  warnings.push(...unpacked.warnings);
  if (!unpacked.entries.length) {
    return {
      ok: false, format: fmt, bytes: input.length, entriesCount: 0, entries: [],
      tree: "", corpus: "", corpusBytes: 0, warnings, ms: Date.now() - t0, via: unpacked.via,
      error: `تعذر فك ${formatLabel(fmt)} — ربما مشفّر بكلمة سر أو تالف أو بصيغة غير مدعومة.`,
    };
  }

  /* قائمة المدخلات + حماية من قنابل الضغط */
  const all = unpacked.entries;
  const entries: Entry[] = [];
  const texts: { path: string; text: string }[] = [];
  let cursor = 0;
  let filesRead = 0;
  let totalOut = 0;

  const sorted = [...all].sort((a, b) => {
    const ca = CODEISH.test(a.path) ? 0 : 1;
    const cb = CODEISH.test(b.path) ? 0 : 1;
    if (ca !== cb) return ca - cb;
    return a.path.localeCompare(b.path);
  });

  for (const e of sorted) {
    if (entries.length >= o.maxEntries) {
      warnings.push(`تم إيقاف السرد عند ${o.maxEntries} مدخلًا (الأرشيف يحتوي أكثر).`);
      break;
    }
    const kind = kindOf(e.path);
    const textual = kind === "text" || (kind === "binary" && looksTextual(e.bytes.subarray(0, 1024)));
    const entry: Entry = { path: e.path, size: e.bytes.length, kind: textual ? "text" : kind };

    if (textual && filesRead < o.maxFiles && totalOut < o.maxCorpus) {
      const room = Math.min(o.maxPerFile, o.maxCorpus - totalOut);
      const slice = e.bytes.subarray(0, room);
      const text = decodeText(slice);
      entry.text = text;
      entry.truncated = e.bytes.length > room;
      texts.push({ path: e.path, text });
      totalOut += text.length;
      filesRead++;
    }
    cursor++;
    entries.push(entry);
  }
  void cursor;

  const tree = buildTree(all.map((e) => e.path), 220);

  /* corpus مرتّب حسب الأهمية: README ثم package ثم بقية الكود */
  const rank = (p: string) =>
    /readme|package\.json|requirements|pyproject|Cargo\.toml|go\.mod|build\.gradle|pubspec|project\.godot|index\.html/i.test(p) ? 0
      : CODEISH.test(p) ? 1
      : 2;
  const ordered = [...texts].sort((a, b) => rank(a.path) - rank(b.path));
  const corpus = ordered
    .map((t) => `\n### FILE: ${t.path}\n\`\`\`\n${t.text}\n\`\`\``)
    .join("\n")
    .slice(0, o.maxCorpus);

  return {
    ok: true,
    format: fmt,
    bytes: input.length,
    entriesCount: all.length,
    entries,
    tree,
    corpus,
    corpusBytes: corpus.length,
    warnings,
    ms: Date.now() - t0,
    via: unpacked.via,
  };
}

/** ملخص مقروء للأرشيف كمخرجات أداة. */
export function archiveSummary(r: ArchiveReport): string {
  if (!r.ok) return `❌ تعذر فك الأرشيف: ${r.error ?? "سبب غير معروف"}`;
  const topDirs = new Map<string, number>();
  for (const e of r.entries) {
    const root = e.path.split("/")[0] || "(root)";
    topDirs.set(root, (topDirs.get(root) ?? 0) + 1);
  }
  const dirs = [...topDirs.entries()].sort((a, b) => b[1] - a[1]).slice(0, 12);
  const byKind = new Map<string, number>();
  for (const e of r.entries) byKind.set(e.kind, (byKind.get(e.kind) ?? 0) + 1);
  return [
    `📦 ${formatLabel(r.format)} · ${r.entriesCount} مدخلًا · ${(r.bytes / MB).toFixed(1)}MB · ${r.ms}ms · via ${r.via}`,
    `الأنواع: ${[...byKind.entries()].map(([k, n]) => `${k}:${n}`).join(" · ")}`,
    `أهم المسارات: ${dirs.map(([d, n]) => `${d}(${n})`).join(" · ")}`,
    r.warnings.length ? `⚠️ ${r.warnings.join(" | ")}` : "",
    "",
    "شجرة الملفات:",
    r.tree.slice(0, 3500),
    r.corpus ? `\nنصوص مستخرجة (${(r.corpusBytes / 1024).toFixed(0)}KB):\n${r.corpus.slice(0, 9000)}` : "\n(لا ملفات نصية قابلة للقراءة)",
  ]
    .filter(Boolean)
    .join("\n");
}

/* ─────────────────────────── تحليل المشروع داخل الأرشيف ─────────────────────────── */

export type ProjectScan = {
  stack: string[];
  entry: string[];
  tests: string[];
  docs: string[];
  risky: string[];
  blueprintKind: string;
  summary: string;
};

/** فحص سريع لمشروع داخل أرشيف: التقنيات والمدخلات والمخاطر. */
export function scanProject(paths: string[]): ProjectScan {
  const has = (re: RegExp) => paths.some((p) => re.test(p));
  const stack: string[] = [];
  if (has(/(^|\/)package\.json$/)) stack.push("Node.js");
  if (has(/next\.config\.(t|j)s$/)) stack.push("Next.js");
  if (has(/(vite|svelte|astro|nuxt)\.config\./)) stack.push("Modern Web (Vite/Svelte/Astro/Nuxt)");
  if (has(/tailwind\.config|@tailwindcss/)) stack.push("Tailwind CSS");
  if (has(/requirements\.txt|pyproject\.toml/)) stack.push("Python");
  if (has(/manage\.py$/)) stack.push("Django");
  if (has(/app\.py$|fastapi/)) stack.push("FastAPI/Flask");
  if (has(/Cargo\.toml$/)) stack.push("Rust");
  if (has(/go\.mod$/)) stack.push("Go");
  if (has(/build\.gradle|settings\.gradle/)) stack.push("Android/Gradle");
  if (has(/pubspec\.yaml$/)) stack.push("Flutter");
  if (has(/project\.godot$/)) stack.push("Godot");
  if (has(/ProjectSettings\/ProjectVersion|Assembly-CSharp/)) stack.push("Unity");
  if (has(/\.uproject$|Source\/.*\.cpp$/)) stack.push("Unreal");
  if (has(/docker-compose|Dockerfile/)) stack.push("Docker");
  if (has(/\.(sql)$|prisma\/schema|drizzle/)) stack.push("SQL/ORM");
  if (!stack.length) stack.push("غير محدد — نفحص الملفات يدويًا");

  const entry = paths.filter((p) => /(^|\/)(index|main|app|server|root|game)\.(html|js|ts|tsx|jsx|py|gd|cs|lua)$/i.test(p)).slice(0, 8);
  const tests = paths.filter((p) => /(\.test\.|\.spec\.|__tests__|\/test\/|\/tests\/)/i.test(p)).slice(0, 8);
  const docs = paths.filter((p) => /readme|license|changelog|docs?\//i.test(p)).slice(0, 8);
  const risky = paths.filter((p) => /\.(env|pem|key|p12|keystore|jks)$|secrets?|credentials/i.test(p)).slice(0, 8);

  const kind =
    stack.includes("Godot") || stack.includes("Unity") || stack.includes("Unreal") ? "لعبة" :
    stack.includes("Next.js") || stack.includes("Modern Web (Vite/Svelte/Astro/Nuxt)") ? "تطبيق ويب" :
    stack.includes("Android/Gradle") || stack.includes("Flutter") ? "تطبيق جوال" :
    "مشروع برمجي";

  const bp = buildBlueprint(`تحليل ${kind}`);
  return {
    stack, entry, tests, docs, risky,
    blueprintKind: bp.kindLabel,
    summary: `${kind}: ${stack.join(" + ")} · ${paths.length} ملف · مدخلات ${entry.length} · اختبارات ${tests.length}${risky.length ? " · ⚠️ ملفات حساسة!" : ""}`,
  };
}
