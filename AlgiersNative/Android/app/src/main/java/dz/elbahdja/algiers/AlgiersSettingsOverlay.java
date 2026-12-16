package dz.elbahdja.algiers;

import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Switch;
import android.widget.TextView;

import java.util.Locale;

/**
 * Massive, ultra-modern, transparent glassmorphic Settings & 26-Vehicle Garage Menu
 * for ALGER HOMTI v4.0.0 ULTRA (6 tabs: Graphics, Audio/Adhan, Controls, World/Teleport,
 * Garage/Lacoste, Language & Diagnostics). Lets the sunlit live 3D Algiers world shine behind!
 */
public final class AlgiersSettingsOverlay extends FrameLayout {

    public interface Callback {
        void onSettingChanged(int key, float value);
        void onQualityPresetChanged(int qualityLevel);
        void onCloseSettings();
        void onMasterVol(float v);
        void onEngineVol(float v);
        void onVoiceVol(float v);
        void onAdhanVol(float v);
        void onAmbienceVol(float v);
        void onToggleAdhan();
        void onToggleMute();
        boolean isMuted();
        boolean isAdhanPlaying();
        int getLoadedGlbCount();
        int getTotalGlbCount();
        float getFps();
        long getCurrentDinar();
        int getTurboLevel();
        int getTmaxTuneLevel();
        void onSaveProgressNow();
        String getOptionalAiKey();
        void onSaveOptionalAiKey(String key);
        // DZAIR-SHIELD v14.0.0 live security center callbacks
        String getSecuritySummary();
        String getSecurityAttestationJson();
        void onRunDeepSecurityScan(Runnable onDone);
        boolean isScreenSecureEnabled();
        void onToggleScreenSecure(boolean enabled);
    }

    private final float dp;
    private final Callback cb;
    private final LinearLayout contentCol;
    private final Button[] tabBtns = new Button[6];
    private int activeTab = 0;
    private int langMode = 0; // 0=AR, 1=FR, 2=EN
    private TextView diagText;
    private TextView shieldDiagText;

    // Mirrored state for responsive UI controls (defaults = Ultra 4K on ALL devices!)
    private int curQuality = 3;
    private int curDrawDist = 380;
    private int curShadow = 2048;
    private int curFov = 56;
    private int curExposure = 100;
    private int curVibrance = 96;
    private int curSens = 100;
    private int curTraffic = 28;
    private int curNpcs = 220;
    private int curTrafficPace = 100;
    private int curNpcPace = 100;
    private boolean curDebugOverlay = false;
    private boolean curAutoFpsGuard = false; // Default OFF: launch EVERY phone on maximum Ultra 4K!
    private int curTime = 0;
    private int curWeather = 0;
    private int curLacoste = 0;
    private int curHeroStyle = 0;
    private int curGarageVeh = 0;
    // Phase 9 — new toggleable features (v15.8.0)
    private boolean curCamShake = true;
    private boolean curInvertPitch = false;
    private boolean curFovSpeedBoost = true;
    private boolean curAutoSprint = false;
    private boolean curRecoilCam = true;
    private boolean curMountAnim = true;
    private boolean curSpeedMph = false;
    private boolean curArNumerals = false;
    private boolean curPhotoGrid = false;
    private int curMapZoom = 1; // 0=160m 1=240m 2=400m
    private boolean curAdhanHold = true;    // v15.10.0: city pauses for the Adhan
    // v15.11.0: ULTRA MAX post pipeline (defaults mirror NativeEngine)
    private int curRenderScaleIdx = 1;     // ×1.0
    private boolean curPostBloom = true;
    private boolean curPostGodray = true;
    private boolean curPostDof = false;
    private boolean curPostMblur = true;
    private boolean curUltraShadows = false;
    private boolean curRamadan = false;     // v15.10.0: Ramadan mode
    private boolean curWaterUltra = true;
    private boolean curExtHumans = true;
    private boolean curAutoCam = true;
    private int curVolMaster = 100, curVolEng = 85, curVolVoice = 95, curVolAdhan = 92, curVolAmb = 70;

    private static final String[] GARAGE_NAMES = {
        "🏍️ 2026 Yamaha TMAX 560 Tech MAX (بطل اللعبة)",
        "🚕 1. طاكسي صفراء · Renault Symbol Taxi DZ",
        "🚗 2. سيدان رمادية · Algiers City Sedan",
        "🚗 3. فولكسفاغن غولف · Hatchback Sport",
        "🚗 4. رونو كليو · Compact City Hatch",
        "🚗 5. بيجو 208 · Modern Urban Hatch",
        "🚙 6. داسيا سانديرو · Crossover Stepway",
        "🚓 7. سيارة الأمن الوطني · DGSN Police Sedan",
        "🚓 8. رباعية الشرطة · BRI Police SUV",
        "🚘 9. مرسيدس فاخرة · Executive C-Class",
        "🚘 10. بي إم دبليو · Sport 3-Series",
        "🚘 11. أودي سيدان · Premium A4",
        "🚙 12. داسيا داستر · Compact SUV 4x4",
        "🛻 13. تويوتا هايلكس · Utility Pickup",
        "🚐 14. رونو كانغو · City Utility Van",
        "🚐 15. فورغون توصيل · White Delivery Van",
        "🏎️ 16. كوبيه رياضية · Algiers GT Coupe",
        "🚗 17. هوندا سيفيك · Sport Sedan",
        "🚗 18. تويوتا كورولا · Classic DZ Sedan",
        "🚙 19. دفع رباعي فخم · Black Executive SUV",
        "🚌 20. حافلة إيتوزا · ETUSA City Bus",
        "🚑 21. سيارة إسعاف · Ambulance Protection Civile",
        "🏎️ 22. فاست باك · Luxury CLA Fastback",
        "🏎️ 23. كوبيه حمراء فاخرة · v5 GT Red Coupe",
        "🏎️ 24. هايبركار زرقاء · v5 El Bahdja Hypercar",
        "🚗 25. هاتشباك GT سوداء · v5 Hot Hatch Turbo",
        "🚘 26. سيارة فارهة فضية · v5 Luxury Grand Tourer",
        "🚙 27. رباعية رياضية بيضاء · v5 Sport SUV",
        "🏎️ 28. سيارة كلاسيكية عتيقة · v5 Algiers Classic",
        "🛡️ 29. رباعية مدرعة · v5 BRI Armored 4x4",
        "🚕 30. طاكسي كلاسيكية · v5 Vintage Taxi DZ",
        "🏍️ 31. دراجة رياضية زرقاء (إضافية)",
        "🏍️ 32. دراجة الأمن الوطني DGSN (إضافية)",
        "🛵 33. سكوتر مديني أسود (إضافي)",
        "🛵 34. VMS Driver 150 · درايفر 150 (جديد v9!)",
        "🛵 35. VMS Coxi 115 · كوكسي 115 (جديد v9!)",
        "🛵 36. VMS Jockey 125 · جوكي 125 (جديد v9!)"
    };

    private static final String[] LACOSTE_NAMES = {
        "🐊 أخضر كلاسيكي لاكوست (أصلي)",
        "🐊 أزرق بحري العاصمة (Navy)",
        "🐊 أبيض لؤلؤي · البهجة",
        "🐊 أسود ليلي · Midnight",
        "🐊 عنابي وذهبي · Royal",
        "🐊 أزرق سماوي · المتوسط"
    };

    private static final String[] TELEPORT_NAMES = {
        "🏛️ 1. مقام الشهيد الملكي · رياض الفتح",
        "🧱 2. زنقة أولاد جون موفي (حي ضيق واقعي!)",
        "☕ 3. مقهى البهجة الشعبي الكبير (شعبي أصيل)",
        "🏘️ 4. ساحة القصبة السفلى والأزقة",
        "🚓 5. مقر أمن الولاية DGSN 1548",
        "⚓ 6. كورنيش وخليج الجزائر",
        "🏙️ 7. شارع بلوزداد · بلكور",
        "🌴 8. حديقة التجارب · الحامة",
        "🏛️ 9. ديدوش مراد · ساحة أودان",
        "🌊 10. باب الوادي الساحلي",
        "🏡 11. حيدرة · أعالي الأبيار",
        "🕌 12. جامع الجزائر الأعظم · الكورنيش (مفتوح!)",
        "🧱 13. كليما دو فرانس (200 عمود · حي ضيق!)",
        "🧱 14. القصبة العليا الضيقة (أزقة تاريخية!)",
        "🏪 15. الحراش · السوق الكبير",
        "🏭 16. حسين داي · الشارع الرئيسي",
        "🚆 17. رويسو · العناصر",
        "🏔️ 18. شارع تيليملي البانورامي",
        "🛣️ 19. بئر مراد رايس · المحول",
        "🌆 20. بئر خادم الجنوبي",
        "🔭 21. بوزريعة · مرتفعات المرصد",
        "🛍️ 22. الشراقة · الحي التجاري",
        "🏘️ 23. أولاد فايت",
        "🏞️ 24. المدنية · مرتفعات القبة"
    };

    private static final String[] LAMA_MISSION_NAMES = {
        "1. اجمع 4000 دج · بداية LAMA",
        "2. لقاء زنقة أولاد جون موفي",
        "3. حقيبة بلكور السرية",
        "4. تحصيل الأتاوة · كليما دو فرانس",
        "5. سباق TMAX · كورنيش الخليج",
        "6. قمة القصبة العليا الضيقة",
        "7. شحنة ميناء الصابلات الليلية",
        "8. كمين سوق الحراش",
        "9. توصيل سريع · ديدوش مراد",
        "10. صفقة مقهى البهجة الشعبي",
        "11. إنقاذ الرفيق · حسين داي",
        "12. فك الحصار · رويسو العناصر",
        "13. مطاردة شارع تيليملي",
        "14. تهريب قطع غيار · بئر مراد رايس",
        "15. مفاوضات بئر خادم",
        "16. سرقة السيارة الفاخرة · حيدرة",
        "17. كمين مرصد بوزريعة",
        "18. تطهير حي الشراقة",
        "19. قافلة أولاد فايت",
        "20. جولة الحامة الخاطفة",
        "21. عاصفة باب الوادي",
        "22. عملية المدنية · القبة",
        "23. كسر مطاردة DGSN الكبرى",
        "24. السطو الأخير · ملك العاصمة 16"
    };

    public AlgiersSettingsOverlay(Context ctx, Callback cb) {
        super(ctx);
        this.cb = cb;
        this.dp = ctx.getResources().getDisplayMetrics().density;

        // Subtle translucent tinted backdrop — keeps the live 3D Algiers city clearly visible behind!
        setBackgroundColor(0x6604101B);
        setClickable(true);

        // Main frosted-glass floating card (~88% width x 88% height)
        LinearLayout card = new LinearLayout(ctx);
        card.setOrientation(LinearLayout.VERTICAL);
        GradientDrawable glassCard = new GradientDrawable(
                GradientDrawable.Orientation.TL_BR,
                new int[]{0xC8071929, 0xBC051320, 0xC807201A});
        glassCard.setCornerRadius(22 * dp);
        glassCard.setStroke((int)(1.6f * dp), 0xBBF5CA46);
        card.setBackground(glassCard);
        card.setPadding((int)(16 * dp), (int)(12 * dp), (int)(16 * dp), (int)(12 * dp));

        FrameLayout.LayoutParams clp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
        int mx = (int)(26 * dp), my = (int)(16 * dp);
        clp.setMargins(mx, my, mx, my);
        addView(card, clp);

        // Header row: Logo title + live badge + crisp close button
        LinearLayout header = new LinearLayout(ctx);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.setPadding(0, 0, 0, (int)(8 * dp));

        Button closeBtn = makeGlassPill("✕  إغلاق واللعب", 0xCC008A46, 0xFFFACA16, Color.WHITE);
        closeBtn.setOnClickListener(v -> cb.onCloseSettings());
        header.addView(closeBtn, wrapLp(0, 0, (int)(10 * dp), 0));

        TextView title = new TextView(ctx);
        title.setText("ALGER HOMTI  ·  الجزائر حومتي 16  —  الإعدادات الشاملة والمرآب");
        title.setTextColor(0xFFFDF4D2);
        title.setTextSize(15.5f);
        title.setTypeface(AppFonts.bold());
        title.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        header.addView(title, tlp);

        TextView ver = new TextView(ctx);
        ver.setText("v7.0.0 ULTRA · LAMA");
        ver.setTextColor(0xFF5AF2A2);
        ver.setTextSize(10.5f);
        ver.setTypeface(AppFonts.bold());
        ver.setPadding((int)(10 * dp), (int)(4 * dp), (int)(10 * dp), (int)(4 * dp));
        GradientDrawable vbg = new GradientDrawable();
        vbg.setColor(0x88083324);
        vbg.setCornerRadius(12 * dp);
        vbg.setStroke((int)(1 * dp), 0x9935E88E);
        ver.setBackground(vbg);
        header.addView(ver);

        card.addView(header);

        // Sleek horizontal glass divider
        View div = new View(ctx);
        div.setBackgroundColor(0x55F5CA46);
        card.addView(div, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, (int)(1 * dp)));

        // Body: Right/Left glass sidebar tabs + Scrollable glass content pane
        LinearLayout body = new LinearLayout(ctx);
        body.setOrientation(LinearLayout.HORIZONTAL);
        body.setPadding(0, (int)(10 * dp), 0, 0);
        card.addView(body, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        // Left scrollable tab rail
        ScrollView tabScroll = new ScrollView(ctx);
        tabScroll.setVerticalScrollBarEnabled(false);
        LinearLayout tabRail = new LinearLayout(ctx);
        tabRail.setOrientation(LinearLayout.VERTICAL);
        String[] tabLabels = {
            "🎨  الرسوميات والأداء",
            "🔊  الصوت والأذان",
            "🎮  التحكم والكاميرا",
            "🌍  العالم والانتقال",
            "🏎️  المرآب والملابس",
            "⚙️  اللغة والنظام"
        };
        for (int i = 0; i < 6; i++) {
            final int ti = i;
            Button tb = new Button(ctx);
            tb.setText(tabLabels[i]);
            tb.setAllCaps(false);
            tb.setTextSize(12f);
            tb.setTypeface(AppFonts.bold());
            tb.setGravity(Gravity.CENTER_VERTICAL | Gravity.START);
            tb.setPadding((int)(12 * dp), (int)(10 * dp), (int)(12 * dp), (int)(10 * dp));
            tb.setOnClickListener(v -> openTab(ti));
            LinearLayout.LayoutParams blp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            blp.setMargins(0, 0, 0, (int)(6 * dp));
            tabRail.addView(tb, blp);
            tabBtns[i] = tb;
        }
        tabScroll.addView(tabRail);
        LinearLayout.LayoutParams railLp = new LinearLayout.LayoutParams(
                (int)(172 * dp), ViewGroup.LayoutParams.MATCH_PARENT);
        railLp.setMargins(0, 0, (int)(12 * dp), 0);
        body.addView(tabScroll, railLp);

        // Right transparent glass content ScrollView
        ScrollView contentScroll = new ScrollView(ctx);
        GradientDrawable paneBg = new GradientDrawable();
        paneBg.setColor(0x6E04111D);
        paneBg.setCornerRadius(16 * dp);
        paneBg.setStroke((int)(1 * dp), 0x4488C4E8);
        contentScroll.setBackground(paneBg);
        contentScroll.setPadding((int)(14 * dp), (int)(10 * dp), (int)(14 * dp), (int)(12 * dp));

        contentCol = new LinearLayout(ctx);
        contentCol.setOrientation(LinearLayout.VERTICAL);
        contentScroll.addView(contentCol, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        body.addView(contentScroll, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1f));

        openTab(0);
    }

    public void openTab(int tabIdx) {
        activeTab = Math.max(0, Math.min(5, tabIdx));
        for (int i = 0; i < 6; i++) {
            GradientDrawable bg = new GradientDrawable();
            bg.setCornerRadius(13 * dp);
            if (i == activeTab) {
                bg.setColor(0xCC007E42);
                bg.setStroke((int)(1.5f * dp), 0xFFFACA16);
                tabBtns[i].setTextColor(Color.WHITE);
            } else {
                bg.setColor(0x660B2236);
                bg.setStroke((int)(1f * dp), 0x446FA8CE);
                tabBtns[i].setTextColor(0xFFC8E2F2);
            }
            tabBtns[i].setBackground(bg);
        }
        rebuildTabContent();
    }

    public void refreshDiagnostics() {
        if (diagText != null && getVisibility() == VISIBLE) {
            diagText.setText(String.format(Locale.US,
                    "FPS: %.0f  |  المجسمات الواقعية المحمّلة: %d / %d  |  الأذان: %s  |  GLES 3.0 C++20",
                    cb.getFps(), cb.getLoadedGlbCount(), Math.max(cb.getTotalGlbCount(), NativeBridge.EXT_GLB_COUNT),
                    cb.isAdhanPlaying() ? "يعمل الآن (صمت تلقائي مفعل)" : "جاهز"));
        }
        if (shieldDiagText != null && getVisibility() == VISIBLE) {
            String sum = cb.getSecuritySummary();
            shieldDiagText.setText(sum != null && !sum.isEmpty() ? sum : "DZAIR-SHIELD v14.0 · جارٍ التهيئة...");
        }
    }

    private void rebuildTabContent() {
        contentCol.removeAllViews();
        diagText = null;
        shieldDiagText = null;
        switch (activeTab) {
            case 0: buildGraphicsTab(); break;
            case 1: buildAudioTab(); break;
            case 2: buildControlsTab(); break;
            case 3: buildWorldTab(); break;
            case 4: buildGarageTab(); break;
            case 5: buildSystemTab(); break;
        }
    }

    private void buildGraphicsTab() {
        addSectionTitle("🎨  جودة الرسوميات والأداء (فوري بدون إعادة تشغيل)");
        addChoiceRow("مستوى الجودة العام (الافتراضي: 4K فائق)",
                new String[]{"منخفض", "متوسط", "عالي", "4K فائق ✓"},
                curQuality, idx -> {
                    curQuality = idx;
                    curDrawDist = idx == 0 ? 135 : idx == 1 ? 185 : idx == 2 ? 250 : 380;
                    curShadow = idx == 0 ? 512 : idx == 1 ? 1024 : idx == 2 ? 1536 : 2048;
                    cb.onQualityPresetChanged(idx);
                    rebuildTabContent();
                });

        // v15.9.0: one-tap LIGHT preset for weak phones — everything basic, instantly.
        LinearLayout liteRow = new LinearLayout(getContext());
        liteRow.setOrientation(LinearLayout.HORIZONTAL);
        Button liteBtn = makeGlassPill("⚡ وضع الهواتف الضعيفة — تخفيف فوري", 0x990E2A3A, 0xFFFFC94A, 0xFFFFE9A8);
        liteBtn.setOnClickListener(v -> {
            curQuality = 0; curDrawDist = 135; curShadow = 512; curTraffic = 12; curNpcs = 80;
            curWaterUltra = false; curAutoFpsGuard = true;
            curRenderScaleIdx = 0; curPostBloom = false; curPostGodray = false;
            curPostDof = false; curPostMblur = false;
            cb.onQualityPresetChanged(0);
            cb.onSettingChanged(NativeBridge.SET_DRAW_DIST, 135);
            cb.onSettingChanged(NativeBridge.SET_SHADOW_SIZE, 512);
            cb.onSettingChanged(NativeBridge.SET_TRAFFIC_DENSITY, 12);
            cb.onSettingChanged(NativeBridge.SET_NPC_DENSITY, 80);
            cb.onSettingChanged(NativeBridge.SET_WATER_ULTRA, 0f);
            cb.onSettingChanged(NativeBridge.SET_AUTO_FPS_GUARD, 1f);
            cb.onSettingChanged(NativeBridge.SET_RENDER_SCALE, 0.75f);
            cb.onSettingChanged(NativeBridge.SET_POST_BLOOM, 0f);
            cb.onSettingChanged(NativeBridge.SET_POST_GODRAY, 0f);
            cb.onSettingChanged(NativeBridge.SET_POST_DOF, 0f);
            cb.onSettingChanged(NativeBridge.SET_POST_MBLUR, 0f);
            rebuildTabContent();
        });
        liteRow.addView(liteBtn, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        contentCol.addView(liteRow, matchWrapLp(0, 0, 0, (int)(6 * dp)));

        // ---- v15.11.0 ULTRA MAX post pipeline (GTA6-grade) ----
        addSectionTitle("🚀  ULTRA MAX — معالجة ما بعد الرندر (دقة أسطورية)");
        addChoiceRow("دقة الرندر فوق الشاشة (Render Scale — أقصى وضوح)",
                new String[]{"×0.75 (أخف)", "×1.0 (افتراضي)", "×1.25 (حاد)", "×1.5 (أسطوري)"},
                curRenderScaleIdx, idx -> {
            curRenderScaleIdx = idx;
            cb.onSettingChanged(NativeBridge.SET_RENDER_SCALE, new float[]{0.75f, 1.0f, 1.25f, 1.5f}[idx]);
        });
        addToggle("✨ توهّج Bloom سينمائي (الشمس والنيون)", curPostBloom, on -> {
            curPostBloom = on;
            cb.onSettingChanged(NativeBridge.SET_POST_BLOOM, on ? 1f : 0f);
        });
        addToggle("🌅 أشعة الشمس الحجمية God Rays", curPostGodray, on -> {
            curPostGodray = on;
            cb.onSettingChanged(NativeBridge.SET_POST_GODRAY, on ? 1f : 0f);
        });
        addToggle("🎥 عمق المجال DOF (خلفية سينمائية ناعمة)", curPostDof, on -> {
            curPostDof = on;
            cb.onSettingChanged(NativeBridge.SET_POST_DOF, on ? 1f : 0f);
        });
        addToggle("💨 ضبابية الحركة مع السرعة (Motion Blur)", curPostMblur, on -> {
            curPostMblur = on;
            cb.onSettingChanged(NativeBridge.SET_POST_MBLUR, on ? 1f : 0f);
        });
        addToggle("🏔️ ظلال فائقة 2048×2048 (أعلى استهلاك ذاكرة)", curUltraShadows, on -> {
            curUltraShadows = on;
            cb.onSettingChanged(NativeBridge.SET_ULTRA_SHADOWS, on ? 1f : 0f);
        });

        addSlider("مسافة الرؤية (Draw Distance LOD)", 85, 420, curDrawDist, "m", v -> {
            curDrawDist = v;
            cb.onSettingChanged(NativeBridge.SET_DRAW_DIST, v);
        });

        int shIdx = curShadow == 0 ? 0 : curShadow <= 512 ? 1 : curShadow <= 1024 ? 2 : curShadow <= 1536 ? 3 : 4;
        addChoiceRow("دقة الظلال الديناميكية (Shadow Map)",
                new String[]{"إيقاف", "512", "1024", "1536", "2048 HD"},
                shIdx, idx -> {
                    int[] vals = {0, 512, 1024, 1536, 2048};
                    curShadow = vals[idx];
                    cb.onSettingChanged(NativeBridge.SET_SHADOW_SIZE, curShadow);
                });

        addSlider("زاوية الرؤية (Field of View)", 48, 76, curFov, "°", v -> {
            curFov = v;
            cb.onSettingChanged(NativeBridge.SET_FOV_DEG, v);
        });
        addSlider("السطوع والتعريض الضوئي (Exposure)", 70, 135, curExposure, "%", v -> {
            curExposure = v;
            cb.onSettingChanged(NativeBridge.SET_EXPOSURE, v / 100f);
        });
        addSlider("تشبع وحيوية الألوان (Vibrance)", 80, 150, curVibrance, "%", v -> {
            curVibrance = v;
            cb.onSettingChanged(NativeBridge.SET_VIBRANCE, v / 100f);
        });
        addSlider("كثافة سيارات المرور (30 نوع حقيقي)", 0, 29, curTraffic, " سيارة", v -> {
            curTraffic = v;
            cb.onSettingChanged(NativeBridge.SET_TRAFFIC_DENSITY, v);
        });
        addSlider("كثافة المواطنين البشريين الواقعيين", 0, 220, curNpcs, " مواطن", v -> {
            curNpcs = v;
            cb.onSettingChanged(NativeBridge.SET_NPC_DENSITY, v);
        });
        addChoiceRow("مظهر البطل LAMA الواقعي (بشري 100% — بدلة لاكوست)",
                new String[]{"LAMA 🐊", "كاجوال", "ستريت", "كلاسيك"},
                curHeroStyle, idx -> {
                    curHeroStyle = idx;
                    cb.onSettingChanged(NativeBridge.SET_HERO_STYLE, idx);
                    rebuildTabContent();
                });
        addToggle("بحر متوسطي فائق الواقعية (Gerstner + Caustics)", curWaterUltra, on -> {
            curWaterUltra = on;
            cb.onSettingChanged(NativeBridge.SET_WATER_ULTRA, on ? 1f : 0f);
        });
        addSlider("سرعة حركة المرور الذكية (IDM Pace)", 60, 140, curTrafficPace, "%", v -> {
            curTrafficPace = v;
            cb.onSettingChanged(NativeBridge.SET_AI_TRAFFIC_PACE, v / 100f);
        });
        addSlider("سرعة مشي المواطنين (ORCA/RVO Pace)", 60, 140, curNpcPace, "%", v -> {
            curNpcPace = v;
            cb.onSettingChanged(NativeBridge.SET_AI_NPC_PACE, v / 100f);
        });
        addToggle("📊 محلّل الأداء الحي Profiler (FPS / ms / Draws / VRAM / CSM)", curDebugOverlay, on -> {
            curDebugOverlay = on;
            cb.onSettingChanged(NativeBridge.SET_DEBUG_OVERLAY, on ? 1f : 0f);
        });
        addToggle("حماية FPS التلقائية الاختيارية (تبدأ معطّلة للحفاظ على 4K)", curAutoFpsGuard, on -> {
            curAutoFpsGuard = on;
            cb.onSettingChanged(NativeBridge.SET_AUTO_FPS_GUARD, on ? 1f : 0f);
        });
        // ===== Phase 9 — new toggleable features (v15.8.0) =====
        addToggle("📳 اهتزاز الكاميرا عند الاصطدام (Camera Shake)", curCamShake, on -> {
            curCamShake = on;
            cb.onSettingChanged(NativeBridge.SET_CAM_SHAKE, on ? 1f : 0f);
        });
        addToggle("↕️ عكس محور النظر الرأسي (Invert Pitch)", curInvertPitch, on -> {
            curInvertPitch = on;
            cb.onSettingChanged(NativeBridge.SET_INVERT_PITCH, on ? 1f : 0f);
        });
        addToggle("🏎️ توسيع FOV مع السرعة (Speed FOV Boost)", curFovSpeedBoost, on -> {
            curFovSpeedBoost = on;
            cb.onSettingChanged(NativeBridge.SET_FOV_SPEED_BOOST, on ? 1f : 0f);
        });
        addToggle("🏃 الجري التلقائي أثناء الحركة (Auto Sprint)", curAutoSprint, on -> {
            curAutoSprint = on;
            cb.onSettingChanged(NativeBridge.SET_AUTO_SPRINT, on ? 1f : 0f);
        });
        addToggle("🔫 اهتزاز الكاميرا مع ارتداد السلاح (Recoil Cam)", curRecoilCam, on -> {
            curRecoilCam = on;
            cb.onSettingChanged(NativeBridge.SET_RECOIL_CAM, on ? 1f : 0f);
        });
        addToggle("🏍️ حركة الكاميرا عند الركوب/النزول (Mount Anim)", curMountAnim, on -> {
            curMountAnim = on;
            cb.onSettingChanged(NativeBridge.SET_MOUNT_ANIM, on ? 1f : 0f);
        });
        addToggle("🏁 عدّاد السرعة بالميل/ساعة (MPH بدل كم/س)", AlgiersHudOverlay.sSpeedMph, on -> {
            AlgiersHudOverlay.sSpeedMph = on;
            curSpeedMph = on;
        });
        addToggle("٠١٢٣ الأرقام العربية الهندية على الشاشة (Arabic-Indic numerals)", AlgiersHudOverlay.sArNumerals, on -> {
            AlgiersHudOverlay.sArNumerals = on;
            curArNumerals = on;
        });
        addToggle("📐 شبكة تكوين الصور (Photo Grid — rule of thirds)", AlgiersHudOverlay.sPhotoGrid, on -> {
            AlgiersHudOverlay.sPhotoGrid = on;
            curPhotoGrid = on;
        });
        addChoiceRow("🔎 مدى الرادار (Radar Zoom)", new String[]{"160م قريب", "240م افتراضي", "400م واسع"}, curMapZoom, idx -> {
            curMapZoom = idx;
            AlgiersHudOverlay.sMapZoomM = new int[]{160, 240, 400}[idx];
        });
    }

    private void buildAudioTab() {
        addSectionTitle("🕌  الصوت الواقعي ونظام احترام الأذان الكامل");

        TextView adhanNote = new TextView(getContext());
        adhanNote.setText("🕌  الحماية الدينية مفعّلة دائماً: عند رفع الأذان الجزائري الكامل، يتم كتم وإيقاف جميع الأصوات والميمز والأغاني وضوضاء الشارع والمنبهات تلقائياً وفوراً احتراماً للأذان، ويُخفض صوت المحرك تلقائياً.");
        adhanNote.setTextColor(0xFF9DF8C8);
        adhanNote.setTextSize(11.5f);
        adhanNote.setPadding((int)(12 * dp), (int)(9 * dp), (int)(12 * dp), (int)(9 * dp));
        GradientDrawable nbg = new GradientDrawable();
        nbg.setColor(0x88004426);
        nbg.setCornerRadius(12 * dp);
        nbg.setStroke((int)(1.2f * dp), 0xCC3AE892);
        adhanNote.setBackground(nbg);
        contentCol.addView(adhanNote, matchWrapLp(0, 0, 0, (int)(10 * dp)));

        LinearLayout aRow = new LinearLayout(getContext());
        aRow.setOrientation(LinearLayout.HORIZONTAL);
        Button adhanBtn = makeGlassPill(
                cb.isAdhanPlaying() ? "⏹  إيقاف الأذان مؤقتاً" : "🕌  استماع للأذان الجزائري الكامل الآن",
                0xCC007E42, 0xFFFACA16, Color.WHITE);
        adhanBtn.setOnClickListener(v -> { cb.onToggleAdhan(); rebuildTabContent(); });
        aRow.addView(adhanBtn, wrapLp(0, 0, (int)(8 * dp), 0));

        Button muteBtn = makeGlassPill(
                cb.isMuted() ? "🔊  إلغاء الكتم العام" : "🔇  كتم جميع الأصوات",
                0xAA263442, 0xAA88B8D8, Color.WHITE);
        muteBtn.setOnClickListener(v -> { cb.onToggleMute(); rebuildTabContent(); });
        aRow.addView(muteBtn);
        contentCol.addView(aRow, matchWrapLp(0, 0, 0, (int)(10 * dp)));

        addSlider("الصوت الرئيسي (Master)", 0, 100, curVolMaster, "%", v -> { curVolMaster = v; cb.onMasterVol(v / 100f); });
        addSlider("صوت الأذان الجزائري", 0, 100, curVolAdhan, "%", v -> { curVolAdhan = v; cb.onAdhanVol(v / 100f); });
        addSlider("أصوات المحركات و TMAX 560", 0, 100, curVolEng, "%", v -> { curVolEng = v; cb.onEngineVol(v / 100f); });
        addSlider("الأصوات البشرية والميمز", 0, 100, curVolVoice, "%", v -> { curVolVoice = v; cb.onVoiceVol(v / 100f); });
        addSlider("أجواء مدينة الجزائر والبحر", 0, 100, curVolAmb, "%", v -> { curVolAmb = v; cb.onAmbienceVol(v / 100f); });

        // v15.10.0: legendary — the whole city stops for the Adhan
        addToggle("🕌 إشراك المدينة عند الأذان — المرور يتوقف والمشاة يقفون احترامًا", curAdhanHold, on -> {
            curAdhanHold = on;
            cb.onSettingChanged(NativeBridge.SET_ADHAN_HOLD, on ? 1f : 0f);
        });
    }

    private void buildControlsTab() {
        addSectionTitle("🎮  التحكم وحساسية الكاميرا");
        addSlider("حساسية تدوير الكاميرا باللمس", 40, 220, curSens, "%", v -> {
            curSens = v;
            cb.onSettingChanged(NativeBridge.SET_CAM_SENS, v / 100f);
        });
        addToggle("تتبّع الكاميرا التلقائي خلف البطل/المركبة", curAutoCam, on -> {
            curAutoCam = on;
            cb.onSettingChanged(NativeBridge.SET_AUTO_CAM, on ? 1f : 0f);
        });

        TextView guide = new TextView(getContext());
        guide.setText(
                "• اسحب أي مكان فارغ على الشاشة لتدوير الكاميرا 360° بسلاسة.\n" +
                "• لدخول المسجد: اقترب من الباب المفتوح الأمامي وادخل سيراً على الأقدام (يُخفى السلاح تلقائياً احتراماً).\n" +
                "• لقيادة TMAX 560 أو أي سيارة: اقترب واضغط زر الركوب 🏍️ أو اختر من تبويب المرآب.\n" +
                "• لوحة المفاتيح (اختياري): WASD حركة · F ركوب · C تدخين · 1/2/3 أسلحة · H كلاكسون · T وقت · V مركبة.");
        guide.setTextColor(0xFFD6EAF8);
        guide.setTextSize(12f);
        guide.setLineSpacing(4 * dp, 1f);
        guide.setPadding((int)(12 * dp), (int)(10 * dp), (int)(12 * dp), (int)(10 * dp));
        GradientDrawable gbg = new GradientDrawable();
        gbg.setColor(0x660B2236);
        gbg.setCornerRadius(12 * dp);
        guide.setBackground(gbg);
        contentCol.addView(guide, matchWrapLp(0, (int)(8 * dp), 0, 0));
    }

    private void buildWorldTab() {
        addSectionTitle("🌍  الوقت، الطقس والانتقال السريع في ولاية الجزائر 16");
        addChoiceRow("وقت اليوم والإضاءة",
                new String[]{"☀️ ظهر", "🌅 غروب", "🌙 ليل", "🌄 فجر"},
                curTime, idx -> {
                    curTime = idx;
                    cb.onSettingChanged(NativeBridge.SET_TIME_PRESET, idx);
                });
        addChoiceRow("حالة الطقس المتوسطي",
                new String[]{"☀️ صافي", "🌫️ ضباب بحري", "☁️ غائم", "🌧️ ممطر", "🏜️ عاصفة رملية (شرقي)"},
                curWeather, idx -> {
                    curWeather = idx;
                    cb.onSettingChanged(NativeBridge.SET_WEATHER, idx);
                });

        addSectionTitle("🔥  حملة عصابات LAMA — 24 مهمة (صوت AI عربي + ترجمة مزدوجة)");
        LinearLayout mActRow = new LinearLayout(getContext());
        mActRow.setOrientation(LinearLayout.HORIZONTAL);
        Button skipBtn = makeGlassPill("⏭ تخطي الحوار الحالي", 0x99322608, 0xFFE8C050, 0xFFFFF0B8);
        skipBtn.setOnClickListener(v -> {
            cb.onSettingChanged(NativeBridge.SET_MISSION_SKIP_PARLEY, 1f);
            cb.onCloseSettings();
        });
        Button clearWBtn = makeGlassPill("🚓 تصفير نجوم المطاردة", 0x991A2240, 0xFF5CA8FF, Color.WHITE);
        clearWBtn.setOnClickListener(v -> {
            cb.onSettingChanged(NativeBridge.SET_CLEAR_WANTED, 1f);
            cb.onCloseSettings();
        });
        mActRow.addView(skipBtn, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        View gapW = new View(getContext());
        mActRow.addView(gapW, new LinearLayout.LayoutParams((int)(8 * dp), 1));
        mActRow.addView(clearWBtn, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        contentCol.addView(mActRow, matchWrapLp(0, 0, 0, (int)(8 * dp)));

        for (int mi = 0; mi < LAMA_MISSION_NAMES.length; mi++) {
            final int missionId = mi;
            Button mb = makeGlassPill("★  " + LAMA_MISSION_NAMES[mi],
                    0x881A140A, 0xAAD4AF47, 0xFFFFF2C6);
            mb.setGravity(Gravity.CENTER_VERTICAL | Gravity.START);
            mb.setOnClickListener(v -> {
                cb.onSettingChanged(NativeBridge.SET_MISSION_SELECT, missionId);
                cb.onCloseSettings();
            });
            contentCol.addView(mb, matchWrapLp(0, 0, 0, (int)(4 * dp)));
        }

        addSectionTitle("📍  GPS · انتقال فوري إلى 24 حيًا جزائريًا (تشمل الأحياء الضيقة)");
        for (int i = 0; i < TELEPORT_NAMES.length; i++) {
            final int ti = i;
            boolean isAlley = (i == 1 || i == 3 || i == 12 || i == 13);
            Button b = makeGlassPill(TELEPORT_NAMES[i],
                    isAlley ? 0xAA2D1F0C : 0x880D2030,
                    isAlley ? 0xFFE6B645 : 0x885AB2E0,
                    Color.WHITE);
            b.setGravity(Gravity.CENTER_VERTICAL | Gravity.START);
            b.setOnClickListener(v -> {
                cb.onSettingChanged(NativeBridge.SET_TELEPORT_SPOT, ti);
                cb.onCloseSettings();
            });
            contentCol.addView(b, matchWrapLp(0, 0, 0, (int)(5 * dp)));
        }

        // v15.10.0: Ramadan mode + wedding zaffa
        addToggle("🌙 وضع رمضان — نداء المغرب يُذاع والشوارع تتفاغر للإفطار", curRamadan, on -> {
            curRamadan = on;
            cb.onSettingChanged(NativeBridge.SET_RAMADAN, on ? 1f : 0f);
        });
        LinearLayout zaffaRow = new LinearLayout(getContext());
        zaffaRow.setOrientation(LinearLayout.HORIZONTAL);
        Button zaffaBtn = makeGlassPill("🎉 زفة عريس جزائرية — أطلق موكب العرس الآن", 0x993A2450, 0xFFFFC94A, 0xFFFFE9A8);
        zaffaBtn.setOnClickListener(v -> cb.onSettingChanged(NativeBridge.SET_ZAFFA, 1f));
        zaffaRow.addView(zaffaBtn, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        contentCol.addView(zaffaRow, matchWrapLp(0, 0, 0, (int)(8 * dp)));
    }

    private void buildGarageTab() {
        addSectionTitle("🐊  بدلات لاكوست (Lacoste) الأصلية للبطل");
        for (int i = 0; i < LACOSTE_NAMES.length; i++) {
            final int li = i;
            boolean sel = (li == curLacoste);
            Button b = makeGlassPill(LACOSTE_NAMES[i] + (sel ? "  ✓" : ""),
                    sel ? 0xCC008646 : 0x770C2336,
                    sel ? 0xFFFACA16 : 0x6658B88A,
                    Color.WHITE);
            b.setGravity(Gravity.CENTER_VERTICAL | Gravity.START);
            b.setOnClickListener(v -> {
                curLacoste = li;
                cb.onSettingChanged(NativeBridge.SET_LACOSTE_PRESET, li);
                rebuildTabContent();
            });
            contentCol.addView(b, matchWrapLp(0, 0, 0, (int)(5 * dp)));
        }

        addSectionTitle("🛒  متجر التطويرات (رصيدك: " + String.format(Locale.US, "%,d دج", cb.getCurrentDinar()) + ")");
        int tLv = cb.getTurboLevel();
        int mLv = cb.getTmaxTuneLevel();
        String turboLabel = tLv >= 3
                ? "⚡ تيربو السيارات (الحد الأقصى Lv.3 ✓)"
                : String.format(Locale.US, "⚡ شراء تيربو السيارات Lv.%d — %,d دج", tLv + 1, 2500 * (tLv + 1));
        Button bTurbo = makeGlassPill(turboLabel, tLv >= 3 ? 0xAA0C4A2A : 0xBB3A2B0A, 0xFFFACA16, Color.WHITE);
        bTurbo.setOnClickListener(v -> {
            cb.onSettingChanged(NativeBridge.SET_SHOP_BUY, 1f);
            postDelayed(this::rebuildTabContent, 160L);
        });
        contentCol.addView(bTurbo, matchWrapLp(0, 0, 0, (int)(5 * dp)));

        String tmaxLabel = mLv >= 3
                ? "🏍️ تعديل TMAX 560 الرياضي (الحد الأقصى Lv.3 ✓)"
                : String.format(Locale.US, "🏍️ شراء تعديل TMAX 560 Lv.%d — %,d دج", mLv + 1, 2000 * (mLv + 1));
        Button bTmax = makeGlassPill(tmaxLabel, mLv >= 3 ? 0xAA0C4A2A : 0xBB3A2B0A, 0xFFFACA16, Color.WHITE);
        bTmax.setOnClickListener(v -> {
            cb.onSettingChanged(NativeBridge.SET_SHOP_BUY, 2f);
            postDelayed(this::rebuildTabContent, 160L);
        });
        contentCol.addView(bTmax, matchWrapLp(0, 0, 0, (int)(5 * dp)));

        Button bLac = makeGlassPill("🐊 فتح حزمة أزياء لاكوست الكاملة — 1,500 دج", 0xBB103A2E, 0xFF5AF2A2, Color.WHITE);
        bLac.setOnClickListener(v -> {
            cb.onSettingChanged(NativeBridge.SET_SHOP_BUY, 3f);
            postDelayed(this::rebuildTabContent, 160L);
        });
        contentCol.addView(bLac, matchWrapLp(0, 0, 0, (int)(10 * dp)));

        addSectionTitle("🏎️  المرآب الكامل — TMAX 560 + 22 سيارة حقيقية + 3 دراجات");
        for (int i = 0; i < GARAGE_NAMES.length; i++) {
            final int vi = i;
            boolean sel = (vi == curGarageVeh);
            Button b = makeGlassPill(GARAGE_NAMES[i] + (sel ? "  ✓" : ""),
                    sel ? 0xCC0A5F9E : (i == 0 ? 0x99243448 : 0x770C2032),
                    sel ? 0xFFFACA16 : 0x667CB8DC,
                    Color.WHITE);
            b.setGravity(Gravity.CENTER_VERTICAL | Gravity.START);
            b.setOnClickListener(v -> {
                curGarageVeh = vi;
                cb.onSettingChanged(NativeBridge.SET_GARAGE_VEHICLE, vi);
                cb.onCloseSettings();
            });
            contentCol.addView(b, matchWrapLp(0, 0, 0, (int)(5 * dp)));
        }
    }

    private void buildSystemTab() {
        addSectionTitle("⚙️  اللغة والتشخيص");
        addChoiceRow("لغة الواجهة (Language)",
                new String[]{"العربية (DZ)", "Français", "English"},
                langMode, idx -> langMode = idx);

        diagText = new TextView(getContext());
        diagText.setTextColor(0xFF7CF8B8);
        diagText.setTextSize(12f);
        diagText.setTypeface(Typeface.MONOSPACE);
        diagText.setPadding((int)(12 * dp), (int)(10 * dp), (int)(12 * dp), (int)(10 * dp));
        GradientDrawable dbg = new GradientDrawable();
        dbg.setColor(0x88041A24);
        dbg.setCornerRadius(12 * dp);
        dbg.setStroke((int)(1 * dp), 0x8838E290);
        diagText.setBackground(dbg);
        contentCol.addView(diagText, matchWrapLp(0, (int)(6 * dp), 0, (int)(10 * dp)));
        refreshDiagnostics();

        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);

        Button reset = makeGlassPill("↺  استعادة الإعدادات الافتراضية", 0x99582626, 0xFFFF9898, Color.WHITE);
        reset.setOnClickListener(v -> {
            curQuality = 2; curDrawDist = 250; curShadow = 1536; curFov = 56;
            curExposure = 100; curVibrance = 100; curSens = 100;
            curTraffic = 29; curNpcs = 220; curTime = 0; curWeather = 0; curQuality = 3; curDrawDist = 380; curShadow = 2048;
            curWaterUltra = true; curExtHumans = true; curAutoCam = true;
            curCamShake = true; curInvertPitch = false; curFovSpeedBoost = true;
            curAutoSprint = false; curRecoilCam = true; curMountAnim = true;
            curSpeedMph = false; curArNumerals = false; curPhotoGrid = false; curMapZoom = 1;
            AlgiersHudOverlay.sSpeedMph = false; AlgiersHudOverlay.sArNumerals = false;
            AlgiersHudOverlay.sPhotoGrid = false; AlgiersHudOverlay.sMapZoomM = 240;
            cb.onSettingChanged(NativeBridge.SET_CAM_SHAKE, 1f);
            cb.onSettingChanged(NativeBridge.SET_INVERT_PITCH, 0f);
            cb.onSettingChanged(NativeBridge.SET_FOV_SPEED_BOOST, 1f);
            cb.onSettingChanged(NativeBridge.SET_AUTO_SPRINT, 0f);
            cb.onSettingChanged(NativeBridge.SET_RECOIL_CAM, 1f);
            cb.onSettingChanged(NativeBridge.SET_MOUNT_ANIM, 1f);
            curDebugOverlay = false; curAutoFpsGuard = false; curTrafficPace = 100; curNpcPace = 100;
            cb.onQualityPresetChanged(3);
            cb.onSettingChanged(NativeBridge.SET_FOV_DEG, 56);
            cb.onSettingChanged(NativeBridge.SET_EXPOSURE, 1f);
            cb.onSettingChanged(NativeBridge.SET_VIBRANCE, 1f);
            cb.onSettingChanged(NativeBridge.SET_CAM_SENS, 1f);
            cb.onSettingChanged(NativeBridge.SET_WEATHER, 0);
            cb.onSettingChanged(NativeBridge.SET_TIME_PRESET, 0);
            rebuildTabContent();
        });
        row.addView(reset);
        contentCol.addView(row);

        Button saveBtn = makeGlassPill("💾  حفظ التقدم الآن", 0xBB006E3A, 0xFF66FFB2, Color.WHITE);
        saveBtn.setOnClickListener(v -> cb.onSaveProgressNow());
        contentCol.addView(saveBtn, matchWrapLp(0, 0, 0, (int)(10 * dp)));

        addSectionTitle("🤖  دردشة الهاتف بالدارجة (تعمل محليًا 100% بدون إنترنت)");
        TextView aiNote = new TextView(getContext());
        aiNote.setText("اللعبة تعمل بالكامل بدون إنترنت ولا تحتوي على أي مفتاح API مدمج. يمكنك اختياريًا إدخال مفتاح Groq الخاص بك (يُحفظ محليًا على جهازك فقط):");
        aiNote.setTextColor(0xFFC8E0F0);
        aiNote.setTextSize(10.8f);
        contentCol.addView(aiNote, matchWrapLp(0, 0, 0, (int)(5 * dp)));

        LinearLayout aiRow = new LinearLayout(getContext());
        aiRow.setOrientation(LinearLayout.HORIZONTAL);
        aiRow.setGravity(Gravity.CENTER_VERTICAL);
        EditText keyInput = new EditText(getContext());
        keyInput.setHint("اختياري: أدخل مفتاحك الشخصي هنا أو اتركه فارغًا");
        keyInput.setHintTextColor(0x889AB4C8);
        keyInput.setTextColor(Color.WHITE);
        keyInput.setTextSize(11f);
        keyInput.setSingleLine(true);
        keyInput.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
        keyInput.setText(cb.getOptionalAiKey());
        keyInput.setPadding((int)(10 * dp), (int)(7 * dp), (int)(10 * dp), (int)(7 * dp));
        GradientDrawable kbg = new GradientDrawable();
        kbg.setColor(0x88081B2C);
        kbg.setCornerRadius(10 * dp);
        kbg.setStroke((int)(1 * dp), 0x88D4AF47);
        keyInput.setBackground(kbg);
        aiRow.addView(keyInput, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        Button saveKey = makeGlassPill("حفظ", 0xCC124C34, 0xFFFACA16, Color.WHITE);
        saveKey.setOnClickListener(v -> cb.onSaveOptionalAiKey(keyInput.getText().toString()));
        aiRow.addView(saveKey, wrapLp((int)(6 * dp), 0, 0, 0));
        contentCol.addView(aiRow, matchWrapLp(0, 0, 0, (int)(12 * dp)));

        // ---- DZAIR-SHIELD v14.0.0: Live 12-Layer Security & Anti-Cheat Fortress Dashboard ----
        addSectionTitle("🛡️  مركز الحماية الضخم — DZAIR-SHIELD v14.0 (12 طبقة)");
        shieldDiagText = new TextView(getContext());
        shieldDiagText.setTextColor(0xFF9DFCD0);
        shieldDiagText.setTextSize(10.8f);
        shieldDiagText.setTypeface(Typeface.MONOSPACE);
        shieldDiagText.setPadding((int)(12 * dp), (int)(10 * dp), (int)(12 * dp), (int)(10 * dp));
        GradientDrawable sbg = new GradientDrawable();
        sbg.setColor(0x99041820);
        sbg.setCornerRadius(12 * dp);
        sbg.setStroke((int)(1.3f * dp), 0xCC2BE08E);
        shieldDiagText.setBackground(sbg);
        contentCol.addView(shieldDiagText, matchWrapLp(0, (int)(2 * dp), 0, (int)(6 * dp)));

        TextView modList = new TextView(getContext());
        modList.setText(
                "✓ خزنة RAM مشفّرة بمفاتيح دوّارة + مصائد Honeypot (ضد GameGuardian)\n" +
                "✓ سجل اقتصاد متسلسل SHA-256 + حفظ مشفّر ChaCha20/HMAC-SHA256 ضد الرجوع\n" +
                "✓ فحص Raw-Syscall ضد أدوات الحقن والسكريبتات والمصحّح + ELF .text SHA-256\n" +
                "✓ حارس الساعات الثلاث (MONOTONIC_RAW / BOOTTIME) ضد Speedhack\n" +
                "✓ منع الانتقال الوهمي/الطيران/الذخيرة اللانهائية/إطلاق النار السريع/تجميد الصحة\n" +
                "✓ تحقق SHA-256 + HMAC للملفات والأصول + تثبيت شهادة التوقيع + R8 + Full RELRO\n" +
                "✓ فلتر الماكرو والنقر التلقائي + تشفير Keystore AES-256-GCM + HTTPS فقط");
        modList.setTextColor(0xFFC2E6D6);
        modList.setTextSize(10.2f);
        modList.setPadding((int)(4 * dp), (int)(2 * dp), (int)(4 * dp), (int)(6 * dp));
        contentCol.addView(modList, matchWrapLp(0, 0, 0, (int)(6 * dp)));

        LinearLayout sBtnRow = new LinearLayout(getContext());
        sBtnRow.setOrientation(LinearLayout.HORIZONTAL);
        Button bDeep = makeGlassPill("🔍 فحص أمني عميق الآن", 0xCC0A5238, 0xFF5AF2A2, Color.WHITE);
        bDeep.setOnClickListener(v -> {
            bDeep.setText("⏳ جارٍ الفحص...");
            bDeep.setEnabled(false);
            cb.onRunDeepSecurityScan(() -> post(() -> {
                bDeep.setText("🔍 فحص أمني عميق الآن");
                bDeep.setEnabled(true);
                refreshDiagnostics();
            }));
        });
        sBtnRow.addView(bDeep, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        Button bAtt = makeGlassPill("📜 شهادة التحقق الموقّعة", 0xBB0D3558, 0xFF7CD4FF, Color.WHITE);
        bAtt.setOnClickListener(v -> {
            String json = cb.getSecurityAttestationJson();
            new AlertDialog.Builder(getContext())
                    .setTitle("🛡️ شهادة التحقق — DZAIR-SHIELD v14.0")
                    .setMessage(json != null && !json.isEmpty() ? json : "غير متاحة")
                    .setPositiveButton("إغلاق", null)
                    .show();
        });
        LinearLayout.LayoutParams aLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        aLp.setMargins((int)(6 * dp), 0, 0, 0);
        sBtnRow.addView(bAtt, aLp);
        contentCol.addView(sBtnRow, matchWrapLp(0, 0, 0, (int)(6 * dp)));

        // Phase 0 — Share log: exports crash reports + last 20 warnings + logcat tail
        // through the normal Android share sheet (owner can send it from any device).
        Button bShareLog = makeGlassPill("📤 مشاركة سجل الأعطال والتشخيص",
                0xBB2A2140, 0xFFC792EA, Color.WHITE);
        bShareLog.setOnClickListener(v -> CrashLog.share(getContext()));
        contentCol.addView(bShareLog, matchWrapLp(0, 0, 0, (int)(6 * dp)));

        addToggle("🔒 منع تصوير وتسجيل الشاشة (FLAG_SECURE)",
                cb.isScreenSecureEnabled(),
                on -> cb.onToggleScreenSecure(on));

        refreshDiagnostics();

        TextView credits = new TextView(getContext());
        credits.setText("\nALGER HOMTI · الجزائر حومتي 16 (v15.2.0 MISSION PHASE 0+1 · صفر انتهاكات + DZAIR-SHIELD)\nمحرك أصلي نقي C++20 NDK + OpenGL ES 3.0 · شيدرات PBR محسّنة (تفاصيل دقيقة للطينة والإسفلت، ظل أوراق النخيل، التحام أرضي SSAO، HDR Bloom و ACES) · فيزياء وتصادمات معزّزة 60Hz+ لمنع السقوط تحت الأرض والتصاق الزوايا وحماية الكاميرا من اختراق الجدران · تحسين ذكي لهواتف 4GB RAM (تقليص استهلاك الذاكرة ~65% عبر تجميع خامات مكيّف ومؤقت رفع موحّد) · أيقونة حديثة ومقدمة GTA سينمائية 60FPS ولوبي تكتيكي عصري · نظام حماية DZAIR-SHIELD (12 طبقة) · جامع الجزائر الأعظم مفتوح + 19 مصلّيًا + أذان تلقائي · 3 مراكز شرطة DGSN 1548 · 92 منزلاً جزائرياً + 12 طفلاً يلعبون · 100 مجسم GLB · 41 مركبة بصور استوديو · 60 صوت ذكاء اصطناعي جزائري نقي.");
        credits.setTextColor(0xFFAECAE0);
        credits.setTextSize(11f);
        contentCol.addView(credits);
    }

    private void addSectionTitle(String text) {
        TextView tv = new TextView(getContext());
        tv.setText(text);
        tv.setTextColor(0xFFFACA16);
        tv.setTextSize(13.5f);
        tv.setTypeface(AppFonts.bold());
        tv.setPadding(0, (int)(6 * dp), 0, (int)(8 * dp));
        contentCol.addView(tv);
    }

    private interface IntConsumer { void accept(int v); }
    private interface BoolConsumer { void accept(boolean v); }

    private void addChoiceRow(String label, String[] opts, int activeIdx, IntConsumer onPick) {
        LinearLayout box = new LinearLayout(getContext());
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding((int)(10 * dp), (int)(7 * dp), (int)(10 * dp), (int)(7 * dp));
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(0x550B2338);
        bg.setCornerRadius(12 * dp);
        box.setBackground(bg);

        TextView lb = new TextView(getContext());
        lb.setText(label);
        lb.setTextColor(0xFFE6F4FD);
        lb.setTextSize(12f);
        lb.setTypeface(AppFonts.bold());
        box.addView(lb, matchWrapLp(0, 0, 0, (int)(5 * dp)));

        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        Button[] btns = new Button[opts.length];
        for (int i = 0; i < opts.length; i++) {
            final int ii = i;
            Button b = makeGlassPill(opts[i],
                    i == activeIdx ? 0xCC008848 : 0x770C2032,
                    i == activeIdx ? 0xFFFACA16 : 0x557AAED0,
                    Color.WHITE);
            b.setTextSize(11f);
            b.setPadding((int)(8 * dp), (int)(5 * dp), (int)(8 * dp), (int)(5 * dp));
            btns[i] = b;
            b.setOnClickListener(v -> {
                for (int k = 0; k < btns.length; k++) {
                    GradientDrawable d = (GradientDrawable) btns[k].getBackground();
                    d.setColor(k == ii ? 0xCC008848 : 0x770C2032);
                    d.setStroke((int)((k == ii ? 1.5f : 1f) * dp), k == ii ? 0xFFFACA16 : 0x557AAED0);
                }
                onPick.accept(ii);
            });
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, (int)(34 * dp), 1f);
            lp.setMargins((int)(3 * dp), 0, (int)(3 * dp), 0);
            row.addView(b, lp);
        }
        box.addView(row);
        contentCol.addView(box, matchWrapLp(0, 0, 0, (int)(7 * dp)));
    }

    private void addSlider(String label, int min, int max, int cur, String unit, IntConsumer onChange) {
        LinearLayout box = new LinearLayout(getContext());
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding((int)(10 * dp), (int)(6 * dp), (int)(10 * dp), (int)(6 * dp));
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(0x550B2338);
        bg.setCornerRadius(12 * dp);
        box.setBackground(bg);

        LinearLayout top = new LinearLayout(getContext());
        top.setOrientation(LinearLayout.HORIZONTAL);
        TextView lb = new TextView(getContext());
        lb.setText(label);
        lb.setTextColor(0xFFE6F4FD);
        lb.setTextSize(11.8f);
        top.addView(lb, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView valTv = new TextView(getContext());
        valTv.setText(cur + unit);
        valTv.setTextColor(0xFFFACA16);
        valTv.setTextSize(11.8f);
        valTv.setTypeface(AppFonts.bold());
        top.addView(valTv);
        box.addView(top);

        SeekBar sb = new SeekBar(getContext());
        sb.setMax(Math.max(1, max - min));
        sb.setProgress(Math.max(0, Math.min(max - min, cur - min)));
        sb.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar s, int p, boolean fromUser) {
                int v = min + p;
                valTv.setText(v + unit);
                if (fromUser) onChange.accept(v);
            }
            @Override public void onStartTrackingTouch(SeekBar s) {}
            @Override public void onStopTrackingTouch(SeekBar s) {}
        });
        box.addView(sb);
        contentCol.addView(box, matchWrapLp(0, 0, 0, (int)(6 * dp)));
    }

    private void addToggle(String label, boolean checked, BoolConsumer onToggle) {
        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding((int)(10 * dp), (int)(7 * dp), (int)(10 * dp), (int)(7 * dp));
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(0x550B2338);
        bg.setCornerRadius(12 * dp);
        row.setBackground(bg);

        TextView lb = new TextView(getContext());
        lb.setText(label);
        lb.setTextColor(0xFFE6F4FD);
        lb.setTextSize(11.8f);
        row.addView(lb, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        Switch sw = new Switch(getContext());
        sw.setChecked(checked);
        sw.setOnCheckedChangeListener((b, isChecked) -> onToggle.accept(isChecked));
        row.addView(sw);
        contentCol.addView(row, matchWrapLp(0, 0, 0, (int)(6 * dp)));
    }

    private Button makeGlassPill(String text, int fill, int stroke, int textCol) {
        Button b = new Button(getContext());
        b.setText(text);
        b.setAllCaps(false);
        b.setTextColor(textCol);
        b.setTextSize(12f);
        b.setTypeface(AppFonts.bold());
        b.setPadding((int)(14 * dp), (int)(7 * dp), (int)(14 * dp), (int)(7 * dp));
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(12 * dp);
        d.setStroke((int)(1.2f * dp), stroke);
        b.setBackground(d);
        return b;
    }

    private LinearLayout.LayoutParams wrapLp(int l, int t, int r, int b) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.setMargins(l, t, r, b);
        return lp;
    }

    private LinearLayout.LayoutParams matchWrapLp(int l, int t, int r, int b) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.setMargins(l, t, r, b);
        return lp;
    }
}
