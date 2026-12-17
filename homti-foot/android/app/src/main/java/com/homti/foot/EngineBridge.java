package com.homti.foot;

/**
 * JNI surface over the engine's stable C ABI ({@code src/bindings/c_api.h}).
 *
 * <p>This class is the only place in the Java layer that touches native code.
 * Every method is a no-op once {@link #destroy()} has run, so lifecycle races
 * between the render thread and the activity can never crash the process.
 */
public final class EngineBridge {
    static {
        System.loadLibrary("homti_jni");
    }

    /** Quality tiers, mirrors {@code homti_tier} in c_api.h. */
    public static final int TIER_LOW = 0;
    public static final int TIER_MEDIUM = 1;
    public static final int TIER_HIGH = 2;

    /** Indexes into {@link #stats()}. */
    public static final int STAT_FPS = 0;
    public static final int STAT_FRAME_MS = 1;
    public static final int STAT_SIM_MS = 2;
    public static final int STAT_RENDER_MS = 3;
    public static final int STAT_DRAW_CALLS = 4;
    public static final int STAT_TRIANGLES = 5;
    public static final int STAT_ALIVE_ENTITIES = 6;
    public static final int STAT_BALL_SPEED = 7;
    public static final int STAT_PLAYER_SPEED = 8;
    public static final int STAT_MEMORY_BYTES = 9;
    public static final int STAT_STATE_HASH_LO = 10;
    public static final int STAT_STATE_HASH_HI = 11;
    public static final int STAT_COUNT = 12;

    private long handle;
    private int width;
    private int height;

    public EngineBridge(int width, int height, int tier) {
        this.width = width;
        this.height = height;
        this.handle = nativeCreate(width, height, tier);
        if (this.handle == 0L) {
            throw new IllegalStateException("engine_create failed (" + width + "x" + height + ")");
        }
    }

    public boolean isValid() {
        return handle != 0L;
    }

    public int width() {
        return width;
    }

    public int height() {
        return height;
    }

    public void destroy() {
        if (handle != 0L) {
            nativeDestroy(handle);
            handle = 0L;
        }
    }

    public void resize(int w, int h) {
        if (handle == 0L || w <= 0 || h <= 0) {
            return;
        }
        width = w;
        height = h;
        nativeResize(handle, w, h);
    }

    public void step(double frameDtSeconds) {
        if (handle != 0L) {
            nativeStep(handle, frameDtSeconds);
        }
    }

    public void touchDown(int fingerId, float x, float y) {
        if (handle != 0L) {
            nativeTouchDown(handle, fingerId, x, y);
        }
    }

    public void touchMove(int fingerId, float x, float y) {
        if (handle != 0L) {
            nativeTouchMove(handle, fingerId, x, y);
        }
    }

    public void touchUp(int fingerId, float x, float y) {
        if (handle != 0L) {
            nativeTouchUp(handle, fingerId, x, y);
        }
    }

    /** Raw engine key code (see src/input/input.cpp actionForKey). */
    public void keyDown(int keycode) {
        if (handle != 0L) {
            nativeKeyDown(handle, keycode);
        }
    }

    public void keyUp(int keycode) {
        if (handle != 0L) {
            nativeKeyUp(handle, keycode);
        }
    }

    public void setTier(int tier) {
        if (handle != 0L) {
            nativeSetTier(handle, tier);
        }
    }

    public int tier() {
        return handle != 0L ? nativeTier(handle) : TIER_MEDIUM;
    }

    public void setOverlay(boolean enabled) {
        if (handle != 0L) {
            nativeSetOverlay(handle, enabled ? 1 : 0);
        }
    }

    /** 12 doubles, see the STAT_* indexes. Never null. */
    public double[] stats() {
        if (handle == 0L) {
            return new double[STAT_COUNT];
        }
        return nativeStats(handle);
    }

    /**
     * Copies the framebuffer into {@code out} as raw RGBA bytes packed little
     * endian into ints (byte 0 = R). Returns the number of bytes written.
     */
    public int readPixels(int[] out) {
        if (handle == 0L || out == null) {
            return 0;
        }
        return nativeReadPixels(handle, out);
    }

    private static native long nativeCreate(int width, int height, int tier);

    private static native void nativeDestroy(long handle);

    private static native void nativeResize(long handle, int width, int height);

    private static native void nativeStep(long handle, double frameDt);

    private static native void nativeTouchDown(long handle, int fingerId, float x, float y);

    private static native void nativeTouchMove(long handle, int fingerId, float x, float y);

    private static native void nativeTouchUp(long handle, int fingerId, float x, float y);

    private static native void nativeKeyDown(long handle, int keycode);

    private static native void nativeKeyUp(long handle, int keycode);

    private static native void nativeSetTier(long handle, int tier);

    private static native int nativeTier(long handle);

    private static native void nativeSetOverlay(long handle, int enabled);

    private static native double[] nativeStats(long handle);

    private static native int nativeReadPixels(long handle, int[] out);
}
