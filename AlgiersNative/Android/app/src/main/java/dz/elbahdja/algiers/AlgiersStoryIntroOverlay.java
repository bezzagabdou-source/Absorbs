package dz.elbahdja.algiers;

import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.SurfaceTexture;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.media.AudioAttributes;
import android.media.MediaPlayer;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.HapticFeedbackConstants;
import android.view.Surface;
import android.view.TextureView;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * v10.0.0 "LAMA: RISE OF ALGIERS" — Fullscreen 62-Second GTA-Style First-Launch Story Cinema Player.
 *
 * Plays `assets/video/intro_story_lama.mp4` (1920x1080 @ 24fps fastdecode H.264 + AAC 192kbps stereo)
 * with crystal-clear native Android HarfBuzz RTL Algerian Darija & English subtitles loaded from
 * `assets/data/story_intro_subtitles.json`, live speaker color-coded badges (LAMA / AMMAR / GANG),
 * chapter title reveals, thin cinema timeline progress bar, mute/skip pills, and a silky golden-white
 * flash-dissolve cinematic transition directly into live 3D gameplay!
 */
public final class AlgiersStoryIntroOverlay extends FrameLayout {

    public interface Listener {
        void onStoryFinished(boolean skipped);
    }

    private static final class SubCue {
        final int startMs, endMs;
        final String speaker, speakerAr, ar, en;
        SubCue(int s, int e, String sp, String spAr, String ar, String en) {
            this.startMs = s; this.endMs = e; this.speaker = sp;
            this.speakerAr = spAr; this.ar = ar; this.en = en;
        }
    }

    private final float dp;
    private final Listener listener;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final List<SubCue> cues = new ArrayList<>();
    private final TextureView videoView;
    private final LinearLayout subBox;
    private final TextView tvSpeaker;
    private final TextView tvSubAr;
    private final TextView tvSubEn;
    private final LinearLayout titleCard;
    private final TextView tvTitleSmall;
    private final TextView tvTitleBig;
    private final TextView tvTitleEn;
    private final View progFill;
    private final TextView tvTimer;
    private final TextView btnSkip;
    private final TextView btnMute;
    private final View flashCurtain;

    private MediaPlayer mp;
    private Surface surface;
    private boolean muted;
    private boolean finished = false;
    private int totalDurMs = 62000;
    private int lastCueIdx = -2;

    private final Runnable syncTick = new Runnable() {
        @Override public void run() {
            if (finished) return;
            int pos = 0;
            try {
                if (mp != null && mp.isPlaying()) {
                    pos = mp.getCurrentPosition();
                    int d = mp.getDuration();
                    if (d > 5000) totalDurMs = d;
                }
            } catch (Throwable ignored) {}

            // Update thin bottom cinema timeline & mm:ss timer
            int tw = getWidth() > 0 ? getWidth() : 1;
            float frac = Math.max(0f, Math.min(1f, (float) pos / Math.max(1, totalDurMs)));
            ViewGroup.LayoutParams lp = progFill.getLayoutParams();
            int nw = Math.max(1, Math.round(tw * frac));
            if (lp.width != nw) {
                lp.width = nw;
                progFill.setLayoutParams(lp);
            }
            int ps = pos / 1000;
            int ts = totalDurMs / 1000;
            tvTimer.setText(String.format(Locale.US, "%02d:%02d / %02d:%02d", ps / 60, ps % 60, ts / 60, ts % 60));

            // Reveal discreet skip pill smoothly after 2.0 seconds
            if (pos >= 1800 && btnSkip.getAlpha() < 0.99f && btnSkip.getTag() == null) {
                btnSkip.setTag(Boolean.TRUE);
                btnSkip.animate().alpha(1f).setDuration(420L).start();
            }

            // Find active subtitle / chapter title cue
            int hit = -1;
            for (int i = 0; i < cues.size(); i++) {
                SubCue c = cues.get(i);
                if (pos >= c.startMs && pos <= c.endMs) {
                    hit = i;
                    break;
                }
            }
            if (hit != lastCueIdx) {
                lastCueIdx = hit;
                applyCue(hit >= 0 ? cues.get(hit) : null);
            }

            ui.postDelayed(this, 60L);
        }
    };

    public AlgiersStoryIntroOverlay(Context ctx, boolean startMuted, Listener listener) {
        super(ctx);
        this.dp = ctx.getResources().getDisplayMetrics().density;
        this.muted = startMuted;
        this.listener = listener;
        setBackgroundColor(Color.BLACK);
        setClickable(true);
        loadSubtitles(ctx);

        // 1) Fullscreen Hardware TextureView for 1080p fastdecode MP4
        videoView = new TextureView(ctx);
        videoView.setSurfaceTextureListener(new TextureView.SurfaceTextureListener() {
            @Override public void onSurfaceTextureAvailable(SurfaceTexture st, int w, int h) {
                startPlayback(st, w, h);
            }
            @Override public void onSurfaceTextureSizeChanged(SurfaceTexture st, int w, int h) {
                updateCenterCrop(w, h);
            }
            @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture st) {
                releasePlayer();
                return true;
            }
            @Override public void onSurfaceTextureUpdated(SurfaceTexture st) {}
        });
        addView(videoView, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 2) Top control bar: subtle STORY badge + mute + discreet skip pill
        FrameLayout topRow = new FrameLayout(ctx);
        topRow.setPadding(ip(18), ip(12), ip(18), 0);

        TextView liveBadge = new TextView(ctx);
        liveBadge.setText("🎬  القصة الرئيسية · لاما ضد عمّار");
        liveBadge.setTextColor(0xDDFCEFC8);
        liveBadge.setTextSize(10f);
        liveBadge.setTypeface(null, Typeface.BOLD);
        liveBadge.setPadding(ip(11), ip(4), ip(11), ip(4));
        liveBadge.setBackground(boxBg(0x88080D14, 0x88FACA16, 12, 0.9f));
        LayoutParams lbLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lbLp.gravity = Gravity.START | Gravity.CENTER_VERTICAL;
        topRow.addView(liveBadge, lbLp);

        LinearLayout rightBtns = new LinearLayout(ctx);
        rightBtns.setOrientation(LinearLayout.HORIZONTAL);
        rightBtns.setGravity(Gravity.CENTER_VERTICAL);

        btnMute = new TextView(ctx);
        btnMute.setText(muted ? "🔇" : "🔊");
        btnMute.setTextColor(Color.WHITE);
        btnMute.setTextSize(13f);
        btnMute.setGravity(Gravity.CENTER);
        btnMute.setBackground(boxBg(0x990A131E, 0x9980CFFF, 14, 0.9f));
        btnMute.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            muted = !muted;
            btnMute.setText(muted ? "🔇" : "🔊");
            try { if (mp != null) mp.setVolume(muted ? 0f : 1f, muted ? 0f : 1f); } catch (Throwable ignored) {}
        });
        LinearLayout.LayoutParams bmLp = new LinearLayout.LayoutParams(ip(34), ip(28));
        bmLp.rightMargin = ip(8);
        rightBtns.addView(btnMute, bmLp);

        btnSkip = new TextView(ctx);
        btnSkip.setText("تخطي  ⏭");
        btnSkip.setTextColor(Color.WHITE);
        btnSkip.setTextSize(10.8f);
        btnSkip.setTypeface(null, Typeface.BOLD);
        btnSkip.setPadding(ip(13), ip(5), ip(13), ip(5));
        btnSkip.setBackground(boxBg(0xAA101822, 0xCCFACA16, 14, 1.1f));
        btnSkip.setAlpha(0.35f);
        btnSkip.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            finishWithCinematicTransition(true);
        });
        rightBtns.addView(btnSkip);

        LayoutParams rbLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        rbLp.gravity = Gravity.END | Gravity.CENTER_VERTICAL;
        topRow.addView(rightBtns, rbLp);

        LayoutParams trLp = new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        trLp.gravity = Gravity.TOP;
        addView(topRow, trLp);

        // 3) Center Floating Glowing Chapter Title Card (opening + climax transition!)
        titleCard = new LinearLayout(ctx);
        titleCard.setOrientation(LinearLayout.VERTICAL);
        titleCard.setGravity(Gravity.CENTER);
        titleCard.setPadding(ip(24), ip(12), ip(24), ip(12));
        titleCard.setAlpha(0f);
        titleCard.setVisibility(View.GONE);

        tvTitleSmall = new TextView(ctx);
        tvTitleSmall.setTextColor(0xFFFACA16);
        tvTitleSmall.setTextSize(11.5f);
        tvTitleSmall.setTypeface(null, Typeface.BOLD);
        tvTitleSmall.setGravity(Gravity.CENTER);
        tvTitleSmall.setShadowLayer(10f, 0f, 2f, 0xEE000000);

        tvTitleBig = new TextView(ctx);
        tvTitleBig.setTextColor(Color.WHITE);
        tvTitleBig.setTextSize(26f);
        tvTitleBig.setTypeface(null, Typeface.BOLD);
        tvTitleBig.setGravity(Gravity.CENTER);
        tvTitleBig.setShadowLayer(18f, 0f, 3f, 0xFF000000);

        tvTitleEn = new TextView(ctx);
        tvTitleEn.setTextColor(0xFFDCEEF8);
        tvTitleEn.setTextSize(10.5f);
        tvTitleEn.setLetterSpacing(0.14f);
        tvTitleEn.setGravity(Gravity.CENTER);
        tvTitleEn.setShadowLayer(10f, 0f, 2f, 0xEE000000);

        titleCard.addView(tvTitleSmall);
        titleCard.addView(tvTitleBig);
        titleCard.addView(tvTitleEn);
        LayoutParams tcLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        tcLp.gravity = Gravity.CENTER;
        addView(titleCard, tcLp);

        // 4) Bottom Cinema HarfBuzz RTL Dual Subtitle Banner (Algerian Darija + English!)
        subBox = new LinearLayout(ctx);
        subBox.setOrientation(LinearLayout.VERTICAL);
        subBox.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        subBox.setGravity(Gravity.CENTER_HORIZONTAL);
        subBox.setPadding(ip(20), ip(8), ip(20), ip(8));
        subBox.setBackground(boxBg(0xBF05090F, 0xAA3CE89A, 13, 1.2f));
        subBox.setAlpha(0f);
        subBox.setVisibility(View.INVISIBLE);

        tvSpeaker = new TextView(ctx);
        tvSpeaker.setTextColor(0xFF42F09B);
        tvSpeaker.setTextSize(9.8f);
        tvSpeaker.setTypeface(null, Typeface.BOLD);
        tvSpeaker.setGravity(Gravity.CENTER);

        tvSubAr = new TextView(ctx);
        tvSubAr.setTextColor(Color.WHITE);
        tvSubAr.setTextSize(14.0f);
        tvSubAr.setTypeface(null, Typeface.BOLD);
        tvSubAr.setGravity(Gravity.CENTER);
        tvSubAr.setShadowLayer(8f, 0f, 2f, 0xEE000000);

        tvSubEn = new TextView(ctx);
        tvSubEn.setTextColor(0xFFD0DCE6);
        tvSubEn.setTextSize(9.8f);
        tvSubEn.setGravity(Gravity.CENTER);
        tvSubEn.setPadding(0, ip(2), 0, 0);

        subBox.addView(tvSpeaker);
        subBox.addView(tvSubAr);
        subBox.addView(tvSubEn);

        int maxSubW = Math.min(ip(650), (int)(ctx.getResources().getDisplayMetrics().widthPixels * 0.86f));
        LayoutParams sbLp = new LayoutParams(maxSubW, ViewGroup.LayoutParams.WRAP_CONTENT);
        sbLp.gravity = Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL;
        sbLp.bottomMargin = ip(18);
        addView(subBox, sbLp);

        // 5) Micro bottom-left timer + full-width razor-thin glowing cinema progress line
        tvTimer = new TextView(ctx);
        tvTimer.setText("00:00 / 01:02");
        tvTimer.setTextColor(0xAAFFFFFF);
        tvTimer.setTextSize(8.5f);
        tvTimer.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        LayoutParams tmLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        tmLp.gravity = Gravity.BOTTOM | Gravity.END;
        tmLp.setMargins(0, 0, ip(12), ip(6));
        addView(tvTimer, tmLp);

        View progTrack = new View(ctx);
        progTrack.setBackgroundColor(0x44FFFFFF);
        LayoutParams ptLp = new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ip(3));
        ptLp.gravity = Gravity.BOTTOM;
        addView(progTrack, ptLp);

        progFill = new View(ctx);
        progFill.setBackground(new GradientDrawable(
                GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{0xFF00D66B, 0xFFFACA16, 0xFFFF5C42}));
        LayoutParams pfLp = new LayoutParams(1, ip(3));
        pfLp.gravity = Gravity.BOTTOM | Gravity.START;
        addView(progFill, pfLp);

        // 6) Golden-White Cinematic Flash Curtain for seamless transition into live 3D game!
        flashCurtain = new View(ctx);
        flashCurtain.setBackgroundColor(0xFFFFF6DC);
        flashCurtain.setAlpha(0f);
        flashCurtain.setVisibility(View.GONE);
        addView(flashCurtain, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Gentle fade-in from black
        setAlpha(0f);
        animate().alpha(1f).setDuration(360L).start();
    }

    private void applyCue(SubCue cue) {
        if (cue == null) {
            subBox.animate().alpha(0f).setDuration(220L).start();
            titleCard.animate().alpha(0f).setDuration(280L)
                    .withEndAction(() -> titleCard.setVisibility(View.GONE)).start();
            return;
        }
        if ("TITLE".equals(cue.speaker)) {
            subBox.animate().alpha(0f).setDuration(180L).start();
            tvTitleSmall.setText(cue.speakerAr);
            tvTitleBig.setText(cue.ar);
            tvTitleEn.setText(cue.en);
            titleCard.setVisibility(View.VISIBLE);
            titleCard.setScaleX(0.94f);
            titleCard.setScaleY(0.94f);
            titleCard.animate().alpha(1f).scaleX(1f).scaleY(1f).setDuration(420L).start();
            return;
        }
        titleCard.animate().alpha(0f).setDuration(220L)
                .withEndAction(() -> titleCard.setVisibility(View.GONE)).start();

        int stroke = 0xCC42F09B;
        int spCol = 0xFF56FFB0;
        int fill = 0xC805110C;
        if ("AMMAR".equals(cue.speaker)) {
            stroke = 0xDDFF5A3C;
            spCol = 0xFFFF8866;
            fill = 0xCC180807;
        } else if ("GANG".equals(cue.speaker)) {
            stroke = 0xCCFACA16;
            spCol = 0xFFFACA16;
            fill = 0xC8141005;
        }
        subBox.setBackground(boxBg(fill, stroke, 13, 1.35f));
        tvSpeaker.setText(cue.speakerAr);
        tvSpeaker.setTextColor(spCol);
        tvSubAr.setText(cue.ar);
        tvSubEn.setText(cue.en);
        subBox.setVisibility(View.VISIBLE);
        subBox.setAlpha(0f);
        subBox.animate().alpha(1f).setDuration(180L).start();
    }

    private void startPlayback(SurfaceTexture st, int viewW, int viewH) {
        releasePlayer();
        try {
            AssetFileDescriptor afd = getContext().getAssets().openFd("video/intro_story_lama.mp4");
            MediaPlayer p = new MediaPlayer();
            p.setAudioAttributes(new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_GAME)
                    .setContentType(AudioAttributes.CONTENT_TYPE_MOVIE)
                    .build());
            p.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
            afd.close();
            surface = new Surface(st);
            p.setSurface(surface);
            p.setLooping(false);
            float v = muted ? 0f : 1.0f;
            p.setVolume(v, v);
            p.setOnPreparedListener(player -> {
                updateCenterCrop(viewW, viewH);
                try {
                    totalDurMs = Math.max(10000, player.getDuration());
                    player.start();
                    ui.removeCallbacks(syncTick);
                    ui.post(syncTick);
                } catch (Throwable ignored) {
                    finishWithCinematicTransition(false);
                }
            });
            p.setOnCompletionListener(player -> finishWithCinematicTransition(false));
            p.setOnErrorListener((player, what, extra) -> {
                finishWithCinematicTransition(false);
                return true;
            });
            p.prepareAsync();
            mp = p;
        } catch (Throwable ignored) {
            finishWithCinematicTransition(false);
        }
    }

    private void updateCenterCrop(int vw, int vh) {
        if (mp == null || vw <= 0 || vh <= 0) return;
        try {
            int w = mp.getVideoWidth(), h = mp.getVideoHeight();
            if (w <= 0 || h <= 0) return;
            float sx = (float) vw / w;
            float sy = (float) vh / h;
            float maxS = Math.max(sx, sy);
            Matrix m = new Matrix();
            m.setScale(maxS / sx, maxS / sy, vw * 0.5f, vh * 0.5f);
            videoView.setTransform(m);
        } catch (Throwable ignored) {}
    }

    public void finishWithCinematicTransition(boolean skipped) {
        if (finished) return;
        finished = true;
        ui.removeCallbacks(syncTick);
        releasePlayer();

        // Seamless golden-white cinema flash transition straight into live sunlit 3D Algiers!
        flashCurtain.setVisibility(View.VISIBLE);
        flashCurtain.setBackgroundColor(skipped ? 0xFF060B12 : 0xFFFFF5D8);
        flashCurtain.setAlpha(0f);
        flashCurtain.animate().alpha(1f).setDuration(skipped ? 220L : 340L).withEndAction(() -> {
            if (listener != null) listener.onStoryFinished(skipped);
            animate().alpha(0f).setDuration(skipped ? 320L : 880L).withEndAction(() -> {
                ViewGroup parent = (ViewGroup) getParent();
                if (parent != null) parent.removeView(AlgiersStoryIntroOverlay.this);
            }).start();
        }).start();
    }

    public void releasePlayer() {
        ui.removeCallbacks(syncTick);
        if (mp != null) {
            try { if (mp.isPlaying()) mp.stop(); } catch (Throwable ignored) {}
            try { mp.release(); } catch (Throwable ignored) {}
            mp = null;
        }
        if (surface != null) {
            try { surface.release(); } catch (Throwable ignored) {}
            surface = null;
        }
    }

    private void loadSubtitles(Context ctx) {
        cues.clear();
        try (InputStream is = ctx.getAssets().open("data/story_intro_subtitles.json")) {
            byte[] buf = new byte[Math.max(1024, is.available())];
            int n = 0, r;
            while ((r = is.read(buf, n, buf.length - n)) > 0) {
                n += r;
                if (n == buf.length) {
                    byte[] nb = new byte[buf.length * 2];
                    System.arraycopy(buf, 0, nb, 0, n);
                    buf = nb;
                }
            }
            JSONObject root = new JSONObject(new String(buf, 0, n, StandardCharsets.UTF_8));
            totalDurMs = root.optInt("durationMs", 62000);
            JSONArray arr = root.optJSONArray("cues");
            if (arr != null) {
                for (int i = 0; i < arr.length(); i++) {
                    JSONObject o = arr.optJSONObject(i);
                    if (o == null) continue;
                    cues.add(new SubCue(
                            o.optInt("startMs", 0),
                            o.optInt("endMs", 0),
                            o.optString("speaker", "LAMA"),
                            o.optString("speakerAr", "لاما"),
                            o.optString("ar", ""),
                            o.optString("en", "")));
                }
            }
        } catch (Throwable ignored) {}
    }

    private GradientDrawable boxBg(int fill, int stroke, float rDp, float sDp) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(rDp * dp);
        if (sDp > 0f && stroke != 0) d.setStroke(Math.max(1, ip(sDp)), stroke);
        return d;
    }

    private int ip(float v) { return Math.round(v * dp); }
}
