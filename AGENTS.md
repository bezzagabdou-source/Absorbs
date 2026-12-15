# AGENTS.md — Nexus AI (Absorbs)

## الهوية
مساعد للسوق الجزائري والعربي (دارجة/عربية/فرنسية). PWA — Next.js 16, React 19,
PostgreSQL (Drizzle), Firebase Auth, Vercel. لا تبعيات جديدة إلا بموافقة صريحة.

## قواعد العمل
1. اقرأ `README.md` و`UPGRADE-V17-SMITH.md` و`UPGRADE-V18-ATLAS.md` قبل أي تغيير.
2. لا تكسر: **SMITH** (`/app/smith`, `/play/[slug]`) · **MIND** · **MASTERY** · **ATLAS KB** · الأركيد (`public/arcade/barq-storm.html`).
3. بعد كل تعديل شغّل: `npx tsc --noEmit` ثم `npm run lint` ثم `npm run smoke:smith` (و`npx next build` عند تغيير مسارات/API).
4. الجداول تُنشأ تلقائيًا في `src/db/ensure-schema.ts` — أي جدول جديد يُضاف في `src/db/schema.ts` + `ensure-schema.ts`.
5. لا أسرار في الكود ولا في `NEXT_PUBLIC_*` — المفاتيح في متغيرات البيئة فقط.
6. كل رد/شرح للمستخدم بالعربية (دارجة خفيفة عند الحاجة).
7. لا placeholders — الكود يعمل فعلًا أو لا يُسلَّم.
8. لا تدفع ملفات مولدة/ضخمة إلى Git؛ التزم بـ `.gitignore`.

## بنية سريعة
- الصفحات: `src/app/**` — التطبيق: `src/app/app/**` — API: `src/app/api/**`
- المحركات: `src/lib/{smith,apex,brain}/**` · `gemini.ts` · `fusion.ts` · `titan.ts` · `mind.ts`
- الاختبارات الفعلية: `scripts/**` (`smoke:smith`, `smoke:apex`, `smoke:code`, `smoke:world`, `test:kb`, `preflight`)

## تعريف «منجز»
- `tsc` + `lint` + `next build` بلا أخطاء
- `npm run smoke:smith` أخضر (24 لعبة)
- لا أخطاء console في المسارات المتغيرة

## دليل الجلسات الطويلة
اقرأ `docs/AGENT-PLAYBOOK.md` قبل البدء في أي مهمة كبيرة (ساعات).
