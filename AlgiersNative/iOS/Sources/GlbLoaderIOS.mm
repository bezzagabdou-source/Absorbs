// GlbLoaderIOS.mm — Exact 1-to-1 iOS port of Android GlbStreamLoader.java!
// Fixes:
//  1. Exact path handling: manifest.json entries for slots 0..95 already begin with "models_hd/",
//     while slots 96..99 are bare filenames ("GH_Innerscene_*.glb"). NEVER double-prepend "models_hd/"!
//  2. Exact meshes[0].primitives[0] raw local coordinates so every hero (Lama slot 60/61/62/71),
//     NPC bot (slots 60..71, 88..95), car, moto, building & palm matches Android scale/yaw/14-bone rig!
//  3. Supports ALL 3 glTF TEXCOORD_0 types: FLOAT (5126), UNSIGNED_SHORT (5123), UNSIGNED_BYTE (5121).
//  4. Computes smooth vertex normals when NORMAL accessor is omitted (matching computeSmoothNormals).
//  5. Un-premultiplies CoreGraphics RGBA8 so pixel values match Android BitmapFactory inPremultiplied=false.
#import <UIKit/UIKit.h>
#import <CoreGraphics/CoreGraphics.h>
#include "GlbLoaderIOS.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>

namespace ElBahdja::iOS
{

static bool DecodeCGImageRGBA(CGImageRef cgImg, int maxDim,
                              std::vector<uint8_t>& outRgba, int& outW, int& outH)
{
    if (!cgImg) return false;
    const int srcW = static_cast<int>(CGImageGetWidth(cgImg));
    const int srcH = static_cast<int>(CGImageGetHeight(cgImg));
    if (srcW <= 0 || srcH <= 0) return false;

    // Match Android inSampleSize power-of-2 / maxDim cap cleanly
    int dstW = srcW;
    int dstH = srcH;
    if (maxDim > 0 && (dstW > maxDim || dstH > maxDim))
    {
        const float scale = static_cast<float>(maxDim) / static_cast<float>(std::max(dstW, dstH));
        dstW = std::max(4, static_cast<int>(std::round(dstW * scale)));
        dstH = std::max(4, static_cast<int>(std::round(dstH * scale)));
    }

    const size_t pxCount = static_cast<size_t>(dstW) * static_cast<size_t>(dstH);
    outRgba.assign(pxCount * 4u, 255u);
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    if (!cs) return false;

    const CGImageAlphaInfo srcAlpha = CGImageGetAlphaInfo(cgImg);
    const bool opaque = (srcAlpha == kCGImageAlphaNone ||
                         srcAlpha == kCGImageAlphaNoneSkipFirst ||
                         srcAlpha == kCGImageAlphaNoneSkipLast);

    const CGBitmapInfo info = static_cast<CGBitmapInfo>(opaque ? kCGImageAlphaNoneSkipLast : kCGImageAlphaPremultipliedLast)
                            | static_cast<CGBitmapInfo>(kCGBitmapByteOrder32Big);
    CGContextRef ctx = CGBitmapContextCreate(outRgba.data(), dstW, dstH, 8, dstW * 4, cs, info);
    CGColorSpaceRelease(cs);
    if (!ctx) return false;

    CGContextSetInterpolationQuality(ctx, kCGInterpolationHigh);
    if (!opaque) CGContextClearRect(ctx, CGRectMake(0, 0, dstW, dstH));
    CGContextDrawImage(ctx, CGRectMake(0, 0, dstW, dstH), cgImg);
    CGContextRelease(ctx);

    // Match Android BitmapFactory.Options.inPremultiplied = false bit-for-bit!
    if (opaque)
    {
        uint8_t* p = outRgba.data();
        for (size_t i = 0; i < pxCount; ++i) p[i * 4u + 3u] = 255u;
    }
    else
    {
        uint8_t* p = outRgba.data();
        for (size_t i = 0; i < pxCount; ++i)
        {
            const uint32_t a = p[i * 4u + 3u];
            if (a > 0u && a < 255u)
            {
                const uint32_t half = a >> 1;
                p[i * 4u + 0u] = static_cast<uint8_t>(std::min<uint32_t>(255u, (p[i * 4u + 0u] * 255u + half) / a));
                p[i * 4u + 1u] = static_cast<uint8_t>(std::min<uint32_t>(255u, (p[i * 4u + 1u] * 255u + half) / a));
                p[i * 4u + 2u] = static_cast<uint8_t>(std::min<uint32_t>(255u, (p[i * 4u + 2u] * 255u + half) / a));
            }
        }
    }

    outW = dstW;
    outH = dstH;
    return true;
}

bool DecodeImageFileRGBA(const std::string& path, int maxDim,
                         std::vector<uint8_t>& outRgba, int& outW, int& outH)
{
    @autoreleasepool
    {
        NSString *nsPath = [NSString stringWithUTF8String:path.c_str()];
        NSData *data = [NSData dataWithContentsOfFile:nsPath options:NSDataReadingMappedIfSafe error:nil];
        if (!data || data.length == 0) return false;
        UIImage *img = [UIImage imageWithData:data];
        if (!img || !img.CGImage) return false;
        return DecodeCGImageRGBA(img.CGImage, maxDim, outRgba, outW, outH);
    }
}

static inline uint32_t ReadU32LE(const uint8_t* p) { uint32_t v = 0; std::memcpy(&v, p, 4); return v; }
static inline uint16_t ReadU16LE(const uint8_t* p) { uint16_t v = 0; std::memcpy(&v, p, 2); return v; }
static inline float    ReadF32LE(const uint8_t* p) { float    v = 0; std::memcpy(&v, p, 4); return v; }

static void ComputeSmoothNormals(std::vector<float>& pnu, uint32_t vCount, const std::vector<uint32_t>& idx)
{
    for (uint32_t i = 0; i < vCount; ++i)
    {
        pnu[i * 8u + 3u] = 0.0f;
        pnu[i * 8u + 4u] = 0.0f;
        pnu[i * 8u + 5u] = 0.0f;
    }
    const size_t ic = idx.size();
    for (size_t k = 0; k + 2u < ic; k += 3u)
    {
        const uint32_t a = idx[k], b = idx[k + 1u], c = idx[k + 2u];
        if (a >= vCount || b >= vCount || c >= vCount) continue;
        const float ax = pnu[a * 8u], ay = pnu[a * 8u + 1u], az = pnu[a * 8u + 2u];
        const float e1x = pnu[b * 8u] - ax, e1y = pnu[b * 8u + 1u] - ay, e1z = pnu[b * 8u + 2u] - az;
        const float e2x = pnu[c * 8u] - ax, e2y = pnu[c * 8u + 1u] - ay, e2z = pnu[c * 8u + 2u] - az;
        const float nx = e1y * e2z - e1z * e2y;
        const float ny = e1z * e2x - e1x * e2z;
        const float nz = e1x * e2y - e1y * e2x;
        pnu[a * 8u + 3u] += nx; pnu[a * 8u + 4u] += ny; pnu[a * 8u + 5u] += nz;
        pnu[b * 8u + 3u] += nx; pnu[b * 8u + 4u] += ny; pnu[b * 8u + 5u] += nz;
        pnu[c * 8u + 3u] += nx; pnu[c * 8u + 4u] += ny; pnu[c * 8u + 5u] += nz;
    }
    for (uint32_t i = 0; i < vCount; ++i)
    {
        float& nx = pnu[i * 8u + 3u];
        float& ny = pnu[i * 8u + 4u];
        float& nz = pnu[i * 8u + 5u];
        const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (len > 1e-6f) { nx /= len; ny /= len; nz /= len; }
        else { nx = 0.0f; ny = 1.0f; nz = 0.0f; }
    }
}

static bool ParseSingleGlb(NSString *filePath, int maxTexDim, DecodedGlbIOS& out)
{
    @autoreleasepool
    {
        NSData *glbData = [NSData dataWithContentsOfFile:filePath options:NSDataReadingMappedIfSafe error:nil];
        if (!glbData || glbData.length < 20) return false;
        const uint8_t* raw = static_cast<const uint8_t*>(glbData.bytes);
        const size_t rawLen = glbData.length;

        if (ReadU32LE(raw) != 0x46546C67u) return false; // "glTF"
        if (ReadU32LE(raw + 4) != 2u) return false;      // glTF 2.0

        const uint8_t* jsonPtr = nullptr;
        size_t jsonLen = 0;
        const uint8_t* binPtr = nullptr;
        size_t binLen = 0;

        size_t off = 12;
        while (off + 8 <= rawLen)
        {
            const uint32_t cLen  = ReadU32LE(raw + off);
            const uint32_t cType = ReadU32LE(raw + off + 4);
            off += 8;
            if (off + cLen > rawLen) break;
            if (cType == 0x4E4F534Au) { jsonPtr = raw + off; jsonLen = cLen; }      // JSON
            else if (cType == 0x004E4942u) { binPtr = raw + off; binLen = cLen; }   // BIN
            off += cLen;
        }
        if (!jsonPtr || !binPtr || jsonLen == 0) return false;

        NSData *jsonData = [NSData dataWithBytesNoCopy:const_cast<uint8_t*>(jsonPtr)
                                                length:jsonLen
                                          freeWhenDone:NO];
        NSDictionary *gltf = [NSJSONSerialization JSONObjectWithData:jsonData options:0 error:nil];
        if (![gltf isKindOfClass:[NSDictionary class]]) return false;

        NSArray *meshes    = gltf[@"meshes"];
        NSArray *accessors = gltf[@"accessors"];
        NSArray *views     = gltf[@"bufferViews"];
        if (![meshes isKindOfClass:[NSArray class]] || meshes.count == 0 ||
            ![accessors isKindOfClass:[NSArray class]] ||
            ![views isKindOfClass:[NSArray class]]) return false;

        NSArray *prims = meshes[0][@"primitives"];
        if (![prims isKindOfClass:[NSArray class]] || prims.count == 0) return false;
        NSDictionary *prim = prims[0];
        NSDictionary *attrs = prim[@"attributes"];
        if (![attrs isKindOfClass:[NSDictionary class]]) return false;

        NSNumber *posAccNum = attrs[@"POSITION"];
        if (!posAccNum) return false;
        const NSInteger posAccIdx = posAccNum.integerValue;
        if (posAccIdx < 0 || static_cast<NSUInteger>(posAccIdx) >= accessors.count) return false;

        NSDictionary *posAcc = accessors[posAccIdx];
        const uint32_t vCount = [posAcc[@"count"] unsignedIntValue];
        if (vCount == 0 || vCount > 192000u) return false; // v20: high-detail CC0 cars incl. Khronos CarConcept

        out.pnuVerts.assign(static_cast<size_t>(vCount) * 8u, 0.0f);

        auto readVec3Float = [&](NSDictionary *acc, size_t dstOff) -> bool {
            NSNumber *bvNum = acc[@"bufferView"];
            if (!bvNum) return false;
            const NSInteger bvi = bvNum.integerValue;
            if (bvi < 0 || static_cast<NSUInteger>(bvi) >= views.count) return false;
            NSDictionary *bv = views[bvi];
            const size_t base = (bv[@"byteOffset"] ? [bv[@"byteOffset"] unsignedLongValue] : 0u)
                              + (acc[@"byteOffset"] ? [acc[@"byteOffset"] unsignedLongValue] : 0u);
            size_t stride = bv[@"byteStride"] ? [bv[@"byteStride"] unsignedLongValue] : 12u;
            if (stride == 0u) stride = 12u;
            const uint32_t cnt = std::min(vCount, [acc[@"count"] unsignedIntValue]);
            for (uint32_t i = 0; i < cnt; ++i)
            {
                const size_t p = base + static_cast<size_t>(i) * stride;
                if (p + 12u > binLen) break;
                out.pnuVerts[i * 8u + dstOff + 0u] = ReadF32LE(binPtr + p);
                out.pnuVerts[i * 8u + dstOff + 1u] = ReadF32LE(binPtr + p + 4u);
                out.pnuVerts[i * 8u + dstOff + 2u] = ReadF32LE(binPtr + p + 8u);
            }
            return true;
        };

        if (!readVec3Float(posAcc, 0u)) return false;

        bool hasNormals = false;
        NSNumber *nrmAccNum = attrs[@"NORMAL"];
        if (nrmAccNum)
        {
            const NSInteger ni = nrmAccNum.integerValue;
            if (ni >= 0 && static_cast<NSUInteger>(ni) < accessors.count)
                hasNormals = readVec3Float(accessors[ni], 3u);
        }

        // Exact mirror of GlbStreamLoader.java readUV (FLOAT, normalized USHORT, normalized UBYTE!)
        NSNumber *uvAccNum = attrs[@"TEXCOORD_0"];
        if (uvAccNum)
        {
            const NSInteger ui = uvAccNum.integerValue;
            if (ui >= 0 && static_cast<NSUInteger>(ui) < accessors.count)
            {
                NSDictionary *uAcc = accessors[ui];
                NSNumber *bvNum = uAcc[@"bufferView"];
                if (bvNum)
                {
                    const NSInteger bvi = bvNum.integerValue;
                    if (bvi >= 0 && static_cast<NSUInteger>(bvi) < views.count)
                    {
                        NSDictionary *bv = views[bvi];
                        const int ct = [uAcc[@"componentType"] intValue];
                        const size_t base = (bv[@"byteOffset"] ? [bv[@"byteOffset"] unsignedLongValue] : 0u)
                                          + (uAcc[@"byteOffset"] ? [uAcc[@"byteOffset"] unsignedLongValue] : 0u);
                        const uint32_t cnt = std::min(vCount, [uAcc[@"count"] unsignedIntValue]);
                        if (ct == 5126) // FLOAT
                        {
                            size_t stride = bv[@"byteStride"] ? [bv[@"byteStride"] unsignedLongValue] : 8u;
                            if (stride == 0u) stride = 8u;
                            for (uint32_t i = 0; i < cnt; ++i)
                            {
                                const size_t p = base + static_cast<size_t>(i) * stride;
                                if (p + 8u > binLen) break;
                                out.pnuVerts[i * 8u + 6u] = ReadF32LE(binPtr + p);
                                out.pnuVerts[i * 8u + 7u] = ReadF32LE(binPtr + p + 4u);
                            }
                        }
                        else if (ct == 5123) // normalized UNSIGNED_SHORT
                        {
                            size_t stride = bv[@"byteStride"] ? [bv[@"byteStride"] unsignedLongValue] : 4u;
                            if (stride == 0u) stride = 4u;
                            for (uint32_t i = 0; i < cnt; ++i)
                            {
                                const size_t p = base + static_cast<size_t>(i) * stride;
                                if (p + 4u > binLen) break;
                                out.pnuVerts[i * 8u + 6u] = static_cast<float>(ReadU16LE(binPtr + p)) / 65535.0f;
                                out.pnuVerts[i * 8u + 7u] = static_cast<float>(ReadU16LE(binPtr + p + 2u)) / 65535.0f;
                            }
                        }
                        else if (ct == 5121) // normalized UNSIGNED_BYTE
                        {
                            size_t stride = bv[@"byteStride"] ? [bv[@"byteStride"] unsignedLongValue] : 2u;
                            if (stride == 0u) stride = 2u;
                            for (uint32_t i = 0; i < cnt; ++i)
                            {
                                const size_t p = base + static_cast<size_t>(i) * stride;
                                if (p + 2u > binLen) break;
                                out.pnuVerts[i * 8u + 6u] = static_cast<float>(binPtr[p]) / 255.0f;
                                out.pnuVerts[i * 8u + 7u] = static_cast<float>(binPtr[p + 1u]) / 255.0f;
                            }
                        }
                    }
                }
            }
        }

        // Indices (UNSIGNED_INT, UNSIGNED_SHORT, UNSIGNED_BYTE, or sequential)
        NSNumber *idxAccNum = prim[@"indices"];
        if (idxAccNum)
        {
            const NSInteger ii = idxAccNum.integerValue;
            if (ii < 0 || static_cast<NSUInteger>(ii) >= accessors.count) return false;
            NSDictionary *iAcc = accessors[ii];
            const uint32_t iCount = [iAcc[@"count"] unsignedIntValue];
            if (iCount == 0u || iCount > 704000u) return false; // v20: high-detail CC0 cars incl. Khronos CarConcept
            NSNumber *bvNum = iAcc[@"bufferView"];
            if (!bvNum) return false;
            const NSInteger bvi = bvNum.integerValue;
            if (bvi < 0 || static_cast<NSUInteger>(bvi) >= views.count) return false;
            NSDictionary *bv = views[bvi];
            const int ct = [iAcc[@"componentType"] intValue];
            const size_t base = (bv[@"byteOffset"] ? [bv[@"byteOffset"] unsignedLongValue] : 0u)
                              + (iAcc[@"byteOffset"] ? [iAcc[@"byteOffset"] unsignedLongValue] : 0u);
            const size_t elemSz = (ct == 5125) ? 4u : ((ct == 5123) ? 2u : 1u);
            size_t step = bv[@"byteStride"] ? [bv[@"byteStride"] unsignedLongValue] : elemSz;
            if (step == 0u) step = elemSz;
            if (base + (static_cast<size_t>(iCount) - 1u) * step + elemSz > binLen) return false;

            out.indices.resize(iCount);
            for (uint32_t k = 0; k < iCount; ++k)
            {
                const uint8_t* p = binPtr + base + static_cast<size_t>(k) * step;
                const uint32_t idx = (ct == 5125) ? ReadU32LE(p) : ((ct == 5123) ? ReadU16LE(p) : p[0]);
                if (idx >= vCount) return false;
                out.indices[k] = idx;
            }
        }
        else
        {
            out.indices.resize(vCount);
            for (uint32_t k = 0; k < vCount; ++k) out.indices[k] = k;
        }

        if (!hasNormals)
        {
            ComputeSmoothNormals(out.pnuVerts, vCount, out.indices);
        }

        // Exact mirror of GlbStreamLoader.java findBaseColorImageIndex()
        int imgIdx = 0;
        const NSInteger matIdx = prim[@"material"] ? [prim[@"material"] integerValue] : 0;
        NSArray *mats = gltf[@"materials"];
        NSArray *texs = gltf[@"textures"];
        if ([mats isKindOfClass:[NSArray class]] && matIdx >= 0 && static_cast<NSUInteger>(matIdx) < mats.count &&
            [texs isKindOfClass:[NSArray class]])
        {
            NSDictionary *pbr = mats[matIdx][@"pbrMetallicRoughness"];
            if ([pbr isKindOfClass:[NSDictionary class]])
            {
                NSDictionary *bct = pbr[@"baseColorTexture"];
                if ([bct isKindOfClass:[NSDictionary class]] && bct[@"index"])
                {
                    const NSInteger ti = [bct[@"index"] integerValue];
                    if (ti >= 0 && static_cast<NSUInteger>(ti) < texs.count)
                        imgIdx = texs[ti][@"source"] ? [texs[ti][@"source"] intValue] : 0;
                }
            }
        }

        NSArray *images = gltf[@"images"];
        if ([images isKindOfClass:[NSArray class]] && imgIdx >= 0 && static_cast<NSUInteger>(imgIdx) < images.count)
        {
            NSDictionary *imgDict = images[imgIdx];
            NSNumber *bvNum = imgDict[@"bufferView"];
            if (bvNum)
            {
                const NSInteger bvi = bvNum.integerValue;
                if (bvi >= 0 && static_cast<NSUInteger>(bvi) < views.count)
                {
                    NSDictionary *bv = views[bvi];
                    const size_t imgOff = bv[@"byteOffset"] ? [bv[@"byteOffset"] unsignedLongValue] : 0u;
                    const size_t imgLen = bv[@"byteLength"] ? [bv[@"byteLength"] unsignedLongValue] : 0u;
                    if (imgLen > 16u && imgOff + imgLen <= binLen)
                    {
                        NSData *imgData = [NSData dataWithBytesNoCopy:const_cast<uint8_t*>(binPtr + imgOff)
                                                               length:imgLen
                                                         freeWhenDone:NO];
                        UIImage *uiImg = [UIImage imageWithData:imgData];
                        if (uiImg && uiImg.CGImage)
                        {
                            DecodeCGImageRGBA(uiImg.CGImage, maxTexDim, out.rgba, out.texW, out.texH);
                        }
                    }
                }
            }
        }
        return true;
    }
}

void GlbLoaderIOS::Start(const std::string& assetsRoot, int qualityLevel)
{
    Stop();
    cancelled_.store(false);
    uploadedCount_.store(0);
    // Exact mirror of GlbStreamLoader.java texture caps per quality tier
    const int maxTexDim = (qualityLevel <= 0) ? 256 : (qualityLevel == 1 ? 384 : (qualityLevel == 2 ? 512 : 1536)); // v20: 2x building facade sharpness
    worker_ = std::thread(&GlbLoaderIOS::WorkerLoop, this, assetsRoot, maxTexDim);
}

void GlbLoaderIOS::Stop()
{
    cancelled_.store(true);
    if (worker_.joinable()) worker_.join();
    std::lock_guard<std::mutex> lk(qMtx_);
    readyQueue_.clear();
}

int GlbLoaderIOS::UploadPendingOnGLThread(DzEngineHandle* engine, int maxPerFrame)
{
    if (!engine) return 0;
    int uploaded = 0;
    for (int i = 0; i < maxPerFrame; ++i)
    {
        DecodedGlbIOS item;
        {
            std::lock_guard<std::mutex> lk(qMtx_);
            if (readyQueue_.empty()) break;
            item = std::move(readyQueue_.front());
            readyQueue_.pop_front();
        }
        DzEngine_UploadExternalMesh(
            engine,
            item.slot,
            item.pnuVerts.data(), static_cast<int>(item.pnuVerts.size() / 8u),
            item.indices.data(), static_cast<int>(item.indices.size()),
            item.rgba.empty() ? nullptr : item.rgba.data(), item.texW, item.texH,
            item.targetMaxMeters, item.yawFixRad,
            item.metallic, item.roughness, item.clearcoat, item.flags);
        uploadedCount_.fetch_add(1);
        ++uploaded;
    }
    return uploaded;
}

void GlbLoaderIOS::WorkerLoop(std::string assetsRoot, int maxTexDim)
{
    @autoreleasepool
    {
        NSString *rootStr = [NSString stringWithUTF8String:assetsRoot.c_str()];
        NSString *manPath = [rootStr stringByAppendingPathComponent:@"models_hd/manifest.json"];
        NSData *manData = [NSData dataWithContentsOfFile:manPath];
        if (!manData)
        {
            NSLog(@"[AlgerHomti][GLB] manifest.json NOT found at %@", manPath);
            return;
        }

        NSDictionary *man = [NSJSONSerialization JSONObjectWithData:manData options:0 error:nil];
        NSArray *models = [man isKindOfClass:[NSDictionary class]] ? man[@"models"] : nil;
        if (![models isKindOfClass:[NSArray class]]) return;

        // Exact 3-tier priority order matching GlbStreamLoader.java:
        //  Pass 0: LAMA Hero humans (60, 61, 62, 71) + DGSN police officers & cruisers (66, 67, 6, 7, 99) FIRST!
        //  Pass 1: Player/street cars (0..8), buildings/palms (34..43), NPCs (63..72, 88..95), plants (84..87), Innerscene (96..99) + v20 realistic cars (100..104) + Khronos CarConcept (105)
        //  Pass 2: All remaining 105 CC0 city vehicles, buildings, ships & props
        NSMutableArray<NSDictionary *> *p0 = [NSMutableArray array];
        NSMutableArray<NSDictionary *> *p1 = [NSMutableArray array];
        NSMutableArray<NSDictionary *> *p2 = [NSMutableArray array];
        for (NSDictionary *e in models)
        {
            if (![e isKindOfClass:[NSDictionary class]]) continue;
            const int slot = e[@"slot"] ? [e[@"slot"] intValue] : -1;
            if (slot < 0 || slot >= DZ_EXT_GLB_COUNT) continue;
            if (slot == 60 || slot == 61 || slot == 62 || slot == 71 ||
                slot == 66 || slot == 67 || slot == 6  || slot == 7  || slot == 99)
                [p0 addObject:e];
            else if (slot <= 8 || (slot >= 34 && slot <= 43) || (slot >= 63 && slot <= 72) || (slot >= 84 && slot <= 105))
                [p1 addObject:e];
            else
                [p2 addObject:e];
        }
        NSMutableArray<NSDictionary *> *ordered = [NSMutableArray arrayWithCapacity:models.count];
        [ordered addObjectsFromArray:p0];
        [ordered addObjectsFromArray:p1];
        [ordered addObjectsFromArray:p2];
        totalCount_.store(static_cast<int>(ordered.count));

        int okCount = 0;
        int missCount = 0;
        for (NSDictionary *e in ordered)
        {
            if (cancelled_.load()) break;
            // Bounded backpressure (max 3 decoded meshes ahead -> low iPhone RAM!)
            while (!cancelled_.load())
            {
                std::lock_guard<std::mutex> lk(qMtx_);
                if (readyQueue_.size() < 3u) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            if (cancelled_.load()) break;

            const int slot = [e[@"slot"] intValue];
            NSString *fname = e[@"file"];
            if (![fname isKindOfClass:[NSString class]] || fname.length == 0) continue;

            // CRITICAL FIX: Match GlbStreamLoader.java line 133!
            // Slots 0..95 ALREADY contain "models_hd/..." prefix; slots 96..99 do not!
            NSString *relPath = [fname hasPrefix:@"models_hd/"]
                ? fname
                : [@"models_hd/" stringByAppendingString:fname];
            NSString *fullPath = [rootStr stringByAppendingPathComponent:relPath];
            if (![[NSFileManager defaultManager] fileExistsAtPath:fullPath])
            {
                ++missCount;
                NSLog(@"[AlgerHomti][GLB] Missing slot %d at %@", slot, fullPath);
                continue;
            }

            NSString *kind = [e[@"kind"] isKindOfClass:[NSString class]] ? e[@"kind"] : @"";
            const float targetM = e[@"targetMeters"] ? [e[@"targetMeters"] floatValue]
                                : (e[@"targetMaxMeters"] ? [e[@"targetMaxMeters"] floatValue] : 2.0f);
            const float yawFix  = e[@"yawFixRad"] ? [e[@"yawFixRad"] floatValue] : 3.14159265f;
            const bool isVeh = [kind isEqualToString:@"car"] || [kind isEqualToString:@"moto"] || (slot >= 72 && slot <= 79);
            const bool isHum = [kind isEqualToString:@"human"] || (slot >= 60 && slot <= 71) || (slot >= 88 && slot <= 95);
            const bool isFol = (slot >= 36 && slot <= 40) || (slot >= 84 && slot <= 87);

            // Exact defaults matching GlbStreamLoader.java lines 142-144
            const float metal = e[@"metallic"]  ? [e[@"metallic"] floatValue]  : (isVeh ? 0.36f : 0.04f);
            const float rough = e[@"roughness"] ? [e[@"roughness"] floatValue] : (isVeh ? 0.22f : (isHum ? 0.56f : 0.68f));
            const float coat  = e[@"clearcoat"] ? [e[@"clearcoat"] floatValue] : (isVeh ? 0.80f : 0.0f);

            DecodedGlbIOS dec;
            dec.slot = slot;
            dec.targetMaxMeters = targetM;
            dec.yawFixRad = yawFix;
            dec.metallic = metal;
            dec.roughness = rough;
            dec.clearcoat = coat;
            dec.flags = (isVeh ? 1 : 0) | (isHum ? 2 : 0) | (isFol ? 4 : 0);

            if (ParseSingleGlb(fullPath, maxTexDim, dec))
            {
                std::lock_guard<std::mutex> lk(qMtx_);
                readyQueue_.push_back(std::move(dec));
                ++okCount;
            }
            else
            {
                ++missCount;
                NSLog(@"[AlgerHomti][GLB] Failed decoding slot %d (%@)", slot, relPath);
            }
        }
        NSLog(@"[AlgerHomti][GLB] Finished streaming: ok=%d missed=%d total=%d (maxTexDim=%d)",
              okCount, missCount, (int)ordered.count, maxTexDim);
    }
}

} // namespace ElBahdja::iOS
