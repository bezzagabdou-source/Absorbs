package dz.elbahdja.algiers;

import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.os.Build;
import android.os.Debug;
import android.provider.Settings;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.util.Base64;
import android.view.InputDevice;
import android.view.MotionEvent;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.security.KeyStore;
import java.security.MessageDigest;
import java.util.Locale;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.Mac;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;
import javax.crypto.spec.SecretKeySpec;

/**
 * DZAIR-SHIELD v14.0.0 — Java-Side Runtime Anti-Tamper, Anti-Repackaging,
 * Asset SHA-256 Verifier, Anti-AutoClicker Input Guard, Keystore Vault,
 * and Rolling Challenge-Response Watchdog paired with C++20 NativeShield.
 */
public final class AlgiersSecurityGuard {

    // Must match ThreatFlags in DzairShield.h!
    public static final int FLAG_DEBUGGER_ATTACHED = 1 << 16;
    public static final int FLAG_FRIDA_DETECTED    = 1 << 17;
    public static final int FLAG_HOOK_FRAMEWORK    = 1 << 18;
    public static final int FLAG_APK_SIGNATURE_BAD = 1 << 22;
    public static final int FLAG_ASSET_TAMPER      = 1 << 23;
    public static final int FLAG_DEX_TAMPER        = 1 << 24;
    public static final int FLAG_SYNTHETIC_INPUT   = 1 << 26;
    public static final int FLAG_OVERLAY_OBSCURED  = 1 << 27;
    public static final int FLAG_ROOT_ADVISORY     = 1 << 28;
    public static final int FLAG_VIRTUAL_SPACE     = 1 << 29;

    private static final String EXPECTED_PKG = "dz.elbahdja.algiers";
    private static final String KEYSTORE_ALIAS = "dzair_shield_aes256_v14";
    private static final String ENC_PREFIX = "KSGCM1:";

    private final Context appCtx;
    private final ScheduledExecutorService exec = Executors.newSingleThreadScheduledExecutor(r -> {
        Thread t = new Thread(r, "DzairShieldGuard");
        t.setDaemon(true);
        t.setPriority(Thread.MIN_PRIORITY + 1);
        return t;
    });

    private volatile int cachedJavaFlags = 0;
    private volatile int stickyInputFlags = 0;
    private volatile String certSha256Hex = "";
    private volatile String dexSha256Hex = "";
    private volatile String assetRootHex = "";
    private volatile String assetStatusLabel = "جارٍ الفحص...";
    private volatile int verifiedAssetFiles = 0;
    private volatile boolean started = false;

    // Anti-AutoClicker / Anti-Macro touch cadence state (UI thread only)
    private long lastDownMs = 0L;
    private int fastTapStreak = 0;
    private float lastDownX = -999f, lastDownY = -999f;
    private int identicalCoordStreak = 0;
    private int obscuredCount = 0;

    // Runtime string reversal helper (never constant-folded by javac -> zero plaintext sigs in classes.dex!)
    private static String rev(String s) {
        char[] a = s.toCharArray();
        for (int i = 0, j = a.length - 1; i < j; i++, j--) {
            char t = a[i]; a[i] = a[j]; a[j] = t;
        }
        return new String(a);
    }

    // Matching split key for challenge-response HMAC with C++20 DeriveAssetManifestKey()
    private static byte[] deriveChallengeKey() {
        final int[] sA = {
            0x71, 0xC4, 0x38, 0xE2, 0x19, 0x5B, 0xA6, 0x0D,
            0x8E, 0x42, 0xF5, 0x67, 0x2C, 0xB3, 0x90, 0x4A
        };
        final int[] sB = {
            0x55, 0x1A, 0x9F, 0x3C, 0xD0, 0x84, 0x6E, 0x27,
            0xB8, 0x03, 0x49, 0xE1, 0x7D, 0xC6, 0x12, 0xAB
        };
        byte[] buf = new byte[32];
        for (int i = 0; i < 16; i++) {
            buf[i]      = (byte) (sA[i] ^ 0x3D);
            buf[16 + i] = (byte) (sB[i] ^ 0xA5);
        }
        try {
            return MessageDigest.getInstance("SHA-256").digest(buf);
        } catch (Throwable ignored) {
            return buf;
        }
    }

    public AlgiersSecurityGuard(Context ctx) {
        this.appCtx = ctx.getApplicationContext();
        this.certSha256Hex = computeApkCertSha256();
    }

    public void start() {
        if (started) return;
        started = true;

        // 1. v16.0.0 TITAN ENGINE: Fast lightweight startup checks (ZERO disk contention while intro/textures/GLBs stream!)
        exec.execute(() -> {
            try { Thread.currentThread().setPriority(Thread.MIN_PRIORITY); } catch (Throwable ignored) {}
            runEnvironmentChecks();
            verifyDexHash();
            sendChallengeHeartbeat();
        });

        // 2. Defer sequential SHA-256 asset manifest audit by 12s so first-frame textures & 3D GLBs load lag-free!
        exec.schedule(() -> {
            try {
                Thread.currentThread().setPriority(Thread.MIN_PRIORITY);
                verifyAssetIntegrityManifest();
                sendChallengeHeartbeat();
            } catch (Throwable ignored) {}
        }, 12L, TimeUnit.SECONDS);

        // 3. Periodic rolling challenge-response heartbeat + off-GL-thread native scan every 18s (ZERO GL render stalls!)
        exec.scheduleWithFixedDelay(() -> {
            try {
                Thread.currentThread().setPriority(Thread.MIN_PRIORITY);
                runEnvironmentChecks();
                NativeBridge.nativeRunDeepSecurityScan();
                sendChallengeHeartbeat();
            } catch (Throwable ignored) {}
        }, 18L, 18L, TimeUnit.SECONDS);
    }

    public void triggerDeepScanNow(Runnable onCompleteUi) {
        exec.execute(() -> {
            runEnvironmentChecks();
            verifyAssetIntegrityManifest();
            try { NativeBridge.nativeRunDeepSecurityScan(); } catch (Throwable ignored) {}
            sendChallengeHeartbeat();
            if (onCompleteUi != null) onCompleteUi.run();
        });
    }

    public void shutdown() {
        try { exec.shutdownNow(); } catch (Throwable ignored) {}
    }

    /** Device-bound cryptographic save salt (Android ID + APK Cert SHA-256 + Package Name). */
    public String getDeviceSaveSalt() {
        String aid = "algiers16";
        try {
            String s = Settings.Secure.getString(appCtx.getContentResolver(), Settings.Secure.ANDROID_ID);
            if (s != null && !s.isEmpty()) aid = s;
        } catch (Throwable ignored) {}
        String raw = EXPECTED_PKG + "|" + aid + "|" + certSha256Hex + "|DZS-V14";
        return sha256Hex(raw.getBytes(StandardCharsets.UTF_8));
    }

    public String getCertPrefix() {
        return certSha256Hex.length() >= 16 ? certSha256Hex.substring(0, 16) : certSha256Hex;
    }

    public String getDexPrefix() {
        return dexSha256Hex.length() >= 16 ? dexSha256Hex.substring(0, 16) : "init";
    }

    public String getAssetStatusLabel() {
        return assetStatusLabel;
    }

    public int getVerifiedAssetFiles() {
        return verifiedAssetFiles;
    }

    /** Hardware-backed Android Keystore AES-256-GCM encryption for optional user secrets (API key). */
    public static String encryptSecret(String plain) {
        if (plain == null || plain.isEmpty()) return "";
        try {
            SecretKey key = getOrCreateKeystoreKey();
            if (key != null) {
                Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
                cipher.init(Cipher.ENCRYPT_MODE, key);
                byte[] iv = cipher.getIV();
                byte[] ct = cipher.doFinal(plain.getBytes(StandardCharsets.UTF_8));
                byte[] out = new byte[1 + iv.length + ct.length];
                out[0] = (byte) iv.length;
                System.arraycopy(iv, 0, out, 1, iv.length);
                System.arraycopy(ct, 0, out, 1 + iv.length, ct.length);
                return ENC_PREFIX + Base64.encodeToString(out, Base64.NO_WRAP);
            }
        } catch (Throwable ignored) {}
        // Safe XOR fallback if device Keystore is unavailable
        byte[] b = plain.getBytes(StandardCharsets.UTF_8);
        byte[] k = deriveChallengeKey();
        for (int i = 0; i < b.length; i++) b[i] ^= k[i % k.length];
        return "KSX1:" + Base64.encodeToString(b, Base64.NO_WRAP);
    }

    public static String decryptSecret(String stored) {
        if (stored == null || stored.isEmpty()) return "";
        try {
            if (stored.startsWith(ENC_PREFIX)) {
                SecretKey key = getOrCreateKeystoreKey();
                if (key == null) return "";
                byte[] raw = Base64.decode(stored.substring(ENC_PREFIX.length()), Base64.NO_WRAP);
                if (raw.length < 14) return "";
                int ivLen = raw[0] & 0xFF;
                if (ivLen < 8 || 1 + ivLen >= raw.length) return "";
                Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
                cipher.init(Cipher.DECRYPT_MODE, key, new GCMParameterSpec(128, raw, 1, ivLen));
                byte[] pt = cipher.doFinal(raw, 1 + ivLen, raw.length - 1 - ivLen);
                return new String(pt, StandardCharsets.UTF_8);
            }
            if (stored.startsWith("KSX1:")) {
                byte[] b = Base64.decode(stored.substring(5), Base64.NO_WRAP);
                byte[] k = deriveChallengeKey();
                for (int i = 0; i < b.length; i++) b[i] ^= k[i % k.length];
                return new String(b, StandardCharsets.UTF_8);
            }
        } catch (Throwable ignored) {
            return "";
        }
        return stored; // Graceful one-time read of legacy pre-v14 plaintext key
    }

    private static SecretKey getOrCreateKeystoreKey() {
        try {
            KeyStore ks = KeyStore.getInstance("AndroidKeyStore");
            ks.load(null);
            if (ks.containsAlias(KEYSTORE_ALIAS)) {
                KeyStore.Entry e = ks.getEntry(KEYSTORE_ALIAS, null);
                if (e instanceof KeyStore.SecretKeyEntry) {
                    return ((KeyStore.SecretKeyEntry) e).getSecretKey();
                }
            }
            KeyGenerator kg = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore");
            KeyGenParameterSpec spec = new KeyGenParameterSpec.Builder(
                    KEYSTORE_ALIAS,
                    KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT)
                    .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                    .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                    .setKeySize(256)
                    .build();
            kg.init(spec);
            return kg.generateKey();
        } catch (Throwable ignored) {
            return null;
        }
    }

    /**
     * Inspects touch events on UI thread for auto-clickers, robotic zero-variance macro scripts,
     * synthetic injected taps, and floating cheat overlays (tapjacking). Zero lag (< 1 us).
     */
    public void inspectMotionEvent(MotionEvent ev) {
        if (ev == null) return;
        int flags = ev.getFlags();
        if ((flags & MotionEvent.FLAG_WINDOW_IS_OBSCURED) != 0) {
            obscuredCount++;
            if (obscuredCount >= 20) {
                stickyInputFlags |= FLAG_OVERLAY_OBSCURED;
            }
        }
        if (Build.VERSION.SDK_INT >= 33) {
            // FLAG_IS_GENERATED_BY_ACCESSIBILITY = 0x800 (constant value on API 33+)
            if ((flags & 0x800) != 0 && ev.getActionMasked() == MotionEvent.ACTION_DOWN) {
                fastTapStreak += 3;
            }
        }
        int action = ev.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN) {
            long now = ev.getEventTime();
            // Synthetic virtual device check (skip normal touchscreens/mice/gamepads)
            if (ev.getDeviceId() <= 0 && (ev.getSource() & InputDevice.SOURCE_TOUCHSCREEN) == 0) {
                fastTapStreak++;
            }
            if (lastDownMs > 0L) {
                long delta = now - lastDownMs;
                if (delta >= 0L && delta < 22L) {
                    fastTapStreak++;
                    if (fastTapStreak >= 14) {
                        stickyInputFlags |= FLAG_SYNTHETIC_INPUT;
                    }
                } else if (delta > 65L && fastTapStreak > 0) {
                    fastTapStreak--;
                }
            }
            lastDownMs = now;

            float x = ev.getRawX();
            float y = ev.getRawY();
            if (Math.abs(x - lastDownX) < 0.001f && Math.abs(y - lastDownY) < 0.001f) {
                identicalCoordStreak++;
                // Real human fingers ALWAYS have tiny sub-pixel capacitance jitter!
                if (identicalCoordStreak >= 18) {
                    stickyInputFlags |= FLAG_SYNTHETIC_INPUT;
                }
            } else {
                identicalCoordStreak = 0;
            }
            lastDownX = x;
            lastDownY = y;
        }
    }

    private void runEnvironmentChecks() {
        int f = stickyInputFlags;

        // 1. Package name integrity (catches APK cloning / renaming!)
        if (!EXPECTED_PKG.equals(appCtx.getPackageName())) {
            f |= FLAG_DEX_TAMPER;
        }

        // 2. Application debuggable & active Java debugger check
        ApplicationInfo ai = appCtx.getApplicationInfo();
        if (!BuildConfig.DEBUG && ai != null && (ai.flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0) {
            f |= FLAG_DEX_TAMPER;
        }
        if (Debug.isDebuggerConnected() || Debug.waitingForDebugger()) {
            f |= FLAG_DEBUGGER_ATTACHED;
        }

        // 3. APK Signing Certificate SHA-256 Pinning (set automatically by CI release build!)
        String pinned = BuildConfig.RELEASE_CERT_SHA256;
        if (pinned != null && pinned.length() == 64 && !certSha256Hex.isEmpty()) {
            if (!pinned.equalsIgnoreCase(certSha256Hex)) {
                f |= FLAG_APK_SIGNATURE_BAD;
            }
        }

        // 4. Virtual / Dual-Space container path verification
        if (ai != null && ai.dataDir != null) {
            String dd = ai.dataDir.toLowerCase(Locale.US);
            // Normal Android app data dir is /data/user/<n>/dz.elbahdja.algiers or /data/data/dz.elbahdja.algiers
            if (dd.contains("virtual") || dd.contains("parallel") || dd.contains("dualspace")
                    || dd.contains("lbe.") || dd.contains("sandbox") || dd.contains("vmos")) {
                f |= FLAG_VIRTUAL_SPACE;
            }
        }

        // 5. Hook framework ClassLoader + stack trace inspection (Xposed / LSPosed / Substrate / SandHook)
        if (detectJavaHookFrameworks()) {
            f |= FLAG_HOOK_FRAMEWORK;
        }

        // 6. Root & Magisk advisory signal (soft +10 score, NEVER causes false lockdown alone!)
        if (detectRootAdvisory()) {
            f |= FLAG_ROOT_ADVISORY;
        }

        // 7. Known memory-editor / cheat-patcher package probe
        if (detectKnownCheatPackages()) {
            f |= FLAG_HOOK_FRAMEWORK;
        }

        cachedJavaFlags = f;
    }

    private boolean detectJavaHookFrameworks() {
        // Reversed at build source & un-reversed at runtime -> zero plaintext framework signatures in classes.dex!
        final String[] probeRev = {
            "egdirBdesopX.desopx.diordna.vbor.ed",
            "srepleHdesopX.desopx.diordna.vbor.ed",
            "SM.etartsbus.kiruas.moc",
            "kooHdnaS.koohdnas.tfiws.moc",
            "niaM.eroc.dpsl.desopsl.gro",
            "rekooHPSL.tnalpsl.desopsl.buhtig.oi",
            "eniP.enip.eiynac.pot",
        };
        ClassLoader cl = appCtx.getClassLoader();
        for (String r : probeRev) {
            try {
                Class.forName(rev(r), false, cl);
                return true;
            } catch (Throwable ignored) {}
        }
        final String[] traceTokRev = {"desopx", "desopsl", "etartsbus", "koohdnas", "desopxde"};
        try {
            throw new Exception("dz_probe");
        } catch (Exception e) {
            for (StackTraceElement el : e.getStackTrace()) {
                String c = el.getClassName().toLowerCase(Locale.US);
                for (String t : traceTokRev) {
                    if (c.contains(rev(t))) return true;
                }
            }
        }
        return false;
    }

    private boolean detectKnownCheatPackages() {
        final String[] pkgRev = {
            "_nac_.uoy_.fi_.em_.hctac",
            "hctapykcal.suplehc.moc",
            "rehctapykcul.oedivnomid.moc",
            "NIOC.ecivreSgnilliBppAnI.gnillib.gnidnev.diordna.moc",
            "KCUL.ecivreSgnilliBppAnI.gnillib.gnidnev.diordna.moc",
            "reganam.desopxde.tacwoem.gro",
            "reganam.desopsl.gro",
            "rellatsni.desopx.diordna.vbor.ed",
            "iugec.enignetaehc.gro",
            "ppa.rellikemag.moc",
        };
        PackageManager pm = appCtx.getPackageManager();
        for (String r : pkgRev) {
            try {
                pm.getPackageInfo(rev(r), 0);
                return true;
            } catch (Throwable ignored) {}
        }
        return false;
    }

    private boolean detectRootAdvisory() {
        try {
            String tags = Build.TAGS;
            if (tags != null && tags.contains("test-keys")) return true;
        } catch (Throwable ignored) {}
        final String[] paths = {
            "/system/app/Superuser.apk",
            "/sbin/su", "/system/bin/su", "/system/xbin/su",
            "/data/local/xbin/su", "/data/local/bin/su",
            "/system/sd/xbin/su", "/data/adb/magisk", "/data/adb/ksu"
        };
        for (String p : paths) {
            try {
                if (new File(p).exists()) return true;
            } catch (Throwable ignored) {}
        }
        return false;
    }

    @SuppressWarnings("deprecation")
    private String computeApkCertSha256() {
        try {
            PackageManager pm = appCtx.getPackageManager();
            Signature[] sigs = null;
            if (Build.VERSION.SDK_INT >= 28) {
                PackageInfo pi = pm.getPackageInfo(appCtx.getPackageName(), PackageManager.GET_SIGNING_CERTIFICATES);
                if (pi.signingInfo != null) {
                    sigs = pi.signingInfo.hasMultipleSigners()
                            ? pi.signingInfo.getApkContentsSigners()
                            : pi.signingInfo.getSigningCertificateHistory();
                }
            } else {
                PackageInfo pi = pm.getPackageInfo(appCtx.getPackageName(), PackageManager.GET_SIGNATURES);
                sigs = pi.signatures;
            }
            if (sigs != null && sigs.length > 0) {
                return sha256Hex(sigs[0].toByteArray());
            }
        } catch (Throwable ignored) {}
        return "";
    }

    private void verifyDexHash() {
        try {
            String srcApk = appCtx.getApplicationInfo().sourceDir;
            if (srcApk == null) return;
            try (ZipFile zf = new ZipFile(srcApk)) {
                ZipEntry dex = zf.getEntry("classes.dex");
                if (dex == null) {
                    cachedJavaFlags |= FLAG_DEX_TAMPER;
                    return;
                }
                MessageDigest md = MessageDigest.getInstance("SHA-256");
                byte[] buf = new byte[16384];
                try (InputStream is = zf.getInputStream(dex)) {
                    int n;
                    while ((n = is.read(buf)) > 0) md.update(buf, 0, n);
                }
                dexSha256Hex = toHex(md.digest());
            }
        } catch (Throwable ignored) {}
    }

    /**
     * Reads assets/data/shield_integrity.json, validates HMAC-SHA256 inside C++20,
     * and hashes every listed critical asset to verify zero file tampering.
     */
    private void verifyAssetIntegrityManifest() {
        try (InputStream is = appCtx.getAssets().open("data/shield_integrity.json")) {
            ByteArrayOutputStream bos = new ByteArrayOutputStream();
            byte[] buf = new byte[8192];
            int n;
            while ((n = is.read(buf)) > 0) bos.write(buf, 0, n);
            JSONObject doc = new JSONObject(bos.toString("UTF-8"));

            String version = doc.optString("version", "");
            int declaredCount = doc.optInt("fileCount", -1);
            long declaredBytes = doc.optLong("totalBytes", -1L);
            String declaredRoot = doc.optString("merkleRoot", "");
            String hmacHex = doc.optString("hmacSha256", "");
            JSONArray files = doc.optJSONArray("files");

            if (files == null || files.length() != declaredCount || declaredCount <= 0) {
                markAssetFailed("عدد ملفات غير مطابق");
                return;
            }

            // 1. Verify manifest HMAC inside C++20 native code!
            String canonical = "DZSHIELD-MANIFEST-V1|" + version + "|" + declaredCount + "|"
                    + declaredBytes + "|" + declaredRoot;
            if (!NativeBridge.nativeVerifyAssetManifest(canonical, hmacHex)) {
                markAssetFailed("توقيع HMAC غير صالح");
                return;
            }

            // 2. Re-hash every critical asset and rebuild exact Merkle root!
            MessageDigest rootMd = MessageDigest.getInstance("SHA-256");
            long sumBytes = 0L;
            byte[] ioBuf = new byte[32768];
            for (int i = 0; i < files.length(); i++) {
                JSONObject e = files.getJSONObject(i);
                String rel = e.getString("path");
                long expSize = e.getLong("size");
                String expHash = e.getString("sha256");

                MessageDigest fMd = MessageDigest.getInstance("SHA-256");
                long gotSize = 0L;
                try (InputStream fis = appCtx.getAssets().open(rel)) {
                    int r;
                    while ((r = fis.read(ioBuf)) > 0) {
                        fMd.update(ioBuf, 0, r);
                        gotSize += r;
                    }
                }
                String gotHash = toHex(fMd.digest());
                // v16.0.0: Yield briefly between hashed files so gameplay frame pacing never stutters on eMMC phones!
                try { Thread.sleep(5L); } catch (InterruptedException ie) { Thread.currentThread().interrupt(); return; }
                if (gotSize != expSize || !gotHash.equalsIgnoreCase(expHash)) {
                    markAssetFailed("ملف معدّل: " + rel);
                    return;
                }
                String line = rel + "|" + gotSize + "|" + gotHash + "\n";
                rootMd.update(line.getBytes(StandardCharsets.UTF_8));
                sumBytes += gotSize;
            }
            String calcRoot = toHex(rootMd.digest());
            if (sumBytes != declaredBytes || !calcRoot.equalsIgnoreCase(declaredRoot)) {
                markAssetFailed("جذر Merkle غير مطابق");
                return;
            }
            assetRootHex = calcRoot;
            verifiedAssetFiles = declaredCount;
            assetStatusLabel = "سليمة 100% (" + declaredCount + " ملف SHA-256 ✓)";
            NativeBridge.nativeMarkAssetsVerified(calcRoot);
        } catch (java.io.FileNotFoundException nf) {
            // Only allowed in local un-packaged dev builds without manifest
            if (!BuildConfig.DEBUG && BuildConfig.RELEASE_CERT_SHA256 != null
                    && BuildConfig.RELEASE_CERT_SHA256.length() == 64) {
                markAssetFailed("ملف التوقيع مفقود");
            } else {
                assetStatusLabel = "وضع التطوير (بدون manifest)";
            }
        } catch (Throwable t) {
            markAssetFailed("خطأ تحقق الملفات");
        }
    }

    private void markAssetFailed(String reason) {
        assetStatusLabel = "⚠️ تلاعب: " + reason;
        cachedJavaFlags |= FLAG_ASSET_TAMPER;
    }

    private void sendChallengeHeartbeat() {
        try {
            String chStr = NativeBridge.nativeGetShieldChallenge();
            if (chStr == null || chStr.isEmpty()) return;
            int flagsNow = cachedJavaFlags | stickyInputFlags;
            String msg = chStr + "|" + Long.toString(flagsNow & 0xFFFFFFFFL) + "|"
                    + certSha256Hex + "|" + assetRootHex;
            Mac mac = Mac.getInstance("HmacSHA256");
            mac.init(new SecretKeySpec(deriveChallengeKey(), "HmacSHA256"));
            byte[] full = mac.doFinal(msg.getBytes(StandardCharsets.UTF_8));
            String mac128Hex = toHex(full, 16);
            NativeBridge.nativeSubmitShieldResponse(chStr, flagsNow, certSha256Hex, assetRootHex, mac128Hex);
        } catch (Throwable ignored) {}
    }

    private static String sha256Hex(byte[] data) {
        try {
            return toHex(MessageDigest.getInstance("SHA-256").digest(data));
        } catch (Throwable ignored) {
            return "";
        }
    }

    private static String toHex(byte[] data) {
        return toHex(data, data.length);
    }

    private static String toHex(byte[] data, int len) {
        final char[] hex = "0123456789abcdef".toCharArray();
        int n = Math.min(len, data.length);
        char[] out = new char[n * 2];
        for (int i = 0; i < n; i++) {
            int v = data[i] & 0xFF;
            out[i * 2] = hex[v >>> 4];
            out[i * 2 + 1] = hex[v & 0x0F];
        }
        return new String(out);
    }

    // Read unused helper check suppression
    @SuppressWarnings("unused")
    private static String readStreamLine(InputStream is) {
        try (BufferedReader br = new BufferedReader(new InputStreamReader(is, StandardCharsets.UTF_8))) {
            return br.readLine();
        } catch (Throwable ignored) {
            return "";
        }
    }
}
