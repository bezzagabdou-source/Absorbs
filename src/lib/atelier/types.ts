/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  NEXUS ATELIER · الأنواع الأساسية  (v20)
 * ═══════════════════════════════════════════════════════════════════════════
 *  طبقة الأنواع المشتركة بين: مهارات الوكيل (skills) · سجل الأدوات (registry)
 *  · محرك التشغيل (agent) · واجهة المستخدم (atelier UI) · واجهات API.
 *
 *  SERVER + CLIENT: هذا الملف لا يستورد أي شيء — آمن على الطرفين.
 */

/** لغة نصية ثلاثية: عربية · إنجليزية · فرنسية (نفس عُرف `L` في lib/tools). */
export type L = { ar: string; en: string; fr: string };

export const l = (ar: string, en: string, fr = en): L => ({ ar, en, fr });

/* ─────────────────────────── فئات المهارات ─────────────────────────── */

export type SkillCategoryId =
  | "discover"   // اكتشاف وبحث
  | "plan"       // تخطيط وبريف
  | "game"       // ألعاب
  | "web"        // ويب وواجهات
  | "code"       // هندسة برمجيات
  | "android"    // أندرويد (بيئة إنترنت محمولة)
  | "desktop"    // سطح المكتب
  | "data"       // بيانات وتحليل
  | "ai"         // أنظمة ذكاء اصطناعي
  | "devops"     // نشر وتشغيل
  | "docs"       // توثيق
  | "release";   // جودة التسليم

export type SkillCategory = {
  id: SkillCategoryId;
  name: L;
  emoji: string;
  /** الأدوات التي تُشغَّل تلقائيًا حين تُختار مهارة من هذه الفئة */
  engines: string[];
};

export const SKILL_CATEGORIES: SkillCategory[] = [
  { id: "discover", name: l("اكتشاف وبحث", "Discovery", "Découverte"), emoji: "🔎", engines: ["web_search", "ecosystem_scout"] },
  { id: "plan", name: l("تخطيط وبريف", "Planning", "Planification"), emoji: "🗺️", engines: ["plan_todo", "kb_search"] },
  { id: "game", name: l("ألعاب", "Games", "Jeux"), emoji: "🎮", engines: ["game_forge", "forge"] },
  { id: "web", name: l("ويب وواجهات", "Web & UI", "Web & UI"), emoji: "🌐", engines: ["forge", "web_verify"] },
  { id: "code", name: l("هندسة برمجيات", "Software", "Ingénierie"), emoji: "⌨️", engines: ["code_analyze", "code_check"] },
  { id: "android", name: l("أندرويد", "Android", "Android"), emoji: "📱", engines: ["android_env"] },
  { id: "desktop", name: l("سطح المكتب", "Desktop", "Bureau"), emoji: "🖥️", engines: ["desktop_env"] },
  { id: "data", name: l("بيانات وتحليل", "Data", "Données"), emoji: "📊", engines: ["data_tools", "chart_build"] },
  { id: "ai", name: l("أنظمة ذكاء اصطناعي", "AI Systems", "Systèmes IA"), emoji: "🧠", engines: ["model_router", "llm_critique"] },
  { id: "devops", name: l("نشر وتشغيل", "DevOps", "DevOps"), emoji: "🚀", engines: ["deploy_bundle", "github_repo"] },
  { id: "docs", name: l("توثيق", "Documentation", "Documentation"), emoji: "📚", engines: ["doc_build"] },
  { id: "release", name: l("جودة التسليم", "Release quality", "Qualité de livraison"), emoji: "✅", engines: ["release_checklist"] },
];

export function categoryById(id: SkillCategoryId): SkillCategory {
  return SKILL_CATEGORIES.find((c) => c.id === id) ?? SKILL_CATEGORIES[0];
}

/* ─────────────────────────── مهارة ─────────────────────────── */

export type Skill = {
  /** معرّف فريد kebab-case */
  id: string;
  cat: SkillCategoryId;
  /** عنوان مختصر */
  name: L;
  /** ماذا تفعل هذه المهارة بالضبط (سطر واحد) */
  does: string;
  /** بوابة الجودة: لا يُعتبر العمل منجزًا قبل استيفاء هذا الشرط */
  gate: string;
  /** مستودع/مصدر مستوحى أو مطلوب (اختياري) */
  repo?: string;
  /** أدوات إضافية تستدعيها هذه المهارة تحديدًا */
  engines?: string[];
  /** مستوى الاحتراف 1–5 */
  level?: 1 | 2 | 3 | 4 | 5;
};

/* ─────────────────────────── أدوات ─────────────────────────── */

export type ToolArgType = "string" | "number" | "boolean" | "object" | "array";

export type ToolArg = {
  name: string;
  type: ToolArgType;
  required?: boolean;
  desc: string;
  default?: unknown;
};

/** حساسية الأداة: read = لا أثر جانبي · write = تنشئ ملفات/تعدّل · exec = تشغّل كودًا */
export type ToolSide = "read" | "write" | "exec";

export type ToolContext = {
  /** معرّف المستخدم (فارغ = بلا ذاكرة) */
  user_id: string;
  signal?: AbortSignal;
  /** جمع الملفات الناتجة لخزنة المستخدم */
  artifacts: Artifact[];
  /** سجل أحداث للـ trace */
  log: (kind: "info" | "warn" | "error", msg: string) => void;
  /** حد أقصى لحجم مخرجات الأداة النصية (بالبايت) */
  maxOut: number;
};

export type Artifact = {
  path: string;
  content: string;
  kind: "html" | "svg" | "json" | "md" | "txt" | "csv" | "zip" | "bin";
  bytes: number;
};

export type ToolResult = {
  ok: boolean;
  /** ملخص قصير جدًا يظهر في الـ trace */
  summary: string;
  /** النص الكامل الذي يراه النموذج (سيُقتطع إلى maxOut) */
  text?: string;
  /** بيانات منظمة اختيارية (لا تُرسل للنموذج تلقائيًا) */
  data?: unknown;
  /** ملفات ناتجة تُجمع في artifacts */
  files?: Artifact[];
  /** زمن التنفيذ ms */
  ms?: number;
};

export type ToolDef = {
  id: string;
  name: L;
  desc: L;
  cat: string;
  side: ToolSide;
  args: ToolArg[];
  /** مثال استدعاء واحد — يُحقن في البرومبت لتحسين دقة النموذج */
  example?: string;
  run: (args: Record<string, unknown>, ctx: ToolContext) => Promise<ToolResult> | ToolResult;
};

/** مخطط OpenAI-compatible لدالة واحدة (لـ function calling). */
export type FnSchema = {
  type: "function";
  function: {
    name: string;
    description: string;
    parameters: { type: "object"; properties: Record<string, unknown>; required: string[] };
  };
};

/* ─────────────────────────── الأحداث ─────────────────────────── */

export type AtelierEvent =
  | { type: "hello"; protocol: "nexus-atelier/1.0"; job: string }
  | { type: "plan"; steps: string[]; skills: string[] }
  | { type: "status"; ar: string }
  | { type: "thought"; text: string; n: number }
  | { type: "step"; n: number; of: number }
  | { type: "tool_start"; n: number; tool: string; args: Record<string, unknown> }
  | { type: "tool_end"; n: number; tool: string; ok: boolean; ms: number; summary: string; files: number }
  | { type: "model"; model: string }
  | { type: "artifact"; path: string; kind: string; bytes: number }
  | { type: "final"; answer: string; steps: number; ms: number; model: string; artifacts: number; degraded?: boolean }
  | { type: "error"; message: string };

export type AtelierEmit = (e: AtelierEvent) => void;

/* ─────────────────────────── تشغيل ─────────────────────────── */

export type RunMode =
  | "auto"      // الوكيل يختار
  | "research"  // بحث وتقارير
  | "build"     // بناء مشروع/موقع
  | "game"      // صناعة لعبة
  | "code"      // كتابة/مراجعة كود
  | "data"      // تحليل بيانات
  | "archive"   // فك/تحليل أرشيف أو ملفات
  | "chat";     // محادثة سريعة بلا أدوات ثقيلة

export type RunOptions = {
  goal: string;
  mode?: RunMode;
  files?: { name: string; text: string }[];
  userId: string;
  signal?: AbortSignal;
  emit?: AtelierEmit;
  /** أقصى عدد خطوات */
  maxSteps?: number;
  /** ميزانية زمنية ms */
  budgetMs?: number;
  /** تفضيل التوجيه: جودة / سريع / رخيص */
  prefer?: "quality" | "fast" | "cheap";
  /** مهارات مفعّلة (افتراضي: المختارة تلقائيًا) */
  skills?: string[];
  /** تعطيل الوصول للإنترنت */
  offline?: boolean;
  /** معرّف مهمة محفوظة للتتبع */
  jobId?: string;
};

export type RunResult = {
  answer: string;
  steps: number;
  ms: number;
  model: string;
  artifacts: Artifact[];
  trace: { n: number; tool: string; ok: boolean; summary: string; ms: number }[];
  degraded: boolean;
};

/* ─────────────────────────── حدود النظام ─────────────────────────── */

export const ATELIER_LIMITS = {
  /** أقصى هدف نصي */
  maxGoal: 8000,
  /** خطوات افتراضية */
  steps: 10,
  /** خطوات قصوى */
  maxSteps: 18,
  /** ميزانية افتراضية */
  budgetMs: 105_000,
  /** ميزانية قصوى */
  maxBudgetMs: 280_000,
  /** مخرجات أداة واحدة كما يراها النموذج */
  maxToolOut: 14_000,
  /** ملف مرفق نصي */
  maxFileText: 240_000,
  /** مجموع المرفقات */
  maxAttachTotal: 1_200_000,
  /** ملفات ناتجة */
  maxArtifacts: 40,
} as const;

/** مقياس بايت مقروء */
export function humanBytes(n: number): string {
  if (!Number.isFinite(n) || n < 0) return "0 B";
  const u = ["B", "KB", "MB", "GB"];
  let i = 0;
  let v = n;
  while (v >= 1024 && i < u.length - 1) {
    v /= 1024;
    i++;
  }
  return `${v >= 10 || i === 0 ? Math.round(v) : v.toFixed(1)} ${u[i]}`;
}
