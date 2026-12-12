# ALGER HOMTI V1 (1.0.1) — بيئة التطوير والتشغيل على Linux

نسخة اللعبة الكاملة القادمة من Git: الوسم `alger-homti-v1-2499c98dd755`
(commit `2499c98dd755912e28b5e22cc466c656f1a76ae6`)، وهي **أحدث نسخة منشورة**
على GitHub (بعد الإصدار المستقر `elbahdja-v24.3.0`) من نوع **اللعبة الأصلية الكاملة**
(محرك C++20 + OpenGL ES 3.0 + جرافيكس وخرائط وأصوات)، وليست نسخة الويب.

- Android: `dz.elbahdja.algiers` الإصدار `1.0.1` (code 27)، NDK 26، arm64 + armv7.
- iOS: الإصدار `1.0.1` build 33، Metal، iOS 16+ (بناؤه النهائي يحتاج macOS + Xcode).
- الكود المشترك والمحرك: `AlgiersNative/Source/ElBahdjaCore` + `AlgiersNative/Android/app/src/main/cpp`.

## ما يعمل هنا فعليًا (تم التحقق)

| العنصر | الحالة |
|---|---|
| اختبارات المحرك والأمان والفيزياء | ✅ `make -C AlgiersNative test` → **107 + 66 + 60 + 28 اختبارًا ناجحًا، 0 فشل** |
| WorldValidator (151 بناء، 17 طريقًا، 28 سيارة، 3600 خطوة) | ✅ 0 مخالفات |
| بناء أدوات الأصل (AssetForge / AudioSynth / PreviewRenderer) | ✅ `make -C AlgiersNative tools` |
| فحص 12 شيدر GLSL ES 3.00 (glslang) | ✅ كله يترجم ويرتبط |
| تشغيل المحرك الحقيقي برسم ثلاثي الأبعاد | ✅ عبر ANGLE + SwiftShader (GLES 3.1 برمجي) |
| اللعب التفاعلي في المتصفح (حركة/كاميرا/مركبات/أحياء/بوق/تحية) | ✅ خادم HTTP + بث صور JPEG حي |
| 57 خانة تكستشر من أصول اللعبة (بلاطات المقام، أسفلت، واجهات، لافتات…) | ✅ |
| 10 نماذج سيارات GLB CC0 إضافية (GitHub) | 🟡 ملفاتها موجودة وتُحمَّل تلقائيًا إذا وُضعت في `simulator/assets/glb/` |
| 96 نموذج GLB من كتالوج `cdn.mint.gg` | ❌ مضيف خارجي غير مسموح من هذه البيئة (يُجلب في بناء APK) |
| أصوات حقيقية (أذان/شعبي/أصوات بشرية) | ❌ تُجلب أثناء بناء APK (edge-tts/gTTS ومصادر خارجية) |
| APK نهائي | ❌ يحتاج Android SDK/NDK + Gradle (غير مثبتة هنا)؛ يمكن بناؤه في GitHub Actions |
| IPA نهائي | ❌ يحتاج macOS + Xcode + توقيع |

### ملاحظة الأداء (مهمة)
المعالج هنا بلا كرت شاشة ولا `/dev/kvm`، لذلك كل بكسل يُرسم على المعالج.
اللعبة تعمل، لكن السرعة تتراوح تقريبًا بين **2–10 إطارًا/ثانية** حسب المشهد
(المركبة والمباني تُرسم كلها: ~700–3300 أمر رسم و~0.5–1.7 مليون مثلث في الإطار).
لذلك شاشة المعاينة تُبثّ بمعدل منخفض؛ هذا حد بيئة المعاينة وليس عيبًا في اللعبة.
لو أردت الرسم بالعتاد الحقيقي: شغّل نفس الأوامر على جهاز فيه GPU أو عبر APK على هاتف.

## البنية
```
AlgiersNative/                 نسخة V1 الكاملة من Git (365 ملفًا، ~158MB)
  Android/app/src/main/cpp/    NativeEngine (GLES للهاتف) + JniBridge + ShadersGLES.h
  Android/app/src/main/java/   14 ملف Java (HUD، خريطة، هاتف، إعدادات، عارض GLB...)
  Source/ElBahdjaCore/         المحاكاة المشتركة (فيزياء، مرور، بشرة، مهام، أمان)
  Content/{Models,Textures,Audio}  أصول اللعبة المتبعة في Git
  Tests/ Tools/ Data/ iOS/     الاختبارات والأدوات وكتالوج الأصول ومشروع iOS
simulator/                     مشغّل Linux + خادم المعاينة (كود جديد)
  host_player.cpp              EGL/GLES3 + بث HTTP + لوحة تحكم
  prepare_textures.py          تحضير حزم التكستشر من Content/Textures
  build.sh / run_local.sh      بناء وتشغيل
```

## إعادة البناء من الصفر (نسخة جديدة من المستودع)
```bash
cd /home/user/Absorbs
make -C AlgiersNative -j2 test          # اختبارات المحرك (107+66+60+28)
simulator/build.sh                      # أدوات + ANGLE/SwiftShader + مشغّل اللعبة
AlgiersNative/.venv/bin/python simulator/prepare_textures.py   # حزم التكستشر
simulator/run_local.sh                  # http://localhost:8080
```
`build.sh` يحمّل: cmake 3.22.1، ninja، JDK 17 (jdk4py)، ffmpeg (imageio-ffmpeg)،
Pillow/numpy/zstandard من PyPI، و`glslang-validator` و`@sparticuz/chromium` (يحوي
ANGLE + SwiftShader) من npm، وترويسات Khronos GLES3/EGL من GitHub بكومِت مثبّت.

## التحكم في المعاينة (المتصفح)
- `W/S` أو `↑/↓`: التقدّم/الرجوع — `A/D` أو `←/→`: التحريف/الدوران
- سحب الفأرة: كاميرا — `Space`: قفزة
- `V`: تبديل المركبة (TMAX ثم السيارات) — `B`: اركب/انزل — `T`: سرقة سيارة
- `H`: بوق — `G`: تحية/سلام — `J/K/L`: سلاح/سجائر/إطلاق
- `1..5`: الانتقال بين أحياء الجزائر — `R`: إيقاف الحركة
- الشريط أعلى اليسار: FPS، الموقع، كمية المثلثات، الرصيد بالدينار، نجوم الشرطة، اسم المركبة

## واجهات داخلية للمعاينة (HTTP)
`/` الصفحة — `/stream` بث MJPEG — `/api/telemetry` JSON — `/api/move?x&y` —
`/api/cam?dx&dy` — `/api/action?id&p` — `/api/teleport?d=0..4` — `/api/quit`.

## الاختبارات والنقاء
- `make -C AlgiersNative test` و`make -C AlgiersNative tools` (بلا شبكة).
- `AlgiersNative/.venv/bin/python AlgiersNative/Tools/validate_shaders.py` (يحتاج `glslangValidator` من build.sh).
- لم يتم تشغيل سكربتات النشر (`publish`/`apk`/`ipa`) ولا أي تغيير على مشاريع أخرى في المستودع.

## الخطوة التالية
التعديلات القوية على اللعبة تُجرى في `AlgiersNative/` (C++ للإركاين/المحاكاة،
Java للواجهة، `Content/` للأصول). المعاينة في `simulator/` تستخدم نفس محرك
الهاتف، فأي تغيير في المحرك/الرسوميات سيظهر مباشرة في المعاينة بعد إعادة `build.sh`.

## ماذا ينقص للحصول على نسخة الهاتف الرسومية الكاملة؟
أُصول اللعبة المتبعة في Git ليست كل ما يشحنه APK — حسب خط إنتاج `elbahdja-android-apk.yml`
يُكمَل أثنا ء البناء بـ:
1. **96 نموذج GLB** (سيارات/بنايات/نخيل/بشر) من `Data/ultra_glb_catalog.json` عبر `Tools/fetch_ultra_assets.py`
   — مصدرها `cdn.mint.gg` وهو **محجوب عن هذه البيئة** (فشل اتصال TLS). ملفات الـ 10 سيارات
   من GitHub CC0 موجودة في `Content/Models/GH_*.glb`.
2. **الأصوات الحقيقية**: أذان جزائري، سالم/شعبي من `Tools/fetch_real_human_audio.py` والـ TTS
   (`edge-tts`/`gTTS`) — تحتاج شبكة خارجية أثناء البناء.
3. **APK مجزّأ**: مضمّن `Android/app/src/main/assets` يُجهَّز أثناء البناء فقط (رموز + تكستشرات
   + سبلاش). لا يوجد APK في Git.

تشغيل البيئة الكاملة للهاتف إذن يمرّ بـ:
```bash
# على جهاز فيه Android SDK/NDK 26.3 + JDK17 (أو GitHub Actions):
cd AlgiersNative/Android && ./gradlew assembleDebug       # بعد GitHub Actions: ننشئ workflow على هذه الفرع
adb install -r app/build/outputs/apk/debug/app-debug.apk   # هاتف حقيقي best للجرافيكس
```
المحاكي الرسمي (Android Emulator) **غير ممكن في هذه الحاوية** لغياب `/dev/kvm`، لذلك
معاينة المتصفح في `simulator/` هي بديل معاينة صادق: نفس محرك الرسم واللوجيك، لكن
بسرعة برمجية منخفضة (2–10 FPS) وتكستشرات مخفّضة إلى 256px للأداء.
