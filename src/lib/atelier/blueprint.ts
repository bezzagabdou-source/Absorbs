/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  NEXUS ATELIER · محرك المخططات (Blueprint Engine)
 * ═══════════════════════════════════════════════════════════════════════════
 *  يحوّل طلبًا حرًا (بالعربية/الدارجة/الفرنسية/الإنجليزية) إلى **بريف تنفيذي
 *  كامل** بنيويًا: شخصيات، ميزات MVP، خارج النطاق، نموذج بيانات، شاشات،
 *  تقنيات، أول معلم، معايير قبول، مخاطر، ومقاييس نجاح.
 *
 *  لماذا؟ لأن أفضل مشاريع العالم تبدأ بوثيقة، لا بواجهة. هذا الملف يعطي
 *  الوكيل (والواجهة) نفس الوثيقة deterministic — بلا نموذج، بلا إنترنت،
 *  في أقل من 10ms — ثم يثريها النموذج بعد ذلك.
 *
 *  نقيّ 100%: لا imports خارجية، آمن على الخادم والمتصفح.
 */

export type BlueprintKind =
  | "game-fps" | "game-racing" | "game-platformer" | "game-puzzle"
  | "ecommerce" | "dashboard" | "saas" | "api" | "rag-chat" | "chatbot"
  | "mobile" | "portfolio" | "blog" | "landing" | "tool" | "social"
  | "education" | "crud" | "generic";

export type BlueprintSection = {
  id: string;
  title: string;
  /** بنود Markdown جاهزة للعرض والنسخ */
  items: string[];
  /** جملة واحدة تلخّص القسم */
  oneLiner: string;
};

export type Blueprint = {
  kind: BlueprintKind;
  kindLabel: string;
  title: string;
  goal: string;
  stack: string[];
  sections: BlueprintSection[];
  /** معايير قبول قابلة للاختبار */
  acceptance: string[];
  /** مخاطر مرتبة */
  risks: { risk: string; mitigation: string }[];
  /** تقدير P50/P90 بالساعات (لبناء V1 بواسطة وكيل) */
  estimate: { p50: number; p90: number; hidden: string };
  /** مهارات ATELIER المقترحة لهذا النوع */
  skills: string[];
  /** كلمات دارجة/عربية مبسّطة للعرض */
  summaryAr: string;
};

/* ─────────────────────────── الاستخراج ─────────────────────────── */

const STOP_TITLE = /^(اصنع|اعمل|بني|ابنِ|سوي|دير|انشئ|أنشئ|أريد|اريد|بغيت|بغا|حاب|نحب|please|create|build|make|design|une?|je veux)\s+/i;

function extractTitle(goal: string, kind: BlueprintKind): string {
  const quoted = /["«“](.{2,60})["»”]/.exec(goal)?.[1]?.trim();
  if (quoted) return quoted;
  const m = /(?:اسمه|اسمها|باسم|يسمى|called|named|موقع|لعبة|تطبيق|game|app)\s+([A-Za-z0-9\u0600-\u06FF][\w\u0600-\u06FF-]{1,30})/i.exec(goal);
  if (m) return m[1];
  const label: Record<BlueprintKind, string> = {
    "game-fps": "NEON STRIKE",
    "game-racing": "APEX DRIFT",
    "game-platformer": "SKY RUNNER",
    "game-puzzle": "PIXEL MIND",
    ecommerce: "SOUK",
    dashboard: "PULSE",
    saas: "NOVA",
    api: "CORE API",
    "rag-chat": "SAGE",
    chatbot: "NED",
    mobile: "QAHWA",
    portfolio: "PORTFOLIO",
    blog: "JOURNAL",
    landing: "LAUNCH",
    tool: "TOOLBOX",
    social: "CIRCLE",
    education: "USTAD",
    crud: "ADMIN",
    generic: "PROJECT",
  };
  return label[kind];
}

const KIND_RULES: { re: RegExp; kind: BlueprintKind }[] = [
  { re: /fps|شوتر|تصويب|sniper|battle royale|باتل رويال/i, kind: "game-fps" },
  { re: /سباق|racing|drift|سيارات|car game|rally/i, kind: "game-racing" },
  { re: /منصات|platformer|jump|قفز|ماريو/i, kind: "game-platformer" },
  { re: /بازل|puzzle|أحجية|لغز|match[- ]?3|سودوكو|sudoku/i, kind: "game-puzzle" },
  { re: /متجر|تجارة|e-?commerce|shop|بيع|منتجات|سوق|marketplace/i, kind: "ecommerce" },
  { re: /لوحة|dashboard|تحليلات|analytics|إدارة|admin|KPI|تقارير/i, kind: "dashboard" },
  { re: /saas|اشتراك|subscription|منصة أعمال|multi[- ]?tenant/i, kind: "saas" },
  { re: /api|backend|خادم|endpoint|microservice|rest|graphql/i, kind: "api" },
  { re: /rag|استرجاع|معرفة|knowledge|اسأل ملفاتي|اسأل مستنداتي|vector|تضمين/i, kind: "rag-chat" },
  { re: /شات|chatbot|روبوت محادثة|chatbot|دردشة|بوت|assistant|مساعد/i, kind: "chatbot" },
  { re: /تطبيق|mobile|أندرويد|اندرويد|android|ios|هاتف/i, kind: "mobile" },
  { re: /بورتفوليو|portfolio|معرض أعمال|cv|سيرة/i, kind: "portfolio" },
  { re: /مدونة|blog|مقالات|articles/i, kind: "blog" },
  { re: /landing|صفحة هبوط|هبوط|تعريفية|product page/i, kind: "landing" },
  { re: /أداة|tool|آلة حاسبة|calculator|converter|محول/i, kind: "tool" },
  { re: /تواصل اجتماعي|social|شبكة اجتماعية|community|مجتمع/i, kind: "social" },
  { re: /تعليم|education|lms|دورة|دورات|كورس|course|أكاديمية/i, kind: "education" },
  { re: /إدارة مخزون|crud|سجلات|records|مخزون|inventory/i, kind: "crud" },
  { re: /لعبة|game|jeu|لعبة 3d|3d game/i, kind: "game-platformer" },
];

export function detectBlueprintKind(goal: string): BlueprintKind {
  for (const r of KIND_RULES) if (r.re.test(goal)) return r.kind;
  return "generic";
}

export const KIND_LABEL: Record<BlueprintKind, string> = {
  "game-fps": "لعبة إطلاق نار FPS",
  "game-racing": "لعبة سباق سيارات",
  "game-platformer": "لعبة منصات",
  "game-puzzle": "لعبة ألغاز",
  ecommerce: "متجر إلكتروني",
  dashboard: "لوحة تحليلات",
  saas: "منصة SaaS",
  api: "واجهة API",
  "rag-chat": "مساعد مستندات RAG",
  chatbot: "روبوت محادثة",
  mobile: "تطبيق جوال",
  portfolio: "بورتفوليو",
  blog: "مدونة",
  landing: "صفحة هبوط",
  tool: "أداة ويب",
  social: "شبكة مجتمع",
  education: "منصة تعليم",
  crud: "نظام إدارة سجلات",
  generic: "مشروع رقمي",
};

/* ─────────────────────────── الألوان واللغة ─────────────────────────── */

const COLORS: Record<string, string> = {
  أزرق: "#3b82f6", blue: "#3b82f6", أحمر: "#ef4444", red: "#ef4444",
  أخضر: "#22c55e", green: "#22c55e", بنفسجي: "#8b5cf6", purple: "#8b5cf6",
  ذهبي: "#f59e0b", gold: "#f59e0b", amber: "#f59e0b", برتقالي: "#f97316", orange: "#f97316",
  وردي: "#ec4899", pink: "#ec4899", سماوي: "#06b6d4", cyan: "#06b6d4",
  أسود: "#0f172a", black: "#0f172a", أبيض: "#f8fafc", white: "#f8fafc",
};

function extractPalette(goal: string): string[] {
  const out: string[] = [];
  for (const [k, v] of Object.entries(COLORS)) if (new RegExp(k, "i").test(goal) && !out.includes(v)) out.push(v);
  if (!out.length) out.push("#d97757", "#181816", "#f3f3ee"); // هوية Nexus الافتراضية
  return out.slice(0, 3);
}

function extractLang(goal: string): "ar" | "fr" | "en" {
  if (/fran[cç]ais|french|en fran|بالفرنسية/i.test(goal)) return "fr";
  if (/\benglish\b|بالإنجليزية|in english/i.test(goal)) return "en";
  return "ar";
}

/* ─────────────────────────── وصفات البريف ─────────────────────────── */

type Recipe = {
  stack: string[];
  personas: string[];
  mvp: string[];
  nonGoals: string[];
  data: string[];
  screens: string[];
  m1: string[];
  metrics: string[];
  risks: { risk: string; mitigation: string }[];
  acceptance: string[];
  skills: string[];
  p50: number;
  p90: number;
};

const CORE_QUALITY: string[] = [
  "أداء: تفاعل أول < 1s على 4G و60fps للحركة",
  "إتاحة: تباين ≥ 4.5، تنقل كامل بلوحة المفاتيح",
  "عربي أولًا: RTL سليم بلا قصّ حروف، خط مناسب",
  "مسؤول: يعمل على شاشة 360px حتى 1440px",
];

function recipe(kind: BlueprintKind): Recipe {
  switch (kind) {
    case "game-fps":
      return {
        stack: ["HTML5 Canvas + WebGL", "Three.js للمشهد 3D", "WebAudio مولّد للأصوات (بلا ملفات)", "Vite + TypeScript"],
        personas: ["لاعب كاجوال 5–10د/جلسة على الهاتف", "لاعب محترف يريد ضبط حساسية", "مطوّر يريد قراءة الكود"],
        mvp: [
          "تحكم WASD/لمس + تصويب بالفأرة/اللمس مع 3 أسلحة",
          "3 أنواع أعداء + ذكاء (دورية/مطاردة/هروب) + موجات لا نهائية",
          "HUD: صحة/ذخيرة/موجات/نقاط + شاشة نهاية",
          "مؤثرات: اهتزاز كاميرا، وميض إصابة، جزيئات متفجرة",
          "حفظ أعلى نتيجة + إعدادات حساسية/صوت",
        ],
        nonGoals: ["تعدد لاعبين أونلاين في V1", "فصول قصة", "متجر مشتريات"],
        data: [
          "player { id, best_score, settings{ sens, sfx } } في localStorage بإصدار",
          "run { wave, kills, accuracy, duration_ms } تُرسل للصدارة إن وُجد خادم",
          "weapon { name, damage, fire_rate, ammo, reload_ms } كجدول بيانات",
        ],
        screens: ["شاشة بداية + إعدادات", "حلبة اللعب + HUD", "شاشة موت/إنجاز + إعادة"],
        m1: ["مشهد 3D أرضية + لاعب يتحرك كاميرا أولى", "تشغيل/إيقاف/استئناف + مؤشر FPS"],
        metrics: ["D1 وهمي: تجربة أول 60 ثانية بلا تعليمات نصية", "معدل إعادة الجلسة ≥ 3/10"],
        risks: [
          { risk: "تحكم سيئ على الهاتف", mitigation: "Joystick لمس + أزرار كبيرة + معايرة" },
          { risk: "انخفاض FPS على أجهزة ضعيفة", mitigation: "Pixel ratio cap 1.5 + تدرّج ظلال + قياس مبكر" },
        ],
        acceptance: ["لاعب جديد يقتل أول عدو في < 20 ثانية", "إعادة تحميل الصفحة لا تضيع أفضل نتيجة", "لا خروج من الخريطة", ...CORE_QUALITY.slice(0, 3)],
        skills: ["game-loop", "physics-tune", "enemy-ai", "ui-hud", "audio-juice", "mobile-game", "save-load", "threejs-scene"],
        p50: 14, p90: 26,
      };
    case "game-racing":
      return {
        stack: ["Three.js + Cannon-es", "WebAudio", "Vite + TypeScript", "GPU instancing للمراحل"],
        personas: ["لاعب يريد سباقات 60 ثانية", "متنافس يريد صدارة", "مطور يريد تعديل السيارات"],
        mvp: ["حلبة 3 مسارات + سيارة فيزيائية", "درجات/لفّ/تصادم + نيترو", "عدّاد لفات وأفضل زمن", "صدارة محلية + مشاركة رابط"],
        nonGoals: ["ترخيص سيارات حقيقية", "تلفزيونية كاميرات متعددة"],
        data: ["car { name, accel, grip, nitro }", "track { id, name, laps, seed }", "lap { track, time_ms, ghost[] }"],
        screens: ["اختار سيارة/مسار", "سباق + HUD", "نتيجة + صدارة"],
        m1: ["مسار مستقيم + سيارة تتحرك وتتوقف", "عداد سرعة وزمن"],
        metrics: ["زمن تحميل < 3s", "أفضل زمن يُحفظ ويُعرض"],
        risks: [{ risk: "انزلاق فيزيائي غير متوقع", mitigation: "substeps 60Hz + clamp سرعة زاوية" }],
        acceptance: ["إكمال لفة واحدة بلا مغادرة المسار", "أفضل زمن يظهر بكل الجلسات", ...CORE_QUALITY.slice(0, 3)],
        skills: ["game-loop", "physics-tune", "level-design", "audio-juice", "save-load", "mobile-game"],
        p50: 12, p90: 22,
      };
    case "game-platformer":
    case "game-puzzle":
      return {
        stack: ["Canvas 2D أو Phaser", "WebAudio", "حفظ محلي versioned", "PWA أوفلاين"],
        personas: ["لاعب 3–8 دقائق على الهاتف", "طفل/عائلة", "منافس على الصدارة"],
        mvp: kind === "game-puzzle"
          ? ["10 مستويات تُولّد ببذرة", "حركة لمس وسحب", "عدّاد حركات وتلميحات", "صعوبة متدرجة", "مشاركة نتيجتك"]
          : ["3 عوالم × 5 مستويات", "قفز/جدار/أعداء", "عملات ومكافآت", "حفظ التقدم", "مشاركة نتيجتك"],
        nonGoals: ["محرر مستويات في V1", "أونلاين"],
        data: ["level { id, seed, stars }", "progress { level, unlocked, stars }", "score { level, time_ms, moves }"],
        screens: ["خريطة عوالم", "لعب + HUD", "إنجاز + نجوم"],
        m1: ["مستوى واحد قابل للعب ونهايته تعمل", "حفظ التقدم"],
        metrics: ["نسبة إكمال أول مستوى ≥ 70%", "لا نقرة ميتة في اللمس"],
        risks: [{ risk: "شعور «رخيص» بلا إحساس", mitigation: "squash/stretch + جزيئات + صوت لكل حدث" }],
        acceptance: ["لعبة تُفتح بلا إنترنت", "النجوم تُحفظ وتُعرض", ...CORE_QUALITY],
        skills: ["game-loop", "level-design", "procedural-gen", "ui-hud", "audio-juice", "save-load", "mobile-game"],
        p50: 10, p90: 20,
      };
    case "ecommerce":
      return {
        stack: ["Next.js App Router", "PostgreSQL + Drizzle", "Tailwind", "Stripe/Chargily اختياري", "Edge caching"],
        personas: ["مشترٍ من الهاتف يريد دفعًا سريعًا", "تاجر يعدّل مخزونه", "مشرف خدمة عملاء"],
        mvp: ["كاتالوج + بحث/فلترة + صفحة منتج", "سلة + دفعة + تتبع طلب", "لوحة تاجر: مخزون/طلبات", "إشعارات بريد/واتساب", "كوبونات"],
        nonGoals: ["مستودعات متعددة البلدان", "تخصيص منتج بالذكاء الاصطناعي"],
        data: ["products(id, slug, price_dzd, stock, images[], variants)", "orders(id, user, items[], total, status, paid_at)", "coupons(code, %/fixed, expires)"],
        screens: ["رئيسية/كاتالوج", "منتج", "سلة/دفع", "طلباتي", "لوحة التاجر"],
        m1: ["منتج واحد يظهر ويُضاف للسلة", "طلب تجريبي يصل لقاعدة البيانات"],
        metrics: ["نسبة إتمام شراء ≥ 2.5%", "زمن صفحة المنتج < 1.5s"],
        risks: [
          { risk: "مخزون سالب تحت التزامن", mitigation: "UPDATE ... WHERE stock >= qty داخل معاملة" },
          { risk: "دفع مكرر", mitigation: "idempotency key لكل طلب" },
        ],
        acceptance: ["إتمام شراء اختباري كامل", "لا يمكن شراء كمية > المخزون", ...CORE_QUALITY.slice(0, 3)],
        skills: ["schema-design", "api-contract", "form-security", "auth-flow", "perf-core-vitals", "a11y", "smoke-and-e2e"],
        p50: 30, p90: 55,
      };
    case "dashboard":
      return {
        stack: ["Next.js + Recharts/Plotly", "PostgreSQL أو DuckDB", "Tailwind", "تحديث كل 30s"],
        personas: ["مدير يقرأ KPI في 10 ثوان", "محلل يصدّر CSV", "مشرف يتلقى تنبيهات"],
        mvp: ["6 بطاقات KPI + 4 رسوم", "فلترة فترة/قناة", "تصدير CSV", "تنبيه تجاوز عتبة", "أدوار قراءة/كتابة"],
        nonGoals: ["ETL ثقيل داخل التطبيق", "ذكاء تنبؤي في V1"],
        data: ["fact_events(ts, source, amount, meta)", "dims(source, country, device)", "alerts(id, metric, threshold, channel)"],
        screens: ["نظرة عامة", "مقارنة فترات", "تنبيهات", "إعدادات"],
        m1: ["بيانات وهمية + بطاقة واحدة + رسم واحد", "فلترة تعمل"],
        metrics: ["تحميل أول رسم < 2s", "الدقة: مجموع البطاقات = CSV"],
        risks: [{ risk: "استعلامات بطيئة على بيانات كبيرة", mitigation: "فهارس زمنية + تجميع مادي (materialized)" }],
        acceptance: ["قيم البطاقات تطابق استعلام المصدر", "تصدير CSV يفتح في Excel", ...CORE_QUALITY.slice(0, 3)],
        skills: ["schema-design", "sql-optimize", "viz", "stats-judgment", "auth-flow", "perf-core-vitals"],
        p50: 22, p90: 40,
      };
    case "saas":
      return {
        stack: ["Next.js", "PostgreSQL multi-tenant (schema/tenant_id)", "Stripe/Chargily", "Auth جلسات", "Vercel"],
        personas: ["صاحب فريق يجرّب مجانًا", "عضو فريق يستخدم يوميًا", "مسؤول فوترة"],
        mvp: ["تنظيم/فريق + دعوات", "خطة مجانية ومدفوعة + حدود", "الوظيفة الأساسية (configurable)", "فواتير/إيصالات", "سجل نشاط"],
        nonGoals: ["تطبيق جوال أصلي", "تكاملات عند الإطلاق"],
        data: ["orgs(id, name, plan, limits)", "members(org, user, role)", "subscriptions(org, status, period)", "events(org, actor, kind, meta)"],
        screens: ["تسجيل/تنظيم", "التطبيق", "فوترة", "إعدادات فريق"],
        m1: ["تسجيل + تنظيم + صفحة واحدة محمية", "حدود الخطة تظهر"],
        metrics: ["تفعيل أول جلسة < 3 دقائق", "تحويل trial→paid"],
        risks: [
          { risk: "تسريب بيانات بين مستأجرين", mitigation: "فلتر org_id في كل استعلام + اختبار عبور" },
          { risk: "حدود غير قابلة للتنفيذ", mitigation: "عداد في قاعدة البيانات لا في الواجهة" },
        ],
        acceptance: ["مستأجر A لا يرى بيانات B", "تجاوز الحد يمنع بخطأ واضح", ...CORE_QUALITY.slice(0, 3)],
        skills: ["architecture", "data-model", "auth-flow", "form-security", "db-migrations", "deploy-preview", "rate-limit"],
        p50: 40, p90: 70,
      };
    case "api":
      return {
        stack: ["Next.js Route Handlers أو Hono", "PostgreSQL", "Zod للتحقق", "OpenAPI موثّق"],
        personas: ["مطور يستهلك API", "مشرف يراقب الأخطاء", "مهاجم يجرّب الحواف"],
        mvp: ["5–10 endpoints CRUD + مصادقة مفتاح", "تحقق مدخلات + أكواد أخطاء موحّدة", "حدود معدل + سجلات", "توثيق OpenAPI + Playground"],
        nonGoals: ["GraphQL في V1", "SDK بلغات"],
        data: ["resources(id, owner, data jsonb, created_at)", "api_keys(id, hash, scope, last_used)", "request_logs(id, route, status, ms)"],
        screens: ["/docs", "/health", "/usage"],
        m1: ["GET /health و CRUD واحد يعملان", "مفتاح API يمرر طلبًا"],
        metrics: ["p95 < 300ms", "0 تسريب أخطاء داخلية"],
        risks: [{ risk: "كسر التوافق", mitigation: "إصدار مسار /v1 + قواعد هجرة" }],
        acceptance: ["كل endpoint له مثال ناجح + خطأ 400/401/429", "تدوير مفتاح لا يكسر العملاء فجأة", ...CORE_QUALITY.slice(0, 2)],
        skills: ["api-contract", "clean-api", "types-first", "rate-limit", "api-docs", "tests-first"],
        p50: 18, p90: 30,
      };
    case "rag-chat":
      return {
        stack: ["Next.js", "pgvector على PostgreSQL", "تضمين محلي أو API", "بثّ SSE"],
        personas: ["مستخدم يرفع ملفات ويسأل عنها", "محلل يريد مراجع", "مسؤول يريد حدود تكلفة"],
        mvp: ["رفع PDF/DOCX/TXT/ZIP + تقطيع ذكي", "فهرس متجهي + بحث هجين", "جواب مع 3 استشهادات", "إدارة مستندات/حذف", "حدود يومية"],
        nonGoals: ["تدريب نموذج خاص", "إجابات بلا مصادر"],
        data: ["docs(id, name, hash, pages)", "chunks(id, doc, text, embedding, tokens)", "queries(id, q, hit_chunks, latency, cost)"],
        screens: ["رفع مستندات", "محادثة + مصادر", "إدارة/حذف"],
        m1: ["رفع TXT وسؤال وجواب مع مصدر واحد", "حذف المستند يمنع استرجاعه"],
        metrics: ["8/10 إجابات صحيحة مع مصدر", "تكلفة سؤال < 0.01$"],
        risks: [
          { risk: "هلوسة بلا مصدر", mitigation: "لا جواب بلا مقطع مسترجع + إفصاح" },
          { risk: "تقطيع يضيّع السياق", mitigation: "overlap 15% + عناوين" },
        ],
        acceptance: ["سؤال خارج المستندات يُرفض بوضوح", "كل ادعاء له استشهاد", ...CORE_QUALITY.slice(0, 2)],
        skills: ["vector-search", "rag-design", "prompt-contract", "eval-harness", "data-privacy", "streaming-io"],
        p50: 20, p90: 36,
      };
    case "chatbot":
      return {
        stack: ["Next.js + SSE", "OpenRouter/Gemini/Groq", "ذاكرة محادثة", "قاعدة معرفة"],
        personas: ["زائر يريد جوابًا في 20 ثانية", "دعم يريد تسليمًا بشريًا", "مسؤول يريد معرفة ما فشل"],
        mvp: ["محادثة بثّ + سياق 8 رسائل", "أدوات: بحث/حساب/حجز", "تحويل لمحادثة بشرية", "إحصاءات أسئلة فاشلة", "لغة تلقائية"],
        nonGoals: ["صوت في V1 إن لم يُطلب", "تعلم من بيانات دون موافقة"],
        data: ["conversations(id, user)", "messages(role, text)", "tickets(question, status)", "kb(entries)"],
        screens: ["محادثة", "صندوق موظف", "تحليلات"],
        m1: ["حوار 5 أدوار متسق + زر تحويل بشري"],
        metrics: ["نسبة حل بلا تحويل ≥ 60%", "زمن أول توكن < 1.2s"],
        risks: [{ risk: "أجوبة واثقة خاطئة", mitigation: "تراجع + اقتراح أسئلة بديلة + تدوين فشل" }],
        acceptance: ["لا فقدان تاريخ عند التحديث", "زر التحويل يعمل", ...CORE_QUALITY.slice(0, 3)],
        skills: ["tool-loop", "rag-design", "guardrails", "model-selection", "streaming-io"],
        p50: 12, p90: 22,
      };
    case "mobile":
      return {
        stack: ["PWA + Capacitor/TWA", "أو Kotlin Compose", "تخزين محلي + مزامنة", "Push اختياري"],
        personas: ["مستخدم أندرويد بإنترنت متقطع", "مستخدم يفتح التطبيق 5 مرات يوميًا", "مستخدم يريد مشاركة سريعة"],
        mvp: ["3 شاشات أساسية + تنقل سفلي", "عمل بلا إنترنت + مزامنة", "لمس 44px ومناطق آمنة", "مشاركة/حفظ", "تثبيت PWA"],
        nonGoals: ["إصدار iOS في V1 إن لم يُطلب", "إشعارات معقدة"],
        data: ["items(id, data, dirty, updated_at)", "sync_queue(op, payload)", "settings(lang, theme)"],
        screens: ["البداية", "الرئيسية", "التفاصيل", "الإعدادات"],
        m1: ["تثبيت + شاشة أولى بلمس سليم"],
        metrics: ["إقلاع بارد < 2s", "0 overflow أفقي"],
        risks: [{ risk: "كسر PWA على iOS", mitigation: "اختبار Safari + سقوط لطيف" }],
        acceptance: ["إغلاق/فتح يعيد الحالة", "العمل 10 دقائق بلا شبكة ثم مزامنة", ...CORE_QUALITY],
        skills: ["android-env", "touch-targets", "safe-areas", "offline-cache", "pwa-offline", "battery-net"],
        p50: 20, p90: 38,
      };
    case "portfolio":
    case "blog":
      return {
        stack: ["Next.js ثابت أو Astro", "MDX للمحتوى", "OG images مولّدة", "نشر CDN"],
        personas: ["مشرف توظيف يريد رؤية العمل", "زائر يقرأ مقالًا", "مالك يضيف محتوى بلا كود"],
        mvp: ["رئيسية + أعمال/مقالات + صفحة تفاصيل", "SEO/OG لكل صفحة", "بحث بسيط", "RSS", "وضع داكن"],
        nonGoals: ["لوحة تحرير كاملة", "تعليقات في V1"],
        data: ["posts(slug, title, body, tags, date)", "projects(slug, cover, links)", "settings(theme)"],
        screens: ["رئيسية", "قائمة", "تفاصيل", "حول"],
        m1: ["مقال/مشروع واحد يعمل مع OG"],
        metrics: ["Lighthouse ≥ 95", "LCP < 1.8s"],
        risks: [{ risk: "نظام محتوى مرهق", mitigation: "MDX + بنية مجلدات بسيطة" }],
        acceptance: ["مشاركة رابط تظهر صورة OG", "إضافة منشور لا تتطلب نشر كود", ...CORE_QUALITY.slice(0, 3)],
        skills: ["semantic-html", "seo-meta", "perf-core-vitals", "typography-rtl", "readme-first"],
        p50: 8, p90: 16,
      };
    case "landing":
      return {
        stack: ["Next.js أو HTML واحد", "Tailwind", "نموذج بريد", "تحليلات خفيفة"],
        personas: ["زائر من إعلان يقرر في 15 ثانية", "مشترٍ يريد السعر", "مالك يريد قياس التحويل"],
        mvp: ["Hero + إثبات + ميزات + سعر + FAQ + CTA", "نموذج بريد + تحقق", "سرعة وSEO", "A/B نسختين"],
        nonGoals: ["تطبيق كامل", "مدونة"],
        data: ["leads(email, source, utm)", "variants(a/b)"],
        screens: ["صفحة واحدة"],
        m1: ["نسخة كاملة تعمل مع نموذج حقيقي"],
        metrics: ["تحويل ≥ 4% لنموذج", "LCP < 1.5s"],
        risks: [{ risk: "وعود مبالغ فيها", mitigation: "أرقام قابلة للإثبات فقط" }],
        acceptance: ["نموذج يرفض بريدًا خاطئًا", "كل رابط يعمل", ...CORE_QUALITY.slice(0, 3)],
        skills: ["semantic-html", "design-system", "perf-core-vitals", "form-security", "seo-meta"],
        p50: 6, p90: 12,
      };
    case "tool":
      return {
        stack: ["HTML/JS واحد أو Next.js", "Web Workers للمعالجة الثقيلة", "WASM عند الحاجة"],
        personas: ["مستخدم يريد نتيجة فورًا", "مستخدم على الهاتف", "مطور يريد تكامل"],
        mvp: ["أداة تحقق العنوان + معالجة محلية", "سحب وإفلات ملفات", "نسخ/تنزيل النتيجة", "تعمل أوفلاين"],
        nonGoals: ["حساب مستخدم", "خادم ثقيل"],
        data: ["بلا قاعدة بيانات — معالجة محلية فقط"],
        screens: ["الصفحة الرئيسية + المدخل + النتيجة"],
        m1: ["الفائدة الأساسية تعمل بملف عينة"],
        metrics: ["0 بايت تُرسل للخادم افتراضيًا", "نتيجة < 500ms"],
        risks: [{ risk: "قصة كبيرة تعطّل الصفحة", mitigation: "Web Worker + حد حجم + رسائل" }],
        acceptance: ["أداة تعمل بلا إنترنت بعد أول تحميل", ...CORE_QUALITY.slice(0, 3)],
        skills: ["streaming-io", "perf-profile", "pwa-offline", "a11y"],
        p50: 5, p90: 10,
      };
    case "social":
      return {
        stack: ["Next.js + PostgreSQL", "تغذية بالوقت وترتيب", "رفع صور + CDN", "إشعارات"],
        personas: ["عضو ينشر يوميًا", "مشرف يتعامل مع إساءة", "زائر يقرأ فقط"],
        mvp: ["منشور/إعجاب/تعليق/متابعة", "تغذية بسيطة", "بحث وحظر", "إبلاغ + إشراف", "إشعارات"],
        nonGoals: ["رسائل فورية في V1", "خوارزمية توصية عميقة"],
        data: ["users, posts(id, author, body, media)", "follows(followee, follower)", "reactions(post, user, kind)", "reports(target, reason, status)"],
        screens: ["تغذية", "منشور", "ملف شخصي", "إشراف"],
        m1: ["نشر + إعجاب + تغذية تعمل"],
        metrics: ["نشر < 500ms", "0 تكرار في التغذية"],
        risks: [{ risk: "إساءة وسبام", mitigation: "حد نشر + إبلاغ + قائمة حظر" }],
        acceptance: ["حظر يمنع الرؤية فورًا", "الحذف يزيل من التغذية", ...CORE_QUALITY.slice(0, 3)],
        skills: ["data-model", "auth-flow", "form-security", "rate-limit", "moderation"],
        p50: 35, p90: 60,
      };
    case "education":
      return {
        stack: ["Next.js", "PostgreSQL", "مشغل فيديو", "تتبع تقدم", "شهادات PDF"],
        personas: ["طالب يدرس على الهاتف", "مدرّس يرفع درسًا", "مدير يريد تقارير"],
        mvp: ["دورات/دروس + تقدم", "اختبارات + درجات", "شهادة قابلة للتحقق", "أسئلة/إجابات", "تقارير"],
        nonGoals: ["بث مباشر في V1", "توصية ذكية"],
        data: ["courses, lessons(order, video)", "enrollments(user, course, progress)", "quizzes, attempts(score)"],
        screens: ["الكاتالوج", "الدرس", "الاختبار", "الشهادة", "لوحة المدرّس"],
        m1: ["درس واحد + اختبار + تقدم محفوظ"],
        metrics: ["إكمال درس ≥ 55%", "الشهادة قابلة للتحقق برابط"],
        risks: [{ risk: "قرصنة المحتوى", mitigation: "روابط فيديو موقّعة قصيرة العمر" }],
        acceptance: ["استئناف فيديو من حيث توقف", "الشهادة لا تُزوَّر برقم", ...CORE_QUALITY.slice(0, 2)],
        skills: ["data-model", "auth-flow", "viz", "api-contract", "user-guide"],
        p50: 32, p90: 55,
      };
    case "crud":
      return {
        stack: ["Next.js", "PostgreSQL + Drizzle", "جدول/نماذج", "تصدير استيراد"],
        personas: ["موظف يُدخل سجلات", "مدير يبحث/يصدّر", "مشرف يضبط الصلاحيات"],
        mvp: ["CRUD كامل + بحث/فلترة/صفحات", "استيراد CSV مع تحقق", "تصدير + طباعة", "أدوار وسجل تغييرات"],
        nonGoals: ["موبايل أصلي", "تقارير معقدة"],
        data: ["records(id, fields…, version, updated_by)", "audit(id, record, diff, at, actor)"],
        screens: ["قائمة", "سجل", "تحرير", "استيراد"],
        m1: ["إنشاء/تعديل/حذف سجل يعمل مع سجل تغيير"],
        metrics: ["1000 صف بلا تجمّد", "استيراد يرفض صفوفًا خاطئة بوضوح"],
        risks: [{ risk: "فقدان بيانات بالتعديل", mitigation: "نسخة سابقة + تدقيق" }],
        acceptance: ["تراجع عن تعديل", "صلاحية قراءة لا تعدّل", ...CORE_QUALITY.slice(0, 2)],
        skills: ["schema-design", "db-migrations", "form-security", "auth-flow", "csv-analyze"],
        p50: 16, p90: 28,
      };
    default:
      return {
        stack: ["Next.js + TypeScript", "PostgreSQL عند الحاجة", "Tailwind", "Vercel"],
        personas: ["مستخدم أساسي", "مشرف", "مطوّر"],
        mvp: ["الوظيفة الأساسية + حالة فارغة مفيدة", "حفظ الاستخدام", "إعدادات بسيطة", "صفحة مساعدة"],
        nonGoals: ["ميزات «لذيذة» قبل أن تعمل الأساسيات"],
        data: ["core_objects(id, owner, data jsonb, created_at)", "events(at, kind, meta)"],
        screens: ["الرئيسية", "التفاصيل", "الإعدادات"],
        m1: ["مسار سعيد واحد يعمل من البداية للنهاية"],
        metrics: ["نجاح المسار الذهبي 100%", "لا شاشة بيضاء"],
        risks: [{ risk: "نطاق متضخم", mitigation: "قص إلى مسار واحد حتى ينجح" }],
        acceptance: ["مسار سعيد + مسار خطأ يعملان", ...CORE_QUALITY.slice(0, 2)],
        skills: ["brief", "architecture", "acceptance-tests", "smoke-and-e2e"],
        p50: 10, p90: 20,
      };
  }
}

/* ─────────────────────────── البناء ─────────────────────────── */

export function buildBlueprint(goal: string, kindOverride?: BlueprintKind): Blueprint {
  const g = goal.trim().slice(0, 4000);
  const kind = kindOverride ?? detectBlueprintKind(g);
  const r = recipe(kind);
  const title = extractTitle(g, kind).toUpperCase();
  const palette = extractPalette(g);
  const lang = extractLang(g);

  const sections: BlueprintSection[] = [
    {
      id: "brief",
      title: "البريف التنفيذي",
      oneLiner: `${KIND_LABEL[kind]} — نبنيه ليُستخدم فعليًا، لا ليُعرض فقط.`,
      items: [
        `**الطلب الأصلي:** ${g || "(غير محدد)"}`,
        `**النوع:** ${KIND_LABEL[kind]}`,
        `**الاسم المقترح:** ${title}`,
        `**الجمهور:** ${r.personas.join(" · ")}`,
        `**لغة الواجهة:** ${lang === "ar" ? "العربية (RTL) أولًا" : lang === "fr" ? "الفرنسية" : "الإنجليزية"}`,
        `**الهوية اللونية:** ${palette.join(" · ")}`,
      ],
    },
    {
      id: "personas",
      title: "المستخدمون",
      oneLiner: "من نخدم، وبأي وقت انتباه؟",
      items: r.personas.map((p, i) => `${i + 1}. ${p}`),
    },
    {
      id: "mvp",
      title: "ميزات الإصدار الأول (MVP)",
      oneLiner: "أقل نطاق يقدم القيمة الحقيقية كاملة.",
      items: r.mvp.map((m, i) => `${i + 1}. ${m}`),
    },
    {
      id: "non-goals",
      title: "خارج النطاق (الآن)",
      oneLiner: "نقول لا بوعي، حتى لا يفشل الكل.",
      items: r.nonGoals.map((n) => `- ~~${n}~~`),
    },
    {
      id: "data",
      title: "نموذج البيانات",
      oneLiner: "الكيانات قبل الكود.",
      items: r.data,
    },
    {
      id: "screens",
      title: "الشاشات",
      oneLiner: "كل شاشة لها وظيفة واحدة.",
      items: r.screens.map((s, i) => `${i + 1}. ${s}`),
    },
    {
      id: "stack",
      title: "التقنيات",
      oneLiner: "أقل عدد أدوات يحقق الهدف بأمان.",
      items: r.stack,
    },
    {
      id: "m1",
      title: "المعلم الأول (M1) — قابل للعمل",
      oneLiner: "لا نبني كل شيء ثم نجرب: أول ساعة تعطي شيئًا يعمل.",
      items: r.m1,
    },
    {
      id: "metrics",
      title: "مقاييس النجاح",
      oneLiner: "لا «أفضل» بلا رقم.",
      items: r.metrics,
    },
  ];

  const summaryAr =
    `${KIND_LABEL[kind]} باسم «${title}» لـ${r.personas[0]}. ` +
    `MVP: ${r.mvp[0]}؛ ثم ${r.mvp[1]}. ` +
    `نبدأ بـ: ${r.m1[0]}. ` +
    `لا نبنيه الآن: ${r.nonGoals[0]}.`;

  return {
    kind,
    kindLabel: KIND_LABEL[kind],
    title,
    goal: g,
    stack: r.stack,
    sections,
    acceptance: r.acceptance,
    risks: r.risks,
    estimate: { p50: r.p50, p90: r.p90, hidden: "أكبر مجهول: كمية التفاصيل المطلوبة في الواجهة وسلوك الحالات الحافّة." },
    skills: r.skills,
    summaryAr,
  };
}

/** Markdown كامل للخطة (يُعرض في الواجهة ويُحمَّل كملف). */
export function blueprintMarkdown(bp: Blueprint): string {
  const head = [
    `# ${bp.title} — ${bp.kindLabel}`,
    "",
    `> ${bp.summaryAr}`,
    "",
    "## جدول المحتويات",
    ...bp.sections.map((s) => `- [${s.title}](#${s.id})`),
    "- [معايير القبول](#acceptance)",
    "- [المخاطر](#risks)",
    "- [التقدير](#estimate)",
    "",
  ];
  const body = bp.sections.flatMap((s) => [`<a id="${s.id}"></a>`, `## ${s.title}`, `*${s.oneLiner}*`, "", ...s.items, ""]);
  return [
    ...head,
    ...body,
    '<a id="acceptance"></a>',
    "## معايير القبول",
    ...bp.acceptance.map((a) => `- [ ] ${a}`),
    "",
    '<a id="risks"></a>',
    "## المخاطر وخطط التخفيف",
    ...bp.risks.map((r) => `- ⚠️ **${r.risk}** → ${r.mitigation}`),
    "",
    '<a id="estimate"></a>',
    "## التقدير",
    `- P50: **${bp.estimate.p50}h** · P90: **${bp.estimate.p90}h**`,
    `- ${bp.estimate.hidden}`,
    "",
    "## المهارات المُفعّلة",
    bp.skills.map((s) => `\`${s}\``).join(" · "),
    "",
  ].join("\n");
}
