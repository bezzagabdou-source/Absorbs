// Homti Engine — RHI interface + CPU rasteriser backend.
//
// Why a CPU backend first: the build/CI host has no GPU (docs/DECISIONS.md
// D-004). The backend implements the same interface the Vulkan / Metal / DX12
// backends will implement, so scenes, materials, camera and the debug overlay
// are identical on every platform. It is a real forward renderer: z-buffer,
// per-vertex PBR-ish lighting, emissive, fog, ACES tonemap, sky with stars and
// sun glow, blob shadows for the Low tier.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/math.hpp"
#include "render/camera.hpp"
#include "render/mesh.hpp"
#include "render/scene.hpp"

namespace homti::render {

struct RenderStats {
    int drawCalls = 0;
    int triangles = 0;
    int pixelsShaded = 0;
    int trianglesCulled = 0;
    float gpuLikeMs = 0.0f; // CPU backend cost for this frame
};

/// Backend-agnostic interface. GPU backends (Vulkan/Metal/DX12) implement this
/// in later phases; the game code never sees which one is active.
class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;

    virtual void resize(int width, int height) = 0;
    virtual int width() const = 0;
    virtual int height() const = 0;

    virtual void beginFrame(const Camera& camera, const Scene& scene) = 0;
    virtual void draw(const Mesh& mesh, const math::Mat4& xform, const Material& material) = 0;
    /// Low-tier blob shadows (projected soft discs under players/cars).
    virtual void drawBlobShadow(float x, float z, float radius, float strength) = 0;
    virtual void endFrame() = 0;

    virtual const RenderStats& stats() const = 0;
    /// RGBA8 pixels, width*height*4 bytes (row-major, top-down).
    virtual const std::uint8_t* pixels() const = 0;

    // 2D overlay (debug HUD, banners). Coordinates are in pixels, top-left.
    virtual void drawRect(int x, int y, int w, int h, math::Color c) = 0;
    virtual void drawLine(int x0, int y0, int x1, int y1, math::Color c) = 0;
    virtual void drawCircle(int cx, int cy, int r, math::Color c, bool filled) = 0;
    virtual void drawText(int x, int y, int scale, math::Color c, const char* text) = 0;

    virtual bool savePng(const std::string& path) = 0;
};

class RasterBackend final : public IRenderBackend {
public:
    RasterBackend() = default;
    RasterBackend(int width, int height) { resize(width, height); }

    void resize(int width, int height) override;
    int width() const override { return width_; }
    int height() const override { return height_; }

    void beginFrame(const Camera& camera, const Scene& scene) override;
    void draw(const Mesh& mesh, const math::Mat4& xform, const Material& material) override;
    void drawBlobShadow(float x, float z, float radius, float strength) override;
    void endFrame() override;

    const RenderStats& stats() const override { return stats_; }
    const std::uint8_t* pixels() const override { return color_.data(); }

    void drawRect(int x, int y, int w, int h, math::Color c) override;
    void drawLine(int x0, int y0, int x1, int y1, math::Color c) override;
    void drawCircle(int cx, int cy, int r, math::Color c, bool filled) override;
    void drawText(int x, int y, int scale, math::Color c, const char* text) override;

    bool savePng(const std::string& path) override;

    /// Exposure applied by the tonemapper (HDR headroom for lamp glow).
    void setExposure(float e) { exposure_ = e; }

private:
    struct ShadedVertex {
        float x = 0.0f, y = 0.0f; // screen
        float z = 0.0f;           // NDC depth
        float invW = 0.0f;
        math::Color c{0, 0, 0, 1}; // linear colour (light x albedo, no fog)
        float u = 0.0f, v = 0.0f;  // texture coordinates x uvTiling
        float fog = 0.0f;          // 0..1 haze mix, applied per pixel
    };

    void drawSky(const Camera& camera);
    /// Per-vertex lighting. `outFog` receives the distance haze mix that the
    /// rasteriser applies per pixel (so a texture is not fogged twice).
    math::Color shadeVertex(const math::Vec3& worldPos,
                            const math::Vec3& normal,
                            const math::Color& albedo,
                            const Material& mat,
                            const math::Vec3& viewPos,
                            float& outFog) const;
    void rasterTriangle(const ShadedVertex& v0,
                        const ShadedVertex& v1,
                        const ShadedVertex& v2,
                        bool additive);
    /// Mip level for one triangle (area-based, one choice per triangle).
    static int pickMipLevel(const Texture& t,
                            const ShadedVertex& a,
                            const ShadedVertex& b,
                            const ShadedVertex& c);
    void plot(int x, int y, float depth, const math::Color& c, float alpha, bool additive);

    int width_ = 0;
    int height_ = 0;
    std::vector<std::uint8_t> color_; // RGBA8
    std::vector<float> depth_;        // NDC z in [-1,1], clear 1

    // scratch buffers: grown on demand, never shrunk, no per-frame allocation
    std::vector<math::Vec3> scratchWorld_;
    std::vector<math::Vec3> scratchView_;
    std::vector<ShadedVertex> scratchShaded_;

    Camera camera_{};
    math::Mat4 view_{};
    math::Mat4 proj_{};
    math::Vec3 camPos_{0, 0, 0};
    SkyParams sky_{};
    const Scene* scene_ = nullptr; // valid between beginFrame/endFrame
    const Texture* tex_ = nullptr; // albedo map of the current draw (or null)
    DirectionalLight key_{};
    PointLight points_[kMaxPointLights] = {};
    float exposure_ = 1.0f;

    RenderStats stats_{};
    std::uint64_t frameStartNs_ = 0;
};

} // namespace homti::render
