package com.rederball.game;

import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.media.SoundPool;

import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.io.OutputStream;

/**
 * أصوات الملعب مولّدة إجرائياً (بلا ملفات): صافرة، تسديدة، جمهور، شبكة.
 * يُنشئ WAV في الذاكرة ثم يمرّره على SoundPool.
 */
public final class SoundBank {
    private final SoundPool pool = new SoundPool.Builder().setMaxStreams(6).build();
    private final int[] ids = new int[5];
    private boolean ready = false;

    public static final int WHISTLE = 0, KICK = 1, CROWD = 2, NET = 3, CROWD_GOAL = 4;

    /** SoundPool لا يقبل InputStream — نكتب الـ WAV إلى ملف مؤقت ثم نحمّله بالمسار. */
    public void load(final android.content.Context ctx, final Runnable onReady) {
        new Thread(() -> {
            try {
                java.io.File dir = ctx.getCacheDir();
                ids[WHISTLE]   = pool.load(write(dir, "rb_whistle.wav", whistleWav()), 1);
                ids[KICK]      = pool.load(write(dir, "rb_kick.wav", kickWav()), 1);
                ids[CROWD]     = pool.load(write(dir, "rb_crowd.wav", crowdWav()), 1);
                ids[NET]       = pool.load(write(dir, "rb_net.wav", netWav()), 1);
                ids[CROWD_GOAL]= pool.load(write(dir, "rb_goal.wav", crowdGoalWav()), 1);
                ready = true;
                if (onReady != null) onReady.run();
            } catch (Throwable t) { /* يبقى الصوت صامتاً */ }
        }, "soundbank").start();
    }

    private static String write(java.io.File dir, String name, byte[] data) throws java.io.IOException {
        java.io.File f = new java.io.File(dir, name);
        try (java.io.FileOutputStream fos = new java.io.FileOutputStream(f)) {
            fos.write(data);
        }
        return f.getAbsolutePath();
    }

    public void play(int id, float vol, float rate) {
        if (ready && id >= 0 && id < ids.length) pool.play(ids[id], vol, vol, 1, 0, rate);
    }

    /** تشغيل متكرر (مثل هدير الجمهور المستمر). */
    public void playLoop(int id, float vol, float rate) {
        if (ready && id >= 0 && id < ids.length) pool.play(ids[id], vol, vol, 1, -1, rate);
    }

    public void release() { pool.release(); }

    // ---------- مولّدات WAV ----------
    private static byte[] wav(float seconds, SampleGen gen) {
        int sr = 22050;
        int n = (int) (sr * seconds);
        short[] pcm = new short[n];
        for (int i = 0; i < n; i++) {
            float t = i / (float) sr;
            float v = gen.sample(t, n, i);
            pcm[i] = (short) Math.max(-32768, Math.min(32767, v * 32767f));
        }
        try {
            ByteArrayOutputStream bos = new ByteArrayOutputStream();
            DataOutputStream d = new DataOutputStream(bos);
            int dataLen = pcm.length * 2;
            d.writeBytes("RIFF"); d.writeInt(le(36 + dataLen)); d.writeBytes("WAVE");
            d.writeBytes("fmt "); d.writeInt(le(16)); d.writeShort(le16(1));
            d.writeShort(le16(1)); d.writeInt(le(sr)); d.writeInt(le(sr * 2));
            d.writeShort(le16(2)); d.writeShort(le16(16));
            d.writeBytes("data"); d.writeInt(le(dataLen));
            for (short s : pcm) d.writeShort(le16(s));
            d.flush();
            return bos.toByteArray();
        } catch (IOException e) { return new byte[0]; }
    }
    private interface SampleGen { float sample(float t, int n, int i); }
    private static int le(int v) { return Integer.reverseBytes(v); }
    private static int le16(int v) { return Short.reverseBytes((short) v); }

    /** صافرة حكم: 2.6k مع اهتزاز وارتفاع تدريجي. */
    private static byte[] whistleWav() {
        return wav(0.55f, (t, n, i) -> {
            float env = Math.min(1, t * 30) * Math.min(1, (0.55f - t) * 8);
            float f = 2550 + 180 * (float) Math.sin(t * 42);
            float v = (float) Math.sin(2 * Math.PI * f * t);
            v += 0.35f * (float) Math.sin(2 * Math.PI * f * 2.02 * t); // نغمة مشتركة
            v += 0.18f * noise((int) (t * 97));
            return v * env * 0.75f;
        });
    }
    /** صوت ارتطام كرة: نبضة منخفضة + قبضة. */
    private static byte[] kickWav() {
        return wav(0.22f, (t, n, i) -> {
            float env = (float) Math.exp(-t * 26);
            float f = 150 - 90 * t;
            float v = (float) Math.sin(2 * Math.PI * f * t);
            v += 0.6f * (float) Math.sin(2 * Math.PI * (f * 0.5) * t);
            v += 0.45f * noise((int) (t * 311)) * (float) Math.exp(-t * 60);
            return v * env * 0.95f;
        });
    }
    /** هدير جمهور مستمر (حلقة قصيرة). */
    private static byte[] crowdWav() {
        return wav(2.4f, (t, n, i) -> {
            float base = noise((int) (t * 211)) * 0.5f + noise((int) (t * 47)) * 0.5f;
            float swell = 0.55f + 0.45f * (float) Math.sin(t * 1.7) * (float) Math.sin(t * 0.43 + 1f);
            float chant = 0.25f * (float) Math.sin(2 * Math.PI * 190 * t) * (0.5f + 0.5f * (float) Math.sin(t * 6));
            return (base * 0.8f + chant) * swell * 0.55f;
        });
    }
    /** اهتزاز الشبكة بعد هدف. */
    private static byte[] netWav() {
        return wav(0.45f, (t, n, i) -> {
            float env = (float) Math.exp(-t * 9);
            float v = noise((int) (t * 613)) * 0.7f;
            v += 0.4f * (float) Math.sin(2 * Math.PI * 340 * t) * env;
            return v * env * 0.8f;
        });
    }
    /** صرخة جمهور عند الهدف. */
    private static byte[] crowdGoalWav() {
        return wav(2.0f, (t, n, i) -> {
            float rise = Math.min(1, t * 4);
            float env = rise * (float) Math.exp(-Math.max(0, t - 0.5f) * 1.6);
            float v = noise((int) (t * 173)) * 0.8f;
            v += 0.5f * (float) Math.sin(2 * Math.PI * (140 + 60 * t) * t);
            return v * env * 0.9f;
        });
    }
    private static float noise(int x) {
        x = (x << 13) ^ x;
        return (((x * (x * x * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824f) - 1f;
    }
}
