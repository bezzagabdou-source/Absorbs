package com.camerastrike.game.jni;

import android.view.Surface;

/**
 * JNI surface for the C++ core (see {@code cpp/jni_bridge.cpp}).
 *
 * <p>Threading: {@code nativeCreate/nativeTick/nativeDestroy} run only on the
 * game thread. Surface, sensor and input calls may arrive from the UI or
 * sensor threads — the engine queues them for the next tick. All methods are
 * safe with {@code handle == 0} (before create / after destroy).</p>
 */
public final class NativeBridge {

    static {
        System.loadLibrary("camerastrike");
    }

    private NativeBridge() {
    }

    // ------------------------------------------------------------ lifecycle
    public static native long nativeCreate(int width, int height);

    public static native void nativeDestroy(long handle);

    /** Advances one frame; returns smoothed FPS for the stats line. */
    public static native float nativeTick(long handle, float dtSeconds);

    public static native String nativeState(long handle);

    // --------------------------------------------------------------- surface
    public static native void nativeSurfaceCreated(long handle, Surface surface);

    public static native void nativeSurfaceChanged(long handle, Surface surface,
                                                   int width, int height);

    public static native void nativeSurfaceDestroyed(long handle);

    public static native void nativeResize(long handle, int width, int height);

    // ---------------------------------------------------------------- input
    /** Yaw/pitch in radians; pitch is 0 when the phone is held upright. */
    public static native void nativeSetSensor(long handle, float azimuth, float pitch);

    public static native void nativeSetTrigger(long handle, boolean down);

    public static native void nativeSetAds(long handle, boolean down);

    public static native void nativeReload(long handle);

    public static native void nativeSelectWeapon(long handle, int index);

    /** Ambient light in [0, 1] from the camera analyzer (drives lighting). */
    public static native void nativeSetAmbient(long handle, float luma);

    // --------------------------------------------------------------- assets
    /** Queues a GLB weapon model (consumed on the next game tick). */
    public static native void nativeQueueWeapon(long handle, int index, byte[] glb);

    /** Queues the training-dummy GLB (one instance renders per target). */
    public static native void nativeQueueTarget(long handle, byte[] glb);

    // ------------------------------------------------------------ snapshots
    /** hud: [ammo, mag, reserve, score, weapon, events, streak, kills, health,
     *  flags, charge%, spin%] — events clear after a read. */
    public static native int nativeConsumeHud(long handle, int[] out);

    /** fx: [beamX1, beamY1, beamX2, beamY2, beamA, muzzleA, hitA, hitGold,
     *  ads, spreadPx, killA, streakA]. */
    public static native int nativeConsumeFx(long handle, float[] out);

    // ---------------------------------------------------------- weapon data
    public static native int nativeWeaponCount();

    /** Stable weapon id, e.g. "pulse_pistol" — used to key string resources. */
    public static native String nativeWeaponId(int index);

    /** {damage, rpm, magSize (-1 = melee), spreadDeg}. */
    public static native float[] nativeWeaponStats(int index);
}
