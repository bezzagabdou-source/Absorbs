// El Bahdja — RenderDevice.cpp
// Validators + NullRenderDevice (CPU reference backend). No GL/Metal API types.
#include "RenderDevice.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace ElBahdja::Render
{

bool ValidateTextureDesc(const TextureDesc& d, std::string* err)
{
    auto fail = [&](const char* msg) { if (err) *err = msg; return false; };
    if (d.width == 0 || d.height == 0 || d.depth == 0) return fail("Texture dimensions must be > 0");
    if (d.kind == TextureKind::TexCube && d.depth != 6 && d.depth != 1) return fail("Cube textures: depth must be 6 (or 1 before face upload)");
    if (d.mipLevels == 0) return fail("mipLevels must be >= 1");
    const std::uint32_t maxMips = 1u + static_cast<std::uint32_t>(std::floor(std::log2(static_cast<float>(std::max(d.width, d.height)))));
    if (d.mipLevels > maxMips) return fail("mipLevels exceeds dimension limit");
    if (IsAstcFormat(d.format) && (d.width % 4 != 0 || d.height % 4 != 0)) return fail("ASTC requires width/height multiples of 4");
    if (IsAstcFormat(d.format) && d.kind != TextureKind::Tex2D) return fail("ASTC only supported for Tex2D in this pipeline");
    if (IsDepthFormat(d.format) && (d.usage & static_cast<std::uint32_t>(TextureUsage::RenderTarget)) == 0
        && (d.usage & static_cast<std::uint32_t>(TextureUsage::DepthTarget)) == 0)
        return fail("Depth format requires DepthTarget/RenderTarget usage");
    if (d.anisotropy != 1 && d.anisotropy != 2 && d.anisotropy != 4 && d.anisotropy != 8 && d.anisotropy != 16)
        return fail("anisotropy must be 1,2,4,8 or 16");
    if (d.usage == 0) return fail("usage must not be 0");
    return true;
}

bool ValidateMeshDesc(const MeshDesc& d, std::string* err)
{
    auto fail = [&](const char* msg) { if (err) *err = msg; return false; };
    if (d.vertexStride < 4) return fail("vertexStride too small");
    if (d.vertexStride % 4 != 0) return fail("vertexStride must be 4-byte aligned");
    if (d.vertexCount == 0) return fail("vertexCount must be > 0");
    if (d.indexed && d.indexCount == 0) return fail("indexed mesh requires indexCount > 0");
    if (!d.indexed && d.indexCount != 0) return fail("non-indexed mesh must have indexCount == 0");
    return true;
}

bool ValidatePipelineDesc(const PipelineDesc& d, std::string* err)
{
    auto fail = [&](const char* msg) { if (err) *err = msg; return false; };
    if (d.vertexShader.empty() || d.fragmentShader.empty()) return fail("vertex/fragment shader name required");
    if (d.msaaSamples != 1 && d.msaaSamples != 2 && d.msaaSamples != 4 && d.msaaSamples != 8)
        return fail("msaaSamples must be 1, 2, 4 or 8");
    if (IsDepthFormat(d.depthFormat) == false) return fail("depthFormat must be a depth format");
    if (d.blend.enabled)
    {
        // Alpha-blend is only legal in transparent pipelines; enforce sane combos.
        if (d.blend.colorOp != BlendOp::Add) return fail("only BlendOp::Add supported for color in DZ pipeline");
    }
    if (d.depthBias && d.depthBiasConst == 0.0f && d.depthBiasSlope == 0.0f)
        return fail("depthBias enabled with zero biases is meaningless");
    return true;
}

bool ValidateRenderPassDesc(const RenderPassDesc& d, std::string* err)
{
    auto fail = [&](const char* msg) { if (err) *err = msg; return false; };
    if (d.colorCount == 0 || d.colorCount > 2) return fail("colorCount must be 1 or 2");
    for (std::uint8_t i = 0; i < d.colorCount; ++i)
        if (d.colors[i].texture == kInvalidTexture) return fail("color attachment texture invalid");
    if (d.hasDepth && d.depth.texture == kInvalidTexture) return fail("depth attachment texture invalid");
    return true;
}

// ---------------------------------------------------------------------------
// NullRenderDevice
// ---------------------------------------------------------------------------
DeviceInfo NullRenderDevice::QueryDeviceInfo() const
{
    DeviceInfo info;
    info.backend           = RenderBackend::Null;
    info.deviceName        = "NullRenderDevice (headless CPU reference)";
    info.apiVersion        = "n/a";
    info.vramBytesBudget   = 0;
    info.maxTexture2D      = 16384;
    info.maxSamples        = 8;
    info.supportsAstc      = true;
    info.supportsIndirectDraw     = true;   // logically supported; simply not executed
    info.supportsTileMemoryless   = true;
    return info;
}

TextureHandle NullRenderDevice::CreateTexture(const TextureDesc& desc, const void* pixels, std::size_t pixelBytes)
{
    std::string err;
    if (!ValidateTextureDesc(desc, &err)) return kInvalidTexture;
    (void)pixels; (void)pixelBytes;
    ++stats_.texturesCreated;
    return nextTexture_++;
}

void NullRenderDevice::DestroyTexture(TextureHandle handle)
{
    if (handle != kInvalidTexture) ++stats_.texturesDestroyed;
}

MeshHandle NullRenderDevice::CreateMesh(const MeshDesc& desc, const void* vertexData, std::size_t vertexBytes,
                                        const void* indexData, std::size_t indexBytes)
{
    std::string err;
    if (!ValidateMeshDesc(desc, &err)) return kInvalidMesh;
    if (vertexData == nullptr || indexData == nullptr) return kInvalidMesh;
    const std::size_t needV = static_cast<std::size_t>(desc.vertexStride) * desc.vertexCount;
    if (vertexBytes < needV) return kInvalidMesh;
    if (desc.indexed && indexBytes < static_cast<std::size_t>(desc.indexCount) * sizeof(std::uint32_t)) return kInvalidMesh;
    ++stats_.meshesCreated;
    return nextMesh_++;
}

void NullRenderDevice::DestroyMesh(MeshHandle) {}

PipelineHandle NullRenderDevice::CreatePipeline(const PipelineDesc& desc)
{
    std::string err;
    if (!ValidatePipelineDesc(desc, &err)) return kInvalidPipeline;
    ++stats_.pipelinesCreated;
    return nextPipeline_++;
}

void NullRenderDevice::DestroyPipeline(PipelineHandle) {}

void NullRenderDevice::BeginFrame() { inFrame_ = true; }
void NullRenderDevice::EndFrame()   { if (inFrame_) ++stats_.frames; inFrame_ = false; inPass_ = false; }

void NullRenderDevice::BeginRenderPass(const RenderPassDesc& desc)
{
    std::string err;
    if (!ValidateRenderPassDesc(desc, &err)) return;
    if (!inFrame_) return;
    inPass_ = true;
    ++stats_.renderPasses;
}

void NullRenderDevice::EndRenderPass() { inPass_ = false; }

void NullRenderDevice::SetViewport(const Viewport&) {}
void NullRenderDevice::SetScissor(const ScissorRect&) {}
void NullRenderDevice::SetPipeline(PipelineHandle handle) { boundPipeline_ = handle; }
void NullRenderDevice::SetTexture(std::uint8_t slot, TextureHandle handle) { if (slot < 16) boundTextures_[slot] = handle; }

void NullRenderDevice::SetMeshAndDrawIndexed(MeshHandle mesh, std::uint32_t, std::uint32_t indexCount, std::uint32_t instanceCount)
{
    if (!inFrame_ || !inPass_) return;             // drop draws outside a pass (defensive)
    if (mesh == kInvalidMesh || boundPipeline_ == kInvalidPipeline) return;
    ++stats_.drawCalls;
    stats_.instancesDrawn += instanceCount ? instanceCount : 1;
    stats_.lastIndexCount  = indexCount;
}

} // namespace ElBahdja::Render
