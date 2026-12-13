package com.rederball.game;

import android.content.Context;
import android.opengl.GLES20;
import android.opengl.GLSurfaceView;
import android.opengl.Matrix;
import android.os.SystemClock;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;
import java.util.Random;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/**
 * محرّك الرسوم ثلاثي الأبعاد (OpenGL ES 2.0):
 * ملعب عشب مخطط، شارع جزائري (مباني، مدرّجات، كراس، جمهور)، مرمى بشبكة تهتز،
 * لاعبون بجسم مقسّم (أرجل/ذراعان/رأس/شعر/حذاء) مع أنيميشن إجرائي، كرة بدوران حقيقي،
 * كاميرا بث + زوم سينمائي بطيء عند التسديد والهدف.
 */
public class GameSurfaceView extends GLSurfaceView implements GLSurfaceView.Renderer {

    public interface Listener {
        void onHud(int scoreA, int scoreB, float clock, int state, int half);
        void onGameEvent(int type, int team, int player, float power);
    }

    private static final float HALF_L = 32f, HALF_W = 21f;
    private static final float GOAL_HW = 3.2f, GOAL_H = 2.25f;

    final Engine engine = new Engine();
    final InputState input = new InputState();
    final SoundBank sounds = new SoundBank();
    private Listener listener;
    private int homeIdx = 0, awayIdx = 1;

    // time / slow-mo cinematic
    private long lastNs = 0;
    private float timeScale = 1f;
    private float zoomT = 0;           // remaining seconds of cinematic zoom
    private int zoomKind = 0;          // 0 broadcast, 1 shot zoom, 2 goal cam
    private float worldTime = 0;
    private float hudAcc = 0;
    private final int[] evT = new int[64], evM = new int[64], evP = new int[64];

    // GL
    private int prog, aPosLoc, uMvpLoc, uColorLoc;
    private FloatBuffer cubeBuf, quadBuf, sphereBuf, circleBuf, netBuf;
    private int cubeVerts, quadVerts, sphereVerts, circleVerts, netVerts;
    private final float[] proj = new float[16], view = new float[16], vp = new float[16];
    private final float[] tmpM = new float[16], tmpM2 = new float[16];
    private final Random rnd = new Random(20261213);

    // scene static data
    private static final class Building { float x, z, w, d, h; int color; }
    private Building[] buildings;
    private static final class CrowdPerson { float x, y, z; int color; float phase; }
    private CrowdPerson[] crowd;
    private float[][] crowdStand; // chair strips

    public GameSurfaceView(Context c) {
        super(c);
        setEGLContextClientVersion(2);
        setRenderer(this);
        setRenderMode(RENDERMODE_CONTINUOUSLY);
    }

    public void setListener(Listener l) { listener = l; }
    public void setTeams(int home, int away) { homeIdx = home; awayIdx = away; }

    /** إعادة ضبط المباراة بندات جديدة (تُنفَّذ على GL thread). */
    public void restartMatch(int home, int away) {
        homeIdx = home; awayIdx = away;
        queueEvent(() -> {
            engine.reset(home, away);
            engine.setControlled(3);
            timeScale = 1f; zoomT = 0; zoomKind = 0;
            sounds.playLoop(SoundBank.CROWD, 0.30f, 1f);
        });
    }

    // ============================ GL lifecycle ============================
    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig cfg) {
        GLES20.glClearColor(0.53f, 0.72f, 0.92f, 1f);
        GLES20.glEnable(GLES20.GL_DEPTH_TEST);
        // بدون قصّ الوجوه لضمان ظهور كل الأشكال بغض النظر عن اتجاه اللف

        String vs = "attribute vec3 aPos; uniform mat4 uMVP; void main(){ gl_Position = uMVP*vec4(aPos,1.0); }";
        String fs = "precision mediump float; uniform vec4 uColor; void main(){ gl_FragColor = uColor; }";
        int v = compile(GLES20.GL_VERTEX_SHADER, vs);
        int f = compile(GLES20.GL_FRAGMENT_SHADER, fs);
        prog = GLES20.glCreateProgram();
        GLES20.glAttachShader(prog, v);
        GLES20.glAttachShader(prog, f);
        GLES20.glLinkProgram(prog);
        aPosLoc = GLES20.glGetAttribLocation(prog, "aPos");
        uMvpLoc = GLES20.glGetUniformLocation(prog, "uMVP");
        uColorLoc = GLES20.glGetUniformLocation(prog, "uColor");

        buildMeshes();
        buildScene();

        engine.create();
        engine.reset(homeIdx, awayIdx);
        engine.setControlled(3);
        sounds.load(getContext(), null);
        lastNs = System.nanoTime();
    }

    private int compile(int type, String src) {
        int s = GLES20.glCreateShader(type);
        GLES20.glShaderSource(s, src);
        GLES20.glCompileShader(s);
        return s;
    }

    private FloatBuffer fb(float[] data) {
        FloatBuffer b = ByteBuffer.allocateDirect(data.length * 4)
                .order(ByteOrder.nativeOrder()).asFloatBuffer();
        b.put(data).position(0);
        return b;
    }

    private void buildMeshes() {
        // unit cube centered at origin (x,y,z in [-0.5,0.5])
        float[] c = {
            // +x
            .5f,-.5f,-.5f, .5f,.5f,-.5f, .5f,.5f,.5f,  .5f,-.5f,-.5f, .5f,.5f,.5f, .5f,-.5f,.5f,
            // -x
            -.5f,-.5f,.5f, -.5f,.5f,.5f, -.5f,.5f,-.5f,  -.5f,-.5f,.5f, -.5f,.5f,-.5f, -.5f,-.5f,-.5f,
            // +y
            -.5f,.5f,-.5f, -.5f,.5f,.5f, .5f,.5f,.5f,  -.5f,.5f,-.5f, .5f,.5f,.5f, .5f,.5f,-.5f,
            // -y
            -.5f,-.5f,.5f, -.5f,-.5f,-.5f, .5f,-.5f,-.5f,  -.5f,-.5f,.5f, .5f,-.5f,-.5f, .5f,-.5f,.5f,
            // +z
            -.5f,-.5f,.5f, .5f,-.5f,.5f, .5f,.5f,.5f,  -.5f,-.5f,.5f, .5f,.5f,.5f, -.5f,.5f,.5f,
            // -z
            .5f,-.5f,-.5f, -.5f,-.5f,-.5f, -.5f,.5f,-.5f,  .5f,-.5f,-.5f, -.5f,.5f,-.5f, .5f,.5f,-.5f,
        };
        cubeBuf = fb(c); cubeVerts = c.length / 3;

        float[] q = { -.5f,0,-.5f, .5f,0,-.5f, .5f,0,.5f,  -.5f,0,-.5f, .5f,0,.5f, -.5f,0,.5f };
        quadBuf = fb(q); quadVerts = 6;

        // UV sphere r=0.5
        int ST = 10, SL = 14;
        float[] sp = new float[ST * SL * 6 * 3];
        int k = 0;
        for (int i = 0; i < ST; i++) {
            float t0 = (float) Math.PI * i / ST, t1 = (float) Math.PI * (i + 1) / ST;
            for (int j = 0; j < SL; j++) {
                float p0 = 2f * (float) Math.PI * j / SL, p1 = 2f * (float) Math.PI * (j + 1) / SL;
                float[] a = sphv(t0, p0), b = sphv(t1, p0), cc = sphv(t1, p1), d = sphv(t0, p1);
                sp[k++] = a[0]; sp[k++] = a[1]; sp[k++] = a[2];
                sp[k++] = b[0]; sp[k++] = b[1]; sp[k++] = b[2];
                sp[k++] = cc[0]; sp[k++] = cc[1]; sp[k++] = cc[2];
                sp[k++] = a[0]; sp[k++] = a[1]; sp[k++] = a[2];
                sp[k++] = cc[0]; sp[k++] = cc[1]; sp[k++] = cc[2];
                sp[k++] = d[0]; sp[k++] = d[1]; sp[k++] = d[2];
            }
        }
        sphereBuf = fb(sp); sphereVerts = k / 3;

        // circle line loop (unit radius on XZ plane)
        float[] circ = new float[65 * 3];
        for (int i = 0; i <= 64; i++) {
            double a = i * Math.PI * 2 / 64;
            circ[i * 3] = (float) Math.cos(a);
            circ[i * 3 + 1] = 0;
            circ[i * 3 + 2] = (float) Math.sin(a);
        }
        circleBuf = fb(circ); circleVerts = 65;

        // goal net grid (local: goal plane at x=0, spans z in [-GOAL_HW, GOAL_HW], y 0..GOAL_H), depth 1.6
        java.util.ArrayList<Float> nl = new java.util.ArrayList<>();
        float depth = 1.6f;
        // vertical bars on mouth plane
        for (float z = -GOAL_HW; z <= GOAL_HW + .01f; z += 0.4f) {
            nl.add(0f); nl.add(0f); nl.add(z);   nl.add(0f); nl.add(GOAL_H); nl.add(z);
        }
        for (float y = 0; y <= GOAL_H + .01f; y += 0.37f) {
            nl.add(0f); nl.add(y); nl.add(-GOAL_HW); nl.add(0f); nl.add(y); nl.add(GOAL_HW);
        }
        // back plane
        for (float z = -GOAL_HW; z <= GOAL_HW + .01f; z += 0.4f) {
            nl.add(depth); nl.add(0f); nl.add(z);   nl.add(depth); nl.add(GOAL_H); nl.add(z);
        }
        for (float y = 0; y <= GOAL_H + .01f; y += 0.37f) {
            nl.add(depth); nl.add(y); nl.add(-GOAL_HW); nl.add(depth); nl.add(y); nl.add(GOAL_HW);
        }
        // sides + top connectors
        for (float z : new float[]{-GOAL_HW, GOAL_HW}) {
            for (float y = 0; y <= GOAL_H + .01f; y += 0.37f) {
                nl.add(0f); nl.add(y); nl.add(z); nl.add(depth); nl.add(y); nl.add(z);
            }
            for (float d0 = 0; d0 <= depth + .01f; d0 += 0.4f) {
                nl.add(d0); nl.add(0f); nl.add(z); nl.add(d0); nl.add(GOAL_H); nl.add(z);
            }
        }
        for (float d0 = 0; d0 <= depth + .01f; d0 += 0.4f) {
            nl.add(d0); nl.add(GOAL_H); nl.add(-GOAL_HW); nl.add(d0); nl.add(GOAL_H); nl.add(GOAL_HW);
        }
        float[] net = new float[nl.size()];
        for (int i = 0; i < net.length; i++) net[i] = nl.get(i);
        netBuf = fb(net); netVerts = net.length / 3;
    }

    private float[] sphv(float theta, float phi) {
        return new float[]{
            0.5f * (float)(Math.sin(theta) * Math.cos(phi)),
            0.5f * (float)(Math.cos(theta)),
            0.5f * (float)(Math.sin(theta) * Math.sin(phi))
        };
    }
    private void buildScene() {
        // ring of buildings around the square (Algerian street facades)
        buildings = new Building[18];
        int[] cols = {0xF2E8D5, 0xE8DCC2, 0xEAD9B0, 0xF5F0E6, 0xE4D5B7, 0xF0E3C8};
        int bi = 0;
        for (int side = 0; side < 4 && bi < 18; side++) {
            int per = side < 2 ? 5 : 4;
            for (int i = 0; i < per && bi < 18; i++) {
                Building b = new Building();
                float t = (i - (per - 1) / 2f) * 11f + rnd.nextFloat() * 2f;
                float depth = 8f + rnd.nextFloat() * 4f;
                float h = 7f + rnd.nextFloat() * 8f;
                if (side == 0) { b.x = t; b.z = -(HALF_W + 14f + depth / 2); }
                else if (side == 1) { b.x = t; b.z = (HALF_W + 14f + depth / 2); }
                else if (side == 2) { b.x = -(HALF_L + 14f + depth / 2); b.z = t; }
                else { b.x = (HALF_L + 14f + depth / 2); b.z = t; }
                b.w = 9f + rnd.nextFloat() * 3f;
                b.d = depth;
                b.h = h;
                b.color = cols[rnd.nextInt(cols.length)];
                buildings[bi++] = b;
            }
        }
        // crowd on the two long stands
        java.util.ArrayList<CrowdPerson> cp = new java.util.ArrayList<>();
        int[] shirt = {0xD51B24, 0xC8102E, 0xF4C20D, 0x0B7A3B, 0xFFFFFF, 0x1E88E5,
                       0x2E7D32, 0x6A1B9A, 0xF57C00, 0x111111, 0x00838F};
        for (int side = 0; side < 2; side++) {
            float zBase = side == 0 ? -(HALF_W + 4.6f) : (HALF_W + 4.6f);
            for (int row = 0; row < 3; row++) {
                for (int i = 0; i < 30; i++) {
                    CrowdPerson p = new CrowdPerson();
                    p.x = -HALF_L + 2f + i * 2.1f + rnd.nextFloat() * .5f;
                    p.z = zBase + (side == 0 ? -1 : 1) * row * 1.35f;
                    p.y = 1.05f + row * 0.62f;
                    p.color = shirt[rnd.nextInt(shirt.length)];
                    p.phase = rnd.nextFloat() * 6.28f;
                    cp.add(p);
                }
            }
        }
        crowd = cp.toArray(new CrowdPerson[0]);

        // chair strips (long boxes) per row
        crowdStand = new float[6][];
        int si = 0;
        for (int side = 0; side < 2; side++) {
            float zBase = side == 0 ? -(HALF_W + 4.6f) : (HALF_W + 4.6f);
            for (int row = 0; row < 3; row++) {
                crowdStand[si++] = new float[]{0f, 0.72f + row * 0.62f,
                        zBase + (side == 0 ? -1 : 1) * row * 1.35f};
            }
        }
    }

    // ============================ frame ============================
    @Override
    public void onDrawFrame(GL10 gl) {
        long now = System.nanoTime();
        float dt = lastNs == 0 ? 0.016f : (now - lastNs) / 1_000_000_000f;
        lastNs = now;
        if (dt > 0.05f) dt = 0.05f;
        worldTime += dt;

        // --- slow-mo cinematic decay ---
        if (zoomT > 0) { zoomT -= dt; timeScale = zoomKind == 2 ? 0.28f : 0.38f; }
        else { timeScale = 1f; zoomKind = 0; }

        // --- input -> engine ---
        boolean pass = input.consumePass();
        boolean skill = input.consumeSkill();
        if (input.consumeSwitch()) autoSwitch();
        engine.setInput(input.moveX, input.moveY, input.shoot, input.shootPower,
                pass, skill, input.tackle, input.sprint);
        engine.step(dt * timeScale);

        // --- snapshot + events ---
        int need = engine.packSnapshot();
        if (need > 0) {
            int n = engine.pollEvents(evT, evM, evP);
            for (int i = 0; i < n; i++) handleEvent(evT[i], evM[i], evP[i], engine.eventPower(i));
            hudAcc += dt;
            if (hudAcc > 0.15f && listener != null) {
                hudAcc = 0;
                listener.onHud((int) engine.scoreA(), (int) engine.scoreB(),
                        engine.clock(), engine.state(), (int) engine.half());
            }
        }

        // --- camera ---
        float[] snap = engine.snapshot();
        float bx = snap[5], by = snap[6], bz = snap[7];
        int controlled = (int) snap[11];
        float[] eye = new float[3], tgt = new float[3];
        computeCamera(dt, snap, controlled, bx, by, bz, eye, tgt);

        Matrix.perspectiveM(proj, 0, zoomKind == 0 ? 52f : 34f,
                viewportW / (float) Math.max(1, viewportH), 0.1f, 400f);
        Matrix.setLookAtM(view, 0, eye[0], eye[1], eye[2], tgt[0], tgt[1], tgt[2], 0, 1, 0);
        Matrix.multiplyMM(vp, 0, proj, 0, view, 0);

        GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT | GLES20.GL_DEPTH_BUFFER_BIT);
        drawWorld(snap);
    }

    private int viewportW = 1280, viewportH = 720;
    @Override public void onSurfaceChanged(GL10 gl, int w, int h) {
        viewportW = w; viewportH = h;
        GLES20.glViewport(0, 0, w, h);
    }

    private void handleEvent(int type, int team, int player, float power) {
        if (listener != null) listener.onGameEvent(type, team, player, power);
        switch (type) {
            case Engine.EV_SHOT:
                sounds.play(SoundBank.KICK, 1f, 0.9f + power * 0.4f);
                zoomKind = 1; zoomT = Math.max(zoomT, 1.1f);
                break;
            case Engine.EV_GOAL:
                sounds.play(SoundBank.CROWD_GOAL, 1f, 1f);
                sounds.play(SoundBank.NET, 0.9f, 1f);
                zoomKind = 2; zoomT = 2.4f;
                break;
            case Engine.EV_SAVE:
                sounds.play(SoundBank.KICK, 0.8f, 1.3f);
                zoomKind = 1; zoomT = Math.max(zoomT, 0.8f);
                break;
            case Engine.EV_TACKLE:
                sounds.play(SoundBank.KICK, 0.7f, 0.7f);
                break;
            case Engine.EV_KICKOFF:
            case Engine.EV_HALFTIME:
            case Engine.EV_FULLTIME:
                sounds.play(SoundBank.WHISTLE, 1f, 1f);
                break;
            case Engine.EV_FOUL:
                sounds.play(SoundBank.WHISTLE, 0.9f, 0.85f);
                break;
            case Engine.EV_SKILL:
                sounds.play(SoundBank.KICK, 0.5f, 1.5f);
                break;
            default: break;
        }
    }

    /** تبديل تلقائي لأقرب لاعب من فريقنا للكرة. */
    public void autoSwitch() {
        float[] s = engine.snapshot();
        int n = (int) s[13];
        float bx = s[5], bz = s[7];
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < n; i++) {
            float[] p = {s[14 + i * 9], s[14 + i * 9 + 2]};
            float team = s[14 + i * 9 + 6], keeper = s[14 + i * 9 + 7];
            if (team != 0 || keeper == 1f) continue;
            float d = (p[0] - bx) * (p[0] - bx) + (p[1] - bz) * (p[1] - bz);
            if (d < bd) { bd = d; best = i; }
        }
        if (best >= 0) engine.setControlled(best);
    }

    private void computeCamera(float dt, float[] snap, int controlled,
                               float bx, float by, float bz, float[] eye, float[] tgt) {
        float cx = snap[14 + controlled * 9], cz = snap[14 + controlled * 9 + 2];
        if (zoomKind == 2) {
            // هدف كاميرا الاحتفال: تدور حول صاحب الهدف قرب المرمى
            float goalX = snap[0] + snap[1] >= 0 && bx > 0 ? HALF_L : -HALF_L;
            if (Math.abs(bx) < 4) goalX = bx >= 0 ? HALF_L : -HALF_L;
            float ang = worldTime * 0.9f;
            eye[0] = goalX + (goalX > 0 ? -6f : 6f) + (float) Math.cos(ang) * 5f;
            eye[1] = 2.6f;
            eye[2] = (float) Math.sin(ang) * 5f;
            tgt[0] = goalX * 0.92f; tgt[1] = 1.2f; tgt[2] = 0;
            return;
        }
        if (zoomKind == 1) {
            // زوم سينمائي على اللاعب عند التسديد (تفاصيل واقعية)
            float fx = (float) Math.cos(snap[14 + controlled * 9 + 3]);
            float fz = (float) Math.sin(snap[14 + controlled * 9 + 3]);
            eye[0] = cx - fx * 3.2f + 0.6f;
            eye[1] = 1.85f;
            eye[2] = cz - fz * 3.2f + 0.6f;
            tgt[0] = cx + fx * 0.5f; tgt[1] = 1.5f; tgt[2] = cz + fz * 0.5f;
            return;
        }
        // كاميرا البث: تتبع الكرة من جهة المدرّجات مع منعسة لطيفة
        float camX = bx * 0.72f;
        float dist = 26f + Math.abs(bz) * 0.25f;
        eye[0] = camX; eye[1] = 13.5f; eye[2] = dist;
        tgt[0] = camX * 0.9f + bx * 0.1f; tgt[1] = 1.2f; tgt[2] = bz * 0.35f;
        // منعسة عند اقتراب الكرة من المرمى
        float nearGoal = Math.max(0f, (Math.abs(bx) - 20f) / 12f);
        eye[1] -= nearGoal * 3.5f;
        eye[2] -= nearGoal * 7f;
    }

    // ============================ drawing ============================
    private void drawWorld(float[] snap) {
        float[] m = tmpM;

        // أرض الشارع (أسفلت)
        setModel(m, 0, -0.02f, 0, 0, 0, 0, 140, 1, 140);
        draw(quadBuf, 6, m, 0.24f, 0.24f, 0.26f, 1f);

        // عشب بخطوط متحدة (grass stripes)
        for (int i = 0; i < 16; i++) {
            float x = -HALF_L + (i + 0.5f) * (HALF_L * 2 / 16f);
            float g = (i % 2 == 0) ? 0.26f : 0.22f;
            setModel(m, x, 0.005f, 0, 0, 0, 0, HALF_L * 2 / 16f, 1, HALF_W * 2);
            draw(quadBuf, 6, m, 0.13f, g + 0.28f, 0.12f, 1f);
        }
        // خطوط الملعب
        float lw = 0.16f, ly = 0.02f, white = 0.95f;
        setModel(m, 0, ly, -HALF_W, 0, 0, 0, HALF_L * 2, 1, lw); draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, 0, ly, HALF_W, 0, 0, 0, HALF_L * 2, 1, lw);  draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, -HALF_L, ly, 0, 0, 0, 0, lw, 1, HALF_W * 2); draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, HALF_L, ly, 0, 0, 0, 0, lw, 1, HALF_W * 2);  draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, 0, ly, 0, 0, 0, 0, lw, 1, HALF_W * 2);       draw(quadBuf, 6, m, white, white, white, 1);
        // دائرة المنتصف
        Matrix.setIdentityM(m, 0);
        Matrix.translateM(m, 0, 0, ly + 0.005f, 0);
        Matrix.scaleM(m, 0, 6.5f, 1f, 6.5f);
        drawLines(circleBuf, circleVerts, m, white, white, white, 1);
        // مناطق الجزاء
        setModel(m, -HALF_L + 7f, ly, 0, 0, 0, 0, lw, 1, 14);   draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, -HALF_L + 3.5f, ly, -7, 0, 0, 0, 7, 1, lw);  draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, -HALF_L + 3.5f, ly, 7, 0, 0, 0, 7, 1, lw);   draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, HALF_L - 7f, ly, 0, 0, 0, 0, lw, 1, 14);     draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, HALF_L - 3.5f, ly, -7, 0, 0, 0, 7, 1, lw);   draw(quadBuf, 6, m, white, white, white, 1);
        setModel(m, HALF_L - 3.5f, ly, 7, 0, 0, 0, 7, 1, lw);    draw(quadBuf, 6, m, white, white, white, 1);

        drawBuildings(m);
        drawStands(m);
        drawGoals(m, snap);
        drawPlayers(snap, m);
        drawBall(snap, m);
    }

    private void drawBuildings(float[] m) {
        for (Building b : buildings) {
            setModel(m, b.x, b.h / 2, b.z, 0, 0, 0, b.w, b.h, b.d);
            draw(cubeBuf, cubeVerts, m,
                ((b.color >> 16) & 255) / 255f, ((b.color >> 8) & 255) / 255f,
                (b.color & 255) / 255f, 1f);
            // نوافذ زجاجية داكنة على الوجه المطلّ على الملعب
            boolean faceZ = Math.abs(b.z) > Math.abs(b.x);
            float fx = faceZ ? b.x : (b.x > 0 ? b.x - b.w / 2 - 0.02f : b.x + b.w / 2 + 0.02f);
            float fz = faceZ ? (b.z > 0 ? b.z - b.d / 2 - 0.02f : b.z + b.d / 2 + 0.02f) : b.z;
            for (int row = 0; row < 3; row++) {
                for (int col = 0; col < 4; col++) {
                    float u = (col - 1.5f) * (b.w / 5f);
                    float v = 2.2f + row * ((b.h - 3f) / 3f);
                    if (v > b.h - 1.2f) continue;
                    if (faceZ) setModel(m, b.x + u, v, fz, 0, 0, 0, 0.9f, 1.3f, 0.06f);
                    else setModel(m, fx, v, b.z + u, 0, 0, 0, 0.06f, 1.3f, 0.9f);
                    draw(cubeBuf, cubeVerts, m, 0.10f, 0.14f, 0.18f, 1f);
                    // شرفة/بنجر ( Algerian shutters )
                    if (faceZ) setModel(m, b.x + u, v - 0.85f, fz, 0, 0, 0, 1.1f, 0.18f, 0.14f);
                    else setModel(m, fx, v - 0.85f, b.z + u, 0, 0, 0, 0.14f, 0.18f, 1.1f);
                    draw(cubeBuf, cubeVerts, m, 0.16f, 0.36f, 0.34f, 1f);
                }
            }
        }
        // أعمدة إنارة الشارع
        for (int i = -2; i <= 2; i++) {
            setModel(m, i * 14f, 3f, -(HALF_W + 8f), 0, 0, 0, 0.22f, 6f, 0.22f);
            draw(cubeBuf, cubeVerts, m, 0.2f, 0.2f, 0.22f, 1f);
            setModel(m, i * 14f, 6.2f, -(HALF_W + 7.6f), 0, 0, 0, 1.6f, 0.2f, 0.5f);
            draw(cubeBuf, cubeVerts, m, 0.85f, 0.8f, 0.55f, 1f);
            setModel(m, i * 14f, 6.05f, -(HALF_W + 7.6f), 0, 0, 0, 0.9f, 0.22f, 0.4f);
            draw(cubeBuf, cubeVerts, m, 1f, 0.95f, 0.6f, 1f);
        }
    }

    private void drawStands(float[] m) {
        // مدرّجات خرسانية + كراسي
        for (int side = 0; side < 2; side++) {
            float z = side == 0 ? -(HALF_W + 5.4f) : (HALF_W + 5.4f);
            for (int row = 0; row < 3; row++) {
                float zz = z + (side == 0 ? -1 : 1) * row * 1.35f;
                setModel(m, 0, 0.36f + row * 0.62f, zz, 0, 0, 0, HALF_L * 2 + 4, 0.72f + row * 0.62f, 1.35f);
                draw(cubeBuf, cubeVerts, m, 0.52f, 0.5f, 0.47f, 1f);
            }
        }
        // شريط الكراسي
        for (float[] cs : crowdStand) {
            setModel(m, cs[0], cs[1] + 0.2f, cs[2], 0, 0, 0, HALF_L * 2 + 2, 0.12f, 0.8f);
            draw(cubeBuf, cubeVerts, m, 0.75f, 0.16f, 0.14f, 1f);
        }
        // الجمهور (يتلوّى ويقف عند الأهداف)
        boolean cheering = engine.state() == Engine.STATE_GOAL;
        for (CrowdPerson p : crowd) {
            float bob = (float) Math.sin(worldTime * 3.1f + p.phase) * 0.07f;
            if (cheering) bob = (float) Math.abs(Math.sin(worldTime * 9f + p.phase)) * 0.45f;
            setModel(m, p.x, p.y + bob + (cheering ? 0.3f : 0f), p.z, 0, 0, 0, 0.42f, 0.62f, 0.3f);
            float r = ((p.color >> 16) & 255) / 255f, g = ((p.color >> 8) & 255) / 255f,
                  b = (p.color & 255) / 255f;
            draw(cubeBuf, cubeVerts, m, r, g, b, 1f);
            // رأس
            setModel(m, p.x, p.y + bob + (cheering ? 0.3f : 0f) + 0.42f, p.z, 0, 0, 0, 0.26f, 0.26f, 0.26f);
            draw(sphereBuf, sphereVerts, m, 0.85f, 0.66f, 0.5f, 1f);
        }
    }

    private void drawGoals(float[] m, float[] snap) {
        float netShake = snap[12];
        for (int side = 0; side < 2; side++) {
            float gx = side == 0 ? -HALF_L : HALF_L;
            // قائمان + عارضة (بيضاء)
            setModel(m, gx, GOAL_H / 2, -GOAL_HW, 0, 0, 0, 0.12f, GOAL_H, 0.12f);
            draw(cubeBuf, cubeVerts, m, 0.96f, 0.96f, 0.96f, 1f);
            setModel(m, gx, GOAL_H / 2, GOAL_HW, 0, 0, 0, 0.12f, GOAL_H, 0.12f);
            draw(cubeBuf, cubeVerts, m, 0.96f, 0.96f, 0.96f, 1f);
            setModel(m, gx, GOAL_H, 0, 0, 0, 0, 0.12f, 0.12f, GOAL_HW * 2);
            draw(cubeBuf, cubeVerts, m, 0.96f, 0.96f, 0.96f, 1f);
            // الشبكة (تهتز عند الهدف)
            Matrix.setIdentityM(m, 0);
            Matrix.translateM(m, 0, gx, 0, 0);
            if (side == 0) Matrix.rotateM(m, 0, 180, 0, 1, 0); // الشبكة خلف المرمى دائماً
            float sh = netShake * 0.12f * (float) Math.sin(worldTime * 46f);
            Matrix.translateM(m, 0, sh, sh * 0.4f, sh * 0.7f);
            drawLines(netBuf, netVerts, m, 0.92f, 0.94f, 0.97f, 0.85f);
        }
    }

    private void drawPlayers(float[] snap, float[] m) {
        int n = (int) snap[13];
        int controlled = (int) snap[11];
        for (int i = 0; i < n; i++) {
            int o = 14 + i * 9;
            float px = snap[o], py = snap[o + 1], pz = snap[o + 2];
            float facing = snap[o + 3];
            int anim = (int) snap[o + 4];
            float phase = snap[o + 5];
            boolean isHome = snap[o + 6] == 0f;
            boolean keeper = snap[o + 7] == 1f;
            int action = (int) snap[o + 8];

            Teams.Club club = Teams.ALL[isHome ? homeIdx : awayIdx];
            int kit = keeper ? 0x00A86B : club.kit;
            int kit2 = keeper ? 0x111111 : club.shorts;
            float kr = ((kit >> 16) & 255) / 255f, kg = ((kit >> 8) & 255) / 255f,
                  kb = (kit & 255) / 255f;
            float sr = ((kit2 >> 16) & 255) / 255f, sg = ((kit2 >> 8) & 255) / 255f,
                  sb = (kit2 & 255) / 255f;

            // ظل
            Matrix.setIdentityM(m, 0);
            Matrix.translateM(m, 0, px, 0.03f, pz);
            Matrix.scaleM(m, 0, 1.15f, 1, 0.75f);
            drawLines(circleBuf, circleVerts, m, 0f, 0f, 0f, 0.35f);

            // حلقة اللاعب المتحكَّم به
            if (i == controlled) {
                Matrix.setIdentityM(m, 0);
                Matrix.translateM(m, 0, px, 0.05f, pz);
                Matrix.scaleM(m, 0, 0.85f, 1, 0.85f);
                drawLines(circleBuf, circleVerts, m, 1f, 0.85f, 0.1f, 0.95f);
            }

            // وضعية الجسم: سقوط / احتفال
            float fallAng = 0;
            if (anim == Engine.ANIM_FALL) fallAng = 1.45f;
            else if (anim == Engine.ANIM_GETUP) fallAng = 0.7f;

            float[] body = new float[16];
            Matrix.setIdentityM(body, 0);
            Matrix.translateM(body, 0, px, 0.95f, pz);
            Matrix.rotateM(body, 0, (float) Math.toDegrees(-facing), 0, 1, 0);
            if (fallAng > 0) Matrix.rotateM(body, 0, (float) Math.toDegrees(fallAng), 0, 0, 1);

            // --- أرجل ---
            float legSwing = 0, armSwing = 0;
            boolean running = anim == Engine.ANIM_RUN || anim == Engine.ANIM_SPRINT;
            if (running) {
                float amp = anim == Engine.ANIM_SPRINT ? 55f : 38f;
                legSwing = (float) Math.sin(phase) * amp;
                armSwing = -legSwing * 0.8f;
            } else if (anim == Engine.ANIM_KICK) {
                legSwing = 65f; armSwing = -30f;
            } else if (anim == Engine.ANIM_TACKLE) {
                legSwing = 80f;
            } else if (anim == Engine.ANIM_IDLE) {
                legSwing = (float) Math.sin(worldTime * 2f) * 3f;
            } else if (anim == Engine.ANIM_CELEBRATE) {
                armSwing = -150f;
                legSwing = (float) Math.sin(phase * 2) * 25f;
            } else if (anim == Engine.ANIM_SAVE) {
                armSwing = -95f; legSwing = 30f;
            } else if (anim == Engine.ANIM_DRIBBLE) {
                legSwing = (float) Math.sin(phase * 2) * 30f;
            }

            drawLimb(body, 0.14f, 0f, 0f, legSwing, 0.17f, 0.85f, 0.19f, 0.10f, 0.10f, 0.10f); // رجل يسار (مفصل الورك)
            drawLimb(body, -0.14f, 0f, 0f, -legSwing, 0.17f, 0.85f, 0.19f, 0.10f, 0.10f, 0.10f); // رجل يمين
            // حذاء
            drawFoot(body, 0.14f, -0.85f, legSwing, 1f, 0.85f, 0.1f);
            drawFoot(body, -0.14f, -0.85f, -legSwing, 1f, 0.85f, 0.1f);

            // --- شورت ---
            setLocal(body, m, 0, -0.28f, 0, 0, 0, 0, 0.46f, 0.34f, 0.3f);
            draw(cubeBuf, cubeVerts, m, sr, sg, sb, 1f);

            // --- جذع القميص ---
            setLocal(body, m, 0, 0.12f, 0, 0, 0, 0, 0.5f, 0.62f, 0.3f);
            draw(cubeBuf, cubeVerts, m, kr, kg, kb, 1f);
            // شريط الصدر بلون ثانوي
            setLocal(body, m, 0, 0.2f, 0.005f, 0, 0, 0, 0.52f, 0.14f, 0.31f);
            draw(cubeBuf, cubeVerts, m, sr, sg, sb, 1f);

            // --- ذراعان ---
            drawArm(body, 0.32f, 0.36f, armSwing, kr, kg, kb);
            drawArm(body, -0.32f, 0.36f, -armSwing, kr, kg, kb);

            // --- رأس + شعر (يتحرك مع الهواء) + عينان ---
            float headY = 0.62f;
            setLocal(body, m, 0, headY, 0, 0, 0, 0, 0.3f, 0.32f, 0.3f);
            draw(sphereBuf, sphereVerts, m, 0.87f, 0.66f, 0.5f, 1f); // بشرة
            float hairSway = (float) Math.sin(worldTime * 2.4f + phase * 0.7f) * 8f;
            // شعر: قبّة أعلى الرأس تتمايل
            float[] hair = new float[16];
            System.arraycopy(body, 0, hair, 0, 16);
            Matrix.translateM(hair, 0, 0, headY + 0.1f, -0.03f);
            Matrix.rotateM(hair, 0, hairSway, 1, 0, 0);
            Matrix.scaleM(hair, 0, 0.32f, 0.22f, 0.32f);
            draw(sphereBuf, sphereVerts, hair, 0.12f, 0.09f, 0.06f, 1f);
            // عينان (تظهران في الزوم)
            float[] eye = new float[16];
            System.arraycopy(body, 0, eye, 0, 16);
            Matrix.translateM(eye, 0, 0.08f, headY + 0.02f, 0.14f);
            Matrix.scaleM(eye, 0, 0.05f, 0.05f, 0.05f);
            draw(sphereBuf, sphereVerts, eye, 0.08f, 0.06f, 0.05f, 1f);
            System.arraycopy(body, 0, eye, 0, 16);
            Matrix.translateM(eye, 0, -0.08f, headY + 0.02f, 0.14f);
            Matrix.scaleM(eye, 0, 0.05f, 0.05f, 0.05f);
            draw(sphereBuf, sphereVerts, eye, 0.08f, 0.06f, 0.05f, 1f);
            // عرق: خط لامع على الجبين عند الجري القوي
            if (anim == Engine.ANIM_SPRINT || anim == Engine.ANIM_KICK) {
                System.arraycopy(body, 0, eye, 0, 16);
                Matrix.translateM(eye, 0, 0, headY + 0.12f, 0.12f);
                Matrix.scaleM(eye, 0, 0.22f, 0.05f, 0.1f);
                draw(sphereBuf, sphereVerts, eye, 0.75f, 0.88f, 0.95f, 0.9f);
            }
            // حارس: قفازات بلون فاتح
            if (keeper) {
                System.arraycopy(body, 0, eye, 0, 16);
                Matrix.translateM(eye, 0, 0.42f, 0.05f, 0.2f);
                Matrix.scaleM(eye, 0, 0.14f, 0.14f, 0.14f);
                draw(sphereBuf, sphereVerts, eye, 1f, 0.9f, 0.2f, 1f);
            }
        }
    }

    /** يرسم طرفاً معلّقاً بمفصل (pivot عند موضعه داخل body) ودوران بالدرجات. */
    private void drawLimb(float[] body, float px, float py, float pz, float deg,
                          float sx, float sy, float sz, float r, float g, float b) {
        float[] part = new float[16];
        System.arraycopy(body, 0, part, 0, 16);
        Matrix.translateM(part, 0, px, py, pz);
        Matrix.rotateM(part, 0, deg, 1, 0, 0);
        Matrix.translateM(part, 0, 0, -sy / 2f, 0);
        Matrix.scaleM(part, 0, sx, sy, sz);
        draw(cubeBuf, cubeVerts, part, r, g, b, 1f);
    }

    private void drawFoot(float[] body, float px, float py, float swingDeg,
                          float r, float g, float b) {
        float[] part = new float[16];
        System.arraycopy(body, 0, part, 0, 16);
        Matrix.translateM(part, 0, px, py, 0);
        Matrix.rotateM(part, 0, swingDeg, 1, 0, 0);
        Matrix.translateM(part, 0, 0.06f, -0.04f, 0.05f);
        Matrix.scaleM(part, 0, 0.19f, 0.13f, 0.32f);
        draw(cubeBuf, cubeVerts, part, r, g, b, 1f);
    }

    private void drawArm(float[] body, float px, float py, float deg,
                         float kr, float kg, float kb) {
        float[] part = new float[16];
        System.arraycopy(body, 0, part, 0, 16);
        Matrix.translateM(part, 0, px, py, 0);
        Matrix.rotateM(part, 0, deg, 1, 0, 0);
        Matrix.translateM(part, 0, 0, -0.28f, 0);
        Matrix.scaleM(part, 0, 0.14f, 0.56f, 0.15f);
        draw(cubeBuf, cubeVerts, part, kr, kg, kb, 1f);      // كم
        // ساعد بشرة
        float[] fore = new float[16];
        System.arraycopy(part, 0, fore, 0, 16);
        Matrix.translateM(fore, 0, 0, -0.34f, 0);
        Matrix.scaleM(fore, 0, 1.02f, 0.45f, 1.02f);
        draw(cubeBuf, cubeVerts, fore, 0.87f, 0.66f, 0.5f, 1f);
    }

    private float ballRotX = 0, ballRotZ = 0;
    private void drawBall(float[] snap, float[] m) {
        float bx = snap[5], by = snap[6], bz = snap[7];
        float vx = snap[8], vz = snap[10];
        ballRotX += (vz / 0.11f) * 0.016f;
        ballRotZ -= (vx / 0.11f) * 0.016f;

        Matrix.setIdentityM(m, 0);
        Matrix.translateM(m, 0, bx, by, bz);
        Matrix.rotateM(m, 0, (float) Math.toDegrees(ballRotX), 1, 0, 0);
        Matrix.rotateM(m, 0, (float) Math.toDegrees(ballRotZ), 0, 0, 1);
        Matrix.scaleM(m, 0, 0.22f, 0.22f, 0.22f);
        draw(sphereBuf, sphereVerts, m, 0.97f, 0.97f, 0.97f, 1f);
        // بقع سوداء (ألواح الكرة)
        float[][] patches = {{0.5f,0,0},{-0.5f,0,0},{0,0.5f,0},{0,-0.5f,0},{0,0,0.5f},{0,0,-0.5f}};
        for (float[] p : patches) {
            float[] pm = new float[16];
            System.arraycopy(m, 0, pm, 0, 16);
            Matrix.translateM(pm, 0, p[0] * 0.92f, p[1] * 0.92f, p[2] * 0.92f);
            Matrix.scaleM(pm, 0, 0.42f, 0.42f, 0.42f);
            draw(sphereBuf, sphereVerts, pm, 0.08f, 0.08f, 0.09f, 1f);
        }
        // ظل الكرة
        Matrix.setIdentityM(m, 0);
        Matrix.translateM(m, 0, bx, 0.04f, bz);
        Matrix.scaleM(m, 0, 0.34f, 1, 0.34f);
        drawLines(circleBuf, circleVerts, m, 0f, 0f, 0f, 0.4f);
    }

    // ---------- low-level helpers ----------
    private void setModel(float[] m, float x, float y, float z,
                          float rx, float ry, float rz, float sx, float sy, float sz) {
        Matrix.setIdentityM(m, 0);
        Matrix.translateM(m, 0, x, y, z);
        if (rx != 0) Matrix.rotateM(m, 0, rx, 1, 0, 0);
        if (ry != 0) Matrix.rotateM(m, 0, ry, 0, 1, 0);
        if (rz != 0) Matrix.rotateM(m, 0, rz, 0, 0, 1);
        Matrix.scaleM(m, 0, sx, sy, sz);
    }

    private void setLocal(float[] parent, float[] out, float x, float y, float z,
                          float rx, float ry, float rz, float sx, float sy, float sz) {
        System.arraycopy(parent, 0, out, 0, 16);
        Matrix.translateM(out, 0, x, y, z);
        if (rx != 0) Matrix.rotateM(out, 0, rx, 1, 0, 0);
        if (ry != 0) Matrix.rotateM(out, 0, ry, 0, 1, 0);
        if (rz != 0) Matrix.rotateM(out, 0, rz, 0, 0, 1);
        Matrix.scaleM(out, 0, sx, sy, sz);
    }

    private final float[] mvp = new float[16];
    private void draw(FloatBuffer buf, int count, float[] model, float r, float g, float b, float a) {
        Matrix.multiplyMM(mvp, 0, vp, 0, model, 0);
        GLES20.glUseProgram(prog);
        GLES20.glUniformMatrix4fv(uMvpLoc, 1, false, mvp, 0);
        GLES20.glUniform4f(uColorLoc, r, g, b, a);
        GLES20.glEnableVertexAttribArray(aPosLoc);
        GLES20.glVertexAttribPointer(aPosLoc, 3, GLES20.GL_FLOAT, false, 0, buf);
        GLES20.glDrawArrays(GLES20.GL_TRIANGLES, 0, count);
    }

    private void drawLines(FloatBuffer buf, int count, float[] model, float r, float g, float b, float a) {
        Matrix.multiplyMM(mvp, 0, vp, 0, model, 0);
        GLES20.glUseProgram(prog);
        GLES20.glUniformMatrix4fv(uMvpLoc, 1, false, mvp, 0);
        GLES20.glUniform4f(uColorLoc, r, g, b, a);
        GLES20.glLineWidth(3f);
        GLES20.glEnableVertexAttribArray(aPosLoc);
        GLES20.glVertexAttribPointer(aPosLoc, 3, GLES20.GL_FLOAT, false, 0, buf);
        GLES20.glDrawArrays(GLES20.GL_LINES, 0, count);
    }

    public void shutdown() {
        sounds.release();
        engine.destroy();
    }
}
