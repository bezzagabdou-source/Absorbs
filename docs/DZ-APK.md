# DZ World 3D — تطبيق أندرويد (APK)

## روابط التحميل (سريعة عبر CDN)

| المصدر | الرابط |
|---|---|
| **GitHub Releases (Fastly CDN — الأسرع)** | https://github.com/bezzagabdou-source/Absorbs/releases/download/dz-world-3d-v1/DZ-World-3D.apk |
| Vercel Edge CDN | https://maqam-dz-world-3d.vercel.app/DZ-World-3D.apk |
| نسخة الويب (نفس اللعبة) | https://maqam-dz-world-3d.vercel.app/ |

- الحجم: **333 KB** — الحزمة: `app.maqam.dz.world.algeria` — الإصدار 1.0.0
- أندرويد 6.0+ (minSdk 23 · targetSdk 35)
- SHA-256: `e5d5becb9a78cea5dcbb6131bd5c1acbd04e3f8a3b87088f06b2312c142cd428`
- التوقيع: `apksigner` الرسمي — v1 (JAR) + v2 + v3 · شهادة `CN=DZ World 3D, O=DZ World, C=DZ` (RSA 2048، صالحة حتى 2054)

## كيف يعمل التطبيق؟

التطبيق قشرة WebView خفيفة (نفس بنية قالب `DZ-Exchange` السابق في المستودع) تفتح:
`https://maqam-dz-world-3d.vercel.app/` — أي أن **اللعبة نفسها تُحدَّث فورًا عند كل نشر جديد على Vercel دون إعادة تثبيت التطبيق**.
داخل WebView: JavaScript + DOM Storage + ملفات (لرفع الصور) + زر الرجوع يتنقل داخل الصفحة + شاشة خطأ عربية عند انقطاع الإنترنت مع زر «إعادة المحاولة».

## كيف يُبنى الـ APK؟

```bash
# المتطلبات (لا حاجة لـ Android Studio ولا Android SDK):
#   1) Java 11+ :  pip install jdk4py   →  jdk4py/java-runtime/bin/java
#   2) apksigner.jar (Android build-tools):
#        npm i @postar/apktool-node    →  node_modules/@postar/apktool-node/lib/apksigner.jar
#   3) مفتاح التوقيع: scripts/apk-assets/signing/dzworld.p12  (غير مرفوع إلى git — احتفظ بنسخة!)
#
JAVA_BIN=/path/to/java APKSIGNER_JAR=/path/to/apksigner.jar npm run build:apk
#   → public/dz-world/DZ-World-3D.apk  (موقّع v1+v2+v3 + يتحقق تلقائيًا عبر apksigner verify)
```

`scripts/build-dz-apk.mjs` يقرأ `scripts/apk-assets/base-shell.apk` (قشرة WebView) ويُطبّق تعديلات **بنفس الطول** (حتى يبقى جدول نصوص DEX مرتّبًا وتبقى فهارس AXML/ARSC صحيحة):

| الملف | قبل | بعد |
|---|---|---|
| `classes.dex` START_URL | `https://marketplace-fixed.vercel.app/` | `https://maqam-dz-world-3d.vercel.app/` |
| `classes.dex` APP_HOST | `marketplace-fixed.vercel.app` | `maqam-dz-world-3d.vercel.app` |
| `AndroidManifest.xml` label | `DZ Exchange` | `DZ World 3D` |
| package | `app.dzexchange.marketplace` | `app.maqam.dz.world.algeria` |
| `resources.arsc` لون الأيقونة | `#ff0f766e` | `#ff024728` |
| `res/*.png` (15 أيقونة) | أيقونة المتجر | أيقونة DZ World (mdpi→xxxhdpi: مربعة/دائرية/طبقة أمامية adaptive) |

ثم يُعاد بناء ZIP (محاذاة 4 بايت للملفات المخزّنة `resources.arsc` و`*.png`)، ثم يوقّع `apksigner sign` بـ PKCS#12 ويُتحقق بـ `apksigner verify --verbose --print-certs`.

- بصمة DEX (SHA-1) وAdler-32 تُعاد حسابها تلقائيًا.
- اسم كلاس النشاط `app.dzexchange.marketplace.MainActivity` يبقى كما هو (الـ DEX لا يمكن تغيير أسماء كلاساته بدون فك/إعادة تجميع) — هذا شائع في القشور المولّدة ولا يؤثر على المستخدم؛ اسم الحزمة الظاهر `app.maqam.dz.world.algeria`.

## تحديث اللعبة

اللعبة تُنشر على Vercel من الفرع `arena/ef81c952-absorbs`:
- المشروع: `maqam-dz-world-3d` · `outputDirectory: public/dz-world` · `buildCommand: true` (ملفات ثابتة).
- أي `git push` إلى الفرع يطلق نشرًا جديدًا — والتطبيق المثبّت يرى التحديث فورًا.

## تحديث الـ APK نفسه (إصدار جديد)

1. عدّل `scripts/build-dz-apk.mjs` (PATCH) إن لزم، أو الأيقونات في `scripts/apk-assets/icons/`.
2. `JAVA_BIN=... APKSIGNER_JAR=... npm run build:apk`
3. ارفع الملف: `gh release upload dz-world-3d-v1 public/dz-world/DZ-World-3D.apk --clobber`
   أو ادفع إلى `.github/dz-world-release.trigger` وسيتكفل الـ workflow بالرفع والتحقق.

## ملاحظات أمنية

- `scripts/apk-assets/signing/` مستثنى من git (`.gitignore`) — **احتفظ بنسخة احتياطية من `dzworld.p12`**؛ أندرويد لا يسمح بتحديث تطبيق إلا بنفس مفتاح التوقيع. كلمة السر الافتراضية `dzworld123` (تُضبط عبر `DZ_KS_PASS`).
- التطبيق يطلب إذنَي `INTERNET` و`ACCESS_NETWORK_STATE` فقط (نفس القشرة الأصلية).
- لا توجد أي مكتبات تتبّع أو إعلانات.
