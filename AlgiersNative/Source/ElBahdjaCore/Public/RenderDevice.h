#pragma once

// ============================================================================
// El Bahdja — RenderDevice.h
// Backend-agnostic rendering contract for the v20.0.0 "FATAKA" overhaul.
//
// WHY: the shipping engine talked to GLES3 inline inside one 11,720-line class
// (NativeEngine.cpp). GLKit/GLES is a dead end on iOS. This header defines the
// single interface every renderer must implement:
//
//   - MetalRenderer (MSL)            — iOS flagship path (target architecture)
//   - Gles3Renderer (GLSL ES 3.0)    — Android legacy compatibility (frozen set)
//   - NullRenderDevice               — CPU-side reference implementation:
//                                      records draw calls, validates state,
//                                      enables headless unit tests & soak runs
//
// Phase S1 (this commit) ships the contract + validators + NullRenderDevice.
// Phase S2 implements MetalRenderer. NativeEngine migrates behind it
// incrementally — behavior-preserving, one system per commit.
//
// NO graphics API types may leak into this header (backend-free by design).
// ============================================================================

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <memory>

namespace ElBahdja::Render
{

// ---------------------------------------------------------------------------
// Handles (opaque, monotonically increasing; 0 == invalid)
// ---------------------------------------------------------------------------
using TextureHandle  = std::uint64_t;
using MeshHandle     = std::uint64_t;
using PipelineHandle = std::uint64_t;
constexpr TextureHandle  kInvalidTexture  = 0;
constexpr MeshHandle     kInvalidMesh     = 0;
constexpr PipelineHandle kInvalidPipeline = 0;

// ---------------------------------------------------------------------------
// Backend / device info
// ---------------------------------------------------------------------------
enum class RenderBackend : std::uint8_t { Null = 0, Metal = 1, Gles3 = 2 };

struct DeviceInfo
{
    RenderBackend backend = RenderBackend::Null;
    std::string   deviceName;        // e.g. "Apple A17 Pro GPU"
    std::string   apiVersion;        // e.g. "Metal 3" / "OpenGL ES 3.2"
    std::uint64_t vramBytesBudget = 0;   // 0 = unknown
    std::uint32_t maxTexture2D    = 4096;
    std::uint32_t maxSamples      = 4;   // MSAA cap (4X everywhere we ship)
    bool supportsAstc             = true;
    bool supportsIndirectDraw     = false; // Metal3+/A13+ true
    bool supportsTileMemoryless   = false; // Apple TBDR render-pass opt-out
};

// ---------------------------------------------------------------------------
// Pixel formats (ASTC is mandatory for iOS shipping assets)
// ---------------------------------------------------------------------------
enum class PixelFormat : std::uint8_t
{
    RGBA8Unorm,
    RGBA8Unorm_sRGB,
    BGRA8Unorm,
    BGRA8Unorm_sRGB,
    RGBA16Float,
    R11G11B10Float,
    Depth32Float,
    Depth24Unorm_Stencil8,
    ASTC_4x4_Unorm,
    ASTC_4x4_sRGB,
    ASTC_6x6_Unorm,
    ASTC_6x6_sRGB,
    ASTC_8x8_Unorm,
    ASTC_8x8_sRGB,
};

inline constexpr bool IsDepthFormat(PixelFormat f) noexcept
{
    return f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Unorm_Stencil8;
}
inline constexpr bool IsAstcFormat(PixelFormat f) noexcept
{
    return f == PixelFormat::ASTC_4x4_Unorm || f == PixelFormat::ASTC_4x4_sRGB
        || f == PixelFormat::ASTC_6x6_Unorm || f == PixelFormat::ASTC_6x6_sRGB
        || f == PixelFormat::ASTC_8x8_Unorm || f == PixelFormat::ASTC_8x8_sRGB;
}
inline constexpr bool IsFloatFormat(PixelFormat f) noexcept
{
    return f == PixelFormat::RGBA16Float || f == PixelFormat::R11G11B10Float;
}

// ---------------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------------
enum class TextureKind : std::uint8_t { Tex2D, Tex2DArray, TexCube };
enum class TextureUsage : std::uint32_t
{
    ShaderRead   = 1u << 0,
    RenderTarget = 1u << 1,
    DepthTarget  = 1u << 2,
};

struct TextureDesc
{
    TextureKind kind        = TextureKind::Tex2D;
    PixelFormat format      = PixelFormat::RGBA8Unorm;
    std::uint32_t width     = 4;
    std::uint32_t height    = 4;
    std::uint32_t depth     = 1;   // array slices / cube faces = 6
    std::uint32_t mipLevels = 1;
    std::uint32_t usage     = static_cast<std::uint32_t>(TextureUsage::ShaderRead);
    std::uint8_t  anisotropy = 1;  // 1, 2, 4, 8, 16
    bool          generateMips = false;
    std::string   debugName;
};

// ---------------------------------------------------------------------------
// Meshes (interleaved vertex buffer + 32-bit index buffer)
// ---------------------------------------------------------------------------
struct MeshDesc
{
    std::uint32_t vertexStride = 32;      // bytes; pos(12) + normal(12) + uv(8)
    std::uint32_t vertexCount  = 0;
    std::uint32_t indexCount   = 0;
    bool          indexed      = true;
    std::string   debugName;
};

// ---------------------------------------------------------------------------
// Pipeline state
// ---------------------------------------------------------------------------
enum class Topology  : std::uint8_t { Triangles, TriangleStrip, Lines };
enum class CullMode  : std::uint8_t { None, Front, Back };
enum class CompareOp : std::uint8_t { Never, Less, LessEqual, Equal, GreaterEqual, Greater, Always };
enum class BlendFactor : std::uint8_t { Zero, One, SrcAlpha, OneMinusSrcAlpha, DstAlpha, OneMinusDstAlpha };
enum class BlendOp     : std::uint8_t { Add, Subtract, Min, Max };

struct DepthState
{
    bool      enabled    = true;
    bool      write      = true;
    CompareOp compare    = CompareOp::LessEqual;
};

struct BlendState
{
    bool        enabled      = false;
    BlendFactor srcColor     = BlendFactor::SrcAlpha;
    BlendFactor dstColor     = BlendFactor::OneMinusSrcAlpha;
    BlendOp     colorOp      = BlendOp::Add;
    BlendFactor srcAlpha     = BlendFactor::One;
    BlendFactor dstAlpha     = BlendFactor::OneMinusSrcAlpha;
    BlendOp     alphaOp      = BlendOp::Add;
};

struct PipelineDesc
{
    // Shader source handles are backend-specific; keep a debug name + stage tags.
    std::string vertexShader;    // e.g. "fataka_pbr", MSL/GLSL ES resolved by backend
    std::string fragmentShader;
    Topology    topology     = Topology::Triangles;
    CullMode    cull         = CullMode::Back;
    std::uint8_t msaaSamples = 4;   // 1, 2, 4, 8
    DepthState  depth;
    BlendState  blend;
    bool        depthBias    = false;
    float       depthBiasConst = 0.0f;
    float       depthBiasSlope = 0.0f;
    PixelFormat colorFormat0 = PixelFormat::BGRA8Unorm;
    PixelFormat depthFormat  = PixelFormat::Depth32Float;
    std::string debugName;
};

// ---------------------------------------------------------------------------
// Render pass
// ---------------------------------------------------------------------------
enum class LoadOp  : std::uint8_t { Clear, Load, DontCare };
enum class StoreOp : std::uint8_t { Store, DontCare };

struct RenderPassDesc
{
    struct Attachment
    {
        TextureHandle texture = kInvalidTexture;
        LoadOp        load    = LoadOp::Clear;
        StoreOp       store   = StoreOp::Store;
        float         clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        float         clearDepth    = 1.0f;
    };
    Attachment colors[2];   // up to 2 color attachments (HDR scene + resolve)
    std::uint8_t colorCount = 1;
    Attachment depth;
    bool        hasDepth   = true;
};

struct Viewport { float x = 0, y = 0, width = 1, height = 1, minDepth = 0.0f, maxDepth = 1.0f; };
struct ScissorRect { std::int32_t x = 0, y = 0; std::uint32_t width = 1, height = 1; };

// ---------------------------------------------------------------------------
// Free validation helpers (unit-tested — backends MUST call these)
// ---------------------------------------------------------------------------
bool ValidateTextureDesc(const TextureDesc& desc, std::string* err);
bool ValidateMeshDesc(const MeshDesc& desc, std::string* err);
bool ValidatePipelineDesc(const PipelineDesc& desc, std::string* err);
bool ValidateRenderPassDesc(const RenderPassDesc& desc, std::string* err);

// ---------------------------------------------------------------------------
// The device contract
// ---------------------------------------------------------------------------
struct IRenderDevice
{
    virtual ~IRenderDevice() = default;

    virtual DeviceInfo QueryDeviceInfo() const = 0;

    virtual TextureHandle  CreateTexture(const TextureDesc& desc, const void* pixels, std::size_t pixelBytes) = 0;
    virtual void           DestroyTexture(TextureHandle handle) = 0;
    virtual MeshHandle     CreateMesh(const MeshDesc& desc, const void* vertexData, std::size_t vertexBytes,
                                      const void* indexData, std::size_t indexBytes) = 0;
    virtual void           DestroyMesh(MeshHandle handle) = 0;
    virtual PipelineHandle CreatePipeline(const PipelineDesc& desc) = 0;
    virtual void           DestroyPipeline(PipelineHandle handle) = 0;

    // Frame lifecycle
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void BeginRenderPass(const RenderPassDesc& desc) = 0;
    virtual void EndRenderPass() = 0;

    // State + draws
    virtual void SetViewport(const Viewport& vp) = 0;
    virtual void SetScissor(const ScissorRect& sc) = 0;
    virtual void SetPipeline(PipelineHandle handle) = 0;
    virtual void SetTexture(std::uint8_t slot, TextureHandle handle) = 0;
    virtual void SetMeshAndDrawIndexed(MeshHandle mesh, std::uint32_t indexOffset, std::uint32_t indexCount,
                                       std::uint32_t instanceCount) = 0;
};

// ---------------------------------------------------------------------------
// NullRenderDevice — CPU reference backend (headless tests, soak, CI)
// ---------------------------------------------------------------------------
class NullRenderDevice final : public IRenderDevice
{
public:
    DeviceInfo QueryDeviceInfo() const override;

    TextureHandle  CreateTexture(const TextureDesc& desc, const void* pixels, std::size_t pixelBytes) override;
    void           DestroyTexture(TextureHandle handle) override;
    MeshHandle     CreateMesh(const MeshDesc& desc, const void* vertexData, std::size_t vertexBytes,
                              const void* indexData, std::size_t indexBytes) override;
    void           DestroyMesh(MeshHandle handle) override;
    PipelineHandle CreatePipeline(const PipelineDesc& desc) override;
    void           DestroyPipeline(PipelineHandle handle) override;

    void BeginFrame() override;
    void EndFrame() override;
    void BeginRenderPass(const RenderPassDesc& desc) override;
    void EndRenderPass() override;

    void SetViewport(const Viewport& vp) override;
    void SetScissor(const ScissorRect& sc) override;
    void SetPipeline(PipelineHandle handle) override;
    void SetTexture(std::uint8_t slot, TextureHandle handle) override;
    void SetMeshAndDrawIndexed(MeshHandle mesh, std::uint32_t indexOffset, std::uint32_t indexCount,
                               std::uint32_t instanceCount) override;

    struct Stats
    {
        std::uint64_t frames = 0, renderPasses = 0, drawCalls = 0, instancesDrawn = 0;
        std::uint64_t texturesCreated = 0, texturesDestroyed = 0;
        std::uint64_t meshesCreated = 0, pipelinesCreated = 0;
        std::uint32_t lastIndexCount = 0;
    };
    const Stats& GetStats() const noexcept { return stats_; }
    void         ResetStats() noexcept { stats_ = Stats{}; }

private:
    TextureHandle  nextTexture_  = 1;
    MeshHandle     nextMesh_     = 1;
    PipelineHandle nextPipeline_ = 1;
    PipelineHandle boundPipeline_ = kInvalidPipeline;
    TextureHandle  boundTextures_[16]{};
    Stats          stats_{};
    bool           inFrame_ = false;
    bool           inPass_  = false;
};

} // namespace ElBahdja::Render
