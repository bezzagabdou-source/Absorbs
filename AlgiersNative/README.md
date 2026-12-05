# البهجة — El Bahdja: Algiers Native 3D Open-World Game (UE 5.5+ / C++20)

![El Bahdja Splash](Content/Splash/ElBahdja_Splash.png)

> **لعبة عالم مفتوح ثلاثية الأبعاد أصلية بالكامل (Native 3D Game — ليست لعبة ويب نهائياً)** مبنية بلغة **C++20** ومحرك **Unreal Engine 5.5+** بدقة **4K UHD (3840×2160)** مع ألوان زاهية وإضاءة متوسطية مشرقة في قلب **الجزائر العاصمة (ولاية 16)** انطلاقاً من **مقام الشهيد (92 متر)** والأحياء المحيطة به.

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

### 3. المركبات والفيزياء الدقيقة (120 Hz Substepping — بدون اهتزاز)
- **دراجة Yamaha TMAX 560 Tech MAX** (562cc parallel-twin، 35 kW، ميلان ديناميكي سلس حتى **46°** في المنعرجات، رفع العجلة الأمامية *Wheelie*، فورك ذهبية مقلوبة، شاشة TFT، شاكمة Akrapovič مزدوجة، فرامل ABS مزدوجة، لوحة دراجة صفراء فئة `9`).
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
