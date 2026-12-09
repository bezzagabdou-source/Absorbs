package dz.elbahdja.algiers;

import android.app.Dialog;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.os.Handler;
import android.os.Looper;
import android.text.TextUtils;
import android.util.LruCache;
import android.view.Gravity;
import android.view.HapticFeedbackConstants;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.HorizontalScrollView;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * v9.0.0 "EL HOUMA REALISM" — Ultra-polished Native Android Glassmorphic Modals:
 *  1) حانوت عمي عمر (Hanout Ammi Omar): 14 authentic 100% Algerian everyday products with
 *     high-detail photography, live DZD/HP/Stamina/Rym counters, and LIVE offline human-voice
 *     LAMA ↔ عمي عمر Arabic/Darija dialogue with bilingual subtitles!
 *  2) معرض المركبات (Algiers Vehicle Showroom): Visual 3D PBR preview cards for Yamaha TMAX 560,
 *     VMS Driver 150, VMS Coxi 115, VMS Jockey 125 + 3 bonus CC0 bikes & 30 Algerian cars — 1-tap SPAWN!
 *  3) الأسلحة والمعدات (Weapon Armory): Visual cards for Krondari Knife, 9mm Pistol (+ 1-tap Ammo Buy),
 *     RYM 16 Algerian Cigarettes, and Unarmed — 1-tap EQUIP!
 *
 * Strictly 100% native Android views, zero WebView, zero Google TTS SDK.
 */
public final class AlgiersShowroomDialogs {

    public interface Host {
        float[] getTelemetry();
        void applySetting(int key, float value);
        AlgiersAudioManager getAudio();
        void showSubtitle(String ar, String en, boolean highlight, long durationMs);
    }

    private static final LruCache<String, Bitmap> IMG_CACHE = new LruCache<String, Bitmap>(32) {
        @Override protected int sizeOf(String key, Bitmap value) { return 1; }
    };

    private static Bitmap loadShopBitmap(Context ctx, String assetRel) {
        if (assetRel == null || assetRel.isEmpty()) return null;
        Bitmap cached = IMG_CACHE.get(assetRel);
        if (cached != null && !cached.isRecycled()) return cached;
        try (InputStream is = ctx.getAssets().open(assetRel)) {
            BitmapFactory.Options opts = new BitmapFactory.Options();
            opts.inPreferredConfig = Bitmap.Config.RGB_565;
            Bitmap bmp = BitmapFactory.decodeStream(is, null, opts);
            if (bmp != null) IMG_CACHE.put(assetRel, bmp);
            return bmp;
        } catch (Exception ignored) {
            return null;
        }
    }

    private static GradientDrawable makeCardBg(int fill, int stroke, float radiusPx, float strokePx) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(radiusPx);
        if (strokePx > 0f) d.setStroke(Math.max(1, Math.round(strokePx)), stroke);
        return d;
    }

    private static GradientDrawable makeGradBg(int cTop, int cBot, int stroke, float radiusPx, float strokePx) {
        GradientDrawable d = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[]{cTop, cBot});
        d.setCornerRadius(radiusPx);
        if (strokePx > 0f) d.setStroke(Math.max(1, Math.round(strokePx)), stroke);
        return d;
    }

    private static Dialog createImmersiveDialog(Context ctx, View content, int wPct, int hPct) {
        Dialog dlg = new Dialog(ctx);
        dlg.requestWindowFeature(Window.FEATURE_NO_TITLE);
        dlg.setContentView(content);
        dlg.setCanceledOnTouchOutside(true);
        Window win = dlg.getWindow();
        if (win != null) {
            win.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
            win.setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN);
            int sw = ctx.getResources().getDisplayMetrics().widthPixels;
            int sh = ctx.getResources().getDisplayMetrics().heightPixels;
            win.setLayout(sw * wPct / 100, sh * hPct / 100);
            win.setGravity(Gravity.CENTER);
            win.getDecorView().setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    | View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        }
        return dlg;
    }

    private static int dp(Context ctx, float v) {
        return Math.round(v * ctx.getResources().getDisplayMetrics().density);
    }

    // =========================================================================
    // 1) حانوت عمي عمر — HANOUT AMMI OMAR (14 Authentic Algerian Products + Voice)
    // =========================================================================
    private static final class HanoutItem {
        final int idx;
        final int cat; // 1=drinks, 2=hot food, 3=snacks/dairy, 4=cafe/cigs
        final String nameAr, nameEn, brandAr, asset, badge;
        final int priceDzd, hp, stam, cigs;
        HanoutItem(int idx, int cat, String nameAr, String nameEn, String brandAr,
                   String asset, String badge, int priceDzd, int hp, int stam, int cigs) {
            this.idx = idx; this.cat = cat; this.nameAr = nameAr; this.nameEn = nameEn;
            this.brandAr = brandAr; this.asset = asset; this.badge = badge;
            this.priceDzd = priceDzd; this.hp = hp; this.stam = stam; this.cigs = cigs;
        }
    }

    private static final HanoutItem[] HANOUT_CATALOG = {
        new HanoutItem(0,  1, "سيلكتو تفاح بارد",      "Selecto 1L (Cold)",       "حمود بوعلام · 1878",   "textures/shop/prod_selecto.jpg",    "🔥 الأكثر طلباً", 150, 25, 30, 0),
        new HanoutItem(1,  1, "حمود البيضاء",          "Hamoud La Blanche",       "حمود بوعلام · الجزائر","textures/shop/prod_hamoud.jpg",     "❄️ مثلّجة",       140, 25, 35, 0),
        new HanoutItem(2,  1, "ماء معدني إيفري",       "Ifri Mineral Water 1.5L", "بجاية · جرجرة",        "textures/shop/prod_ifri.jpg",       "💧 طبيعي",        60,  20, 45, 0),
        new HanoutItem(3,  1, "عصير رامي برتقال",      "Ramy Juice Orange",       "رامي · صناعة جزائرية", "textures/shop/prod_ramy.jpg",       "🍊 طازج",         130, 30, 40, 0),
        new HanoutItem(4,  3, "كانديا شوكو",           "Candia Choco 1L",         "تريفل · الجزائر",      "textures/shop/prod_candia.jpg",     "🍫 لذيذ",         190, 40, 35, 0),
        new HanoutItem(5,  3, "ياغورت صومام",          "Soummam Yogurt Pack",     "أقبو · صومام",         "textures/shop/prod_soummam.jpg",    "🥛 أصلي",         55,  25, 20, 0),
        new HanoutItem(6,  3, "بيمو قوفريط وشكولاطة",  "BIMO Wafer & Biscuits",   "بيمو · منذ 1982",      "textures/shop/prod_bimo.jpg",       "⭐ كلاسيكي",      70,  20, 30, 0),
        new HanoutItem(7,  3, "شيبس محبوبي حار",       "Algerian Crispy Chips",   "سناك الحومة 100%",     "textures/shop/prod_chips.jpg",      "🌶️ مقرمش",        80,  22, 22, 0),
        new HanoutItem(8,  3, "كريمة المرجان بالبندق", "El Mordjene CEBON",       "سيبون · عالمية!",      "textures/shop/prod_elmordjene.jpg", "👑 فاخرة",        550, 85, 80, 0),
        new HanoutItem(9,  2, "كارانطيطا بالكمون",     "Hot Garantita Sandwich",  "سخونة بالهريسة",       "textures/shop/prod_garantita.jpg",  "🔥 سخونة",        100, 55, 35, 0),
        new HanoutItem(10, 2, "محاجب حارين",           "Spicy Mhajeb (x2)",       "بصل وطماطم وهريسة",    "textures/shop/prod_mhajeb.jpg",     "🌶️ تفور!",        160, 70, 45, 0),
        new HanoutItem(11, 2, "كاشير وفرماج في مطلوع", "Kachir & Cheese Baguette","فطور ولاد الحومة",     "textures/shop/prod_kachir.jpg",     "🥖 مشبع",         150, 65, 40, 0),
        new HanoutItem(12, 4, "أتاي بالنعناع وقهوة",   "Mint Tea & Espresso",     "قهوة البهجة مضبوطة",   "textures/shop/prod_cafe_atay.jpg",  "⚡ طاقة 100%",    120, 20, 100, 0),
        new HanoutItem(13, 4, "دخان ريم 16 (باكي)",    "RYM 16 Algerian Pack",    "SNTA · +5 سجائر",      "textures/shop/prod_cig_rym.jpg",    "🚬 +5 سجائر",     320, 5,  15, 5),
    };

    public static void openHanoutAmmiOmar(Context ctx, Host host) {
        final Handler ui = new Handler(Looper.getMainLooper());
        final int[] activeCat = {0};

        LinearLayout root = new LinearLayout(ctx);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        root.setPadding(dp(ctx, 14), dp(ctx, 12), dp(ctx, 14), dp(ctx, 12));
        root.setBackground(makeGradBg(0xF6071812, 0xF80A141E, 0xFFFACA16, dp(ctx, 18), dp(ctx, 2)));

        // ---- Top Banner Header ----
        LinearLayout header = new LinearLayout(ctx);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.setPadding(dp(ctx, 12), dp(ctx, 8), dp(ctx, 12), dp(ctx, 8));
        header.setBackground(makeGradBg(0xEE005B2E, 0xEE003D1F, 0xBBFACA16, dp(ctx, 13), dp(ctx, 1.3f)));

        LinearLayout titleCol = new LinearLayout(ctx);
        titleCol.setOrientation(LinearLayout.VERTICAL);
        TextView tvTitle = new TextView(ctx);
        tvTitle.setText("🏪  حانوت عمي عمر  ·  HANOUT AMMI OMAR");
        tvTitle.setTextColor(0xFFFDF7D0);
        tvTitle.setTextSize(16.5f);
        tvTitle.setTypeface(null, Typeface.BOLD);
        TextView tvSub = new TextView(ctx);
        tvSub.setText("منتجات جزائرية أصلية 100% · باب الوادي · المدنية · الحراش · كلش بارد وسخون!");
        tvSub.setTextColor(0xFFA8F2C8);
        tvSub.setTextSize(10.5f);
        titleCol.addView(tvTitle);
        titleCol.addView(tvSub);
        header.addView(titleCol, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        // Close button
        TextView btnClose = new TextView(ctx);
        btnClose.setText("✕  خروج");
        btnClose.setTextColor(Color.WHITE);
        btnClose.setTextSize(11.5f);
        btnClose.setTypeface(null, Typeface.BOLD);
        btnClose.setPadding(dp(ctx, 12), dp(ctx, 6), dp(ctx, 12), dp(ctx, 6));
        btnClose.setBackground(makeCardBg(0xCCB81D24, 0xFFFF9A9E, dp(ctx, 9), dp(ctx, 1)));
        header.addView(btnClose);
        root.addView(header, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        // ---- Live Stats Strip (DZD, HP, Stamina, Rym Cigarettes) ----
        LinearLayout statBar = new LinearLayout(ctx);
        statBar.setOrientation(LinearLayout.HORIZONTAL);
        statBar.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams statLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        statLp.topMargin = dp(ctx, 7);
        TextView tvDzd  = makeStatBadge(ctx, "💰 0 دج", 0xCC2C2206, 0xFFFACA16);
        TextView tvHp   = makeStatBadge(ctx, "❤️ 100%", 0xCC300C12, 0xFFFF6B7A);
        TextView tvStam = makeStatBadge(ctx, "⚡ 100%", 0xCC0A293C, 0xFF4CD8FF);
        TextView tvCigs = makeStatBadge(ctx, "🚬 0",    0xCC251C12, 0xFFFFAE42);
        statBar.addView(tvDzd,  new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.3f));
        addHSpacer(ctx, statBar, 6);
        statBar.addView(tvHp,   new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        addHSpacer(ctx, statBar, 6);
        statBar.addView(tvStam, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        addHSpacer(ctx, statBar, 6);
        statBar.addView(tvCigs, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 0.9f));
        root.addView(statBar, statLp);

        // ---- Live Human-Voice LAMA ↔ عمي عمر Conversation Bubble ----
        LinearLayout voiceBox = new LinearLayout(ctx);
        voiceBox.setOrientation(LinearLayout.HORIZONTAL);
        voiceBox.setGravity(Gravity.CENTER_VERTICAL);
        voiceBox.setPadding(dp(ctx, 10), dp(ctx, 7), dp(ctx, 10), dp(ctx, 7));
        voiceBox.setBackground(makeCardBg(0xDD0D241C, 0xCC3CF298, dp(ctx, 11), dp(ctx, 1.2f)));
        LinearLayout.LayoutParams vbLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        vbLp.topMargin = dp(ctx, 7);

        TextView tvAvatar = new TextView(ctx);
        tvAvatar.setText("🎙️");
        tvAvatar.setTextSize(20f);
        tvAvatar.setPadding(dp(ctx, 6), 0, dp(ctx, 6), 0);
        voiceBox.addView(tvAvatar);

        LinearLayout vTextCol = new LinearLayout(ctx);
        vTextCol.setOrientation(LinearLayout.VERTICAL);
        TextView tvSpeaker = new TextView(ctx);
        tvSpeaker.setText("لاما · LAMA  (محادثة صوتية حقيقية 🔊)");
        tvSpeaker.setTextColor(0xFFFACA16);
        tvSpeaker.setTextSize(10f);
        tvSpeaker.setTypeface(null, Typeface.BOLD);
        TextView tvLineAr = new TextView(ctx);
        tvLineAr.setText("«السلام عليكم عمي عمر، واش راك لاباس؟ جيت نقضي شوية صوالح من الحانوت.»");
        tvLineAr.setTextColor(Color.WHITE);
        tvLineAr.setTextSize(11.5f);
        tvLineAr.setMaxLines(2);
        tvLineAr.setEllipsize(TextUtils.TruncateAt.END);
        TextView tvLineEn = new TextView(ctx);
        tvLineEn.setText("Salam Ammi Omar, how are you? Came to grab a few things from the shop.");
        tvLineEn.setTextColor(0xFF9ACBB2);
        tvLineEn.setTextSize(9.2f);
        tvLineEn.setMaxLines(1);
        tvLineEn.setEllipsize(TextUtils.TruncateAt.END);
        vTextCol.addView(tvSpeaker);
        vTextCol.addView(tvLineAr);
        vTextCol.addView(tvLineEn);
        voiceBox.addView(vTextCol, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView btnTalk = new TextView(ctx);
        btnTalk.setText("🗣️ تكلم");
        btnTalk.setTextColor(Color.WHITE);
        btnTalk.setTextSize(10.5f);
        btnTalk.setTypeface(null, Typeface.BOLD);
        btnTalk.setPadding(dp(ctx, 10), dp(ctx, 6), dp(ctx, 10), dp(ctx, 6));
        btnTalk.setBackground(makeCardBg(0xCC007E42, 0xFF72FFB2, dp(ctx, 8), dp(ctx, 1)));
        btnTalk.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            host.applySetting(NativeBridge.SET_HANOUT_EVENT, 2f);
        });
        voiceBox.addView(btnTalk);
        root.addView(voiceBox, vbLp);

        // ---- Category Filter Chips ----
        String[] catLabels = {"🛒 الكل (14)", "🥤 مشروبات باردة", "🔥 أكل سخون", "🍫 سناك وحليب", "☕ أتاي ودخان"};
        HorizontalScrollView catScroll = new HorizontalScrollView(ctx);
        catScroll.setHorizontalScrollBarEnabled(false);
        LinearLayout catRow = new LinearLayout(ctx);
        catRow.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout.LayoutParams catLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        catLp.topMargin = dp(ctx, 7);
        catScroll.addView(catRow);
        root.addView(catScroll, catLp);

        // ---- Scrollable 2-Column Photo Product Grid ----
        ScrollView scroll = new ScrollView(ctx);
        scroll.setVerticalScrollBarEnabled(true);
        LinearLayout grid = new LinearLayout(ctx);
        grid.setOrientation(LinearLayout.VERTICAL);
        grid.setPadding(0, dp(ctx, 6), 0, dp(ctx, 6));
        scroll.addView(grid);
        LinearLayout.LayoutParams scLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f);
        scLp.topMargin = dp(ctx, 4);
        root.addView(scroll, scLp);

        final Runnable refreshStats = () -> {
            float[] t = host.getTelemetry();
            long dzd = t.length > 105 ? Math.round(t[105]) : 0L;
            int hp   = t.length > 17  ? Math.max(0, Math.min(100, Math.round(t[17]))) : 100;
            int st   = t.length > 18  ? Math.max(0, Math.min(100, Math.round(t[18]))) : 100;
            int cigs = t.length > 190 ? Math.max(0, Math.round(t[190])) : 0;
            tvDzd.setText(String.format(Locale.US, "💰 %,d دج", dzd));
            tvHp.setText(String.format(Locale.US, "❤️ صحة %d%%", hp));
            tvStam.setText(String.format(Locale.US, "⚡ طاقة %d%%", st));
            tvCigs.setText(String.format(Locale.US, "🚬 ريم: %d", cigs));
        };

        final Runnable[] rebuildGrid = new Runnable[1];
        rebuildGrid[0] = () -> {
            catRow.removeAllViews();
            for (int ci = 0; ci < catLabels.length; ci++) {
                final int fci = ci;
                boolean sel = (activeCat[0] == ci);
                TextView chip = new TextView(ctx);
                chip.setText(catLabels[ci]);
                chip.setTextColor(sel ? 0xFF06160E : 0xFFDFF6E8);
                chip.setTextSize(10.8f);
                chip.setTypeface(null, sel ? Typeface.BOLD : Typeface.NORMAL);
                chip.setPadding(dp(ctx, 12), dp(ctx, 5), dp(ctx, 12), dp(ctx, 5));
                chip.setBackground(makeCardBg(sel ? 0xFFFACA16 : 0xAA0C221A, sel ? 0xFFFFFFFF : 0x8838B87C, dp(ctx, 14), dp(ctx, 1)));
                chip.setOnClickListener(v -> {
                    activeCat[0] = fci;
                    rebuildGrid[0].run();
                });
                LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
                lp.setMarginEnd(dp(ctx, 6));
                catRow.addView(chip, lp);
            }

            grid.removeAllViews();
            List<HanoutItem> list = new ArrayList<>();
            for (HanoutItem it : HANOUT_CATALOG) {
                if (activeCat[0] == 0 || it.cat == activeCat[0]) list.add(it);
            }
            int cols = ctx.getResources().getDisplayMetrics().widthPixels > dp(ctx, 760) ? 3 : 2;
            for (int i = 0; i < list.size(); i += cols) {
                LinearLayout row = new LinearLayout(ctx);
                row.setOrientation(LinearLayout.HORIZONTAL);
                LinearLayout.LayoutParams rLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
                rLp.bottomMargin = dp(ctx, 8);
                for (int c = 0; c < cols; c++) {
                    if (c > 0) addHSpacer(ctx, row, 8);
                    if (i + c < list.size()) {
                        row.addView(buildHanoutCard(ctx, host, list.get(i + c), ui, refreshStats),
                                new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
                    } else {
                        row.addView(new View(ctx), new LinearLayout.LayoutParams(0, 1, 1f));
                    }
                }
                grid.addView(row, rLp);
            }
        };

        refreshStats.run();
        rebuildGrid[0].run();

        final Dialog dlg = createImmersiveDialog(ctx, root, 94, 92);

        // Live sync speaking bar with native offline human voice audio events!
        final AlgiersAudioManager audio = host.getAudio();
        final AlgiersAudioManager.HanoutVoiceListener vl = (code, speaker, ar, en) -> ui.post(() -> {
            boolean isLama = speaker.contains("LAMA");
            tvAvatar.setText(isLama ? "🐊" : "🧔🏻‍♂️");
            tvSpeaker.setText(speaker + "  ·  🔊 صوت بشري مباشر");
            tvSpeaker.setTextColor(isLama ? 0xFF56E8A2 : 0xFFFACA16);
            tvLineAr.setText("«" + ar + "»");
            tvLineEn.setText(en);
            voiceBox.setBackground(makeCardBg(
                    isLama ? 0xDD0B2A20 : 0xDD241D0B,
                    isLama ? 0xFF42F09B : 0xFFFACA16,
                    dp(ctx, 11), dp(ctx, 1.4f)));
        });
        if (audio != null) audio.setHanoutVoiceListener(vl);

        // Periodic live telemetry refresh while dialog is open
        final boolean[] alive = {true};
        final Runnable ticker = new Runnable() {
            @Override public void run() {
                if (!alive[0] || !dlg.isShowing()) return;
                refreshStats.run();
                ui.postDelayed(this, 350L);
            }
        };
        ui.postDelayed(ticker, 300L);

        // Automatic natural Algerian human-voice conversation when entering the shop:
        // 0.0s: Shop bell + LAMA "السلام عليكم عمي عمر..."
        // 4.1s: Ammi Omar warm reply "وعليكم السلام وليدي لاما، مرحبا بيك في حانوت عمي عمر!..."
        host.applySetting(NativeBridge.SET_HANOUT_EVENT, 1f);
        final Runnable omarReply = () -> {
            if (alive[0] && dlg.isShowing()) {
                host.applySetting(NativeBridge.SET_HANOUT_EVENT, 2f);
            }
        };
        ui.postDelayed(omarReply, 4100L);

        btnClose.setOnClickListener(v -> dlg.dismiss());
        dlg.setOnDismissListener(d -> {
            alive[0] = false;
            ui.removeCallbacks(omarReply);
            ui.removeCallbacks(ticker);
            if (audio != null) audio.setHanoutVoiceListener(null);
            // Warm goodbye voice exchange on leaving the Hanout!
            host.applySetting(NativeBridge.SET_HANOUT_EVENT, 4f);
            ui.postDelayed(() -> host.applySetting(NativeBridge.SET_HANOUT_EVENT, 3f), 3200L);
        });
        dlg.show();
    }

    private static View buildHanoutCard(Context ctx, Host host, HanoutItem it, Handler ui, Runnable refreshStats) {
        LinearLayout card = new LinearLayout(ctx);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(makeGradBg(0xEE0E221D, 0xEE08141A, 0x8838B07C, dp(ctx, 12), dp(ctx, 1.1f)));
        card.setPadding(dp(ctx, 6), dp(ctx, 6), dp(ctx, 6), dp(ctx, 7));

        // Product photo box + corner price & tag pills
        FrameLayout imgBox = new FrameLayout(ctx);
        ImageView iv = new ImageView(ctx);
        iv.setScaleType(ImageView.ScaleType.CENTER_CROP);
        Bitmap bmp = loadShopBitmap(ctx, it.asset);
        if (bmp != null) iv.setImageBitmap(bmp);
        else iv.setBackgroundColor(0xFF153028);
        imgBox.addView(iv, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(ctx, 88)));

        TextView tvBadge = new TextView(ctx);
        tvBadge.setText(it.badge);
        tvBadge.setTextColor(Color.WHITE);
        tvBadge.setTextSize(8.5f);
        tvBadge.setTypeface(null, Typeface.BOLD);
        tvBadge.setPadding(dp(ctx, 6), dp(ctx, 2), dp(ctx, 6), dp(ctx, 2));
        tvBadge.setBackground(makeCardBg(0xCC005E30, 0xAA66FFB2, dp(ctx, 6), dp(ctx, 0.8f)));
        FrameLayout.LayoutParams bLp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        bLp.gravity = Gravity.TOP | Gravity.START;
        bLp.setMargins(dp(ctx, 4), dp(ctx, 4), dp(ctx, 4), dp(ctx, 4));
        imgBox.addView(tvBadge, bLp);

        TextView tvPrice = new TextView(ctx);
        tvPrice.setText(it.priceDzd + " دج");
        tvPrice.setTextColor(0xFF0A140E);
        tvPrice.setTextSize(9.8f);
        tvPrice.setTypeface(null, Typeface.BOLD);
        tvPrice.setPadding(dp(ctx, 7), dp(ctx, 2), dp(ctx, 7), dp(ctx, 2));
        tvPrice.setBackground(makeCardBg(0xFFFACA16, 0xFFFFFFFF, dp(ctx, 6), dp(ctx, 0.8f)));
        FrameLayout.LayoutParams pLp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        pLp.gravity = Gravity.BOTTOM | Gravity.END;
        pLp.setMargins(dp(ctx, 4), dp(ctx, 4), dp(ctx, 4), dp(ctx, 4));
        imgBox.addView(tvPrice, pLp);

        card.addView(imgBox, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(ctx, 88)));

        // Product titles
        TextView tvName = new TextView(ctx);
        tvName.setText(it.nameAr);
        tvName.setTextColor(Color.WHITE);
        tvName.setTextSize(11.8f);
        tvName.setTypeface(null, Typeface.BOLD);
        tvName.setMaxLines(1);
        tvName.setEllipsize(TextUtils.TruncateAt.END);
        tvName.setPadding(dp(ctx, 2), dp(ctx, 4), dp(ctx, 2), 0);
        card.addView(tvName);

        TextView tvBrand = new TextView(ctx);
        tvBrand.setText(it.brandAr + " · " + it.nameEn);
        tvBrand.setTextColor(0xFF8CC4AC);
        tvBrand.setTextSize(8.8f);
        tvBrand.setMaxLines(1);
        tvBrand.setEllipsize(TextUtils.TruncateAt.END);
        tvBrand.setPadding(dp(ctx, 2), 0, dp(ctx, 2), dp(ctx, 3));
        card.addView(tvBrand);

        // Stat boost line
        StringBuilder sb = new StringBuilder();
        if (it.hp > 0) sb.append("❤️ +").append(it.hp).append("   ");
        if (it.stam > 0) sb.append("⚡ +").append(it.stam);
        if (it.cigs > 0) sb.append("   🚬 +").append(it.cigs);
        TextView tvBoost = new TextView(ctx);
        tvBoost.setText(sb.toString().trim());
        tvBoost.setTextColor(0xFF7CE8FF);
        tvBoost.setTextSize(9.2f);
        tvBoost.setPadding(dp(ctx, 2), 0, dp(ctx, 2), dp(ctx, 4));
        card.addView(tvBoost);

        // 1-Tap BUY button
        TextView btnBuy = new TextView(ctx);
        btnBuy.setText("🛒  شراء الآن  ·  " + it.priceDzd + " DA");
        btnBuy.setTextColor(Color.WHITE);
        btnBuy.setTextSize(10.5f);
        btnBuy.setTypeface(null, Typeface.BOLD);
        btnBuy.setGravity(Gravity.CENTER);
        btnBuy.setPadding(dp(ctx, 6), dp(ctx, 6), dp(ctx, 6), dp(ctx, 6));
        btnBuy.setBackground(makeCardBg(0xDD008444, 0xFF72FFB2, dp(ctx, 8), dp(ctx, 1)));
        btnBuy.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            float[] t = host.getTelemetry();
            long dzd = t.length > 105 ? Math.round(t[105]) : 0L;
            host.applySetting(NativeBridge.SET_HANOUT_BUY, it.idx);
            if (dzd >= it.priceDzd) {
                btnBuy.setText("✅ بصحتك! (" + it.nameAr + ")");
                btnBuy.setBackground(makeCardBg(0xEE1A7F37, 0xFFFACA16, dp(ctx, 8), dp(ctx, 1.4f)));
                ui.postDelayed(() -> {
                    btnBuy.setText("🛒  شراء الآن  ·  " + it.priceDzd + " DA");
                    btnBuy.setBackground(makeCardBg(0xDD008444, 0xFF72FFB2, dp(ctx, 8), dp(ctx, 1)));
                    refreshStats.run();
                }, 950L);
            } else {
                btnBuy.setText("⚠️ رصيدك غير كافي (" + dzd + " دج)");
                btnBuy.setBackground(makeCardBg(0xEE9E1C24, 0xFFFF9A9E, dp(ctx, 8), dp(ctx, 1.2f)));
                ui.postDelayed(() -> {
                    btnBuy.setText("🛒  شراء الآن  ·  " + it.priceDzd + " DA");
                    btnBuy.setBackground(makeCardBg(0xDD008444, 0xFF72FFB2, dp(ctx, 8), dp(ctx, 1)));
                }, 1100L);
            }
        });
        card.addView(btnBuy, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        return card;
    }

    // =========================================================================
    // 2) معرض المركبات — VISUAL VEHICLE & MOTORCYCLE SHOWROOM (v18.0.0: 97 Vehicles!)
    // =========================================================================
    private static final class VehCard {
        final int slot;
        final boolean isMoto;
        final int cat; // 1=Moto, 2=German (BMW/AMG/Audi/VW), 3=Supercar/Muscle/JDM, 4=DZ Street/Classic
        final int paintArgb; // 0 = no swatch (CC0/classic), non-zero = exact 3D metallic paint swatch!
        final String nameAr, nameEn, tag, asset, specLine;
        final int spd, acc, hnd;
        VehCard(int slot, boolean isMoto, String nameAr, String nameEn, String tag,
                String asset, int spd, int acc, int hnd) {
            this(slot, isMoto, isMoto ? 1 : 4, 0, nameAr, nameEn, tag, asset, "", spd, acc, hnd);
        }
        VehCard(int slot, int cat, int paintArgb, String nameAr, String nameEn, String tag,
                String asset, String specLine, int spd, int acc, int hnd) {
            this(slot, false, cat, paintArgb, nameAr, nameEn, tag, asset, specLine, spd, acc, hnd);
        }
        VehCard(int slot, boolean isMoto, int cat, int paintArgb, String nameAr, String nameEn, String tag,
                String asset, String specLine, int spd, int acc, int hnd) {
            this.slot = slot; this.isMoto = isMoto; this.cat = cat; this.paintArgb = paintArgb;
            this.nameAr = nameAr; this.nameEn = nameEn; this.tag = tag; this.asset = asset;
            this.specLine = specLine; this.spd = spd; this.acc = acc; this.hnd = hnd;
        }
    }

    private static final VehCard[] VEHICLES = {
        // ==== v18.0.0 HERO & LEGENDARY FLEET (56 ULTRA-DETAILED 100% OPAQUE CARS · slots 41..96!) ====
        // --- BMW & M Division (10) ---
        new VehCard(41, 2, 0xFF0A6C48, "BMW M4 Competition G82 (@m4abod)", "BMW M4 G82 Isle of Man Green", "👑 نجمة v18 · 🟡 CSL", "textures/shop/car_bmw_m4_g82.jpg", "530 ch · 302 km/h · طروفيزور M", 97, 96, 97),
        new VehCard(42, 2, 0xFF8E969E, "بي إم دبليو M4 CSL رمادي مطفي", "BMW M4 CSL Frozen Brooklyn Grey", "🟡 CSL Laser", "textures/shop/car_bmw_m4_g82.jpg", "551 ch · 307 km/h · كاربون", 98, 97, 98),
        new VehCard(43, 2, 0xFF1248B2, "بي إم دبليو M3 G80 أزرق بورتيماو", "BMW M3 Competition G80 Portimao", "🟡 CSL DRL", "textures/shop/car_bmw_m4_g82.jpg", "510 ch · 290 km/h · xDrive", 95, 95, 96),
        new VehCard(44, 2, 0xFFD0D62A, "بي إم دبليو M3 CS Touring أصفر", "BMW M3 CS Touring Sao Paulo", "🟡 CSL DRL", "textures/shop/car_bmw_m4_g82.jpg", "551 ch · 300 km/h · AWD", 96, 96, 95),
        new VehCard(45, 2, 0xFF1C3E2E, "بي إم دبليو M5 CS F90 أخضر داكن", "BMW M5 CS F90 Frozen Green", "🔥 635 ch · 🟡 CSL", "textures/shop/car_bmw_m4_g82.jpg", "635 ch · 305 km/h · V8 AWD", 98, 98, 94),
        new VehCard(46, 2, 0xFF121418, "بي إم دبليو M8 Competition أسود", "BMW M8 Competition Coupe Black", "🖤 V8 كوبيه", "textures/shop/car_bmw_m4_g82.jpg", "625 ch · 305 km/h · AWD", 98, 97, 93),
        new VehCard(47, 2, 0xFF6EB2DE, "بي إم دبليو M2 G87 أزرق زاندفورت", "BMW M2 G87 Zandvoort Blue", "🏁 دريفت RWD", "textures/shop/car_bmw_m4_g82.jpg", "480 ch · 285 km/h · RWD", 93, 92, 96),
        new VehCard(48, 2, 0xFFCCD2DA, "بي إم دبليو M3 E46 GTR الأسطورة", "BMW M3 E46 GTR Legend", "🏆 أسطورة NFS", "textures/shop/car_bmw_m4_g82.jpg", "450 ch · 295 km/h · V8", 94, 92, 97),
        new VehCard(49, 2, 0xFFBC141C, "بي إم دبليو M3 E92 V8 أحمر", "BMW M3 E92 V8 Melbourne Red", "🔴 V8 صوت نقي", "textures/shop/car_bmw_m4_g82.jpg", "420 ch · 280 km/h · RWD", 92, 90, 95),
        new VehCard(50, 2, 0xFF181C22, "بي إم دبليو X6 M Mansory", "BMW X6 M Competition Mansory", "💎 SUV مانسوري", "textures/shop/car_amg_g63.jpg", "625 ch · 290 km/h · AWD", 93, 92, 86),
        // --- Mercedes-AMG & Maybach (8) ---
        new VehCard(51, 2, 0xFF14161A, "مرسيدس G63 Brabus 800 أسود", "Mercedes-AMG G63 Brabus 800", "👑 برابوس 800", "textures/shop/car_amg_g63.jpg", "799 ch · 240 km/h · V8 4x4", 90, 94, 83),
        new VehCard(52, 2, 0xFFC4CAD2, "مرسيدس AMG C63 S كوبيه فضي", "Mercedes-AMG C63 S Coupe", "⚡ V8 BiTurbo", "textures/shop/car_bmw_m4_g82.jpg", "510 ch · 290 km/h · RWD", 95, 93, 92),
        new VehCard(53, 2, 0xFF146072, "مرسيدس AMG GT 63 S E-Perf", "Mercedes-AMG GT 63 S E-Perf", "🔥 843 ch", "textures/shop/car_bmw_m4_g82.jpg", "843 ch · 316 km/h · AWD", 99, 99, 93),
        new VehCard(54, 2, 0xFFE4BA1C, "مرسيدس AMG A45 S أصفر", "Mercedes-AMG A45 S 4MATIC+", "⚡ هاتشباك نار", "textures/shop/car_golf7.jpg", "421 ch · 270 km/h · 4MATIC", 92, 94, 95),
        new VehCard(55, 2, 0xFFE6E8EA, "مرسيدس AMG CLS 63 S أبيض لؤلؤي", "Mercedes-AMG CLS 63 S Pearl", "✨ VIP الجزائر", "textures/shop/car_symbol.jpg", "585 ch · 300 km/h · V8", 96, 94, 90),
        new VehCard(56, 2, 0xFF3E444C, "مرسيدس AMG E63 S Final Ed.", "Mercedes-AMG E63 S Final Ed.", "🖤 إصدار أخير", "textures/shop/car_vip_black.jpg", "612 ch · 300 km/h · AWD", 96, 96, 91),
        new VehCard(57, 2, 0xFFE05C12, "مرسيدس AMG GT Black Series", "Mercedes-AMG GT Black Series", "🏁 حلبات · 🟡 DRL", "textures/shop/car_supercar_lambo.jpg", "730 ch · 325 km/h · جناح GT", 99, 98, 97),
        new VehCard(58, 2, 0xFF621422, "مرسيدس مايباخ S680 V12", "Mercedes-Maybach S680 V12", "👑 فخامة ملكية", "textures/shop/car_vip_black.jpg", "612 ch · 250 km/h · V12", 91, 90, 86),
        // --- Audi RS (6) ---
        new VehCard(59, 2, 0xFF767C82, "أودي RS6 Avant C8 رمادي ناردو", "Audi RS6 Avant Performance C8", "🔥 عائلية صاروخ", "textures/shop/car_turbo_black.jpg", "630 ch · 305 km/h · Quattro", 97, 96, 93),
        new VehCard(60, 2, 0xFF3EBA34, "أودي RS3 8Y أخضر كيالامي", "Audi RS3 Sportback Kyalami Green", "🟢 5 سيلندر", "textures/shop/car_golf7.jpg", "400 ch · 290 km/h · Quattro", 94, 95, 95),
        new VehCard(61, 2, 0xFF521A76, "أودي RS7 C8 بنفسجي ميرلين", "Audi RS7 Sportback Merlin Purple", "💜 كوبيه 4 أبواب", "textures/shop/car_sedan_blue.jpg", "630 ch · 305 km/h · Quattro", 97, 96, 93),
        new VehCard(62, 2, 0xFF1A6CD4, "أودي R8 V10 Performance", "Audi R8 V10 Performance", "🏎️ V10 أزرق", "textures/shop/car_hyper_blue.jpg", "620 ch · 331 km/h · Quattro", 99, 97, 97),
        new VehCard(63, 2, 0xFF181A1E, "أودي RS Q8 Mansory أسود", "Audi RS Q8 Mansory Satin Black", "🖤 SUV وحش", "textures/shop/car_amg_g63.jpg", "640 ch · 305 km/h · Quattro", 95, 94, 88),
        new VehCard(64, 2, 0xFFC61820, "أودي S3 سيدان أحمر تانغو", "Audi S3 Sedan Tango Red", "🔴 سبور 16", "textures/shop/car_clio4.jpg", "333 ch · 250 km/h · Quattro", 89, 90, 93),
        // --- VW & Cupra / SEAT (6) ---
        new VehCard(65, 2, 0xFF1252C6, "غولف 8 R أزرق لابيز 4MOTION", "VW Golf 8 R Lapiz Blue 4MOTION", "💙 ملكة الحومة", "textures/shop/car_golf7.jpg", "333 ch · 270 km/h · 💠 LED", 91, 92, 95),
        new VehCard(66, 2, 0xFFE8EAEC, "غولف 8 GTI كلوب سبورت أبيض", "VW Golf 8 GTI Clubsport White", "⚪ GTI 2025", "textures/shop/car_golf7.jpg", "300 ch · 267 km/h · تيربو", 90, 89, 94),
        new VehCard(67, 2, 0xFF16181C, "غولف 7.5 R أكرابوفيتش أسود", "VW Golf 7.5 R Akrapovic Black", "🖤 أكرابوفيتش", "textures/shop/car_turbo_black.jpg", "310 ch · 268 km/h · 4MOTION", 90, 91, 95),
        new VehCard(68, 2, 0xFF2C3A48, "كوبرا / سيات ليون VZ300 DZ", "SEAT / Cupra Leon VZ300 DZ", "🔥 محبوبة دزاير", "textures/shop/car_turbo_black.jpg", "300 ch · 250 km/h · نحاسي", 89, 89, 93),
        new VehCard(69, 2, 0xFF1A3E54, "كوبرا فورمينتور VZ5 أزرق بترولي", "Cupra Formentor VZ5 Petrol Blue", "⚡ 5 سيلندر", "textures/shop/car_sedan_blue.jpg", "390 ch · 250 km/h · AWD", 92, 93, 91),
        new VehCard(70, 2, 0xFF687078, "فولكسفاغن تيغوان R-Line 2025", "VW Tiguan R-Line 2025 Dolphin", "🚙 2025 DZ", "textures/shop/car_amg_g63.jpg", "320 ch · 250 km/h · 4MOTION", 88, 87, 88),
        // --- Supercars, Hypercars & Porsche (10) ---
        new VehCard(71, 3, 0xFFEA6010, "لامبورغيني هوراكان STO برتقالي", "Lamborghini Huracan STO", "🧡 V10 سوبركار", "textures/shop/car_supercar_lambo.jpg", "639 ch · 310 km/h · جناح GT", 98, 98, 99),
        new VehCard(72, 3, 0xFF3EC42E, "لامبورغيني أفينتادور SVJ أخضر", "Lamborghini Aventador SVJ", "💚 V12 صاروخ", "textures/shop/car_supercar_lambo.jpg", "770 ch · 352 km/h · AWD", 100, 99, 97),
        new VehCard(73, 3, 0xFFEEBC12, "لامبورغيني أوروس Performante", "Lamborghini Urus Performante", "💛 Super SUV", "textures/shop/car_amg_g63.jpg", "666 ch · 306 km/h · V8 AWD", 96, 95, 90),
        new VehCard(74, 3, 0xFFD41218, "فيراري 488 Pista أحمر روسو", "Ferrari 488 Pista Rosso Corsa", "❤️ إيطالية V8", "textures/shop/car_supercar_lambo.jpg", "721 ch · 340 km/h · خط أبيض", 99, 99, 98),
        new VehCard(75, 3, 0xFFEEC416, "فيراري SF90 Stradale أصفر", "Ferrari SF90 Stradale Giallo", "⚡ 999 ch هايبرد", "textures/shop/car_supercar_lambo.jpg", "999 ch · 340 km/h · 💠 LED", 100, 100, 98),
        new VehCard(76, 3, 0xFFEC7218, "ماكلارين 720S بابايا برتقالي", "McLaren 720S Papaya Spark", "🧡 أيروديناميك", "textures/shop/car_supercar_lambo.jpg", "721 ch · 341 km/h · RWD", 99, 99, 98),
        new VehCard(77, 3, 0xFF125CDA, "بوغاتي شيرون Pur Sport أزرق", "Bugatti Chiron Pur Sport", "👑 W16 · 1500 ch", "textures/shop/car_hyper_blue.jpg", "1500 ch · 350 km/h · 💠 LED", 100, 100, 96),
        new VehCard(78, 3, 0xFFE8ECF0, "كوينيجسيج جيسكو Absolut أبيض", "Koenigsegg Jesko Absolut", "🚀 1625 ch أسرع!", "textures/shop/car_hyper_blue.jpg", "1625 ch · 360 km/h · هايبر", 100, 100, 97),
        new VehCard(79, 3, 0xFFE4E6E8, "بورش 911 GT3 RS (992)", "Porsche 911 GT3 RS (992)", "🏁 ملكة الحلبات", "textures/shop/car_supercar_lambo.jpg", "525 ch · 296 km/h · 4-Dot LED", 97, 96, 100),
        new VehCard(80, 3, 0xFF1A8656, "بورش 911 Turbo S أخضر بايثون", "Porsche 911 Turbo S Python", "💚 0-100 في 2.6ث", "textures/shop/car_bmw_m4_g82.jpg", "650 ch · 330 km/h · AWD", 99, 100, 98),
        // --- American Muscle (5) ---
        new VehCard(81, 3, 0xFF70128A, "دودج تشالنجر SRT Hellcat", "Dodge Challenger SRT Hellcat", "😈 هيلكات 808 ch", "textures/shop/car_jdm_gtr.jpg", "808 ch · 326 km/h · سوبرتشارج", 98, 97, 86),
        new VehCard(82, 3, 0xFFBC161C, "دودج تشارجر SRT Redeye أحمر", "Dodge Charger SRT Redeye", "🔥 V8 أمريكي", "textures/shop/car_clio4.jpg", "808 ch · 327 km/h · 4 أبواب", 98, 97, 87),
        new VehCard(83, 3, 0xFF1472D0, "فورد موستانج شيلبي GT500", "Ford Mustang Shelby GT500", "🐍 شيلبي V8", "textures/shop/car_jdm_gtr.jpg", "771 ch · 290 km/h · خط أبيض", 96, 97, 90),
        new VehCard(84, 3, 0xFFEABA14, "شيفروليه كامارو ZL1 1LE أصفر", "Chevrolet Camaro ZL1 1LE", "💛 بامبلبي GT", "textures/shop/car_supercar_lambo.jpg", "659 ch · 306 km/h · جناح GT", 96, 95, 93),
        new VehCard(85, 3, 0xFF16A8D4, "شيفروليه كورفيت C8 Z06 سماوي", "Chevrolet Corvette C8 Z06", "💎 محرك وسطي", "textures/shop/car_hyper_blue.jpg", "680 ch · 314 km/h · V8", 98, 98, 96),
        // --- JDM Legends (6) ---
        new VehCard(86, 3, 0xFF124CC0, "نيسان GT-R R35 Nismo أزرق", "Nissan GT-R R35 Nismo", "🐉 غودزيلا JDM", "textures/shop/car_jdm_gtr.jpg", "600 ch · 315 km/h · AWD", 98, 99, 96),
        new VehCard(87, 3, 0xFF105CD8, "نيسان سكايلاين R34 V-Spec", "Nissan Skyline GT-R R34 V-Spec", "💙 أسطورة بول", "textures/shop/car_jdm_gtr.jpg", "489 ch · 290 km/h · RB26", 95, 94, 96),
        new VehCard(88, 3, 0xFFE85C12, "تويوتا سوبرا MK4 2JZ برتقالي", "Toyota Supra MK4 Turbo 2JZ", "🧡 2JZ تيربو!", "textures/shop/car_jdm_gtr.jpg", "557 ch · 305 km/h · RWD", 97, 95, 93),
        new VehCard(89, 3, 0xFFE0E2E4, "تويوتا GR سوبرا A90 أبيض مطفي", "Toyota GR Supra A90 Matte", "🤍 🟡 DRL", "textures/shop/car_jdm_gtr.jpg", "387 ch · 275 km/h · RWD", 92, 92, 94),
        new VehCard(90, 3, 0xFFCC181E, "مازدا RX-7 FD3S Spirit R أحمر", "Mazda RX-7 FD3S Spirit R", "❤️ دريفت ياباني", "textures/shop/car_jdm_gtr.jpg", "360 ch · 278 km/h · روتاري", 92, 91, 97),
        new VehCard(91, 3, 0xFF1044BA, "سوبارو إمبريزا WRX STI رالي", "Subaru Impreza WRX STI Rally", "🏁 جنوط ذهبية", "textures/shop/car_jdm_gtr.jpg", "340 ch · 265 km/h · AWD", 90, 91, 95),
        // --- Modern Algerian Street & Luxury 4x4 (5) ---
        new VehCard(92, 4, 0xFFE4B616, "بيجو 208 GT 2025 (DZ)", "Peugeot 208 GT 2025 (DZ)", "🦁 أنياب LED", "textures/shop/car_peugeot208.jpg", "156 ch · 215 km/h · 16 DZ", 83, 82, 92),
        new VehCard(93, 4, 0xFFEC7C12, "رونو ميغان 4 RS Trophy برتقالي", "Renault Megane 4 RS Trophy", "🧡 🟡 DRL سبور", "textures/shop/car_clio4.jpg", "300 ch · 260 km/h · Trophy", 90, 89, 95),
        new VehCard(94, 4, 0xFF184838, "رانج روفر SV أخضر ملكي", "Range Rover SV Autobiography", "👑 VIP 4x4", "textures/shop/car_amg_g63.jpg", "615 ch · 261 km/h · AWD", 91, 90, 86),
        new VehCard(95, 4, 0xFFC2A87E, "فورد F-150 رابتور R الصحراء", "Ford F-150 Raptor R Sahara", "🏜️ بيك أب 710 ch", "textures/shop/car_amg_g63.jpg", "710 ch · 210 km/h · 4x4", 88, 92, 82),
        new VehCard(96, 4, 0xFF9A101E, "ألفا روميو جوليا كوادريفوليو", "Alfa Romeo Giulia Quadrifoglio", "🍀 V6 إيطالي", "textures/shop/car_clio4.jpg", "519 ch · 307 km/h · RWD", 96, 95, 96),

        // ---- MOTORCYCLES (7) — Real photorealistic studio vehicle photographs ----
        new VehCard(0,  true, "ياماها TMAX 560 Tech MAX", "Yamaha TMAX 560 Tech MAX",      "⭐ ملك العاصمة",  "textures/shop/moto_tmax.jpg",      96, 94, 92),
        new VehCard(34, true, "سكوتر درايفر 150",         "VMS Driver 150 GT",             "🛵 أصلي 16",     "textures/shop/moto_driver.jpg",    74, 78, 95),
        new VehCard(35, true, "سكوتر كوكسي 115",          "VMS Coxi / Cuxi 115",           "🛵 حومة 16",     "textures/shop/moto_coxi.jpg",      68, 74, 98),
        new VehCard(36, true, "سكوتر جوكي 125",           "VMS Jockey / JOC-i 125",        "🛵 شبابية",      "textures/shop/moto_jockey.jpg",    72, 80, 96),
        new VehCard(31, true, "دراجة رياضية زرقاء",       "Algiers Blue Sportbike",        "🏍️ رياضية",      "textures/shop/moto_jockey.jpg",    94, 92, 86),
        new VehCard(32, true, "دراجة الأمن الوطني DGSN",  "DGSN Police Motorcycle",        "🚓 أمن 1548",    "textures/shop/moto_police.jpg",    88, 86, 89),
        new VehCard(33, true, "سكوتر مديني أسود",         "Urban Matte Black Scooter",     "🛵 حومة",        "textures/shop/moto_coxi.jpg",      66, 72, 95),
        new VehCard(97, true, "ياماها R1 آيكون بلو 2021",  "Yamaha YZF-R1 Icon Blue",       "👑 فورزا هايبر · ٢٠٠ حصان", "textures/shop/moto_r1.jpg",    100, 99, 82),
        new VehCard(98, true, "كاواساكي ZX-10R KRT 2021", "Kawasaki Ninja ZX-10R",         "🟢 ٢٠٣ حصان · رام آير",     "textures/shop/moto_zx10r.jpg", 100, 99, 84),
        new VehCard(99, true, "ياماها MT-09 سايان ستورم",  "Yamaha MT-09 Cyan Storm",       "⚡ CP3 تيربل · ١١٩ حصان",   "textures/shop/moto_mt09.jpg",   94, 93, 97),

        // ---- ICONIC ALGERIAN CARS (34 real photographic preview cards — zero blocky model renders!) ----
        new VehCard(1,  false, "طاكسي العاصمة صفراء 16",  "Renault Symbol Taxi DZ",        "🚕 أصيلة 16",    "textures/shop/car_taxi.jpg",        76, 72, 84),
        new VehCard(3,  false, "فولكسفاغن غولف 7 GTI",    "VW Golf 7 GTI Sport",           "🔥 محبوبة الشباب","textures/shop/car_golf7.jpg",       92, 90, 90),
        new VehCard(4,  false, "رونو كليو 4 GT Line",     "Renault Clio 4 GT Line",        "⚡ مدينة وسرعة", "textures/shop/car_clio4.jpg",       82, 80, 88),
        new VehCard(5,  false, "بيجو 208 الحديثة",        "Peugeot 208 Allure",            "✨ أنيقة",       "textures/shop/car_peugeot208.jpg",  80, 78, 88),
        new VehCard(6,  false, "داسيا سانديرو ستيبواي",   "Dacia Sandero Stepway",         "🚙 عملية",       "textures/shop/car_sandero.jpg",     75, 72, 82),
        new VehCard(2,  false, "رونو سيمبول رمادية",      "Renault Symbol Sedan DZ",       "🚗 كلاسيكية",    "textures/shop/car_symbol.jpg",      76, 72, 84),
        new VehCard(40, false, "رباعية الأمن الوطني 1548","DGSN Innerscene Police SUV CC0","🆕 شرطة v13",    "textures/shop/car_bri_suv.jpg",     90, 88, 86),
        new VehCard(7,  false, "سيارة الأمن الوطني DGSN", "DGSN Police Sedan 1548",        "🚨 شرطة 1548",   "textures/shop/car_police_dz.jpg",   88, 86, 85),
        new VehCard(8,  false, "رباعية BRI للشرطة",       "BRI Police Tactical SUV",       "🚨 BRI",         "textures/shop/car_bri_suv.jpg",     86, 82, 80),
        new VehCard(9,  false, "مرسيدس فاخرة C-Class",    "Mercedes Executive Sedan",      "💎 VIP",         "textures/shop/car_symbol.jpg",      94, 90, 88),
        new VehCard(10, false, "بي إم دبليو 3-Series",    "BMW Sport 3-Series",            "🏁 دريفت",       "textures/shop/car_sedan_blue.jpg",  95, 92, 91),
        new VehCard(11, false, "أودي سيدان A4",           "Audi A4 Premium",               "💎 فاخرة",       "textures/shop/car_peugeot208.jpg",  93, 89, 89),
        new VehCard(12, false, "داسيا داستر 4x4",         "Dacia Duster SUV",              "🏔️ 4x4",         "textures/shop/car_sandero.jpg",     78, 74, 82),
        new VehCard(13, false, "تويوتا هايلكس",           "Toyota Hilux Pickup",           "🛻 قوية",        "textures/shop/car_sandero.jpg",     77, 73, 76),
        new VehCard(14, false, "رونو كانغو 16",           "Renault Kangoo Utility",        "🚐 حانوت",       "textures/shop/car_peugeot208.jpg",  70, 66, 80),
        new VehCard(15, false, "فورغون توصيل أبيض",       "White Delivery Van",            "🚐 توصيل",       "textures/shop/car_golf7.jpg",       68, 62, 72),
        new VehCard(16, false, "كوبيه رياضية البهجة",     "Algiers GT Coupe",              "🏎️ GT",          "textures/shop/car_clio4.jpg",       96, 94, 90),
        new VehCard(17, false, "هوندا سيفيك رياضية",      "Honda Civic Sport",             "⚡ يابانية",     "textures/shop/car_clio4.jpg",       86, 84, 88),
        new VehCard(18, false, "تويوتا كورولا كلاسيك",    "Toyota Corolla DZ",             "🚗 متينة",       "textures/shop/car_symbol.jpg",      80, 76, 85),
        new VehCard(19, false, "رباعية سوداء VIP",        "Black Executive SUV",           "🖤 VIP",         "textures/shop/car_vip_black.jpg",   86, 82, 80),
        new VehCard(20, false, "حافلة إيتوزا ETUSA",      "ETUSA Algiers City Bus",        "🚌 العاصمة",     "textures/shop/car_sedan_blue.jpg",  62, 52, 62),
        new VehCard(21, false, "إسعاف الحماية المدنية",   "Protection Civile Ambulance",   "🚑 طوارئ",       "textures/shop/car_golf7.jpg",       82, 78, 76),
        new VehCard(22, false, "فاست باك فاخرة CLA",      "Luxury CLA Fastback",           "🏎️ سريعة",       "textures/shop/car_peugeot208.jpg",  94, 91, 89),
        new VehCard(23, false, "كوبيه حمراء فاخرة",       "GT Red Supercar Coupe",         "🔴 سوبركار",     "textures/shop/car_clio4.jpg",       97, 96, 91),
        new VehCard(24, false, "هايبركار البهجة زرقاء",   "El Bahdja Blue Hypercar",       "💎 300+ KM/H",   "textures/shop/car_hyper_blue.jpg", 100, 99, 94),
        new VehCard(25, false, "هاتشباك تيربو سوداء",     "Hot Hatch Turbo Black",         "🔥 تيربو",       "textures/shop/car_turbo_black.jpg", 91, 90, 92),
        new VehCard(26, false, "سيارة فارهة فضية GT",     "Silver Grand Tourer",           "✨ فارهة",       "textures/shop/car_peugeot208.jpg",  95, 92, 90),
        new VehCard(27, false, "رباعية رياضية بيضاء",     "White Sport SUV",               "🚙 سبور",        "textures/shop/car_golf7.jpg",       88, 85, 83),
        new VehCard(28, false, "كلاسيكية جزائرية عتيقة",  "Algiers Vintage Classic",       "🏛️ تراث",        "textures/shop/car_symbol.jpg",      78, 72, 80),
        new VehCard(29, false, "مدرعة BRI رباعية",        "BRI Armored 4x4",               "🛡️ مدرعة",       "textures/shop/car_bri_suv.jpg",     80, 74, 72),
        new VehCard(30, false, "طاكسي كلاسيكية قديمة",    "Vintage Algiers Taxi",          "🚕 زمن جميل",    "textures/shop/car_taxi.jpg",        75, 70, 81),
        // ---- VERIFIED GITHUB CC0 1.0 REALISTIC 3D CARS (Innerscene 3D Library!) ----
        new VehCard(37, false, "سيدان زرقاء أصلية (CC0)",  "Innerscene Sedan 16.3K",        "🌐 GitHub CC0",  "textures/shop/car_sedan_blue.jpg",  86, 84, 90),
        new VehCard(38, false, "هاتشباك فضية 5 أبواب",     "Innerscene Compact Hatch 19.8K","🌐 GitHub CC0",  "textures/shop/car_peugeot208.jpg",  84, 83, 93),
        new VehCard(39, false, "فورغون العاصمة أبيض",      "Innerscene Fourgon Van 19.9K",  "🌐 GitHub CC0",  "textures/shop/car_sandero.jpg",     72, 66, 76),
    };

    public static void openVehicleShowroom(Context ctx, Host host) {
        final int[] tab = {0}; // 0 = All, 1 = Motorcycles, 2 = Cars

        LinearLayout root = new LinearLayout(ctx);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        root.setPadding(dp(ctx, 14), dp(ctx, 12), dp(ctx, 14), dp(ctx, 12));
        root.setBackground(makeGradBg(0xF6081422, 0xF8060D17, 0xFF3CE0FF, dp(ctx, 18), dp(ctx, 2)));

        LinearLayout header = new LinearLayout(ctx);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.setPadding(dp(ctx, 12), dp(ctx, 8), dp(ctx, 12), dp(ctx, 8));
        header.setBackground(makeGradBg(0xEE0D2A4A, 0xEE081B32, 0xBB3CE0FF, dp(ctx, 13), dp(ctx, 1.3f)));

        LinearLayout tCol = new LinearLayout(ctx);
        tCol.setOrientation(LinearLayout.VERTICAL);
        TextView tvTitle = new TextView(ctx);
        tvTitle.setText("🚘  معرض المركبات والأساطير  ·  ALGIERS GARAGE (" + VEHICLES.length + ")");
        tvTitle.setTextColor(Color.WHITE);
        tvTitle.setTextSize(15.5f);
        tvTitle.setTypeface(null, Typeface.BOLD);
        TextView tvSub = new TextView(ctx);
        tvSub.setText("BMW M4 G82 (@m4abod) + 55 سيارة جديدة فائقة التفاصيل (100% صلبة ومعتمة) + 41 مركبة جزائرية!");
        tvSub.setTextColor(0xFF9AD8FF);
        tvSub.setTextSize(10f);
        tCol.addView(tvTitle);
        tCol.addView(tvSub);
        header.addView(tCol, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView btnClose = new TextView(ctx);
        btnClose.setText("✕  إغلاق");
        btnClose.setTextColor(Color.WHITE);
        btnClose.setTextSize(11.5f);
        btnClose.setTypeface(null, Typeface.BOLD);
        btnClose.setPadding(dp(ctx, 12), dp(ctx, 6), dp(ctx, 12), dp(ctx, 6));
        btnClose.setBackground(makeCardBg(0xCCB81D24, 0xFFFF9A9E, dp(ctx, 9), dp(ctx, 1)));
        header.addView(btnClose);
        root.addView(header);

        HorizontalScrollView tabsScroll = new HorizontalScrollView(ctx);
        tabsScroll.setHorizontalScrollBarEnabled(false);
        LinearLayout tabsRow = new LinearLayout(ctx);
        tabsRow.setOrientation(LinearLayout.HORIZONTAL);
        tabsScroll.addView(tabsRow);
        LinearLayout.LayoutParams trLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        trLp.topMargin = dp(ctx, 8);
        root.addView(tabsScroll, trLp);

        ScrollView scroll = new ScrollView(ctx);
        LinearLayout grid = new LinearLayout(ctx);
        grid.setOrientation(LinearLayout.VERTICAL);
        grid.setPadding(0, dp(ctx, 6), 0, dp(ctx, 6));
        scroll.addView(grid);
        LinearLayout.LayoutParams scLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f);
        scLp.topMargin = dp(ctx, 4);
        root.addView(scroll, scLp);

        final Dialog dlg = createImmersiveDialog(ctx, root, 94, 92);
        btnClose.setOnClickListener(v -> dlg.dismiss());

        final String[] tNames = {
            "🌟 الكل (" + VEHICLES.length + ")",
            "👑 جديد v18 (56)",
            "🇩🇪 BMW/AMG/Audi (30)",
            "🏎️ سوبركار و JDM (21)",
            "🚗 الجزائرية (39)",
            "🏍️ الدراجات (10)"
        };
        final Runnable[] rebuild = new Runnable[1];
        rebuild[0] = () -> {
            tabsRow.removeAllViews();
            for (int i = 0; i < tNames.length; i++) {
                final int fi = i;
                boolean sel = (tab[0] == i);
                TextView pill = new TextView(ctx);
                pill.setText(tNames[i]);
                pill.setGravity(Gravity.CENTER);
                pill.setTextColor(sel ? 0xFF061220 : Color.WHITE);
                pill.setTextSize(10.6f);
                pill.setTypeface(null, Typeface.BOLD);
                pill.setPadding(dp(ctx, 12), dp(ctx, 7), dp(ctx, 12), dp(ctx, 7));
                pill.setBackground(makeCardBg(sel ? 0xFFFACA16 : 0xAA0E253D, sel ? Color.WHITE : 0x883CE0FF, dp(ctx, 11), dp(ctx, 1)));
                pill.setOnClickListener(v -> { tab[0] = fi; rebuild[0].run(); });
                if (i > 0) addHSpacer(ctx, tabsRow, 7);
                tabsRow.addView(pill, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT));
            }

            grid.removeAllViews();
            List<VehCard> list = new ArrayList<>();
            for (VehCard vc : VEHICLES) {
                boolean keep = (tab[0] == 0)
                        || (tab[0] == 1 && vc.slot >= 41 && vc.slot <= 96)
                        || (tab[0] == 2 && vc.cat == 2)
                        || (tab[0] == 3 && vc.cat == 3)
                        || (tab[0] == 4 && vc.cat == 4)
                        || (tab[0] == 5 && vc.isMoto);
                if (keep) list.add(vc);
            }
            int cols = ctx.getResources().getDisplayMetrics().widthPixels > dp(ctx, 760) ? 3 : 2;
            for (int i = 0; i < list.size(); i += cols) {
                LinearLayout row = new LinearLayout(ctx);
                row.setOrientation(LinearLayout.HORIZONTAL);
                LinearLayout.LayoutParams rLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
                rLp.bottomMargin = dp(ctx, 8);
                for (int c = 0; c < cols; c++) {
                    if (c > 0) addHSpacer(ctx, row, 8);
                    if (i + c < list.size()) {
                        row.addView(buildVehCard(ctx, host, dlg, list.get(i + c)),
                                new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
                    } else {
                        row.addView(new View(ctx), new LinearLayout.LayoutParams(0, 1, 1f));
                    }
                }
                grid.addView(row, rLp);
            }
        };
        rebuild[0].run();
        dlg.show();
    }

    private static View buildVehCard(Context ctx, Host host, Dialog dlg, VehCard vc) {
        boolean heroBike = (vc.slot == 0 || vc.slot >= 34 || vc.slot >= 97);
        LinearLayout card = new LinearLayout(ctx);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(makeGradBg(
                heroBike ? 0xEE102C2E : 0xEE0D1D30,
                0xEE07101C,
                heroBike ? 0xFFFACA16 : 0x8842B4F5,
                dp(ctx, 12), dp(ctx, heroBike ? 1.5f : 1.0f)));
        card.setPadding(dp(ctx, 6), dp(ctx, 6), dp(ctx, 6), dp(ctx, 7));

        FrameLayout imgBox = new FrameLayout(ctx);
        ImageView iv = new ImageView(ctx);
        iv.setScaleType(ImageView.ScaleType.CENTER_CROP);
        Bitmap bmp = loadShopBitmap(ctx, vc.asset);
        if (bmp != null) iv.setImageBitmap(bmp);
        else iv.setBackgroundColor(0xFF10243A);
        imgBox.addView(iv, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(ctx, 118)));

        TextView tvTag = new TextView(ctx);
        tvTag.setText(vc.tag);
        tvTag.setTextColor(heroBike ? 0xFF0A140E : Color.WHITE);
        tvTag.setTextSize(8.5f);
        tvTag.setTypeface(null, Typeface.BOLD);
        tvTag.setPadding(dp(ctx, 6), dp(ctx, 2), dp(ctx, 6), dp(ctx, 2));
        tvTag.setBackground(makeCardBg(heroBike ? 0xFFFACA16 : 0xCC0C3A62, Color.WHITE, dp(ctx, 6), dp(ctx, 0.7f)));
        FrameLayout.LayoutParams tLp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        tLp.gravity = Gravity.TOP | Gravity.START;
        tLp.setMargins(dp(ctx, 4), dp(ctx, 4), dp(ctx, 4), dp(ctx, 4));
        imgBox.addView(tvTag, tLp);

        if (vc.paintArgb != 0) {
            View swatch = new View(ctx);
            swatch.setBackground(makeCardBg(vc.paintArgb, Color.WHITE, dp(ctx, 8), dp(ctx, 1.3f)));
            FrameLayout.LayoutParams swLp = new FrameLayout.LayoutParams(dp(ctx, 18), dp(ctx, 18));
            swLp.gravity = Gravity.TOP | Gravity.END;
            swLp.setMargins(dp(ctx, 4), dp(ctx, 4), dp(ctx, 4), dp(ctx, 4));
            imgBox.addView(swatch, swLp);
        }
        if (vc.specLine != null && !vc.specLine.isEmpty()) {
            TextView tvSpec = new TextView(ctx);
            tvSpec.setText(vc.specLine);
            tvSpec.setTextColor(0xFFEAF7FF);
            tvSpec.setTextSize(8.0f);
            tvSpec.setTypeface(null, Typeface.BOLD);
            tvSpec.setPadding(dp(ctx, 5), dp(ctx, 1), dp(ctx, 5), dp(ctx, 1));
            tvSpec.setBackground(makeCardBg(0xCC06111D, 0x663CE0FF, dp(ctx, 5), dp(ctx, 0.5f)));
            FrameLayout.LayoutParams spLp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            spLp.gravity = Gravity.BOTTOM | Gravity.START;
            spLp.setMargins(dp(ctx, 4), dp(ctx, 4), dp(ctx, 4), dp(ctx, 4));
            imgBox.addView(tvSpec, spLp);
        }
        card.addView(imgBox, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(ctx, 118)));

        TextView tvName = new TextView(ctx);
        tvName.setText(vc.nameAr);
        tvName.setTextColor(Color.WHITE);
        tvName.setTextSize(11.6f);
        tvName.setTypeface(null, Typeface.BOLD);
        tvName.setMaxLines(1);
        tvName.setEllipsize(TextUtils.TruncateAt.END);
        tvName.setPadding(dp(ctx, 2), dp(ctx, 4), dp(ctx, 2), 0);
        card.addView(tvName);

        TextView tvEn = new TextView(ctx);
        tvEn.setText(vc.nameEn);
        tvEn.setTextColor(0xFF8CC2E8);
        tvEn.setTextSize(8.8f);
        tvEn.setMaxLines(1);
        tvEn.setEllipsize(TextUtils.TruncateAt.END);
        tvEn.setPadding(dp(ctx, 2), 0, dp(ctx, 2), dp(ctx, 4));
        card.addView(tvEn);

        card.addView(makeMiniStatBar(ctx, "سرعة", vc.spd, 0xFF3CE0FF));
        card.addView(makeMiniStatBar(ctx, "تسارع", vc.acc, 0xFFFACA16));
        card.addView(makeMiniStatBar(ctx, "تحكم", vc.hnd, 0xFF42F09B));

        TextView btnSpawn = new TextView(ctx);
        btnSpawn.setText(vc.isMoto ? "🏍️  إستدعاء وركوب" : "🚗  إستدعاء السيارة");
        btnSpawn.setTextColor(Color.WHITE);
        btnSpawn.setTextSize(10.5f);
        btnSpawn.setTypeface(null, Typeface.BOLD);
        btnSpawn.setGravity(Gravity.CENTER);
        btnSpawn.setPadding(dp(ctx, 6), dp(ctx, 6), dp(ctx, 6), dp(ctx, 6));
        btnSpawn.setBackground(makeCardBg(vc.isMoto ? 0xDD007E42 : 0xDD0B4F8A, vc.isMoto ? 0xFF72FFB2 : 0xFF78D8FF, dp(ctx, 8), dp(ctx, 1)));
        LinearLayout.LayoutParams sLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        sLp.topMargin = dp(ctx, 5);
        btnSpawn.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            host.applySetting(NativeBridge.SET_GARAGE_VEHICLE, vc.slot);
            host.showSubtitle(
                    (vc.isMoto ? "🏍️ تم إستدعاء: " : "🚗 تم إستدعاء: ") + vc.nameAr + " (مجهزة للقيادة!)",
                    "Spawned: " + vc.nameEn, true, 3200L);
            dlg.dismiss();
        });
        card.addView(btnSpawn, sLp);
        return card;
    }

    // =========================================================================
    // 3) الأسلحة والمعدات — VISUAL WEAPON ARMORY (1-Tap Equip + Ammo Refill)
    // =========================================================================
    public static void openWeaponArmory(Context ctx, Host host) {
        final Handler ui = new Handler(Looper.getMainLooper());
        float[] tel = host.getTelemetry();
        int curWpn = tel.length > 12 ? Math.round(tel[12]) : 0;
        int curSmoke = tel.length > 15 ? Math.round(tel[15]) : 0;

        LinearLayout root = new LinearLayout(ctx);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        root.setPadding(dp(ctx, 14), dp(ctx, 12), dp(ctx, 14), dp(ctx, 12));
        root.setBackground(makeGradBg(0xF61B0D12, 0xF80A0F18, 0xFFFF6B6B, dp(ctx, 18), dp(ctx, 2)));

        LinearLayout header = new LinearLayout(ctx);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.setPadding(dp(ctx, 12), dp(ctx, 8), dp(ctx, 12), dp(ctx, 8));
        header.setBackground(makeGradBg(0xEE4A1218, 0xEE2B0B10, 0xBBFF7B7B, dp(ctx, 13), dp(ctx, 1.3f)));

        LinearLayout tCol = new LinearLayout(ctx);
        tCol.setOrientation(LinearLayout.VERTICAL);
        TextView tvTitle = new TextView(ctx);
        tvTitle.setText("🔫  الأسلحة والمعدات  ·  ALGIERS ARMORY");
        tvTitle.setTextColor(Color.WHITE);
        tvTitle.setTextSize(16f);
        tvTitle.setTypeface(null, Typeface.BOLD);
        TextView tvSub = new TextView(ctx);
        tvSub.setText("اضغط على أي سلاح أو عدة لحملها فوراً في يد الشخصية!");
        tvSub.setTextColor(0xFFFFC0C4);
        tvSub.setTextSize(10.2f);
        tCol.addView(tvTitle);
        tCol.addView(tvSub);
        header.addView(tCol, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView btnClose = new TextView(ctx);
        btnClose.setText("✕  إغلاق");
        btnClose.setTextColor(Color.WHITE);
        btnClose.setTextSize(11.5f);
        btnClose.setTypeface(null, Typeface.BOLD);
        btnClose.setPadding(dp(ctx, 12), dp(ctx, 6), dp(ctx, 12), dp(ctx, 6));
        btnClose.setBackground(makeCardBg(0xCC222E3D, 0xFFAACCFF, dp(ctx, 9), dp(ctx, 1)));
        header.addView(btnClose);
        root.addView(header);

        // Live status bar
        long dzd = tel.length > 105 ? Math.round(tel[105]) : 0L;
        int mag  = tel.length > 13  ? Math.round(tel[13]) : 0;
        int res  = tel.length > 14  ? Math.round(tel[14]) : 0;
        int cigs = tel.length > 190 ? Math.round(tel[190]) : 0;
        TextView tvStatus = makeStatBadge(ctx,
                String.format(Locale.US, "💰 الرصيد: %,d دج    ·    🔫 ذخيرة 9mm: %d / %d    ·    🚬 ريم: %d", dzd, mag, res, cigs),
                0xCC1E1216, 0xFFFACA16);
        LinearLayout.LayoutParams stLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        stLp.topMargin = dp(ctx, 8);
        root.addView(tvStatus, stLp);

        ScrollView scroll = new ScrollView(ctx);
        LinearLayout grid = new LinearLayout(ctx);
        grid.setOrientation(LinearLayout.VERTICAL);
        grid.setPadding(0, dp(ctx, 8), 0, dp(ctx, 4));
        scroll.addView(grid);
        root.addView(scroll, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        final Dialog dlg = createImmersiveDialog(ctx, root, 90, 86);
        btnClose.setOnClickListener(v -> dlg.dismiss());

        LinearLayout row1 = new LinearLayout(ctx);
        row1.setOrientation(LinearLayout.HORIZONTAL);
        row1.addView(buildWeaponCard(ctx, host, dlg, 1, "الكرونداري الأصلي", "Krondari Okapi Ratchet Knife",
                "textures/shop/wpn_krondari.jpg", "🔪 سلاح أبيض · سريع", 74, 96, curWpn == 1, null),
                new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        addHSpacer(ctx, row1, 10);

        // Extra Ammo button inside 9mm Pistol card
        TextView btnAmmo = new TextView(ctx);
        btnAmmo.setText("📦 +15 رصاصة — 400 دج");
        btnAmmo.setTextColor(0xFF091218);
        btnAmmo.setTextSize(10f);
        btnAmmo.setTypeface(null, Typeface.BOLD);
        btnAmmo.setGravity(Gravity.CENTER);
        btnAmmo.setPadding(dp(ctx, 6), dp(ctx, 5), dp(ctx, 6), dp(ctx, 5));
        btnAmmo.setBackground(makeCardBg(0xFFFACA16, Color.WHITE, dp(ctx, 7), dp(ctx, 0.9f)));
        btnAmmo.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            host.applySetting(NativeBridge.SET_BUY_AMMO, 1f);
            ui.postDelayed(() -> {
                float[] t2 = host.getTelemetry();
                tvStatus.setText(String.format(Locale.US,
                        "💰 الرصيد: %,d دج    ·    🔫 ذخيرة 9mm: %d / %d    ·    🚬 ريم: %d",
                        t2.length > 105 ? Math.round(t2[105]) : 0L,
                        t2.length > 13 ? Math.round(t2[13]) : 0,
                        t2.length > 14 ? Math.round(t2[14]) : 0,
                        t2.length > 190 ? Math.round(t2[190]) : 0));
            }, 140L);
            Toast.makeText(ctx, "تم طلب +15 رصاصة 9mm (400 دج)", Toast.LENGTH_SHORT).show();
        });
        row1.addView(buildWeaponCard(ctx, host, dlg, 2, "مسدس تكتيكي 9mm", "9mm Tactical Semi-Auto",
                "textures/shop/wpn_pistol9mm.jpg", String.format(Locale.US, "🔫 %d / %d رصاصة", mag, res),
                95, 84, curWpn == 2, btnAmmo),
                new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        LinearLayout.LayoutParams r1Lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        r1Lp.bottomMargin = dp(ctx, 10);
        grid.addView(row1, r1Lp);

        LinearLayout row2 = new LinearLayout(ctx);
        row2.setOrientation(LinearLayout.HORIZONTAL);
        row2.addView(buildWeaponCard(ctx, host, dlg, 3, "دخان ريم 16 (سيجارة)", "RYM 16 Algerian Cigarette",
                "textures/shop/prod_cig_rym.jpg", "🚬 إشعال وتدخين · متبقي " + cigs, 18, 90, curSmoke != 0, null),
                new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        addHSpacer(ctx, row2, 10);
        row2.addView(buildWeaponCard(ctx, host, dlg, 0, "بدون سلاح (يدين)", "Unarmed / Street Boxing",
                null, "✊ حر الحركة · جري سريع", 45, 100, curWpn == 0 && curSmoke == 0, null),
                new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        grid.addView(row2);

        dlg.show();
    }

    private static View buildWeaponCard(Context ctx, Host host, Dialog dlg, int slot,
                                        String nameAr, String nameEn, String asset,
                                        String badge, int dmg, int spd, boolean equipped, View extraBtn) {
        LinearLayout card = new LinearLayout(ctx);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(makeGradBg(
                equipped ? 0xEE0D2E20 : 0xEE181A24,
                0xEE0B0E16,
                equipped ? 0xFF42F09B : 0xAAFF7474,
                dp(ctx, 13), dp(ctx, equipped ? 1.8f : 1.1f)));
        card.setPadding(dp(ctx, 8), dp(ctx, 8), dp(ctx, 8), dp(ctx, 8));

        FrameLayout imgBox = new FrameLayout(ctx);
        if (asset != null) {
            ImageView iv = new ImageView(ctx);
            iv.setScaleType(ImageView.ScaleType.CENTER_CROP);
            Bitmap bmp = loadShopBitmap(ctx, asset);
            if (bmp != null) iv.setImageBitmap(bmp);
            else iv.setBackgroundColor(0xFF1F2230);
            imgBox.addView(iv, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(ctx, 96)));
        } else {
            TextView icon = new TextView(ctx);
            icon.setText("✊");
            icon.setTextSize(42f);
            icon.setGravity(Gravity.CENTER);
            icon.setBackground(makeGradBg(0xFF1A2838, 0xFF0E1622, 0x5588B0D0, dp(ctx, 8), dp(ctx, 1)));
            imgBox.addView(icon, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(ctx, 96)));
        }
        TextView tvB = new TextView(ctx);
        tvB.setText(equipped ? "✅ مُجهّز الآن" : badge);
        tvB.setTextColor(equipped ? 0xFF06160E : Color.WHITE);
        tvB.setTextSize(9f);
        tvB.setTypeface(null, Typeface.BOLD);
        tvB.setPadding(dp(ctx, 7), dp(ctx, 2), dp(ctx, 7), dp(ctx, 2));
        tvB.setBackground(makeCardBg(equipped ? 0xFF42F09B : 0xCC3C1820, Color.WHITE, dp(ctx, 6), dp(ctx, 0.7f)));
        FrameLayout.LayoutParams bLp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        bLp.gravity = Gravity.TOP | Gravity.START;
        bLp.setMargins(dp(ctx, 5), dp(ctx, 5), dp(ctx, 5), dp(ctx, 5));
        imgBox.addView(tvB, bLp);
        card.addView(imgBox, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(ctx, 96)));

        TextView tvName = new TextView(ctx);
        tvName.setText(nameAr);
        tvName.setTextColor(Color.WHITE);
        tvName.setTextSize(12.8f);
        tvName.setTypeface(null, Typeface.BOLD);
        tvName.setPadding(dp(ctx, 2), dp(ctx, 5), dp(ctx, 2), 0);
        card.addView(tvName);

        TextView tvEn = new TextView(ctx);
        tvEn.setText(nameEn);
        tvEn.setTextColor(0xFFB8C4D4);
        tvEn.setTextSize(9.2f);
        tvEn.setPadding(dp(ctx, 2), 0, dp(ctx, 2), dp(ctx, 4));
        card.addView(tvEn);

        card.addView(makeMiniStatBar(ctx, "القوة", dmg, 0xFFFF6B6B));
        card.addView(makeMiniStatBar(ctx, "السرعة", spd, 0xFF4CD8FF));

        TextView btnEq = new TextView(ctx);
        btnEq.setText(equipped ? "✅ مُجهّز في يدك" : "⚡  حمل وتجهيز");
        btnEq.setTextColor(Color.WHITE);
        btnEq.setTextSize(11f);
        btnEq.setTypeface(null, Typeface.BOLD);
        btnEq.setGravity(Gravity.CENTER);
        btnEq.setPadding(dp(ctx, 6), dp(ctx, 7), dp(ctx, 6), dp(ctx, 7));
        btnEq.setBackground(makeCardBg(equipped ? 0xDD008848 : 0xDDB8222E, equipped ? 0xFF72FFB2 : 0xFFFFA0A6, dp(ctx, 8), dp(ctx, 1)));
        LinearLayout.LayoutParams eLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        eLp.topMargin = dp(ctx, 6);
        btnEq.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            host.applySetting(NativeBridge.SET_EQUIP_WEAPON, slot);
            host.showSubtitle("✅ تم تجهيز: " + nameAr, "Equipped: " + nameEn, false, 2200L);
            dlg.dismiss();
        });
        card.addView(btnEq, eLp);

        if (extraBtn != null) {
            LinearLayout.LayoutParams xLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            xLp.topMargin = dp(ctx, 5);
            card.addView(extraBtn, xLp);
        }
        return card;
    }

    // ---- Helpers ----
    private static TextView makeStatBadge(Context ctx, String txt, int fill, int stroke) {
        TextView tv = new TextView(ctx);
        tv.setText(txt);
        tv.setTextColor(Color.WHITE);
        tv.setTextSize(10.5f);
        tv.setTypeface(null, Typeface.BOLD);
        tv.setGravity(Gravity.CENTER);
        tv.setPadding(dp(ctx, 8), dp(ctx, 5), dp(ctx, 8), dp(ctx, 5));
        tv.setBackground(makeCardBg(fill, stroke, dp(ctx, 9), dp(ctx, 1)));
        return tv;
    }

    private static View makeMiniStatBar(Context ctx, String label, int pct, int color) {
        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams rLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(ctx, 13));
        rLp.bottomMargin = dp(ctx, 2);
        row.setLayoutParams(rLp);

        TextView tv = new TextView(ctx);
        tv.setText(label);
        tv.setTextColor(0xFFB4CCE0);
        tv.setTextSize(8.2f);
        row.addView(tv, new LinearLayout.LayoutParams(dp(ctx, 34), ViewGroup.LayoutParams.WRAP_CONTENT));

        FrameLayout track = new FrameLayout(ctx);
        track.setBackground(makeCardBg(0xFF162433, 0, dp(ctx, 3), 0));
        View fill = new View(ctx);
        fill.setBackground(makeCardBg(color, 0, dp(ctx, 3), 0));
        LinearLayout barWrap = new LinearLayout(ctx);
        barWrap.setOrientation(LinearLayout.HORIZONTAL);
        int clamped = Math.max(5, Math.min(100, pct));
        barWrap.addView(fill, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, clamped));
        if (clamped < 100) {
            barWrap.addView(new View(ctx), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 100 - clamped));
        }
        track.addView(barWrap, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        row.addView(track, new LinearLayout.LayoutParams(0, dp(ctx, 5), 1f));
        return row;
    }

    private static void addHSpacer(Context ctx, LinearLayout parent, float dpW) {
        parent.addView(new View(ctx), new LinearLayout.LayoutParams(dp(ctx, dpW), 1));
    }
}
