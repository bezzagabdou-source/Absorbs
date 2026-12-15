package dz.elbahdja.algiers;

import android.content.Context;
import android.content.Intent;
import android.os.Build;
import android.util.Log;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileWriter;
import java.io.InputStreamReader;
import java.text.SimpleDateFormat;
import java.util.ArrayDeque;
import java.util.Date;
import java.util.Locale;

/**
 * Phase 0 — crash handler + shareable diagnostic log (MASTER MISSION BRIEF §3).
 *
 * - install(): catches EVERY uncaught exception on any thread, writes a crash
 *   report into filesDir/crashlogs/ (kept to the last 5 reports) and then
 *   hands the exception back to the previous handler so the OS behaviour
 *   (app restart / "keeps stopping" dialog) is unchanged.
 * - collect(): builds a compact plain-text report (device info + last crash
 *   report + a tail of our own logcat) that the owner can send straight from
 *   an iPhone via the system share sheet (WhatsApp / mail / ...).
 * - warn(): in-memory ring buffer of the last 20 warnings for the debug overlay.
 */
public final class CrashLog {
    private static final String TAG = "ElBahdjaCrashLog";
    private static final int MAX_CRASH_FILES = 5;
    private static final int WARN_RING = 20;
    private static final int LOGCAT_TAIL_LINES = 400;

    private static final ArrayDeque<String> sWarnings = new ArrayDeque<>(WARN_RING);
    private static File sCrashDir;

    private CrashLog() {}

    /** Call once, as early as possible in Activity.onCreate. */
    public static void install(Context ctx) {
        try {
            sCrashDir = new File(ctx.getApplicationContext().getFilesDir(), "crashlogs");
            //noinspection ResultOfMethodCallIgnored
            sCrashDir.mkdirs();
            final Thread.UncaughtExceptionHandler prev = Thread.getDefaultUncaughtExceptionHandler();
            Thread.setDefaultUncaughtExceptionHandler((thread, throwable) -> {
                try {
                    writeCrashReport(thread, throwable);
                } catch (Throwable t) {
                    Log.e(TAG, "Failed to persist crash report", t);
                }
                if (prev != null) {
                    prev.uncaughtException(thread, throwable);
                } else {
                    System.exit(2);
                }
            });
            Log.i(TAG, "Crash handler installed -> " + sCrashDir.getAbsolutePath());
        } catch (Throwable t) {
            Log.e(TAG, "install() failed", t);
        }
    }

    /** Record a non-fatal warning for the debug overlay ring (last 20 kept). */
    public static synchronized void warn(String message) {
        if (message == null) return;
        String line = new SimpleDateFormat("HH:mm:ss", Locale.US).format(new Date()) + " " + message;
        if (sWarnings.size() >= WARN_RING) sWarnings.removeFirst();
        sWarnings.addLast(line);
    }

    public static synchronized String[] warningsSnapshot() {
        return sWarnings.toArray(new String[0]);
    }

    private static void writeCrashReport(Thread thread, Throwable error) {
        if (sCrashDir == null) return;
        StringBuilder sb = new StringBuilder(4096);
        sb.append("ALGER HOMTI crash report\n");
        sb.append("time: ").append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.US).format(new Date())).append('\n');
        sb.append("device: ").append(Build.MANUFACTURER).append(' ').append(Build.MODEL)
          .append(" (Android ").append(Build.VERSION.RELEASE).append(", API ").append(Build.VERSION.SDK_INT).append(")\n");
        sb.append("thread: ").append(thread != null ? thread.getName() : "?").append("\n\n");
        sb.append(Log.getStackTraceString(error)).append('\n');
        String name = "crash_" + new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(new Date()) + ".log";
        try (FileWriter fw = new FileWriter(new File(sCrashDir, name))) {
            fw.write(sb.toString());
        } catch (Throwable t) {
            Log.e(TAG, "writeCrashReport failed", t);
        }
        pruneOldReports();
    }

    private static void pruneOldReports() {
        File[] files = sCrashDir == null ? null : sCrashDir.listFiles();
        if (files == null || files.length <= MAX_CRASH_FILES) return;
        java.util.Arrays.sort(files, (a, b) -> Long.compare(a.lastModified(), b.lastModified()));
        for (int i = 0; i < files.length - MAX_CRASH_FILES; i++) {
            //noinspection ResultOfMethodCallIgnored
            files[i].delete();
        }
    }

    /** Full plain-text diagnostic bundle for the share sheet. */
    public static String collect(Context ctx) {
        StringBuilder sb = new StringBuilder(8192);
        sb.append("=== ALGER HOMTI · diagnostic log ===\n");
        sb.append("time: ").append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.US).format(new Date())).append('\n');
        sb.append("device: ").append(Build.MANUFACTURER).append(' ').append(Build.MODEL)
          .append(" (Android ").append(Build.VERSION.RELEASE).append(", API ").append(Build.VERSION.SDK_INT).append(")\n");
        sb.append("app: ").append(BuildConfigLike(ctx)).append("\n\n");

        String[] warns = warningsSnapshot();
        sb.append("--- last ").append(warns.length).append(" in-game warnings ---\n");
        for (String w : warns) sb.append(w).append('\n');
        sb.append('\n');

        sb.append("--- crash reports ---\n");
        File[] crashes = sCrashDir != null ? sCrashDir.listFiles() : null;
        if (crashes == null || crashes.length == 0) {
            sb.append("(none)\n");
        } else {
            java.util.Arrays.sort(crashes, (a, b) -> Long.compare(b.lastModified(), a.lastModified()));
            for (int i = 0; i < Math.min(2, crashes.length); i++) {
                sb.append('[').append(crashes[i].getName()).append("]\n");
                sb.append(readFully(crashes[i], 6000)).append('\n');
            }
        }
        sb.append('\n');
        sb.append("--- logcat tail (our process) ---\n");
        sb.append(logcatTail());
        return sb.toString();
    }

    private static String BuildConfigLike(Context ctx) {
        try {
            return ctx.getPackageManager().getPackageInfo(ctx.getPackageName(), 0).versionName;
        } catch (Throwable t) {
            return "unknown";
        }
    }

    private static String readFully(File f, int maxChars) {
        try (BufferedReader r = new BufferedReader(new InputStreamReader(new FileInputStream(f))) ) {
            StringBuilder sb = new StringBuilder(Math.min(maxChars, 8192));
            String line;
            while ((line = r.readLine()) != null && sb.length() < maxChars) {
                sb.append(line).append('\n');
            }
            return sb.toString();
        } catch (Throwable t) {
            return "(unreadable: " + t.getMessage() + ")";
        }
    }

    private static String logcatTail() {
        try {
            int pid = android.os.Process.myPid();
            Process p = Runtime.getRuntime().exec(new String[]{
                    "logcat", "-d", "-v", "time", "--pid=" + pid, "-t", String.valueOf(LOGCAT_TAIL_LINES)});
            BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream()));
            StringBuilder sb = new StringBuilder(8192);
            String line;
            while ((line = r.readLine()) != null) sb.append(line).append('\n');
            p.waitFor();
            return sb.length() > 0 ? sb.toString() : "(logcat unavailable)\n";
        } catch (Throwable t) {
            return "(logcat unavailable: " + t.getMessage() + ")\n";
        }
    }

    /** Fire the system share sheet with the diagnostic bundle. */
    public static void share(Context ctx) {
        try {
            Intent intent = new Intent(Intent.ACTION_SEND);
            intent.setType("text/plain");
            intent.putExtra(Intent.EXTRA_SUBJECT, "ALGER HOMTI · diagnostic log");
            intent.putExtra(Intent.EXTRA_TEXT, collect(ctx));
            Intent chooser = Intent.createChooser(intent, "مشاركة سجل الأعطال");
            chooser.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            ctx.startActivity(chooser);
        } catch (Throwable t) {
            Log.e(TAG, "share() failed", t);
            warn("share failed: " + t.getMessage());
        }
    }
}
