package dz.elbahdja.algiers;

import android.content.Context;
import android.graphics.Typeface;
import android.util.Log;

/**
 * Phase 8 — bundled OFL Arabic typography (Cairo, SIL Open Font License 1.1).
 *
 * All Arabic-first UI text draws through these faces so every screen shares the
 * same Cairo shaping/weights instead of the per-device system default. Loading
 * is lazy + best-effort: if the asset is ever missing we fall back to the
 * system faces and the UI keeps working (zero-crash guarantee).
 *
 * Fonts live in Content/Fonts/ (committed with their OFL license) and are
 * staged into assets/fonts/ by the APK workflow.
 */
public final class AppFonts {
    private static final String TAG = "AppFonts";
    private static volatile Typeface sRegular;
    private static volatile Typeface sBold;
    private static volatile boolean sTried;

    private AppFonts() {}

    /** Call once from MainActivity.onCreate (after super.onCreate). */
    public static void init(Context ctx) {
        if (sTried || ctx == null) return;
        synchronized (AppFonts.class) {
            if (sTried) return;
            try {
                Context app = ctx.getApplicationContext();
                sRegular = Typeface.createFromAsset(app.getAssets(), "fonts/Cairo-Regular.ttf");
                sBold = Typeface.createFromAsset(app.getAssets(), "fonts/Cairo-Bold.ttf");
                Log.i(TAG, "Cairo OFL fonts loaded (regular + bold)");
            } catch (Throwable t) {
                Log.w(TAG, "Cairo load failed — using system faces: " + t);
                sRegular = Typeface.DEFAULT;
                sBold = Typeface.DEFAULT_BOLD;
            }
            sTried = true;
        }
    }

    public static Typeface regular() {
        Typeface f = sRegular;
        return f != null ? f : Typeface.DEFAULT;
    }

    public static Typeface bold() {
        Typeface f = sBold;
        return f != null ? f : Typeface.DEFAULT_BOLD;
    }
}
