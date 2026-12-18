# CAMERA STRIKE — Build Guide

How the APK gets built, signed and delivered. **No PC is required** — every
step below can be done from an iPhone with the GitHub app or browser.

---

## 1. Automatic build (the normal way)

Every push that changes `camera-strike/**` triggers the workflow
**Camera Strike Android** (`.github/workflows/camera-strike-android.yml`):

1. JDK 17 + Android SDK + pinned NDK/CMake are installed on the runner.
2. `./gradlew assembleDebug` always runs → installable debug APK.
3. If the release-keystore secrets exist, `assembleRelease` and
   `bundleRelease` also run → signed APK + AAB.
4. Artifacts are uploaded and kept for 30 days, **and** the APK is
   published on the `camera-strike-v0.1.0` Release as `CameraStrike.apk`
   (one-tap install, no ZIP, no login dance).

### Download the APK on a phone

**Way 1 — one tap (preferred):** every green run on `main`/feature branches
publishes the APK on the project's GitHub **Release** page:

1. Open
   `https://github.com/bezzagabdou-source/Absorbs/releases/download/camera-strike-v0.1.0/CameraStrike.apk`
   (bookmarked as **Camera Strike v0.1.0** under the repository's Releases).
2. Android asks to allow installs from this source → allow → **Install**.
3. Launch **Camera Strike** (icon: neon crosshair).
4. Re-download the link after each new build — it always points at the
   newest APK (same file name, replaced in place).

**Way 2 — Actions artifacts (fallback):**

1. Open the repository on GitHub (app or browser) → **Actions** tab.
2. Tap the newest green run of **Camera Strike Android**.
3. Scroll to **Artifacts** → tap `CameraStrike-debug-APK`.
4. GitHub saves a ZIP — open it (Files app / browser downloads), tap the
   `.apk` inside.
5. Android asks to allow installs from this source → allow → **Install**.

> AAB (`.aab`) is only for Google Play upload — phones cannot install it
> directly. Use the APK for sideloading.

---

## 2. Release signing (one time, from the phone)

Unsigned/`debug`-key installs work for friends, but a real release key means
updates install over each other cleanly.

1. GitHub → **Actions** → select **Camera Strike — Generate Release
   Keystore** → **Run workflow**.
2. When it finishes, open the run → Artifacts → `camera-strike-keystore`
   → download and open `HOW-TO-USE.txt`. It contains 4 values.
3. GitHub → repo **Settings → Secrets and variables → Actions → New
   repository secret**, create:
   - `ANDROID_KEYSTORE_BASE64` (the long one-line value)
   - `ANDROID_KEYSTORE_PASSWORD`
   - `ANDROID_KEY_ALIAS`
   - `ANDROID_KEY_PASSWORD`
4. The next Android build produces `CameraStrike-release` with a signed APK
   and AAB.

Keep `HOW-TO-USE.txt` private — whoever has these values can sign updates
of your app.

---

## 3. Local build (optional, needs a PC or cloud IDE)

> **Native dependencies are automatic:** the first Gradle build downloads
> the Filament 1.82.0 `android-native` SDK (≈99 MB) into
> `camera-strike/.filament-sdk/` (gitignored; CI caches it), then links the
> static libraries per ABI. NDK **30.0.16248370** and CMake 3.22.1 are
> pinned in `app/build.gradle` — install them via SDK Manager if Gradle
> asks.

Requirements: JDK 17, Android SDK 36, NDK 27.2.12479018, CMake 3.22.1
(Android Studio installs all of these for you).

```bash
cd camera-strike
./gradlew assembleDebug          # APK → app/build/outputs/apk/debug/
./gradlew assembleRelease        # signed if CS_KEYSTORE_* env vars are set
./gradlew bundleRelease          # AAB for Play Store
```

Install on a connected phone:

```bash
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

---

## 4. Server build (from M4)

```bash
cd server
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/camerastrike-server --port 7777
# or: docker build -t camerastrike-server . && docker run -p 7777:7777/udp camerastrike-server
```

Deployment notes for free hosts (Fly.io / Railway / Oracle free tier / VPS)
ship with the `server/` module in M4.

---

## 5. Troubleshooting

| Symptom | Fix |
|---|---|
| Workflow fails at `sdkmanager` | Re-run; transient network on the runner. |
| "NDK not found" | The workflow installs the pinned NDK; check the log for the exact version. |
| APK installs but says "app not installed" | A differently-signed build is already installed — uninstall it first, or set up the release keystore so all builds share one key. |
| Camera opens black | Emulators have no real camera — test on a phone. |
| Want a manual build | Actions → camera-strike-android → **Run workflow**. |

---

## 6. دليل مبسّط بالعربية (خطوة بخطوة)

### أ) تحميل اللعبة (APK) من الهاتف — طريقة سهلة بنقرة واحدة

1. افتح هذا الرابط مباشرة في متصفح الهاتف:
   `https://github.com/bezzagabdou-source/Absorbs/releases/download/camera-strike-v0.1.0/CameraStrike.apk`
   (أو افتح المستودع على GitHub ← تبويب **Releases** ← اضغط على
   **CameraStrike.apk**).
2. وافق على «تثبيت من مصادر غير معروفة» ثم اضغط **تثبيت**.
3. اللعبة باسم **Camera Strike** بأيقونة تصويب نيونية.
4. كل بناء جديد يستبدل الملف في نفس الرابط — أعد تحميله لتحصل على أحدث نسخة.

(طريقة بديلة: تبويب **Actions** ← آخر عمل أخضر ← قسم **Artifacts** ←
`CameraStrike-debug-APK` ← افتح ZIP واضغط على `.apk` بداخله.)

### ب) توليد مفتاح التوقيع (مرة واحدة)

1. من تبويب **Actions** اختر **Camera Strike — Generate Release Keystore**
   ثم **Run workflow**.
2. بعد انتهائه، حمّل ملف `HOW-TO-USE.txt` من قسم Artifacts — بداخله 4 قيم.
3. من **Settings ← Secrets and variables ← Actions ← New repository secret**
   أنشئ 4 أسرار بنفس الأسماء والقيم الموجودة في الملف.
4. من الآن فصاعداً كل بناء سيكون موقّعاً رسمياً (APK + AAB).

### ج) تشغيل البناء يدوياً

من تبويب Actions ← Camera Strike Android ← **Run workflow** ← انتظر
العلامة الخضراء ← حمّل النتيجة كما في (أ).

### د) اللعب مع صديق (من M4)

1. افتح اللعبة ← أنشئ غرفة ← انسخ رمز الغرف المكوّن من 4 حروف.
2. صديقك يدخل الرمز ← تبدأ المباراة. لا توجّه السلاح إلا نحو من انضم لغرفتك.

---

## ملخّص بالعربية

البناء تلقائي بالكامل على GitHub: كل تعديل يستدعي بناء APK جديد تحمله من
الهاتف. مفتاح التوقيع يُولَّد من داخل GitHub بدون حاسوب. التفاصيل أعلاه
تشمل طريقة التحميل، التثبيت، توليد المفتاح، وتشغيل البناء يدوياً.
