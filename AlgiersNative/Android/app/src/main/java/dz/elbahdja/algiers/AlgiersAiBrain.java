package dz.elbahdja.algiers;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Handler;
import android.os.Looper;

import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Random;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * Offline-first Algerian Darija companion & phone-call brain for ALGER HOMTI v6.0.0 ULTRA.
 * Runs 100% locally with zero network requirement by default.
 * Optionally uses a user-supplied Groq API key stored strictly in on-device SharedPreferences
 * (never hardcoded in source or APK). Always falls back cleanly to local authentic Darija lines.
 */
public final class AlgiersAiBrain {

    public interface ReplyCallback {
        void onReply(String arabicLine, String latinLine);
    }

    private static final String PREFS_NAME = "alger_homti_v6_prefs";
    private static final String KEY_API_TOKEN = "optional_user_ai_key";
    private static final String ENDPOINT = "https://api.groq.com/openai/v1/chat/completions";

    private static final String[][] LOCAL_PHONE_LINES = {
        {"📞 خويا كريم: صحا خو! واش راك في حومة مقام الشهيد؟ اجمع 4000 دج ورواح للمقهى الشعبي.",
         "Karim: Saha kho! Gather 4,000 DZD around Maqam & swing by the Chaabi Cafe."},
        {"📞 أمين (الميكانيسيان): الـ TMAX 560 راه واجد كي الطيارة، غير بالعقل في الدودان تاع ديدوش!",
         "Amine: The TMAX 560 is tuned sharp — take it easy on Didouche speedbumps!"},
        {"📞 عمي رابح (القهوة): راني حاط أتاي بالنعناع والشعبي راهو شاعل، مرحبا بيك في أي وقت.",
         "Ammi Rabah: Fresh mint tea & classic Chaabi playing at the terrace, marhaba!"},
        {"📞 سفيان: شفت السامبول طاكسي الجديدة؟ كي تجمع الدراهم طوّر التيربو في المرآب.",
         "Sofiane: Once you collect enough DZD, unlock the Turbo upgrade inside the Garage."},
        {"📞 الحاج علي: كي تسمع الأذان ادخل للجامع، القميص يتلبس وحدو والصلاة مرتبة كاملة.",
         "El Hadj Ali: Step into any mosque when Adhan calls — Qamis equips automatically."},
        {"📞 رضا (باب الواد): الجو هايل اليوم في الصابلات، هبط بالكورنيش وشوف خليج الجزائر!",
         "Reda: Sea breeze is gorgeous at Sablettes today — cruise down the Corniche!"},
        {"📞 سمير (القصبة): طلع جهة جامع كتشاوة، الحي راه نظيف وماكان حتى حاجز في الطريق.",
         "Samir: Head up to Ketchaoua — every Algiers boulevard is wide open right now."},
        {"📞 يوسف: راهم كاينين أظرفة تاع دج تبرق على الطروطوار، لمّهم باش تكمل المهمة ليه ليه!",
         "Youcef: Keep an eye out for glowing DZD envelopes along the tiled sidewalks!"}
    };

    private static final String[] MISSION_HINTS_AR = {
        "المهمة الحالية: اجمع 4,000 دج من أظرفة الشوارع أو الرادار!",
        "المهمة الحالية: توجّه إلى المقهى الشعبي الكبير واسترح مع الشاي.",
        "المهمة الحالية: زر أحد مساجد الجزائر وأدِّ صلاة مكتملة.",
        "المهمة الحالية: اركب سيارتك واستكشف كورنيش الصابلات وباب الوادي.",
        "المهمة الحالية: واصل استكشاف أحياء العاصمة الـ 12 وطوّر مركباتك!"
    };

    private final Context appCtx;
    private final Handler mainHandler = new Handler(Looper.getMainLooper());
    private final ExecutorService pool = Executors.newSingleThreadExecutor();
    private final Random rng = new Random();
    private int lastIdx = -1;

    public AlgiersAiBrain(Context ctx) {
        this.appCtx = ctx.getApplicationContext();
    }

    public String getSavedUserKey() {
        SharedPreferences sp = appCtx.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
        String raw = sp.getString(KEY_API_TOKEN, "");
        if (raw == null || raw.isEmpty()) return "";
        String dec = AlgiersSecurityGuard.decryptSecret(raw).trim();
        // Auto-upgrade legacy pre-v14 plaintext key into Android Keystore AES-256-GCM envelope!
        if (!dec.isEmpty() && !raw.startsWith("KSGCM1:") && !raw.startsWith("KSX1:")) {
            setSavedUserKey(dec);
        }
        return dec;
    }

    public void setSavedUserKey(String rawKey) {
        String clean = rawKey == null ? "" : rawKey.trim();
        SharedPreferences sp = appCtx.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
        String sealed = clean.isEmpty() ? "" : AlgiersSecurityGuard.encryptSecret(clean);
        sp.edit().putString(KEY_API_TOKEN, sealed).apply();
    }

    public boolean hasUserKey() {
        return getSavedUserKey().length() >= 12;
    }

    /**
     * Generates a short, authentic Algerian Darija reply for phone calls / street radio.
     * Works 100% offline immediately when no user key is configured.
     */
    public void requestPhoneCallLine(int districtIdx, long dinar, int missionId, ReplyCallback cb) {
        if (cb == null) return;
        final String apiKey = getSavedUserKey();
        if (apiKey.isEmpty()) {
            deliverLocal(dinar, missionId, cb);
            return;
        }
        pool.execute(() -> {
            String remote = tryOptionalRemote(apiKey, districtIdx, dinar, missionId);
            if (remote != null && !remote.isEmpty()) {
                final String line = "📞 " + remote;
                mainHandler.post(() -> cb.onReply(line, "AI Darija · Optional Cloud"));
            } else {
                mainHandler.post(() -> deliverLocal(dinar, missionId, cb));
            }
        });
    }

    private void deliverLocal(long dinar, int missionId, ReplyCallback cb) {
        if (missionId == 0 && dinar < 4000 && rng.nextInt(3) == 0) {
            long rem = Math.max(0L, 4000L - dinar);
            cb.onReply("📞 خويا كريم: باقيلك غير " + rem + " دج باش تكمل مهمة 4000 دج! دور في الطروطوار.",
                    "Karim: Only " + rem + " DZD left to finish Collect 4,000 DZD!");
            return;
        }
        int idx = rng.nextInt(LOCAL_PHONE_LINES.length);
        if (idx == lastIdx) idx = (idx + 1) % LOCAL_PHONE_LINES.length;
        lastIdx = idx;
        String hint = MISSION_HINTS_AR[Math.max(0, Math.min(MISSION_HINTS_AR.length - 1, missionId))];
        if (rng.nextInt(5) == 0) {
            cb.onReply("📞 دليل الحومة: " + hint, "Offline Algiers Companion");
        } else {
            cb.onReply(LOCAL_PHONE_LINES[idx][0], LOCAL_PHONE_LINES[idx][1]);
        }
    }

    private static String tryOptionalRemote(String apiKey, int districtIdx, long dinar, int missionId) {
        HttpURLConnection conn = null;
        try {
            URL url = new URL(ENDPOINT);
            conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("POST");
            conn.setConnectTimeout(3500);
            conn.setReadTimeout(4500);
            conn.setDoOutput(true);
            conn.setRequestProperty("Content-Type", "application/json; charset=UTF-8");
            conn.setRequestProperty("Authorization", "Bearer " + apiKey);

            String prompt = "أنت صديق جزائري عاصمي تتكلم بالدارجة الجزائرية المحترمة في جملة قصيرة واحدة (أقل من 18 كلمة). "
                    + "اللاعب في الحي رقم " + districtIdx + " ورصيده " + dinar + " دج والمهمة رقم " + missionId + ".";
            String body = "{\"model\":\"llama-3.1-8b-instant\",\"max_tokens\":60,\"temperature\":0.8,"
                    + "\"messages\":[{\"role\":\"user\",\"content\":\"" + escapeJson(prompt) + "\"}]}";
            byte[] bytes = body.getBytes(StandardCharsets.UTF_8);
            try (OutputStream os = conn.getOutputStream()) {
                os.write(bytes);
            }
            if (conn.getResponseCode() != 200) return null;
            StringBuilder sb = new StringBuilder();
            try (InputStream is = conn.getInputStream();
                 BufferedReader br = new BufferedReader(new InputStreamReader(is, StandardCharsets.UTF_8))) {
                String ln;
                while ((ln = br.readLine()) != null) sb.append(ln);
            }
            return extractContentField(sb.toString());
        } catch (Throwable ignored) {
            return null;
        } finally {
            if (conn != null) conn.disconnect();
        }
    }

    private static String escapeJson(String s) {
        return s.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", " ");
    }

    private static String extractContentField(String json) {
        int keyPos = json.indexOf("\"content\":\"");
        if (keyPos < 0) return null;
        int start = keyPos + 11;
        StringBuilder out = new StringBuilder();
        for (int i = start; i < json.length(); i++) {
            char c = json.charAt(i);
            if (c == '\\' && i + 1 < json.length()) {
                char n = json.charAt(++i);
                if (n == 'n' || n == 'r') out.append(' ');
                else if (n == '"' || n == '\\' || n == '/') out.append(n);
            } else if (c == '"') {
                break;
            } else {
                out.append(c);
            }
        }
        String res = out.toString().trim();
        return res.length() > 120 ? res.substring(0, 120) : res;
    }

    public void shutdown() {
        pool.shutdownNow();
    }
}
