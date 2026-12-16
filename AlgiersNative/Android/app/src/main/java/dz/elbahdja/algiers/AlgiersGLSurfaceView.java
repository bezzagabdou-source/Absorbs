package dz.elbahdja.algiers;

import android.app.ActivityManager;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.opengl.GLSurfaceView;
import android.util.Log;

import java.io.InputStream;
import java.nio.ByteBuffer;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/**
 * Hardware-accelerated OpenGL ES 3.0 3D surface for ALGER HOMTI v4.0.0.
 * Streams 32 HD PBR/photorealistic textures + 72 real CC0 external GLB meshes progressively.
 */
public final class AlgiersGLSurfaceView extends GLSurfaceView {

    private static final String TAG = "AlgerHomtiGL";

    public interface FrameCallback {
        void onFrameTick();
        void onInitFailed(String reason);
    }

    private final RendererImpl renderer;

    public AlgiersGLSurfaceView(Context ctx, FrameCallback callback) {
        super(ctx);
        setEGLContextClientVersion(3);
        // 8-8-8-8 color + 24-bit depth buffer (eliminates distant Z-fighting across Algiers!)
        setEGLConfigChooser(8, 8, 8, 8, 24, 0);
        setPreserveEGLContextOnPause(true);
        renderer = new RendererImpl(ctx.getApplicationContext(), callback);
        setRenderer(renderer);
        setRenderMode(RENDERMODE_CONTINUOUSLY);
    }

    public void applyQuality(int level) {
        renderer.currentQuality = level;
        queueEvent(() -> NativeBridge.nativeSetQuality(level));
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
        private volatile int currentQuality; // Smart device-RAM tier default (user can override anytime!)
        private GlbStreamLoader glbLoader;

        private static long detectTotalRamMb(Context ctx) {
            try {
                ActivityManager am = (ActivityManager) ctx.getSystemService(Context.ACTIVITY_SERVICE);
                if (am != null) {
                    ActivityManager.MemoryInfo mi = new ActivityManager.MemoryInfo();
                    am.getMemoryInfo(mi);
                    return mi.totalMem / (1024L * 1024L);
                }
            } catch (Throwable ignored) { }
            return 4096L;
        }

        private static int detectDefaultQuality(Context ctx) {
            long totalMb = detectTotalRamMb(ctx);
            // v15.9.0: one notch lighter by default for weak/mid phones (owner request:
            // "استعمل الأساسيات لتخفيض اللعبة جدًا في الهواتف الضعيفة") — Ultra4K stays a
            // manual opt-in for true 12GB flagships only.
            if (totalMb <= 3000L) return 0; // Low (2-3GB entry devices)
            if (totalMb <= 5400L) return 1; // 4-5GB RAM: Medium (768x2 Fast-Z CSM, 4x Aniso)
            if (totalMb <= 8600L) return 2; // 6-8GB: High (1024x2 CSM, 4x Aniso, 512px GLB tex)
            return 3;                       // Ultra4K (12GB+ flagships, manual-friendly)
        }

        private static int computeMaxWorldTexDim(Context ctx) {
            // v15.0.0 4GB RAM Optimization: prevents decoding 57 full 2048x2048 RGBA8 bitmaps (~912 MB peak!)
            // On 4GB phones, 1024px mipmapped + 4x Aniso looks razor-sharp while slashing RAM/VRAM by ~68%!
            long totalMb = detectTotalRamMb(ctx);
            if (totalMb <= 3400L) return 512;
            if (totalMb <= 6500L) return 1024; // v15.9.0: 4-6GB phones keep 1024px textures (big RAM save)
            return 2048;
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
            this.currentQuality = detectDefaultQuality(ctx);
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
            initialized = NativeBridge.nativeInitGL();
            if (!initialized) {
                String err = NativeBridge.nativeGetLastError();
                Log.e(TAG, "nativeInitGL failed: " + err);
                if (callback != null) callback.onInitFailed(err);
                return;
            }
            uploadAllTextures();
            // Begin progressive non-blocking upload of all 96 CC0 external GLBs (hero first, Ultra 4K default)!
            NativeBridge.nativeSetQuality(currentQuality);
            stopStreamer();
            glbLoader = new GlbStreamLoader(appCtx, currentQuality);
            glbLoader.start();
            lastNs = System.nanoTime();
        }

        private void uploadAllTextures() {
            final int maxDim = computeMaxWorldTexDim(appCtx);
            byte[] reusablePixels = null; // Single pooled upload buffer -> ZERO 57x GC churn on 4GB RAM!
            int ok = 0;
            for (int slot = 0; slot < TEX_BASES.length; slot++) {
                Bitmap bmp = decodeAssetBitmap(TEX_BASES[slot] + ".png", maxDim);
                if (bmp == null) bmp = decodeAssetBitmap(TEX_BASES[slot] + ".jpg", maxDim);
                if (bmp == null) {
                    Log.w(TAG, "Optional texture missing for slot " + slot + ": " + TEX_BASES[slot]);
                    continue;
                }
                int w = bmp.getWidth();
                int h = bmp.getHeight();
                int need = w * h * 4;
                if (reusablePixels == null || reusablePixels.length < need) {
                    reusablePixels = new byte[need];
                }
                ByteBuffer buf = ByteBuffer.wrap(reusablePixels, 0, need);
                bmp.copyPixelsToBuffer(buf);
                bmp.recycle();
                NativeBridge.nativeUploadTexture(slot, w, h, reusablePixels);
                ok++;
            }
            Log.i(TAG, "Uploaded " + ok + "/" + TEX_BASES.length + " textures (maxDim=" + maxDim + "px, pooled buffer).");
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
            if (!initialized) return;
            if (glbLoader != null) {
                // On <=4GB devices upload 1 GLB/frame to guarantee zero frame-time spike while streaming!
                glbLoader.uploadPendingOnGLThread(currentQuality <= 1 ? 1 : 2);
            }
            long now = System.nanoTime();
            float dt = (lastNs == 0L) ? (1f / 60f) : (float) ((now - lastNs) * 1e-9);
            lastNs = now;
            if (dt < 0.001f) dt = 0.001f;
            if (dt > 0.05f)  dt = 0.05f;

            NativeBridge.nativeRenderFrame(dt);
            if (callback != null) callback.onFrameTick();
        }
    }
}
