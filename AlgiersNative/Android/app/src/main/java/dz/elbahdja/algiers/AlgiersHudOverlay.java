package dz.elbahdja.algiers;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.util.SparseArray;
import android.view.MotionEvent;
import android.view.View;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * AAA-style 60 FPS Native Android Canvas RTL Arabic HUD & Multi-Touch Controller.
 * Supports simultaneous thumbstick/steering + action buttons + free camera orbit drag.
 */
public final class AlgiersHudOverlay extends View {

    public interface HudActionListener {
        void onOpenMemeDrawer();
        void onQuickMeme();
        void onToggleMute();
        void onOpenSettings();
        void onTogglePhoneCall();
        void onOpenHanoutOmar();
        void onOpenVehicleShowroom();
        void onOpenWeaponArmory();
        void onOpenWorldMap();
    }

    private static final String[] MISSION_TITLES_AR = {
        "اجمع 4000 دج",
        "لقاء زنقة أولاد جون موفي",
        "حقيبة بلكور السرية",
        "تحصيل الأتاوة · كليما دو فرانس",
        "سباق TMAX · كورنيش الخليج",
        "قمة القصبة العليا الضيقة",
        "شحنة ميناء الصابلات الليلية",
        "كمين سوق الحراش",
        "توصيل سريع · ديدوش مراد",
        "صفقة مقهى البهجة الشعبي",
        "إنقاذ الرفيق · حسين داي",
        "فك الحصار · رويسو العناصر",
        "مطاردة شارع تيليملي",
        "تهريب قطع غيار · بئر مراد رايس",
        "مفاوضات بئر خادم",
        "سرقة السيارة الفاخرة · حيدرة",
        "كمين مرصد بوزريعة",
        "تطهير حي الشراقة",
        "قافلة أولاد فايت",
        "جولة الحامة الخاطفة",
        "عاصفة باب الوادي",
        "عملية المدنية · القبة",
        "كسر مطاردة DGSN الكبرى",
        "السطو الأخير · ملك العاصمة 16"
    };

    private static final String[] DISTRICT_NAMES_AR = {
        "رياض الفتح · مقام الشهيد",
        "أعالي المدنية",
        "غابة الأقواس",
        "بلوزداد · بلكور",
        "حديقة التجارب · الحامة",
        "القصبة السفلى والأزقة",
        "ميناء وخليج الجزائر",
        "باب الوادي · ساحة الكتاني",
        "ديدوش مراد · البريد المركزي",
        "حيدرة · الأبيار",
        "بن عكنون · الطريق السريع",
        "الصابلات · كورنيش العاصمة",
        "زنقة أولاد جون موفي (حي ضيق)",
        "كليما دو فرانس (200 عمود)",
        "القصبة العليا الضيقة",
        "الحراش · السوق الكبير",
        "حسين داي · الشارع الرئيسي",
        "رويسو · العناصر",
        "شارع تيليملي البانورامي",
        "بئر مراد رايس · المحول",
        "بئر خادم الجنوبي",
        "بوزريعة · مرتفعات المرصد",
        "الشراقة · الحي التجاري",
        "أولاد فايت"
    };

    private static final String[] MISSION_TITLES_FR = {
        "Ramasse 4 000 DA", "Rendez-vous à Ouled Djoune", "Sac secret de Belouizdad",
        "Protection · Climat de France", "Course TMAX · Corniche", "Ruelles de la Casbah haute",
        "Cargo nocturne des Sablettes", "Embuscade au marché d’El Harrach", "Livraison · Didouche Mourad",
        "Deal au café El Bahdja", "Sauver l’ami · Hussein Dey", "Briser le blocus · Ruisseau",
        "Poursuite à Tlemly", "Pièces auto · Bir Mourad Raïs", "Négociations à Bir Khadem",
        "Voiture de luxe · Hydra", "Embuscade à Bouzaréah", "Sécuriser Chéraga",
        "Convoi d’Ouled Fayet", "Virée à El Hamma", "Tempête à Bab El Oued",
        "Opération El Madania · Kouba", "Échapper à la DGSN", "Dernier braquage · Roi d’Alger"
    };
    private static final String[] MISSION_TITLES_EN = {
        "Collect 4,000 DZD", "Meet at Ouled Djoune", "Belouizdad secret bag",
        "Protection · Climat de France", "TMAX Bay race", "Upper Casbah alleys",
        "Sablettes night cargo", "El Harrach market ambush", "Didouche Mourad delivery",
        "El Bahdja cafe deal", "Rescue · Hussein Dey", "Break the Ruisseau blockade",
        "Tlemly street chase", "Parts run · Bir Mourad Rais", "Bir Khadem negotiations",
        "Luxury car · Hydra", "Bouzaréah lookout ambush", "Secure Chéraga",
        "Ouled Fayet convoy", "El Hamma quick tour", "Bab El Oued storm",
        "El Madania · Kouba operation", "Break the DGSN pursuit", "Final heist · King of Algiers"
    };
    private static final String[] DISTRICT_NAMES_FR = {
        "Riadh El Feth · Maqam", "Hauts d’El Madania", "Bois des Arcades", "Belouizdad · Belcourt",
        "Jardin d’Essai · El Hamma", "Basse Casbah et ruelles", "Port et baie d’Alger",
        "Bab El Oued · Place des Martyrs", "Didouche Mourad · Grande Poste", "Hydra · El Biar",
        "Ben Aknoun · Autoroute", "Sablettes · Corniche", "Ouled Djoune · ruelles",
        "Climat de France · arcades", "Haute Casbah", "El Harrach · Grand marché",
        "Hussein Dey · avenue", "Ruisseau · Les Fusillés", "Tlemly panoramique",
        "Bir Mourad Raïs · échangeur", "Bir Khadem sud", "Bouzaréah · Observatoire",
        "Chéraga · quartier commerçant", "Ouled Fayet"
    };
    private static final String[] DISTRICT_NAMES_EN = {
        "Riadh El Feth · Martyrs’ Memorial", "Upper El Madania", "Bois des Arcades", "Belouizdad · Belcourt",
        "Test Garden · El Hamma", "Lower Casbah lanes", "Algiers Port & Bay", "Bab El Oued · Ketchaoua",
        "Didouche Mourad · Central Post", "Hydra · El Biar", "Ben Aknoun · Highway", "Sablettes · Seafront",
        "Ouled Djoune narrow streets", "Climat de France arcades", "Upper Casbah", "El Harrach market",
        "Hussein Dey main street", "Ruisseau · Les Fusillés", "Tlemly panorama", "Bir Mourad Rais interchange",
        "Bir Khadem South", "Bouzaréah Observatory", "Chéraga commercial district", "Ouled Fayet"
    };

    private static final String[] TIME_LABELS = {"☀️ ظهر", "🌅 غروب", "🌙 ليل", "🌄 فجر"};
    private static final String[] TIME_LABELS_FR = {"☀️ Midi", "🌅 Coucher", "🌙 Nuit", "🌄 Aube"};
    private static final String[] TIME_LABELS_EN = {"☀️ Noon", "🌅 Sunset", "🌙 Night", "🌄 Dawn"};
    private static final String FATAKA_LABEL = "فاتاكا"; // v20.0.0: single quality mode (all lower tiers deleted)
    private static final String[] CAM_LABELS  = {"📷 متابعة", "📷 قريبة", "📷 مقصورة", "📷 سينما"};
    private static final String[] CAM_LABELS_FR = {"📷 Suivi", "📷 Proche", "📷 Habitacle", "📷 Cinéma"};
    private static final String[] CAM_LABELS_EN = {"📷 Follow", "📷 Close", "📷 Cabin", "📷 Cinema"};

    private static final class TouchBtn {
        final String id;
        final String label;
        final String sub;
        final RectF rect = new RectF();
        final boolean round;
        final int fillColor;
        final int strokeColor;
        final boolean holdable;
        boolean pressed = false;

        TouchBtn(String id, String label, String sub, boolean round, int fill, int stroke, boolean holdable) {
            this.id = id;
            this.label = label;
            this.sub = sub;
            this.round = round;
            this.fillColor = fill;
            this.strokeColor = stroke;
            this.holdable = holdable;
        }
    }

    private final HudActionListener hudListener;
    private final float dp;

    // Thread-safe telemetry snapshot mirrored from C++20 GL thread -> read on Android UI thread
    private final Object telLock = new Object();
    private final float[] sharedTel = new float[NativeBridge.HUD_TELEMETRY_SIZE];
    private final float[] tel = new float[NativeBridge.HUD_TELEMETRY_SIZE];
    private String sharedPlate = "الجزائر 16";
    private String sharedVehName = "على الأقدام · Lacoste";
    private boolean sharedMuted = false;
    private String plateStr = "الجزائر 16";
    private String vehNameAr = "على الأقدام · Lacoste";
    private boolean audioMuted = false;
    private boolean customWaypointEnabled = false;
    private float customWaypointX, customWaypointZ;
    private volatile int languageMode = GameLanguage.ARABIC_DZ;

    // Subtitle banner state
    private volatile String subAr = "";
    private volatile String subLat = "";
    private volatile boolean subIsMeme = false;
    private volatile long subExpireMs = 0L;

    // Multi-touch state
    private int joyPointerId = -1;
    private float joyBaseX, joyBaseY, joyCurX, joyCurY, joyRadius;
    private int camPointerId = -1;
    private float camLastX, camLastY;
    private final SparseArray<TouchBtn> activeBtnPointers = new SparseArray<>();
    private final List<TouchBtn> buttons = new ArrayList<>();
    private int lastLayoutMode = -1;

    // Reusable Paints (zero per-frame allocations!)
    private final Paint pFill = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pStroke = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pText = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pSub = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF tmpRect = new RectF();
    private final Path tmpPath = new Path();

    public AlgiersHudOverlay(Context context, HudActionListener listener) {
        super(context);
        this.hudListener = listener;
        this.dp = context.getResources().getDisplayMetrics().density;
        setClickable(true);
        setFocusable(false);

        pStroke.setStyle(Paint.Style.STROKE);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        pSub.setTextAlign(Paint.Align.CENTER);
    }

    public void setLanguageMode(int mode) {
        languageMode = Math.max(GameLanguage.ARABIC_DZ, Math.min(GameLanguage.ENGLISH, mode));
        postInvalidateOnAnimation();
    }

    public void setCustomWaypoint(float x, float z, boolean enabled) {
        customWaypointX = x;
        customWaypointZ = z;
        customWaypointEnabled = enabled;
        postInvalidateOnAnimation();
    }

    public void updateTelemetry(float[] snapshot, String plate, String vehName, boolean muted) {
        synchronized (telLock) {
            System.arraycopy(snapshot, 0, sharedTel, 0, Math.min(snapshot.length, sharedTel.length));
            if (plate != null) this.sharedPlate = plate;
            if (vehName != null) this.sharedVehName = vehName;
            this.sharedMuted = muted;
        }
        postInvalidateOnAnimation();
    }

    public void showSubtitle(String ar, String lat, boolean isMeme, long durationMs) {
        this.subAr = ar;
        this.subLat = lat;
        this.subIsMeme = isMeme;
        this.subExpireMs = SystemClock.uptimeMillis() + durationMs;
        postInvalidateOnAnimation();
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        rebuildButtons(w, h, computeHudContextKey());
    }

    /** Strict 6-mode context-aware HUD key (prevents lingering or overlapping buttons across transitions). */
    private int computeHudContextKey() {
        int m = Math.round(tel[8]);
        if (m == 1) return 10; // TMAX 560 driving
        if (m == 2) return 20; // Car driving
        boolean inMosque = (tel.length > 96 && tel[96] > 0.5f);
        boolean praying  = (inMosque && tel.length > 116 && Math.round(tel[116]) >= 1);
        if (praying) return 4; // Active step-by-step Salat (clean serene view!)
        if (inMosque) return 3; // Inside mosque w/ auto-Qamis (zero weapons/combat/smoke!)
        boolean inCafe   = (tel.length > 110 && tel[110] > 0.5f);
        boolean sitting  = (tel.length > 111 && tel[111] > 0.5f);
        if (inCafe && sitting) return 6; // Seated inside Grand Chaabi Cafe
        if (inCafe) return 5;            // Walking inside Grand Chaabi Cafe
        boolean inClinic = (tel.length > 210 && tel[208] > 1.5f && tel[210] > 0.5f); // v20.2.0 BEK Polyclinique
        if (inClinic) return 7;          // Walking inside Polyclinique Municipale Bordj El Kiffan
        return 0;                        // Outdoors on foot
    }

    private void rebuildButtons(int w, int h, int ctxKey) {
        lastLayoutMode = ctxKey;
        buttons.clear();
        activeBtnPointers.clear();

        // Active Prayer Mode (ctxKey == 4): HIDE ALL gameplay HUD controls so Salat guidance panel has zero clutter!
        if (ctxKey == 4) {
            NativeBridge.nativeSetMoveStick(0f, 0f);
            NativeBridge.nativeSetHoldFlags(false, false, false, false);
            return;
        }

        float pad = 12f * dp;
        float topY = 12f * dp;
        float pillH = 34f * dp;
        float gap = 5.5f * dp;

        // Top-right quick utility glass bar (strictly adapted to current context!)
        float rx = w - pad;
        addPill("settings", "⚙️", "", rx - 38f * dp, topY, 38f * dp, pillH, 0xCC006B38, 0xFFFACA16, false); rx -= 38f * dp + gap;
        addPill("mute",   audioMuted ? "🔇" : "🔊", "", rx - 36f * dp, topY, 36f * dp, pillH, 0x990A1622, 0xCC7FB8DA, false); rx -= 36f * dp + gap;
        if (ctxKey != 3) {
            // Respectful sanctuary: hide meme pill inside mosques
            addPill("meme", "😂 ميم", "", rx - 56f * dp, topY, 56f * dp, pillH, 0xBB8A4F00, 0xFFF5BE16, false); rx -= 56f * dp + gap;
        }
        addPill("time",   TIME_LABELS[Math.max(0, Math.round(tel[21])) % 4], "", rx - 58f * dp, topY, 58f * dp, pillH, 0x990A1D33, 0xCC58B8FF, false); rx -= 58f * dp + gap;
        addPill("dist",   "📍 حي", "", rx - 50f * dp, topY, 50f * dp, pillH, 0x990A2E24, 0xCC3AE892, false); rx -= 50f * dp + gap;
        if (ctxKey == 0 || ctxKey == 10 || ctxKey == 20) {
            addPill("swapv", "🚘 سيارات", "", rx - 62f * dp, topY, 62f * dp, pillH, 0xCC0D3256, 0xFF3CE0FF, false); rx -= 62f * dp + gap;
        }
        if (ctxKey == 0) {
            addPill("armory", "🔫 أسلحة", "", rx - 60f * dp, topY, 60f * dp, pillH, 0xCC4A141C, 0xFFFF7B7B, false); rx -= 60f * dp + gap;
        }
        if (ctxKey == 0 || ctxKey == 5) {
            addPill("lacoste", "🐊 بدلة", "", rx - 56f * dp, topY, 56f * dp, pillH, 0x99004A28, 0xCC18DC72, false);
        } else if (ctxKey == 10 || ctxKey == 20) {
            int camM = Math.max(0, Math.min(3, Math.round(tel.length > 109 ? tel[109] : 0)));
            addPill("cam", CAM_LABELS[camM], "", rx - 62f * dp, topY, 62f * dp, pillH, 0x99102A42, 0xCC74D4FF, false);
        }

        joyRadius = 56f * dp;
        joyBaseX = pad + 78f * dp;
        joyBaseY = h - pad - 76f * dp;
        joyCurX = joyBaseX;
        joyCurY = joyBaseY;

        if (ctxKey == 0) {
            // === OUTDOORS ON-FOOT ACTION CLUSTER ===
            float bigR = 34f * dp;
            float medR = 25f * dp;
            float bx = w - pad - bigR - 10f * dp;
            float by = h - pad - bigR - 12f * dp;

            addCircle("attack", "⚔️", "هجوم",  bx, by, bigR, 0xBBD11E28, 0xFFFF888E, true);
            addCircle("smoke",  "🚬", "دخان",  bx - 80f * dp, by + 6f * dp, medR, 0xAA243242, 0xFFFFAE42, false);
            addCircle("sprint", "⚡", "جري",   bx - 64f * dp, by - 56f * dp, medR, 0xAA0C3A52, 0xFF56D2FF, true);
            addCircle("jump",   "⬆", "قفز",   bx + 2f * dp,  by - 76f * dp, medR, 0xAA0E4A36, 0xFF42F09B, true);
            addCircle("cover",  "🛡️", "اختباء", bx - 134f * dp, by + 26f * dp, 23f * dp, 0xAA103A2E, 0xFF3EF29C, false);
            addCircle("reload", "↻", "تعبئة", bx - 130f * dp, by - 24f * dp, 22f * dp, 0xAA1E2B3A, 0xFFF5BE16, false);
            addCircle("aim",    "🎯", "تصويب", bx - 120f * dp, by - 78f * dp, 22f * dp, 0xAA1E2B3A, 0xFFFF6666, true);
            addCircle("greet",  "👋", "سلام",  w - pad - 24f * dp, topY + pillH + 34f * dp, 22f * dp, 0x99005832, 0xFF4CF09C, false);
            addCircle("phone",  "📱", "هاتف",  w - pad - 24f * dp, topY + pillH + 86f * dp, 22f * dp, 0xB81E1A12, 0xFFD9B252, false);
            addCircle("mount",  "🏍️", "ركوب",  bx - 64f * dp, by - 122f * dp, 26f * dp, 0xCC007E42, 0xFF72FFB2, false);
            addCircle("steal",  "🚗", "سرق",   bx - 130f * dp, by - 122f * dp, 25f * dp, 0xCC202E3E, 0xFFF5BE16, false); // v19 FATAKA: GTA carjack!

            // Weapon bar (bottom-center): 1 Unarmed / 2 Krondari / 3 Pistol 9mm
            float ww = 64f * dp, wh = 33f * dp;
            float wy = h - pad - wh;
            float wx = w * 0.5f - (ww * 1.5f + gap + 6f * dp);
            addPill("w0", "✊ يد",       "", wx, wy, ww, wh, 0x990C1926, 0xAA88B0C8, false);
            addPill("w1", "🔪 كرونداري", "", wx + ww + gap, wy, ww + 12f * dp, wh, 0x992C1612, 0xCCF5BE16, false);
            addPill("w2", "🔫 9mm",      "", wx + (ww + gap) * 2 + 12f * dp, wy, ww, wh, 0x991A222E, 0xCCFF6B6B, false);

            // v9.0.0 Floating glowing proximity button: حانوت عمي عمر (visible when tel[186] > 0.5f!)
            float hw = 188f * dp, hh = 42f * dp;
            addPill("hanout", "🏪 حانوت عمي عمر", "اضغط للدخول والشراء · 🔊 محادثة",
                    w * 0.5f - hw * 0.5f, wy - hh - 12f * dp, hw, hh, 0xEE006A36, 0xFFFACA16, false);
            // v20.2.0 Passive proximity pill: SETRAM ترامواي سيتاديس 402 — Cité Clair Matin station (visible when tel[211] > 0.5f!)
            float tw = 226f * dp, th = 40f * dp;
            addPill("tram", "🚋 سيترام سيتاديس 402", "محطة سيتي كلير ماتان — برج الكيفان",
                    w * 0.5f - tw * 0.5f, wy - hh - 12f * dp - th - 12f * dp, tw, th, 0xEE0A4E64, 0xFF3ED2DE, false);
        } else if (ctxKey == 3) {
            // === INSIDE MOSQUE (Auto-Qamis!) — Respectful minimal UI, ZERO weapon/combat/smoke/driving! ===
            addCircle("greet", "🕌", "سلام", w - pad - 24f * dp, topY + pillH + 34f * dp, 22f * dp, 0xCC005832, 0xFFFACA16, false);
        } else if (ctxKey == 5) {
            // === WALKING INSIDE GRAND CHAABI CAFE — Peaceful lounge UI (ZERO weapons/combat, mini-player has center-bottom) ===
            addCircle("greet", "👋", "سلام", w - pad - 24f * dp, topY + pillH + 34f * dp, 22f * dp, 0xCC6B4214, 0xFFFACA16, false);
        } else if (ctxKey == 7) {
            // === INSIDE POLYCLINIQUE MUNICIPALE BORDJ EL KIFFAN — Calm clinical UI (ZERO weapons/combat) ===
            addCircle("greet", "🩺", "التحية", w - pad - 24f * dp, topY + pillH + 34f * dp, 22f * dp, 0xCC083B3B, 0xFFFACA16, false);
        } else if (ctxKey == 6) {
            // === SEATED INSIDE GRAND CHAABI CAFE — Relaxed camera orbit + Chaabi mini-player only! ===
            NativeBridge.nativeSetMoveStick(0f, 0f);
            NativeBridge.nativeSetHoldFlags(false, false, false, false);
        } else {
            // === DRIVING (ctxKey 10 = TMAX 560, ctxKey 20 = 30 CC0 Algerian Cars) ===
            float stW = 66f * dp, stH = 60f * dp;
            float sy = h - pad - stH - 12f * dp;
            addPill("left",  "◀", "يسار", pad + 10f * dp, sy, stW, stH, 0xAA0C1D2E, 0xCC6AC6FF, true);
            addPill("right", "▶", "يمين", pad + 10f * dp + stW + 12f * dp, sy, stW, stH, 0xAA0C1D2E, 0xCC6AC6FF, true);

            float pedW = 62f * dp, pedH = 80f * dp;
            float py = h - pad - pedH - 10f * dp;
            addPill("gas",   "▲", "بنزين", w - pad - pedW - 6f * dp, py, pedW, pedH, 0xCC007A3D, 0xFF66FFB2, true);
            addPill("brake", "▼", "فرامل", w - pad - pedW * 2 - 16f * dp, py + 16f * dp, pedW, pedH - 16f * dp, 0xCCB81D24, 0xFFFF888E, true);

            if (ctxKey == 10) {
                addCircle("wheelie", "🏍️", "ويلي", w - pad - pedW * 2 - 54f * dp, h - pad - 42f * dp, 26f * dp, 0xCC8A4F00, 0xFFFFD046, true);
            } else {
                addCircle("drift",   "💨", "دريفت", w - pad - pedW * 2 - 54f * dp, h - pad - 42f * dp, 26f * dp, 0xCC663200, 0xFFFFB246, true);
            }
            addCircle("nitro",  "🔥", "نيترو",  w - pad - pedW * 2 - 54f * dp, h - pad - 102f * dp, 24f * dp, 0xCC0B4A9E, 0xFF42D8FF, true);
            addCircle("horn",   "📯", "كلاكس",  w - pad - 32f * dp, py - 34f * dp, 22f * dp, 0xAA16324A, 0xFFF5BE16, false);
            addCircle("lights", "💡", "أضواء",  w - pad - 84f * dp, py - 34f * dp, 22f * dp, 0xAA26384A, 0xFFFFEA70, false);
            addCircle("siren",  "🚨", "سيران",  pad + 96f * dp, sy - 38f * dp, 22f * dp, 0xAA1B2A52, 0xFF66B2FF, false);
            addCircle("mount",  "🚪", "نزول",   pad + 36f * dp, sy - 38f * dp, 25f * dp, 0xCC8A1C24, 0xFFFF9A9E, false);
        }
    }

    private String localeText(String ar, String fr, String en) {
        return GameLanguage.choose(languageMode, ar, fr, en);
    }

    private String localizedButtonLabel(String id, String fallback) {
        switch (id) {
            case "meme": return localeText("😂 ميم", "😂 Mème", "😂 Meme");
            case "time": {
                int time = Math.max(0, Math.min(3, Math.round(tel[21])));
                return languageMode == GameLanguage.FRENCH ? TIME_LABELS_FR[time]
                        : (languageMode == GameLanguage.ENGLISH ? TIME_LABELS_EN[time] : TIME_LABELS[time]);
            }
            case "dist": return localeText("📍 حي", "📍 Quartier", "📍 District");
            case "swapv": return localeText("🚘 سيارات", "🚘 Voitures", "🚘 Cars");
            case "armory": return localeText("🔫 أسلحة", "🔫 Armes", "🔫 Weapons");
            case "lacoste": return localeText("🐊 بدلة", "🐊 Tenue", "🐊 Outfit");
            case "cam": {
                int cam = Math.max(0, Math.min(3, Math.round(tel.length > 109 ? tel[109] : 0)));
                return languageMode == GameLanguage.FRENCH ? CAM_LABELS_FR[cam]
                        : (languageMode == GameLanguage.ENGLISH ? CAM_LABELS_EN[cam] : CAM_LABELS[cam]);
            }
            case "attack": return "⚔️";
            case "smoke": return "🚬";
            case "sprint": return "⚡";
            case "jump": return "⬆";
            case "cover": return "🛡️";
            case "reload": return "↻";
            case "aim": return "🎯";
            case "greet": return "👋";
            case "phone": return "📱";
            case "mount": return "🏍️";
            case "steal": return "🚗";
            case "w0": return localeText("✊ يد", "✊ Main", "✊ Fist");
            case "w1": return localeText("🔪 كرونداري", "🔪 Krondari", "🔪 Krondari");
            case "w2": return "🔫 9mm";
            case "hanout": return "🏪 " + localeText("حانوت عمي عمر", "Épicerie Omar", "Omar’s shop");
            case "tram": return localeText("🚋 سيترام سيتاديس 402", "🚋 Tramway Citadis 402", "🚋 Citadis Tram 402");
            case "left": return "◀";
            case "right": return "▶";
            case "gas": return "▲";
            case "brake": return "▼";
            case "wheelie": return "🏍️";
            case "drift": return "💨";
            case "nitro": return "🔥";
            case "horn": return "📯";
            case "lights": return "💡";
            case "siren": return "🚨";
            default: return fallback;
        }
    }

    private String localizedButtonSub(String id, String fallback) {
        switch (id) {
            case "attack": return localeText("هجوم", "Attaque", "Attack");
            case "smoke": return localeText("دخان", "Fumer", "Smoke");
            case "sprint": return localeText("جري", "Courir", "Sprint");
            case "jump": return localeText("قفز", "Saut", "Jump");
            case "cover": return localeText("اختباء", "Couverture", "Cover");
            case "reload": return localeText("تعبئة", "Recharger", "Reload");
            case "aim": return localeText("تصويب", "Viser", "Aim");
            case "greet": return localeText("سلام", "Saluer", "Greet");
            case "phone": return localeText("هاتف", "Téléphone", "Phone");
            case "mount": return localeText("ركوب", "Monter", "Ride");
            case "steal": return localeText("سرق", "Voler", "Steal");
            case "left": return localeText("يسار", "Gauche", "Left");
            case "right": return localeText("يمين", "Droite", "Right");
            case "gas": return localeText("بنزين", "Accélérer", "Gas");
            case "brake": return localeText("فرامل", "Freiner", "Brake");
            case "wheelie": return localeText("ويلي", "Roue arrière", "Wheelie");
            case "drift": return localeText("دريفت", "Dérapage", "Drift");
            case "nitro": return localeText("نيترو", "Nitro", "Nitro");
            case "horn": return localeText("كلاكس", "Klaxon", "Horn");
            case "lights": return localeText("أضواء", "Phares", "Lights");
            case "siren": return localeText("سيران", "Gyrophare", "Siren");
            case "hanout": return localeText("اضغط للدخول والشراء · 🔊 محادثة", "Entrer, acheter · 🔊 Parler", "Enter, shop · 🔊 Talk");
            case "tram": return localeText("محطة سيتي كلير ماتان — برج الكيفان", "Station Cité Clair Matin — Bordj El Kiffan", "Cité Clair Matin stop — Bordj El Kiffan");
            default: return fallback;
        }
    }

    private void addPill(String id, String label, String sub, float x, float y, float w, float h,
                         int fill, int stroke, boolean holdable) {
        TouchBtn b = new TouchBtn(id, label, sub, false, fill, stroke, holdable);
        b.rect.set(x, y, x + w, y + h);
        buttons.add(b);
    }

    private void addCircle(String id, String label, String sub, float cx, float cy, float r,
                           int fill, int stroke, boolean holdable) {
        TouchBtn b = new TouchBtn(id, label, sub, true, fill, stroke, holdable);
        b.rect.set(cx - r, cy - r, cx + r, cy + r);
        buttons.add(b);
    }

    private TouchBtn hitTestButton(float x, float y) {
        float slop = 6f * dp;
        for (int i = buttons.size() - 1; i >= 0; i--) {
            TouchBtn b = buttons.get(i);
            if (b.id.equals("mount") && Math.round(tel[8]) == 0 && tel[11] > 6.6f) continue;
            if (b.id.equals("hanout") && !(Math.round(tel[8]) == 0 && tel.length > 186 && tel[186] > 0.5f)) continue;
            if (b.id.equals("tram") && !(tel.length > 211 && tel[211] > 0.5f)) continue;
            if ((b.id.equals("reload") || b.id.equals("aim")) && Math.round(tel[12]) != 2) continue;
            if (x >= b.rect.left - slop && x <= b.rect.right + slop &&
                y >= b.rect.top - slop && y <= b.rect.bottom + slop) {
                return b;
            }
        }
        return null;
    }

    @Override
    public boolean onTouchEvent(MotionEvent ev) {
        int action = ev.getActionMasked();
        int idx = ev.getActionIndex();
        int pid = ev.getPointerId(idx);
        int mode = Math.round(tel[8]);
        int ctxKey = computeHudContextKey();
        boolean allowStick = (ctxKey == 0 || ctxKey == 3 || ctxKey == 5 || ctxKey == 7);

        switch (action) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                float x = ev.getX(idx);
                float y = ev.getY(idx);
                float mapR = 52f * dp;
                float mapCx = 14f * dp + mapR;
                float mapCy = 14f * dp + mapR;
                if (Math.hypot(x - mapCx, y - mapCy) <= mapR) {
                    if (hudListener != null) hudListener.onOpenWorldMap();
                    return true;
                }
                TouchBtn hit = (ctxKey == 4) ? null : hitTestButton(x, y);
                if (hit != null) {
                    hit.pressed = true;
                    activeBtnPointers.put(pid, hit);
                    onButtonDown(hit.id);
                    syncHoldInputs();
                    invalidate();
                    return true;
                }
                // On-foot left bottom area activates floating analog thumbstick (disabled while praying/sitting!)
                if (allowStick && mode == 0 && joyPointerId == -1 && x < getWidth() * 0.40f && y > getHeight() * 0.42f) {
                    joyPointerId = pid;
                    joyBaseX = x;
                    joyBaseY = y;
                    joyCurX = x;
                    joyCurY = y;
                    NativeBridge.nativeSetMoveStick(0f, 0f);
                    invalidate();
                    return true;
                }
                // Anywhere else smoothly orbits the 3D camera!
                if (camPointerId == -1) {
                    camPointerId = pid;
                    camLastX = x;
                    camLastY = y;
                    return true;
                }
                break;
            }
            case MotionEvent.ACTION_MOVE: {
                for (int i = 0; i < ev.getPointerCount(); i++) {
                    int id = ev.getPointerId(i);
                    float x = ev.getX(i);
                    float y = ev.getY(i);
                    if (id == joyPointerId) {
                        float dx = x - joyBaseX;
                        float dy = y - joyBaseY;
                        float dist = (float) Math.hypot(dx, dy);
                        if (dist > joyRadius) {
                            dx = dx / dist * joyRadius;
                            dy = dy / dist * joyRadius;
                        }
                        joyCurX = joyBaseX + dx;
                        joyCurY = joyBaseY + dy;
                        NativeBridge.nativeSetMoveStick(dx / joyRadius, -dy / joyRadius);
                    } else if (id == camPointerId) {
                        float dx = x - camLastX;
                        float dy = y - camLastY;
                        camLastX = x;
                        camLastY = y;
                        NativeBridge.nativeAddCameraDrag(dx, dy);
                    }
                }
                invalidate();
                break;
            }
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
            case MotionEvent.ACTION_CANCEL: {
                if (action == MotionEvent.ACTION_CANCEL) {
                    joyPointerId = -1;
                    camPointerId = -1;
                    for (TouchBtn b : buttons) b.pressed = false;
                    activeBtnPointers.clear();
                    NativeBridge.nativeSetMoveStick(0f, 0f);
                    syncHoldInputs();
                    invalidate();
                    return true;
                }
                TouchBtn b = activeBtnPointers.get(pid);
                if (b != null) {
                    b.pressed = false;
                    activeBtnPointers.remove(pid);
                    syncHoldInputs();
                }
                if (pid == joyPointerId) {
                    joyPointerId = -1;
                    joyBaseX = 12f * dp + 78f * dp;
                    joyBaseY = getHeight() - 12f * dp - 76f * dp;
                    joyCurX = joyBaseX;
                    joyCurY = joyBaseY;
                    NativeBridge.nativeSetMoveStick(0f, 0f);
                }
                if (pid == camPointerId) {
                    camPointerId = -1;
                }
                invalidate();
                break;
            }
        }
        return true;
    }

    private void onButtonDown(String id) {
        switch (id) {
            case "mount":   NativeBridge.nativeTriggerAction(NativeBridge.ACT_MOUNT_TOGGLE, 0); break;
            case "steal":   NativeBridge.nativeTriggerAction(NativeBridge.ACT_STEAL_CAR, 0); break;
            case "smoke": {
                int st = Math.round(tel[15]);
                if (st == 0) NativeBridge.nativeTriggerAction(NativeBridge.ACT_SMOKE_TOGGLE, 0);
                else NativeBridge.nativeTriggerAction(NativeBridge.ACT_SMOKE_PUFF, 0);
                break;
            }
            case "w0":      NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 0); break;
            case "w1":      NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 1); break;
            case "w2":      NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 2); break;
            case "reload":  NativeBridge.nativeTriggerAction(NativeBridge.ACT_RELOAD, 0); break;
            case "cover":   NativeBridge.nativeSetSetting(NativeBridge.SET_HERO_COVER, -1f); break;
            case "horn":    NativeBridge.nativeTriggerAction(NativeBridge.ACT_HORN, 0); break;
            case "greet":   NativeBridge.nativeTriggerAction(NativeBridge.ACT_GREET, 0); break;
            case "phone":
                if (hudListener != null) hudListener.onTogglePhoneCall();
                break;
            case "swapv":
                if (hudListener != null) hudListener.onOpenVehicleShowroom();
                else NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_VEHICLE, 0);
                break;
            case "armory":
                if (hudListener != null) hudListener.onOpenWeaponArmory();
                break;
            case "hanout":
                if (hudListener != null) hudListener.onOpenHanoutOmar();
                break;
            case "lacoste": NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_LACOSTE, 0); break;
            case "time":    NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_TIME, 0); break;
            case "dist":    NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_DISTRICT, 0); break;
            case "lights":  NativeBridge.nativeSetSetting(NativeBridge.SET_HEADLIGHTS, -1f); break;
            case "siren":   NativeBridge.nativeSetSetting(NativeBridge.SET_POLICE_SIREN, -1f); break;
            case "cam":     NativeBridge.nativeSetSetting(NativeBridge.SET_CAM_VIEW_MODE, -1f); break;
            case "settings":
                if (hudListener != null) hudListener.onOpenSettings();
                break;
            case "mute":
                if (hudListener != null) hudListener.onToggleMute();
                break;
            case "meme":
                if (hudListener != null) hudListener.onOpenMemeDrawer();
                break;
            default:
                break;
        }
    }

    private boolean isPressed(String id) {
        for (TouchBtn b : buttons) {
            if (b.id.equals(id) && b.pressed) return true;
        }
        return false;
    }

    private void syncHoldInputs() {
        boolean sprint = isPressed("sprint");
        boolean attack = isPressed("attack");
        boolean aim = isPressed("aim");
        boolean jump = isPressed("jump");
        NativeBridge.nativeSetHoldFlags(sprint, attack, aim, jump);

        float throttle = isPressed("gas") ? 1f : 0f;
        float brake = isPressed("brake") ? 1f : 0f;
        float steer = (isPressed("right") ? 1f : 0f) - (isPressed("left") ? 1f : 0f);
        NativeBridge.nativeSetDrivingControls(throttle, brake, steer, isPressed("drift"), isPressed("wheelie"));
        NativeBridge.nativeSetSetting(NativeBridge.SET_NITRO_TRIGGER, isPressed("nitro") ? 1f : 0f);
    }

    @Override
    protected void onDraw(Canvas c) {
        super.onDraw(c);
        int w = getWidth();
        int h = getHeight();
        if (w <= 0 || h <= 0) return;

        synchronized (telLock) {
            System.arraycopy(sharedTel, 0, tel, 0, tel.length);
            plateStr = sharedPlate;
            vehNameAr = sharedVehName;
            audioMuted = sharedMuted;
        }

        int mode = Math.round(tel[8]);
        int ctxKey = computeHudContextKey();
        if (ctxKey != lastLayoutMode) {
            rebuildButtons(w, h, ctxKey);
        }
        int weapon = Math.round(tel[12]);

        // Active Salat Prayer mode: draw ONLY subtle ambient serene view (AlgiersContextPanels handles clean guidance UI!)
        if (ctxKey == 4) {
            return;
        }

        // 1. Live Algiers Minimap Radar (Top-Left)
        drawMinimap(c);

        // 2. Crisp Status Bars, Dinar Balance, Wanted Stars & Synced Quality Badge beside Minimap
        drawStatusCluster(c, mode, weapon);

        // 2b. Sleek Dzair The Game Dark-Gold Mission Objective Pill ("اجمع 4000 دج") & Pickup Toast
        drawMissionObjective(c, w);

        // 2c. Live Developer Debug Overlay (FPS / frame ms / active bots / traffic / collisions/s / barriers)
        if (tel.length > 149 && tel[140] > 0.5f) {
            drawDebugOverlay(c, w);
        }

        // 3. Wilaya 16 Plate, Digital Speedometer, Gear & Nitro Bar when driving
        if (mode == 1 || mode == 2) {
            drawVehicleTelemetry(c, w, h, mode);
        }

        // 4. Dynamic 9mm Crosshair + Crisp Tactical Hit / Headshot / Kill X-Marker (v8.0.0!)
        {
            float cx = w * 0.5f, cy = h * 0.5f;
            if (ctxKey == 0 && weapon == 2) {
                float recoilSpread = (tel.length > 183 ? Math.max(0f, tel[183]) : 0f) * 14f * dp;
                float r = (isPressed("aim") ? 5.5f * dp : 10.5f * dp) + recoilSpread;
                pStroke.setColor(0xEEFFFFFF);
                pStroke.setStrokeWidth(2f * dp);
                c.drawLine(cx - r - 6f * dp, cy, cx - r, cy, pStroke);
                c.drawLine(cx + r, cy, cx + r + 6f * dp, cy, pStroke);
                c.drawLine(cx, cy - r - 6f * dp, cx, cy - r, pStroke);
                c.drawLine(cx, cy + r, cx, cy + r + 6f * dp, pStroke);
                pFill.setColor(isPressed("aim") ? 0xFFFFD84D : 0xFFFF3838);
                c.drawCircle(cx, cy, 2.2f * dp, pFill);
            }
            float hitT  = (tel.length > 179) ? tel[179] : 0f;
            float killT = (tel.length > 180) ? tel[180] : 0f;
            float headT = (tel.length > 181) ? tel[181] : 0f;
            if (hitT > 0.01f || killT > 0.01f) {
                boolean isKill = killT > 0.01f;
                boolean isHead = headT > 0.01f;
                float tNorm = Math.min(1f, isKill ? (killT / 0.42f) : (hitT / 0.24f));
                int a = Math.max(0, Math.min(255, (int)(tNorm * 255f)));
                int rgb = isKill ? 0xFF2828 : (isHead ? 0xFFD93B : 0xFFFFFF);
                float inner = (isKill ? 6f : 4.5f) * dp + (1f - tNorm) * 4f * dp;
                float outer = inner + (isKill ? 10.5f : 7.5f) * dp;
                pStroke.setColor((a << 24) | rgb);
                pStroke.setStrokeWidth((isKill ? 3.2f : 2.3f) * dp);
                c.drawLine(cx - outer, cy - outer, cx - inner, cy - inner, pStroke);
                c.drawLine(cx + inner, cy - inner, cx + outer, cy - outer, pStroke);
                c.drawLine(cx - outer, cy + outer, cx - inner, cy + inner, pStroke);
                c.drawLine(cx + inner, cy + inner, cx + outer, cy + outer, pStroke);
            }
        }

        // 5. Modern Tactical Virtual Analog Thumbstick (On Foot — smooth ring glow + directional pips!)
        if (ctxKey == 0 || ctxKey == 3 || ctxKey == 5) {
            pFill.setColor(joyPointerId != -1 ? 0x62061622 : 0x4A06141F);
            c.drawCircle(joyBaseX, joyBaseY, joyRadius, pFill);
            // Outer glass bezel + subtle inner ring
            pStroke.setColor(joyPointerId != -1 ? 0xF03AE892 : 0x779FC4DC);
            pStroke.setStrokeWidth((joyPointerId != -1 ? 2.4f : 1.5f) * dp);
            c.drawCircle(joyBaseX, joyBaseY, joyRadius, pStroke);
            pStroke.setColor(0x2EFFFFFF);
            pStroke.setStrokeWidth(1.0f * dp);
            c.drawCircle(joyBaseX, joyBaseY, joyRadius * 0.62f, pStroke);
            // 4 crisp cardinal micro-pips
            pFill.setColor(joyPointerId != -1 ? 0xCC3AE892 : 0x66D6E8F5);
            float pipD = joyRadius - 7f * dp;
            c.drawCircle(joyBaseX, joyBaseY - pipD, 2.0f * dp, pFill);
            c.drawCircle(joyBaseX, joyBaseY + pipD, 2.0f * dp, pFill);
            c.drawCircle(joyBaseX - pipD, joyBaseY, 2.0f * dp, pFill);
            c.drawCircle(joyBaseX + pipD, joyBaseY, 2.0f * dp, pFill);
            // Active thumb knob with luminous rim highlight
            if (joyPointerId != -1) {
                pFill.setColor(0x443AE892);
                c.drawCircle(joyCurX, joyCurY, 26f * dp, pFill);
            }
            pFill.setColor(joyPointerId != -1 ? 0xEE0EB868 : 0xCCECF6FC);
            c.drawCircle(joyCurX, joyCurY, 19.5f * dp, pFill);
            pStroke.setColor(joyPointerId != -1 ? 0xFFFACA16 : 0x88FFFFFF);
            pStroke.setStrokeWidth(1.6f * dp);
            c.drawCircle(joyCurX, joyCurY, 19.5f * dp, pStroke);
        }

        // 6. All Context-Filtered Glassmorphic Touch Buttons
        drawButtons(c, mode, weapon);

        // 6b. Speed-trap radar flash banner when blasting past an Algiers speed camera!
        if (tel.length > 127 && tel[127] > 0.05f) {
            float alpha = Math.min(1f, tel[127] * 0.5f);
            pFill.setColor(((int)(alpha * 110) << 24) | 0x00FFFFFF);
            c.drawRect(0, 0, w, h, pFill);
            float bw = Math.min(w * 0.54f, 300f * dp), bh = 32f * dp;
            float bx = (w - bw) * 0.5f, by = 54f * dp;
            tmpRect.set(bx, by, bx + bw, by + bh);
            pFill.setColor(0xDD9E1C1C);
            c.drawRoundRect(tmpRect, 14f * dp, 14f * dp, pFill);
            pStroke.setColor(0xFFFACA16);
            pStroke.setStrokeWidth(1.6f * dp);
            c.drawRoundRect(tmpRect, 14f * dp, 14f * dp, pStroke);
            pText.setColor(Color.WHITE);
            pText.setTextSize(11.6f * dp);
            c.drawText("📸 رادار سرعة!  +2,500 دج مكافأة سرعة", w * 0.5f, by + 20.5f * dp, pText);
        }

        // 7. Animated RTL Arabic + Latin Clear Speech / Meme Subtitle Banner
        if (SystemClock.uptimeMillis() < subExpireMs && !subAr.isEmpty()) {
            drawSubtitleBanner(c, w, h, mode);
        }

        // 8. v19.0.0 FATAKA: Cinematic BUSTED paddy-wagon fade — drawn LAST so it blacks out the ENTIRE HUD
        drawBustedFade(c, w, h);
    }

    private void drawMinimap(Canvas c) {
        float rad = 52f * dp;
        float cx = 14f * dp + rad;
        float cy = 14f * dp + rad;

        c.save();
        tmpPath.reset();
        tmpPath.addCircle(cx, cy, rad, Path.Direction.CW);
        c.clipPath(tmpPath);

        // Deep Mediterranean map backdrop
        pFill.setColor(0xCC0A1C2C);
        c.drawRect(cx - rad, cy - rad, cx + rad, cy + rad, pFill);

        float px = tel[0], pz = tel[2];
        float scale = rad / 240f; // 240m radar radius

        // Algiers Bay water line (z < -375)
        float seaY = cy + (-375f - pz) * scale;
        pFill.setColor(0xAA0C5CA8);
        c.drawRect(cx - rad, cy - rad, cx + rad, Math.min(cy + rad, seaY), pFill);

        // Subtle radar range rings
        pStroke.setColor(0x3376B8DC);
        pStroke.setStrokeWidth(1f * dp);
        c.drawCircle(cx, cy, rad * 0.5f, pStroke);

        // Iconic landmarks: Maqam Echahid (0,0 gold), Ketchaoua (-165,-238 emerald), Djamaa el Djazair (245,-255 teal-gold)
        drawRadarDot(c, cx + (0f - px) * scale, cy + (0f - pz) * scale, 5.2f * dp, 0xFFFFD026);
        drawRadarDot(c, cx + (-165f - px) * scale, cy + (-238f - pz) * scale, 4.0f * dp, 0xFF1CE07E);
        drawRadarDot(c, cx + (245f - px) * scale, cy + (-255f - pz) * scale, 4.4f * dp, 0xFF3EF2D2);

        // 24 AI traffic vehicles
        int ac = Math.min(24, Math.max(0, Math.round(tel[30])));
        for (int i = 0; i < ac; i++) {
            float tx = tel[48 + i * 2], tz = tel[48 + i * 2 + 1];
            drawRadarDot(c, cx + (tx - px) * scale, cy + (tz - pz) * scale, 2.0f * dp, 0xCC99B8CC);
        }

        // Parked TMAX (cyan) & 7 drivable Algerian cars (gold-orange)
        drawRadarDot(c, cx + (tel[32] - px) * scale, cy + (tel[33] - pz) * scale, 3.6f * dp, 0xFF2CE8FF);
        for (int i = 0; i < 7; i++) {
            float vx = tel[34 + i * 2], vz = tel[34 + i * 2 + 1];
            drawRadarDot(c, cx + (vx - px) * scale, cy + (vz - pz) * scale, 2.8f * dp, 0xFFFFAE24);
        }

        // Active mission waypoint golden pulsing ring on radar!
        if (tel.length > 133 && tel[133] > 0.5f) {
            float mrx = cx + (tel[131] - px) * scale;
            float mry = cy + (tel[132] - pz) * scale;
            float dxm = mrx - cx, dym = mry - cy;
            float dm = (float) Math.hypot(dxm, dym);
            if (dm > rad - 6f * dp && dm > 1f) {
                mrx = cx + dxm / dm * (rad - 6f * dp);
                mry = cy + dym / dm * (rad - 6f * dp);
            }
            drawRadarDot(c, mrx, mry, 4.4f * dp, 0xFFFFD84A);
            pStroke.setColor(0xFFFFFFFF);
            pStroke.setStrokeWidth(1.2f * dp);
            c.drawCircle(mrx, mry, 6.2f * dp, pStroke);
        }

        // v7.0.0: Flashing red/blue DGSN armed police pursuit cruiser blips on radar!
        if (tel.length > 178) {
            boolean flip = ((SystemClock.uptimeMillis() / 220L) & 1L) == 0L;
            for (int pi = 0; pi < 3; pi++) {
                if (tel[170 + pi * 3] > 0.5f) {
                    float prx = cx + (tel[170 + pi * 3 + 1] - tel[1]) * scale;
                    float pry = cy + (tel[170 + pi * 3 + 2] - tel[2]) * scale;
                    float pd = (float) Math.hypot(prx - cx, pry - cy);
                    if (pd > rad - 5f * dp) {
                        prx = cx + (prx - cx) * (rad - 5f * dp) / pd;
                        pry = cy + (pry - cy) * (rad - 5f * dp) / pd;
                    }
                    drawRadarDot(c, prx, pry, 4.2f * dp, flip ? 0xFFFF2A36 : 0xFF288CFF);
                }
            }
        }

        // User-selected destination from the interactive native map.
        if (customWaypointEnabled) {
            float ux = cx + (customWaypointX - px) * scale;
            float uz = cy + (customWaypointZ - pz) * scale;
            float ud = (float)Math.hypot(ux - cx, uz - cy);
            if (ud > rad - 7f * dp && ud > 1f) {
                ux = cx + (ux - cx) * (rad - 7f * dp) / ud;
                uz = cy + (uz - cy) * (rad - 7f * dp) / ud;
            }
            pStroke.setColor(0xAA20D9FF); pStroke.setStrokeWidth(1.8f * dp);
            c.drawLine(cx, cy, ux, uz, pStroke);
            drawRadarDot(c, ux, uz, 5.0f * dp, 0xFF20D9FF);
            pStroke.setColor(Color.WHITE); pStroke.setStrokeWidth(1.3f * dp);
            c.drawCircle(ux, uz, 7.2f * dp, pStroke);
        }

        // Player directional arrow (yaw=0 faces North/-Z -> up on radar)
        c.save();
        c.translate(cx, cy);
        c.rotate((float) Math.toDegrees(tel[3]));
        tmpPath.reset();
        tmpPath.moveTo(0, -6.5f * dp);
        tmpPath.lineTo(4.5f * dp, 5.0f * dp);
        tmpPath.lineTo(0, 2.6f * dp);
        tmpPath.lineTo(-4.5f * dp, 5.0f * dp);
        tmpPath.close();
        pFill.setColor(0xFFFFFFFF);
        c.drawPath(tmpPath, pFill);
        c.restore();

        pText.setColor(0xFFF2FFF8);
        pText.setTextSize(7.5f * dp);
        pText.setTypeface(Typeface.DEFAULT_BOLD);
        pText.setTextAlign(Paint.Align.CENTER);
        c.drawText(localeText("🗺 خريطة", "🗺 Carte", "🗺 Map"), cx, cy + rad - 5.0f * dp, pText);
        c.restore();

        // v7.0.0 AAA Golden-Brass Dzair Radar Bezel Ring (matches IMG_2728-2730!)
        pStroke.setColor(tel[104] >= 1f
                ? ((((SystemClock.uptimeMillis() / 260L) & 1L) == 0L) ? 0xFFFF3640 : 0xFF3399FF)
                : 0xEED8B44C);
        pStroke.setStrokeWidth(2.6f * dp);
        c.drawCircle(cx, cy, rad, pStroke);

        // District pill beneath radar (sleek dark matte glass)
        int dIdx = Math.max(0, Math.min(DISTRICT_NAMES_AR.length - 1, Math.round(tel[18])));
        tmpRect.set(10f * dp, cy + rad + 4f * dp, cx + rad + 26f * dp, cy + rad + 25f * dp);
        pFill.setColor(0xD4110E09);
        c.drawRoundRect(tmpRect, 10f * dp, 10f * dp, pFill);
        pStroke.setColor(0x99D8B44C);
        pStroke.setStrokeWidth(1.0f * dp);
        c.drawRoundRect(tmpRect, 10f * dp, 10f * dp, pStroke);
        pText.setColor(0xFFFFF4D2);
        pText.setTextSize(9.2f * dp);
        String districtName = languageMode == GameLanguage.FRENCH ? DISTRICT_NAMES_FR[dIdx]
                : (languageMode == GameLanguage.ENGLISH ? DISTRICT_NAMES_EN[dIdx] : DISTRICT_NAMES_AR[dIdx]);
        c.drawText(districtName, tmpRect.centerX(), tmpRect.centerY() + 3.5f * dp, pText);
    }

    private void drawRadarDot(Canvas c, float x, float y, float r, int color) {
        pFill.setColor(color);
        c.drawCircle(x, y, r, pFill);
    }

    private void drawStatusCluster(Canvas c, int mode, int weapon) {
        float x = 130f * dp;
        float y = 16f * dp;
        float bw = 112f * dp;

        // Health bar (vivid emerald)
        drawBar(c, x, y, bw, 8f * dp, tel[19] / 100f, 0xFF16D674);
        // Stamina bar (azure)
        drawBar(c, x, y + 12f * dp, bw, 6f * dp, tel[20] / 100f, 0xFF38B8FF);

        // Active cigarette glow bar + stage label when smoking!
        int smSt = Math.round(tel[15]);
        int kills = (tel.length > 182) ? Math.round(tel[182]) : 0;
        String killBadge = (kills > 0) ? ("  ·  ☠ " + kills) : "";
        if (smSt != 0) {
            drawBar(c, x, y + 22f * dp, bw, 6f * dp, tel[16], 0xFFFF8824);
            pSub.setTextAlign(Paint.Align.LEFT);
            pSub.setColor(0xFFFFCA78);
            pSub.setTextSize(9.5f * dp);
            String stageAr = (smSt == 2 || smSt == 3) ? "إشعال" : (smSt == 5 ? "سحب" : (smSt == 6 ? "نفث" : "سيجارة"));
            c.drawText("🚬 " + stageAr + " · " + Math.round(tel[16] * 100f) + "% · علبة " + Math.round(tel[17]), x, y + 39f * dp, pSub);
        } else if (mode == 0 && weapon == 2) {
            pSub.setTextAlign(Paint.Align.LEFT);
            pSub.setColor(0xFFFFE28A);
            pSub.setTextSize(10.5f * dp);
            String ammo = (tel[29] > 0.5f) ? "جاري التعبئة..." : ("🔫 " + Math.round(tel[13]) + " / " + Math.round(tel[14]) + killBadge);
            c.drawText(ammo, x, y + 34f * dp, pSub);
        } else {
            pSub.setTextAlign(Paint.Align.LEFT);
            pSub.setColor(0xFFD6E6F2);
            pSub.setTextSize(9.5f * dp);
            c.drawText(vehNameAr + killBadge, x, y + 33f * dp, pSub);
        }

        // Compact FPS & synced Quality pill + DZAIR-SHIELD v14.0 live integrity badge!
        int sLvl = (tel.length > 202) ? Math.max(0, Math.min(3, Math.round(tel[202]))) : 0;
        String shieldTag = (sLvl == 0) ? " · 🛡️" : (sLvl == 1 ? " · 🛡️!" : (sLvl == 2 ? " · ⚠️حجر" : " · 🔒قفل"));
        pSub.setColor(sLvl == 0 ? 0xEE8BEFB8 : (sLvl == 1 ? 0xFFFACA16 : (sLvl == 2 ? 0xFFFF9840 : 0xFFFF5252)));
        pSub.setTextSize(8.8f * dp);
        c.drawText(Math.round(tel[26]) + " FPS · " + FATAKA_LABEL + shieldTag, x, y + 50f * dp, pSub);

        // Dinar balance (dark-gold Dzair styling!) + Wanted stars
        if (tel.length > 105) {
            long dzd = Math.round(tel[105]);
            int stars = Math.max(0, Math.min(5, Math.round(tel[104])));
            int tPreset = Math.max(0, Math.min(3, Math.round(tel[21])));
            String clockStr = tPreset == 0 ? "10:15" : tPreset == 1 ? "17:40" : tPreset == 2 ? "21:30" : "06:10";
            tmpRect.set(x - 2f * dp, y + 54f * dp, x + bw + 18f * dp, y + 73f * dp);
            pFill.setColor(0xCC14110B);
            c.drawRoundRect(tmpRect, 7f * dp, 7f * dp, pFill);
            pStroke.setColor(0xCCD4AF47);
            pStroke.setStrokeWidth(1.1f * dp);
            c.drawRoundRect(tmpRect, 7f * dp, 7f * dp, pStroke);
            pSub.setColor(0xFFF6D96B);
            pSub.setTextSize(9.4f * dp);
            StringBuilder sb = new StringBuilder();
            sb.append(String.format(Locale.US, "%,d دج · %s", dzd, clockStr));
            if (stars > 0) {
                sb.append(" ");
                for (int s = 0; s < stars; s++) sb.append("★");
            }
            c.drawText(sb.toString(), x + 5f * dp, y + 67f * dp, pSub);
        }
        pSub.setTextAlign(Paint.Align.CENTER);
    }

    private void drawMissionObjective(Canvas c, int w) {
        if (tel.length <= 169) return;
        int mId = Math.max(0, Math.min(MISSION_TITLES_AR.length - 1, Math.round(tel[128])));
        long curDzd = Math.round(tel[105]);
        long targetDzd = Math.round(tel[129]);
        int stage = Math.round(tel[150]); // 0=DriveToMeet, 1=Parley, 2=Action
        int rivals = Math.round(tel[153]);
        int respect = Math.round(tel[154]);
        float actionTimer = tel[152];
        float wpDist = (tel[133] > 0.5f)
                ? (float) Math.hypot(tel[131] - tel[1], tel[132] - tel[2])
                : 0f;

        float pw = Math.min(w * 0.36f, 248f * dp);
        float ph = 40f * dp;
        float px = (w - pw) * 0.5f;
        // v11.0: Prevent top-right action pills overlapping the centered ★ LAMA mission badge on narrow 20:9 phones!
        float py = (w < 860f * dp) ? (50f * dp) : (10f * dp);

        // Sleek AAA dark-glass Current Objective card matching IMG_2728-2730!
        tmpRect.set(px, py, px + pw, py + ph);
        pFill.setColor(0xD8120F0A);
        c.drawRoundRect(tmpRect, 12f * dp, 12f * dp, pFill);
        pStroke.setColor(stage == 2 ? 0xEE2CE084 : 0xEED9B24A);
        pStroke.setStrokeWidth(1.4f * dp);
        c.drawRoundRect(tmpRect, 12f * dp, 12f * dp, pStroke);

        String stageTag = (stage == 0)
                ? String.format(Locale.US, "🚗 لقاء العصابة · %.0fm", wpDist)
                : (stage == 1)
                    ? "🎙 مفاوضات LAMA جارية..."
                    : (rivals > 0)
                        ? String.format(Locale.US, "🔥 الأعداء المتبقون: %d · %.0fm", rivals, wpDist)
                        : (actionTimer > 0.5f)
                            ? String.format(Locale.US, "⏱ %.0fs · %.0fm", actionTimer, wpDist)
                            : (targetDzd > 0
                                ? String.format(Locale.US, "💵 %,d / %,d دج", Math.min(curDzd, targetDzd), targetDzd)
                                : String.format(Locale.US, "📍 الهدف · %.0fm", wpDist));

        pText.setColor(0xFFFFF2C2);
        pText.setTextSize(10.2f * dp);
        String missionTitle = languageMode == GameLanguage.FRENCH ? MISSION_TITLES_FR[mId]
                : (languageMode == GameLanguage.ENGLISH ? MISSION_TITLES_EN[mId] : MISSION_TITLES_AR[mId]);
        c.drawText(String.format(Locale.US, "★ LAMA #%d · %s", mId + 1, missionTitle),
                px + pw * 0.5f, py + 16.5f * dp, pText);

        pSub.setColor(stage == 2 ? 0xFF9DF8C8 : 0xFFE8CA72);
        pSub.setTextSize(8.4f * dp);
        c.drawText(stageTag + "   ·   XP " + respect, px + pw * 0.5f, py + 31.5f * dp, pSub);

        if (targetDzd > 0) {
            float frac = Math.max(0f, Math.min(1f, curDzd / (float) targetDzd));
            tmpRect.set(px + 10f * dp, py + ph - 4.5f * dp, px + 10f * dp + (pw - 20f * dp) * frac, py + ph - 1.8f * dp);
            pFill.setColor(0xFFD9B24A);
            c.drawRoundRect(tmpRect, 2f * dp, 2f * dp, pFill);
        }

        // Red edge hit vignette flash when armed police or rival gang hits player!
        if (tel[166] > 0.02f) {
            int alpha = Math.min(130, (int)(tel[166] * 340f));
            pStroke.setColor(Color.argb(alpha, 235, 30, 30));
            pStroke.setStrokeWidth(18f * dp);
            c.drawRect(0, 0, getWidth(), getHeight(), pStroke);
        }

        // GTA BUSTED / ESCAPED / Mission Complete / DZD Pickup Toasts
        float ty = py + ph + 6f * dp;
        if (tel[164] > 0.1f) {
            drawCenterToast(c, w, ty, 224f * dp, 0xEE5C0A0F, 0xFFFF5555, "🚨 تم القبض عليك · BUSTED!");
        } else if (tel[165] > 0.1f) {
            drawCenterToast(c, w, ty, 224f * dp, 0xEE0D4A28, 0xFF42F59B, "✅ أفلتّ من الشرطة · ESCAPED!");
        } else if (tel[136] > 0.05f && tel[137] > 0.5f) {
            drawCenterToast(c, w, ty, 152f * dp, 0xDD1A482A, 0xFFF5CA46, "💵 +" + Math.round(tel[137]) + " دج");
        } else if (tel[135] > 0.1f) {
            drawCenterToast(c, w, ty, 230f * dp, 0xDD6C4E08, 0xFFFFE066, "🏆 تم إنجاز مهمة LAMA! مهمة جديدة");
        }
    }

    // Cinematic arrest: fade to black over ~1.5s, hold at the station, fade out revealing freedom outside DGSN 1548.
    private void drawBustedFade(Canvas c, int w, int h) {
        float bt = (tel != null && tel.length > 164) ? tel[164] : 0f;   // 4.6 → 0 s
        if (bt <= 0.05f) return;
        final float total = 4.6f, fadeInEnd = 3.05f, holdEnd = 2.15f;
        float a;
        if (bt > fadeInEnd)      a = (total - bt) / (total - fadeInEnd);   // 0→1 fade to black
        else if (bt > holdEnd)   a = 1.0f;                                  // Hold black (arrival at station)
        else                     a = bt / holdEnd;                          // 1→0 reveal
        a = Math.max(0f, Math.min(1f, a));
        pFill.setColor(Color.argb((int)(a * 235f), 2, 4, 10));
        c.drawRect(0, 0, w, h, pFill);
        if (a > 0.45f) {
            float cy = h * 0.5f;
            int ink = Color.argb((int)(Math.min(1f, (a - 0.45f) / 0.55f) * 255f), 250, 214, 120);
            pText.setColor(ink);
            pText.setTextSize(15f * dp);
            c.drawText("🚓", w * 0.5f, cy - 44f * dp, pText);
            pText.setColor(Color.argb((int)(Math.min(1f, (a - 0.45f) / 0.55f) * 255f), 255, 240, 205));
            c.drawText("تم القبض عليك من طرف الأمن الوطني", w * 0.5f, cy - 2f * dp, pText);
            pSub.setColor(Color.argb((int)(Math.min(1f, (a - 0.45f) / 0.55f) * 230f), 255, 214, 130));
            pSub.setTextSize(10.2f * dp);
            int fine = (tel != null && tel.length > 31) ? Math.round(tel[31]) : 0;
            String line2 = fine > 0 ? ("غرامة الشرطة: -" + fine + " دج  ·  أُفرج عنك خارج مركز DGSN 1548")
                                    : "أُفرج عنك خارج مركز DGSN 1548 · صحة كاملة";
            c.drawText(line2, w * 0.5f, cy + 20f * dp, pSub);
        }
    }

    private void drawCenterToast(Canvas c, int w, float ty, float tw, int bg, int stroke, String txt) {
        float th = 23f * dp;
        float tx = (w - tw) * 0.5f;
        tmpRect.set(tx, ty, tx + tw, ty + th);
        pFill.setColor(bg);
        c.drawRoundRect(tmpRect, 10f * dp, 10f * dp, pFill);
        pStroke.setColor(stroke);
        pStroke.setStrokeWidth(1.2f * dp);
        c.drawRoundRect(tmpRect, 10f * dp, 10f * dp, pStroke);
        pText.setColor(0xFFFFF8DC);
        pText.setTextSize(9.8f * dp);
        c.drawText(txt, tx + tw * 0.5f, ty + 15.2f * dp, pText);
    }

    private void drawDebugOverlay(Canvas c, int w) {
        float bw = 236f * dp, bh = 104f * dp;
        float bx = 14f * dp, by = 148f * dp;
        tmpRect.set(bx, by, bx + bw, by + bh);
        pFill.setColor(0xD2080E14);
        c.drawRoundRect(tmpRect, 9f * dp, 9f * dp, pFill);
        pStroke.setColor(0xCC4CE896);
        pStroke.setStrokeWidth(1.1f * dp);
        c.drawRoundRect(tmpRect, 9f * dp, 9f * dp, pStroke);

        pSub.setTextAlign(Paint.Align.LEFT);
        pSub.setTextSize(8.1f * dp);
        float lx = bx + 7f * dp;
        float fps = tel[26];
        pSub.setColor(fps >= 29f ? 0xFF7CF8B8 : (fps >= 22f ? 0xFFFFDA66 : 0xFFFF7A7A));
        c.drawText(String.format(Locale.US, "PROFILER v11.0 · %.1f FPS (%.1f ms) · %s", fps, tel[141], FATAKA_LABEL), lx, by + 13f * dp, pSub);

        pSub.setColor(0xFFBCEAD5);
        if (tel.length > 199) {
            c.drawText(String.format(Locale.US, "CPU: Sim %.1f | CSM %.1f | Scene %.1f ms", tel[191], tel[192], tel[193]), lx, by + 26f * dp, pSub);
            c.drawText(String.format(Locale.US, "Draw: %d calls | %.1fk tris | VRAM ~%.0f MB",
                    Math.round(tel[194]), tel[195], tel[196]), lx, by + 39f * dp, pSub);
            c.drawText(String.format(Locale.US, "CSM: %dx %dpx Fast-Z PCF | IBL 5-mip | %.0fx AF",
                    Math.round(tel[197]), Math.round(tel[198]), tel[199]), lx, by + 52f * dp, pSub);
        } else {
            c.drawText("CSM: Fast-Z Hardware PCF | IBL 5-mip", lx, by + 26f * dp, pSub);
        }
        pSub.setColor(0xFF9AC8E2);
        c.drawText(String.format(Locale.US, "NPCs: %d (%d ORCA) | Traffic: %d | Barriers: %d",
                Math.round(tel[142]), Math.round(tel[143]), Math.round(tel[144]), Math.round(tel[149])), lx, by + 66f * dp, pSub);
        c.drawText(String.format(Locale.US, "GLBs: %d loaded | Coll/s: %.2f | DrawDist: %.0fm",
                Math.round(tel[97]), tel[145], tel[99]), lx, by + 79f * dp, pSub);
        c.drawText(String.format(Locale.US, "Pos: (%.1f, %.1f, %.1f) · Rig: 13-bone LBS", tel[0], tel[1], tel[2]), lx, by + 92f * dp, pSub);
        pSub.setTextAlign(Paint.Align.CENTER);
    }

    private void drawBar(Canvas c, float x, float y, float w, float h, float frac, int color) {
        float f = Math.max(0f, Math.min(1f, frac));
        tmpRect.set(x, y, x + w, y + h);
        pFill.setColor(0x8808141E);
        c.drawRoundRect(tmpRect, h * 0.5f, h * 0.5f, pFill);
        if (f > 0.01f) {
            tmpRect.set(x, y, x + w * f, y + h);
            pFill.setColor(color);
            c.drawRoundRect(tmpRect, h * 0.5f, h * 0.5f, pFill);
        }
    }

    private void drawVehicleTelemetry(Canvas c, int w, int h, int mode) {
        float cardW = 174f * dp;
        float cardH = 74f * dp;
        float cx = w * 0.5f;
        float top = h - cardH - 12f * dp;

        tmpRect.set(cx - cardW * 0.5f, top, cx + cardW * 0.5f, top + cardH);
        pFill.setColor(0xC6071522);
        c.drawRoundRect(tmpRect, 14f * dp, 14f * dp, pFill);
        pStroke.setColor(mode == 1 ? 0xEE2CE8FF : 0xEEF5BE16);
        pStroke.setStrokeWidth(1.8f * dp);
        c.drawRoundRect(tmpRect, 14f * dp, 14f * dp, pStroke);

        // Digital speed (km/h)
        int spd = Math.round(Math.abs(tel[4]));
        pText.setColor(0xFFFFFFFF);
        pText.setTextSize(26f * dp);
        c.drawText(String.format(Locale.US, "%d", spd), cx - 34f * dp, top + 34f * dp, pText);
        pSub.setColor(0xFF9AC8E2);
        pSub.setTextSize(9f * dp);
        c.drawText("KM/H", cx - 34f * dp, top + 45f * dp, pSub);

        // Right metric: TMAX Lean angle (deg) OR Car Gear
        if (mode == 1) {
            int lean = Math.round(tel[6]);
            pText.setColor(Math.abs(lean) > 32 ? 0xFFFFB830 : 0xFF3EF2A2);
            pText.setTextSize(15f * dp);
            c.drawText(lean + "°", cx + 38f * dp, top + 27f * dp, pText);
            pSub.setColor(0xFFB4D4E6);
            pSub.setTextSize(8.5f * dp);
            int motoKind = tel.length > 189 ? Math.max(0, Math.min(3, Math.round(tel[189]))) : 0;
            String[] motoTag = {"ميلان TMAX", "ميلان DRIVER", "ميلان COXI", "ميلان JOCKEY"};
            c.drawText(tel[24] > 6f ? "WHEELIE!" : motoTag[motoKind], cx + 38f * dp, top + 39f * dp, pSub);
        } else {
            int g = Math.round(tel.length > 126 && tel[126] != 0f ? tel[126] : tel[7]);
            String gs = (g < 0) ? "R" : (g == 0 ? "N" : ("G" + g));
            pText.setColor(0xFFF5BE16);
            pText.setTextSize(17f * dp);
            c.drawText(gs, cx + 38f * dp, top + 28f * dp, pText);
            pSub.setColor(0xFFB4D4E6);
            pSub.setTextSize(8.5f * dp);
            c.drawText(Math.round(tel[5]) + " RPM", cx + 38f * dp, top + 40f * dp, pSub);
        }

        // Sleek cyan-blue Nitro boost gauge right above the Wilaya 16 plate!
        if (tel.length > 106) {
            drawBar(c, cx - cardW * 0.42f, top + cardH - 29f * dp, cardW * 0.84f, 4.5f * dp, tel[106], 0xFF2ED8FF);
        }

        // Authentic Official Algerian Yellow Rear Wilaya 16 Plate Badge at card bottom!
        float pw = 128f * dp, ph = 19f * dp;
        float px = cx - pw * 0.5f, py = top + cardH - ph - 6f * dp;
        tmpRect.set(px, py, px + pw, py + ph);
        pFill.setColor(0xFFFACA16);
        c.drawRoundRect(tmpRect, 3f * dp, 3f * dp, pFill);
        tmpRect.set(px, py, px + 18f * dp, py + ph);
        pFill.setColor(0xFF00723A);
        c.drawRoundRect(tmpRect, 3f * dp, 3f * dp, pFill);
        pText.setColor(0xFFFFFFFF);
        pText.setTextSize(7.5f * dp);
        c.drawText("DZ", px + 9f * dp, py + 12.5f * dp, pText);
        pText.setColor(0xFF111418);
        pText.setTextSize(10.5f * dp);
        c.drawText(plateStr, px + 18f * dp + (pw - 18f * dp) * 0.5f, py + 13.5f * dp, pText);
    }

    private void drawButtons(Canvas c, int mode, int weapon) {
        int camIdx  = Math.max(0, Math.min(3, Math.round(tel.length > 109 ? tel[109] : 0)));
        boolean hlOn = (tel.length > 107 && tel[107] > 0.5f);
        boolean srOn = (tel.length > 108 && tel[108] > 0.5f);

        for (TouchBtn b : buttons) {
            if (b.id.equals("mount") && mode == 0 && tel[11] > 6.6f) continue;
            if (b.id.equals("hanout") && !(mode == 0 && tel.length > 186 && tel[186] > 0.5f)) continue;
            if (b.id.equals("tram") && !(mode == 0 && tel.length > 211 && tel[211] > 0.5f)) continue;
            if ((b.id.equals("reload") || b.id.equals("aim")) && weapon != 2) continue;

            boolean selected = (b.id.equals("w0") && weapon == 0) ||
                               (b.id.equals("w1") && weapon == 1) ||
                               (b.id.equals("w2") && weapon == 2) ||
                               (b.id.equals("smoke") && Math.round(tel[15]) != 0) ||
                               (b.id.equals("cover") && tel.length > 200 && tel[200] > 0.25f) ||
                               (b.id.equals("lights") && hlOn) ||
                               (b.id.equals("siren") && srOn);

            boolean inCoverShield = b.id.equals("cover") && tel.length > 201 && tel[201] > 0.5f;
            int fill = b.pressed ? lighten(b.fillColor) : (inCoverShield ? 0xEE00A858 : (selected ? 0xDD008848 : b.fillColor));
            pFill.setColor(fill);
            pStroke.setColor(inCoverShield ? 0xFFFFE066 : (selected ? 0xFFFFFFFF : b.strokeColor));
            // v15.0.0: Modern AAA tactical glass buttons with outer press halo + subtle top highlight sheen!
            pStroke.setStrokeWidth((b.pressed || selected ? 2.4f : 1.35f) * dp);

            if (b.round) {
                float r = b.rect.width() * 0.5f * (b.pressed ? 0.94f : 1.0f);
                if (b.pressed || selected) {
                    int baseC = pFill.getColor();
                    pFill.setColor(0x38FACA16);
                    c.drawCircle(b.rect.centerX(), b.rect.centerY(), r + 3.5f * dp, pFill);
                    pFill.setColor(baseC);
                }
                c.drawCircle(b.rect.centerX(), b.rect.centerY(), r, pFill);
                // Crisp subtle inner glass bevel arc
                int oldSt = pStroke.getColor();
                float oldW = pStroke.getStrokeWidth();
                pStroke.setColor(0x28FFFFFF);
                pStroke.setStrokeWidth(1.0f * dp);
                c.drawCircle(b.rect.centerX(), b.rect.centerY(), Math.max(2f, r - 2.2f * dp), pStroke);
                pStroke.setColor(oldSt);
                pStroke.setStrokeWidth(oldW);
                c.drawCircle(b.rect.centerX(), b.rect.centerY(), r, pStroke);
            } else {
                float inset = b.pressed ? 1.2f * dp : 0f;
                tmpRect.set(b.rect.left + inset, b.rect.top + inset, b.rect.right - inset, b.rect.bottom - inset);
                if (b.pressed || selected) {
                    int baseC = pFill.getColor();
                    pFill.setColor(0x323AE892);
                    c.drawRoundRect(b.rect.left - 2f * dp, b.rect.top - 2f * dp,
                            b.rect.right + 2f * dp, b.rect.bottom + 2f * dp, 13f * dp, 13f * dp, pFill);
                    pFill.setColor(baseC);
                }
                c.drawRoundRect(tmpRect, 12f * dp, 12f * dp, pFill);
                // Subtle top specular hairline for modern dark-tactical glass finish
                int baseC2 = pFill.getColor();
                pFill.setColor(0x1EFFFFFF);
                c.drawRoundRect(tmpRect.left + 4f * dp, tmpRect.top + 1.2f * dp,
                        tmpRect.right - 4f * dp, tmpRect.top + tmpRect.height() * 0.34f, 8f * dp, 8f * dp, pFill);
                pFill.setColor(baseC2);
                c.drawRoundRect(tmpRect, 12f * dp, 12f * dp, pStroke);
            }

            String lbl = localizedButtonLabel(b.id, b.label);
            if (b.id.equals("cam")) {
                lbl = languageMode == GameLanguage.FRENCH ? CAM_LABELS_FR[camIdx]
                        : (languageMode == GameLanguage.ENGLISH ? CAM_LABELS_EN[camIdx] : CAM_LABELS[camIdx]);
            } else if (b.id.equals("mute")) {
                lbl = audioMuted ? "🔇" : "🔊";
            }

            pText.setColor(0xFFFFFFFF);
            if (b.sub.isEmpty()) {
                pText.setTextSize(11f * dp);
                c.drawText(lbl, b.rect.centerX(), b.rect.centerY() + 4f * dp, pText);
            } else {
                pText.setTextSize((b.round && b.rect.width() > 60f * dp ? 19f : 14f) * dp);
                c.drawText(lbl, b.rect.centerX(), b.rect.centerY() + 1f * dp, pText);
                pSub.setColor(0xFFEAF4FA);
                pSub.setTextSize(8.5f * dp);
                c.drawText(b.sub, b.rect.centerX(), b.rect.centerY() + 14.5f * dp, pSub);
            }
        }
    }

    private List<String> wrapTwoLines(String s, Paint paint, float maxW) {
        List<String> out = new ArrayList<>(2);
        if (s == null || s.isEmpty()) return out;
        if (paint.measureText(s) <= maxW) { out.add(s); return out; }
        String[] words = s.split("\\s+");
        StringBuilder l1 = new StringBuilder(), l2 = new StringBuilder();
        for (String wd : words) {
            if (l2.length() == 0) {
                String cand = l1.length() == 0 ? wd : (l1 + " " + wd);
                if (paint.measureText(cand) <= maxW || l1.length() == 0) { l1.setLength(0); l1.append(cand); continue; }
            }
            String cand2 = l2.length() == 0 ? wd : (l2 + " " + wd);
            if (paint.measureText(cand2) <= maxW || l2.length() == 0) { l2.setLength(0); l2.append(cand2); }
            else { l2.append("…"); break; }
        }
        out.add(l1.toString());
        if (l2.length() > 0) out.add(l2.toString());
        return out;
    }

    private void drawSubtitleBanner(Canvas c, int w, int h, int mode) {
        // v7.0.0: Cinema-grade AAA dual subtitle bar (MSA Arabic الفصحى + crisp English!)
        float bw = Math.min(w * 0.72f, 560f * dp);
        float maxTxtW = bw - 28f * dp;
        pText.setTextSize(11.6f * dp);
        pSub.setTextSize(9.0f * dp);
        List<String> arLines = wrapTwoLines(subAr, pText, maxTxtW);
        List<String> enLines = wrapTwoLines(subLat, pSub, maxTxtW);
        float arH = arLines.size() * 16.5f * dp;
        float enH = enLines.size() * 13.0f * dp;
        float bh = Math.max(44f * dp, arH + enH + (enLines.isEmpty() ? 16f : 22f) * dp);
        float bx = (w - bw) * 0.5f;
        float by = (mode == 0) ? (h - bh - 56f * dp) : (h - bh - 92f * dp);

        tmpRect.set(bx, by, bx + bw, by + bh);
        pFill.setColor(subIsMeme ? 0xE21F1606 : 0xE40A0E14);
        c.drawRoundRect(tmpRect, 14f * dp, 14f * dp, pFill);
        pStroke.setColor(subIsMeme ? 0xFFFACA16 : 0xEED8B44C);
        pStroke.setStrokeWidth(1.6f * dp);
        c.drawRoundRect(tmpRect, 14f * dp, 14f * dp, pStroke);

        float cy = by + 18f * dp;
        pText.setColor(subIsMeme ? 0xFFFFE47A : 0xFFFFFFFF);
        for (String line : arLines) {
            c.drawText(line, w * 0.5f, cy, pText);
            cy += 16.5f * dp;
        }
        if (!enLines.isEmpty()) {
            cy += 1.5f * dp;
            pSub.setColor(0xE8D8E6F2);
            for (String line : enLines) {
                c.drawText(line, w * 0.5f, cy, pSub);
                cy += 13.0f * dp;
            }
        }
    }

    private static int lighten(int argb) {
        int a = Math.min(255, Color.alpha(argb) + 50);
        int r = Math.min(255, Color.red(argb) + 45);
        int g = Math.min(255, Color.green(argb) + 45);
        int b = Math.min(255, Color.blue(argb) + 45);
        return Color.argb(a, r, g, b);
    }
}
