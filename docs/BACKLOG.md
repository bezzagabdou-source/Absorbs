# ALGER HOMTI — BACKLOG (المخطط التراكمي)

> خطة التطوير الكاملة: `MASTER MISSION BRIEF` (تحديث لعبة الجزائر الحومية إلى مستوى عالمي).
> القاعدة: كل مرحلة تنتهي بـ **CI أخضر + اختبارات + توثيق + APK قابل للتنزيل**.

## ✅ DONE — تم إنجازه

### Phase 0 — Foundation (v15.1.0)
- [x] استعادة النسخة الكاملة **ALGER HOMTI v15.0.0** (محرك C++20 + OpenGL ES 3 + 29 صوت + 96 مجسم CC0) إلى الفرع.
- [x] كل الاختبارات خضراء: `test_core 42/42` · `test_humanskin 104/104` · `test_security 60/60` · `WorldValidator 0 violations`.
- [x] **متانة CI:** تخزين مؤقت للأصول الخارجية (`actions/cache`) + جزع تلقائي للملفات التالفة (`asset_integrity.py prune`) — البناء لا يسقط عند تعطّل `cdn.mint.gg` / Poly Haven / Myinstants بعد أول بناء ناجح.
- [x] **بصمات SHA-256** لكل أصل خارجي (`asset_checksums.json`) + بوابة تحقق (ترويسات glTF سليمة، ≥70 مجسم، خامات ≤4096px).
- [x] **بوابة الميزانية:** تقرير `budget-report.md` يُرفع مع كل بناء + فشل تلقائي فوق **250MB** (الهدف المرحلة 2: ≤150MB).
- [x] **معالج أعطال + زر «مشاركة السجل»** (`CrashLog.java`) — يلتقط كل انهيار ويسجّله، وزر في الإعدادات يشارك السجل عبر واتساب/بريد.
- [x] **تنظيف الكود الميت:** حذف مشروع UE5 غير المستخدم (`Source/ElBahdja/`, `Config/`, `*.Target.cs`, `ElBahdja.uproject`, `Build.cs`).
- [x] **سجل رخص آلي:** `LICENSES/credits.json` (101 قيد، 96 مجسم CC0 خارجي) + بوابة `gen_credits.py --check` في CI.
- [x] **توثيق:** هذا الملف + `LICENSES/README.md` + ملاحظات إصدار ثنائية اللغة.

### Phase 7 (Workstream M) — Branding clean-up (v15.3.0)
- [x] **Lacoste → BLED SPORT**: كل المعرّفات (`LacosteOutfitPreset`→`BledSportOutfitPreset`, `uBledSportTex`, `ACT_NEXT_BLED`…) + كل نصوص الواجهة العربية/الإنجليزية + إيموجي التمساح 🐊→👟.
- [x] **الإعلانات**: Ooredoo→Kasbah Tel، Mobilis→MobiDz، Djezzy→Sahara Link (نصاً + خامات).
- [x] **منتجات الحانوت**: Hamoud→Rimal، Selecto→Sirocco، Ifri→Tassili، Ramy→Narjiss، Candia→Camélia، Soummam→Atlas، Bimo→Mimo، El Mordjene→Zaki، سجائر RYM→NOVA (أسماء + مسارات + صور).
- [x] **14 خامة جديدة أصلية**: شعار BLED (فنك)، قماش البدلة، طباعة الظهر، لافتتا اتصال، 6 منتجات حانوت (توليد ذكاء اصطناعي) + 4 منتجات رُسمت بـ PIL بعد نفاد حد التوليد.
- [x] **بوابة CI**: `trademark sweep` يفشل أي بناء يعيد أي علامة حقيقية (عدا اسم مادة glTF داخلي غير مرئي).
- [x] حذف شيدرات UE5 الميتة (`Shaders/*.usf`).

### Phase 1 — Stability & collision (v15.2.0)
- [x] **بوابة إجهاد صفرية في CI** (`Tests/test_stress.cpp`, 26 فحصاً): 10,000 قيادة عشوائية + 435 اصطداماً أمامياً بكل مبنى + 1,030,400 tick مشاة + 10,320 tick للاعب + 500 قيادة TMAX.
- [x] **إصلاح قفز السيارات فوق التلال:** اختبار الإجهاد كشف 366 قفزة (حتى 2.49م @100 كم/س) في v15.0.0 → تماسك أرضي `GroundSuction` → الآن **0 قفزة (أسوأها 0.29م)**.
- [x] **سقف السرعة العكسية 40 كم/س** (قوة تدريجية + قفل صارم) — كان يصل التنزّل للخلف إلى 83 كم/س.
- [x] **فحص ثقوب العبور:** السيارات لا تدخل أي بصمة مبنى (435 محاولة) + اللاعب لا يختراق الجدران عند أي نقطة ولادة.
- [x] مشاة: A* على نفس كاشفات التصادم الحقيقية + تفادٍ RVO + إعادة توجيه تلقائي — صفر تعلّق >5 ثوانٍ.
- [ ] متبقٍ من المرحلة 1 (لاحقاً): CCD للرصاص السريع، توسعة كشف الانحشار لـ NativeEngine، تسجيل "آخر موقع آمن" في اللعب الفعلي (الميكانيكا مُختبورة في النواة).

## 📋 NEXT — التالي (بالترتيب)

| # | المرحلة | الحالة |
|---|---|---|
| 1 | Stability & collision (stress tests, CCD, respawn) | قيد التنفيذ |
| 2 | Size & performance (LOD/gltfpack, KTX2/ASTC, streaming, auto-quality) → ≤150MB | قادم |
| 3 | Visual overhaul (إضاءة، بحر، مبانٍ، أشجار، شوارع، شرطة) | قادم |
| 4 | Vehicles & cameras (مقصورة احترافية، 7 كاميرات، تعامل) | قادم |
| 5 | Characters & AI (مشاة navmesh، ذكاء مرور/شرطة) | قادم |
| 6 | Physics everywhere (خواص، تدمير، ragdoll، طفو) | قادم |
| 7 | Algerian content + تنظيف العلامات التجارية | ✅ تنظيف العلامات تم (v15.3.0) — المحتوى الجزائري الواسع لاحقاً |
| 8 | UI/UX redesign + تعليم + توطين RTL | قادم |
| 9 | Features (50+ ميزة، دفعات 5–10 مع اختبارات) | قادم |
| 10 | Polish المنافسة (أول 5 دقائق، لقطات، دليل تركيب عربي) | قادم |

## ⚠️ KNOWN ISSUES — مشاكل معروفة

1. **حجم APK ≈ 250MB** — فوق هدف 150MB؛ علاجه في المرحلة 2 (KTX2/ASTC + LOD + حذف المكرر).
2. **أصوات بشرية حقيقية** تُجلَّب من Myinstants/archive.org وقت البناء — موثّقة في `audio_manifest.json` لكن تحتاج مراجعة رخصة كل مقطع يدوياً قبل نشر متجر.
3. **لم يُختبر على جهاز حقيقي** بعد هذه المرحلة (المالك يستخدم iPhone) — الاختبار عبر محاكي/CI فقط حتى الآن.
4. ✅ v15.3.0: أُزيلت العلامات الحقيقية من الواجهات والخامات (Lacoste→BLED SPORT، Ooredoo→Kasbah Tel، Mobilis→MobiDz، Djezzy→Sahara Link، مشروبات/بسكويت/سجائر→تخيلية) + 10 خامات جديدة + 4 صور منتجات رُسمت بديلاً + بوابة CI تمنع الرجوع. متبقٍ في المرحلة 7: أسماء مصنّعات السيارات الحقيقية (Renault/VW/Peugeot… في VehicleSpecs + الملصقات) → علامات تخيلية، ميم «500 Cigarettes» الصوتي، وحسم المالك بخصوص نظام التدخين.
5. اختبارات الإجهاد الجديدة (Phase 1) قد تكشف مشاكل فيزياء موجودة — سيتم إصلاحها تدريجياً ولا يُدمج ما لم يكن أخضر.
6. اختبار محاكي أندرويد مؤجل (يحتاج KVM على runner) — بديل: معاينة لقطات PreviewRenderer في CI.

## 📊 TEST LEDGER — سجل الاختبارات

| الاختبار | النتيجة | المكان |
|---|---|---|
| test_core | 42/42 ✅ | `AlgiersNative/Tests/test_core.cpp` |
| test_humanskin | 104/104 ✅ | `AlgiersNative/Tests/test_humanskin.cpp` |
| test_security | 60/60 ✅ | `AlgiersNative/Tests/test_security.cpp` |
| WorldValidator | 0 violations ✅ | `AlgiersNative/Tools/WorldValidator` |
| شيدرات GLES 3.00 | 12/12 glslang ✅ | `Tools/validate_shaders.py` |
| credits freshness | 101 قيد ✅ | `Tools/gen_credits.py --check` |
| asset integrity self-test | يكشف التلف ✅ | `Tools/asset_integrity.py` |
| اختبارات الإجهاد (stress) | 26/26 ✅ (0 انتهاك) | `Tests/test_stress.cpp` |
