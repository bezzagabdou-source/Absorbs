package dz.elbahdja.algiers;

import android.app.ActivityManager;
import android.content.Context;
import android.os.Build;
import android.util.Log;

/**
 * تلقائي — chooses a graphics tier the way large mobile shooters do.
 *
 * <p>The engine used to force Ultra4K on every phone: a 4096×2048 shadow atlas,
 * 34 GPU-skinned NPCs, 36 traffic agents and 2048 px world textures. On a
 * Mali-G52 or Adreno 505 that is a slideshow, and it is also why the APK shipped
 * with absurdly dense models. This class decides once, before the first GL
 * frame, using the same four signals real games use:
 *
 * <ol>
 *   <li><b>Total RAM</b> — the single strongest predictor on budget hardware.</li>
 *   <li><b>GPU renderer string</b> — catches fast SoCs with a weak GPU and,
 *       more importantly, the notorious driver families.</li>
 *   <li><b>CPU core count</b> — distinguishes 2 BIG + 6 LITTLE from 4+4.</li>
 *   <li><b>API level</b> — nothing below API 24 ships, but it seeds the guess.</li>
 * </ol>
 *
 * <p>The result is only a <em>starting</em> point: the renderer also watches the
 * frame time and steps down automatically if the device cannot hold the target
 * (see {@link #adaptToFrameTime}). A device that detects as HIGH but stutters
 * will drop to MEDIUM within a second rather than staying unplayable.
 */
public final class DeviceTier {

    private static final String TAG = "ElBahdjaTier";

    /** LOW = cheap/budget, MEDIUM = mainstream, HIGH = flagship. */
    public static final int LOW = 0;
    public static final int MEDIUM = 1;
    public static final int HIGH = 2;

    /** Below this average frame time (ms) the tier may step up. */
    private static final float BAD_FRAME_MS = 42.0f;   // < ~24 FPS
    private static final float GOOD_FRAME_MS = 19.0f;  // > ~52 FPS

    private static int detectedTier = -1;
    private static String detectedReason = "not probed";

    private DeviceTier() {}

    /** Full model name, for the settings panel and log. */
    public static String describe() {
        return Build.MANUFACTURER + " " + Build.MODEL;
    }

    /** GPU renderer string, e.g. "Mali-G52 MC2" or "Adreno (TM) 505". */
    public static String gpuName() {
        try {
            return NativeBridge.nativeGetGlRendererInfo();
        } catch (Throwable t) {
            return "unknown";
        }
    }

    /**
     * Decide the starting tier once per process. Safe to call from any thread;
     * the result is cached.
     */
    public static synchronized int detect(Context ctx) {
        if (detectedTier >= 0) return detectedTier;

        ActivityManager.MemoryInfo mi = new ActivityManager.MemoryInfo();
        long totalRamMb = 2048;
        try {
            ActivityManager am = (ActivityManager)
                    ctx.getApplicationContext().getSystemService(Context.ACTIVITY_SERVICE);
            if (am != null) {
                am.getMemoryInfo(mi);
                totalRamMb = mi.totalMem / (1024L * 1024L);
            }
        } catch (Throwable ignored) {}

        int cores = Runtime.getRuntime().availableProcessors();
        String gpu = gpuName().toLowerCase();
        String soc = (Build.HARDWARE + " " + Build.BOARD).toLowerCase();

        // ---- hard verdicts that beat any other signal --------------------
        if (isWeakGpu(gpu) || totalRamMb < 2600) {
            detectedTier = LOW;
            detectedReason = "weak gpu/ram (" + gpu + ", " + totalRamMb + " MB)";
        } else if (totalRamMb >= 5600 && cores >= 8 && !isLegacyGpu(gpu)) {
            detectedTier = HIGH;
            detectedReason = "flagship class (" + gpu + ", " + totalRamMb + " MB, "
                    + cores + " cores)";
        } else if (totalRamMb >= 3500 && cores >= 6) {
            detectedTier = MEDIUM;
            detectedReason = "mainstream (" + gpu + ", " + totalRamMb + " MB, " + cores + " cores)";
        } else if (totalRamMb >= 5600) {
            // lots of RAM but a weak GPU or few cores: MEDIUM, never HIGH
            detectedTier = MEDIUM;
            detectedReason = "big ram but limited gpu/cpu (" + gpu + ", " + cores + " cores)";
        } else {
            detectedTier = LOW;
            detectedReason = "constrained (" + gpu + ", " + totalRamMb + " MB, " + cores + " cores)";
        }
        // Cache budget can only knock a tier down, never up: a 3 GB phone with a
        // huge model list still cannot stream 2048 px textures.
        if (totalRamMb < 2200 && detectedTier > LOW) {
            detectedTier = LOW;
            detectedReason += " -> cache-budget LOW";
        }
        Log.i(TAG, "device tier=" + tierName(detectedTier) + " because " + detectedReason
                + " [" + describe() + ", soc=" + soc.trim() + ", gpu=" + gpu + "]");
        return detectedTier;
    }

    /** Step down one tier when the frame budget is being blown. */
    public static int adaptToFrameTime(int currentTier, float avgFrameMs) {
        if (avgFrameMs > BAD_FRAME_MS && currentTier > LOW) {
            int next = currentTier - 1;
            Log.i(TAG, "frame time " + avgFrameMs + " ms -> stepping "
                    + tierName(currentTier) + " down to " + tierName(next));
            return next;
        }
        return currentTier;
    }

    public static boolean canStepUp(int currentTier, float avgFrameMs) {
        return avgFrameMs < GOOD_FRAME_MS && currentTier < detectedTier;
    }

    public static String tierName(int tier) {
        switch (tier) {
            case LOW:    return "LOW";
            case MEDIUM: return "MEDIUM";
            default:     return "HIGH";
        }
    }

    /** Texture cap that pairs with each tier. */
    public static int maxTextureDim(int tier) {
        switch (tier) {
            case LOW:    return 512;
            case MEDIUM: return 768;
            default:     return 1024;
        }
    }

    private static boolean isWeakGpu(String gpu) {
        // Mali-Txxx and old Adreno 3xx/4xx/505 are the budget tier
        String[] weak = {"mali-4", "mali-t", "mali-t7", "mali-t8", "adreno (tm) 3",
                "adreno (tm) 4", "adreno (tm) 505", "adreno (tm) 506",
                "powervr sgx", "videocore", "mali-g31", "mali-g51"};
        for (String w : weak) if (gpu.contains(w)) return true;
        return false;
    }

    private static boolean isLegacyGpu(String gpu) {
        return gpu.contains("mali-g52") || gpu.contains("mali-g57")
                || gpu.contains("adreno (tm) 6");
    }
}
