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
    int srcW = static_cast<int>(CGImageGetWidth(cgImg));
    int srcH = static_cast<int>(CGImageGetHeight(cgImg));
    if (srcW <= 0 || srcH <= 0) return false;

    int dstW = srcW;
    int dstH = srcH;
    if (maxDim > 0 && (dstW > maxDim || dstH > maxDim))
    {
        const float scale = static_cast<float>(maxDim) / static_cast<float>(std::max(dstW, dstH));
        dstW = std::max(4, static_cast<int>(std::round(dstW * scale)));
        dstH = std::max(4, static_cast<int>(std::round(dstH * scale)));
    }

    outRgba.assign(static_cast<size_t>(dstW) * static_cast<size_t>(dstH) * 4u, 255u);
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    if (!cs) return false;

    const CGBitmapInfo info = static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast)
                            | static_cast<CGBitmapInfo>(kCGBitmapByteOrder32Big);
    CGContextRef ctx = CGBitmapContextCreate(outRgba.data(), dstW, dstH, 8, dstW * 4, cs, info);
    CGColorSpaceRelease(cs);
    if (!ctx) return false;

    CGContextSetInterpolationQuality(ctx, kCGInterpolationMedium);
    CGContextClearRect(ctx, CGRectMake(0, 0, dstW, dstH));
    CGContextDrawImage(ctx, CGRectMake(0, 0, dstW, dstH), cgImg);
    CGContextRelease(ctx);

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

static inline uint32_t ReadU32LE(const uint8_t* p)
{
    uint32_t v = 0;
    std::memcpy(&v, p, 4);
    return v;
}

static inline uint16_t ReadU16LE(const uint8_t* p)
{
    uint16_t v = 0;
    std::memcpy(&v, p, 2);
    return v;
}

static inline float ReadF32LE(const uint8_t* p)
{
    float v = 0.0f;
    std::memcpy(&v, p, 4);
    return v;
}

static void Mat4Mul(const float a[16], const float b[16], float out[16])
{
    float r[16];
    for (int c = 0; c < 4; ++c)
    {
        for (int row = 0; row < 4; ++row)
        {
            r[c * 4 + row] = a[0 * 4 + row] * b[c * 4 + 0]
                           + a[1 * 4 + row] * b[c * 4 + 1]
                           + a[2 * 4 + row] * b[c * 4 + 2]
                           + a[3 * 4 + row] * b[c * 4 + 3];
        }
    }
    std::memcpy(out, r, sizeof(r));
}

static void Mat4Identity(float m[16])
{
    std::memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void Mat4FromNode(NSDictionary *node, float out[16])
{
    Mat4Identity(out);
    NSArray *matArr = node[@"matrix"];
    if ([matArr isKindOfClass:[NSArray class]] && matArr.count == 16)
    {
        for (int i = 0; i < 16; ++i) out[i] = [matArr[i] floatValue];
        return;
    }
    float tx = 0, ty = 0, tz = 0;
    float qx = 0, qy = 0, qz = 0, qw = 1;
    float sx = 1, sy = 1, sz = 1;
    NSArray *tArr = node[@"translation"];
    if ([tArr isKindOfClass:[NSArray class]] && tArr.count == 3)
    {
        tx = [tArr[0] floatValue]; ty = [tArr[1] floatValue]; tz = [tArr[2] floatValue];
    }
    NSArray *rArr = node[@"rotation"];
    if ([rArr isKindOfClass:[NSArray class]] && rArr.count == 4)
    {
        qx = [rArr[0] floatValue]; qy = [rArr[1] floatValue];
        qz = [rArr[2] floatValue]; qw = [rArr[3] floatValue];
    }
    NSArray *sArr = node[@"scale"];
    if ([sArr isKindOfClass:[NSArray class]] && sArr.count == 3)
    {
        sx = [sArr[0] floatValue]; sy = [sArr[1] floatValue]; sz = [sArr[2] floatValue];
    }
    const float xx = qx * qx, yy = qy * qy, zz = qz * qz;
    const float xy = qx * qy, xz = qx * qz, yz = qy * qz;
    const float wx = qw * qx, wy = qw * qy, wz = qw * qz;
    out[0]  = (1.0f - 2.0f * (yy + zz)) * sx;
    out[1]  = (2.0f * (xy + wz)) * sx;
    out[2]  = (2.0f * (xz - wy)) * sx;
    out[3]  = 0.0f;
    out[4]  = (2.0f * (xy - wz)) * sy;
    out[5]  = (1.0f - 2.0f * (xx + zz)) * sy;
    out[6]  = (2.0f * (yz + wx)) * sy;
    out[7]  = 0.0f;
    out[8]  = (2.0f * (xz + wy)) * sz;
    out[9]  = (2.0f * (yz - wx)) * sz;
    out[10] = (1.0f - 2.0f * (xx + yy)) * sz;
    out[11] = 0.0f;
    out[12] = tx; out[13] = ty; out[14] = tz; out[15] = 1.0f;
}

static bool ParseSingleGlb(NSString *filePath, int maxTexDim, DecodedGlbIOS& out)
{
    @autoreleasepool
    {
        NSData *glbData = [NSData dataWithContentsOfFile:filePath options:NSDataReadingMappedIfSafe error:nil];
        if (!glbData || glbData.length < 28) return false;
        const uint8_t* raw = static_cast<const uint8_t*>(glbData.bytes);
        const size_t rawLen = glbData.length;

        if (ReadU32LE(raw) != 0x46546C67u) return false; // "glTF"
        const uint32_t ver = ReadU32LE(raw + 4);
        if (ver != 2u) return false;

        const uint8_t* jsonPtr = nullptr;
        size_t jsonLen = 0;
        const uint8_t* binPtr = nullptr;
        size_t binLen = 0;

        size_t off = 12;
        while (off + 8 <= rawLen)
        {
            const uint32_t cLen = ReadU32LE(raw + off);
            const uint32_t cType = ReadU32LE(raw + off + 4);
            off += 8;
            if (off + cLen > rawLen) break;
            if (cType == 0x4E4F534Au) { jsonPtr = raw + off; jsonLen = cLen; }
            else if (cType == 0x004E4942u) { binPtr = raw + off; binLen = cLen; }
            off += cLen;
        }
        if (!jsonPtr || !binPtr || jsonLen == 0) return false;

        NSData *jsonData = [NSData dataWithBytesNoCopy:const_cast<uint8_t*>(jsonPtr)
                                                length:jsonLen
                                          freeWhenDone:NO];
        NSDictionary *root = [NSJSONSerialization JSONObjectWithData:jsonData options:0 error:nil];
        if (![root isKindOfClass:[NSDictionary class]]) return false;

        NSArray *accessors   = root[@"accessors"];
        NSArray *bufferViews = root[@"bufferViews"];
        NSArray *meshes      = root[@"meshes"];
        NSArray *nodes       = root[@"nodes"];
        NSArray *materials   = root[@"materials"];
        NSArray *textures    = root[@"textures"];
        NSArray *images      = root[@"images"];
        if (![accessors isKindOfClass:[NSArray class]] ||
            ![bufferViews isKindOfClass:[NSArray class]] ||
            ![meshes isKindOfClass:[NSArray class]]) return false;

        // Compute world matrix per node if node graph is present
        const NSUInteger nCount = [nodes isKindOfClass:[NSArray class]] ? nodes.count : 0;
        std::vector<float> worldMats(nCount * 16, 0.0f);
        std::vector<int> parentOf(nCount, -1);
        for (NSUInteger i = 0; i < nCount; ++i)
        {
            Mat4Identity(&worldMats[i * 16]);
            NSArray *children = nodes[i][@"children"];
            if ([children isKindOfClass:[NSArray class]])
            {
                for (NSNumber *ch in children)
                {
                    NSInteger ci = ch.integerValue;
                    if (ci >= 0 && static_cast<NSUInteger>(ci) < nCount) parentOf[ci] = static_cast<int>(i);
                }
            }
        }
        std::vector<uint8_t> visited(nCount, 0);
        auto evalNode = [&](auto&& self, NSUInteger idx) -> void {
            if (visited[idx]) return;
            visited[idx] = 1;
            float localM[16];
            Mat4FromNode(nodes[idx], localM);
            if (parentOf[idx] >= 0)
            {
                const NSUInteger p = static_cast<NSUInteger>(parentOf[idx]);
                self(self, p);
                Mat4Mul(&worldMats[p * 16], localM, &worldMats[idx * 16]);
            }
            else
            {
                std::memcpy(&worldMats[idx * 16], localM, sizeof(localM));
            }
        };
        for (NSUInteger i = 0; i < nCount; ++i) evalNode(evalNode, i);

        // Helper to resolve an accessor's raw pointer + byte stride + count + componentType
        auto getAcc = [&](NSNumber *accNum, const uint8_t*& ptr, size_t& stride,
                          uint32_t& count, int& compType, size_t elemBytes) -> bool {
            if (!accNum) return false;
            NSInteger ai = accNum.integerValue;
            if (ai < 0 || static_cast<NSUInteger>(ai) >= accessors.count) return false;
            NSDictionary *acc = accessors[ai];
            NSNumber *bvNum = acc[@"bufferView"];
            if (!bvNum) return false;
            NSInteger bvi = bvNum.integerValue;
            if (bvi < 0 || static_cast<NSUInteger>(bvi) >= bufferViews.count) return false;
            NSDictionary *bv = bufferViews[bvi];
            const size_t bvOff = bv[@"byteOffset"] ? [bv[@"byteOffset"] unsignedLongValue] : 0;
            const size_t aOff  = acc[@"byteOffset"] ? [acc[@"byteOffset"] unsignedLongValue] : 0;
            const size_t bStride = bv[@"byteStride"] ? [bv[@"byteStride"] unsignedLongValue] : 0;
            count = [acc[@"count"] unsignedIntValue];
            compType = [acc[@"componentType"] intValue];
            stride = (bStride >= elemBytes) ? bStride : elemBytes;
            const size_t start = bvOff + aOff;
            if (count == 0 || start >= binLen) return false;
            if (start + (static_cast<size_t>(count) - 1u) * stride + elemBytes > binLen) return false;
            ptr = binPtr + start;
            return true;
        };

        int bestImgIdx = -1;
        auto appendMesh = [&](NSInteger meshIdx, const float wm[16]) {
            if (meshIdx < 0 || static_cast<NSUInteger>(meshIdx) >= meshes.count) return;
            NSArray *prims = meshes[meshIdx][@"primitives"];
            if (![prims isKindOfClass:[NSArray class]]) return;

            for (NSDictionary *prim in prims)
            {
                NSNumber *modeNum = prim[@"mode"];
                if (modeNum && modeNum.intValue != 4) continue; // TRIANGLES only

                NSDictionary *attrs = prim[@"attributes"];
                if (![attrs isKindOfClass:[NSDictionary class]]) continue;

                const uint8_t *pPtr = nullptr, *nPtr = nullptr, *uPtr = nullptr;
                size_t pStride = 0, nStride = 0, uStride = 0;
                uint32_t pCnt = 0, nCnt = 0, uCnt = 0;
                int pType = 0, nType = 0, uType = 0;
                if (!getAcc(attrs[@"POSITION"], pPtr, pStride, pCnt, pType, 12) || pType != 5126) continue;
                const bool hasN = getAcc(attrs[@"NORMAL"], nPtr, nStride, nCnt, nType, 12) && nType == 5126 && nCnt == pCnt;
                const bool hasU = getAcc(attrs[@"TEXCOORD_0"], uPtr, uStride, uCnt, uType, 8) && uType == 5126 && uCnt == pCnt;

                if (bestImgIdx < 0 && prim[@"material"] && [materials isKindOfClass:[NSArray class]])
                {
                    NSInteger mi = [prim[@"material"] integerValue];
                    if (mi >= 0 && static_cast<NSUInteger>(mi) < materials.count)
                    {
                        NSDictionary *pbr = materials[mi][@"pbrMetallicRoughness"];
                        if ([pbr isKindOfClass:[NSDictionary class]])
                        {
                            if (pbr[@"metallicFactor"])  out.metallic  = [pbr[@"metallicFactor"] floatValue];
                            if (pbr[@"roughnessFactor"]) out.roughness = [pbr[@"roughnessFactor"] floatValue];
                            NSDictionary *bct = pbr[@"baseColorTexture"];
                            if ([bct isKindOfClass:[NSDictionary class]] && bct[@"index"] && [textures isKindOfClass:[NSArray class]])
                            {
                                NSInteger ti = [bct[@"index"] integerValue];
                                if (ti >= 0 && static_cast<NSUInteger>(ti) < textures.count && textures[ti][@"source"])
                                {
                                    bestImgIdx = [textures[ti][@"source"] intValue];
                                }
                            }
                        }
                    }
                }

                const uint32_t baseVert = static_cast<uint32_t>(out.pnuVerts.size() / 8u);
                out.pnuVerts.reserve(out.pnuVerts.size() + static_cast<size_t>(pCnt) * 8u);
                for (uint32_t vi = 0; vi < pCnt; ++vi)
                {
                    const uint8_t* pv = pPtr + vi * pStride;
                    const float x = ReadF32LE(pv), y = ReadF32LE(pv + 4), z = ReadF32LE(pv + 8);
                    const float wx = wm[0]*x + wm[4]*y + wm[8]*z  + wm[12];
                    const float wy = wm[1]*x + wm[5]*y + wm[9]*z  + wm[13];
                    const float wz = wm[2]*x + wm[6]*y + wm[10]*z + wm[14];
                    float nx = 0.0f, ny = 1.0f, nz = 0.0f;
                    if (hasN)
                    {
                        const uint8_t* nv = nPtr + vi * nStride;
                        const float lnx = ReadF32LE(nv), lny = ReadF32LE(nv + 4), lnz = ReadF32LE(nv + 8);
                        nx = wm[0]*lnx + wm[4]*lny + wm[8]*lnz;
                        ny = wm[1]*lnx + wm[5]*lny + wm[9]*lnz;
                        nz = wm[2]*lnx + wm[6]*lny + wm[10]*lnz;
                        const float nl = std::sqrt(nx*nx + ny*ny + nz*nz);
                        if (nl > 1e-5f) { nx /= nl; ny /= nl; nz /= nl; }
                        else { nx = 0; ny = 1; nz = 0; }
                    }
                    float u = 0.0f, v = 0.0f;
                    if (hasU)
                    {
                        const uint8_t* uv = uPtr + vi * uStride;
                        u = ReadF32LE(uv); v = ReadF32LE(uv + 4);
                    }
                    out.pnuVerts.push_back(wx); out.pnuVerts.push_back(wy); out.pnuVerts.push_back(wz);
                    out.pnuVerts.push_back(nx); out.pnuVerts.push_back(ny); out.pnuVerts.push_back(nz);
                    out.pnuVerts.push_back(u);  out.pnuVerts.push_back(v);
                }

                NSNumber *idxNum = prim[@"indices"];
                if (idxNum)
                {
                    NSInteger ii = idxNum.integerValue;
                    if (ii >= 0 && static_cast<NSUInteger>(ii) < accessors.count)
                    {
                        const int ct = [accessors[ii][@"componentType"] intValue];
                        const size_t eb = (ct == 5121) ? 1u : (ct == 5123 ? 2u : 4u);
                        const uint8_t* iPtr = nullptr;
                        size_t iStride = 0; uint32_t iCnt = 0; int iType = 0;
                        if (getAcc(idxNum, iPtr, iStride, iCnt, iType, eb))
                        {
                            out.indices.reserve(out.indices.size() + iCnt);
                            for (uint32_t k = 0; k < iCnt; ++k)
                            {
                                const uint8_t* ip = iPtr + k * iStride;
                                uint32_t idx = (ct == 5121) ? ip[0] : (ct == 5123 ? ReadU16LE(ip) : ReadU32LE(ip));
                                out.indices.push_back(baseVert + std::min(idx, pCnt > 0 ? pCnt - 1u : 0u));
                            }
                        }
                    }
                }
                else
                {
                    out.indices.reserve(out.indices.size() + pCnt);
                    for (uint32_t k = 0; k < pCnt; ++k) out.indices.push_back(baseVert + k);
                }
            }
        };

        bool anyNodeMesh = false;
        for (NSUInteger i = 0; i < nCount; ++i)
        {
            NSNumber *mNum = nodes[i][@"mesh"];
            if (mNum)
            {
                anyNodeMesh = true;
                appendMesh(mNum.integerValue, &worldMats[i * 16]);
            }
        }
        if (!anyNodeMesh)
        {
            float idM[16]; Mat4Identity(idM);
            for (NSUInteger i = 0; i < meshes.count; ++i) appendMesh(static_cast<NSInteger>(i), idM);
        }

        if (out.pnuVerts.empty() || out.indices.size() < 3) return false;

        // Decode embedded baseColor texture (fallback to images[0] if present)
        if (bestImgIdx < 0 && [images isKindOfClass:[NSArray class]] && images.count > 0) bestImgIdx = 0;
        if (bestImgIdx >= 0 && [images isKindOfClass:[NSArray class]] &&
            static_cast<NSUInteger>(bestImgIdx) < images.count)
        {
            NSDictionary *imgDict = images[bestImgIdx];
            NSNumber *bvNum = imgDict[@"bufferView"];
            if (bvNum)
            {
                NSInteger bvi = bvNum.integerValue;
                if (bvi >= 0 && static_cast<NSUInteger>(bvi) < bufferViews.count)
                {
                    NSDictionary *bv = bufferViews[bvi];
                    const size_t bOff = bv[@"byteOffset"] ? [bv[@"byteOffset"] unsignedLongValue] : 0;
                    const size_t bLen = bv[@"byteLength"] ? [bv[@"byteLength"] unsignedLongValue] : 0;
                    if (bLen > 16 && bOff + bLen <= binLen)
                    {
                        NSData *imgData = [NSData dataWithBytesNoCopy:const_cast<uint8_t*>(binPtr + bOff)
                                                               length:bLen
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
    const int maxTexDim = (qualityLevel <= 0) ? 256 : (qualityLevel == 1 ? 384 : (qualityLevel == 2 ? 512 : 768));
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
        NSString *dirStr  = [rootStr stringByAppendingPathComponent:@"models_hd"];
        NSString *manPath = [dirStr stringByAppendingPathComponent:@"manifest.json"];
        NSData *manData = [NSData dataWithContentsOfFile:manPath];
        if (!manData) return;

        NSDictionary *man = [NSJSONSerialization JSONObjectWithData:manData options:0 error:nil];
        NSArray *models = [man isKindOfClass:[NSDictionary class]] ? man[@"models"] : nil;
        if (![models isKindOfClass:[NSArray class]]) return;

        // Priority sort: hero humans + classic cars + landmark props first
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
            else if (slot <= 8 || (slot >= 34 && slot <= 43) || (slot >= 63 && slot <= 72) || slot >= 84)
                [p1 addObject:e];
            else
                [p2 addObject:e];
        }
        NSMutableArray<NSDictionary *> *ordered = [NSMutableArray arrayWithCapacity:models.count];
        [ordered addObjectsFromArray:p0];
        [ordered addObjectsFromArray:p1];
        [ordered addObjectsFromArray:p2];
        totalCount_.store(static_cast<int>(ordered.count));

        for (NSDictionary *e in ordered)
        {
            if (cancelled_.load()) break;
            // Bounded backpressure (max 2 decoded meshes buffered ahead -> low iPhone RAM!)
            while (!cancelled_.load())
            {
                std::lock_guard<std::mutex> lk(qMtx_);
                if (readyQueue_.size() < 2u) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(16));
            }
            if (cancelled_.load()) break;

            const int slot = [e[@"slot"] intValue];
            NSString *fname = e[@"file"];
            if (![fname isKindOfClass:[NSString class]]) continue;
            NSString *fullPath = [dirStr stringByAppendingPathComponent:fname];
            if (![[NSFileManager defaultManager] fileExistsAtPath:fullPath]) continue;

            NSString *kind = [e[@"kind"] isKindOfClass:[NSString class]] ? e[@"kind"] : @"";
            const float targetM = e[@"targetMeters"] ? [e[@"targetMeters"] floatValue]
                                : (e[@"targetMaxMeters"] ? [e[@"targetMaxMeters"] floatValue] : 2.0f);
            const float yawFix  = e[@"yawFixRad"] ? [e[@"yawFixRad"] floatValue] : 3.14159265f;
            const bool isVeh = [kind isEqualToString:@"car"] || [kind isEqualToString:@"moto"] || (slot >= 72 && slot <= 79);
            const bool isHum = [kind isEqualToString:@"human"] || (slot >= 60 && slot <= 71) || (slot >= 88 && slot <= 95);
            const bool isFol = (slot >= 36 && slot <= 40) || (slot >= 84 && slot <= 87);

            DecodedGlbIOS dec;
            dec.slot = slot;
            dec.targetMaxMeters = targetM;
            dec.yawFixRad = yawFix;
            dec.metallic = isVeh ? 0.34f : 0.04f;
            dec.roughness = isVeh ? 0.24f : (isHum ? 0.64f : 0.72f);
            dec.clearcoat = isVeh ? 0.82f : 0.0f;
            dec.flags = (isVeh ? 1 : 0) | (isHum ? 2 : 0) | (isFol ? 4 : 0);

            if (ParseSingleGlb(fullPath, isVeh ? maxTexDim : std::min(maxTexDim, 384), dec))
            {
                std::lock_guard<std::mutex> lk(qMtx_);
                readyQueue_.push_back(std::move(dec));
            }
        }
    }
}

} // namespace ElBahdja::iOS
