package com.rederball.game;

import android.content.Context;
import android.speech.tts.TextToSpeech;
import android.util.Log;

import java.util.Locale;
import java.util.Random;

/**
 * المعلّق العربي — تعليق صوتي عربي فصيح عبر TTS (صوت اصطناعي).
 * يحوّل أحداث المحرّك إلى تعليق متحمس مع ذكاء اصطناعي للكلام (اختيار النبرة/السطر).
 */
public final class CommentaryManager implements TextToSpeech.OnInitListener {

    public interface Lines { String get(); }

    private TextToSpeech tts;
    private boolean ready = false;
    private long lastSpokeMs = 0;
    private final Random rnd = new Random();
    private final String[] teamAName = {"فريق الأحمر"};
    private String homeName = "المولودية", awayName = "الاتحاد";
    private int homeScore = 0, awayScore = 0;

    public CommentaryManager(Context ctx) {
        tts = new TextToSpeech(ctx, this);
    }

    public void setTeams(String home, String away) { homeName = home; awayName = away; }

    @Override
    public void onInit(int status) {
        if (status != TextToSpeech.SUCCESS) { tts = null; return; }
        Locale best = null;
        for (Locale l : new Locale[]{new Locale("ar"), new Locale("ar", "DZ"),
                new Locale("ar", "EG"), new Locale("ar", "SA")}) {
            int r = tts.isLanguageAvailable(l);
            if (r >= TextToSpeech.LANG_AVAILABLE) { best = l; break; }
        }
        if (best == null) { best = Locale.getDefault(); }
        tts.setLanguage(best);
        tts.setSpeechRate(1.06f);
        tts.setPitch(1.0f);
        ready = true;
        speak("مرحباً بك في ريدر بول! ليولة مباراتنا تنطلق الآن.", 400);
    }

    private void speak(String text, long minGapMs) {
        if (!ready || tts == null) return;
        long now = System.currentTimeMillis();
        if (now - lastSpokeMs < minGapMs) return;
        lastSpokeMs = now;
        try {
            tts.speak(text, TextToSpeech.QUEUE_FLUSH, null, "reder");
        } catch (Exception ignored) {}
    }

    /** يستدعى عند كل حدث من المحرّك. scoreA/scoreB للنتيجة الحالية. */
    public void onEvent(int type, int team, int player, int scoreA, int scoreB, float power) {
        homeScore = scoreA; awayScore = scoreB;
        switch (type) {
            case Engine.EV_GOAL: {
                String scorer = player == 0 ? "الحارس" : ("رقم " + Math.max(1, player));
                String side = team == 0 ? homeName : awayName;
                String[] lines = {
                    "جوووووووووووووول! " + side + " يسجّل! تسديدة رائعة من " + scorer +
                            "! النتيجة " + scoreA + " مقابل " + scoreB + "!",
                    "هدف خرافي! كرة داخل الشباك من " + scorer + "! " + side +
                            " يتقدّم، " + scoreA + " مقابل " + scoreB + "!",
                    "بالله عليك ما هذا التسديد! جوووووول لـ" + side + "! " +
                            scorer + " يشعل المدرّجات!"
                };
                speak(lines[rnd.nextInt(lines.length)], 1500);
                break;
            }
            case Engine.EV_SHOT: {
                if (power > 0.75f) {
                    String[] lines = {
                        "تسديدة قوية! راجع الكرة...",
                        "صووووووووخ! كاد أن يدخل!",
                        "ما أقوى قدمه! تسديدة صاروخية نحو المرمى!"
                    };
                    speak(lines[rnd.nextInt(lines.length)], 2200);
                }
                break;
            }
            case Engine.EV_SAVE:
                speak("تصدّي رائع من الحارس! حارسة فوق العادة!", 2500);
                break;
            case Engine.EV_TACKLE:
                speak("تدخل نظيف وقوي من الدفاع!", 3000);
                break;
            case Engine.EV_FOUL:
                speak("خطأ! الحكم يعلن الخطأ دون تردد.", 3000);
                break;
            case Engine.EV_POST:
                speak("القائم! الكرة ارتطمت بالقائم وخرجت، ما أشدّ الحظ!", 3000);
                break;
            case Engine.EV_SKILL:
                speak("مراوغة رائعة! يُمرّر الخصم بمهارة!", 3500);
                break;
            case Engine.EV_OUT:
                speak("كرة خارج الملعب، ستكون رمية تماس.", 3500);
                break;
            case Engine.EV_KICKOFF:
                speak(homeScore + " مقابل " + awayScore + "، استئناف اللعب من المنتصف.", 2000);
                break;
            case Engine.EV_HALFTIME:
                speak("نهاية الشوط الأول! " + homeName + " " + scoreA +
                        " — " + awayName + " " + scoreB + ".", 500);
                break;
            case Engine.EV_FULLTIME:
                speak("صافرة النهاية! انتهت المباراة بنتيجة " + scoreA +
                        " مقابل " + scoreB + ".", 500);
                break;
            default: break;
        }
    }

    public void shutdown() {
        if (tts != null) { try { tts.shutdown(); } catch (Exception ignored) {} tts = null; }
    }
}
