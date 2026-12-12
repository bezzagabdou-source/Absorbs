# ALGER HOMTI V1 · Native Algiers Open-World Game

## V1 source update (Android + iOS)

The V1 source line uses the existing native C++20 game engine and app shells; it is not a web app. Current gameplay build: Android `1.0.1` / versionCode `27`; iOS `1.0.1` / build `33` (minimum iOS 16). Developer credit: **abdelrezak bezzag**.

This update adds/enforces a clear sunny daytime and dry-weather presentation in the shared native engine, an interactive district map that sets a custom world waypoint from the HUD radar, and a native in-game phone with contacts, message threads, and call history on both platforms. On iOS, tapping the radar opens a full map overlay with five district labels, roads, current position, waypoint selection, and clear-waypoint action; the Android radar opens the corresponding native map. Both HUD minimaps show the user waypoint. Settings and launch screens show the requested developer credit. Existing city content, vehicles, missions, combat, and NPC systems are preserved; this source update does not claim that every requested world/animation expansion is newly implemented.

### Local validation and build

- Portable C++ regression suite: `make -C AlgiersNative test`.
- Android APK (requires JDK 17, Android SDK/NDK 26.3.11579264, CMake, and Gradle 8.7): `cd AlgiersNative/Android && gradle assembleRelease --no-daemon`.
- iOS arm64 IPA (requires macOS + Xcode; workflow `.github/workflows/build-ipa.yml`): dispatch the workflow on the source ref. Current pipeline produces an **unsigned** IPA; Apple signing is required for normal iPhone installation.
- GitHub Actions release workflows produce commit-specific prereleases only after the corresponding native build and package verification succeed. Do not distribute old version tags or artifacts as V1.

---

### iOS/Physics update — v24.1.0 (2026-12-10)
- Continuous XZ swept-circle collision is enabled for cars, TMAX and sport bikes; the existing penetration resolver remains as a fallback.
- Child NPCs and their football pitch/ball scene are compiled out on Android only. The shared iOS renderer retains the existing scene. Android version/configuration and shared GLB assets were not changed.
- Portable tests and IPA build status are listed in `CHANGELOG.md`; this focused stability slice does not represent the full requested game-world expansion or an A13 device performance certification.

![El Bahdja Splash](Content/Splash/ElBahdja_Splash.png)

> **لعبة عالم مفتوح ثلاثية الأبعاد أصلية بالكامل (`C++20 NDK + OpenGL ES 3.0 + Java/JNI` + `UE 5.5` Core — صفر WebView، صفر JS، صفر Google speech synthesis، صفر مفاتيح API مدمجة، تعمل 100% بدون إنترنت)** في قلب **الجزائر العاصمة (ولاية 16)** — **12 حيًا، 6 محاور طرقية، 74 مبنى، 96 مجسم CC0 واقعي، 46 خريطة PBR**.

### ⚡ الجديد في `v6.0.0 ULTRA` (التحديث الشامل ذو الـ 7 مراحل — طابع *Dzair The Game*)
- **هيكل عظمي 13 عظمة على GPU (`HumanSkin.h` + `ShadersGLES.h`):** حركة حقيقية متزامنة مع السرعة (تنفس، مشي، جري، قفز، ميلان المنحدرات، جلوس برُكب مثنية، سلاح 9mm، كرونداري، تدخين، ومكالمة هاتفية على الأذن 📱) مع ظلال متحركة.
- **220 مواطنًا بذكاء اصطناعي مستقل (`PedestrianAI.h`):** شبكة أرصفة `NavGrid + A*` + تجنب تصادم `ORCA/RVO` + استشعار 3 أشعة + جدول يومي + **LOD للمسافة** (`192/220` يمشون فعليًا، `0` داخل المباني أو السيارات، و5 زبائن جالسون بدقة على كراسي المقهى الشعبي).
- **28 سيارة مرور ذكية (IDM) وصفر حواجز طرقية:** إزالة تامة لكل الحواجز الخرسانية والدرابزين والأعمدة والسدود (`kNoRoadBarriers = true`)، مصابيح فرامل LED حمراء، تفادي السيارات المركونة، إصلاح ازدواجية العجلات على GLB، و**0 سيارات داخل/ملاصقة للمساجد أو المقهى**.
- **رسوميات فوتوغرافية دافئة (4K ULTRA افتراضيًا):** Filmic ACES، ضباب ذهبي صباحي، لمعان إسفلت رطب، غبار سيارات، SSAO، Bloom دافئ، **كارلاج جزائري**، **أرصفة أحمر/أبيض**، **لافتات `بلدية الجزائر الوسطى ترحب بكم`**، **لافتات `قف / STOP`**، **أشجار بجذوع مطلية بالجير**، وأسلاك كهربائية علوية.
- **مهمات + متجر + حفظ تلقائي + Debug Overlay:** تبدأ بمهمة **`★ اجمع 4000 دج`** (رصيد ابتدائي `3,000 دج` + أظرفة دج متوهجة + علامة ذهبية على الرادار)، متجر تطويرات، حفظ محلي (`SharedPreferences`)، نافذة تشخيص حية، ودردشة هاتفية بالدارجة **محلية 100% بدون إنترنت** (مع خيار إدخال مفتاح Groq شخصي في الإعدادات يُحفظ على الجهاز فقط).
- **البناء والاختبار السريع (Linux/macOS):**
  ```bash
  cd AlgiersNative
  make clean && make CXXFLAGS="-std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElBahdjaCore/Public" test
  # Builds & runs: test_core (42/42), test_humanskin (41/41), WorldValidator (0 violations)
  ```
- **بناء APK (Android NDK 26.3.11579264 + CMake 3.22.1 + JDK 17 + Gradle 8.7):**
  ```bash
  cd AlgiersNative/Android && gradle assembleRelease --no-daemon
  ```
- راجع **`CHANGELOG.md`** للتفاصيل الكاملة وقائمة التحقق والأداء والملاحظات المعروفة.

---

## لقطات حقيقية من النماذج ثلاثية الأبعاد المُولّدة (Headless C++20 PBR Renders)

| بانوراما حي المدنية ومقام الشهيد | المعالم والمساجد والمقاهي |
| :---: | :---: |
| ![Panorama](Content/Renders/render_algiers_panorama.png) | ![Landmarks](Content/Renders/render_landmarks_sheet.png) |

| البطل بلباس Lacoste + TMAX 560 + السيارات | سكين كرونداري + مسدس 9mm |
| :---: | :---: |
| ![Hero & Vehicles](Content/Renders/render_hero_vehicles_sheet.png) | ![Weapons](Content/Renders/render_weapons_sheet.png) |

---

## المميزات المُنفّذة في الدفعة الأولى (Batch 1)

### 1. عالم الجزائر العاصمة الواقعي (1.6 × 1.6 كم — 7 أحياء)
- **مقام الشهيد (Maqam Echahid)** بارتفاعه الحقيقي **92 م**، 3 سعف نخيل تلتقي عند **47 م**، البرج الإسلامي العلوي (10×7.6 م + قبة 6 م + هلال)، الشعلة الأبدية، و3 تماثيل برونزية.
- **المساجد الجزائرية الأصلية**: جامع مغاربي بمئذنة مربعة وزليج وقبة خضراء (`AlgiersMosque.glb`) + **جامع كتشاوة** بدرجه الحجري المكون من **23 درجة** ومئذنتيه التوأم وأعمدته الرخامية (`KetchaouaMosque.glb`) + **جامع الجزائر الأعظم** في الأفق الشرقي بمئذنته **265 م** (`DjamaaElDjazair.glb`).
- **الأحياء والشوارع**: رياض الفتح، المدنية، غابة الأقواس، بلوزداد/بلكور، حديقة التجارب بالحامة، دروج القصبة (*زناقي ودروج*)، وخليج الجزائر.
- **التفاصيل الجزائرية**: عمارات بيضاء بشرفات حديدية زرقاء، مكيفات هوائية خارجية (*AC*)، صحون هوائية (*paraboles*)، خزانات ماء زرقاء، **مقهى البهجة** وحانوت أصيل، أشجار نخيل، أعمدة إنارة، **ممهلات (*dodanes*)** صفراء وسوداء، إشارات مرور، وجداريات و**غرافيتي جزائري واقعي** عالي الدقة (`T_Algiers_GraffitiMural_D.png`, `T_Algiers_GraffitiStreet2_D.png`).

### 2. الشخصية الرئيسية بلباس Lacoste الكامل
- بدلة رياضية **Lacoste** (أخضر زمردي/أبيض/كحلي مع شارة التمساح)، حذاء رياضي أبيض، وقبعة.
- **التدخين وإشعال السجائر**: دورة حالات كاملة (*إخراج السيجارة ← شرارة الولاعة ← اشتعال اللهب ← سحب النفس ← نفث دخان ثلاثي الأبعاد حقيقي* عبر **240 جسيم 3D** بمحاكاة **Curl-Noise 3D** + شيدر `VolumetricSmoke3D.usf`).
- **الأسلحة**:
  - **سكين كرونداري (Okapi KO9070)** بمقبض خشب الكرز، هلال و3 نجوم نحاسية، حلقة القفل العلوية، وصوت الطقطقة المعدنية المميزة من **3 درجات (*CLACK-CLACK-CLACK*)** (`sfx_krondari_ratchet.wav`).
  - **مسدس 9mm نصف آلي** بمخزن 15 طلقة، قذف فوارغ نحاسية ثلاثية الأبعاد (48 فتحة باليستية)، إعادة تعبئة تكتيكية، ارتداد كاميرا، وميض فوهة.

### 2.1. تحديث iOS لهواتف قوية (v22.0.0)
- **إصلاح إغلاق اللعبة عند الدخول قرب مقام الشهيد**: Dynamic Resolution Scaling (0.66×–1.0× حسب زمن الإطار)، معالج `didReceiveMemoryWarning` (تصغير الصورة المعروضة وإيقاف تحميل التكستشر/الـGLB لمدة 20 ثانية)، `allowsNextDrawableTimeout = YES` (لا تعليق للخيط الرئيسي)، حدود حسب ذاكرة الجهاز (≥5.5GB: كل التكستشر 2048؛ دونها: 1536/1024 وDRS يبدأ 0.85×).
- **تحديث فوري داخل اللعبة**: عند فتح اللعبة يظهر «التحديث متوفر» مع زر «تحديث الآن» يفتح صفحة الإصدار الأخير على GitHub (يفحص عند كل إقلاع، صامت دون نت).
- **أسفلت AmbientCG Asphalt002 حقيقي 2K (CC0)** للشارع الرئيسي.
- **الحد الأدنى iOS 16.0** (Android minSdk 24 كما هو).

### 2.2. تحديث ترميمي iOS (v24.0.0)
- اسم الحي في HUD يأتي الآن مباشرة من نواة C++ بدل قائمة iOS قديمة من 24 اسماً: تظهر الأحياء الـ32 بلا اقتطاع، مع تصحيح ترتيب ديدوش مراد وباب الوادي.
- قراءة معرف الحي تتعامل مع قيمة NaN/غير صالحة وتستخدم اسماً آمناً بدل فهرسة خارج حدود القائمة.
- رقم iOS: `24.0.0` / build `27`، والحد الأدنى يبقى iOS 16.0. أضيف أيضاً تحديث iOS-only لخرائط plaster/paving/qarmoud ضمن حزمة IPA؛ هي مواد AmbientCG عامة بترخيص CC0، وليست مسحاً فوتوغرافياً لمواقع جزائرية بعينها. المصادر والبصمات في `iOS/Overrides/Textures/README.md`، وAndroid لم يتغير. هذا إصلاح واجهة وترميم بصري محدود، وليس بعدُ إضافة مدن جديدة أو سباحة أو محلات جديدة.

## 3. المركبات والفيزياء الدقيقة (120 Hz Substepping — بدون اهتزاز)
- **دراجة Yamaha TMAX 560 Tech MAX** (562cc parallel-twin، 35 kW، ميلان ديناميكي سلس حتى **46°** في المنعرجات، رفع العجلة الأمامية *Wheelie*، فورك ذهبية مقلوبة، شاشة TFT، شاكمة Akrapovič مزدوجة، فرامل ABS مزدوجة، لوحة دراجة صفراء فئة `9`).
- **3 دبابات Forza-grade (v21.0.0)** بفيزياء تروس حقيقية 6 سرعات + quickshifter + TCS/ABS ثنائي القناة + نموذج حراري للإطارات + ميلان حتى **55°** (`Yamaha YZF-R1` 998cc CP4، `Kawasaki Ninja ZX-10R` 998cc بسحب رام-آير، `Yamaha MT-09` 890cc CP3): تسارع مرجعي **R1: 0–100 في ~3.1 ثانية و147 kW**، لوحات ترخيص ولاية 16 فئة `9` لكل واحدة، ونماذج GLB بارامترية أصلية (عجلات Y مزورة + أقراص مثقاب + شوك USD + جناحات كربون R1/ZX-10R).
- **7 سيارات جزائرية واقعية** بفيزياء **Pacejka Magic Formula** وتعليق رباعي و**لوحات ترقيم ولاية 16 الرسمية (2023)** (بيضاء أمامية / صفراء خلفية بدون شَرَطات):
  1. `Renault Symbol 1.6 Taxi DZ` (طاكسي أصفر بشارة السقف المضيئة)
  2. `Renault Symbol 1.6 MPI` (أبيض لؤلؤي)
  3. `Volkswagen Golf 7 GTI` (أزرق Lapiz، 180 kW، شريط أحمر ومكابح حمراء)
  4. `Renault Clio 4 GT-Line` (أحمر ناري)
  5. `Peugeot 208 Allure` (أزرق فيروزي)
  6. `Dacia Sandero Stepway` (برتقالي، قضبان سقف وارتفاع أرضي إضافي)
  7. `Hyundai Accent RB` (زمردي)
- **حركة مرور ذكية**: 24+ سيارة AI تلتزم باليمين، إشارات المرور، التهدئة عند الـ *dodanes*، الحفاظ على مسافة الأمان، والتنبيه بالمنبّه (*Klaxon*).

### 4. الصوتيات، الكلام الجزائري الواضح والميمز من الويب
- **19 ملف `.wav` أصلي (16-bit / 44.1 kHz PCM)** مُولّد بالكامل عبر محرك DSP مكتوب بـ C++20 (`Tools/AudioSynth/`).
- **48 جملة جزائرية واضحة ومفهومة 100%** بالعربية والحروف اللاتينية في `Data/algerian_voice_lines.json` + **45 مؤشر صوتي** في `AlgerianAudioBank.cpp` (منها **11 ميم جزائري موثّق** من Myinstants DZ).
- تحميل تلقائي للميمز الخارجية: عند وضع ملفات `.wav` داخل `Content/External/Memes/<id>.wav` (أو تشغيل `Tools/fetch_algerian_media.py --all`) يقوم `UAlgerianAudioSubsystem` بتشغيلها تلقائياً مع الحفاظ على الصوت الاحتياطي المحلي.

---

## هيكل المشروع الكامل

```text
AlgiersNative/
├── ElBahdja.uproject                  # ملف مشروع Unreal Engine 5.5+
├── CMakeLists.txt                     # بناء CMake مستقل (Windows/macOS/Linux)
├── Makefile                           # بناء سريع بـ g++ -std=c++20
├── ROADMAP_30_DAYS.md                 # خطة تطوير 30 يوماً (أسبوع بأسبوع ويوم بيوم)
├── Config/
│   ├── DefaultEngine.ini              # 4K UHD (3840x2160), Lumen, Nanite, VSM, TSR, DX12/Vulkan/Metal
│   ├── DefaultGame.ini                # إعدادات ar-DZ ووضع اللعب الافتراضي
│   ├── DefaultInput.ini               # Enhanced Input (كيبورد + يد تحكم + لمس iOS)
│   └── DefaultScalability.ini         # إعدادات 4K Ultra (@3) و iPhone Metal (@1)
├── Shaders/                           # 5 شيدرات HLSL مخصصة (4K) مُركّبة على /Project/ElBahdja
│   ├── AlgiersAtmosphere.usf          # سماء وضوء متوسطي زاهي + ACES
│   ├── VolumetricSmoke3D.usf          # دخان السجائر 3D بضوضاء Curl
│   ├── GraffitiDecalPBR.usf           # إسقاط غرافيتي متآكل على الجص
│   ├── LacosteFabricPBR.usf           # نسيج قطن Piqué بلمعة Sheen
│   └── CarClearcoatDZ.usf             # طلاء سيارات مزدوج الطبقة Clearcoat
├── Source/
│   ├── ElBahdja.Target.cs / ElBahdjaEditor.Target.cs
│   ├── ElBahdjaCore/                  # نواة C++20 نقية مستقلة (تُبنى مع UE5 أو بدونه!)
│   │   ├── Public/  (7 headers: CoreMath, AlgiersWorldData, VehicleSpecs, VehiclePhysics, CharacterMechanics, TrafficSimulation, AlgerianAudioBank)
│   │   └── Private/ (6 .cpp: محاكاة كاملة + ElBahdjaCoreModule.cpp)
│   └── ElBahdja/                      # وحدة اللعب في Unreal Engine 5.5+ (11 .h + 11 .cpp)
│       ├── ElBahdjaModule             # تسجيل الشيدرات /Project/ElBahdja
│       ├── ElBahdjaGameMode           # تبديل سلس بين المشي / TMAX / السيارات
│       ├── AlgiersWorldGenerator      # توليد التضاريس والمعالم والمباني والطرق والممهلات
│       ├── AlgiersHeroCharacter       # البطل بلباس Lacoste وحركة الدروج
│       ├── SmokingComponent           # التدخين وإشعال السجائر والـ 3D Smoke
│       ├── ArsenalComponent           # سكين الكرونداري ومسدس 9mm والفوارغ
│       ├── TMAXMotorcyclePawn         # دراجة Yamaha TMAX 560 بميلان 46° و FOV ديناميكي
│       ├── AlgerianCarPawn            # السيارات الـ 7 بتعليق وعجلات ولوحات 16
│       ├── AlgiersTrafficManager      # حركة المرور عبر InstancedStaticMesh
│       ├── AlgerianAudioSubsystem     # مشغل WAV/PCM + ترجمة عربية + صوتيات الميمز
│       └── AlgiersHUDWidget           # واجهة 4K عربية (لوحة 16، عداد سرعة، دخان، أسلحة)
├── Tools/
│   ├── AssetForge/                    # مُصدّر glTF 2.0 (.glb) بـ C++20 -> 20 نموذجاً ثلاثي الأبعاد
│   ├── AudioSynth/                    # مُولّد DSP بـ C++20 -> 19 ملف WAV (16-bit/44.1kHz)
│   ├── PreviewRenderer/               # مُصيّر PBR برمجي بـ C++20 -> لقطات تحقق PNG
│   ├── generate_pbr_maps.py           # توليد لوحات ولاية 16 الرسمية + خرائط الأسفلت D/N/ORM
│   ├── fetch_algerian_media.py        # تحميل تلقائي من Poly Haven CC0 + OSM Algiers + Myinstants DZ
│   └── ue5_import_algiers.py          # سكربت استيراد تلقائي داخل محرر Unreal Engine 5
├── Tests/
│   └── test_core.cpp                  # 33 اختبار وحدة وتكامل فيزيائي آلي
├── Data/
│   ├── algiers_districts.json         # إحداثيات GPS حقيقية وأبعاد المعالم
│   ├── algerian_voice_lines.json      # 48 جملة جزائرية واضحة ومفهومة 100%
│   └── algerian_memes_web_manifest.json # روابط الويب الموثقة (CC0 / CC-BY / Myinstants / OSM)
└── Content/
    ├── Models/                        # 20 ملف .glb جاهز للاستيراد في UE5 و Blender و Unity
    ├── Audio/                         # 19 ملف .wav جاهز للتشغيل
    ├── Textures/                      # 10 خامات PNG (غرافيتي، زليج، مقهى البهجة، لوحات 16، أسفلت PBR)
    ├── Splash/                        # شاشة بداية UE5 الاحترافية
    ├── Renders/                       # 4 لوحات معاينة PNG مُصيّرة من ملفات الـ 3D نفسها
    └── External/                      # وجهة الملفات المُحمّلة عبر fetch_algerian_media.py
```

---

## أزرار التحكم (Controls)

| الإجراء | لوحة المفاتيح (PC) | يد التحكم (Gamepad) |
| :--- | :--- | :--- |
| الحركة / القيادة | `W A S D` / الأسهم | العصا اليسرى + `RT`/`LT` |
| الجري / Wheelie على TMAX | `Left Shift` | `L3` / سحب للخلف |
| القفز / فرامل اليد (Drift) | `Space` | `A` / `×` |
| ركوب أو النزول من TMAX / سيارة | `F` | `Y` / `△` |
| إشعال سيجارة / سحب نفس دخان | `C` | `D-Pad Left` |
| تبديل السلاح (يد / كرونداري / 9mm) | `1` / `2` / `3` | `LB` / `RB` |
| طعن (كرونداري) / إطلاق نار (9mm) | `Left Click` | `RT` |
| إعادة تعبئة مسدس 9mm | `R` | `X` / `□` |
| المنبّه (Klaxon DZ) | `H` | `L3` |
| تشغيل ميم جزائري عشوائي | `M` | `D-Pad Up` |
| تحية جزائرية واضحة | `G` | `D-Pad Right` |

---

## التشغيل والبناء السريع

### 1. التحقق السريع من نواة C++20 وتوليد كل الأصول (Linux / macOS / WSL)
```bash
cd AlgiersNative
make pipeline
```
يقوم الأمر ببناء `libElBahdjaCore.a` مع `-std=c++20 -O2 -Wall -Wextra -Wpedantic`، تشغيل **33 اختباراً فيزيائياً** (`./build/test_core`)، توليد **20 ملف `.glb`**، توليد **19 ملف `.wav`**، تصيير **4 صور PBR**، وتوليد لوحات الترقيم وخرائط الأسفلت.

### 2. الفتح في Unreal Engine 5.5+ (Windows / macOS / Linux GPU)
1. ثبّت **Unreal Engine 5.5+** مع أدوات C++ (Visual Studio 2022 على Windows أو Xcode 15+ على macOS).
2. (اختياري لجلب خامات 4K CC0 وخريطة OSM الحقيقية والميمز):
   ```bash
   python3 Tools/fetch_algerian_media.py --all
   ```
3. انقر بزر الفأرة الأيمن على `ElBahdja.uproject` ← **Generate Visual Studio / Xcode project files** ثم افتحه ليُبنى المشروع.
4. داخل محرر UE5: `Tools → Execute Python Script → Tools/ue5_import_algiers.py` لاستيراد الـ 20 نموذجاً والـ 10 خامات والـ 19 صوتاً وإنشاء خريطة `/Game/Maps/Algiers_ElMadania`.
5. اضغط **Play (Alt+P)** على شاشة 4K!

### 3. إدارة وتطوير المشروع من هاتف iPhone عبر Git والسحابة
- كل وحدة C++ وملف JSON مفصول ومنظم لتسهيل التعديل المباشر من **GitHub Mobile** أو **Working Copy (iOS)** أو **GitHub Codespaces**.
- ملف `.github/workflows/elbahdja-native-ci.yml` يتحقق تلقائياً عند كل `push` من ترجمة C++20 ونجاح جميع الاختبارات الـ 33 وتوليد ملفات `.glb`/`.wav`.
- إعدادات `Config/DefaultScalability.ini` و `DefaultEngine.ini` تحتوي بالفعل على ملف `iOS 16 Metal` جاهز لتصدير نسخة iPhone لاحقاً عبر Mac/Cloud build.

---

## ملاحظة شفافية حول بيئة التحقق
تم داخل هذه البيئة (Linux بدون بطاقة رسوميات وبدون محرر UE5 وبدون وصول مباشر لمواقع الميمز/الصوتيات الخارجية):
- ✅ ترجمة نواة **C++20** (`ElBahdjaCore`) والأدوات الثلاث بالكامل عبر `g++ 12.2.0` دون أي خطأ أو تحذير.
- ✅ نجاح **33/33** اختبار وحدة وفيزياء (TMAX، السيارات الـ 7، التدخين، الكرونداري، 9mm، المرور، اللوحات، الصوت).
- ✅ توليد وفحص جميع الـ **20 نموذج `.glb`** و الـ **19 ملف `.wav`** و الـ **10 خامات `.png`** و الـ **4 لقطات PBR** بصرياً.
- ⏳ يحتاج تجميع وحدة محرك UE5 (`Source/ElBahdja/`) وفتح المشهد بـ Lumen/Nanite إلى جهاز مزوّد بـ **Unreal Engine 5.5+**.
- ⏳ تحميل ملفات MP3 من Myinstants وخامات Poly Haven 4K يتم على جهازك المتصل بالإنترنت عبر `Tools/fetch_algerian_media.py` (مراعاةً للتراخيص وحقوق الاستخدام قبل أي نشر تجاري).

---

## بناء APK بدون Gradle (Offline APK build)

```bash
cd AlgiersNative
./Tools/build_apk.sh            # 7 مراحل: أصول -> clang -> dex -> aapt2 -> zip -> توقيع -> تحقق
python3 Tools/verify_apk.py     # 24 فحصاً: ELF، TEXTREL، التبعيات، dex، التوقيع، المحاذاة، وجود كل أصل
```

| الأداة | الوظيفة |
| --- | --- |
| `Tools/stage_android_assets.py` | يجهّز `assets/models_hd, textures, audio, data` بالضبط كما يقرأها الكود |
| `Tools/build_ambience.py` | يحوّل مقطوعات DSP القصيرة إلى أسِرّة محيطية سلسة 60 ثانية |
| `Tools/verify_apk.py` | يتأكد أن الملف قابل للتثبيت فعلاً قبل التسليم |
| `Tools/toolchain_setup.md` | طريقة تركيب clang+NDK+SDK بدون apt |

الناتج: `build/Alger-Homti-v1.0.2-lite.apk` (arm64-v8a + armeabi-v7a، موقّع v1+v2+v3، **12.3 MB** فقط بدل 48.6 MB).

### نسخة 1.0.2 «lite» — خفيفة على كل الهواتف
- **الخامات WebP**: 110 خامة أُعيد ترميزها (1024px q80 للأبطال، 768px q72 للباقي) → 6.94 MB بدل 30+ MB، مع الحفاظ على قناة الشفافية الحقيقية بدون فقدان.
- **الصوت OGG**: 29 مؤثر WAV + 1 مقطع موسيقي أُعيد ترميزهم (q3 / mono q2) → 3.1 MB.
- **المجسّمات**: 41 نموذج GLB مُحسَّن (`Tools/glb_optimize.py`، ميزانية 1400 مثلث) → 0.23 MB.
- **تصنيف الأجهزة تلقائياً** (`DeviceTier.java` + `GraphicsConfig.h`): LOW / MEDIUM / HIGH يضبط مسافة الرسم (150/240/360 م)، الظلال (512/1024/2048، 1 أو 2 cascade)، أقصى دقة خامة (512/768/1024)، الأنيسوتروبي (2/4/16)، وأشعة الشمس واللمعة السينمائية للمستوى المتوسط فما فوق — مع تعديل تلقائي أثناء اللعب حسب زمن الإطار.
- طريقة تشغيل ألعاب مثل Free Fire على الأجهزة الضعيفة نفسها: خامات مضغوطة + ميزانية مثلثات + جودة متدرّجة، بدون أي خفض في المحتوى.
