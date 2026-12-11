/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  NEXUS ATELIER · خريطة النظام البيئي  (Ecosystem Universe)
 * ═══════════════════════════════════════════════════════════════════════════
 *  88 مستودعًا مرجعيًا من أفضل ما في العالم المفتوح — ليست قائمة روابط، بل
 *  «أدوات جاهزة» مصنّفة حسب:
 *    · البوابة التي تخدمها (web · mobile · desktop · game · ai · data · api)
 *    · مرحلة المشروع (research · build · verify)
 *    · سبب الاستخدام وسياسة الرخصة
 *
 *  launchReady(kind) يعطي خطة «جهاز إقلاع» للبوابة المختارة: ماذا نستخدم في
 *  كل طبقة (واجهة، حالة، اختبار، نشر، أمن…) مع تحديث النجوم تلقائيًا من
 *  GitHub API عندما يتوفر توكن (بلا توكن: أرقام مرجعية محفوظة).
 *
 *  SERVER ONLY عند استدعاء refresh* / GitHub API. البيانات نفسها نقية.
 */

/* ─────────────────────────── الأنواع ─────────────────────────── */

export type Gate = "web" | "mobile" | "desktop" | "game" | "ai" | "data" | "api";

export type EcoRepo = {
  id: string;
  name: string;
  cat: "skills" | "agents" | "game" | "web" | "mobile" | "desktop" | "ai" | "data" | "tools" | "docs";
  /** نجوم مرجعية محفوظة (تُحدّث عند توفر GITHUB_TOKEN) */
  stars: number;
  license: string;
  what: string;
  why: string;
  gates: (Gate | "*")[];
  /** مخاطر/ملاحظات */
  risk?: string;
  /** رابط مباشر */
  url: string;
};

const R = (
  id: string, name: string, cat: EcoRepo["cat"], stars: number, license: string,
  what: string, why: string, gates: (Gate | "*")[], risk?: string,
): EcoRepo => ({ id, name, cat, stars, license, what, why, gates, risk, url: `https://github.com/${id}` });

/* ═══════════════════ 1 · Skill libraries (9) ═══════════════════ */

const SKILLS: EcoRepo[] = [
  R("anthropics/skills", "Anthropic Agent Skills", "skills", 206_974, "MIT",
    "المستودع العام لمعيار Agent Skills: قوالب مهارات جاهزة لـ Claude/Codex/Gemini CLI.",
    "بنية SKILL.md الموحدة — نتبناها حرفيًا في كل مهارة ATELIER.", ["*"]),
  R("obra/superpowers", "Superpowers", "skills", 336_245, "MIT",
    "منهجية تطوير كاملة للوكلاء: brainstorming → TDD → subagents → verification.",
    "أفضل إطار عملية للعمل المنظّم، نأخذ منه بوابات الجودة.", ["*"]),
  R("VoltAgent/awesome-agent-skills", "Awesome Agent Skills", "skills", 38_004, "CC0-1.0",
    "1000+ مهارة مجمّعة من فرق رسمية ومجتمع.",
    "بحر أفكار للاختيار السريع، لكن يجب تدقيق كل مهارة قبل الاستخدام.", ["*"], "مكوّن من مساهمات غير موحّدة الجودة — راجع كل مهارة."),
  R("addyosmani/agent-skills", "Addy Osmani Skills", "skills", 124_127, "MIT",
    "مهارات هندسية إنتاجية: أداء، مراجعة كود، قرارات معمارية.",
    "جودة عالية جدًا في الواجهة والأداء.", ["web", "api", "desktop"]),
  R("sickn33/agentic-awesome-skills", "Agentic Awesome Skills", "skills", 51_338, "MIT",
    "3000+ مهارة + فهرس اكتشاف محلي وpreview خطط.",
    "مفيدة لفهرسة المهارات (catalog discovery) على نطاق واسع.", ["*"], "حجم ضخم — لا نستوردها كلها، نستخرج الأنماط."),
  R("vercel-labs/agent-skills", "Vercel Agent Skills", "skills", 35_805, "MIT",
    "مهارات رسمية من Vercel لـ Next.js والنشر.",
    "أدق مصدر لقواعد Next/Vercel.", ["web", "api"]),
  R("K-Dense-AI/scientific-agent-skills", "Scientific Agent Skills", "skills", 60_255, "MIT",
    "177 مهارة علمية مدققة + 100 قاعدة بيانات علمية.",
    "لمشاريع البحث العلمي والأكاديمي.", ["data", "ai"]),
  R("gamedev-skills/awesome-gamedev-agent-skills", "GameDev Skills", "game", 14_597, "CC-BY-4.0",
    "79 مهارة تطوير ألعاب لـ Godot/Unity/Unreal/Roblox/three.js/Phaser.",
    "أفضل مرجع لتطوير ألعاب بالوكلاء — موجّه لنا حرفيًا.", ["game"], "تراخيص مختلطة داخل المجموعة."),
  R("muratcankoylan/Agent-Skills-for-Context-Engineering", "Context Engineering Skills", "skills", 18_513, "MIT",
    "هندسة سياق الوكلاء: ذاكرة، multi-agent، ضغط سياق.",
    "نستخدمه في تصميم حلقة ATELIER نفسها.", ["ai"]),
];

/* ═══════════════════ 2 · Agent frameworks (12) ═══════════════════ */

const AGENTS: EcoRepo[] = [
  R("NousResearch/hermes-agent", "Hermes Agent", "agents", 270_569, "Apache-2.0",
    "وكيل طرفية مفتوح مع أدوات تحرير ملفات وweb search وOAuth.",
    "مثال ممتاز على TUI + أدوات محلية + wire protocols.", ["ai"], "ضخم؛ نستعير الأنماط لا الكود."),
  R("OpenHands/OpenHands", "OpenHands", "agents", 95_345, "MIT",
    "منصة تطوير بالوكيل: تشغيل كود، متصفح، PRs.",
    "الوكيل الذي يكتب تشغيلًا حقيقيًا — نأخذ منه sandbox loop.", ["ai"]),
  R("cline/cline", "Cline", "agents", 72_180, "Apache-2.0",
    "وكيل برمجة autonomous كـ SDK/IDE/CLI.",
    "diff-edit loop ممتاز.", ["ai"]),
  R("Significant-Gravitas/AutoGPT", "AutoGPT", "agents", 188_442, "MIT",
    "منصة وكلاء مهام ذاتية.",
    "تاريخيًا أول من أشاع مفهوم الوكيل المستقل.", ["ai"]),
  R("crewAIInc/crewAI", "CrewAI", "agents", 61_739, "MIT",
    "تنسيق وكلاء بأدوار وشخصيات.",
    "ممتاز لمهام متعددة الوكلاء (باحث + مهندس + مراجع).", ["ai"]),
  R("microsoft/autogen", "AutoGen", "agents", 61_986, "MIT",
    "إطار agentic AI متعدد الوكلاء من مايكروسوفت.",
    "جودة إنتاجية عالية في المحادثات متعددة الأدوار.", ["ai"]),
  R("langchain-ai/langchain", "LangChain", "agents", 150_648, "MIT",
    "منصة هندسة الوكلاء والسلاسل.",
    "أوسع نظام تكاملات (MCP/tools/RAG).", ["ai"], "تجريدات كثيرة — قد تخفي التفاصيل الحرجة."),
  R("google-gemini/gemini-cli", "Gemini CLI", "agents", 109_900, "Apache-2.0",
    "وكيل طرفية رسمي من Google.",
    "مرجع لاستخدام Gemini في تدفق أدوات.", ["ai"]),
  R("HKUDS/nanobot", "Nanobot", "agents", 50_693, "MIT",
    "وكيل خفيف جدًا عالي الكفاءة.",
    "مثال على وكيل صغير يفعل الكثير.", ["ai"]),
  R("zhayujie/CowAgent", "CowAgent", "agents", 48_311, "MIT",
    "وكيل/بوت متعدد المنصات.",
    "تكامل قنوات (واتساب/تليجرام…).", ["ai"]),
  R("openai/openai-agents-python", "OpenAI Agents SDK", "agents", 31_155, "MIT",
    "إطار خفيف لتدفقات الوكلاء + أدوات.",
    "بساطة معيارية نتبعها في تصميم حلقتنا.", ["ai"]),
  R("browser-use/browser-use", "Browser Use", "agents", 123_237, "MIT",
    "أتمتة متصفح للوكلاء (Playwright/CDP).",
    "قدرة التصفح الحقيقي — إن أردت أتمتة ويب محلية.", ["web", "ai"], "يتطلب متصفحًا/عناوين — مقيّد في Vercel."),
];

/* ═══════════════════ 3 · Games (10) ═══════════════════ */

const GAME: EcoRepo[] = [
  R("godotengine/godot", "Godot", "game", 121_928, "MIT",
    "محرك ألعاب 2D/3D مفتوح كامل.",
    "الأفضل لبناء ألعاب سطح مكتب/جوال حقيقية بأدوات مجانية.", ["game", "desktop", "mobile"]),
  R("phaserjs/phaser", "Phaser", "game", 41_017, "MIT",
    "إطار ألعاب HTML5 سريع.",
    "الأسرع للوصول للاعبي الويب بلا تنزيل.", ["game", "web"]),
  R("mrdoob/three.js", "Three.js", "game", 120_878, "MIT",
    "مكتبة 3D لمتصفحات.",
    "أساس أي لعبة 3D ويب (نستخدمه في قوالب ATELIER).", ["game", "web"]),
  R("pixijs/pixijs", "PixiJS", "game", 48_000, "MIT",
    "محرك عرض 2D سريع جدًا.",
    "الأنعم للـ sprites والألعاب ثنائية الأبعاد الكثيفة.", ["game", "web"]),
  R("BabylonJS/Babylon.js", "Babylon.js", "game", 25_000, "Apache-2.0",
    "إطار 3D كامل للمتصفح مع محرر.",
    "أقوى في الأنظمة الجاهزة من Three.js.", ["game", "web"]),
  R("cocos/cocos-engine", "Cocos Creator", "game", 8_000, "MIT",
    "محرك 2D/3D يدعم Web/Android/iOS.",
    "تصدير متعدد المنصات من مشروع واحد.", ["game", "mobile", "web"]),
  R("bevyengine/bevy", "Bevy", "game", 41_000, "MIT",
    "محرك ألعاب Rust ECS-data-driven.",
    "أداء استثنائي لمن يريد سطح مكتب خفيفًا جدًا.", ["game", "desktop"]),
  R("libgdx/libgdx", "libGDX", "game", 25_608, "Apache-2.0",
    "إطار ألعاب Java لمتعدد المنصات.",
    "مسار أندرويد/سطح مكتب بجافا.", ["game", "mobile", "desktop"]),
  R("Scirra/Construct3", "Construct 3", "game", 0, "Commercial",
    "محرر ألعاب بصري (تجاري).",
    "مرجع لمحرري الألعاب البصريين — لا نستخدمه (غير مفتوح).", ["game"], "تجاري — لا نعتمد عليه."),
  R("4ian/GDevelop", "GDevelop", "game", 14_000, "MIT",
    "محرر ألعاب مفتوح بلا كود.",
    "أفضل تجربة no-code مفتوحة — مصدر إلهام لواجهة ATELIER للألعاب.", ["game", "web"]),
];

/* ═══════════════════ 4 · Web platform (12) ═══════════════════ */

const WEB: EcoRepo[] = [
  R("vercel/next.js", "Next.js", "web", 138_000, "MIT", "إطار React الكامل.", "قاعدة التطبيق الذي تعيش فيه ATELIER نفسها.", ["web", "api"]),
  R("facebook/react", "React", "web", 240_000, "MIT", "مكتبة الواجهات.", "أساس كل الواجهات هنا.", ["web"]),
  R("tailwindlabs/tailwindcss", "Tailwind CSS", "web", 90_000, "MIT", "CSS utility-first.", "سرعة تنفيذ تصميم متسق RTL.", ["web"]),
  R("shadcn-ui/ui", "shadcn/ui", "web", 100_000, "MIT", "مكونات قابلة للنسخ مبنية على Radix.", "جودة إتاحة عالية — نستعير الأنماط.", ["web"]),
  R("pmndrs/zustand", "Zustand", "web", 55_000, "MIT", "متجر حالة صغير.", "بساطة بلا ceremony عند وجود حالة عرض.", ["web", "desktop"]),
  R("honojs/hono", "Hono", "web", 28_000, "MIT", "إطار HTTP خفيف جدًا.", "واجهات API سريعة على الحافة.", ["api", "web"]),
  R("trpc/trpc", "tRPC", "web", 37_000, "MIT", "APIs typed end-to-end.", "أمان أنواع كامل من الخادم للعميل.", ["api"]),
  R("nextauthjs/next-auth", "Auth.js", "web", 26_000, "ISC", "مصادقة متعددة المزودين.", "جلسات آمنة بلا بناء يدوي.", ["web", "api"]),
  R("vitejs/vite", "Vite", "tools", 74_000, "MIT", "أداة بناء سريعة.", "زمن تطوير فوري للألعاب/الواجهات.", ["web", "game"]),
  R("sveltejs/svelte", "Svelte", "web", 82_000, "MIT", "إطار مترجم.", "نتائج أصغر لمشاريع المحتوى.", ["web"]),
    R("ionic-team/capacitor", "Capacitor", "mobile", 12_500, "MIT", "يغلّف الويب كتطبيق جوال أصلي.", "أسرع مسار PWA→APK/AAB موثوق.", ["mobile"]),
];

/* ═══════════════════ 5 · Mobile & Desktop (5) ═══════════════════ */

const DEVICES: EcoRepo[] = [
  R("JetBrains/compose-multiplatform", "Compose Multiplatform", "mobile", 18_000, "Apache-2.0", "واجهات Kotlin أصلية", "أنسب لحالة أندرويد كاملة native.", ["mobile"]),
  R("google/bundletool", "bundletool", "mobile", 5_000, "Apache-2.0", "بناء/توقيع AAB", "حزمة Google Play الصحيحة.", ["mobile"]),
  R("tauri-apps/tauri", "Tauri", "desktop", 92_000, "MIT", "غلاف سطح مكتب Rust خفيف", "تطبيقات < 10MB مع تحديثات موقعة.", ["desktop"]),
  R("electron/electron", "Electron", "desktop", 115_000, "MIT", "غلاف سطح مكتب كروميوم", "تعدد منصات أرحب لكن أثقل.", ["desktop"], "حجم كبير ~80MB — اختر Tauri إن أمكن."),
  R("zed-industries/zed", "Zed", "desktop", 96_704, "GPL-3.0", "محرر كود عالي الأداء", "أنماط محرر/إضافات.", ["desktop"], "GPL — لا ننسخ كوده لتطبيق مغلق."),
];

/* ═══════════════════ 6 · AI & Data (16) ═══════════════════ */

const AIDATA: EcoRepo[] = [
  R("huggingface/transformers", "Transformers", "ai", 165_000, "Apache-2.0", "مكتبة النماذج الأم", "أي نموذج مفتوح: تشغيل/تقطيع/تقييم.", ["ai"]),
  R("vllm-project/vllm", "vLLM", "ai", 60_000, "Apache-2.0", "خادم استنتاج عالي الإنتاجية", "PagedAttention = نموذج مفتوح سريع جدًا.", ["ai"], "يحتاج GPU."),
  R("ggml-org/llama.cpp", "llama.cpp", "ai", 90_000, "MIT", "استنتاج CPU/GPU محلي", "أفضل مسار لنماذج 7B محلية.", ["ai"]),
  R("ollama/ollama", "Ollama", "ai", 160_000, "MIT", "تشغيل LLM محلي بأمر واحد", "أسهل بيئة LLM محلية للاختبار.", ["ai"]),
  R("BerriAI/litellm", "LiteLLM", "ai", 40_000, "MIT", "بوابة 100+ نموذج بواجهة OpenAI", "نفس فلسفة our model-router.", ["ai"]),
  R("unslothai/unsloth", "Unsloth", "ai", 83_255, "Apache-2.0", "تدريب LoRA أسرع 2x", "أرخص تخصيص مفتوح على GPU صغير.", ["ai"]),
  R("huggingface/trl", "TRL", "ai", 19_956, "Apache-2.0", "RLHF/DPO/SFT", "المرجع الرسمي لتخصيص النماذج.", ["ai"]),
  R("axolotl-ai-cloud/axolotl", "Axolotl", "ai", 12_787, "Apache-2.0", "واجهة تدريب موحدة", "تهيئة تدريب من YAML.", ["ai"]),
  R("run-llama/llama_index", "LlamaIndex", "ai", 44_000, "MIT", "إطار RAG", "أفضل مصدر لأنماط الاسترجاع والاستشهاد.", ["ai", "data"]),
  R("modelcontextprotocol/servers", "MCP Servers", "ai", 70_000, "MIT", "بروتوكول سياق النماذج + سيرفرات", "المعيار الجديد لربط الأدوات بالنموذج.", ["ai"]),
  R("punkpeye/awesome-mcp-servers", "Awesome MCP", "ai", 60_000, "MIT", "فهرس سيرفرات MCP", "أسرع طريقة لربط النظام البيئي.", ["ai"]),
  R("pgvector/pgvector", "pgvector", "data", 16_000, "PostgreSQL", "بحث متجهي داخل Postgres", "RAG دون خدمة إضافية.", ["data", "ai"]),
  R("duckdb/duckdb", "DuckDB", "data", 28_000, "MIT", "تحليلات SQL داخل العملية", "تحليل CSV/Parquet ضخم بدون خادم.", ["data"]),
  R("pandas-dev/pandas", "pandas", "data", 45_000, "BSD-3-Clause", "معالجة بيانات Python", "التنظيف والتحليل اليومي.", ["data"]),
  R("apache/airflow", "Airflow", "data", 40_000, "Apache-2.0", "تنسيق ETL", "مهام بيانات مجدولة.", ["data"], "ثقيل — لا حاجة له في V1."),
  R("drizzle-team/drizzle-orm", "Drizzle ORM", "data", 28_000, "Apache-2.0", "ORM مكتوب بالأ Typescript", "هجرات آمنة وtypes.", ["data", "api"]),
];

/* ═══════════════════ 7 · Tooling & security (7) ═══════════════════ */

const TOOLS: EcoRepo[] = [
  R("microsoft/playwright", "Playwright", "tools", 76_000, "Apache-2.0", "E2E متعدد المتصفحات", "سكربت «دخان» قبل كل تسليم.", ["web", "mobile", "game"]),
  R("vitest-dev/vitest", "Vitest", "tools", 15_000, "MIT", "اختبار وحدة سريع", "اختبارات في نفس مسارات Vite.", ["web", "api", "game"]),
  R("biomejs/biome", "Biome", "tools", 20_000, "MIT", "Lint+format Rust", "بديل سريع لـ ESLint/Prettier.", ["web", "desktop"]),
  R("OAI/OpenAPI-Specification", "OpenAPI Spec", "docs", 30_000, "Apache-2.0", "معيار وصف APIs", "عقود API قبل الكود.", ["api"]),
  R("gitleaks/gitleaks", "Gitleaks", "tools", 20_000, "MIT", "كشف الأسرار في Git", "بوابة أمان قبل كل دفع.", ["*"]),
  R("semgrep/semgrep", "Semgrep", "tools", 12_000, "LGPL-2.1", "تحليل كود أنماط أمنية", "فحص حقن/أسرار في الوكيل.", ["api", "web"], "LGPL — استخدام كأداة مستقلة آمن."),
  R("neondatabase/neon", "Neon", "data", 18_000, "Apache-2.0", "Postgres serverless", "قاعدة Vercel الافتراضية.", ["data", "api", "web"]),
];

/* ═══════════════════ 8 · Knowledge & docs (5) ═══════════════════ */

const DOCS: EcoRepo[] = [
  R("openai/openai-cookbook", "OpenAI Cookbook", "docs", 70_000, "MIT", "وصفات OpenAI عملية", "أنماط استدعاء أدوات/RAG مجربة.", ["ai"]),
  R("anthropics/anthropic-cookbook", "Anthropic Cookbook", "docs", 15_000, "MIT", "وصفات Claude", "أنماط tool-use وlong-context.", ["ai"]),
  R("rasbt/LLMs-from-scratch", "LLMs from Scratch", "docs", 50_000, "Apache-2.0", "كتاب بناء LLM خطوة بخطوة", "فهم عميق للتدريب والتقييم.", ["ai"]),
  R("microsoft/markitdown", "MarkItDown", "docs", 60_000, "MIT", "تحويل أي مستند إلى Markdown", "فك PDF/DOCX/PPTX إلى نص نظيف للـLLM.", ["data", "ai"]),
  R("upstash/context7", "Context7", "docs", 40_000, "Apache-2.0", "وثائق حديثة للنماذج عبر MCP", "منع هلوسة APIs قديمة.", ["ai"]),
];

export const ECOSYSTEM: EcoRepo[] = [...SKILLS, ...AGENTS, ...GAME, ...WEB, ...DEVICES, ...AIDATA, ...TOOLS, ...DOCS];

export const ECO_BY_ID: Map<string, EcoRepo> = new Map(ECOSYSTEM.map((r) => [r.id.toLowerCase(), r]));

export function ecoById(id: string): EcoRepo | undefined {
  return ECO_BY_ID.get(id.toLowerCase());
}

export const ECO_CATEGORIES: { id: string; ar: string; emoji: string }[] = [
  { id: "all", ar: "الكل", emoji: "🌍" },
  { id: "skills", ar: "مكتبات مهارات", emoji: "🧩" },
  { id: "agents", ar: "أطر وكلاء", emoji: "🤖" },
  { id: "game", ar: "ألعاب", emoji: "🎮" },
  { id: "web", ar: "ويب", emoji: "🌐" },
  { id: "mobile", ar: "جوال", emoji: "📱" },
  { id: "desktop", ar: "سطح مكتب", emoji: "🖥️" },
  { id: "ai", ar: "ذكاء اصطناعي", emoji: "🧠" },
  { id: "data", ar: "بيانات", emoji: "📊" },
  { id: "tools", ar: "أدوات", emoji: "🧰" },
  { id: "docs", ar: "معرفة", emoji: "📚" },
];

/* ─────────────────────── إحصاءات ─────────────────────── */

export type EcoStats = {
  repos: number;
  stars: number;
  cats: number;
  perGate: Record<Gate, number>;
};

export function ecoStats(): EcoStats {
  const perGate: Record<Gate, number> = { web: 0, mobile: 0, desktop: 0, game: 0, ai: 0, data: 0, api: 0 };
  let stars = 0;
  for (const r of ECOSYSTEM) {
    stars += r.stars;
    for (const g of r.gates) if (g === "*") for (const k of Object.keys(perGate) as Gate[]) perGate[k]++;
    else perGate[g]++;
  }
  return { repos: ECOSYSTEM.length, stars, cats: ECO_CATEGORIES.length - 1, perGate };
}

/* ─────────────────────── جهاز الإقلاع ─────────────────────── */

export type BootstrapLayer = { layer: string; pick: EcoRepo[]; rule: string };

const LAYER_RULES: Record<Gate, { layer: string; ids: string[]; rule: string }[]> = {
  web: [
    { layer: "الإطار", ids: ["vercel/next.js", "vitejs/vite"], rule: "افترضيًا Next.js App Router؛ Vite للمشاريع الصغيرة/الألعاب" },
    { layer: "التنسيق", ids: ["tailwindlabs/tailwindcss", "shadcn-ui/ui"], rule: "توكنز + مكونات متسقة" },
    { layer: "الحالة", ids: ["pmndrs/zustand"], rule: "لا Redux في V1" },
    { layer: "الجودة", ids: ["microsoft/playwright", "vitest-dev/vitest", "biomejs/biome"], rule: "اختبار دخان + وحدة قبل كل تسليم" },
    { layer: "الأمان", ids: ["gitleaks/gitleaks", "OAI/OpenAPI-Specification"], rule: "لا أسرار + عقد API" },
  ],
  api: [
    { layer: "الإطار", ids: ["vercel/next.js", "honojs/hono", "trpc/trpc"], rule: "Route Handlers للـ Next، Hono للـ edge/functions المستقلة" },
    { layer: "المصادقة", ids: ["nextauthjs/next-auth"], rule: "جلسات آمنة + مفاتيح API مع hashing" },
    { layer: "البيانات", ids: ["drizzle-team/drizzle-orm", "neondatabase/neon", "pgvector/pgvector"], rule: "هجرات + SSL + فهرس" },
    { layer: "العقد", ids: ["OAI/OpenAPI-Specification"], rule: "لكل endpoint مثال وحدود" },
    { layer: "الاختبار", ids: ["vitest-dev/vitest"], rule: "سعيد + خطأ + 429" },
  ],
  mobile: [
    { layer: "الغلاف", ids: ["ionic-team/capacitor", "google/bundletool"], rule: "PWA → APK/AAB موقّع؛ TWA عند الحاجة" },
    { layer: "الواجهة", ids: ["JetBrains/compose-multiplatform", "tailwindlabs/tailwindcss"], rule: "Native إن أراد المستخدم؛ وإلا PWA أنيقة" },
    { layer: "الأداء", ids: ["vitejs/vite", "pmndrs/zustand"], rule: "ميزانية حجم + إقلاع بارد < 2s" },
    { layer: "الاختبار", ids: ["microsoft/playwright"], rule: "لمس + شاشات صغيرة" },
  ],
  desktop: [
    { layer: "الغلاف", ids: ["tauri-apps/tauri", "electron/electron"], rule: "Tauri افتراضيًا؛ Electron فقط إذا لازم كروميوم" },
    { layer: "الواجهة", ids: ["vercel/next.js", "sveltejs/svelte"], rule: "نفس كود الويب داخل الغلاف" },
    { layer: "التحديث", ids: ["tauri-apps/tauri"], rule: "تحديث موقع + قناة beta" },
    { layer: "الجودة", ids: ["biomejs/biome"], rule: "lint + حدود حجم" },
  ],
  game: [
    { layer: "المحرك", ids: ["phaserjs/phaser", "mrdoob/three.js", "pixijs/pixijs", "godotengine/godot"], rule: "2D ويب: Phaser · 3D ويب: Three.js · لعبة كاملة: Godot" },
    { layer: "الفيزياء", ids: ["mrdoob/three.js"], rule: "substeps 60Hz + clamp" },
    { layer: "الأداء", ids: ["vitejs/vite"], rule: "Pixel ratio ≤ 1.5 + تدرّج" },
    { layer: "التسليم", ids: ["microsoft/playwright"], rule: "سكربت لعب تلقائي" },
  ],
  ai: [
    { layer: "النماذج", ids: ["huggingface/transformers", "vllm-project/vllm", "ollama/ollama", "ggml-org/llama.cpp"], rule: "API أولًا، محلي عند الخصوصية/التكلفة" },
    { layer: "التوجيه", ids: ["BerriAI/litellm"], rule: "failover بين مزودين" },
    { layer: "RAG", ids: ["run-llama/llama_index", "pgvector/pgvector"], rule: "استشهاد إجباري" },
    { layer: "التخصيص", ids: ["unslothai/unsloth", "huggingface/trl"], rule: "LoRA فقط عند ≥500 عينة مقيّمة" },
    { layer: "الأدوات", ids: ["modelcontextprotocol/servers"], rule: "MCP للربط القياسي" },
  ],
  data: [
    { layer: "التحليل", ids: ["duckdb/duckdb", "pandas-dev/pandas"], rule: "DuckDB للنص/Parquet الكبير؛ pandas للتنظيف" },
    { layer: "القاعدة", ids: ["neondatabase/neon", "drizzle-team/drizzle-orm"], rule: "Postgres + هجرات" },
    { layer: "البحث المتجهي", ids: ["pgvector/pgvector"], rule: "داخل نفس القاعدة" },
    { layer: "الوثائق", ids: ["microsoft/markitdown"], rule: "تحويل كل شيء إلى Markdown" },
  ],
};

export function launchReady(gate: Gate): BootstrapLayer[] {
  const rules = LAYER_RULES[gate] ?? LAYER_RULES.web;
  return rules.map((r) => ({
    layer: r.layer,
    rule: r.rule,
    pick: r.ids.map((id) => ecoById(id)).filter((r): r is EcoRepo => Boolean(r)),
  }));
}

/** أعلى 10 مستودعات حسب النجوم في بوابة معينة. */
export function topRepos(gate?: Gate, limit = 10): EcoRepo[] {
  return [...ECOSYSTEM]
    .filter((r) => !gate || r.gates.includes(gate) || r.gates.includes("*"))
    .sort((a, b) => b.stars - a.stars)
    .slice(0, limit);
}

/* ─────────────────────── GitHub API (اختياري) ─────────────────────── */

type Cached = { at: number; stars: number; license: string; pushedAt: string; archived: boolean; desc: string };
const g = globalThis as typeof globalThis & { __atelierEcoCache?: Map<string, Cached> };
const cache = g.__atelierEcoCache ?? (g.__atelierEcoCache = new Map());

function ghToken(): string | undefined {
  const t = (process.env.GITHUB_TOKEN ?? process.env.GH_TOKEN ?? "").trim();
  return t || undefined;
}

export function githubEnabled(): boolean {
  return Boolean(ghToken());
}

async function ghJson<T>(url: string): Promise<T | null> {
  const token = ghToken();
  const ctl = new AbortController();
  const timer = setTimeout(() => ctl.abort(), 8000);
  try {
    const res = await fetch(url, {
      headers: {
        Accept: "application/vnd.github+json",
        "User-Agent": "Nexus-Atelier/20",
        ...(token ? { Authorization: `Bearer ${token}` } : {}),
      },
      signal: ctl.signal,
      cache: "no-store",
    });
    if (!res.ok) return null;
    return (await res.json()) as T;
  } catch {
    return null;
  } finally {
    clearTimeout(timer);
  }
}

export type LiveRepo = Cached & { id: string; fromCache: boolean };

/** تحديث نجوم/رخصة مستودع واحد (كاش 10 دقائق). */
export async function refreshRepo(id: string): Promise<LiveRepo | null> {
  const key = id.toLowerCase();
  const hit = cache.get(key);
  if (hit && Date.now() - hit.at < 10 * 60_000) return { ...hit, id, fromCache: true };
  const data = await ghJson<{
    stargazers_count?: number;
    license?: { spdx_id?: string } | null;
    pushed_at?: string;
    archived?: boolean;
    description?: string;
  }>(`https://api.github.com/repos/${id}`);
  if (!data) return hit ? { ...hit, id, fromCache: true } : null;
  const live: Cached = {
    at: Date.now(),
    stars: data.stargazers_count ?? hit?.stars ?? 0,
    license: data.license?.spdx_id && data.license.spdx_id !== "NOASSERTION" ? data.license.spdx_id : hit?.license ?? "unknown",
    pushedAt: data.pushed_at ?? hit?.pushedAt ?? "",
    archived: Boolean(data.archived),
    desc: (data.description ?? "").slice(0, 300),
  };
  cache.set(key, live);
  return { ...live, id, fromCache: false };
}

/** تحديث أفضل N مستودعًا في بوابة (متوازٍ مع سقف). */
export async function refreshTop(gate?: Gate, n = 8): Promise<LiveRepo[]> {
  if (!githubEnabled()) return [];
  const targets = topRepos(gate, n);
  const out: LiveRepo[] = [];
  for (let i = 0; i < targets.length; i += 4) {
    const batch = await Promise.all(targets.slice(i, i + 4).map((r) => refreshRepo(r.id)));
    for (const b of batch) if (b) out.push(b);
  }
  return out;
}

/** إحصاء نجوم لمجموعة مهارات عبر GitHub GraphQL (اختياري). */
export async function repoHealth(): Promise<{ checked: number; offline: boolean; oldestPush: string }> {
  const top = topRepos(undefined, 12);
  const live = await Promise.all(top.map((r) => refreshRepo(r.id)));
  const got = live.filter((x): x is LiveRepo => Boolean(x));
  const pushes = got.map((x) => x.pushedAt).filter(Boolean).sort();
  return {
    checked: got.length,
    offline: !githubEnabled() || got.length === 0,
    oldestPush: pushes[0] ?? "",
  };
}

/** ملخص نصي للبرومبت: أي مستودعات نستعمل لهذه البوابة ولماذا. */
export function bootstrapPrompt(gate: Gate): string {
  const layers = launchReady(gate);
  return layers
    .map((l) => `- ${l.layer}: ${l.pick.map((p) => `${p.name} (${p.id}, ${p.license})`).join(" · ")} — ${l.rule}`)
    .join("\n");
}
