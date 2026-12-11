# NEXUS ATELIER — الوكيل الخارق · الدليل الكامل (v20)

> وكيل ذكاء اصطناعي متعدد المهام داخل Nexus: **يبحث** في ويب حي، **يخطّط** ببريف تنفيذي،
> **يبني** مواقع وألعابًا وواجهات APIs وملفات حقيقية، **يفكّ** أي أرشيف حتى 300MB،
> **يفحص** أمنه وجودته بنفسه، ثم **يسلّم** حزمة جاهزة — ويقول بصراحة ما لم يفعله.

---

## 1 · الصفحة والواجهات

| ما | أين |
|---|---|
| واجهة الوكيل | `/app/atelier` — ستة تبويبات: المشروع · المحادثة · المهارات · الأدوات · المستودعات · الملفات |
| تشغيل الوكيل (بثّ حي) | `POST /api/atelier/run` → NDJSON |
| رفع أي ملف/أرشيف (حتى 300MB) | `POST /api/atelier/upload` (و`GET` للقائمة، `DELETE` للحذف) |
| كتالوج الأدوات والمهارات (بلا مصادقة) | `GET /api/atelier/tools` |
| تشغيل أداة مباشرة (Playground) | `POST /api/atelier/tools` |
| خريطة المستودعات + النجوم الحية | `GET /api/atelier/ecosystem` (`?live=1`) |
| توليد بريف deterministic | `POST /api/atelier/blueprint` |

كل النقاط المحمية بـ Firebase ID Token: `Authorization: Bearer <idToken>`.

---

## 2 · العقل: توجيه النماذج (`src/lib/atelier/providers.ts`)

مزوّدون مدعومون تلقائيًا بترتيب جودة/سرعة/تكلفة:

| المزوّد | المحوّل | متغيرات المفتاح |
|---|---|---|
| APInex (Claude/GPT/Gemini/DeepSeek عبر بوابة واحدة) | OpenAI | `APINEX_API_KEY` (`sk-apx…`) |
| OpenRouter | OpenAI | `OPENROUTER_API_KEY` |
| Groq | OpenAI | `GROQ_API_KEY` |
| Cerebras | OpenAI | `CEREBRAS_API_KEY` |
| xAI Grok | OpenAI | `XAI_API_KEY` / `GROK_API_KEY` |
| DeepSeek | OpenAI | `DEEPSEEK_API_KEY` |
| Together | OpenAI | `TOGETHER_API_KEY` |
| OpenAI | OpenAI | `OPENAI_API_KEY` |
| Gemini | أصلي | `GEMINI_API_KEY` (`AIza…`) |
| Anthropic | أصلي | `ANTHROPIC_API_KEY` |
| Hugging Face | OpenAI-compatible | `HF_TOKEN` |

قواعد صارمة:
- **صفر كراش**: فشل مزوّد → التالي تلقائيًا؛ لا مفاتيح أصلاً → **الوضع الحتمي**.
- `tools` (function calling) عند دعمها، والسقوط إلى بروتوكول نصي `ACT/ARGS` / ```` ```tool ```` حين لا تدعمها.
- `AQ.*` مفاتيح Gemini الجديدة: لا تعمل مباشرة مع `generativelanguage` حاليًا — استخدم `APINEX_API_KEY`
  أو مفتاح `AIza…` (البوابة تتكفل بالباقي).

> ⚠️ أمان: لا تضع أي مفتاح في `NEXT_PUBLIC_*` ولا في Git. هذه المشاريع تكتب المفاتيح في `.env` (مستثنى من Git)
> وفي **Vercel → Environment Variables** فقط. أي مفتاح شاركته في محادثة/لقطة شاشة اعتبره مكشوفًا ودوّره.

---

## 3 · الأدوات (28 أداة حقيقية)

| الفئة | الأدوات |
|---|---|
| اكتشاف | `web_search` · `read_page` · `ecosystem_scout` |
| تخطيط | `blueprint` · `plan_todo` · `kb_search` · `architecture` · `skill_search` · `skill_apply` · `skill_suggest` |
| بناء | `forge` (موقع/لوحة/API/Next/docs) · `game_forge` *(3 قوالب ألعاب كاملة)* · `doc_build` · `android_env` *(PWA→APK/AAB)* · `desktop_env` *(Tauri)* |
| كود | `code_analyze` (حقن/أسرار/توازن) · `code_check` |
| بيانات | `data_tools` (إحصاء CSV/JSON) · `chart_build` (SVG) · `text_extract` |
| أرشيف | `archive_read` · `file_zip` |
| نظام بيئي | `launch_ready` |
| نماذج | `model_router` · `llm_critique` |
| تسليم | `release_checklist` · `smoke_test` · `deploy_bundle` (ZIP) |

كل أداة: وسائط مُعقّمة، مهلة، سقف مخرجات 14K حرفًا، وخطأ لا يوقف الحلقة (يتحول إلى observation).

---

## 4 · قارئ الأرشيف الكوني (حتى 300MB)

| الصيغ | المحرك |
|---|---|
| zip · jar · apk · docx · xlsx · pptx · epub · tar · gz · tgz | `fflate` + parser TAR أصلي |
| xz · lzma | `lzma-purejs` |
| bz2 | `seek-bzip` |
| zst | `fzstd` |
| **7z · rar · iso · cab · nsis وغيرها** | `7z-wasm` (7-Zip الرسمي WASM) |
| rar احتياطي | `node-unrar-js` |

- كشف بالبصمة (Magic Bytes) لا بالامتداد: ملف `photo.jpg` قد يكون ZIP ويُفكّ.
- حماية قنابل الضغط: سقف مدخلات/ملفات/مخرجات + نسبة ضغط.
- إخراج: شجرة مجلدات، نوع كل ملف، أهم النصوص (README/package/index أولًا)، وفحص مشروع
  (التقنيات، المدخلات، الاختبارات، **الملفات الحساسة** `.env/keystore`).
- السقف يُضبط بـ `ATELIER_ARCHIVE_MAX_MB` (حتى 500 على Vercel Hobby).

---

## 5 · المهارات (114 مهارة)

12 فئة: اكتشاف · تخطيط · ألعاب · ويب · هندسة برمجيات · أندرويد · سطح مكتب · بيانات · أنظمة AI · تشغيل · توثيق · جودة تسليم.

كل مهارة تحمل **بوابة جودة** إلزامية (`GATE`) تُحقن في البرومبت، والوكيل لا يقول «تم» قبل استيفائها.
المصادر المرجعية (مستودعات حقيقية): `anthropics/skills` · `obra/superpowers` · `addyosmani/agent-skills` ·
`godotengine/godot` · `phaserjs/phaser` · `mrdoob/three.js` · `vercel/next.js` · `huggingface/transformers` … إلخ.

---

## 6 · الخريطة المرجعية (75 مستودعًا)

- مصنّفة حسب البوابة (web/mobile/desktop/game/ai/data/api ومصدر المرحلة research/build/verify).
- `launchReady(gate)` يعطي **جهاز الإقلاع**: ماذا تختار في كل طبقة (إطار، حالة، اختبار، أمن، نشر…).
- `?live=1` يحدّث النجوم/الرخص/آخر دفعة من GitHub API (يتطلب `GITHUB_TOKEN`؛ بدونه أرقام مرجعية محفوظة — لا تُختلق).

---

## 7 · حلقة الوكيل والوضع الحتمي

```
فهم → بحث (ويب/مستودعات/قاعدة معرفة/مهارات) → بريف → بناء أصغر شيء يعمل
     → فحص (code_analyze / smoke_test) → إصلاح → قائمة تسليم → حزمة ZIP
```

- ميزانية: 10 خطوات افتراضيًا (حتى 18)، ~105s (حتى 280s).
- **بلا أي مفتاح** لا يتوقف: بريف + لعبة/موقع/API حقيقي + فحص + `deploy_bundle`، ويصرّح: «وضع حتمي».
- الذاكرة طويلة المدى تُستدعى (إن وُجدت) وتُضاف ككتلة سياق.
- كل حدث يُبثّ حيًا: `plan · step · tool_start · tool_end · artifact · model · final`.

---

## 8 · الثقة والحدود (اقرأها)

- **ما تم اختباره فعليًا:** `npm run smoke:atelier` — 44/44 (بلا شبكة): فك zip/tar/gz/xz/bz2 حقيقي، كشف
  البصمة، تحليل الكود، الألعاب، المواقع، نظام المستودعات، مسار الوكيل الحتمي كاملًا.
- **ما لا يمكن اختباره من هنا:** اتصال مزوّدي النماذج ومنصة Vercel ومحرك 7z داخل حاوية Vercel
  (الشبكة محجوبة في بيئة التطوير هذه). عندك: `curl` على `/api/atelier/tools` وسكربت
  `.github/workflows/atelier-e2e.yml` لاختبار العقل الحقيقي داخل CI أسرارك.
- **حدود حقيقية:** جودة المخرج تعتمد على النموذج المتصل؛ «خارق» ليس سحرًا. لا يتجاوز حدود المنصة
  (مهلة دالة Vercel، حجم الذاكرة)، ولا ينفّذ كودًا عشوائيًا على خادمك، ولا يسطو على حسابات.
- **فك الأرشيف**: ملفات ضخمة جدًا (>300MB أو مضغوطة بنسبة هائلة) مقصودة ومحمية — قسّمها أو ارفع السقف.

---

## 9 · التشغيل محليًا

```bash
npm ci
cp .env.example .env   # املأ APINEX_API_KEY (أو GROQ_API_KEY) + DATABASE_URL
npm run smoke:atelier  # يعمل بلا مفاتيح
npm run dev            # http://localhost:3000/app/atelier
```

## 10 · النشر على Vercel

1. اسحب آخر كود إلى GitHub واربط المستودع في Vercel.
2. أضف متغيرات البيئة (Settings → Environment Variables): على الأقل `DATABASE_URL` و`APINEX_API_KEY`
   (أو `GROQ_API_KEY`/`GEMINI_API_KEY`) و`GITHUB_TOKEN` اختياري.
3. Deployment Protection OFF على الإنتاج (وإلا لن تفتح SPA من متصفح خارجي).
4. الأوامر: Framework `Next.js` — Build `next build` — لا تعدّل شيئًا آخر.
5. بعد النشر: افتح `/api/health` ثم `/api/atelier/tools` (يجب أن يرى الأدوات) ثم `/app/atelier`.

### سطر أوامر Vercel (بديل وجاهز)
```bash
npx vercel link --yes
npx vercel env add DATABASE_URL production <<< "postgresql://…"
npx vercel env add APINEX_API_KEY production <<< "sk-apx…"
npx vercel env add GITHUB_TOKEN production <<< "ghp_…"      # اختياري
npx vercel --prod
```

---

## 11 · بنية الملفات الجديدة

```
src/lib/atelier/
  types.ts            عقد الأنواع + الحدود
  skills-data.ts      114 مهارة (ملف نقي للعميل والخادم)
  skills-index-bridge.ts
  blueprint.ts        محرك البريف (19 نوعًا) + Markdown
  archive.ts          قارئ الأرشيف الكوني + فحص مشروع
  ecosystem.ts        75 مستودعًا + جهاز الإقلاع + GitHub API
  providers.ts        توجيه النماذج + function calling + سقوط نصي
  prompt.ts           شخصية الوكيل وعقد الجودة
  tools.ts            سجل 28 أداة
  agent.ts            الحلقة + الوضع الحتمي
  templates/games.ts  3 ألعاب HTML كاملة
  templates/sites.ts  موقع/لوحة/API/Next/docs
  client.ts           عميل NDJSON + رفع + تشغيل أدوات
src/components/atelier/
  atelier-studio.tsx  الواجهة (6 تبويبات)
  trace.tsx           سجل التنفيذ الحي
src/app/app/atelier/page.tsx
src/app/api/atelier/{run,upload,tools,ecosystem,blueprint}/route.ts
src/db (جداول barq.atelier_runs / atelier_docs / atelier_skills)
scripts/atelier-smoke.mjs + .github/workflows/atelier-e2e.yml + docs/ATELIER.md
```

## 12 · المختبر العام `/atelier` (بلا حساب)

الصفحة الرسمية المحمية هي `/app/atelier` (تحتاج تسجيل دخول). ولهذا أضفنا مسارًا عموميًا
يُظهر القدرة الحقيقية لأي زائر:

| | |
|---|---|
| الصفحة | `/atelier` — واجهة تفاعلية: اختيار أداة → وسائط → نتيجة Markdown + ملفات قابلة للتنزيل |
| الـ API | `GET /api/atelier/public` (بطاقة القدرات) · `POST` (تشغيل أداة) |
| الأدوات المتاحة | 16 أداة **آمنة فقط**: blueprint, plan_todo, kb_search, architecture, forge, game_forge, doc_build, android_env, desktop_env, code_analyze, code_check, data_tools, chart_build, ecosystem_scout, read_page, web_search |
| الممنوع صراحةً | `run_code` · `shell` · `github_push` · `deploy_bundle` ⇒ رد `403 LOGIN_REQUIRED` |
| الحدود | 12 عملية / 10 دقائق لكل IP · مخرجات ≤ 12,000 حرف · 4 ملفات كحد أقصى |
| الأسرار | لا تُعاد أبدًا — فقط `{ id, ready }` لكل مزوّد |

**لماذا مهم:** كان المشروع كله خلف تسجيل الدخول، فكان من المستحيل إثبات أي قدرة لزائر جديد.
هذه الصفحة هي "الديمو" وواجهة الإثبات، ومربوطة من navbar الصفحة الرئيسية بزر **«جرّب الوكيل»**.

**الاختبار (داخل `npm run smoke:atelier`، القسم 10):** وجود الصفحة، اتصالها بالـ API،
وجود قائمة `PUBLIC_TOOLS` و`rateLimit`، **أن كل أداة معلنة موجودة فعلًا في السجل**،
**وألا تكون أي أداة تنفيذ مكشوفة** — 6 فحوصات + فحص العدد = 7.
