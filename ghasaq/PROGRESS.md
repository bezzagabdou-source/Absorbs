# حالة Throttle Bay
- المراحل 1 إلى 6 منفذة: القيادة، العالم، 4 سيارات، المرور، المشاة، الواجهة، الصوت، المهمات.
- المرحلة 7: الصورة صافية (بلا ضباب ولا قطرات عدسة ولا ضبابية حركة)، ظلال بلا تشويش نقطي، خامات الشارع 2K، نشر على Vercel (مشروع `ghasaq`، المجلد الجذر `ghasaq`).
- آخر النتائج في `docs/TEST_LOG.md`، والبنية في `docs/ARCHITECTURE.md`.

## عيوب معروفة
- بعض الجدران الجانبية فارغة، والنسخة البعيدة من مبنيي `apt1` و`vertascan` أبسط من اللازم.
- لم يُختبر معدل الإطارات على iPhone حقيقي؛ بيئة الاختبار بلا كرت شاشة.
- الرابط: https://ghasaq-sage.vercel.app

## جولة الأداء الثانية (22 ديسمبر)
- تجهيز الـ shaders على دفعات قبل إظهار المشهد (`Engine.prepare`) وميزانية 5 ms لكل إطار لأي مجسم جديد (`render/fast.ts`، `intake`).
- مواد مشتركة، رسم مباشر للمجسمات الثابتة، إخفاء ما خلف المباني (`scripts/occluders.mjs` يُعاد تشغيله بعد بناء المباني)، قوائم منفصلة للرؤية والظل والانعكاس.
- سيارة اللاعب مدموجة بعظام (bones)؛ أي تعديل على `Skeleton.update` يجب أن يضبط `boneTexture.needsUpdate`.
- إلغاء مسح Rapier لكل الأجسام بعد كل خطوة، وإزالة اهتزاز الكاميرا.
- لم يُختبر على هاتف حقيقي ولا على WebGPU.

## الشاشة السوداء على الآيفون
- لقطة المستخدم: القائمة ظاهرة ولون الخلفية هو `--night` بالضبط، أي أن الـ canvas فارغ (لم يُعرض أي إطار).
- `src/render/path.ts`: متصفحات Apple تبدأ على WebGL2 (`?webgpu` يجبر WebGPU). `blank()` يفحص الصورة قبل إخفاء التحميل وبعده، و`reroute()` ينتقل: WebGPU ثم WebGL2 ثم WebGL2 بلا مؤثرات ثم رسالة ظاهرة فيها السبب.
- لم يُجرَّب على آيفون حقيقي من هنا.

## الواجهة الجديدة (لوبي)

- شاشة العنوان كلها داخل `index.html` (صورة `ui/hero.webp` والشعار SVG `#wm`) فتظهر قبل وصول كود اللعبة. `UI.ts` يحرّك الشريط والنصائح فقط.
- اللوبي: السيارة الحية على الكورنيش وأفق المدينة خلفها، لقطة افتتاحية قريبة ثم تأرجح بطيء (`intro`, `sway` في `Game.camera`). أربع بطاقات: انطلق، التحدي التالي (أول أقل ميدالية)، المهمات، المرآب.
- المرآب ببطاقات سيارات مصوّرة، المهمات ملصقات، الإعدادات والإيقاف لوحة جانبية تترك المدينة ظاهرة، النتيجة بصورة المهمة.
- إصلاح: بعد تغيير حجم الشاشة أو تدوير الهاتف كان الطريق يفقد ملمسه، لأن الرسم السريع أبقى روابط صورة الانعكاس القديمة. `Engine.resize` يستدعي الآن `refreshAll()`.

## الترقية الكبيرة (24 سيارة، شخصية، الجزائر)

- 20 سيارة جديدة (`scripts/build-fleet.mjs`) + 3 في المرور. ظل كل سيارة من مجسم خفيف `models/cars/shade` (`scripts/build-shade.mjs`، يُعاد بعد أي بناء للسيارات).
- `src/player/Hero.ts`: مشي وجري ونزول وركوب، 5 أزياء (`scripts/build-hero.mjs`)، حركات. شاشة «الشخصية» في اللوبي.
- تجربة مجانية دقيقتين لأي سيارة، طلاء علم الجزائر، 8 إعلانات جزائرية (`public/textures/ads.ktx2`).
- `challenger, cyber, gwag, r34` بلا مقصورة في الأصل: تُبنى لها لوحة قيادة ومقود في `CarModel.cabin`.
- فهرس الإعلان في الشيدر يُقرَّب (`floor(ad + 0.5)`) وإلا ظهرت خطوط من الإعلان المجاور.
- لم يُقَس عدد الإطارات على هاتف حقيقي. `tests/playtest.mjs` لم يُحدَّث بعد لقائمة المرآب الجديدة.

## Stories, collisions, rain
- A car appears only when all its parts are ready (`Unit` in `render/fast.ts`); until then its other level of detail stands in. Close traffic cars now have their wheels.
- Traffic never overlaps traffic; people wait before crossing, go round cars and walls; the hero is shoved aside, not swallowed.
- Seven story missions (`missions/stories.ts`): text in Algerian Darija, no voices.
- Rain clouds, lightning, thunder, traffic hum, city lights under rain, finer rain.

## Action missions
- `missions/Ops.ts`: each mission is one generator made of scenes (drive, walk, kill, work, escape). `combat/`: weapons, arm poses, path finding, enemies. `world/Factory.ts`: the car factory on the east side.
- Two second chances per mission; the player gets up where the scene began.
- The car is swapped only at the start of a step (`Game.later`): the running step still holds the old physics body.

## The 16-point upgrade
- **Black / skeleton cars, real cause:** `render/fast.ts` hides a car's parts while they are prepared, and that switch also hid pictures started *by* the preparation: the filtered sky light (PMREM). It stayed black for that time of day. The switch now applies only to the object being prepared (`cur`).
- `world/tunnelPlan.ts` + `Tunnel.ts`: tunnel on the north-east bend of the ring road; `Traffic.spawn` favours its lanes when the player is near.
- `missions/Cast.ts`: friends and family in the stories; `Ops` has companions (`band`), `Host.welcome` makes a celebration. `Ops.kill` calls `Fighter.come` when a fight stalls, so nobody hides for ever.
- `People`: 8 walking bodies, can be hit (`tumble`). `scripts/build-cast.mjs`, `build-crowd.mjs`, `badge.mjs`; people.json keeps `dur` 1.17 for the five new walkers (set by hand).
- Running: `closeLoop()` for the clips, `calm()` / `room()` for the camera.
- `scripts/fix-golf.mjs` after any rebuild of `golf8`. Raise `V` in `core/assets.ts` whenever a file in `public/` changes.

## Second edition

`../ghasaq-store` builds this game with the same car shapes and no real names, badges or lettering, for its own Vercel project. `scripts/debadge.mjs` writes its car models. This edition is unchanged.

## البحر والنفق (النسخة الأصلية)
- البحر: قفز وسباحة وجيت سكي ويخت يُصعد إليه وراكبو جيت سكي وقارب سباق (`src/world/Sea.ts`, `src/player/Limbs.ts`).
- نفق الشهداء: قرابة 600 م، مظلم، فيه مفترقان تحت الأرض وأضواء متباعدة وصدى وسيارات أكثر.
- الورشة: `world/Workshop.ts` (الغرفة)، `physics/tuning.ts` (القطع والضبط، نسخة معدّلة من `CarSpec`)، `cars/Kit.ts` (جنوط وأجنحة ونيون)، ووضع `shop` في `Game.ts`. المدينة مخفية ما دام اللاعب داخلها.
- المهمات السينمائية: `yacht` و`tunnel` و`lastnight` في `Ops.ts`؛ اللقطات عبر `film([shot, pass])` و`ops.cine`، والسماء المستعارة `Host.sky` تعود عند النهاية.
- الرسوم: ضبابية السرعة، قطرات المطر على العدسة، نيترو ولهب العادم، شرر مستطيل، ألعاب نارية ملوّنة، تدريج لوني.

## Throttle Bay: 17-point update

- Name: `Throttle Bay`. Saves move by themselves from the first name (`store.ts`, `OLD`).
- Mountain road: `world/countryPlan.ts` (heights, road, places), `world/Country.ts` (meshes, colliders, grass, animals). `tests/mountain.test.mjs` drives all of it with every driving mode. The outer wall of the city is open where the road leaves.
- Phone: `phone/library.ts` (artists, songs, radio), `phone/Player.ts` (official YouTube player and live radio), `phone/Phone.ts` (its system). Keys B and J. Songs need YouTube's own window: it must stay visible while a song plays (YouTube terms). No song file is in the repo.
- Driver in the inside camera: `player/Driver.ts`. Cars whose wheel was one piece with the cabin: `scripts/wheels.mjs` + `CarModel.carve()`. Mirrors: `Engine.rear`, `mirrorMaterial`, `CarModel.aimed()`.
- Driving modes: `FEEL` in `physics/Vehicle.ts`, key V.
- `KHR_texture_basisu` must be set for models whose pictures are KTX2 already (`lib.mjs`), or the textures do not load.
- `sway()` measures from the foot of the plant (`positionGeometry`), not from sea level.
- Test runner: only one `gs.mjs` may run; an old one takes the jobs of the new one.
