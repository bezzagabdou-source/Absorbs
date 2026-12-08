#pragma once

#include <atomic>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace ElBahdja::Android { class NativeEngine; }

namespace ElBahdja::iOS
{

struct DecodedGlbIOS
{
    int slot = -1;
    std::vector<float> pnuVerts;     // interleaved pos(3) + normal(3) + uv(2) = 8 floats/vert
    std::vector<uint32_t> indices;
    std::vector<uint8_t> rgba;
    int texW = 0;
    int texH = 0;
    float targetMaxMeters = 2.0f;
    float yawFixRad = 3.14159265f;
    float metallic = 0.08f;
    float roughness = 0.58f;
    float clearcoat = 0.0f;
    int flags = 0; // bit0=car, bit1=human, bit2=foliage
};

class GlbLoaderIOS
{
public:
    GlbLoaderIOS() = default;
    ~GlbLoaderIOS() { Stop(); }

    void Start(const std::string& assetsRoot, int qualityLevel);
    void Stop();
    int UploadPendingOnGLThread(Android::NativeEngine& engine, int maxPerFrame);

    int GetUploadedCount() const noexcept { return uploadedCount_.load(); }
    int GetTotalCount() const noexcept { return totalCount_.load(); }

private:
    void WorkerLoop(std::string assetsRoot, int maxTexDim);

    std::atomic<bool> cancelled_{false};
    std::atomic<int> uploadedCount_{0};
    std::atomic<int> totalCount_{0};
    std::mutex qMtx_;
    std::deque<DecodedGlbIOS> readyQueue_;
    std::thread worker_;
};

// Decode PNG/JPEG file on disk into tightly-packed RGBA8 bytes capped to maxDim (0 = unscaled).
bool DecodeImageFileRGBA(const std::string& path, int maxDim,
                         std::vector<uint8_t>& outRgba, int& outW, int& outH);

} // namespace ElBahdja::iOS
