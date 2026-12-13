package com.rederball.game;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.MotionEvent;
import android.view.View;

/**
 * شاشة التحكم: عصا اتجاه يسرى + أزرار (تسديد بالشحن، تمرير، مراوغة، تدخل، سرعة، تبديل).
 * فيزياء اللمس: زر التسديد يشحن القوة كلما ضغطته أطول.
 */
public class TouchControlsView extends View {

    private final InputState input;
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);

    // joystick
    private float jx, jy, jdx, jdy;      // center + delta
    private boolean jActive = false;
    private int jPointer = -1;
    private static final float JOY_R = 130f, KNOB_R = 52f;

    // buttons (normalized coords computed on draw)
    private final RectF bShoot = new RectF(), bPass = new RectF(), bSkill = new RectF(),
            bTackle = new RectF(), bSprint = new RectF(), bSwitch = new RectF();
    private int shootPointer = -1;
    private float shootPressedAt = 0;
    // سماحية: بعد الترك تبقى القوة لحظة حتى يلمس اللاعب الكرة فيسجّل التسديد
    private boolean pendingShot = false;
    private float pendingPower = 0;
    private long pendingUntil = 0;

    public TouchControlsView(Context c, InputState input) {
        super(c);
        this.input = input;
    }

    private void layoutButtons(float w, float h) {
        float r = Math.min(w, h) * 0.105f;
        float m = Math.min(w, h) * 0.045f;
        bShoot.set(w - m - r * 2, h - m - r * 2, w - m, h - m);
        bPass.set(bShoot.left - r * 2.4f, bShoot.top + r * 0.35f,
                bShoot.left - r * 0.4f, bShoot.top + r * 2.35f);
        bSkill.set(bShoot.left - r * 2.4f, bShoot.top - r * 1.9f,
                bShoot.left - r * 0.4f, bShoot.top - r * 0.1f);
        bTackle.set(bShoot.left - r * 4.7f, bShoot.top + r * 0.35f,
                bShoot.left - r * 2.7f, bShoot.top + r * 2.35f);
        bSprint.set(w - m - r * 2, h - m - r * 4.4f, w - m, h - m - r * 2.4f);
        bSwitch.set(w - m - r * 4.7f, h - m - r * 2.1f,
                w - m - r * 2.7f, h - m - r * 0.1f);
    }

    @Override
    protected void onDraw(Canvas c) {
        float w = getWidth(), h = getHeight();
        layoutButtons(w, h);

        // إبقاء التسديد فعّالاً قليلاً بعد الترك (لمس الكرة تُسجَّل)
        if (pendingShot) {
            if (System.currentTimeMillis() > pendingUntil) {
                pendingShot = false;
                if (!input.shoot) input.shootPower = 0;
            } else if (shootPointer == -1) {
                input.shoot = true;
                input.shootPower = pendingPower;
            }
        }

        // joystick base
        float cx = JOY_R + 40, cy = h - JOY_R - 40;
        if (jActive) { /* يبقى مكانه */ }
        p.setStyle(Paint.Style.FILL);
        p.setColor(0x55FFFFFF);
        c.drawCircle(cx, cy, JOY_R, p);
        p.setColor(0x99FFFFFF);
        c.drawCircle(cx + jdx, cy + jdy, KNOB_R, p);

        drawBtn(c, bShoot, "تسديد", input.shoot, 0xE64CAF50);
        drawBtn(c, bPass, "تمرير", false, 0xE62196F3);
        drawBtn(c, bSkill, "مراوغة", false, 0xE69C27B0);
        drawBtn(c, bTackle, "تدخل", input.tackle, 0xE6F44336);
        drawBtn(c, bSprint, "سرعة", input.sprint, 0xE6FF9800);
        drawBtn(c, bSwitch, "تبديل", false, 0xE6607D8B);

        // مؤشر قوة التسديد أثناء الشحن
        if (input.shoot) {
            p.setColor(0x22000000);
            c.drawRect(bShoot, p);
            float pw = input.shootPower;
            p.setColor(pw > 0.8f ? 0xFFFF5252 : 0xFFFFEB3B);
            c.drawRect(bShoot.left + 6, bShoot.bottom - 14 - (bShoot.height() - 20) * pw,
                    bShoot.right - 6, bShoot.bottom - 14, p);
        }
        invalidate();
    }

    private void drawBtn(Canvas c, RectF r, String label, boolean on, int color) {
        p.setColor(on ? 0xFFFFFFFF : color);
        c.drawOval(r, p);
        p.setColor(on ? color : 0xFFFFFFFF);
        p.setTextAlign(Paint.Align.CENTER);
        p.setTextSize(r.height() * 0.30f);
        p.setFakeBoldText(true);
        float cy = (r.top + r.bottom) / 2f - (p.ascent() + p.descent()) / 2f;
        c.drawText(label, r.centerX(), cy, p);
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        float w = getWidth(), h = getHeight();
        layoutButtons(w, h);
        float joyCx = JOY_R + 40, joyCy = h - JOY_R - 40;

        for (int i = 0; i < e.getPointerCount(); i++) {
            int id = e.getPointerId(i);
            float x = e.getX(i), y = e.getY(i);
            int action = e.getActionMasked();
            boolean down = action == MotionEvent.ACTION_DOWN
                    || action == MotionEvent.ACTION_POINTER_DOWN;
            boolean up = action == MotionEvent.ACTION_UP
                    || action == MotionEvent.ACTION_POINTER_UP;
            boolean move = action == MotionEvent.ACTION_MOVE;

            // joystick
            if (down && id != jPointer) {
                float d = dist(x, y, joyCx, joyCy);
                if (d < JOY_R * 2.2f || x < w * 0.42f) {
                    jPointer = id; jActive = true;
                    updateJoy(x - joyCx, y - joyCy);
                }
            }
            if (id == jPointer && (move || down)) updateJoy(x - joyCx, y - joyCy);
            if (id == jPointer && up) {
                jPointer = -1; jActive = false; jdx = jdy = 0;
                input.moveX = input.moveY = 0;
            }

            // shoot (hold to charge)
            if (bShoot.contains(x, y)) {
                if (down && shootPointer == -1) {
                    shootPointer = id;
                    shootPressedAt = System.currentTimeMillis();
                    input.shoot = true;
                    input.shootPower = 0.15f;
                }
            }
            if (id == shootPointer && move && !bShoot.contains(x, y)) {
                // سحب خارج الزر يلغي الشحن
                input.shoot = false; input.shootPower = 0; shootPointer = -1;
            }
            if (id == shootPointer && up) {
                pendingShot = true;
                pendingPower = Math.max(0.35f, input.shootPower);
                pendingUntil = System.currentTimeMillis() + 350;
                input.shoot = false;
                shootPointer = -1;
                input.shootPower = 0;
            }
            if (id == shootPointer && input.shoot) {
                float held = (System.currentTimeMillis() - shootPressedAt) / 700f;
                input.shootPower = Math.min(1f, 0.15f + held);
            }

            if (bPass.contains(x, y) && down) input.pass = true;
            if (bSkill.contains(x, y) && down) input.skill = true;
            if (bTackle.contains(x, y) && down) input.tackle = true;
            if (bTackle.contains(x, y) && up) input.tackle = false;
            if (bSprint.contains(x, y) && down) input.sprint = !input.sprint;
            if (bSwitch.contains(x, y) && down) input.switchPlayer = true;
        }

        // عند رفع كل الأصابع
        if (e.getActionMasked() == MotionEvent.ACTION_UP
                || e.getActionMasked() == MotionEvent.ACTION_CANCEL) {
            input.moveX = input.moveY = 0;
            input.shoot = false; input.shootPower = 0;
            input.tackle = false;
            jActive = false; jPointer = -1; jdx = jdy = 0;
            shootPointer = -1;
        }
        return true;
    }

    private void updateJoy(float dx, float dy) {
        float d = (float) Math.sqrt(dx * dx + dy * dy);
        if (d > JOY_R) { dx = dx / d * JOY_R; dy = dy / d * JOY_R; }
        jdx = dx; jdy = dy;
        input.moveX = dx / JOY_R;
        input.moveY = dy / JOY_R;   // محور Y للشاشة يقابله محور Z في الملعب
    }

    private static float dist(float x1, float y1, float x2, float y2) {
        float dx = x1 - x2, dy = y1 - y2;
        return (float) Math.sqrt(dx * dx + dy * dy);
    }
}
