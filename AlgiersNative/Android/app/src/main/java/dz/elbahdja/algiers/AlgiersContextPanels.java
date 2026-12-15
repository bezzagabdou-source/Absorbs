package dz.elbahdja.algiers;

import android.content.Context;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.TextView;

import java.util.Locale;

/**
 * Clean, responsive, zero-overlap context-aware Arabic glassmorphic panels for ALGER HOMTI v5.0.0:
 *  1) Mosque Sanctuary Bar (auto-Qamis notification + 5 daily prayers selector + Start Salat button)
 *  2) Strict Step-by-Step Salat Guidance Panel (rak'ah counter, ordered rukn chain, authentic Arabic dhikr,
 *     tranquility/stillness lock bar preventing skipping/reversing, auto/manual toggle, cancel)
 *  3) Grand Chaabi Café Mini-Player (live CC0/PD real Algerian Chaabi vocal playback, track info,
 *     play/pause, prev/next, volume slider, auto-mute during Adhan, sit & drink mint tea toggle)
 */
public final class AlgiersContextPanels extends FrameLayout {

    public interface Callbacks {
        void onSelectPrayer(int prayerIdx);
        void onStartPrayer();
        void onNextSalatRukn();
        void onCancelPrayer();
        void onToggleSalatAuto(boolean auto);
        void onCafePlayPause();
        void onCafePrev();
        void onCafeNext();
        void onCafeVolume(float vol01);
        void onCafeToggleSit();
    }

    private static final String[] PRAYER_NAMES = {
            "الفجر", "الظهر", "العصر", "المغرب", "العشاء"
    };
    private static final int[] PRAYER_RAKAAT = {2, 4, 4, 3, 4};

    // Exact titles matching Core::SalatStep (0..13)
    private static final String[] STEP_TITLES = {
            "",
            "١. التهيؤ واستقبال القبلة والنية",
            "٢. تكبيرة الإحرام",
            "٣. القيام والقراءة",
            "٤. الركوع",
            "٥. الاعتدال من الركوع",
            "٦. السجود الأول",
            "٧. الجلوس بين السجدتين",
            "٨. السجود الثاني",
            "٩. التشهد الأول",
            "١٠. التشهد الأخير والصلاة الإبراهيمية",
            "١١. التسليم يمينًا",
            "١٢. التسليم يسارًا",
            "✨ تمّت الصلاة — تقبّل الله منك"
    };

    private static final String[] CHAIN_LABELS = {
            "نية", "تكبير", "قيام", "ركوع", "اعتدال", "سجود١", "جلوس", "سجود٢", "تشهد", "تسليم"
    };

    private final float dp;
    private final Callbacks cb;

    // 1. Mosque Entry & Prayer Selector Bar
    private final LinearLayout mosqueBar;
    private final TextView qamisBadge;
    private final Button[] prayerBtns = new Button[5];
    private int lastSelectedPrayer = -1;

    // 2. Active Salat Guidance Panel (Top status card + Bottom slim control bar — center 3D view 100% clear!)
    private final FrameLayout salatRoot;
    private final TextView salatHeaderText;
    private final TextView salatStepTitle;
    private final TextView salatDhikrText;
    private final TextView[] chainPills = new TextView[CHAIN_LABELS.length];
    private final View overallFill;
    private final View stillnessFill;
    private final TextView stillnessLabel;
    private final Button autoBtn;
    private final Button nextRuknBtn;
    private boolean lastAutoState = true;
    private boolean lastCanAdvance = false;

    // 3. Grand Chaabi Café Mini-Player Card
    private final LinearLayout cafeBar;
    private final TextView cafeTrackTitle;
    private final TextView cafeTrackArtist;
    private final Button cafePlayBtn;
    private final Button cafeSitBtn;
    private final SeekBar cafeVolBar;
    private boolean updatingSeek = false;

    // Transient Qamis dressed toast banner
    private final TextView qamisToast;
    private boolean wasInsideMosque = false;
    private long qamisToastUntilMs = 0L;

    public AlgiersContextPanels(Context ctx, Callbacks callbacks) {
        super(ctx);
        this.cb = callbacks;
        this.dp = ctx.getResources().getDisplayMetrics().density;
        setLayoutDirection(LAYOUT_DIRECTION_RTL);
        setClickable(false);
        setFocusable(false);

        // ---- Toast banner when entering mosque (auto Qamis!) ----
        qamisToast = new TextView(ctx);
        qamisToast.setTextColor(0xFFFDF6DC);
        qamisToast.setTextSize(12.2f);
        qamisToast.setTypeface(Typeface.DEFAULT_BOLD);
        qamisToast.setGravity(Gravity.CENTER);
        qamisToast.setPadding(d(18), d(7), d(18), d(7));
        qamisToast.setBackground(pillBg(0xDD083A26, 0xFFF3CA4C, 18));
        qamisToast.setVisibility(GONE);
        LayoutParams tlp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        tlp.gravity = Gravity.TOP | Gravity.CENTER_HORIZONTAL;
        tlp.setMargins(d(12), d(58), d(12), 0);
        addView(qamisToast, tlp);

        // ---- 1. Mosque Sanctuary & Prayer Selector Bar (bottom-center, safe from joystick!) ----
        mosqueBar = new LinearLayout(ctx);
        mosqueBar.setOrientation(LinearLayout.VERTICAL);
        mosqueBar.setGravity(Gravity.CENTER_HORIZONTAL);
        mosqueBar.setPadding(d(12), d(8), d(12), d(8));
        mosqueBar.setBackground(pillBg(0xCC06281C, 0xE6E8C24E, 16));
        mosqueBar.setVisibility(GONE);

        qamisBadge = new TextView(ctx);
        qamisBadge.setText("🕌  داخل المسجد · تم ارتداء القميص تلقائيًا · السلاح مخفي");
        qamisBadge.setTextColor(0xFFA7F7CA);
        qamisBadge.setTextSize(10.8f);
        qamisBadge.setTypeface(Typeface.DEFAULT_BOLD);
        qamisBadge.setSingleLine(true);
        mosqueBar.addView(qamisBadge, wrap(0, 0, 0, d(6)));

        LinearLayout pRow = new LinearLayout(ctx);
        pRow.setOrientation(LinearLayout.HORIZONTAL);
        pRow.setGravity(Gravity.CENTER);
        for (int i = 0; i < 5; i++) {
            final int pi = i;
            Button pb = makeBtn(PRAYER_NAMES[i] + " (" + PRAYER_RAKAAT[i] + ")", 0xAA0C3E2A, 0x88E8C24E, Color.WHITE, 10.6f);
            pb.setPadding(d(9), d(4), d(9), d(4));
            pb.setMinimumWidth(0);
            pb.setMinWidth(0);
            pb.setMinimumHeight(d(30));
            pb.setMinHeight(d(30));
            pb.setOnClickListener(v -> { if (cb != null) cb.onSelectPrayer(pi); });
            prayerBtns[i] = pb;
            pRow.addView(pb, wrap(d(3), 0, d(3), 0));
        }
        mosqueBar.addView(pRow, wrap(0, 0, 0, d(6)));

        Button startSalatBtn = makeBtn("🤲   ابدأ الصلاة باتجاه القبلة", 0xEE0B874B, 0xFFFACA16, Color.WHITE, 12.6f);
        startSalatBtn.setPadding(d(22), d(6), d(22), d(6));
        startSalatBtn.setMinimumHeight(d(36));
        startSalatBtn.setMinHeight(d(36));
        startSalatBtn.setOnClickListener(v -> { if (cb != null) cb.onStartPrayer(); });
        mosqueBar.addView(startSalatBtn, wrap(0, 0, 0, 0));

        LayoutParams mlp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        mlp.gravity = Gravity.BOTTOM | Gravity.END;
        mlp.setMargins(d(12), 0, d(16), d(16));
        addView(mosqueBar, mlp);

        // ---- 2. Active Step-by-Step Salat Guidance Panel ----
        salatRoot = new FrameLayout(ctx);
        salatRoot.setVisibility(GONE);

        // Top reverent card
        LinearLayout topCard = new LinearLayout(ctx);
        topCard.setOrientation(LinearLayout.VERTICAL);
        topCard.setGravity(Gravity.CENTER_HORIZONTAL);
        topCard.setPadding(d(16), d(8), d(16), d(9));
        topCard.setBackground(pillBg(0xCF052118, 0xEEEDC854, 16));

        salatHeaderText = new TextView(ctx);
        salatHeaderText.setTextColor(0xFFF6D96B);
        salatHeaderText.setTextSize(11.4f);
        salatHeaderText.setTypeface(Typeface.DEFAULT_BOLD);
        topCard.addView(salatHeaderText, wrap(0, 0, 0, d(2)));

        salatStepTitle = new TextView(ctx);
        salatStepTitle.setTextColor(Color.WHITE);
        salatStepTitle.setTextSize(16.0f);
        salatStepTitle.setTypeface(Typeface.DEFAULT_BOLD);
        salatStepTitle.setGravity(Gravity.CENTER);
        topCard.addView(salatStepTitle, wrap(0, 0, 0, d(2)));

        salatDhikrText = new TextView(ctx);
        salatDhikrText.setTextColor(0xFFD5F7E4);
        salatDhikrText.setTextSize(11.8f);
        salatDhikrText.setGravity(Gravity.CENTER);
        salatDhikrText.setMaxWidth(d(500));
        topCard.addView(salatDhikrText, wrap(0, 0, 0, d(6)));

        // Ordered visual rukn chain (shows exact progression, prevents any confusion!)
        LinearLayout chainRow = new LinearLayout(ctx);
        chainRow.setOrientation(LinearLayout.HORIZONTAL);
        chainRow.setGravity(Gravity.CENTER);
        for (int i = 0; i < CHAIN_LABELS.length; i++) {
            TextView cp = new TextView(ctx);
            cp.setText(CHAIN_LABELS[i]);
            cp.setTextSize(8.8f);
            cp.setTypeface(Typeface.DEFAULT_BOLD);
            cp.setPadding(d(5), d(2), d(5), d(2));
            cp.setTextColor(0xAA9FC9B4);
            cp.setBackground(pillBg(0x660B3324, 0x4445A87A, 8));
            chainPills[i] = cp;
            chainRow.addView(cp, wrap(d(2), 0, d(2), 0));
        }
        topCard.addView(chainRow, wrap(0, 0, 0, d(5)));

        // Overall prayer progress track
        FrameLayout ovTrack = new FrameLayout(ctx);
        ovTrack.setBackground(pillBg(0x8803140E, 0x55E8C24E, 5));
        overallFill = new View(ctx);
        overallFill.setBackground(pillBg(0xFF2ED47A, 0x00000000, 5));
        ovTrack.addView(overallFill, new LayoutParams(d(4), ViewGroup.LayoutParams.MATCH_PARENT));
        topCard.addView(ovTrack, new LinearLayout.LayoutParams(d(380), d(5)));

        LayoutParams stLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        stLp.gravity = Gravity.TOP | Gravity.CENTER_HORIZONTAL;
        stLp.setMargins(d(12), d(12), d(12), 0);
        salatRoot.addView(topCard, stLp);

        // Top-end compact cancel prayer button
        Button cancelBtn = makeBtn("✕  قطع الصلاة", 0xBB4B1418, 0xCCFF6B6B, 0xFFFFE4E4, 10.5f);
        cancelBtn.setPadding(d(11), d(4), d(11), d(4));
        cancelBtn.setMinimumHeight(d(32));
        cancelBtn.setMinHeight(d(32));
        cancelBtn.setOnClickListener(v -> { if (cb != null) cb.onCancelPrayer(); });
        LayoutParams cnLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        cnLp.gravity = Gravity.TOP | Gravity.END;
        cnLp.setMargins(0, d(14), d(14), 0);
        salatRoot.addView(cancelBtn, cnLp);

        // Bottom slim stillness & next-rukn control bar
        LinearLayout botBar = new LinearLayout(ctx);
        botBar.setOrientation(LinearLayout.HORIZONTAL);
        botBar.setGravity(Gravity.CENTER_VERTICAL);
        botBar.setPadding(d(12), d(7), d(12), d(7));
        botBar.setBackground(pillBg(0xCC052118, 0xCCE8C24E, 18));

        autoBtn = makeBtn("⏱ تلقائي: مفعّل", 0xBB0C4530, 0xAA4BE698, 0xFFE6FFF2, 10.8f);
        autoBtn.setPadding(d(12), d(5), d(12), d(5));
        autoBtn.setMinimumHeight(d(34));
        autoBtn.setMinHeight(d(34));
        autoBtn.setOnClickListener(v -> { if (cb != null) cb.onToggleSalatAuto(!lastAutoState); });
        botBar.addView(autoBtn, wrap(d(4), 0, d(8), 0));

        LinearLayout stCol = new LinearLayout(ctx);
        stCol.setOrientation(LinearLayout.VERTICAL);
        stCol.setGravity(Gravity.CENTER_HORIZONTAL);
        stillnessLabel = new TextView(ctx);
        stillnessLabel.setText("الطمأنينة في الركن...");
        stillnessLabel.setTextColor(0xFFCFF2DF);
        stillnessLabel.setTextSize(9.8f);
        stillnessLabel.setTypeface(Typeface.DEFAULT_BOLD);
        stCol.addView(stillnessLabel, wrap(0, 0, 0, d(3)));

        FrameLayout stTrack = new FrameLayout(ctx);
        stTrack.setBackground(pillBg(0x9902120C, 0x66EDC854, 6));
        stillnessFill = new View(ctx);
        stillnessFill.setBackground(pillBg(0xFFF6C942, 0x00000000, 6));
        stTrack.addView(stillnessFill, new LayoutParams(d(4), ViewGroup.LayoutParams.MATCH_PARENT));
        stCol.addView(stTrack, new LinearLayout.LayoutParams(d(150), d(7)));
        botBar.addView(stCol, wrap(d(4), 0, d(8), 0));

        nextRuknBtn = makeBtn("الركن التالي  ◀", 0xDD0B874B, 0xFFFACA16, Color.WHITE, 11.8f);
        nextRuknBtn.setPadding(d(16), d(5), d(16), d(5));
        nextRuknBtn.setMinimumHeight(d(36));
        nextRuknBtn.setMinHeight(d(36));
        nextRuknBtn.setOnClickListener(v -> {
            if (lastCanAdvance && cb != null) cb.onNextSalatRukn();
        });
        botBar.addView(nextRuknBtn, wrap(0, 0, d(2), 0));

        LayoutParams sbLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        sbLp.gravity = Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL;
        sbLp.setMargins(d(12), 0, d(12), d(14));
        salatRoot.addView(botBar, sbLp);

        addView(salatRoot, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // ---- 3. Grand Chaabi Café Mini-Player & Mint-Tea Bar (bottom-center-end, zero joystick overlap!) ----
        cafeBar = new LinearLayout(ctx);
        cafeBar.setOrientation(LinearLayout.VERTICAL);
        cafeBar.setGravity(Gravity.CENTER_HORIZONTAL);
        cafeBar.setPadding(d(12), d(7), d(12), d(8));
        cafeBar.setBackground(pillBg(0xCE231509, 0xE6EBB94B, 16));
        cafeBar.setVisibility(GONE);

        cafeTrackTitle = new TextView(ctx);
        cafeTrackTitle.setText("🎵  مقهى البهجة الشعبي الكبير");
        cafeTrackTitle.setTextColor(0xFFFDE49C);
        cafeTrackTitle.setTextSize(11.6f);
        cafeTrackTitle.setTypeface(Typeface.DEFAULT_BOLD);
        cafeTrackTitle.setSingleLine(true);
        cafeBar.addView(cafeTrackTitle, wrap(0, 0, 0, d(1)));

        cafeTrackArtist = new TextView(ctx);
        cafeTrackArtist.setText("التراث الشعبي الجزائري الأصيل (CC0 / PD)");
        cafeTrackArtist.setTextColor(0xFFDDC8A4);
        cafeTrackArtist.setTextSize(9.5f);
        cafeTrackArtist.setSingleLine(true);
        cafeBar.addView(cafeTrackArtist, wrap(0, 0, 0, d(5)));

        LinearLayout ctrlRow = new LinearLayout(ctx);
        ctrlRow.setOrientation(LinearLayout.HORIZONTAL);
        ctrlRow.setGravity(Gravity.CENTER_VERTICAL);

        Button prevBtn = makeBtn("⏮", 0xAA462B12, 0xAAEBB94B, Color.WHITE, 12f);
        prevBtn.setPadding(d(9), d(2), d(9), d(2));
        prevBtn.setMinimumWidth(0); prevBtn.setMinWidth(0); prevBtn.setMinimumHeight(d(30)); prevBtn.setMinHeight(d(30));
        prevBtn.setOnClickListener(v -> { if (cb != null) cb.onCafePrev(); });
        ctrlRow.addView(prevBtn, wrap(d(2), 0, d(2), 0));

        cafePlayBtn = makeBtn("⏸ إيقاف", 0xDD9A5B14, 0xFFFACA16, Color.WHITE, 10.6f);
        cafePlayBtn.setPadding(d(10), d(2), d(10), d(2));
        cafePlayBtn.setMinimumWidth(0); cafePlayBtn.setMinWidth(0); cafePlayBtn.setMinimumHeight(d(30)); cafePlayBtn.setMinHeight(d(30));
        cafePlayBtn.setOnClickListener(v -> { if (cb != null) cb.onCafePlayPause(); });
        ctrlRow.addView(cafePlayBtn, wrap(d(2), 0, d(2), 0));

        Button nextBtn = makeBtn("⏭", 0xAA462B12, 0xAAEBB94B, Color.WHITE, 12f);
        nextBtn.setPadding(d(9), d(2), d(9), d(2));
        nextBtn.setMinimumWidth(0); nextBtn.setMinWidth(0); nextBtn.setMinimumHeight(d(30)); nextBtn.setMinHeight(d(30));
        nextBtn.setOnClickListener(v -> { if (cb != null) cb.onCafeNext(); });
        ctrlRow.addView(nextBtn, wrap(d(2), 0, d(6), 0));

        TextView volIcon = new TextView(ctx);
        volIcon.setText("🔊");
        volIcon.setTextSize(11f);
        ctrlRow.addView(volIcon, wrap(0, 0, d(2), 0));

        cafeVolBar = new SeekBar(ctx);
        cafeVolBar.setMax(100);
        cafeVolBar.setProgress(75);
        cafeVolBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar sb, int p, boolean fromUser) {
                if (fromUser && !updatingSeek && cb != null) cb.onCafeVolume(p / 100f);
            }
            @Override public void onStartTrackingTouch(SeekBar sb) {}
            @Override public void onStopTrackingTouch(SeekBar sb) {}
        });
        ctrlRow.addView(cafeVolBar, new LinearLayout.LayoutParams(d(86), ViewGroup.LayoutParams.WRAP_CONTENT));

        cafeSitBtn = makeBtn("☕ اجلس واشرب أتاي", 0xDD0B7242, 0xFFA5F2C6, Color.WHITE, 10.4f);
        cafeSitBtn.setPadding(d(10), d(2), d(10), d(2));
        cafeSitBtn.setMinimumHeight(d(30)); cafeSitBtn.setMinHeight(d(30));
        cafeSitBtn.setOnClickListener(v -> { if (cb != null) cb.onCafeToggleSit(); });
        ctrlRow.addView(cafeSitBtn, wrap(d(6), 0, 0, 0));

        cafeBar.addView(ctrlRow);

        LayoutParams cflp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        cflp.gravity = Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL;
        cflp.setMargins(d(140), 0, d(12), d(14));
        addView(cafeBar, cflp);
    }

    /** Called on UI thread at ~40 Hz from MainActivity telemetry tick. */
    public void updateState(float[] t, AlgiersAudioManager audio) {
        if (t == null || t.length < 128) return;
        int mode               = Math.round(t[8]); // 0=foot, 1=TMAX, 2=car
        boolean mosquesEnabled = (t.length > 169 && t[169] > 0.5f); // v7.0.0: 0 = mosques closed & hidden
        boolean inMosque       = (mosquesEnabled && mode == 0 && t[96] > 0.5f);
        boolean inCafe      = (mode == 0 && t[110] > 0.5f && !inMosque);
        boolean sittingCafe = (t[111] > 0.5f);
        int prayerIdx       = Math.max(0, Math.min(4, Math.round(t[115])));
        int salatStep       = Math.max(0, Math.min(13, Math.round(t[116])));
        int curRakah        = Math.round(t[117]);
        int totalRakaat     = Math.max(2, Math.round(t[118]));
        boolean autoAdv     = (t[119] > 0.5f);
        boolean canAdv      = (t[120] > 0.5f);
        float stillness01   = Math.max(0f, Math.min(1f, t[121]));
        float overall01     = Math.max(0f, Math.min(1f, t[122]));
        boolean shortSurah  = (t[124] > 0.5f);
        boolean praying     = (inMosque && salatStep >= 1);

        // One-shot automatic Qamis dressed notification when entering mosque
        long now = System.currentTimeMillis();
        if (inMosque && !wasInsideMosque) {
            qamisToast.setText("🕌  تم ارتداء القميص الجزائري تلقائيًا احتراماً لحرمة المسجد · تم إخفاء السلاح");
            qamisToastUntilMs = now + 4200L;
        } else if (!inMosque && wasInsideMosque) {
            qamisToast.setText("👟  العودة إلى بدلة بلِد سبورت خارج المسجد");
            qamisToastUntilMs = now + 2200L;
        }
        wasInsideMosque = inMosque;
        qamisToast.setVisibility((!praying && now < qamisToastUntilMs) ? VISIBLE : GONE);

        // Strictly mutually exclusive panel visibility -> ZERO overlapping buttons ever!
        salatRoot.setVisibility(praying ? VISIBLE : GONE);
        mosqueBar.setVisibility((inMosque && !praying) ? VISIBLE : GONE);
        cafeBar.setVisibility((inCafe && !praying) ? VISIBLE : GONE);

        if (inMosque && !praying && prayerIdx != lastSelectedPrayer) {
            lastSelectedPrayer = prayerIdx;
            for (int i = 0; i < 5; i++) {
                boolean sel = (i == prayerIdx);
                prayerBtns[i].setBackground(pillBg(sel ? 0xEE0F8E4E : 0x990A3524,
                        sel ? 0xFFFACA16 : 0x6649A87A, 12));
                prayerBtns[i].setTextColor(sel ? 0xFFFFF8D8 : 0xFFC5EBDA);
            }
        }

        if (praying) {
            salatHeaderText.setText(String.format(Locale.US,
                    "🕌  صلاة %s  ·  الركعة %d من %d  ·  استقبال القبلة ✓",
                    PRAYER_NAMES[prayerIdx], Math.max(1, curRakah), totalRakaat));
            salatStepTitle.setText(STEP_TITLES[salatStep]);
            salatDhikrText.setText(dhikrForStep(prayerIdx, salatStep, shortSurah));

            int activeChain = chainIndexForStep(salatStep);
            for (int i = 0; i < chainPills.length; i++) {
                if (i == activeChain) {
                    chainPills[i].setBackground(pillBg(0xFF0E9F57, 0xFFFACA16, 8));
                    chainPills[i].setTextColor(Color.WHITE);
                } else if (i < activeChain || salatStep == 13) {
                    chainPills[i].setBackground(pillBg(0x990B5532, 0x7736C97E, 8));
                    chainPills[i].setTextColor(0xFFA7F7CA);
                } else {
                    chainPills[i].setBackground(pillBg(0x55061F16, 0x3345A87A, 8));
                    chainPills[i].setTextColor(0x889FC9B4);
                }
            }

            ViewGroup.LayoutParams olp = overallFill.getLayoutParams();
            int wantOv = Math.max(d(4), Math.round(d(380) * overall01));
            if (olp.width != wantOv) { olp.width = wantOv; overallFill.setLayoutParams(olp); }

            ViewGroup.LayoutParams slp = stillnessFill.getLayoutParams();
            int wantSt = Math.max(d(4), Math.round(d(150) * stillness01));
            if (slp.width != wantSt) { slp.width = wantSt; stillnessFill.setLayoutParams(slp); }

            stillnessLabel.setText(salatStep == 13
                    ? "✨ تقبل الله صلاتك!"
                    : (canAdv ? "✓ تمّت الطمأنينة — جاهز للركن التالي" : "⏳ حافظ على الطمأنينة في الركن..."));

            lastAutoState = autoAdv;
            autoBtn.setText(autoAdv ? "⏱ تلقائي: مفعّل" : "✋ يدوي: خطوة بخطوة");
            autoBtn.setBackground(pillBg(autoAdv ? 0xCC0D5A39 : 0xCC1C3E5A,
                    autoAdv ? 0xFF4BE698 : 0xFF72C5FF, 14));

            lastCanAdvance = canAdv;
            nextRuknBtn.setEnabled(canAdv);
            nextRuknBtn.setAlpha(canAdv ? 1.0f : 0.42f);
            nextRuknBtn.setText(salatStep == 13 ? "✓  إنهاء والقيام" : "الركن التالي  ◀");
        }

        if (inCafe && audio != null) {
            boolean adhan = audio.isAdhanPlaying();
            if (adhan) {
                cafeTrackTitle.setText("🕌  الغناء متوقف احتراماً للأذان");
                cafeTrackArtist.setText("يُستأنف الغناء الشعبي تلقائياً بعد انتهاء الأذان");
                cafePlayBtn.setText("🕌 صامت");
                cafePlayBtn.setAlpha(0.55f);
            } else {
                cafeTrackTitle.setText("🎵  " + audio.getCafeTrackTitleAr());
                cafeTrackArtist.setText(audio.getCafeTrackArtistAr());
                cafePlayBtn.setText(audio.isCafePlaying() ? "⏸ إيقاف" : "▶ تشغيل");
                cafePlayBtn.setAlpha(1.0f);
            }
            int vp = Math.round(audio.getCafeVolume() * 100f);
            if (Math.abs(cafeVolBar.getProgress() - vp) > 2) {
                updatingSeek = true;
                cafeVolBar.setProgress(vp);
                updatingSeek = false;
            }
            cafeSitBtn.setText(sittingCafe ? "🧍 انهض" : "☕ اجلس واشرب أتاي");
            cafeSitBtn.setBackground(pillBg(sittingCafe ? 0xDD1A5C88 : 0xDD0B7242, 0xFFEBB94B, 12));
        }
    }

    private static int chainIndexForStep(int step) {
        switch (step) {
            case 1: return 0; // PrepNiyyah
            case 2: return 1; // TakbiratIhram
            case 3: return 2; // Qiyam
            case 4: return 3; // Rukuu
            case 5: return 4; // Itidal
            case 6: return 5; // Sujud1
            case 7: return 6; // Julus
            case 8: return 7; // Sujud2
            case 9:
            case 10: return 8; // Tashahhud
            case 11:
            case 12:
            case 13: return 9; // Taslim / Done
            default: return 0;
        }
    }

    private static String dhikrForStep(int prayerIdx, int step, boolean shortSurah) {
        switch (step) {
            case 1: return "«النية بالقلب: نويت أداء صلاة " + PRAYER_NAMES[prayerIdx] + " مستقبل القبلة لله تعالى» · النظر لموضع السجود";
            case 2: return "«اللهُ أَكْبَرُ» — رفع اليدين حذو المنكبين مع استقبال الكفين للقبلة";
            case 3: return shortSurah
                    ? "قراءة سورة الفاتحة: «بِسْمِ اللَّهِ الرَّحْمَٰنِ الرَّحِيمِ ۝ الْحَمْدُ لِلَّهِ رَبِّ الْعَالَمِينَ...» + سورة قصيرة (الإخلاص)"
                    : "قراءة سورة الفاتحة فقط: «الْحَمْدُ لِلَّهِ رَبِّ الْعَالَمِينَ... وَلَا الضَّالِّينَ · آمين»";
            case 4: return "«اللهُ أَكْبَرُ» ← «سُبْحَانَ رَبِّيَ الْعَظِيمِ» (3 مرات) · ظهر مستقيم 90° واليدان على الركبتين";
            case 5: return "«سَمِعَ اللَّهُ لِمَنْ حَمِدَهُ · رَبَّنَا وَلَكَ الْحَمْدُ» · قيام معتدل مطمئن";
            case 6: return "«اللهُ أَكْبَرُ» ← «سُبْحَانَ رَبِّيَ الْأَعْلَى» (3 مرات) · الجبهة والأنف والكفان والركبتان والقدمان على السجادة";
            case 7: return "«اللهُ أَكْبَرُ» ← «رَبِّ اغْفِرْ لِي وَارْحَمْنِي» · جلوس مطمئن بين السجدتين";
            case 8: return "«اللهُ أَكْبَرُ» ← «سُبْحَانَ رَبِّيَ الْأَعْلَى» (3 مرات) · السجدة الثانية بطمأنينة";
            case 9: return "«التَّحِيَّاتُ لِلَّهِ وَالصَّلَوَاتُ وَالطَّيِّبَاتُ... أَشْهَدُ أَنْ لَا إِلَٰهَ إِلَّا اللَّهُ وَأَشْهَدُ أَنَّ مُحَمَّدًا عَبْدُهُ وَرَسُولُهُ»";
            case 10: return "التحيات كاملة + «اللَّهُمَّ صَلِّ عَلَى مُحَمَّدٍ وَعَلَى آلِ مُحَمَّدٍ كَمَا صَلَّيْتَ عَلَى إِبْرَاهِيمَ... إِنَّكَ حَمِيدٌ مَجِيدٌ»";
            case 11: return "الالتفات يمينًا: «السَّلَامُ عَلَيْكُمْ وَرَحْمَةُ اللَّهِ»";
            case 12: return "الالتفات يسارًا: «السَّلَامُ عَلَيْكُمْ وَرَحْمَةُ اللَّهِ»";
            case 13: return "«أَسْتَغْفِرُ اللَّهَ (×3) · اللَّهُمَّ أَنْتَ السَّلَامُ وَمِنْكَ السَّلَامُ تَبَارَكْتَ يَا ذَا الْجَلَالِ وَالْإِكْرَامِ»";
            default: return "";
        }
    }

    private Button makeBtn(String label, int fill, int stroke, int textCol, float sp) {
        Button b = new Button(getContext());
        b.setText(label);
        b.setTextColor(textCol);
        b.setTextSize(sp);
        b.setTypeface(Typeface.DEFAULT_BOLD);
        b.setAllCaps(false);
        b.setSingleLine(true);
        b.setBackground(pillBg(fill, stroke, 12));
        return b;
    }

    private GradientDrawable pillBg(int fill, int stroke, int radiusDp) {
        GradientDrawable g = new GradientDrawable();
        g.setColor(fill);
        g.setCornerRadius(radiusDp * dp);
        if ((stroke >>> 24) > 0) g.setStroke(Math.max(1, d(1)), stroke);
        return g;
    }

    private LinearLayout.LayoutParams wrap(int l, int t, int r, int b) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.setMargins(l, t, r, b);
        return lp;
    }

    private int d(int v) { return Math.round(v * dp); }
}
