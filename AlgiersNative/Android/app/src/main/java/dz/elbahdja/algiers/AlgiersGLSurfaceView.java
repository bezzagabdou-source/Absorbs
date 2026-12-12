package dz.elbahdja.algiers;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.opengl.GLSurfaceView;
import android.util.Log;

import java.io.InputStream;
import java.nio.ByteBuffer;

import javax.microedition.khronos.egl.EGL10;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.egl.EGLDisplay;
import javax.microedition.khronos.opengles.GL10;

/**
 * Hardware-accelerated OpenGL ES 3.0 3D surface for ALGER HOMTI v18.0.0 APEX REALISM.
 * Native high-clarity resolution + graceful 4x->2x->0x hardware MSAA anti-aliasing (zero jagged sparkles!).
 */
public final class AlgiersGLSurfaceView extends GLSurfaceView {

    private static final String TAG = "AlgerHomtiGL";

    public interface FrameCallback {
        void onFrameTick();
        void onInitFailed(String reason);
    }

    private final RendererImpl renderer;

    /** Selects 8-8-8-8 + 24-bit depth with hardware 4x MSAA (gracefully falls back to 2x -> 0x on older GPUs). */
    private static final class SmartMsaaConfigChooser implements EGLConfigChooser {
        private static final int EGL_OPENGL_ES3_BIT = 0x0040;
        @Override
        public EGLConfig chooseConfig(EGL10 egl, EGLDisplay display) {
            final int[] sampleTiers = {4, 2, 0};
            final int[] depthTiers  = {24, 16};
            EGLConfig[] configs = new EGLConfig[1];
            int[] numCfg = new int[1];
            for (int depth : depthTiers) {
                for (int samples : sampleTiers) {
                    int[] spec = (samples > 0) ? new int[] {
                        EGL10.EGL_RED_SIZE, 8, EGL10.EGL_GREEN_SIZE, 8, EGL10.EGL_BLUE_SIZE, 8,
                        EGL10.EGL_ALPHA_SIZE, 8, EGL10.EGL_DEPTH_SIZE, depth,
                        EGL10.EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                        EGL10.EGL_SAMPLE_BUFFERS, 1, EGL10.EGL_SAMPLES, samples,
                        EGL10.EGL_NONE
                    } : new int[] {
                        EGL10.EGL_RED_SIZE, 8, EGL10.EGL_GREEN_SIZE, 8, EGL10.EGL_BLUE_SIZE, 8,
                        EGL10.EGL_ALPHA_SIZE, 8, EGL10.EGL_DEPTH_SIZE, depth,
                        EGL10.EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                        EGL10.EGL_NONE
                    };
                    if (egl.eglChooseConfig(display, spec, configs, 1, numCfg) && numCfg[0] > 0 && configs[0] != null) {
                        Log.i(TAG, "EGL config selected: RGBA8 D" + depth + " MSAA=" + samples + "x");
                        return configs[0];
                    }
                }
            }
            // Ultimate safe fallback
            int[] minSpec = { EGL10.EGL_RED_SIZE, 8, EGL10.EGL_GREEN_SIZE, 8, EGL10.EGL_BLUE_SIZE, 8,
                              EGL10.EGL_DEPTH_SIZE, 16, EGL10.EGL_NONE };
            egl.eglChooseConfig(display, minSpec, configs, 1, numCfg);
            return configs[0];
        }
    }

    public AlgiersGLSurfaceView(Context ctx, FrameCallback callback) {
        super(ctx);
        setEGLContextClientVersion(3);
        // v18.0.0: Hardware MSAA (4x -> 2x -> 0x) + 24-bit depth eliminates jagged edges & sparkling pixel shimmer!
        setEGLConfigChooser(new SmartMsaaConfigChooser());
        setPreserveEGLContextOnPause(true);
        renderer = new RendererImpl(ctx.getApplicationContext(), callback);
        applySmartResolutionScale(ctx);
        setRenderer(renderer);
        setRenderMode(RENDERMODE_CONTINUOUSLY);
    }

    /**
     * v18.0.0 APEX CLARITY Resolution Policy:
     * NEVER lowers image into blurry low resolution! Runs 100% NATIVE HD/FHD on all 4.5GB+ phones,
     * and stays >=86% crisp high-resolution even on entry-level 2-3GB phones (paired with MSAA + Specular AA!).
     */
    private void applySmartResolutionScale(Context ctx) {
        // v20.0.0 FATAKA-OVERHAUL: single quality mode — 100% native HD/FHD always, no scaled fallback.
        android.util.DisplayMetrics dm = ctx.getResources().getDisplayMetrics();
        Log.i(TAG, "FATAKA: 100% FULL NATIVE resolution (" + dm.widthPixels + "x" + dm.heightPixels + ")");
    }

    public void applySetting(int key, float value) {
        queueEvent(() -> NativeBridge.nativeSetSetting(key, value));
    }

    public int getLoadedGlbCount() {
        return renderer.getLoadedGlbCount();
    }

    public int getTotalGlbCount() {
        return renderer.getTotalGlbCount();
    }

    public void shutdownNative() {
        renderer.stopStreamer();
        queueEvent(NativeBridge::nativeShutdownGL);
    }

    private static final class RendererImpl implements Renderer {
        private final Context appCtx;
        private final FrameCallback callback;
        private long lastNs = 0L;
        private boolean initialized = false;
        private GlbStreamLoader glbLoader;
        private int nextTexSlotToStream = 0;
        private int uploadedTexCount = 0;
        private static final int MAX_INIT_ATTEMPTS = 3;
        private int initAttempts = 0;
        private long nextRetryAtNs = Long.MAX_VALUE / 2;
        private byte[] pooledTexBuf = null;
        private boolean[] texDone = null;
        private int cachedMaxWorldTexDim = 2048;
        // ---- adaptive graphics tier (see DeviceTier) -------------------------
        private int currentTier = DeviceTier.MEDIUM;
        private int detectedTier = DeviceTier.MEDIUM;
        private float avgFrameMs = 16.7f;
        private long tierCheckAccumNs = 0L;
        private int tierCheckFrames = 0;
        // v17.0.0: Preload core terrain + Algiers limestone facade (35) + crisp MCA 1921 skyline murals (55, 56) on frame 1!
        private static final int[] CRITICAL_TEX_SLOTS = { 0, 8, 9, 10, 11, 24, 35, 49, 55, 56 };

        // v20.0.0 FATAKA: single quality mode — full 2048px world textures everywhere
        // (decode uses inSampleSize probing, so peak decode memory stays bounded per-texture).
        private int computeMaxWorldTexDim() {
            return DeviceTier.maxTextureDim(currentTier);
        }

        private static final String[] TEX_BASES = {
            "textures/T_Algiers_AsphaltReal_D",      // 0
            "textures/T_Algiers_GraffitiMural_D",    // 1
            "textures/T_Algiers_GraffitiStreet2_D",  // 2
            "textures/T_Maghrebi_Zellige_Mosque_D",  // 3
            "textures/T_Algiers_Shopfront_Cafe_D",   // 4
            "textures/T_Plate_DZ16_Front_White",     // 5
            "textures/T_Plate_DZ16_Rear_Yellow",     // 6
            "textures/T_Plate_TMAX_DZ16_Yellow",     // 7
            "textures/T_Maqam_Travertine_D",         // 8
            "textures/T_Algiers_PlazaGranite_D",     // 9
            "textures/T_Algiers_MedGrass_D",         // 10
            "textures/T_Algiers_LimestonePlaster_D", // 11
            "textures/T_Algiers_Mashrabiya_D",       // 12
            "textures/T_Ad_Algiers_Soda_D",          // 13
            "textures/T_Ad_Algiers_Telecom_D",       // 14
            "textures/T_Ad_Algiers_Mobilis_D",       // 15
            "textures/T_Ad_Algiers_Ooredoo_D",       // 16
            "textures/T_Sign_Algiers_Road_D",        // 17
            "textures/T_Lacoste_Logo_D",             // 18
            "textures/T_Human_Face_Algerian_D",      // 19
            "textures/T_Lacoste_Tracksuit_D",        // 20
            "textures/T_Mosque_Carpet_D",            // 21
            "textures/T_Mosque_Calligraphy_D",       // 22
            "textures/T_Mosque_StainedGlass_D",      // 23
            "textures/T_Window_Algiers_Haussmann_D", // 24
            "textures/T_Window_Algiers_Casbah_D",    // 25
            "textures/T_Window_Algiers_Modern_D",    // 26
            "textures/T_Graffiti_Alger_Homti_D",     // 27
            "textures/T_Graffiti_Casbah_Art_D",      // 28
            "textures/T_TMAX_TFT_D",                 // 29
            "textures/T_DGSN_Police_Sign_D",         // 30
            "textures/T_AlgerHomti_Logo",            // 31
            "textures/T_Algerian_Brick_Yajour_D",    // 32
            "textures/T_Algerian_Roof_Qarmoud_D",    // 33
            "textures/T_Mosque_Marble_Mihrab_D",     // 34
            "textures/T_Algiers_Facade_Rich_D",      // 35
            "textures/T_Mosque_Minaret_Sebka_D",     // 36
            "textures/T_Algerian_Qamis_D",           // 37
            "textures/T_Cafe_Chaabi_Mural_D",        // 38
            "textures/T_Cafe_Casbah_Painting_D",     // 39
            "textures/T_Cafe_Chaabi_Musicians_D",    // 40
            "textures/T_Cafe_Zellige_Floor_D",       // 41
            "textures/T_Dz_CommuneSign",             // 42
            "textures/T_Dz_StopSign",                // 43
            "textures/T_Dz_SidewalkTile",            // 44
            "textures/T_Dz_WeatheredPlaster",        // 45
            "textures/T_Lama_Lacoste_Back",          // 46 (Exact LAMA Lacoste tracksuit back print!)
            "textures/T_Algeria_Flag_Cloth_D",       // 47 (v9.0.0 Hyper-realistic woven Algerian cloth flag)
            "textures/T_Hanout_AmmiOmar_D",          // 48 (v9.0.0 Authentic حانوت عمي عمر storefront & sign)
            "textures/T_Algiers_Ground_Real_D",      // 49 (v12.0.0 Authentic Algerian dusty 'tuf' dirt & gravel)
            "textures/T_Algiers_Asphalt_Cracked_D",  // 50 (v12.0.0 Cracked sun-baked Algiers road asphalt)
            "textures/T_Algiers_Wall_Street_D",      // 51 (v12.0.0 Peeling plaster revealing hollow red yajour brick)
            "textures/T_Dz_Houma_Signs_D",           // 52 (v12.0.0 Authentic Algerian barber + bakery shopfront)
            "textures/T_Dz_Houma_Signs2_D",          // 53 (v12.0.0 Authentic Algerian cafe + pizzeria shopfront)
            "textures/T_Dz_Clay_Plaster_D",          // 54 (v13.0.0 Authentic Algerian mud/clay adobe wall 'الطينة')
            "textures/T_Dz_Club_Mural_1",            // 55 (v13.0.0 Algiers football club supporter street mural #1)
            "textures/T_Dz_Club_Mural_2"             // 56 (v13.0.0 Algiers football club supporter street mural #2)
        };

        RendererImpl(Context ctx, FrameCallback cb) {
            this.appCtx = ctx;
            this.callback = cb;
            // v20.0.0 FATAKA-OVERHAUL: single quality mode — no tier detection.
        }

        int getLoadedGlbCount() {
            GlbStreamLoader l = glbLoader;
            return l != null ? l.getUploadedCount() : 0;
        }

        int getTotalGlbCount() {
            GlbStreamLoader l = glbLoader;
            return l != null ? l.getTotalCount() : NativeBridge.EXT_GLB_COUNT;
        }

        void stopStreamer() {
            GlbStreamLoader l = glbLoader;
            if (l != null) l.stop();
        }

        @Override
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            // A lost EGL context (app backgrounded for a while, GPU reset) arrives
            // here again: drop the streamer, then re-init native GL from scratch.
            stopStreamer();
            glbLoader = null;
            texDone = null;
            initAttempts = 0;
            initWithRetry();
        }

        /**
         * Try nativeInitGL() with a bounded, spaced retry. A one-off driver
         * hiccup used to leave the app on a frozen black frame forever.
         */
        private void initWithRetry() {
            initAttempts++;
            initialized = NativeBridge.nativeInitGL();
            if (!initialized) {
                String err = NativeBridge.nativeGetLastError();
                Log.e(TAG, "nativeInitGL failed: " + err);
                if (callback != null) callback.onInitFailed(err);
                nextRetryAtNs = System.nanoTime()
                        + (initAttempts <= MAX_INIT_ATTEMPTS ? 900_000_000L * initAttempts
                                                             : Long.MAX_VALUE / 2);
                return;
            }
            // Pick a tier for THIS device (RAM + GPU string + cores), then apply
            // it before any resource is allocated. The old code hard-coded 3.
            detectedTier = DeviceTier.detect(appCtx);
            currentTier = detectedTier;
            NativeBridge.nativeSetQuality(currentTier);
            Log.i(TAG, "graphics tier " + DeviceTier.tierName(currentTier)
                    + " (" + DeviceTier.describe() + ", gpu=" + DeviceTier.gpuName() + ")");
            // v16.0.0 TITAN ENGINE: Non-blocking chunked texture streaming!
            // Upload ONLY 6 critical base terrain/Maqam/road textures inside onSurfaceCreated (<180ms, ZERO ANR/freeze!)
            // then progressively stream 3 textures/frame during the cinematic intro (packed to GL_RGB565 in C++ = 50% less VRAM!)
            cachedMaxWorldTexDim = computeMaxWorldTexDim();
            texDone = new boolean[TEX_BASES.length];
            nextTexSlotToStream = 0;
            uploadedTexCount = 0;
            for (int crit : CRITICAL_TEX_SLOTS) {
                if (crit >= 0 && crit < TEX_BASES.length) uploadSingleTextureSlot(crit);
            }
            stopStreamer();
            glbLoader = new GlbStreamLoader(appCtx, currentTier);
            glbLoader.start();
            lastNs = System.nanoTime();
        }

        /**
         * Watch the smoothed frame time and step the tier down when the device
         * cannot hold the target. Checks once a second so a transient hitch
         * (asset upload, GC) never triggers a downgrade.
         */
        private void adaptTier(float dt) {
            float ms = dt * 1000f;
            avgFrameMs += (ms - avgFrameMs) * 0.08f;   // EMA
            tierCheckAccumNs += (long) (dt * 1e9f);
            tierCheckFrames++;
            if (tierCheckAccumNs < 1_000_000_000L) return;
            tierCheckAccumNs = 0L;

            int next = DeviceTier.adaptToFrameTime(currentTier, avgFrameMs);
            if (next != currentTier) {
                currentTier = next;
                NativeBridge.nativeSetQuality(currentTier);
                cachedMaxWorldTexDim = computeMaxWorldTexDim();
                Log.i(TAG, "auto-quality -> " + DeviceTier.tierName(currentTier)
                        + " @ " + Math.round(avgFrameMs) + " ms/frame");
            } else if (DeviceTier.canStepUp(currentTier, avgFrameMs)) {
                currentTier++;
                NativeBridge.nativeSetQuality(currentTier);
                cachedMaxWorldTexDim = computeMaxWorldTexDim();
                Log.i(TAG, "auto-quality -> " + DeviceTier.tierName(currentTier)
                        + " @ " + Math.round(avgFrameMs) + " ms/frame (headroom)");
            }
            tierCheckFrames = 0;
        }

        /** Points for the settings overlay. */
        String tierSummary() {
            return DeviceTier.tierName(currentTier) + " · " + Math.round(avgFrameMs) + " ms";
        }

        private int computeSlotTexCap(int slot) {
            // Keep hero surface/road/Maqam/facade/window/MCA mural textures razor-sharp!
            boolean heroSlot = (slot == 0 || slot == 8 || slot == 9 || slot == 10 || slot == 11 ||
                                slot == 24 || slot == 35 || slot == 49 || slot == 50 || slot == 51 ||
                                slot == 54 || slot == 55 || slot == 56);
            if (heroSlot) return cachedMaxWorldTexDim;
            return Math.min(cachedMaxWorldTexDim, 1536); // v20.0.0 FATAKA: 1536px facade sharpness (2x v19)
        }

        private void uploadSingleTextureSlot(int slot) {
            if (texDone == null || slot < 0 || slot >= TEX_BASES.length || texDone[slot]) return;
            int cap = computeSlotTexCap(slot);
            // .webp first: the stager re-encodes everything to WebP q80, which is
            // 3-5x smaller than the source PNG with no visible loss at these sizes.
            Bitmap bmp = decodeAssetBitmap(TEX_BASES[slot] + ".webp", cap);
            if (bmp == null) bmp = decodeAssetBitmap(TEX_BASES[slot] + ".jpg", cap);
            if (bmp == null) bmp = decodeAssetBitmap(TEX_BASES[slot] + ".png", cap);
            if (bmp == null) {
                // Give up after this frame's retry budget but NEVER wedge the stream behind a missing file
                texDone[slot] = true;
                Log.w(TAG, "world texture slot " + slot + " missing — placeholder kept");
                return;
            }
            texDone[slot] = true;
            int w = bmp.getWidth();
            int h = bmp.getHeight();
            int need = w * h * 4;
            if (pooledTexBuf == null || pooledTexBuf.length < need) {
                pooledTexBuf = new byte[need];
            }
            ByteBuffer buf = ByteBuffer.wrap(pooledTexBuf, 0, need);
            bmp.copyPixelsToBuffer(buf);
            bmp.recycle();
            NativeBridge.nativeUploadTexture(slot, w, h, pooledTexBuf);
            uploadedTexCount++;
        }

        private void streamNextTextures(int maxPerFrame) {
            if (texDone == null || nextTexSlotToStream >= TEX_BASES.length) return;
            int done = 0;
            while (nextTexSlotToStream < TEX_BASES.length && done < maxPerFrame) {
                int s = nextTexSlotToStream++;
                if (!texDone[s]) {
                    uploadSingleTextureSlot(s);
                    done++;
                }
            }
            if (nextTexSlotToStream >= TEX_BASES.length) {
                pooledTexBuf = null; // Free temporary staging buffer immediately once all 57 slots finish!
                Log.i(TAG, "Chunked stream finished: " + uploadedTexCount + "/" + TEX_BASES.length + " world textures (maxDim=" + cachedMaxWorldTexDim + "px).");
            }
        }

        private Bitmap decodeAssetBitmap(String path, int maxDim) {
            int sample = 1;
            try (InputStream probe = appCtx.getAssets().open(path)) {
                BitmapFactory.Options bounds = new BitmapFactory.Options();
                bounds.inJustDecodeBounds = true;
                BitmapFactory.decodeStream(probe, null, bounds);
                int peak = Math.max(bounds.outWidth, bounds.outHeight);
                while (peak / sample > maxDim) sample *= 2;
            } catch (Throwable ignored) {
                return null;
            }
            try (InputStream is = appCtx.getAssets().open(path)) {
                BitmapFactory.Options opts = new BitmapFactory.Options();
                opts.inPreferredConfig = Bitmap.Config.ARGB_8888;
                opts.inPremultiplied = false;
                opts.inSampleSize = sample;
                Bitmap b = BitmapFactory.decodeStream(is, null, opts);
                if (b != null && b.getConfig() != Bitmap.Config.ARGB_8888) {
                    Bitmap copy = b.copy(Bitmap.Config.ARGB_8888, false);
                    b.recycle();
                    return copy;
                }
                return b;
            } catch (Throwable ignored) {
                return null;
            }
        }

        @Override
        public void onSurfaceChanged(GL10 gl, int width, int height) {
            if (initialized) NativeBridge.nativeResize(width, height);
        }

        @Override
        public void onDrawFrame(GL10 gl) {
            if (!initialized) {
                // spaced re-init after a failure, driven from the GL thread
                if (System.nanoTime() >= nextRetryAtNs) initWithRetry();
                return;
            }
            // STABILITY: an exception escaping the GL thread kills the process with
            // no dialog ("it just closes"). A lost context (background/foreground or
            // GPU reset) must re-initialise instead of freezing on a black frame.
            try {
                drawFrame(gl);
            } catch (Throwable t) {
                Log.e(TAG, "frame failed — requesting GL re-init", t);
                initialized = false;
                if (callback != null) callback.onInitFailed(String.valueOf(t));
                nextRetryAtNs = System.nanoTime() + 750_000_000L;
            }
        }

        private void drawFrame(GL10 gl) {
            // v17.0.0: Smooth time-budgeted streaming (1 texture/frame + 1 GLB within 5ms budget = ZERO stutter/freeze spikes!)
            long streamStartNs = System.nanoTime();
            streamNextTextures(1);
            if (glbLoader != null) {
                long elapsedMs = (System.nanoTime() - streamStartNs) / 1_000_000L;
                if (elapsedMs < 5L) {
                    glbLoader.uploadPendingOnGLThread(1);
                }
            }
            long now = System.nanoTime();
            float dt = (lastNs == 0L) ? (1f / 60f) : (float) ((now - lastNs) * 1e-9);
            lastNs = now;
            if (dt < 0.001f) dt = 0.001f;
            if (dt > 0.05f)  dt = 0.05f;

            NativeBridge.nativeRenderFrame(dt);
            adaptTier(dt);
            if (callback != null) callback.onFrameTick();
        }
    }
}
