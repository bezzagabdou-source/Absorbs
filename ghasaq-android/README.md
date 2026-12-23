# غسق — GHASAQ (نسخة الهاتف الأصلية)

Godot 4.7.2 (Vulkan Mobile). النواة C++ في `native/src`، المنطق والواجهة GDScript في `scripts/`، والخامات في `shaders/` (يولّدها `tools/make-shaders.py`). بيانات المدينة والنماذج يخبزها `ghasaq/scripts/bake-native.mjs` من لعبة الويب.

بناء APK: يعمل تلقائياً في GitHub Actions (`.github/workflows/ghasaq-android.yml`). أضف `[release]` إلى رسالة الالتزام لنشر إصدار. للتوقيع بمفتاحك: السرّان `GHASAQ_KEYSTORE_BASE64` و`GHASAQ_KEYSTORE_PASSWORD` (الاسم المستعار `ghasaq`)؛ بدونهما يُستخدم مفتاح محفوظ في ذاكرة Actions المؤقتة، وإن ضاع وجب حذف النسخة القديمة قبل تثبيت الجديدة.

اختبار: `ONLY=phys,long,touch SHOT=/tmp/shots godot --headless --path .` والأسماء في `scripts/shots.gd`.

## قائمة النقل من الويب

| الجزء | أين | الفحص |
|---|---|---|
| 4 سيارات بطلاء وأبواب وعجلات ومكابح ومقود وأضواء | `car_model.gd`, `car.cpp` | صور + قياس التسارع والفرملة |
| فيزياء العجلات والعلبة والانجراف | `car.cpp` | `phys`: ضمن 12 % من أرقام الويب |
| المدينة 7,464 نموذجاً، الشوارع، اللوحات، الجدران | `city.cpp`, `world.gd` | صور |
| انعكاس الشارع المبلل | `game.gd` `_mirror` | صور |
| 34 سيارة مرور بإشارات وبوق | `life.cpp` | صور + `long` |
| 60 ماراً يقفزون من أمام السيارة | `life.cpp` | صور |
| مطر، رذاذ، دخان، شرر، آثار إطارات، قطرات على العدسة | `effects.gd`, `post` | صور |
| غروب، ليل، نهار، صحو، مطر | `skies.gd` | صور |
| 3 كاميرات | `game.gd` `_camera` | صور |
| المهمات الأربع والعملات والميداليات | `missions.gd` | `touch`, `mission` |
| كل الشاشات والعدادات والخريطة | `ui.gd`, `city_map.gd` | `touch` |
| لمس متعدد، عجلة، يد تحكم، لوحة مفاتيح | `ui.gd`, `controls.gd` | `touch` |
| الأصوات كلها | `sound.gd` | يحتاج هاتفاً |
| 3 مستويات جودة وتنظيم الدقة تلقائياً | `data.gd`, `game.gd` | يحتاج هاتفاً |
