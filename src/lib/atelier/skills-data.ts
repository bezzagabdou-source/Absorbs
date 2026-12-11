/**
 * ═══════════════════════════════════════════════════════════════════════════
 *  NEXUS ATELIER · مكتبة المهارات  (114 مهارة)
 * ═══════════════════════════════════════════════════════════════════════════
 *  كل مهارة = «إجراء صغير عالي الجودة» مأخوذ من أفضل ممارسات مستودعات
 *  مفتوحة المصدر المرجعية (Anthropic Skills · Superpowers · Godot · Phaser ·
 *  Three.js · Next.js · Compose · DuckDB · vLLM …) مع «بوابة جودة» إلزامية:
 *  الوكيل لا يعتبر العمل منجزًا قبل استيفائها.
 *
 *  هذا الملف نقيّ (لا imports) ويُستعمل في الخادم والواجهة معًا.
 */

import { SKILL_CATEGORIES, categoryById, l, type Skill, type SkillCategoryId } from "./types";

/* ═══════════════════ 1 · مكتبة الاكتشاف (10) ═══════════════════ */

const DISCOVER: Skill[] = [
  { id: "web-recon", cat: "discover", level: 5, name: l("استكشاف ويب", "Web recon"), does: "شرح الفكرة: كيف تُبنى اليوم؟ منافسون، أسعار، وثائق رسمية.", gate: "3 مصادر حديثة على الأقل مع روابط", repo: "addyosmani/agent-skills", engines: ["web_search"] },
  { id: "repo-recon", cat: "discover", level: 5, name: l("استكشاف مستودعات", "Repo recon"), does: "إيجاد مستودعات GitHub الأقرب للهدف مع نجومها وتحت أي رخصة.", gate: "5 مستودعات مرشحة + سبب اختيار كل واحد", repo: "VoltAgent/awesome-agent-skills", engines: ["ecosystem_scout"] },
  { id: "source-trust", cat: "discover", level: 4, name: l("فحص الثقة", "Source trust"), does: "ترتيب المصادر: رسمي > مستودع نشط > مقال؛ ورفض المحتوى مجهول الهوية.", gate: "كل ادعاء رئيسي مسنود بمصدر", engines: ["web_search"] },
  { id: "prior-art", cat: "discover", level: 4, name: l("الفن السابق", "Prior art"), does: "قبل أي تصميم: هل يوجد حل جاهز أفضل من البناء من الصفر؟", gate: "قرار «ابنِ / أعد استخدام / ادمج» مكتوب", engines: ["ecosystem_scout"] },
  { id: "feature-matrix", cat: "discover", level: 3, name: l("مصفوفة ميزات", "Feature matrix"), does: "جدول مقارنة ميزات المنافسين مقابل ما سنبنيه.", gate: "جدول 3 أعمدة على الأقل", engines: ["chart_build"] },
  { id: "price-scan", cat: "discover", level: 3, name: l("فحص أسعار", "Pricing scan"), does: "أسعار النماذج/الاستضافة الحالية لاختيار رخيص-وقوي.", gate: "مقارنة $/1M tokens أو $/GB", engines: ["web_search"] },
  { id: "doc-grab", cat: "discover", level: 4, name: l("سحب وثائق", "Docs grab"), does: "قراءة وثائق API الرسمية وتلخيص العقد (endpoints، حدود، أخطاء).", gate: "ملخص عقد + مثال طلب ناجح", engines: ["read_page"] },
  { id: "example-hunt", cat: "discover", level: 4, name: l("صيد أمثلة", "Example hunt"), does: "إيجاد مثال شغّال (repo أو sandbox) قبل الاختراع.", gate: "مثال واحد كامل مقروء", repo: "addyosmani/agent-skills", engines: ["web_search"] },
  { id: "trend-watch", cat: "discover", level: 2, name: l("رصد اتجاهات", "Trend watch"), does: "أحدث إصدارات الأدوات الأساسية ومدى استقرارها قبل الاعتماد.", gate: "ذكر الإصدارات المستهدفة", engines: ["ecosystem_scout"] },
  { id: "competitor-teardown", cat: "discover", level: 4, name: l("تفكيك منافس", "Competitor teardown"), does: "تحليل بنية موقع/تطبيق منافس: التقنيات والأداء والفجوات.", gate: "3 فجوات قابلة للاستغلال", engines: ["web_verify", "web_search"] },
];

/* ═══════════════════ 2 · التخطيط (10) ═══════════════════ */

const PLAN: Skill[] = [
  { id: "brief", cat: "plan", level: 5, name: l("البريف التنفيذي", "Executive brief"), does: "تحويل الطلب الغامض إلى: هدف، مستخدمون، نطاق، خارج النطاق، معايير نجاح.", gate: "5 بنود مكتوبة قبل أي كود", engines: ["kb_search"] },
  { id: "todo-plan", cat: "plan", level: 5, name: l("خطة مهام", "Todo plan"), does: "تقسيم المشروع إلى مهام ≤ 90 دقيقة لكل مهمة مع ترتيب اعتماديات.", gate: "كل مهمة قابلة للتحقق بشكل منفرد", engines: ["plan_todo"] },
  { id: "architecture", cat: "plan", level: 5, name: l("معمارية", "Architecture"), does: "حدود المكونات، تدفق البيانات، نقاط الفشل، قرارات ADR قصيرة.", gate: "مخطط مكوّنات + سبب كل قرار", engines: ["kb_search"] },
  { id: "data-model", cat: "plan", level: 5, name: l("نموذج البيانات", "Data model"), does: "كيانات وعلاقات وفهارس قبل الكود — التغيير لاحقًا أغلى 10×.", gate: "ERD نصي + قيود تكامل Referential", engines: ["data_tools"] },
  { id: "api-contract", cat: "plan", level: 5, name: l("عقد API", "API contract"), does: "تحديد المسارات والمدخلات والمخرجات وأكواد الأخطاء أولًا (contract-first).", gate: "OpenAPI/جدول endpoints مكتمل", repo: "OAI/OpenAPI-Specification" },
  { id: "risk-register", cat: "plan", level: 4, name: l("سجل مخاطر", "Risk register"), does: "أسوأ 7 سيناريوهات فشل + خطة تخفيف لكل واحد.", gate: "مخاطر مرتّبة × احتمال × أثر" },
  { id: "milestones", cat: "plan", level: 4, name: l("معالم", "Milestones"), does: "M1 قابل للتشغيل خلال ساعة، ثم توسيع — لا «بناء كل شيء ثم تجربة».", gate: "معلم أول يعمل فعليًا", engines: ["release_checklist"] },
  { id: "estimation", cat: "plan", level: 3, name: l("تقدير", "Estimation"), does: "تقدير الواقعي (P50/P90) مع ذكر أكبر مخفي.", gate: "رقمان + افتراضات معلنة" },
  { id: "scope-guard", cat: "plan", level: 4, name: l("حارس النطاق", "Scope guard"), does: "رفض أو تأجيل ما يضر V1 واقتراح بديل أصغر منه.", gate: "قائمة «لن نبني الآن» موجبة" },
  { id: "acceptance-tests", cat: "plan", level: 5, name: l("معايير قبول", "Acceptance tests"), does: "تحويل الميزات إلى جمل «بشرط أن…» قابلة للاختبار قبل التنفيذ.", gate: "معيار لكل ميزة V1", engines: ["release_checklist"] },
];

/* ═══════════════════ 3 · الألعاب (14) ═══════════════════ */

const GAME: Skill[] = [
  { id: "game-loop", cat: "game", level: 5, name: l("حلقة اللعبة", "Game loop"), does: "fixed-step update + render مستقل عن FPS، مع delta clamp.", gate: "الحركة متساوية على 30 و60 و144 هرتز", repo: "phaserjs/phaser", engines: ["game_forge"] },
  { id: "input-abstraction", cat: "game", level: 4, name: l("طبقة إدخال", "Input layer"), does: "كيبورد + لمس + جيمباد خلف واجهة واحدة (Virtual Input).", gate: "اللعبة تُلعب باللمس والكيبورد", engines: ["game_forge"] },
  { id: "physics-tune", cat: "game", level: 5, name: l("ضبط فيزياء", "Physics tuning"), does: "جاذبية، تعارضات، substeps، أرضية مسطحة — لا كائنات تفلت من العالم.", gate: "لا سقوط عبر الأرضية في 5 دقائق لعب", repo: "mrdoob/three.js" },
  { id: "procedural-gen", cat: "game", level: 5, name: l("توليد إجرائي", "Procedural gen"), does: "مستويات/خرائط ببذرة عشوائية قابلة للتكرار (seeded).", gate: "نفس البذرة = نفس المستوى", repo: "godotengine/godot" },
  { id: "enemy-ai", cat: "game", level: 5, name: l("ذكاء أعداء", "Enemy AI"), does: "حالات: دورية → مطاردة → هجوم → هروب، بسلوك قراءة اللاعب.", gate: "3 حالات على الأقل تعمل", repo: "libgdx/libgdx" },
  { id: "level-design", cat: "game", level: 4, name: l("تصميم مستوى", "Level design"), does: "منحنى صعوبة، مكافآت، ومسار تعليمي (teach → test → twist).", gate: "أول 60 ثانية تُعلّم اللعب بلا نص", repo: "gamedev-skills/awesome-gamedev-agent-skills" },
  { id: "ui-hud", cat: "game", level: 4, name: l("واجهة اللعب", "HUD"), does: "HUD واضح: صحة/نقاط/عدّاد + شاشة بداية/نهاية.", gate: "لا HUD يغطي أزرار اللمس", engines: ["game_forge"] },
  { id: "audio-juice", cat: "game", level: 3, name: l("صوت وإحساس", "Audio & juice"), does: "مؤثرات WebAudio مولّدة (لا ملفات) + اهتزاز شاشة خفيف.", gate: "كل حدث مهم له صدى/وميض", engines: ["game_forge"] },
  { id: "save-load", cat: "game", level: 4, name: l("حفظ واستعادة", "Save/Load"), does: "حفظ الحالة في localStorage بإصدار (versioned) مع ترقية آمنة.", gate: "إعادة تحميل الصفحة تستأنف اللعب" },
  { id: "mobile-game", cat: "game", level: 5, name: l("لعبة محمول", "Mobile game"), does: "لمس، أمانة بدقة DPR، شريط علوي آمن، منع zoom، أداء 60fps.", gate: "تعمل على شاشة 360px بلا قص", repo: "gamedev-skills/awesome-gamedev-agent-skills" },
  { id: "threejs-scene", cat: "game", level: 5, name: l("مشهد 3D", "Three.js scene"), does: "مشهد 3D داكن مع إضاءة محسوبة وshadow map وتحكم كاميرا.", gate: "≥ 45 FPS على جهاز متوسط", repo: "mrdoob/three.js", engines: ["forge"] },
  { id: "roguelike-systems", cat: "game", level: 4, name: l("أنظمة روجلايك", "Roguelike systems"), does: "غرف، عناصر، ترقيات، وموت داكن مع إعادة لعب عالية.", gate: "3 جولات مختلفة على الأقل", repo: "pixijs/pixijs" },
  { id: "game-economy", cat: "game", level: 4, name: l("اقتصاد اللعبة", "Game economy"), does: "مصادر العملة/الصرف بحيث يبقى التقدم ممتعًا (منحنى أسّي).", gate: "جدول تكاليف لا يسبب جمودًا أو تضخمًا" },
  { id: "playtest", cat: "game", level: 5, name: l("اختبار لعب", "Playtest"), does: "محاكاة لاعب: أول 3 دقائق — أين يموت؟ أين يملّ؟ ثم إصلاح.", gate: "تقرير 5 ملاحظات وإصلاح ما كسر التوازن", engines: ["game_forge"] },
];

/* ═══════════════════ 4 · الويب (14) ═══════════════════ */

const WEB: Skill[] = [
  { id: "semantic-html", cat: "web", level: 5, name: l("HTML دلالي", "Semantic HTML"), does: "بنية landmarks + heading واحد h1 + تسميات ARIA أصلية لا يدوية.", gate: "0 أخطاء بنية في فحص محلي", repo: "vercel/next.js" },
  { id: "design-system", cat: "web", level: 5, name: l("نظام تصميم", "Design system"), does: "توكنز لون/مسافة/ورد + مكونات موحّدة بدل قيم متناثرة.", gate: "كل الألوان من التوكنز", repo: "tailwindlabs/tailwindcss" },
  { id: "responsive-grid", cat: "web", level: 5, name: l("شبكة متجاوبة", "Responsive grid"), does: "Mobile-first، container queries، بلا overflow أفقي.", gate: "360/768/1280 كلها بلا كسر", repo: "shadcn-ui/ui" },
  { id: "typography-rtl", cat: "web", level: 5, name: l("طباعة RTL", "RTL typography"), does: "تنسيق عربي صحيح: اتجاه، ارتفاع سطر، لا تشابك حروف.", gate: "مراجعة عربية على 3 مقاسات", repo: "shadcn-ui/ui" },
  { id: "interaction-motion", cat: "web", level: 4, name: l("حركة تفاعل", "Motion"), does: "انتقالات ≤ 300ms، prefers-reduced-motion، لا حركة بلا هدف.", gate: "لا حركة تسبب lag على جهاز ضعيف" },
  { id: "form-security", cat: "web", level: 5, name: l("نماذج آمنة", "Form security"), does: "تحقق خادمي، حدود معدل، حماية CSRF/النماذج المكررة.", gate: "كل نموذج له تحقق خادمي", repo: "OWASP/CheatSheetSeries" },
  { id: "seo-meta", cat: "web", level: 4, name: l("SEO", "SEO"), does: "title/description/OG/sitemap/JSON-LD لكل صفحة.", gate: "كل الصفحات العامة لها metadata" },
  { id: "perf-core-vitals", cat: "web", level: 5, name: l("أداء الويب", "Core Web Vitals"), does: "LCP < 2.5s، صور محسّنة، لا JS غير ضروري في أول تحميل.", gate: "صور lazy + أبعاد محددة" },
  { id: "pwa-offline", cat: "web", level: 4, name: l("PWA أوفلاين", "PWA offline"), does: "manifest + service worker + تجربة بلا شبكة.", gate: "تعمل بعد قطع الشبكة", repo: "vite-pwa/vite-plugin-pwa" },
  { id: "state-mgmt", cat: "web", level: 5, name: l("إدارة حالة", "State"), does: "حالة خادم ≠ حالة عرض؛ لا مصادر حق مزدوجة.", gate: "لا حالة مشتقة مكررة في الكود", repo: "pmndrs/zustand" },
  { id: "auth-flow", cat: "web", level: 5, name: l("مصادقة", "Auth"), does: "جلسات قصيرة + refresh، أدوار، تسجيل خروج فعّال.", gate: "اختبار دخول/خروج/انتهاء صلاحية", repo: "nextauthjs/next-auth" },
  { id: "i18n", cat: "web", level: 4, name: l("تعريب", "i18n"), does: "ar/en/fr من قاموس واحد بلا نصوص مدفونة، اتجاه تلقائي.", gate: "لا نصوص إنجليزية مدفونة في JSX" },
  { id: "error-boundaries", cat: "web", level: 4, name: l("حدود أخطاء", "Error boundaries"), does: "لا شاشة بيضاء: حدود + رسالة + إعادة محاولة.", gate: "تخمين فشل واجهة واحدة يظهر زر إعادة" },
  { id: "a11y", cat: "web", level: 5, name: l("إتاحة", "Accessibility"), does: "تباين ≥ 4.5، تركيز واضح، تنقل بلوحة المفاتيح.", gate: "Tab عبر كل الأزرار + تباعد لمس 44px" },
];

/* ═══════════════════ 5 · هندسة البرمجيات (14) ═══════════════════ */

const CODE: Skill[] = [
  { id: "types-first", cat: "code", level: 5, name: l("الأنواع أولًا", "Types first"), does: "عند التعامل مع بيانات خارجية: نوع المدخل داخل، نوع التطبيع، ثم الكود.", gate: "0 استخدام any بدون تعليق", repo: "microsoft/TypeScript" },
  { id: "small-diffs", cat: "code", level: 5, name: l("تغييرات صغيرة", "Small diffs"), does: "تغيير واحد لكل مرة؛ لا خلط تنسيق + ميزة + إصلاح.", gate: "كل ملف معدّل له سبب واحد" },
  { id: "tests-first", cat: "code", level: 5, name: l("اختبار أولًا", "Tests"), does: "اختبار يفشل → إصلاح → أخضر. واجهات API تُختبر لا تُفترض.", gate: "اختبار مسار سعيد + مسار خطأ", repo: "vitest-dev/vitest" },
  { id: "error-handling", cat: "code", level: 5, name: l("معالجة أخطاء", "Error handling"), does: "لا catch فارغ؛ خطأ نوعي مع سياق وبلا تسريب أسرار.", gate: "كل catch له سلوك", repo: "eslint/eslint" },
  { id: "perf-profile", cat: "code", level: 4, name: l("قياس ثم تحسين", "Measure first"), does: "لا تحسين قبل قياس: profiler أو benchmark مع أرقام.", gate: "رقم قبل/بعد مكتوب" },
  { id: "secure-coder", cat: "code", level: 5, name: l("أمان الكود", "Secure coder"), does: "لا eval/dangerouslySetInnerHTML على مدخل مستخدم، ولا أسرار في كود.", gate: "0 أسرار + 0 حقن واضح", repo: "semgrep/semgrep", engines: ["code_analyze"] },
  { id: "refactor-discipline", cat: "code", level: 4, name: l("انضباط إعادة الهيكلة", "Refactor"), does: "فصل السلوك عن الشكل: لا إعادة هيكلة أثناء إصلاح خطأ.", gate: "سلوك الإخراج مُختبَر قبل وبعد" },
  { id: "dependency-judgment", cat: "code", level: 4, name: l("حكم التبعيات", "Dependencies"), does: "قبل إضافة حزمة: حدّث، نشط، رخصة، حجم، بديل مدمج؟", gate: "قرار مكتوب لماذا لا نستخدم الكود المدمج", repo: "nodejs/node" },
  { id: "logging-observability", cat: "code", level: 4, name: l("سجلات", "Logging"), does: "أحداث منظمة (id, duration, error code) بلا PII.", gate: "كل خطأ خادم قابل للتتبع بمعرّف" },
  { id: "concurrency", cat: "code", level: 5, name: l("تزامن", "Concurrency"), does: "أقفال، أزميلات الإلغاء، حدود متزامنة، لا سباقات.", gate: "اختبار ضغط 100+ طلب متزامن", repo: "golangci/golangci-lint" },
  { id: "streaming-io", cat: "code", level: 4, name: l("بثّ ومقاطع", "Streaming IO"), does: "معالجة الملفات الكبيرة على أجزاء، لا تحميل كامل للذاكرة.", gate: "ملف 200MB يُعالج بذاكرة < 50MB" },
  { id: "db-migrations", cat: "code", level: 5, name: l("هجرات قاعدة بيانات", "DB migrations"), does: "هجرات للأمام فقط، idempotent، مع خطة رجوع.", gate: "تشغيل الهجرة مرتين بلا خطأ", repo: "drizzle-team/drizzle-orm" },
  { id: "clean-api", cat: "code", level: 4, name: l("API نظيف", "Clean API"), does: "أكواد HTTP صحيحة، رسائل ثابتة، صفحة أخطاء موحّدة.", gate: "جدول بوضع 200/400/401/404/429/500", repo: "trpc/trpc" },
  { id: "ci-quality", cat: "code", level: 4, name: l("جودة CI", "CI quality"), does: "typecheck + lint + test قبل أي دمج، وكلها سريعة < 5 دقائق.", gate: "CI أخضر على فرع نظيف", repo: "biomejs/biome" },
];

/* ═══════════════════ 6 · أندرويد (8) ═══════════════════ */

const ANDROID: Skill[] = [
  { id: "android-env", cat: "android", level: 5, name: l("بيئة أندرويد", "Android env"), does: "مشروع Kotlin/Compose أو TWA جاهز مع لمس RTL وشبكة ضعيفة.", gate: "يعمل متصفح أندرويد مع لمس سليم", repo: "JetBrains/compose-multiplatform", engines: ["android_env"] },
  { id: "touch-targets", cat: "android", level: 5, name: l("أهداف اللمس", "Touch targets"), does: "44×44px، تباعد، لا hover-only، أزرار سفلية آمنة.", gate: "كل زر يعمل بإصبع واحد" },
  { id: "safe-areas", cat: "android", level: 4, name: l("مناطق آمنة", "Safe areas"), does: "env(safe-area-inset-*) + شريط الحالة + شريط الإيماءات.", gate: "لا محتوى تحت الشريط" },
  { id: "android-build", cat: "android", level: 5, name: l("تجريد APK/AAB", "APK/AAB"), does: "CI يبني APK/AAB موقّعًا، TWA مع assetlinks، ونسخة PWA.", gate: "APK يفتح على جهاز بلا أعطال", repo: "google/bundletool" },
  { id: "offline-cache", cat: "android", level: 4, name: l("تخزين محلي", "Offline cache"), does: "IndexedDB/SQLite + طابور مزامنة + حل تعارضات.", gate: "إغلاق التطبيق ثم إعادة فتح يستعيد الحالة" },
  { id: "battery-net", cat: "android", level: 4, name: l("شبكة وبطارية", "Battery & net"), does: "لا polling ثقيل؛ retry أسّي مع احترام طاقة الجهاز.", gate: "لا طلبات فوق 1/ث عند الخمول" },
  { id: "notifications", cat: "android", level: 3, name: l("إشعارات", "Notifications"), does: "Push/Web Push مع إذن لاحق لا عند الدخول.", gate: "طلب الإذن بعد قيمة أولى" },
  { id: "play-release", cat: "android", level: 4, name: l("نشر المتجر", "Store release"), does: "توقيع، سياسة خصوصية، وصف، لقطات، ومراجعة." , gate: "قائمة متجر مكتملة", repo: "google/bundletool" },
];

/* ═══════════════════ 7 · سطح المكتب (6) ═══════════════════ */

const DESKTOP: Skill[] = [
  { id: "desktop-shell", cat: "desktop", level: 4, name: l("غلاف سطح مكتب", "Desktop shell"), does: "غلاف Tauri/Electron رفيع لا يكرر منطق الويب.", gate: "الغلاف < 10MB وحِزمة توقيع", repo: "tauri-apps/tauri" },
  { id: "fs-bridge", cat: "desktop", level: 4, name: l("جسر ملفات", "FS bridge"), does: "فتح/حفظ/سحب ملفات محلية عبر IPC آمن بلا كشف نظام.", gate: "لا وصول خارج مجلدات مختارة", repo: "electron/electron" },
  { id: "cross-build", cat: "desktop", level: 4, name: l("بناء متعدد", "Cross builds"), does: "Win/macOS/Linux من CI مرة واحدة مع توقيع.", gate: "مخرج 3 منصات في مسار عمل", repo: "tauri-apps/tauri" },
  { id: "updater", cat: "desktop", level: 4, name: l("محدث تلقائي", "Updater"), does: "تحديث موقّع مع قناة beta مستقرة.", gate: "تحديث يصل ويُثبّت" },
  { id: "offline-first", cat: "desktop", level: 5, name: l("أولوية أوفلاين", "Offline-first"), does: "كل شيء محلي أولًا، مزامنة اختيارية.", gate: "العمل بلا إنترنت كامل الوظائف" },
  { id: "hooks-editor", cat: "desktop", level: 4, name: l("محرر/إضافات", "Editor hooks"), does: "واجهات إضافات (LSP/Git hooks) بلا قفل على أداة.", gate: "إضافة تجريبية تعمل", repo: "zed-industries/zed" },
];

/* ═══════════════════ 8 · البيانات (10) ═══════════════════ */

const DATA: Skill[] = [
  { id: "schema-design", cat: "data", level: 5, name: l("تصميم مخطط", "Schema design"), does: "تطبيع 3NF حيث يفيد، وتعمّد denormalize حيث السرعة.", gate: "قيود NOT NULL/FK موثقة", engines: ["data_tools"] },
  { id: "sql-optimize", cat: "data", level: 5, name: l("تحسين استعلام", "SQL tuning"), does: "EXPLAIN، فهارس مركبة، تجنب N+1.", gate: "خطة قبل/بعد بلا Seq Scan ثقيل", repo: "duckdb/duckdb" },
  { id: "data-clean", cat: "data", level: 4, name: l("تنظيف بيانات", "Data cleaning"), does: "أنواع، قيم مفقودة، تكرارات، حدود منطقية.", gate: "تقرير جودة صفوف قبل/بعد", repo: "pandas-dev/pandas" },
  { id: "etl", cat: "data", level: 4, name: l("ETL", "ETL"), does: "سحب → تحويل → تحميل مع idempotency وإعادة تشغيل آمنة.", gate: "إعادة تشغيل تعطي نفس النتيجة", repo: "apache/airflow" },
  { id: "viz", cat: "data", level: 4, name: l("تصور بيانات", "Viz"), does: "الرسم المناسب للسؤال: خط للزمن، عمود للمقارنة، موزع للتوزيع.", gate: "محور مسمى + وحدة + مصدر", repo: "plotly/plotly.js", engines: ["chart_build"] },
  { id: "stats-judgment", cat: "data", level: 5, name: l("حكم إحصائي", "Statistics"), does: "ارتباط ≠ سبب؛ توزيعات صغيرة؛ فترات ثقة.", gate: "لا استنتاج من n < 5" },
  { id: "csv-analyze", cat: "data", level: 4, name: l("تحليل CSV", "CSV analysis"), does: "وصف الأعمدة، قيم شاذة، تجميعات، ملخص تنفيذي.", gate: "ملخص 5 أسطر + جدول أعلى 10", engines: ["data_tools"] },
  { id: "ml-baseline", cat: "data", level: 5, name: l("خط أساس للتعلم", "ML baseline"), does: "قبل أي نموذج: baseline بسيط + مقياس + تقسيم صحيح.", gate: "رقم baseline مقابل الهدف", repo: "huggingface/transformers" },
  { id: "vector-search", cat: "data", level: 5, name: l("بحث متجهي", "Vector search"), does: "RAG حقيقي: تقطيع، تضمين، فهرس HNSW، إعادة ترتيب.", gate: "MRC بسيط: 10 أسئلة، 8 إجابات صحيحة", repo: "pgvector/pgvector" },
  { id: "data-privacy", cat: "data", level: 4, name: l("خصوصية البيانات", "Data privacy"), does: "لا PII في السجلات، حذف، تصغير، تشفير عند الراحة." , gate: "مسح PII قبل التصدير" },
];

/* ═══════════════════ 9 · أنظمة AI (8) ═══════════════════ */

const AI: Skill[] = [
  { id: "prompt-contract", cat: "ai", level: 5, name: l("عقد البرومبت", "Prompt contract"), does: "هدف + دور + قيود + تنسيق مخرج + أمثلة قليلة، بلا حشو.", gate: "مخرج قابل للتحقق (JSON/جدول)" },
  { id: "tool-loop", cat: "ai", level: 5, name: l("حلقة أدوات", "Tool loop"), does: "plan → call → observe → iterate مع ميزانية وحدود.", gate: "لا حلقة بلا سقف خطوات", repo: "openai/openai-agents-python" },
  { id: "rag-design", cat: "ai", level: 5, name: l("تصميم RAG", "RAG design"), does: "سؤال → استرجاع → سياق مقيّد → جواب مع استشهاد.", gate: "كل ادعاء له مصدر مسترجع", repo: "run-llama/llama_index" },
  { id: "eval-harness", cat: "ai", level: 5, name: l("مِحَك تقييم", "Eval harness"), does: "مجموعة ذهبية + درجة + مقارنة قبل/بعد كل تغيير.", gate: "10 حالات اختبار AI تعمل معًا", repo: "openai/evals" },
  { id: "guardrails", cat: "ai", level: 4, name: l("حواجز أمان", "Guardrails"), does: "فحص مدخل/مخرج، حدود معدل، منع تسريب، إفصاح.", gate: "مثال حقن مرفوض" },
  { id: "model-selection", cat: "ai", level: 4, name: l("اختيار النموذج", "Model selection"), does: "جدول كلفة/قدرة/زمن لكل مهمة مع بديل احتياطي.", gate: "لكل مهمة نموذج أساسي + احتياطي", repo: "BerriAI/litellm", engines: ["model_router"] },
  { id: "fine-tune-plan", cat: "ai", level: 5, name: l("خطة تخصيص", "Fine-tune plan"), does: "متى LoRA/SFT أرخص من prompt؟ بيانات، تكلفة، تقييم.", gate: "قرار + بيانات ≥ 500 عينة أو لا تخصيص", repo: "unslothai/unsloth" },
  { id: "local-llm", cat: "ai", level: 4, name: l("LLM محلي", "Local LLM"), does: "Ollama/llama.cpp للتشغيل الخاص والنسخ الاحتياطي.", gate: "نموذج 7B يعمل محليًا بلا شبكة", repo: "ollama/ollama" },
];

/* ═══════════════════ 10 · التشغيل والنشر (8) ═══════════════════ */

const DEVOPS: Skill[] = [
  { id: "env-secrets", cat: "devops", level: 5, name: l("أسرار البيئة", "Secrets"), does: "لا مفتاح في Git، سقالة env.example، تدوير دوري.", gate: "فحص repository بلا سرّ", repo: "gitleaks/gitleaks" },
  { id: "deploy-preview", cat: "devops", level: 5, name: l("نشر معاينة", "Deploy preview"), does: "كل تغيير له رابط معاينة قبل الإنتاج.", gate: "رابط معاينة يعمل", repo: "vercel/vercel", engines: ["deploy_bundle"] },
  { id: "db-prod", cat: "devops", level: 5, name: l("قاعدة إنتاج", "Prod DB"), does: "اتصال مجمّع، SSL، تجمع صغير، نسخ احتياطي، مراقبة.", gate: "اختبار اتصال + health check", repo: "neondatabase/neon" },
  { id: "observability", cat: "devops", level: 4, name: l("رصد", "Observability"), does: "health/ready + مقاييس + تنبيهات فشل النشر.", gate: "لوحة حالة بسيطة" },
  { id: "ci-cd", cat: "devops", level: 5, name: l("CI/CD", "CI/CD"), does: "بناء واختبار تلقائي كل دفع + نشر مشروط بالاختبارات.", gate: "CI أخضر + تراجع خطة", repo: "actions/checkout" },
  { id: "infra-as-code", cat: "devops", level: 4, name: l("بنية ككود", "IaC"), does: "بلا نقرات يدوية: ملفات إعداد قابلة لإعادة التشغيل.", gate: "كل الخطوات موثقة في الملفات" },
  { id: "rate-limit", cat: "devops", level: 4, name: l("حدود معدل", "Rate limits"), does: "حماية كل نقطة عامة + طوابير + تكرار آمن.", gate: "429 مع Retry-After" },
  { id: "backup-restore", cat: "devops", level: 5, name: l("نسخ واستعادة", "Backup/restore"), does: "نسخ منتظم مع اختبار استعادة فعلي، لا مجرد نسخ.", gate: "استعادة تجريبية ناجحة", repo: "neondatabase/neon" },
];

/* ═══════════════════ 11 · التوثيق (6) ═══════════════════ */

const DOCS: Skill[] = [
  { id: "readme-first", cat: "docs", level: 5, name: l("README أولًا", "README first"), does: "مشغل 5 أسطر + لقطات + هيكل — يفهمه غريب في 2 دقيقة.", gate: "أوامر README تنسخ وتعمل حرفيًا", repo: "docsifyjs/docsify", engines: ["doc_build"] },
  { id: "api-docs", cat: "docs", level: 4, name: l("وثائق API", "API docs"), does: "أمثلة curl + حالات خطأ + حدود معدل.", gate: "كل endpoint له مثال طلب/رد", repo: "swagger-api/swagger-ui" },
  { id: "adr", cat: "docs", level: 4, name: l("سجل قرارات", "ADR"), does: "قرار + سياق + بدائل مرفوضة + عواقب.", gate: "ADR لكل قرار معماري كبير" },
  { id: "changelog", cat: "docs", level: 4, name: l("سجل تغييرات", "Changelog"), does: "إصدار دلالي + سجل بشري مع هجرات.", gate: "كل إصدار له changelog", repo: "olivierlacan/keep-a-changelog" },
  { id: "onboarding", cat: "docs", level: 4, name: l("إعداد مطور", "Developer setup"), does: "خطوات بيئة جديدة حتى أول نجاح + أخطاء شائعة.", gate: "مطور جديد يشغل بلا مساعدة" },
  { id: "user-guide", cat: "docs", level: 4, name: l("دليل مستخدم", "User guide"), does: "مهام لا ميزات: «كيف…» بلغة المستخدم.", gate: "10 مهام أساسية موثقة", repo: "facebook/docusaurus" },
];

/* ═══════════════════ 12 · جودة التسليم (6) ═══════════════════ */

const RELEASE: Skill[] = [
  { id: "definition-of-done", cat: "release", level: 5, name: l("تعريف الإنجاز", "Definition of done"), does: "يعمل + مختبر + موثق + آمن + قابل للنشر + معروف حدوده.", gate: "6/6 قبل كلمة «تم»", engines: ["release_checklist"] },
  { id: "smoke-and-e2e", cat: "release", level: 5, name: l("دخان E2E", "Smoke & E2E"), does: "سكربت يفتح المسار الذهبي فعليًا (headless) قبل كل تسليم.", gate: "سكربت أخضر قابل لإعادة التشغيل", repo: "microsoft/playwright" },
  { id: "perf-budget", cat: "release", level: 4, name: l("ميزانية أداء", "Perf budget"), does: "سقف لحجم الحزمة، زمن التفاعل، وعدد الطلبات.", gate: "أرقام معروفة ومكتوبة" },
  { id: "a11y-audit", cat: "release", level: 4, name: l("تدقيق إتاحة", "A11y audit"), does: "فتح الصفحة كقارئ شاشة وتاب كامل قبل الإطلاق.", gate: "0 حاجز تنقل" },
  { id: "security-pass", cat: "release", level: 5, name: l("تمرير أمان", "Security pass"), does: "أسرار، رؤوس، حقن، حدود معدل، صلاحيات — قائمة تحقق.", gate: "0 حمراء في القائمة", engines: ["code_analyze"] },
  { id: "handoff-pack", cat: "release", level: 5, name: l("حزمة تسليم", "Handoff pack"), does: "ZIP: كود + README + معاينة + خطة لاحقة + ملف مصادر.", gate: "حزمة كاملة قابلة للتنزيل", engines: ["deploy_bundle"] },
];

/* ═══════════════════ التجميع ═══════════════════ */

export const SKILLS: Skill[] = [
  ...DISCOVER, ...PLAN, ...GAME, ...WEB, ...CODE, ...ANDROID,
  ...DESKTOP, ...DATA, ...AI, ...DEVOPS, ...DOCS, ...RELEASE,
].map((s) => ({ ...s, level: s.level ?? 3 }));

export const SKILL_COUNT = SKILLS.length;

export const SKILLS_BY_ID: Map<string, Skill> = new Map(SKILLS.map((s) => [s.id, s]));

export function skillById(id: string): Skill | undefined {
  return SKILLS_BY_ID.get(id);
}

/** تجميع المهارات حسب الفئة (للأزرار والفلترة في الواجهة). */
export function groupedSkills(): { cat: (typeof SKILL_CATEGORIES)[number]; skills: Skill[] }[] {
  return SKILL_CATEGORIES.map((cat) => ({
    cat,
    skills: SKILLS.filter((s) => s.cat === cat.id),
  }));
}

export function skillsOfCat(cat: SkillCategoryId): Skill[] {
  return SKILLS.filter((s) => s.cat === cat);
}

/* ─────────────── اقتراح تلقائي بحسب الوضع والنص ─────────────── */

const MODE_BASE: Record<string, SkillCategoryId[]> = {
  auto: ["discover", "plan", "release"],
  research: ["discover", "plan", "docs", "release"],
  build: ["plan", "web", "code", "release"],
  game: ["plan", "game", "release"],
  code: ["plan", "code", "release"],
  data: ["plan", "data", "docs", "release"],
  archive: ["plan", "data", "docs"],
  chat: ["discover"],
};

const KEYWORDS: { re: RegExp; cats: SkillCategoryId[] }[] = [
  { re: /لعبة|game|jeu|لعبة\s*3d|unity|unreal|godot|phaser|three|fps|rpg|منصات/i, cats: ["game"] },
  { re: /أندرويد|اندرويد|android|apk|aab|هاتف|موبايل|تطبيق جوال/i, cats: ["android", "web"] },
  { re: /سطح المكتب|desktop|تطبيق ويندوز|electron|tauri/i, cats: ["desktop"] },
  { re: /موقع|صفحة|واجهة|ويب|website|landing|ui|ux|تصميم/i, cats: ["web"] },
  { re: /api|واجهة برمجية|backend|خادم|server|قاعدة بيانات|database|sql/i, cats: ["code", "data"] },
  { re: /ذكاء|ai|نموذج|llm|rag|وكيل|agent|برومبت|prompt/i, cats: ["ai", "code"] },
  { re: /نشر|deploy|vercel|docker|ci|cd|github actions/i, cats: ["devops"] },
  { re: /توثيق|readme|docs|شرح|دليل/i, cats: ["docs"] },
  { re: /بيانات|csv|excel|تحليل|إحصاء|report|تقرير/i, cats: ["data"] },
  { re: /فك|أرشيف|archive|zip|rar|7z|ملف كبير|فك الملف/i, cats: ["data", "code"] },
];

/**
 * اقتراح مهارات ذكيًا: لكل فئة مختارة نأخذ أقوى مهارة أو اثنتين (level 5)
 * + التي تطابق كلمات مفتاحية من الهدف.
 */
export function suggestSkills(mode: string, goal = "", limit = 12): string[] {
  const cats = new Set<SkillCategoryId>(MODE_BASE[mode] ?? MODE_BASE.auto);
  for (const k of KEYWORDS) if (k.re.test(goal)) for (const c of k.cats) cats.add(c);

  const picked: Skill[] = [];
  for (const c of cats) {
    const list = SKILLS.filter((s) => s.cat === c).sort((a, b) => (b.level ?? 0) - (a.level ?? 0));
    picked.push(...list.slice(0, 2));
  }
  // كلّمات مفتاحية أكثر تحديدًا
  const extraIds = [
    { re: /فك|أرشيف|archive|zip|rar|7z|كبير|200mb/i, id: "stream-and-chunk" },
    { re: /بحث|research|مصادر|ابحث/i, id: "web-recon" },
    { re: /github|مستودع|مستودعات|repo/i, id: "repo-recon" },
    { re: /لعبة|game|jeu/i, id: "game-loop" },
    { re: /تصميم|ديزاين|ui|ux|هوية/i, id: "design-system" },
  ];
  for (const e of extraIds) if (e.re.test(goal) && SKILLS_BY_ID.has(e.id)) picked.push(SKILLS_BY_ID.get(e.id)!);

  const seen = new Set<string>();
  const out: string[] = [];
  for (const s of picked) {
    if (seen.has(s.id)) continue;
    seen.add(s.id);
    out.push(s.id);
    if (out.length >= limit) break;
  }
  return out;
}

const STREAM_ALIAS = "streaming-io";

/** كتلة البرومبت التي تُشرح فيها المهارات المختارة للنموذج. */
export function skillsPromptBlock(ids: string[]): string {
  if (!ids.length) return "";
  const lines = ids
    .map((id) => SKILLS_BY_ID.get(id === "stream-and-chunk" ? STREAM_ALIAS : id))
    .filter((s): s is Skill => Boolean(s))
    .map((s, i) => `${i + 1}. [${s.cat}] ${s.name.en} — ${s.does} | GATE: ${s.gate}${s.repo ? ` | REF: ${s.repo}` : ""}`);
  return [
    "SKILL PLAYBOOK (from open-source references: Anthropic Skills, Superpowers, Godot, Phaser, Three.js, Next.js, Compose, DuckDB, vLLM):",
    ...lines,
    "Rule: never claim a step is done before its GATE is satisfied. Cite REF repos when you reuse their patterns.",
  ].join("\n");
}

/** وصف مختصر لمهارة واحدة (للواجهة). */
export function skillSummary(s: Skill): string {
  return `${s.does} · ${s.gate}${s.repo ? ` · ${s.repo}` : ""}`;
}

export { categoryById, SKILL_CATEGORIES };
