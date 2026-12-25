package dz.elbahdja.algiers;

import android.content.Context;
import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.util.Log;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * Progressive, zero-ANR, OOM-safe binary glTF 2.0 (.glb) streamer for ALGER HOMTI v4.0.0.
 * Decodes up to 72 real CC0 high-detail 3D models (cars, motos, buildings, palms,
 * cafe props, harbor ships & realistic humans) on a single low-priority background thread
 * with quality-capped BitmapFactory decoding, uploading 1-2 meshes per GL frame.
 */
public final class GlbStreamLoader {

    private static final String TAG = "AlgerHomtiGLB";
    private static final int GLB_MAGIC = 0x46546C67; // "glTF"
    private static final int CHUNK_JSON = 0x4E4F534A; // "JSON"
    private static final int CHUNK_BIN  = 0x004E4942; // "BIN\0"

    private static final class DecodedGlb {
        int slot;
        float[] pnuVerts;
        int vertCount;
        int[] indices;
        int indexCount;
        byte[] rgba;
        int texW, texH;
        float targetMaxMeters;
        float yawFixRad;
        float metallic, roughness, clearcoat;
        int flags; // bit0=car, bit1=human, bit2=foliage
    }

    private final AssetManager assets;
    // 4GB RAM friendly bounded queue: at most 2 decoded GLBs buffered ahead in Java heap
    private final ArrayBlockingQueue<DecodedGlb> readyQueue = new ArrayBlockingQueue<>(2);
    private final AtomicBoolean cancelled = new AtomicBoolean(false);
    private final AtomicInteger totalCount = new AtomicInteger(0);
    private final AtomicInteger uploadedCount = new AtomicInteger(0);
    private final int maxTexDim;
    private Thread worker;

    public GlbStreamLoader(Context ctx, int qualityLevel) {
        this.assets = ctx.getApplicationContext().getAssets();
        // GLB texture ceiling now follows the device tier: a 2 GB phone decodes
        // 512 px textures (4x less VRAM and ~3x less decode time) instead of 1536.
        int texDim = 512;
        try {
            texDim = dz.elbahdja.algiers.DeviceTier.maxTextureDim(qualityLevel);
        } catch (Throwable ignored) {}
        this.maxTexDim = texDim;
        android.util.Log.i("ElBahdjaGlb", "GLB streamer qualityLevel=" + qualityLevel
                + " maxTexDim=" + this.maxTexDim);
    }

    public void start() {
        if (worker != null) return;
        cancelled.set(false);
        worker = new Thread(this::runDecodeLoop, "AlgerHomti-GlbStreamer");
        worker.setPriority(Thread.MIN_PRIORITY + 1);
        worker.setDaemon(true);
        worker.start();
    }

    public void stop() {
        cancelled.set(true);
        readyQueue.clear();
        if (worker != null) {
            worker.interrupt();
            worker = null;
        }
    }

    public int getTotalCount() { return totalCount.get(); }
    public int getUploadedCount() { return uploadedCount.get(); }

    /** Call once per GL frame on the GL thread. Uploads at most maxPerFrame decoded GLBs. */
    public void uploadPendingOnGLThread(int maxPerFrame) {
        for (int i = 0; i < maxPerFrame; i++) {
            DecodedGlb d = readyQueue.poll();
            if (d == null) break;
            NativeBridge.nativeUploadExternalMesh(
                    d.slot, d.pnuVerts, d.vertCount, d.indices, d.indexCount,
                    d.rgba, d.texW, d.texH,
                    d.targetMaxMeters, d.yawFixRad,
                    d.metallic, d.roughness, d.clearcoat, d.flags);
            uploadedCount.incrementAndGet();
        }
    }

    private void runDecodeLoop() {
        try {
            byte[] manBytes = readAsset("models_hd/manifest.json");
            if (manBytes == null) {
                Log.w(TAG, "No models_hd/manifest.json found — using built-in procedural assets.");
                return;
            }
            JSONObject root = new JSONObject(new String(manBytes, StandardCharsets.UTF_8));
            JSONArray entries = root.optJSONArray("models");
            if (entries == null) return;
            totalCount.set(entries.length());

            // 3-tier priority order:
            //  Pass 0: Playable Hero GLBs (88, 60, 89, 61) + DGSN police (6, 7) -> hero & plaza are realistic IMMEDIATELY!
            //  Pass 1: Player cars (0..8), Maqam botanical plants (84..87), palms (36..40), cafe waiter/officers (93,94), core humans (62..68)
            //  Pass 2: All remaining CC0 city vehicles, buildings, ships & extra realistic humans
            for (int pass = 0; pass < 3 && !cancelled.get(); pass++) {
                for (int i = 0; i < entries.length() && !cancelled.get(); i++) {
                    JSONObject e = entries.optJSONObject(i);
                    if (e == null) continue;
                    int slot = e.optInt("slot", -1);
                    if (slot < 0 || slot >= NativeBridge.EXT_GLB_COUNT) continue;
                    int prio = 2;
                    if (slot == 60 || slot == 61 || slot == 62 || slot == 71 ||
                        slot == 66 || slot == 67 || slot == 6  || slot == 7  || slot == 99) {
                        prio = 0; // LAMA neutral human hero + DGSN police + patrol cruisers (incl. v13 Police SUV!) FIRST!
                    } else if ((slot <= 8) || (slot >= 34 && slot <= 43) ||
                               (slot >= 63 && slot <= 72) || (slot >= 84 && slot <= 105)) {
                        prio = 1;
                    }
                    if (pass != prio) continue;

                    String file = e.optString("file", "");
                    if (file.isEmpty()) continue;
                    if (!file.startsWith("models_hd/")) file = "models_hd/" + file;
                    String kind = e.optString("kind", "");
                    float targetM = (float) e.optDouble("targetMeters", e.optDouble("targetMaxMeters", 2.0));
                    float yawFix  = (float) e.optDouble("yawFixRad", Math.PI);
                    boolean isVeh = kind.equals("car") || kind.equals("moto") || (slot >= 72 && slot <= 79);
                    boolean isHum = kind.equals("human") || (slot >= 60 && slot <= 71) || (slot >= 88 && slot <= 95);
                    boolean isFol = (slot >= 36 && slot <= 40) || (slot >= 84 && slot <= 87);
                    float metal   = (float) e.optDouble("metallic", isVeh ? 0.36 : 0.04);
                    float rough   = (float) e.optDouble("roughness", isVeh ? 0.22 : (isHum ? 0.56 : 0.68));
                    float coat    = (float) e.optDouble("clearcoat", isVeh ? 0.80 : 0.0);
                    int flags = 0;
                    if (isVeh) flags |= 1;
                    if (isHum) flags |= 2;
                    if (isFol) flags |= 4;

                    DecodedGlb dg = decodeGlbAsset(file, slot, targetM, yawFix, metal, rough, coat, flags);
                    if (dg != null && !cancelled.get()) {
                        readyQueue.put(dg);
                    }
                }
            }
            Log.i(TAG, "Finished streaming " + totalCount.get() + " CC0 GLBs (maxTexDim=" + maxTexDim + ").");
        } catch (InterruptedException ignored) {
            Thread.currentThread().interrupt();
        } catch (Throwable t) {
            Log.w(TAG, "GLB streamer ended: " + t.getMessage());
        }
    }

    private byte[] readAsset(String path) {
        try (InputStream is = assets.open(path);
             ByteArrayOutputStream bos = new ByteArrayOutputStream(Math.max(4096, is.available()))) {
            byte[] buf = new byte[32768];
            int r;
            while ((r = is.read(buf)) > 0) {
                if (cancelled.get()) return null;
                bos.write(buf, 0, r);
            }
            return bos.toByteArray();
        } catch (Throwable t) {
            return null;
        }
    }

    private DecodedGlb decodeGlbAsset(String assetPath, int slot, float targetM, float yawFix,
                                      float metal, float rough, float coat, int flags) {
        try {
            byte[] raw = readAsset(assetPath);
            if (raw == null || raw.length < 20) return null;
            ByteBuffer bb = ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN);
            int magic = bb.getInt(0);
            int version = bb.getInt(4);
            if (magic != GLB_MAGIC || version != 2) return null;

            String jsonStr = null;
            int binOff = -1, binLen = 0;
            int off = 12;
            while (off + 8 <= raw.length) {
                int chunkLen = bb.getInt(off);
                int chunkType = bb.getInt(off + 4);
                int dataOff = off + 8;
                if (chunkLen < 0 || dataOff + chunkLen > raw.length) break;
                if (chunkType == CHUNK_JSON) {
                    jsonStr = new String(raw, dataOff, chunkLen, StandardCharsets.UTF_8);
                } else if (chunkType == CHUNK_BIN) {
                    binOff = dataOff;
                    binLen = chunkLen;
                }
                off = dataOff + chunkLen;
            }
            if (jsonStr == null || binOff < 0) return null;

            JSONObject gltf = new JSONObject(jsonStr);
            JSONArray meshes = gltf.optJSONArray("meshes");
            JSONArray accessors = gltf.optJSONArray("accessors");
            JSONArray views = gltf.optJSONArray("bufferViews");
            if (meshes == null || meshes.length() == 0 || accessors == null || views == null) return null;

            JSONObject prim = meshes.getJSONObject(0).getJSONArray("primitives").getJSONObject(0);
            JSONObject attrs = prim.getJSONObject("attributes");
            int posAccIdx = attrs.optInt("POSITION", -1);
            if (posAccIdx < 0) return null;
            int nrmAccIdx = attrs.optInt("NORMAL", -1);
            int uvAccIdx  = attrs.optInt("TEXCOORD_0", -1);
            int idxAccIdx = prim.optInt("indices", -1);

            JSONObject posAcc = accessors.getJSONObject(posAccIdx);
            int vCount = posAcc.getInt("count");
            if (vCount <= 0 || vCount > 192000) return null; // v20: high-detail CC0 cars incl. Khronos CarConcept (163k verts)

            float[] pnu = new float[vCount * 8];
            readVecFloat(bb, binOff, binLen, posAcc, views, pnu, 0, 3);
            boolean hasNormals = false;
            if (nrmAccIdx >= 0) {
                readVecFloat(bb, binOff, binLen, accessors.getJSONObject(nrmAccIdx), views, pnu, 3, 3);
                hasNormals = true;
            }
            if (uvAccIdx >= 0) {
                readUV(bb, binOff, binLen, accessors.getJSONObject(uvAccIdx), views, pnu, 6);
            }

            int[] indices;
            if (idxAccIdx >= 0) {
                JSONObject iAcc = accessors.getJSONObject(idxAccIdx);
                int iCount = iAcc.getInt("count");
                if (iCount <= 0 || iCount > 704000) return null; // v20: high-detail CC0 cars incl. Khronos CarConcept (640k indices)
                indices = new int[iCount];
                int compType = iAcc.getInt("componentType");
                JSONObject iv = views.getJSONObject(iAcc.getInt("bufferView"));
                int base = binOff + iv.optInt("byteOffset", 0) + iAcc.optInt("byteOffset", 0);
                int stride = iv.optInt("byteStride", 0);
                if (compType == 5125) { // UNSIGNED_INT
                    int step = stride > 0 ? stride : 4;
                    if (base < 0 || base + (long) iCount * step > raw.length) return null;
                    for (int k = 0; k < iCount; k++) {
                        int idx = bb.getInt(base + k * step);
                        if (idx < 0 || idx >= vCount) return null;
                        indices[k] = idx;
                    }
                } else if (compType == 5123) { // UNSIGNED_SHORT
                    int step = stride > 0 ? stride : 2;
                    if (base < 0 || base + (long) iCount * step > raw.length) return null;
                    for (int k = 0; k < iCount; k++) {
                        int idx = bb.getShort(base + k * step) & 0xFFFF;
                        if (idx >= vCount) return null;
                        indices[k] = idx;
                    }
                } else { // UNSIGNED_BYTE
                    int step = stride > 0 ? stride : 1;
                    if (base < 0 || base + (long) iCount * step > raw.length) return null;
                    for (int k = 0; k < iCount; k++) {
                        int idx = raw[base + k * step] & 0xFF;
                        if (idx >= vCount) return null;
                        indices[k] = idx;
                    }
                }
            } else {
                indices = new int[vCount];
                for (int k = 0; k < vCount; k++) indices[k] = k;
            }

            if (!hasNormals) {
                computeSmoothNormals(pnu, vCount, indices);
            }

            // Extract embedded baseColorTexture (image 0 or material's pbrMetallicRoughness.baseColorTexture)
            byte[] rgba = null;
            int texW = 0, texH = 0;
            int imgIdx = findBaseColorImageIndex(gltf, prim.optInt("material", 0));
            JSONArray images = gltf.optJSONArray("images");
            if (images != null && imgIdx >= 0 && imgIdx < images.length()) {
                JSONObject img = images.getJSONObject(imgIdx);
                int bvIdx = img.optInt("bufferView", -1);
                if (bvIdx >= 0 && bvIdx < views.length()) {
                    JSONObject bv = views.getJSONObject(bvIdx);
                    int imgOff = binOff + bv.optInt("byteOffset", 0);
                    int imgLen = bv.getInt("byteLength");
                    if (imgOff >= binOff && imgOff + imgLen <= raw.length) {
                        Bitmap bmp = decodeScaledBitmap(raw, imgOff, imgLen, maxTexDim);
                        if (bmp != null) {
                            texW = bmp.getWidth();
                            texH = bmp.getHeight();
                            ByteBuffer pb = ByteBuffer.allocate(texW * texH * 4);
                            bmp.copyPixelsToBuffer(pb);
                            bmp.recycle();
                            rgba = pb.array();
                        }
                    }
                }
            }

            DecodedGlb dg = new DecodedGlb();
            dg.slot = slot;
            dg.pnuVerts = pnu;
            dg.vertCount = vCount;
            dg.indices = indices;
            dg.indexCount = indices.length;
            dg.rgba = rgba;
            dg.texW = texW;
            dg.texH = texH;
            dg.targetMaxMeters = targetM;
            dg.yawFixRad = yawFix;
            dg.metallic = metal;
            dg.roughness = rough;
            dg.clearcoat = coat;
            dg.flags = flags;
            return dg;
        } catch (Throwable t) {
            Log.w(TAG, "Skip GLB slot " + slot + " (" + assetPath + "): " + t.getMessage());
            return null;
        }
    }

    private static int findBaseColorImageIndex(JSONObject gltf, int matIdx) {
        try {
            JSONArray mats = gltf.optJSONArray("materials");
            JSONArray texs = gltf.optJSONArray("textures");
            if (mats != null && matIdx >= 0 && matIdx < mats.length() && texs != null) {
                JSONObject pbr = mats.getJSONObject(matIdx).optJSONObject("pbrMetallicRoughness");
                if (pbr != null) {
                    JSONObject bct = pbr.optJSONObject("baseColorTexture");
                    if (bct != null) {
                        int ti = bct.optInt("index", -1);
                        if (ti >= 0 && ti < texs.length()) {
                            return texs.getJSONObject(ti).optInt("source", 0);
                        }
                    }
                }
            }
        } catch (Throwable ignored) {}
        return 0;
    }

    private static Bitmap decodeScaledBitmap(byte[] raw, int off, int len, int maxDim) {
        BitmapFactory.Options bounds = new BitmapFactory.Options();
        bounds.inJustDecodeBounds = true;
        BitmapFactory.decodeByteArray(raw, off, len, bounds);
        int sample = 1;
        while ((bounds.outWidth / sample) > maxDim || (bounds.outHeight / sample) > maxDim) {
            sample *= 2;
        }
        BitmapFactory.Options opts = new BitmapFactory.Options();
        opts.inSampleSize = sample;
        opts.inPreferredConfig = Bitmap.Config.ARGB_8888;
        opts.inPremultiplied = false;
        Bitmap b = BitmapFactory.decodeByteArray(raw, off, len, opts);
        if (b == null) return null;
        if (b.getConfig() != Bitmap.Config.ARGB_8888) {
            Bitmap c = b.copy(Bitmap.Config.ARGB_8888, false);
            b.recycle();
            b = c;
        }
        return b;
    }

    private static void readVecFloat(ByteBuffer bb, int binOff, int binLen,
                                     JSONObject acc, JSONArray views,
                                     float[] dst, int dstOff, int comps) throws Exception {
        int count = acc.getInt("count");
        JSONObject bv = views.getJSONObject(acc.getInt("bufferView"));
        int base = binOff + bv.optInt("byteOffset", 0) + acc.optInt("byteOffset", 0);
        int stride = bv.optInt("byteStride", comps * 4);
        if (stride <= 0) stride = comps * 4;
        int end = binOff + binLen;
        for (int i = 0; i < count; i++) {
            int p = base + i * stride;
            if (p + comps * 4 > end) break;
            for (int c = 0; c < comps; c++) {
                dst[i * 8 + dstOff + c] = bb.getFloat(p + c * 4);
            }
        }
    }

    private static void readUV(ByteBuffer bb, int binOff, int binLen,
                               JSONObject acc, JSONArray views,
                               float[] dst, int dstOff) throws Exception {
        int count = acc.getInt("count");
        int compType = acc.getInt("componentType");
        JSONObject bv = views.getJSONObject(acc.getInt("bufferView"));
        int base = binOff + bv.optInt("byteOffset", 0) + acc.optInt("byteOffset", 0);
        int end = binOff + binLen;
        if (compType == 5126) { // FLOAT
            int stride = bv.optInt("byteStride", 8);
            if (stride <= 0) stride = 8;
            for (int i = 0; i < count; i++) {
                int p = base + i * stride;
                if (p + 8 > end) break;
                dst[i * 8 + dstOff + 0] = bb.getFloat(p);
                dst[i * 8 + dstOff + 1] = bb.getFloat(p + 4);
            }
        } else if (compType == 5123) { // normalized UNSIGNED_SHORT
            int stride = bv.optInt("byteStride", 4);
            if (stride <= 0) stride = 4;
            for (int i = 0; i < count; i++) {
                int p = base + i * stride;
                if (p + 4 > end) break;
                dst[i * 8 + dstOff + 0] = (bb.getShort(p) & 0xFFFF) / 65535.0f;
                dst[i * 8 + dstOff + 1] = (bb.getShort(p + 2) & 0xFFFF) / 65535.0f;
            }
        } else { // normalized UNSIGNED_BYTE
            int stride = bv.optInt("byteStride", 2);
            if (stride <= 0) stride = 2;
            for (int i = 0; i < count; i++) {
                int p = base + i * stride;
                if (p + 2 > end) break;
                dst[i * 8 + dstOff + 0] = (bb.get(p) & 0xFF) / 255.0f;
                dst[i * 8 + dstOff + 1] = (bb.get(p + 1) & 0xFF) / 255.0f;
            }
        }
    }

    private static void computeSmoothNormals(float[] pnu, int vCount, int[] idx) {
        for (int k = 0; k + 2 < idx.length; k += 3) {
            int a = idx[k], b = idx[k + 1], c = idx[k + 2];
            if (a < 0 || a >= vCount || b < 0 || b >= vCount || c < 0 || c >= vCount) continue;
            float ax = pnu[a * 8], ay = pnu[a * 8 + 1], az = pnu[a * 8 + 2];
            float e1x = pnu[b * 8] - ax, e1y = pnu[b * 8 + 1] - ay, e1z = pnu[b * 8 + 2] - az;
            float e2x = pnu[c * 8] - ax, e2y = pnu[c * 8 + 1] - ay, e2z = pnu[c * 8 + 2] - az;
            float nx = e1y * e2z - e1z * e2y;
            float ny = e1z * e2x - e1x * e2z;
            float nz = e1x * e2y - e1y * e2x;
            pnu[a * 8 + 3] += nx; pnu[a * 8 + 4] += ny; pnu[a * 8 + 5] += nz;
            pnu[b * 8 + 3] += nx; pnu[b * 8 + 4] += ny; pnu[b * 8 + 5] += nz;
            pnu[c * 8 + 3] += nx; pnu[c * 8 + 4] += ny; pnu[c * 8 + 5] += nz;
        }
        for (int i = 0; i < vCount; i++) {
            float nx = pnu[i * 8 + 3], ny = pnu[i * 8 + 4], nz = pnu[i * 8 + 5];
            float len = (float) Math.sqrt(nx * nx + ny * ny + nz * nz);
            if (len > 1e-6f) {
                pnu[i * 8 + 3] = nx / len;
                pnu[i * 8 + 4] = ny / len;
                pnu[i * 8 + 5] = nz / len;
            } else {
                pnu[i * 8 + 4] = 1.0f;
            }
        }
    }
}
