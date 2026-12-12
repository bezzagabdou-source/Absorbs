// El Bahdja — RenderDevice contract unit tests (headless, CPU-only)
#include "RenderDevice.h"
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using namespace ElBahdja::Render;

namespace
{
int gPassed = 0, gFailed = 0;
void Check(bool cond, const std::string& label)
{
    if (cond) { ++gPassed; std::cout << "  [PASS] " << label << "\n"; }
    else      { ++gFailed; std::cerr << "  [FAIL] " << label << "\n"; }
}
} // namespace

int main()
{
    std::cout << "=== El Bahdja RenderDevice Contract Suite ===\n\n";

    // --- Texture validation ---
    {
        TextureDesc d;
        d.width = d.height = 4;
        std::string err;
        Check(ValidateTextureDesc(d, &err), "minimal RGBA8 4x4 texture validates");

        d.format = PixelFormat::ASTC_4x4_sRGB; d.width = 128; d.height = 128;
        Check(ValidateTextureDesc(d, &err), "ASTC 4x4 128x128 validates");
        d.width = 130;
        Check(!ValidateTextureDesc(d, &err), "ASTC rejects non-multiple-of-4 width");
        d.width = 128; d.mipLevels = 12;
        Check(!ValidateTextureDesc(d, &err), "ASTC rejects 12 mips on 128px map");

        d = TextureDesc{}; d.kind = TextureKind::TexCube; d.depth = 3;
        Check(!ValidateTextureDesc(d, &err), "cubemap rejects depth 3");
        d.depth = 6;
        Check(ValidateTextureDesc(d, &err), "cubemap 6 faces validates");

        d = TextureDesc{}; d.format = PixelFormat::Depth32Float; d.usage = static_cast<std::uint32_t>(TextureUsage::ShaderRead);
        Check(!ValidateTextureDesc(d, &err), "depth format requires DepthTarget/RenderTarget");
        d.usage = static_cast<std::uint32_t>(TextureUsage::DepthTarget);
        Check(ValidateTextureDesc(d, &err), "depth format with DepthTarget validates");

        d = TextureDesc{}; d.anisotropy = 3;
        Check(!ValidateTextureDesc(d, &err), "anisotropy 3 rejected");
    }

    // --- Mesh validation ---
    {
        MeshDesc m; m.vertexCount = 24; m.indexCount = 36; m.vertexStride = 32;
        std::string err;
        Check(ValidateMeshDesc(m, &err), "canonical pos+normal+uv mesh validates");
        m.vertexStride = 30;
        Check(!ValidateMeshDesc(m, &err), "unaligned vertexStride rejected");
        m.vertexStride = 32; m.indexCount = 0;
        Check(!ValidateMeshDesc(m, &err), "indexed mesh with zero indices rejected");
    }

    // --- Pipeline validation ---
    {
        PipelineDesc p; p.vertexShader = "fataka_pbr"; p.fragmentShader = "fataka_pbr";
        std::string err;
        Check(ValidatePipelineDesc(p, &err), "default FATAKA pipeline validates");
        p.msaaSamples = 3;
        Check(!ValidatePipelineDesc(p, &err), "msaaSamples 3 rejected");
        p.msaaSamples = 4; p.vertexShader.clear();
        Check(!ValidatePipelineDesc(p, &err), "empty shader name rejected");
        p.vertexShader = "fataka_pbr"; p.depthFormat = PixelFormat::RGBA8Unorm;
        Check(!ValidatePipelineDesc(p, &err), "non-depth depthFormat rejected");
    }

    // --- Render pass validation ---
    {
        RenderPassDesc pass;
        std::string err;
        Check(!ValidateRenderPassDesc(pass, &err), "pass with invalid color texture rejected");
        NullRenderDevice nulldev;
        TextureDesc td; td.usage = static_cast<std::uint32_t>(TextureUsage::RenderTarget); td.width = td.height = 16;
        pass.colors[0].texture = nulldev.CreateTexture(td, nullptr, 0);
        pass.hasDepth = false;
        Check(ValidateRenderPassDesc(pass, &err), "single-attachment HDR scene pass validates");
    }

    // --- NullRenderDevice end-to-end frame ---
    {
        NullRenderDevice dev;
        const DeviceInfo info = dev.QueryDeviceInfo();
        Check(info.backend == RenderBackend::Null, "NullRenderDevice reports Null backend");
        Check(info.maxSamples >= 4, "MSAA 4X advertised");

        TextureDesc td; td.width = td.height = 64; td.usage = static_cast<std::uint32_t>(TextureUsage::RenderTarget);
        TextureHandle color = dev.CreateTexture(td, nullptr, 0);
        Check(color != kInvalidTexture, "render target created");

        MeshDesc md; md.vertexCount = 3; md.indexCount = 3; md.vertexStride = 32;
        std::vector<unsigned char> vbuf(3 * 32, 0);
        const std::uint32_t ibuf[3] = {0, 1, 2};
        MeshHandle mesh = dev.CreateMesh(md, vbuf.data(), vbuf.size(), ibuf, sizeof(ibuf));
        Check(mesh != kInvalidMesh, "triangle mesh created");

        // Undersized index buffer must be refused (no OOB GPU read possible)
        MeshHandle bad = dev.CreateMesh(md, vbuf.data(), vbuf.size(), ibuf, 4);
        Check(bad == kInvalidMesh, "undersized index buffer refused");

        PipelineDesc p; p.vertexShader = "fataka_pbr"; p.fragmentShader = "fataka_pbr";
        PipelineHandle pipe = dev.CreatePipeline(p);
        Check(pipe != kInvalidPipeline, "FATAKA PBR pipeline created");

        RenderPassDesc pass; pass.colors[0].texture = color; pass.hasDepth = false;
        dev.BeginFrame();
        dev.BeginRenderPass(pass);
        dev.SetViewport({0, 0, 1280, 720, 0, 1});
        dev.SetPipeline(pipe);
        dev.SetTexture(0, color);
        dev.SetMeshAndDrawIndexed(mesh, 0, 3, 1);
        dev.EndRenderPass();
        dev.EndFrame();

        const auto& s = dev.GetStats();
        Check(s.frames == 1 && s.renderPasses == 1 && s.drawCalls == 1 && s.instancesDrawn == 1,
              "null device records exactly one frame/pass/draw/instance");
        Check(s.texturesCreated == 1, "one texture creation counted on this device");

        // Draws outside a pass are dropped (defensive against engine misuse)
        dev.BeginFrame();
        dev.SetPipeline(pipe);
        dev.SetMeshAndDrawIndexed(mesh, 0, 3, 1);
        dev.EndFrame();
        Check(dev.GetStats().drawCalls == 1, "draw outside render pass dropped");

        dev.DestroyPipeline(pipe);
        dev.DestroyMesh(mesh);
        dev.DestroyTexture(color);
        Check(dev.GetStats().texturesDestroyed == 1, "texture destroy counted");
    }

    std::cout << "\n==============================================================\n";
    std::cout << "TOTAL: " << gPassed << " PASSED, " << gFailed << " FAILED\n";
    std::cout << "==============================================================\n";
    return gFailed == 0 ? 0 : 1;
}
