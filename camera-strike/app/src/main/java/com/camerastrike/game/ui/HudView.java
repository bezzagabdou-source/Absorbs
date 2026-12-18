package com.camerastrike.game.ui;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.os.SystemClock;
import android.util.AttributeSet;
import android.view.View;

import androidx.annotation.Nullable;
import androidx.core.content.ContextCompat;

import com.camerastrike.game.R;

import java.util.Locale;

/**
 * In-match HUD overlay: neon crosshair with breathing spread, FPS / engine
 * state / ambient light readouts.
 *
 * <p>All drawing happens on the UI thread with two paint passes (a wide
 * translucent glow under a crisp core line) — cheap enough to hold 60 FPS next
 * to the camera feed and the 3D view (M2).</p>
 */
public final class HudView extends View {

    /** Breathing cadence of the crosshair, in Hz. */
    private static final float BREATH_HZ = 0.35f;

    private final Paint glowPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint corePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint dotPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint textDimPaint = new Paint(Paint.ANTI_ALIAS_FLAG);

    private volatile float fps = 0f;
    private volatile float luma = 0.5f;
    private volatile String engineState = "";

    public HudView(Context context, @Nullable AttributeSet attrs) {
        super(context, attrs);

        int cyan = ContextCompat.getColor(context, R.color.neon_cyan);
        int magenta = ContextCompat.getColor(context, R.color.neon_magenta);
        int textPrimary = ContextCompat.getColor(context, R.color.text_primary);
        int textSecondary = ContextCompat.getColor(context, R.color.text_secondary);

        glowPaint.setColor(cyan);
        glowPaint.setAlpha(70);
        glowPaint.setStyle(Paint.Style.STROKE);
        glowPaint.setStrokeCap(Paint.Cap.ROUND);
        glowPaint.setStrokeWidth(dp(6));

        corePaint.setColor(cyan);
        corePaint.setStyle(Paint.Style.STROKE);
        corePaint.setStrokeCap(Paint.Cap.ROUND);
        corePaint.setStrokeWidth(dp(2));

        dotPaint.setColor(magenta);
        dotPaint.setStyle(Paint.Style.FILL);

        textPaint.setColor(textPrimary);
        textPaint.setTypeface(android.graphics.Typeface.MONOSPACE);
        textPaint.setTextSize(sp(12));
        textPaint.setShadowLayer(dp(6), 0, 0, cyan);

        textDimPaint.setColor(textSecondary);
        textDimPaint.setTypeface(android.graphics.Typeface.MONOSPACE);
        textDimPaint.setTextSize(sp(10));

        // HUD must not consume touches meant for the fire button (M3).
        setClickable(false);
        setFocusable(false);
    }

    /** UI-thread only; called from {@code Activity#runOnUiThread} posts. */
    public void updateStats(float newFps, String state) {
        this.fps = newFps;
        this.engineState = (state == null) ? "" : state;
        invalidate();
    }

    /** UI-thread only. Ambient light in [0, 1] from the camera analyzer. */
    public void setLuma(float newLuma) {
        this.luma = newLuma;
        invalidate();
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        float cx = getWidth() / 2f;
        float cy = getHeight() / 2f;

        // Breathing idle: the gap expands/contracts slightly so the weapon
        // feels alive even when the player stands still.
        double phase = (SystemClock.uptimeMillis() / 1000.0) * Math.PI * 2 * BREATH_HZ;
        float breathe = 1f + 0.05f * (float) Math.sin(phase);
        float gap = dp(10) * breathe;
        float arm = dp(9);

        drawArm(canvas, cx, cy, gap, arm, glowPaint, 0, -1);
        drawArm(canvas, cx, cy, gap, arm, glowPaint, 0, 1);
        drawArm(canvas, cx, cy, gap, arm, glowPaint, -1, 0);
        drawArm(canvas, cx, cy, gap, arm, glowPaint, 1, 0);
        drawArm(canvas, cx, cy, gap, arm, corePaint, 0, -1);
        drawArm(canvas, cx, cy, gap, arm, corePaint, 0, 1);
        drawArm(canvas, cx, cy, gap, arm, corePaint, -1, 0);
        drawArm(canvas, cx, cy, gap, arm, corePaint, 1, 0);
        canvas.drawCircle(cx, cy, dp(1.6f), dotPaint);

        // Readouts hug the top-start edge (respects RTL via layout direction).
        boolean rtl = getLayoutDirection() == LAYOUT_DIRECTION_RTL;
        float x = rtl ? getWidth() - dp(12) : dp(12);
        Paint.Align align = rtl ? Paint.Align.RIGHT : Paint.Align.LEFT;
        textPaint.setTextAlign(align);
        textDimPaint.setTextAlign(align);

        float y = dp(24);
        canvas.drawText(String.format(Locale.US,
                        getContext().getString(R.string.hud_fps), String.format(Locale.US, "%.1f", fps)),
                x, y, textPaint);
        y += dp(16);
        canvas.drawText(String.format(Locale.US,
                        getContext().getString(R.string.hud_luma), Math.round(luma * 100)),
                x, y, textDimPaint);
        y += dp(14);
        if (!engineState.isEmpty()) {
            canvas.drawText(engineState, x, y, textDimPaint);
        }
    }

    private void drawArm(Canvas canvas, float cx, float cy, float gap, float arm,
                         Paint paint, int dirX, int dirY) {
        float startX = cx + dirX * gap;
        float startY = cy + dirY * gap;
        float endX = cx + dirX * (gap + arm);
        float endY = cy + dirY * (gap + arm);
        canvas.drawLine(startX, startY, endX, endY, paint);
    }

    private float dp(float value) {
        return value * getResources().getDisplayMetrics().density;
    }

    private float sp(float value) {
        return value * getResources().getDisplayMetrics().scaledDensity;
    }
}
