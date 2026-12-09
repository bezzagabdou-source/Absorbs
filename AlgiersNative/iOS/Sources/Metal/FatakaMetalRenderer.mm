// El Bahdja — FatakaMetalRenderer.mm
// Metal (MSL) backend for ElBahdja::Render::IRenderDevice — Phase S2b.
// iOS/macOS only; see FatakaMetalRenderer.h for scope & the colorCount==0
// extension.
#include "FatakaMetalRenderer.h"

#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>

#include <cmath>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace ElBahdja::Render {

static MTLPixelFormat ToMtlFormat(PixelFormat f) {
  switch (f) {
  case PixelFormat::RGBA8Unorm:
    return MTLPixelFormatRGBA8Unorm;
  case PixelFormat::RGBA8Unorm_sRGB:
    return MTLPixelFormatRGBA8Unorm_sRGB;
  case PixelFormat::BGRA8Unorm:
    return MTLPixelFormatBGRA8Unorm;
  case PixelFormat::BGRA8Unorm_sRGB:
    return MTLPixelFormatBGRA8Unorm_sRGB;
  case PixelFormat::RGBA16Float:
    return MTLPixelFormatRGBA16Float;
  case PixelFormat::R11G11B10Float:
    return MTLPixelFormatRG11B10Float;
  case PixelFormat::Depth32Float:
    return MTLPixelFormatDepth32Float;
  case PixelFormat::Depth24Unorm_Stencil8:
    // iOS has no 24-bit depth+stencil format — 32F_Stencil8 is the iOS
    // counterpart.
    return MTLPixelFormatDepth32Float_Stencil8;
  case PixelFormat::ASTC_4x4_Unorm:
    return MTLPixelFormatASTC_4x4_LDR;
  case PixelFormat::ASTC_4x4_sRGB:
    return MTLPixelFormatASTC_4x4_sRGB;
  case PixelFormat::ASTC_6x6_Unorm:
    return MTLPixelFormatASTC_6x6_LDR;
  case PixelFormat::ASTC_6x6_sRGB:
    return MTLPixelFormatASTC_6x6_sRGB;
  case PixelFormat::ASTC_8x8_Unorm:
    return MTLPixelFormatASTC_8x8_LDR;
  case PixelFormat::ASTC_8x8_sRGB:
    return MTLPixelFormatASTC_8x8_sRGB;
  }
  return MTLPixelFormatInvalid;
}

static void AstcBlock(PixelFormat f, std::uint32_t &bw, std::uint32_t &bh) {
  if (f == PixelFormat::ASTC_4x4_Unorm || f == PixelFormat::ASTC_4x4_sRGB) {
    bw = 4;
    bh = 4;
    return;
  }
  if (f == PixelFormat::ASTC_6x6_Unorm || f == PixelFormat::ASTC_6x6_sRGB) {
    bw = 6;
    bh = 6;
    return;
  }
  bw = 8;
  bh = 8; // 8x8
}

static bool IsAstcLd(PixelFormat f, std::uint32_t &bw, std::uint32_t &bh,
                     std::uint32_t &bytesPerBlock) {
  if (!IsAstcFormat(f))
    return false;
  AstcBlock(f, bw, bh);
  bytesPerBlock = 16; // all ASTC LDR blocks are 128 bits
  return true;
}

static std::uint32_t FormatBlockBytes(PixelFormat f) {
  switch (f) {
  case PixelFormat::RGBA8Unorm:
  case PixelFormat::RGBA8Unorm_sRGB:
  case PixelFormat::BGRA8Unorm:
  case PixelFormat::BGRA8Unorm_sRGB:
    return 4;
  case PixelFormat::RGBA16Float:
    return 8;
  case PixelFormat::R11G11B10Float:
    return 4;
  case PixelFormat::Depth32Float:
    return 4;
  case PixelFormat::Depth24Unorm_Stencil8:
    return 4;
  default:
    break;
  }
  std::uint32_t bw = 4, bh = 4, bpp = 16;
  if (IsAstcLd(f, bw, bh, bpp))
    return bpp;
  return 4;
}

static std::uint32_t DepthCompare(CompareOp op) {
  switch (op) {
  case CompareOp::Never:
    return MTLCompareFunctionNever;
  case CompareOp::Less:
    return MTLCompareFunctionLess;
  case CompareOp::LessEqual:
    return MTLCompareFunctionLessEqual;
  case CompareOp::Equal:
    return MTLCompareFunctionEqual;
  case CompareOp::GreaterEqual:
    return MTLCompareFunctionGreaterEqual;
  case CompareOp::Greater:
    return MTLCompareFunctionGreater;
  case CompareOp::Always:
    return MTLCompareFunctionAlways;
  }
  return MTLCompareFunctionLessEqual;
}

static MTLBlendFactor ToMtlBlendFactor(BlendFactor f) {
  switch (f) {
  case BlendFactor::Zero:
    return MTLBlendFactorZero;
  case BlendFactor::One:
    return MTLBlendFactorOne;
  case BlendFactor::SrcAlpha:
    return MTLBlendFactorSourceAlpha;
  case BlendFactor::OneMinusSrcAlpha:
    return MTLBlendFactorOneMinusSourceAlpha;
  case BlendFactor::DstAlpha:
    return MTLBlendFactorDestinationAlpha;
  case BlendFactor::OneMinusDstAlpha:
    return MTLBlendFactorOneMinusDestinationAlpha;
  }
  return MTLBlendFactorOne;
}

static MTLBlendOperation ToMtlBlendOp(BlendOp op) {
  switch (op) {
  case BlendOp::Add:
    return MTLBlendOperationAdd;
  case BlendOp::Subtract:
    return MTLBlendOperationSubtract;
  case BlendOp::Min:
    return MTLBlendOperationMin;
  case BlendOp::Max:
    return MTLBlendOperationMax;
  }
  return MTLBlendOperationAdd;
}

struct MetalRenderer::Impl {
  id<MTLDevice> device = nil;
  id<MTLCommandQueue> queue = nil;
  id<MTLLibrary> library = nil;
  id<MTLSamplerState> linearSampler = nil;
  id<MTLSamplerState> shadowSampler = nil;

  CAMetalLayer *__unsafe_unretained layer = nil; // weak; view owns it
  id<CAMetalDrawable> drawable = nil;
  id<MTLCommandBuffer> cmd = nil;
  id<MTLRenderCommandEncoder> enc = nil;

  struct TextureRecord {
    id<MTLTexture> tex = nil;
    TextureDesc desc;
  };
  struct MeshRecord {
    id<MTLBuffer> vb = nil;
    id<MTLBuffer> ib = nil;
    id<MTLBuffer> lbs = nil; // nil → dummy bound
    std::uint32_t vertexCount = 0;
    std::uint32_t indexCount = 0;
    std::uint32_t vertexStride = 0;
    bool indexed = true;
  };
  struct PipelineRecord {
    id<MTLRenderPipelineState> pso = nil;
    id<MTLDepthStencilState> depthStencil = nil;
    std::uint32_t sampleCount = 4;
    Topology topology = Topology::Triangles;
    CullMode cull = CullMode::Back;
    bool depthBias = false;
    float depthBiasConst = 0.0f;
    float depthBiasSlope = 0.0f;
  };

  std::unordered_map<TextureHandle, TextureRecord> textures;
  std::unordered_map<MeshHandle, MeshRecord> meshes;
  std::unordered_map<PipelineHandle, PipelineRecord> pipelines;

  // Single-entry transient MSAA attachments (depth + up to 2 color), keyed by
  // shape.
  id<MTLTexture> msaaColor[2] = {nil, nil};
  std::uint32_t msaaColorW[2] = {0, 0}, msaaColorH[2] = {0, 0};
  MTLPixelFormat msaaColorFmt[2] = {MTLPixelFormatInvalid,
                                    MTLPixelFormatInvalid};
  id<MTLTexture> msaaDepth = nil;
  std::uint32_t msaaDepthW = 0, msaaDepthH = 0;
  MTLPixelFormat msaaDepthFmt = MTLPixelFormatInvalid;
  std::uint32_t msaaSamples = 0;

  PipelineHandle boundPipeline = kInvalidPipeline;
  TextureHandle boundTextures[16] = {};

  Viewport viewport = {0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
  ScissorRect scissor = {0, 0, 1, 1};

  // Zero-initialized uniform blocks — safe defaults (matte, no maps, kind 0).
  Metal::FatakaFrameUniforms frameUniforms{};
  Metal::FatakaDrawUniforms drawUniforms{};
  Metal::FatakaSkyUniforms skyUniforms{};
  Metal::FatakaParticleUniforms particleUniforms{};
  bool frameUniformsSet = false;
  bool drawUniformsSet = false;

  // Device-wide zeroed LBS weights: joints=0, weights=(1,0,0,0) — identity
  // pose.
  id<MTLBuffer> dummyLBS = nil;
  std::uint32_t dummyLBSVertices = 65536;

  std::uint64_t nextTexture = 1, nextMesh = 1, nextPipeline = 1;
  std::uint64_t drawableTextureHandle =
      kInvalidTexture; // stable per-frame wrapper for drawable.texture
  std::uint64_t frames = 0, renderPasses = 0, drawCalls = 0, instancesDrawn = 0;
  bool inFrame = false;
  bool inPass = false;
  std::string lastError;

  void setError(const char *msg) { lastError = msg ? msg : ""; }
  void setErrorStr(const std::string &msg) { lastError = msg; }

  void ensureDummyLBS(std::uint32_t minVertices = 65536) {
    if (dummyLBS && dummyLBSVertices >= minVertices)
      return;
    std::uint32_t verts = 65536;
    while (verts < minVertices)
      verts *= 2;
    dummyLBS = nil; // release old
    const std::size_t bytes =
        static_cast<std::size_t>(verts) * sizeof(Metal::FatakaLbsWeight);
    dummyLBSVertices = verts;
    dummyLBS = [device newBufferWithLength:bytes
                                   options:MTLResourceStorageModeShared];
    if (!dummyLBS) {
      setError("Failed to allocate device dummy LBS buffer");
      return;
    }
    Metal::FatakaLbsWeight *w =
        static_cast<Metal::FatakaLbsWeight *>(dummyLBS.contents);
    for (std::uint32_t i = 0; i < dummyLBSVertices; ++i) {
      w[i].joints[0] = 0.0f;
      w[i].joints[1] = 0.0f;
      w[i].joints[2] = 0.0f;
      w[i].joints[3] = 0.0f;
      w[i].weights[0] = 1.0f;
      w[i].weights[1] = 0.0f;
      w[i].weights[2] = 0.0f;
      w[i].weights[3] = 0.0f;
    }
  }

  id<MTLTexture> ensureMsaaColor(std::uint32_t idx, MTLPixelFormat fmt,
                                 std::uint32_t w, std::uint32_t h,
                                 std::uint32_t samples) {
    if (msaaColor[idx] && msaaColorW[idx] == w && msaaColorH[idx] == h &&
        msaaColorFmt[idx] == fmt && msaaSamples == samples)
      return msaaColor[idx];
    MTLTextureDescriptor *d =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt
                                                           width:w
                                                          height:h
                                                       mipmapped:NO];
    d.textureType = MTLTextureType2DMultisample;
    d.sampleCount = samples;
    d.usage = MTLTextureUsageRenderTarget;
    d.storageMode = MTLStorageModePrivate;
    msaaColor[idx] = [device newTextureWithDescriptor:d];
    msaaColorW[idx] = w;
    msaaColorH[idx] = h;
    msaaColorFmt[idx] = fmt;
    msaaSamples = samples;
    return msaaColor[idx];
  }

  id<MTLTexture> ensureMsaaDepth(MTLPixelFormat fmt, std::uint32_t w,
                                 std::uint32_t h, std::uint32_t samples) {
    if (msaaDepth && msaaDepthW == w && msaaDepthH == h &&
        msaaDepthFmt == fmt && msaaSamples == samples)
      return msaaDepth;
    MTLTextureDescriptor *d =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt
                                                           width:w
                                                          height:h
                                                       mipmapped:NO];
    d.textureType = MTLTextureType2DMultisample;
    d.sampleCount = samples;
    d.usage = MTLTextureUsageRenderTarget;
    d.storageMode = MTLStorageModePrivate;
    msaaDepth = [device newTextureWithDescriptor:d];
    msaaDepthW = w;
    msaaDepthH = h;
    msaaDepthFmt = fmt;
    msaaSamples = samples;
    return msaaDepth;
  }

  void applyViewportScissor() {
    if (!enc)
      return;
    MTLViewport v;
    v.originX = viewport.x;
    v.originY = viewport.y;
    v.width = viewport.width;
    v.height = viewport.height;
    v.znear = viewport.minDepth;
    v.zfar = viewport.maxDepth;
    [enc setViewport:v];
    MTLScissorRect r;
    r.x = scissor.x;
    r.y = scissor.y;
    r.width = scissor.width;
    r.height = scissor.height;
    [enc setScissorRect:r];
  }
};

} // namespace ElBahdja::Render
namespace ElBahdja::Render {

MetalRenderer::MetalRenderer() : impl_(new Impl()) {
  @autoreleasepool {
    impl_->device = MTLCreateSystemDefaultDevice();
    if (!impl_->device) {
      impl_->setError("MTLCreateSystemDefaultDevice returned nil");
      return;
    }
    impl_->queue = [impl_->device newCommandQueue];
    if (!impl_->queue) {
      impl_->setError("Failed to create command queue");
      return;
    }
    impl_->library = [impl_->device newDefaultLibrary];
    if (!impl_->library) {
      impl_->setError("newDefaultLibrary returned nil (Metal shader not "
                      "compiled into bundle?)");
    }

    MTLSamplerDescriptor *lin = [[MTLSamplerDescriptor alloc] init];
    lin.minFilter = MTLSamplerMinMagFilterLinear;
    lin.magFilter = MTLSamplerMinMagFilterLinear;
    lin.mipFilter = MTLSamplerMipFilterLinear;
    lin.sAddressMode = MTLSamplerAddressModeRepeat;
    lin.tAddressMode = MTLSamplerAddressModeRepeat;
    lin.rAddressMode = MTLSamplerAddressModeRepeat;
    lin.maxAnisotropy = 8;
    impl_->linearSampler = [impl_->device newSamplerStateWithDescriptor:lin];

    MTLSamplerDescriptor *shr = [[MTLSamplerDescriptor alloc] init];
    shr.minFilter = MTLSamplerMinMagFilterLinear;
    shr.magFilter = MTLSamplerMinMagFilterLinear;
    shr.mipFilter = MTLSamplerMipFilterNotMipmapped;
    shr.sAddressMode = MTLSamplerAddressModeClampToEdge;
    shr.tAddressMode = MTLSamplerAddressModeClampToEdge;
    shr.rAddressMode = MTLSamplerAddressModeClampToEdge;
    shr.compareFunction =
        MTLCompareFunctionLessEqual; // matches GLES GL_LEQUAL shadow test
    impl_->shadowSampler = [impl_->device newSamplerStateWithDescriptor:shr];

    impl_->ensureDummyLBS();
  }
}

MetalRenderer::~MetalRenderer() {
  delete impl_;
  impl_ = nullptr;
}

void *MetalRenderer::NativeDevice() const {
  return (__bridge void *)impl_->device;
}

std::unique_ptr<MetalRenderer> CreateMetalRenderer() {
  return std::unique_ptr<MetalRenderer>(new MetalRenderer());
}

bool MetalRendererAttachLayer(MetalRenderer &renderer, void *caMetalLayer) {
  if (!caMetalLayer || !renderer.impl_->device)
    return false;
  CAMetalLayer *layer = (__bridge CAMetalLayer *)caMetalLayer;
  layer.device = renderer.impl_->device;
  layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
  layer.framebufferOnly = NO; // allow future drawable sampling/export
  layer.opaque = YES;
  renderer.impl_->layer = layer;
  renderer.impl_->setError(nullptr);
  return true;
}

TextureHandle MetalRenderer::AttachDrawable() {
  auto *impl = impl_;
  if (!impl->inFrame || !impl->drawable) {
    impl->setError("AttachDrawable: no active frame (call after BeginFrame)");
    return kInvalidTexture;
  }
  id<MTLTexture> dtex = impl->drawable.texture;
  if (impl->drawableTextureHandle == kInvalidTexture)
    impl->drawableTextureHandle = impl->nextTexture++;
  Impl::TextureRecord rec;
  rec.tex = dtex;
  rec.desc.format = PixelFormat::BGRA8Unorm; // layer.pixelFormat
  rec.desc.width = static_cast<std::uint32_t>(dtex.width);
  rec.desc.height = static_cast<std::uint32_t>(dtex.height);
  rec.desc.mipLevels = 1;
  rec.desc.usage = static_cast<std::uint32_t>(TextureUsage::RenderTarget) |
                   static_cast<std::uint32_t>(TextureUsage::ShaderRead);
  rec.desc.debugName = "drawable";
  impl->textures[impl->drawableTextureHandle] = rec;
  return impl->drawableTextureHandle;
}

TextureHandle MetalRendererAttachDrawable(MetalRenderer &renderer) {
  return renderer.AttachDrawable();
}

void MetalRendererSetDrawableSize(MetalRenderer &renderer, std::uint32_t width,
                                  std::uint32_t height) {
  auto *impl = renderer.impl_;
  if (impl->layer)
    impl->layer.drawableSize = CGSizeMake(width, height);
}

void MetalRendererSetFrameUniforms(MetalRenderer &renderer,
                                   const Metal::FatakaFrameUniforms &u) {
  renderer.impl_->frameUniforms = u;
  renderer.impl_->frameUniformsSet = true;
}

void MetalRendererSetDrawUniforms(MetalRenderer &renderer,
                                  const Metal::FatakaDrawUniforms &u) {
  renderer.impl_->drawUniforms = u;
  renderer.impl_->drawUniformsSet = true;
}

void MetalRendererSetSkyUniforms(MetalRenderer &renderer,
                                 const Metal::FatakaSkyUniforms &u) {
  renderer.impl_->skyUniforms = u;
}

void MetalRendererSetParticleUniforms(MetalRenderer &renderer,
                                      const Metal::FatakaParticleUniforms &u) {
  renderer.impl_->particleUniforms = u;
}

bool MetalRendererSetLBSWeights(MetalRenderer &renderer, MeshHandle mesh,
                                const void *data, std::size_t bytes) {
  auto *impl = renderer.impl_;
  auto it = impl->meshes.find(mesh);
  if (it == impl->meshes.end() || !data || bytes == 0)
    return false;
  const std::size_t need = static_cast<std::size_t>(it->second.vertexCount) *
                           sizeof(Metal::FatakaLbsWeight);
  if (bytes < need) {
    impl->setError("SetLBSWeights: byte count smaller than vertexCount*32");
    return false;
  }
  it->second.lbs =
      [impl->device newBufferWithBytes:data
                                length:need
                               options:MTLResourceStorageModeShared];
  return it->second.lbs != nil;
}

const std::string &MetalRendererLastError(const MetalRenderer &renderer) {
  static const std::string kEmpty;
  return renderer.impl_ ? renderer.impl_->lastError : kEmpty;
}

DeviceInfo MetalRenderer::QueryDeviceInfo() const {
  DeviceInfo info;
  info.backend = RenderBackend::Metal;
  @autoreleasepool {
    if (impl_->device) {
      info.deviceName = std::string([impl_->device.name UTF8String]);
      info.supportsIndirectDraw =
          [impl_->device supportsFamily:MTLGPUFamilyApple7] ? true : false;
    } else {
      info.deviceName = "Metal device unavailable";
    }
  }
  info.apiVersion = "Metal 3";
  info.vramBytesBudget = 0;
  info.maxTexture2D = 16384;
  info.maxSamples = 4;
  info.supportsAstc = true;           // all A8+ iOS GPUs
  info.supportsTileMemoryless = true; // Apple TBDR
  return info;
}

TextureHandle MetalRenderer::CreateTexture(const TextureDesc &desc,
                                           const void *pixels,
                                           std::size_t pixelBytes) {
  std::string err;
  if (!ValidateTextureDesc(desc, &err)) {
    impl_->setErrorStr("CreateTexture: " + err);
    return kInvalidTexture;
  }

  MTLPixelFormat fmt = ToMtlFormat(desc.format);
  if (fmt == MTLPixelFormatInvalid) {
    impl_->setError("CreateTexture: unsupported format");
    return kInvalidTexture;
  }

  const bool isAstc = IsAstcFormat(desc.format);
  const bool isDepth = IsDepthFormat(desc.format);
  const std::uint32_t blockBytes = FormatBlockBytes(desc.format);
  std::uint32_t bw = 4, bh = 4;
  if (isAstc)
    AstcBlock(desc.format, bw, bh);

  // Bytes for the top mip; mips must be provided by the caller for ASTC (cannot
  // blit). generateMips callers hand us ONLY the base level (glGenerateMipmap
  // parity) — the blit encoder rebuilds the chain from level 0 afterwards.
  const bool genMips = desc.generateMips && !isAstc;
  const std::uint32_t topRowBytes =
      isAstc ? ((desc.width + bw - 1) / bw) * blockBytes
             : desc.width * blockBytes;
  const std::uint64_t sliceCount0 =
      (desc.kind == TextureKind::TexCube) ? 6 : desc.depth;
  if (pixels && pixelBytes > 0 && topRowBytes > 0) {
    if (genMips) {
      const std::uint64_t baseBytes = static_cast<std::uint64_t>(topRowBytes) *
                                      ((desc.height + bh - 1) / bh) *
                                      sliceCount0;
      if (pixelBytes < baseBytes) {
        impl_->setError(
            "CreateTexture: pixelBytes smaller than base mip level");
        return kInvalidTexture;
      }
    } else {
      // Full contiguous chain check (top mip first, level by level).
      std::uint64_t need = 0, wCur = desc.width, hCur = desc.height;
      for (std::uint32_t level = 0; level < desc.mipLevels; ++level) {
        const std::uint64_t rw = ((wCur + bw - 1) / bw) * blockBytes;
        const std::uint64_t rh = (hCur + bh - 1) / bh;
        need += rw * rh * sliceCount0;
        wCur = std::max<std::uint64_t>(1, wCur / 2);
        hCur = std::max<std::uint64_t>(1, hCur / 2);
      }
      if (pixelBytes < need) {
        impl_->setError(
            "CreateTexture: pixelBytes smaller than required for declared mip chain");
        return kInvalidTexture;
      }
    }
  }

  MTLTextureDescriptor *d = nil;
  if (desc.kind == TextureKind::TexCube) {
    d = [MTLTextureDescriptor
        textureCubeDescriptorWithPixelFormat:fmt
                                        size:desc.width
                                   mipmapped:(desc.mipLevels > 1) ? YES : NO];
  } else if (desc.kind == TextureKind::Tex2DArray) {
    d = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:fmt
                                     width:desc.width
                                    height:desc.height
                                 mipmapped:(desc.mipLevels > 1) ? YES : NO];
    d.textureType = MTLTextureType2DArray;
    d.arrayLength = desc.depth;
  } else {
    d = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:fmt
                                     width:desc.width
                                    height:desc.height
                                 mipmapped:(desc.mipLevels > 1) ? YES : NO];
  }
  d.mipmapLevelCount = desc.mipLevels;

  MTLTextureUsage usage = 0;
  if (desc.usage & static_cast<std::uint32_t>(TextureUsage::ShaderRead))
    usage |= MTLTextureUsageShaderRead;
  if (desc.usage & static_cast<std::uint32_t>(TextureUsage::RenderTarget))
    usage |= MTLTextureUsageRenderTarget;
  if (desc.usage & static_cast<std::uint32_t>(TextureUsage::DepthTarget))
    usage |= MTLTextureUsageRenderTarget;
  if (desc.generateMips)
    usage |= (MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead);
  d.usage = usage;
  d.storageMode = MTLStorageModePrivate;
  if (pixels && !isDepth)
    d.storageMode = MTLStorageModeShared; // direct upload; unified memory

  id<MTLTexture> tex = [impl_->device newTextureWithDescriptor:d];
  if (!tex) {
    impl_->setError("CreateTexture: newTextureWithDescriptor returned nil");
    return kInvalidTexture;
  }

  if (pixels && !isDepth) {
    // Walk mips; caller provides contiguous mip data (top first) — or just the
    // base level when generateMips is set (blit pass rebuilds levels 1..N).
    const std::uint8_t *src = static_cast<const std::uint8_t *>(pixels);
    std::uint32_t w = desc.width, h = desc.height,
                  sliceCount =
                      (desc.kind == TextureKind::TexCube) ? 6 : desc.depth;
    const std::uint32_t uploadLevels = genMips ? 1u : desc.mipLevels;
    for (std::uint32_t level = 0; level < uploadLevels; ++level) {
      const std::uint32_t bwCur = isAstc ? bw : 1;
      const std::uint32_t bhCur = isAstc ? bh : 1;
      const std::uint32_t rowBytes = ((w + bwCur - 1) / bwCur) * blockBytes;
      const std::uint32_t rows = (h + bhCur - 1) / bhCur;
      const std::uint32_t bytesPerImage = rowBytes * rows;
      for (std::uint32_t slice = 0; slice < sliceCount; ++slice) {
        if (desc.kind == TextureKind::Tex2D)
          [tex replaceRegion:MTLRegionMake2D(0, 0, w, h)
                 mipmapLevel:level
                   withBytes:src
                 bytesPerRow:rowBytes];
        else
          [tex replaceRegion:MTLRegionMake3D(0, 0, slice, w, h, 1)
                 mipmapLevel:level
                       slice:slice
                   withBytes:src
                 bytesPerRow:rowBytes
               bytesPerImage:bytesPerImage];
        src += bytesPerImage;
      }
      w = std::max(1u, w / 2);
      h = std::max(1u, h / 2);
    }
  }

  if (genMips) {
    // Blit-generate mips for non-ASTC formats only (ASTC mips must be
    // authored). Requires usage ShaderRead|RenderTarget + mipmapLevelCount >= 2
    // (both guaranteed here: callers set generateMips with full mipLevels).
    id<MTLCommandBuffer> blit = [impl_->queue commandBuffer];
    id<MTLBlitCommandEncoder> enc = [blit blitCommandEncoder];
    if (enc) {
      [enc generateMipmapsForTexture:tex];
      [enc endEncoding];
      [blit commit];
    }
  }

  Impl::TextureRecord rec;
  rec.tex = tex;
  rec.desc = desc;
  TextureHandle handle = impl_->nextTexture++;
  impl_->textures.emplace(handle, rec);
  return handle;
}

void MetalRenderer::DestroyTexture(TextureHandle handle) {
  impl_->textures.erase(handle);
  for (std::uint32_t i = 0; i < 16; ++i)
    if (impl_->boundTextures[i] == handle)
      impl_->boundTextures[i] = kInvalidTexture;
}
MeshHandle MetalRenderer::CreateMesh(const MeshDesc &desc,
                                     const void *vertexData,
                                     std::size_t vertexBytes,
                                     const void *indexData,
                                     std::size_t indexBytes) {
  std::string err;
  if (!ValidateMeshDesc(desc, &err)) {
    impl_->setErrorStr("CreateMesh: " + err);
    return kInvalidMesh;
  }
  if (vertexData == nullptr) {
    impl_->setError("CreateMesh: vertexData null");
    return kInvalidMesh;
  }
  const std::size_t needV =
      static_cast<std::size_t>(desc.vertexStride) * desc.vertexCount;
  if (desc.vertexStride != 0 && needV / desc.vertexStride != desc.vertexCount) {
    impl_->setError("CreateMesh: size overflow");
    return kInvalidMesh;
  }
  if (vertexBytes < needV) {
    impl_->setError("CreateMesh: vertexBytes too small");
    return kInvalidMesh;
  }
  if (desc.indexed && indexData == nullptr) {
    impl_->setError("CreateMesh: indexData null");
    return kInvalidMesh;
  }
  if (desc.indexed && indexBytes < static_cast<std::size_t>(desc.indexCount) *
                                       sizeof(std::uint32_t)) {
    impl_->setError("CreateMesh: indexBytes too small");
    return kInvalidMesh;
  }

  Impl::MeshRecord rec;
  rec.vertexCount = desc.vertexCount;
  rec.indexCount = desc.indexCount;
  rec.vertexStride = desc.vertexStride;
  rec.indexed = desc.indexed;
  rec.vb = [impl_->device newBufferWithBytes:vertexData
                                      length:needV
                                     options:MTLResourceStorageModeShared];
  if (!rec.vb) {
    impl_->setError("CreateMesh: vertex buffer allocation failed");
    return kInvalidMesh;
  }
  if (desc.indexed) {
    const std::size_t needI =
        static_cast<std::size_t>(desc.indexCount) * sizeof(std::uint32_t);
    rec.ib = [impl_->device newBufferWithBytes:indexData
                                        length:needI
                                       options:MTLResourceStorageModeShared];
    if (!rec.ib) {
      impl_->setError("CreateMesh: index buffer allocation failed");
      return kInvalidMesh;
    }
  }
  MeshHandle handle = impl_->nextMesh++;
  impl_->meshes.emplace(handle, rec);
  return handle;
}

void MetalRenderer::DestroyMesh(MeshHandle handle) {
  impl_->meshes.erase(handle);
}

PipelineHandle MetalRenderer::CreatePipeline(const PipelineDesc &desc) {
  std::string err;
  if (!ValidatePipelineDesc(desc, &err)) {
    impl_->setErrorStr("CreatePipeline: " + err);
    return kInvalidPipeline;
  }
  if (!impl_->library) {
    impl_->setError("CreatePipeline: Metal library unavailable");
    return kInvalidPipeline;
  }

  // Shader name → MSL function pair. "fataka_pbr" = full PBR; "fataka_shadow" =
  // depth-only.
  std::string vsName, fsName;
  const bool depthOnly = desc.colorFormat0 == PixelFormat::Depth32Float &&
                         desc.debugName.find("shadow") != std::string::npos;
  const bool isSky = desc.vertexShader.find("sky") != std::string::npos ||
                     desc.fragmentShader.find("sky") != std::string::npos;
  const bool isTerrain = desc.vertexShader.find("terrain") != std::string::npos ||
                         desc.fragmentShader.find("terrain") != std::string::npos;
  const bool isWater = desc.vertexShader.find("water") != std::string::npos ||
                       desc.fragmentShader.find("water") != std::string::npos;
  const bool isParticle = desc.vertexShader.find("particle") != std::string::npos ||
                          desc.fragmentShader.find("particle") != std::string::npos;
  if (isSky) {
    vsName = "fataka_sky_vertex";
    fsName = "fataka_sky_fragment";
  } else if (isWater) {
    vsName = "fataka_water_vertex";
    fsName = "fataka_water_fragment";
  } else if (isParticle) {
    vsName = "fataka_particle_vertex";
    fsName = "fataka_particle_fragment";
  } else if (isTerrain) {
    vsName = "fataka_pbr_vertex";
    fsName = "fataka_terrain_fragment";
  } else if (desc.vertexShader.find("shadow") != std::string::npos ||
             desc.fragmentShader.find("shadow") != std::string::npos) {
    vsName = "fataka_pbr_vertex";
    fsName = "fataka_shadow_fragment";
  } else {
    vsName = "fataka_pbr_vertex";
    fsName = "fataka_pbr_fragment";
  }

  id<MTLFunction> vs = [impl_->library newFunctionWithName:@(vsName.c_str())];
  id<MTLFunction> fs = [impl_->library newFunctionWithName:@(fsName.c_str())];
  if (!vs || !fs) {
    impl_->setError(
        "CreatePipeline: shader function not found in Metal library");
    return kInvalidPipeline;
  }

  MTLRenderPipelineDescriptor *pd = [[MTLRenderPipelineDescriptor alloc] init];
  pd.vertexFunction = vs;
  pd.fragmentFunction = fs;
  pd.vertexDescriptor = nil;         // [[vertex_id]] pull — no attribute layout
  pd.sampleCount = desc.msaaSamples; // 1/2/4/8
  pd.depthAttachmentPixelFormat = ToMtlFormat(desc.depthFormat);

  MTLPixelFormat colorFmt = ToMtlFormat(desc.colorFormat0);
  if (!depthOnly && colorFmt != MTLPixelFormatInvalid &&
      !IsDepthFormat(desc.colorFormat0)) {
    MTLRenderPipelineColorAttachmentDescriptor *ca = pd.colorAttachments[0];
    ca.pixelFormat = colorFmt;
    if (desc.blend.enabled) {
      ca.blendingEnabled = YES;
      ca.rgbBlendOperation = ToMtlBlendOp(desc.blend.colorOp);
      ca.alphaBlendOperation = ToMtlBlendOp(desc.blend.alphaOp);
      ca.sourceRGBBlendFactor = ToMtlBlendFactor(desc.blend.srcColor);
      ca.destinationRGBBlendFactor = ToMtlBlendFactor(desc.blend.dstColor);
      ca.sourceAlphaBlendFactor = ToMtlBlendFactor(desc.blend.srcAlpha);
      ca.destinationAlphaBlendFactor = ToMtlBlendFactor(desc.blend.dstAlpha);
    } else {
      ca.blendingEnabled = NO;
    }
  }
  // depthOnly → zero color attachments (depth-only pipeline, e.g. shadow
  // cascades)

  NSError *psoErr = nil;
  id<MTLRenderPipelineState> pso =
      [impl_->device newRenderPipelineStateWithDescriptor:pd error:&psoErr];
  if (!pso) {
    impl_->setErrorStr(
        std::string("CreatePipeline: newRenderPipelineState failed: ") +
        (psoErr ? [[psoErr localizedDescription] UTF8String] : "unknown"));
    return kInvalidPipeline;
  }

  MTLDepthStencilDescriptor *dd = [[MTLDepthStencilDescriptor alloc] init];
  if (desc.depth.enabled) {
    dd.depthCompareFunction =
        static_cast<MTLCompareFunction>(DepthCompare(desc.depth.compare));
    dd.depthWriteEnabled = desc.depth.write ? YES : NO;
  } else {
    dd.depthCompareFunction = MTLCompareFunctionAlways;
    dd.depthWriteEnabled = NO;
  }
  id<MTLDepthStencilState> ds =
      [impl_->device newDepthStencilStateWithDescriptor:dd];

  Impl::PipelineRecord rec;
  rec.pso = pso;
  rec.depthStencil = ds;
  rec.sampleCount = desc.msaaSamples;
  rec.topology = desc.topology;
  rec.cull = desc.cull;
  rec.depthBias = desc.depthBias;
  rec.depthBiasConst = desc.depthBiasConst;
  rec.depthBiasSlope = desc.depthBiasSlope;
  PipelineHandle handle = impl_->nextPipeline++;
  impl_->pipelines.emplace(handle, rec);
  return handle;
}

void MetalRenderer::DestroyPipeline(PipelineHandle handle) {
  if (impl_->boundPipeline == handle)
    impl_->boundPipeline = kInvalidPipeline;
  impl_->pipelines.erase(handle);
}

void MetalRenderer::BeginFrame() {
  auto *impl = impl_;
  impl->inFrame = false;
  impl->inPass = false;
  if (!impl->layer) {
    impl->setError("BeginFrame: CAMetalLayer not attached");
    return;
  }
  if (!impl->device || !impl->queue) {
    impl->setError("BeginFrame: Metal device/queue unavailable");
    return;
  }
  @autoreleasepool {
    impl->drawable = [impl->layer nextDrawable];
    if (!impl->drawable) {
      impl->setError("BeginFrame: nextDrawable returned nil");
      return;
    }
    impl->cmd = [impl->queue commandBuffer];
    if (!impl->cmd) {
      impl->drawable = nil;
      impl->setError("BeginFrame: commandBuffer allocation failed");
      return;
    }
  }
  impl->inFrame = true;
}

void MetalRenderer::EndRenderPass() {
  auto *impl = impl_;
  if (impl->enc) {
    [impl->enc endEncoding];
    impl->enc = nil;
  }
  impl->inPass = false;
}

void MetalRenderer::EndFrame() {
  auto *impl = impl_;
  EndRenderPass();
  if (impl->drawable && impl->cmd) {
    [impl->drawable present];
    [impl->cmd commit];
    ++impl->frames;
  }
  impl->drawable = nil;
  impl->cmd = nil;
  impl->inFrame = false;
}

void MetalRenderer::BeginRenderPass(const RenderPassDesc &desc) {
  auto *impl = impl_;
  if (!impl->inFrame || !impl->cmd) {
    impl->setError("BeginRenderPass: no active frame");
    return;
  }
  if (impl->enc)
    EndRenderPass(); // tolerate missing EndRenderPass (Null-like leniency)

  // Depth-only extension: colorCount == 0 → skip color validators, build shadow
  // pass.
  const bool depthOnly = (desc.colorCount == 0);
  if (!depthOnly) {
    std::string err;
    if (!ValidateRenderPassDesc(desc, &err)) {
      impl->setErrorStr("BeginRenderPass: " + err);
      return;
    }
  } else if (desc.hasDepth && desc.depth.texture == kInvalidTexture) {
    impl->setError(
        "BeginRenderPass: depth-only pass requires a valid depth texture");
    return;
  }

  MTLRenderPassDescriptor *pass =
      [MTLRenderPassDescriptor renderPassDescriptor];

  // Resolve-to-target MSAA for color attachments (tile memory on TBDR).
  std::uint32_t samples =
      impl->pipelines.count(impl->boundPipeline)
          ? impl->pipelines.at(impl->boundPipeline).sampleCount
          : 4;
  impl->msaaSamples = samples;

  for (std::uint8_t i = 0; i < desc.colorCount; ++i) {
    const auto &att = desc.colors[i];
    auto it = impl->textures.find(att.texture);
    if (it == impl->textures.end()) {
      impl->setError("BeginRenderPass: color texture handle unknown");
      return;
    }
    if ((it->second.desc.usage &
         static_cast<std::uint32_t>(TextureUsage::RenderTarget)) == 0) {
      impl->setError(
          "BeginRenderPass: color attachment texture lacks RenderTarget usage");
      return;
    }
    id<MTLTexture> tex = it->second.tex;
    MTLRenderPassColorAttachmentDescriptor *ca = pass.colorAttachments[i];
    if (samples > 1) {
      id<MTLTexture> msaa =
          impl->ensureMsaaColor(i, tex.pixelFormat, (std::uint32_t)tex.width,
                                (std::uint32_t)tex.height, samples);
      if (msaa) {
        ca.texture = msaa;
        ca.resolveTexture = tex;
        ca.storeAction = MTLStoreActionMultisampleResolve;
        ca.loadAction =
            (att.load == LoadOp::Clear)
                ? MTLLoadActionClear
                : (att.load == LoadOp::Load ? MTLLoadActionLoad
                                            : MTLLoadActionDontCare);
        if (att.load == LoadOp::Clear)
          ca.clearColor =
              MTLClearColorMake(att.clearColor[0], att.clearColor[1],
                                att.clearColor[2], att.clearColor[3]);
        continue;
      }
    }
    ca.texture = tex;
    ca.loadAction = (att.load == LoadOp::Clear)
                        ? MTLLoadActionClear
                        : (att.load == LoadOp::Load ? MTLLoadActionLoad
                                                    : MTLLoadActionDontCare);
    ca.storeAction = (att.store == StoreOp::Store) ? MTLStoreActionStore
                                                   : MTLStoreActionDontCare;
    if (att.load == LoadOp::Clear)
      ca.clearColor = MTLClearColorMake(att.clearColor[0], att.clearColor[1],
                                        att.clearColor[2], att.clearColor[3]);
  }

  if (desc.hasDepth) {
    auto it = impl->textures.find(desc.depth.texture);
    if (it == impl->textures.end()) {
      impl->setError("BeginRenderPass: depth texture handle unknown");
      return;
    }
    const std::uint32_t depthUsage = it->second.desc.usage;
    if ((depthUsage & static_cast<std::uint32_t>(TextureUsage::DepthTarget)) ==
            0 &&
        (depthUsage & static_cast<std::uint32_t>(TextureUsage::RenderTarget)) ==
            0) {
      impl->setError("BeginRenderPass: depth attachment texture lacks "
                     "DepthTarget/RenderTarget usage");
      return;
    }
    id<MTLTexture> depthTex = it->second.tex;
    MTLRenderPassDepthAttachmentDescriptor *da = pass.depthAttachment;
    if (samples > 1) {
      id<MTLTexture> msaaDepth = impl->ensureMsaaDepth(
          depthTex.pixelFormat, (std::uint32_t)depthTex.width,
          (std::uint32_t)depthTex.height, samples);
      if (msaaDepth) {
        da.texture = msaaDepth;
        da.resolveTexture = depthTex;
        da.storeAction = MTLStoreActionMultisampleResolve;
        da.loadAction =
            (desc.depth.load == LoadOp::Clear)
                ? MTLLoadActionClear
                : (desc.depth.load == LoadOp::Load ? MTLLoadActionLoad
                                                   : MTLLoadActionDontCare);
        if (desc.depth.load == LoadOp::Clear)
          da.clearDepth = desc.depth.clearDepth;
        goto passReady;
      }
    }
    da.texture = depthTex;
    da.loadAction =
        (desc.depth.load == LoadOp::Clear)
            ? MTLLoadActionClear
            : (desc.depth.load == LoadOp::Load ? MTLLoadActionLoad
                                               : MTLLoadActionDontCare);
    da.storeAction = (desc.depth.store == StoreOp::Store)
                         ? MTLStoreActionStore
                         : MTLStoreActionDontCare;
    if (desc.depth.load == LoadOp::Clear)
      da.clearDepth = desc.depth.clearDepth;
  }

passReady:
  impl->enc = [impl->cmd renderCommandEncoderWithDescriptor:pass];
  if (!impl->enc) {
    impl->setError(
        "BeginRenderPass: renderCommandEncoderWithDescriptor returned nil");
    return;
  }
  impl->applyViewportScissor();
  impl->inPass = true;
  ++impl->renderPasses;
}
void MetalRenderer::SetViewport(const Viewport &vp) {
  impl_->viewport = vp;
  impl_->applyViewportScissor();
}

void MetalRenderer::SetScissor(const ScissorRect &sc) {
  impl_->scissor = sc;
  impl_->applyViewportScissor();
}

void MetalRenderer::SetPipeline(PipelineHandle handle) {
  auto *impl = impl_;
  if (handle == kInvalidPipeline) {
    impl->boundPipeline = kInvalidPipeline;
    return;
  }
  auto it = impl->pipelines.find(handle);
  if (it == impl->pipelines.end()) {
    impl->setError("SetPipeline: unknown pipeline handle");
    return;
  }
  impl->boundPipeline = handle;
  if (!impl->enc)
    return; // applied at draw time if set before pass? encoder is pass-scoped —
            // bind here when possible
  @autoreleasepool {
    [impl->enc setRenderPipelineState:it->second.pso];
    if (it->second.depthStencil)
      [impl->enc setDepthStencilState:it->second.depthStencil];
    [impl->enc setCullMode:(it->second.cull == CullMode::None
                                ? MTLCullModeNone
                                : (it->second.cull == CullMode::Front
                                       ? MTLCullModeFront
                                       : MTLCullModeBack))];
    [impl->enc setFrontFacingWinding:MTLWindingCounterClockwise];
    if (it->second.depthBias)
      [impl->enc setDepthBias:it->second.depthBiasConst
                   slopeScale:it->second.depthBiasSlope
                        clamp:0.0f];
    else
      [impl->enc setDepthBias:0.0f slopeScale:0.0f clamp:0.0f];
  }
}

void MetalRenderer::SetTexture(std::uint8_t slot, TextureHandle handle) {
  if (slot >= 16) {
    impl_->setError("SetTexture: slot out of range (0..15)");
    return;
  }
  impl_->boundTextures[slot] = handle;
  if (!impl_->enc)
    return;
  if (handle == kInvalidTexture)
    return;
  auto it = impl_->textures.find(handle);
  if (it == impl_->textures.end()) {
    impl_->setError("SetTexture: unknown texture handle");
    return;
  }
  [impl_->enc setFragmentTexture:it->second.tex atIndex:slot];
}

void MetalRenderer::SetMeshAndDrawIndexed(MeshHandle mesh,
                                          std::uint32_t indexOffset,
                                          std::uint32_t indexCount,
                                          std::uint32_t instanceCount) {
  auto *impl = impl_;
  if (!impl->inPass || !impl->enc) {
    impl->setError("Draw: outside render pass");
    return;
  } // Null semantics
  auto meshIt = impl->meshes.find(mesh);
  if (meshIt == impl->meshes.end()) {
    impl->setError("Draw: unknown mesh handle");
    return;
  }
  auto pipeIt = impl->pipelines.find(impl->boundPipeline);
  if (pipeIt == impl->pipelines.end()) {
    impl->setError("Draw: no pipeline bound");
    return;
  }

  // Re-apply pipeline state in case SetPipeline happened before this pass's
  // encoder existed.
  [impl->enc setRenderPipelineState:pipeIt->second.pso];
  if (pipeIt->second.depthStencil)
    [impl->enc setDepthStencilState:pipeIt->second.depthStencil];
  [impl->enc setCullMode:(pipeIt->second.cull == CullMode::None
                              ? MTLCullModeNone
                              : (pipeIt->second.cull == CullMode::Front
                                     ? MTLCullModeFront
                                     : MTLCullModeBack))];
  [impl->enc setFrontFacingWinding:MTLWindingCounterClockwise];

  const Impl::MeshRecord &m = meshIt->second;
  // Dummy LBS is grown to cover the mesh when needed (identity pose weights).
  if (!m.lbs && m.vertexCount > impl->dummyLBSVertices)
    impl->ensureDummyLBS(m.vertexCount);
  id<MTLBuffer> lbsBuffer = m.lbs ? m.lbs : impl->dummyLBS;

  if (indexCount == 0)
    indexCount = m.indexCount;
  const std::uint32_t instances = instanceCount == 0 ? 1 : instanceCount;

  [impl->enc setVertexBuffer:m.vb offset:0 atIndex:0];
  [impl->enc setVertexBuffer:lbsBuffer offset:0 atIndex:1];
  [impl->enc setVertexBytes:&impl->frameUniforms
                     length:sizeof(Metal::FatakaFrameUniforms)
                    atIndex:2];
  [impl->enc setVertexBytes:&impl->drawUniforms
                     length:sizeof(Metal::FatakaDrawUniforms)
                    atIndex:3];
  [impl->enc setVertexBytes:&impl->particleUniforms
                     length:sizeof(Metal::FatakaParticleUniforms)
                    atIndex:5];
  [impl->enc setFragmentBytes:&impl->frameUniforms
                       length:sizeof(Metal::FatakaFrameUniforms)
                      atIndex:2];
  [impl->enc setFragmentBytes:&impl->drawUniforms
                       length:sizeof(Metal::FatakaDrawUniforms)
                      atIndex:3];
  [impl->enc setFragmentBytes:&impl->skyUniforms
                       length:sizeof(Metal::FatakaSkyUniforms)
                      atIndex:4];
  [impl->enc setFragmentBytes:&impl->particleUniforms
                       length:sizeof(Metal::FatakaParticleUniforms)
                      atIndex:5];

  for (std::uint8_t slot = 0; slot < 16; ++slot) {
    const TextureHandle h = impl->boundTextures[slot];
    if (h == kInvalidTexture)
      continue;
    auto it = impl->textures.find(h);
    if (it != impl->textures.end())
      [impl->enc setFragmentTexture:it->second.tex atIndex:slot];
  }
  [impl->enc setFragmentSamplerState:impl->linearSampler atIndex:0];
  [impl->enc setFragmentSamplerState:impl->shadowSampler atIndex:1];
  [impl->enc setVertexSamplerState:impl->linearSampler atIndex:0];
  [impl->enc setVertexSamplerState:impl->shadowSampler atIndex:1];

  MTLPrimitiveType prim = MTLPrimitiveTypeTriangle;
  switch (pipeIt->second.topology) {
  case Topology::Triangles:
    prim = MTLPrimitiveTypeTriangle;
    break;
  case Topology::TriangleStrip:
    prim = MTLPrimitiveTypeTriangleStrip;
    break;
  case Topology::Lines:
    prim = MTLPrimitiveTypeLine;
    break;
  }

  if (m.indexed) {
    [impl->enc drawIndexedPrimitives:prim
                          indexCount:indexCount
                           indexType:MTLIndexTypeUInt32
                         indexBuffer:m.ib
                   indexBufferOffset:static_cast<std::size_t>(indexOffset) *
                                     sizeof(std::uint32_t)
                       instanceCount:instances];
  } else {
    [impl->enc drawPrimitives:prim
                  vertexStart:0
                  vertexCount:m.vertexCount
                instanceCount:instances];
  }
  ++impl->drawCalls;
  impl->instancesDrawn += instances;
}

} // namespace ElBahdja::Render
