package com.rederball.game;

/**
 * REDER BALL — Java ⇄ C++ bridge. المحرك الفيزيائي كله بالـ C++.
 */
public final class Engine {
    static { System.loadLibrary("rederball"); }

    public static final int STATE_KICKOFF = 0, STATE_PLAY = 1, STATE_GOAL = 2,
            STATE_OUT = 3, STATE_FOUL = 4, STATE_HALFTIME = 5, STATE_FINISHED = 6;

    // أحداث المحرّك (مطابقة لـ Ev في match.h)
    public static final int EV_NONE = 0, EV_KICKOFF = 1, EV_GOAL = 2, EV_SHOT = 3,
            EV_SAVE = 4, EV_TACKLE = 5, EV_FOUL = 6, EV_OUT = 7, EV_POST = 8,
            EV_HALFTIME = 9, EV_FULLTIME = 10, EV_SKILL = 11, EV_DRIBBLE = 12,
            EV_NEARMISS = 13;

    // أوضاع الرسوم (مطابقة لـ Anim في player.h)
    public static final int ANIM_IDLE = 0, ANIM_RUN = 1, ANIM_SPRINT = 2, ANIM_KICK = 3,
            ANIM_TACKLE = 4, ANIM_FALL = 5, ANIM_GETUP = 6, ANIM_CELEBRATE = 7,
            ANIM_SAVE = 8, ANIM_DRIBBLE = 9, ANIM_PASS = 10;

    private long ctx;
    private final float[] snap = new float[14 + 10 * 9];
    private final int[] evT = new int[64], evM = new int[64], evP = new int[64];
    private final float[] evPow = new float[64];

    public void create() { ctx = nativeCreate(); }
    public void destroy() { if (ctx != 0) { nativeDestroy(ctx); ctx = 0; } }
    public void reset(int a, int b) { if (ctx != 0) nativeReset(ctx, a, b); }
    public void step(float dt) { if (ctx != 0) nativeStep(ctx, dt); }

    public void setInput(float mx, float my, boolean shoot, float power, boolean pass,
                         boolean skill, boolean tackle, boolean sprint) {
        if (ctx == 0) return;
        nativeSetInput(ctx, mx, my, shoot ? 1 : 0, power, pass ? 1 : 0,
                skill ? 1 : 0, tackle ? 1 : 0, sprint ? 1 : 0);
    }

    public void setControlled(int idx) { if (ctx != 0) nativeSetControlled(ctx, idx); }
    public int state() { return ctx != 0 ? nativeState(ctx) : 0; }
    public float clock() { return ctx != 0 ? nativeClock(ctx) : 0f; }
    public String version() { return ctx != 0 ? nativeVersion() : "not ready"; }

    /** يملأ مصفوفة اللقطة ويعيد عددها، أو سالب إن كانت صغيرة. */
    public int packSnapshot() { return ctx != 0 ? nativePackSnapshot(ctx, snap) : -1; }
    public float[] snapshot() { return snap; }

    /** يسحب الأحداث الجديدة (تُستهلك عند القراءة). القوة عبر eventPower(). */
    public int pollEvents(int[] types, int[] teams, int[] players) {
        return ctx != 0 ? nativePollEvents(ctx, types, teams, players, evPow) : 0;
    }
    public float eventPower(int i) { return evPow[i]; }
    public float half() { return snap[4]; }

    // أسرع القيم من اللقطة دون إعادة حساب
    public float scoreA()   { return snap[0]; }
    public float scoreB()   { return snap[1]; }
    public float ballX()    { return snap[5]; }
    public float ballY()    { return snap[6]; }
    public float ballZ()    { return snap[7]; }
    public int   playerCount() { return (int) snap[13]; }
    public int   controlled()  { return (int) snap[11]; }

    private static native long nativeCreate();
    private static native void nativeDestroy(long ctx);
    private static native void nativeReset(long ctx, int a, int b);
    private static native void nativeStep(long ctx, float dt);
    private static native void nativeSetInput(long ctx, float mx, float my, int shoot,
            float power, int passBtn, int skillBtn, int tackleBtn, int sprintBtn);
    private static native void nativeSetControlled(long ctx, int idx);
    private static native int nativePackSnapshot(long ctx, float[] out);
    private static native int nativePollEvents(long ctx, int[] t, int[] m, int[] p, float[] pw);
    private static native int nativeState(long ctx);
    private static native float nativeClock(long ctx);
    private static native String nativeVersion();
}
