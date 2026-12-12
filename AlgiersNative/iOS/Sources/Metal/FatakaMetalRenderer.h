#pragma once
// ============================================================================
// El Bahdja — FatakaMetalRenderer.h
// Metal (MSL) backend for ElBahdja::Render::IRenderDevice — Phase S2b.
//
// NOT wired into NativeEngine yet (that is S2c). iOS/macOS only. This class is
// the executable, GPU-bound counterpart of NullRenderDevice: same handles,
// same validators, same pass semantics, real TBDR Metal underneath.
//
// Backend extension beyond the frozen contract (documented, additive-only):
//   - BeginRenderPass with colorCount == 0 builds a depth-only pass
//     (shadow cascades). The contract validator requires 1-2 color attachments;
//     this backend accepts 0 for that one case. Everything else is validated
//     exactly as the Null backend validates it.
//   - SetLBSWeights(mesh, bytes) attaches real skinning weights; without it a
//     device-wide zeroed dummy buffer (joints=0, weights=1,0,0,0) is bound, so
//     rigid meshes are always safe under the LBS vertex path.
//
// Matrices are column-major, MSL float4x4 convention (see FatakaMetalUniforms.h).
// Draw uniforms via SetFrameUniforms/SetDrawUniforms are copied synchronously
// (setVertexBytes under the hood) — safe to call every draw.
// ============================================================================
#include "RenderDevice.h"
#include "FatakaMetalUniforms.h"
#include <memory>
#include <cstdint>
#include <string>

namespace ElBahdja::Render
{

class MetalRenderer;

std::unique_ptr<MetalRenderer> CreateMetalRenderer();

// Attach the CAMetalLayer* (pass as void*) the renderer presents into.
// Required before the first BeginFrame(). Returns false on Metal device failure.
bool MetalRendererAttachLayer(MetalRenderer& renderer, void* caMetalLayer);

// Returns a frame-scoped TextureHandle that wraps the CURRENT drawable's texture.
// MUST be called after BeginFrame() each frame (the drawable is re-acquired per
// frame). Use it as the color attachment of the final (resolve) render pass —
// MSAA then resolves straight into the drawable (TBDR tile-memory path).
// The handle is invalid after EndFrame(). kInvalidTexture on failure.
TextureHandle MetalRendererAttachDrawable(MetalRenderer& renderer);
void MetalRendererSetDrawableSize(MetalRenderer& renderer, std::uint32_t width, std::uint32_t height);

// Per-frame / per-draw uniforms (copied; safe to reuse storage immediately).
void MetalRendererSetFrameUniforms(MetalRenderer& renderer, const Metal::FatakaFrameUniforms& u);
void MetalRendererSetDrawUniforms(MetalRenderer& renderer, const Metal::FatakaDrawUniforms& u);
void MetalRendererSetSkyUniforms(MetalRenderer& renderer, const Metal::FatakaSkyUniforms& u);
void MetalRendererSetParticleUniforms(MetalRenderer& renderer, const Metal::FatakaParticleUniforms& u);

// Attach skinning weights (32 bytes per vertex, see FatakaLbsWeight) to a mesh.
// Must be called before first draw of that mesh if it is LBS/wheel skinned.
bool MetalRendererSetLBSWeights(MetalRenderer& renderer, MeshHandle mesh, const void* data, std::size_t bytes);

// Last internal error string (Metal failures are logged here, never crash).
const std::string& MetalRendererLastError(const MetalRenderer& renderer);

class MetalRenderer final : public IRenderDevice
{
    friend bool MetalRendererAttachLayer(MetalRenderer&, void*);
    friend void MetalRendererSetDrawableSize(MetalRenderer&, std::uint32_t, std::uint32_t);
    friend void MetalRendererSetFrameUniforms(MetalRenderer&, const Metal::FatakaFrameUniforms&);
    friend void MetalRendererSetDrawUniforms(MetalRenderer&, const Metal::FatakaDrawUniforms&);
    friend void MetalRendererSetSkyUniforms(MetalRenderer&, const Metal::FatakaSkyUniforms&);
    friend void MetalRendererSetParticleUniforms(MetalRenderer&, const Metal::FatakaParticleUniforms&);
    friend bool MetalRendererSetLBSWeights(MetalRenderer&, MeshHandle, const void*, std::size_t);
    friend const std::string& MetalRendererLastError(const MetalRenderer&);

public:
    MetalRenderer();
    ~MetalRenderer() override;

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

    // Frame-scoped wrapper around the current drawable's texture; call after
    // BeginFrame(). Backs the free helper MetalRendererAttachDrawable().
    TextureHandle AttachDrawable();

    // iOS/macOS only — do not call cross-platform code paths on this class.
    void* NativeDevice() const;  // id<MTLDevice>

private:
    struct Impl;
    Impl* impl_;
};

} // namespace ElBahdja::Render
