#include "NativeEngine.h"
#include "AlgiersBuilders.h"
#include "ShadersGLES.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#if defined(__ANDROID__)
#  define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "ElBahdja", __VA_ARGS__)
#  define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "ElBahdja", __VA_ARGS__)
#else
#  define LOGI(...) ((void)0)
#  define LOGE(...) ((void)0)
#endif

namespace ElBahdja::Android
{

using Core::Clamp;
using Core::ColorRGBA;
using Core::DegToRad;
using Core::ExpDecay;
using Core::Lerp;
using Core::RadToDeg;
using Core::Smoothstep;
using Core::Vec2;
using Core::Vec3;

namespace
{

inline Vec3 SrgbColorToLin(const ColorRGBA& c) noexcept
{
    return {
        AssetForge::SrgbToLinear(c.r),
        AssetForge::SrgbToLinear(c.g),
        AssetForge::SrgbToLinear(c.b)
    };
}

inline float LengthXZ(const Vec3& v) noexcept
{
    return std::sqrt(v.x * v.x + v.z * v.z);
}

inline float RandRange(Core::DeterministicRng& rng, float lo, float hi) noexcept
{
    return lo + (hi - lo) * rng.NextFloat01();
}

GLuint CompileShader(GLenum type, const char* src, std::string& errOut)
{
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char buf[1024]{};
        GLsizei len = 0;
        glGetShaderInfoLog(s, sizeof(buf) - 1, &len, buf);
        errOut = std::string(type == GL_VERTEX_SHADER ? "VS: " : "FS: ") + buf;
        LOGE("Shader compile failed: %s", errOut.c_str());
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint LinkProgram(const char* vsSrc, const char* fsSrc, std::string& errOut)
{
    GLuint vs = CompileShader(GL_VERTEX_SHADER, vsSrc, errOut);
    if (!vs) return 0;
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsSrc, errOut);
    if (!fs)
    {
        glDeleteShader(vs);
        return 0;
    }
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char buf[1024]{};
        GLsizei len = 0;
        glGetProgramInfoLog(p, sizeof(buf) - 1, &len, buf);
        errOut = std::string("LINK: ") + buf;
        LOGE("Program link failed: %s", errOut.c_str());
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

Core::LacosteOutfitPreset GetLacostePreset(int idx)
{
    Core::LacosteOutfitPreset p;
    switch (idx & 3)
    {
        case 0: // Classic Algerian Emerald / Crisp White / Navy
            p.jacketPrimary   = ColorRGBA::FromSRGB8(0, 134, 74);
            p.jacketSecondary = ColorRGBA::FromSRGB8(248, 250, 252);
            p.stripeAccent    = ColorRGBA::FromSRGB8(12, 36, 82);
            p.pantsColor      = ColorRGBA::FromSRGB8(0, 112, 62);
            p.capColor        = ColorRGBA::FromSRGB8(20, 24, 30);
            break;
        case 1: // Fresh Pearl White / Royal Blue / Gold
            p.jacketPrimary   = ColorRGBA::FromSRGB8(244, 248, 252);
            p.jacketSecondary = ColorRGBA::FromSRGB8(16, 76, 178);
            p.stripeAccent    = ColorRGBA::FromSRGB8(0, 162, 88);
            p.pantsColor      = ColorRGBA::FromSRGB8(22, 46, 98);
            p.capColor        = ColorRGBA::FromSRGB8(245, 248, 252);
            break;
        case 2: // Midnight Navy / Crimson / White (Belcourt Edition)
            p.jacketPrimary   = ColorRGBA::FromSRGB8(14, 32, 72);
            p.jacketSecondary = ColorRGBA::FromSRGB8(218, 28, 42);
            p.stripeAccent    = ColorRGBA::FromSRGB8(248, 250, 252);
            p.pantsColor      = ColorRGBA::FromSRGB8(12, 26, 56);
            p.capColor        = ColorRGBA::FromSRGB8(180, 22, 34);
            break;
        default: // Stealth Black / Vivid Lacoste Green / Gold
            p.jacketPrimary   = ColorRGBA::FromSRGB8(24, 28, 34);
            p.jacketSecondary = ColorRGBA::FromSRGB8(0, 148, 82);
            p.stripeAccent    = ColorRGBA::FromSRGB8(245, 198, 28);
            p.pantsColor      = ColorRGBA::FromSRGB8(20, 24, 30);
            p.capColor        = ColorRGBA::FromSRGB8(0, 128, 68);
            break;
    }
    return p;
}

float WrapAngleDiff(float target, float current) noexcept
{
    float d = target - current;
    while (d > Core::kPi) d -= Core::kTwoPi;
    while (d < -Core::kPi) d += Core::kTwoPi;
    return d;
}

GpuDrawBatch UploadRawBatch(const std::vector<GpuVertex>& verts, const std::vector<uint32_t>& indices)
{
    GpuDrawBatch b;
    b.indexCount = static_cast<GLsizei>(indices.size());
    glGenVertexArrays(1, &b.vao);
    glGenBuffers(1, &b.vbo);
    glGenBuffers(1, &b.ebo);

    glBindVertexArray(b.vao);
    glBindBuffer(GL_ARRAY_BUFFER, b.vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(verts.size() * sizeof(GpuVertex)),
                 verts.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(uint32_t)),
                 indices.data(), GL_STATIC_DRAW);

    const GLsizei stride = static_cast<GLsizei>(sizeof(GpuVertex));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(8 * sizeof(float)));
    glBindVertexArray(0);
    return b;
}

void AppendQuad(std::vector<GpuVertex>& v, std::vector<uint32_t>& idx,
                const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                const Vec3& n, const Vec2& uva, const Vec2& uvb, const Vec2& uvc, const Vec2& uvd,
                const Vec3& colLin)
{
    const uint32_t base = static_cast<uint32_t>(v.size());
    v.push_back({a.x, a.y, a.z, n.x, n.y, n.z, uva.x, uva.y, colLin.x, colLin.y, colLin.z, 1.0f});
    v.push_back({b.x, b.y, b.z, n.x, n.y, n.z, uvb.x, uvb.y, colLin.x, colLin.y, colLin.z, 1.0f});
    v.push_back({c.x, c.y, c.z, n.x, n.y, n.z, uvc.x, uvc.y, colLin.x, colLin.y, colLin.z, 1.0f});
    v.push_back({d.x, d.y, d.z, n.x, n.y, n.z, uvd.x, uvd.y, colLin.x, colLin.y, colLin.z, 1.0f});
    idx.push_back(base + 0); idx.push_back(base + 1); idx.push_back(base + 2);
    idx.push_back(base + 0); idx.push_back(base + 2); idx.push_back(base + 3);
}

void AppendBoxRaw(std::vector<GpuVertex>& v, std::vector<uint32_t>& idx,
                  const Vec3& center, const Vec3& size, float yawRad, const Vec3& colLin)
{
    const float hx = size.x * 0.5f, hy = size.y * 0.5f, hz = size.z * 0.5f;
    const float c = std::cos(yawRad), s = std::sin(yawRad);
    auto xf = [&](float x, float y, float z) -> Vec3
    {
        return {center.x + x * c + z * s, center.y + y, center.z - x * s + z * c};
    };
    auto xfn = [&](float x, float y, float z) -> Vec3
    {
        return {x * c + z * s, y, -x * s + z * c};
    };
    // +Y top
    AppendQuad(v, idx, xf(-hx, hy, hz), xf(hx, hy, hz), xf(hx, hy, -hz), xf(-hx, hy, -hz),
               xfn(0, 1, 0), {0, 0}, {1, 0}, {1, 1}, {0, 1}, colLin);
    // +Z front
    AppendQuad(v, idx, xf(-hx, -hy, hz), xf(hx, -hy, hz), xf(hx, hy, hz), xf(-hx, hy, hz),
               xfn(0, 0, 1), {0, 0}, {1, 0}, {1, 1}, {0, 1}, colLin);
    // -Z back
    AppendQuad(v, idx, xf(hx, -hy, -hz), xf(-hx, -hy, -hz), xf(-hx, hy, -hz), xf(hx, hy, -hz),
               xfn(0, 0, -1), {0, 0}, {1, 0}, {1, 1}, {0, 1}, colLin);
    // +X right
    AppendQuad(v, idx, xf(hx, -hy, hz), xf(hx, -hy, -hz), xf(hx, hy, -hz), xf(hx, hy, hz),
               xfn(1, 0, 0), {0, 0}, {1, 0}, {1, 1}, {0, 1}, colLin);
    // -X left
    AppendQuad(v, idx, xf(-hx, -hy, -hz), xf(-hx, -hy, hz), xf(-hx, hy, hz), xf(-hx, hy, -hz),
               xfn(-1, 0, 0), {0, 0}, {1, 0}, {1, 1}, {0, 1}, colLin);
}

} // namespace

void GpuMesh::Destroy()
{
    for (auto& b : batches)
    {
        if (b.ebo) glDeleteBuffers(1, &b.ebo);
        if (b.vbo) glDeleteBuffers(1, &b.vbo);
        if (b.vao) glDeleteVertexArrays(1, &b.vao);
        b.vao = b.vbo = b.ebo = 0;
        b.indexCount = 0;
    }
    batches.clear();
}

NativeEngine::NativeEngine()
{
    carCatalog_ = Core::GetAlgerianCarCatalog();
    cars_.reserve(carCatalog_.size());
    for (const auto& spec : carCatalog_)
    {
        cars_.emplace_back(spec);
    }

    // Spawn Hero cleanly on sunlit Riadh El Feth esplanade facing monumental 92m Maqam Echahid (-Z)!
    hero_.Reset({0.0f, 42.0f, 46.5f}, 0.0f, world_);
    hero_.MutableState().outfit = GetLacostePreset(0);

    // Park Yamaha TMAX 560 Tech MAX right beside the hero in the spotlight
    tmax_.Reset({3.8f, 42.0f, 40.5f}, DegToRad(-38.0f), world_);

    // Park all 7 authentic Algerian street cars around the esplanade ring ready to drive!
    struct ParkSpot { float x, z, yawDeg; };
    const ParkSpot spots[7] = {
        { -5.0f,  40.0f,   32.0f}, // 0: Renault Symbol Taxi (Yellow!)
        { 11.2f,  41.0f,  -55.0f}, // 1: Renault Symbol Civilian (Pearl White)
        {-12.0f,  41.5f,   52.0f}, // 2: VW Golf 7 GTI (Lapiz Blue!)
        { 18.5f,  44.5f,  -78.0f}, // 3: Renault Clio 4 GT-Line (Flame Red)
        {-19.0f,  45.0f,   76.0f}, // 4: Peugeot 208 Allure (Teal Blue)
        { 26.0f,  48.0f,  -90.0f}, // 5: Dacia Sandero Stepway (Orange)
        {-26.0f,  48.0f,   90.0f}, // 6: Hyundai Accent RB (Emerald)
    };
    Core::DeterministicRng plateRng(202616ULL, 16ULL);
    for (size_t i = 0; i < cars_.size() && i < 7; ++i)
    {
        cars_[i].Reset({spots[i].x, 42.0f, spots[i].z}, DegToRad(spots[i].yawDeg), world_);
        cars_[i].MutableState().plate = Core::AlgiersWorldData::GenerateWilayaPlate(plateRng, 1, 16);
    }

    // Spawn 24 live AI traffic cars across Algiers boulevard network
    traffic_.Initialize(world_, 24, 160001ULL);

    // Pre-size HUD telemetry buffer (fixed compact layout, zero per-frame alloc)
    hudSnapshot_.assign(128, 0.0f);
    activePlateStr_ = tmax_.GetState().plate.formatted;
    fxParticles_.reserve(160);
    tracers_.reserve(16);
}

NativeEngine::~NativeEngine()
{
    // GL resources are explicitly released via ShutdownGL() on the GL thread.
}

bool NativeEngine::InitGL()
{
    // Clean any old handles after Android EGL context loss
    glReady_ = false;
    lastError_.clear();

    if (!CompileAllShaders())
    {
        return false;
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // Fullscreen sky / billboard quad [-1..1]
    const float quadVerts[8] = {-1.0f, -1.0f,  1.0f, -1.0f,  -1.0f, 1.0f,  1.0f, 1.0f};
    glGenVertexArrays(1, &fsQuadVao_);
    glGenBuffers(1, &fsQuadVbo_);
    glBindVertexArray(fsQuadVao_);
    glBindBuffer(GL_ARRAY_BUFFER, fsQuadVbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glBindVertexArray(0);

    // Shimmering Algiers Bay water mesh (North of waterfront z in [-1100 .. -365])
    {
        constexpr int gx = 44, gz = 26;
        std::vector<float> wv;
        std::vector<uint32_t> wi;
        wv.reserve((gx + 1) * (gz + 1) * 3);
        for (int j = 0; j <= gz; ++j)
        {
            const float tz = static_cast<float>(j) / gz;
            const float z = Lerp(-1150.0f, -355.0f, tz);
            for (int i = 0; i <= gx; ++i)
            {
                const float tx = static_cast<float>(i) / gx;
                const float x = Lerp(-1200.0f, 1200.0f, tx);
                wv.push_back(x);
                wv.push_back(-0.25f);
                wv.push_back(z);
            }
        }
        for (int j = 0; j < gz; ++j)
        {
            for (int i = 0; i < gx; ++i)
            {
                const uint32_t row0 = static_cast<uint32_t>(j * (gx + 1) + i);
                const uint32_t row1 = row0 + (gx + 1);
                wi.push_back(row0); wi.push_back(row1); wi.push_back(row0 + 1);
                wi.push_back(row0 + 1); wi.push_back(row1); wi.push_back(row1 + 1);
            }
        }
        waterIdxCount_ = static_cast<GLsizei>(wi.size());
        glGenVertexArrays(1, &waterVao_);
        glGenBuffers(1, &waterVbo_);
        glGenBuffers(1, &waterEbo_);
        glBindVertexArray(waterVao_);
        glBindBuffer(GL_ARRAY_BUFFER, waterVbo_);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(wv.size() * sizeof(float)), wv.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, waterEbo_);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(wi.size() * sizeof(uint32_t)), wi.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glBindVertexArray(0);
    }

    // Initialize texture placeholders (white 1x1 so sampling never reads undefined memory)
    const uint8_t whitePx[4] = {255, 255, 255, 255};
    glGenTextures(TEX_COUNT, textures_);
    for (int i = 0; i < TEX_COUNT; ++i)
    {
        texUploaded_[i] = false;
        glBindTexture(GL_TEXTURE_2D, textures_[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePx);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    const int shSize = (quality_ == GraphicsQuality::Medium) ? 768
                     : (quality_ == GraphicsQuality::High)   ? 1024 : 1536;
    BuildShadowFBO(shSize);

    batchUnitBox_ = CreateUnitBoxBatch({1.0f, 1.0f, 1.0f}, 0.0f, 0.7f);
    batchTexQuad_ = CreateTexturedQuadBatch();

    BuildStaticWorldMeshes();
    BuildCharacterAndVehicleMeshes();
    BuildProceduralPropsAndDecals();

    glReady_ = true;
    LOGI("El Bahdja Native OpenGL ES 3.0 Engine initialized cleanly! (shadow=%d)", shadowSize_);
    return true;
}

void NativeEngine::ShutdownGL()
{
    if (!glReady_) return;
    meshTerrain_.Destroy();
    meshRoads_.Destroy();
    meshMaqam_.Destroy();
    meshMosque_.Destroy();
    meshKetchaoua_.Destroy();
    meshDjamaa_.Destroy();
    meshHaussmann_.Destroy();
    meshCafe_.Destroy();
    meshCasbah_.Destroy();
    meshPalm_.Destroy();
    meshLamp_.Destroy();
    meshTmax_.Destroy();
    for (auto& cm : meshCars_) cm.Destroy();
    meshCars_.clear();
    meshKrondari_.Destroy();
    meshPistol_.Destroy();

    auto delBatch = [](GpuDrawBatch& b)
    {
        if (b.ebo) glDeleteBuffers(1, &b.ebo);
        if (b.vbo) glDeleteBuffers(1, &b.vbo);
        if (b.vao) glDeleteVertexArrays(1, &b.vao);
        b.vao = b.vbo = b.ebo = 0;
    };
    delBatch(batchUnitBox_);
    delBatch(batchTexQuad_);

    if (fsQuadVbo_) glDeleteBuffers(1, &fsQuadVbo_);
    if (fsQuadVao_) glDeleteVertexArrays(1, &fsQuadVao_);
    if (waterEbo_) glDeleteBuffers(1, &waterEbo_);
    if (waterVbo_) glDeleteBuffers(1, &waterVbo_);
    if (waterVao_) glDeleteVertexArrays(1, &waterVao_);
    fsQuadVao_ = fsQuadVbo_ = waterVao_ = waterVbo_ = waterEbo_ = 0;

    if (shadowDepthRb_) glDeleteRenderbuffers(1, &shadowDepthRb_);
    if (shadowColorTex_) glDeleteTextures(1, &shadowColorTex_);
    if (shadowFbo_) glDeleteFramebuffers(1, &shadowFbo_);
    shadowFbo_ = shadowColorTex_ = shadowDepthRb_ = 0;

    glDeleteTextures(TEX_COUNT, textures_);
    std::memset(textures_, 0, sizeof(textures_));
    std::memset(texUploaded_, 0, sizeof(texUploaded_));

    auto delProg = [](GLuint& p) { if (p) { glDeleteProgram(p); p = 0; } };
    delProg(progShadow_);
    delProg(progPbr_);
    delProg(progSky_);
    delProg(progWater_);
    delProg(progParticle_);

    glReady_ = false;
}

bool NativeEngine::CompileAllShaders()
{
    progShadow_ = LinkProgram(Shaders::kShadowVert, Shaders::kShadowFrag, lastError_);
    if (!progShadow_) return false;
    progPbr_ = LinkProgram(Shaders::kPbrVert, Shaders::kPbrFrag, lastError_);
    if (!progPbr_) return false;
    progSky_ = LinkProgram(Shaders::kSkyVert, Shaders::kSkyFrag, lastError_);
    if (!progSky_) return false;
    progWater_ = LinkProgram(Shaders::kWaterVert, Shaders::kWaterFrag, lastError_);
    if (!progWater_) return false;
    progParticle_ = LinkProgram(Shaders::kParticleVert, Shaders::kParticleFrag, lastError_);
    if (!progParticle_) return false;

    auto loc = [&](const char* n) { return glGetUniformLocation(progPbr_, n); };
    pbrLoc_.uModel        = loc("uModel");
    pbrLoc_.uViewProj     = loc("uViewProj");
    pbrLoc_.uLightVP      = loc("uLightVP");
    pbrLoc_.uUVScale      = loc("uUVScale");
    pbrLoc_.uBaseColor    = loc("uBaseColor");
    pbrLoc_.uEmissive     = loc("uEmissive");
    pbrLoc_.uMetallic     = loc("uMetallic");
    pbrLoc_.uRoughness    = loc("uRoughness");
    pbrLoc_.uClearcoat    = loc("uClearcoat");
    pbrLoc_.uHasTex       = loc("uHasTex");
    pbrLoc_.uUseShadow    = loc("uUseShadow");
    pbrLoc_.uShadowTexel  = loc("uShadowTexel");
    pbrLoc_.uCamPos       = loc("uCamPos");
    pbrLoc_.uSunDir       = loc("uSunDir");
    pbrLoc_.uSunColor     = loc("uSunColor");
    pbrLoc_.uSkyColor     = loc("uSkyColor");
    pbrLoc_.uBounceColor  = loc("uBounceColor");
    pbrLoc_.uFogColor     = loc("uFogColor");
    pbrLoc_.uFogStart     = loc("uFogStart");
    pbrLoc_.uFogEnd       = loc("uFogEnd");
    pbrLoc_.uExposure     = loc("uExposure");
    pbrLoc_.uVibrance     = loc("uVibrance");
    pbrLoc_.uPt0PosR      = loc("uPointLight0PosR");
    pbrLoc_.uPt0Col       = loc("uPointLight0Col");
    pbrLoc_.uPt1PosR      = loc("uPointLight1PosR");
    pbrLoc_.uPt1Col       = loc("uPointLight1Col");
    pbrLoc_.uAlbedoTex    = loc("uAlbedoTex");
    pbrLoc_.uShadowMap    = loc("uShadowMap");
    return true;
}

void NativeEngine::BuildShadowFBO(int size)
{
    if (shadowDepthRb_) glDeleteRenderbuffers(1, &shadowDepthRb_);
    if (shadowColorTex_) glDeleteTextures(1, &shadowColorTex_);
    if (shadowFbo_) glDeleteFramebuffers(1, &shadowFbo_);
    shadowFbo_ = shadowColorTex_ = shadowDepthRb_ = 0;

    shadowSize_ = size;
    glGenFramebuffers(1, &shadowFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo_);

    glGenTextures(1, &shadowColorTex_);
    glBindTexture(GL_TEXTURE_2D, shadowColorTex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, shadowColorTex_, 0);

    glGenRenderbuffers(1, &shadowDepthRb_);
    glBindRenderbuffer(GL_RENDERBUFFER, shadowDepthRb_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, size, size);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, shadowDepthRb_);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        LOGE("Shadow FBO incomplete — falling back cleanly without dynamic shadows");
        glDeleteRenderbuffers(1, &shadowDepthRb_);
        glDeleteTextures(1, &shadowColorTex_);
        glDeleteFramebuffers(1, &shadowFbo_);
        shadowFbo_ = shadowColorTex_ = shadowDepthRb_ = 0;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void NativeEngine::UploadTextureRGBA(int slot, int width, int height, const uint8_t* rgbaPixels)
{
    if (!glReady_ || slot < 0 || slot >= TEX_COUNT || !rgbaPixels || width <= 0 || height <= 0) return;
    glBindTexture(GL_TEXTURE_2D, textures_[slot]);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    const bool repeat = (slot == TEX_ASPHALT || slot == TEX_ZELLIGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    texUploaded_[slot] = true;
    LOGI("Uploaded texture slot %d (%dx%d)", slot, width, height);
}

GpuMesh NativeEngine::UploadSceneModel(const AssetForge::SceneModel& model, float clearcoatForPaint)
{
    GpuMesh out;
    out.batches.reserve(model.submeshes.size());
    for (const auto& sm : model.submeshes)
    {
        if (sm.indices.empty() || sm.vertices.empty()) continue;
        const auto& mat = model.materials[static_cast<size_t>(sm.materialIndex)];

        std::vector<GpuVertex> gv;
        gv.reserve(sm.vertices.size());
        for (const auto& vx : sm.vertices)
        {
            gv.push_back({
                vx.pos.x, vx.pos.y, vx.pos.z,
                vx.normal.x, vx.normal.y, vx.normal.z,
                vx.uv.x, vx.uv.y,
                1.0f, 1.0f, 1.0f, 1.0f
            });
        }
        GpuDrawBatch b = UploadRawBatch(gv, sm.indices);
        b.baseLinear = SrgbColorToLin(mat.baseColor);
        b.alpha = mat.baseColor.a;
        b.emissive = mat.emissive;
        b.metallic = mat.metallic;
        b.roughness = mat.roughness;
        b.doubleSided = mat.doubleSided;
        b.alphaBlend = mat.alphaBlend;
        const bool isPaint = (mat.name.find("_Paint") != std::string::npos ||
                              mat.name.find("TMAX_Fairing") != std::string::npos);
        b.isPaintSlot = isPaint;
        b.clearcoat = isPaint ? clearcoatForPaint : 0.0f;
        out.batches.push_back(b);
    }
    return out;
}

GpuDrawBatch NativeEngine::CreateUnitBoxBatch(const Vec3& linearCol, float metallic, float roughness,
                                              const Vec3& emissive)
{
    AssetForge::SceneModel m;
    AssetForge::MeshBuilder mb(m);
    const int mi = m.AddMaterial({"UnitBox", {1, 1, 1, 1}, metallic, roughness, emissive});
    mb.AddBox(mi, {0, 0, 0}, {1, 1, 1});
    const auto& sm = m.submeshes[0];
    std::vector<GpuVertex> gv;
    gv.reserve(sm.vertices.size());
    for (const auto& vx : sm.vertices)
    {
        gv.push_back({vx.pos.x, vx.pos.y, vx.pos.z, vx.normal.x, vx.normal.y, vx.normal.z,
                      vx.uv.x, vx.uv.y, 1, 1, 1, 1});
    }
    GpuDrawBatch b = UploadRawBatch(gv, sm.indices);
    b.baseLinear = linearCol;
    b.metallic = metallic;
    b.roughness = roughness;
    b.emissive = emissive;
    return b;
}

GpuDrawBatch NativeEngine::CreateTexturedQuadBatch()
{
    // Centered XY quad facing +Z (width 1, height 1, UV top-left 0,0 -> bottom-right 1,1 for Android Bitmap!)
    std::vector<GpuVertex> gv = {
        {-0.5f, -0.5f, 0.0f,  0, 0, 1,  0.0f, 1.0f,  1, 1, 1, 1},
        { 0.5f, -0.5f, 0.0f,  0, 0, 1,  1.0f, 1.0f,  1, 1, 1, 1},
        { 0.5f,  0.5f, 0.0f,  0, 0, 1,  1.0f, 0.0f,  1, 1, 1, 1},
        {-0.5f,  0.5f, 0.0f,  0, 0, 1,  0.0f, 0.0f,  1, 1, 1, 1},
    };
    std::vector<uint32_t> idx = {0, 1, 2, 0, 2, 3};
    GpuDrawBatch b = UploadRawBatch(gv, idx);
    b.doubleSided = true;
    return b;
}

void NativeEngine::BuildStaticWorldMeshes()
{
    // 1. Rich 1.1 km x 1.1 km Algiers Topographic Terrain (vertex-colored by real SurfaceType + micro noise)
    {
        constexpr int N = 112;
        constexpr float half = 540.0f;
        std::vector<GpuVertex> gv;
        std::vector<uint32_t> idx;
        gv.reserve((N + 1) * (N + 1));

        for (int j = 0; j <= N; ++j)
        {
            const float z = Lerp(-half, half, static_cast<float>(j) / N);
            for (int i = 0; i <= N; ++i)
            {
                const float x = Lerp(-half, half, static_cast<float>(i) / N);
                const float y = world_.SampleTerrainHeight(x, z);
                const Vec3 n = world_.SampleTerrainNormal(x, z);
                const auto surf = world_.SampleSurfaceType(x, z);
                const float micro = 0.94f + 0.12f * std::sin(x * 0.19f) * std::cos(z * 0.17f);

                ColorRGBA col = ColorRGBA::FromSRGB8(64, 142, 68);
                switch (surf)
                {
                    case Core::SurfaceType::PlazaMarble:
                    {
                        // Subtle geometric marble slab checker on Maqam Echahid esplanade!
                        const bool tile = ((static_cast<int>(std::floor(x / 6.0f)) +
                                            static_cast<int>(std::floor(z / 6.0f))) & 1) == 0;
                        col = tile ? ColorRGBA::FromSRGB8(242, 234, 214) : ColorRGBA::FromSRGB8(224, 214, 192);
                        break;
                    }
                    case Core::SurfaceType::Asphalt:
                        col = ColorRGBA::FromSRGB8(68, 72, 78);
                        break;
                    case Core::SurfaceType::CasbahLimestone:
                        col = ColorRGBA::FromSRGB8(220, 212, 196);
                        break;
                    case Core::SurfaceType::ConcreteSidewalk:
                        col = ColorRGBA::FromSRGB8(202, 196, 184);
                        break;
                    case Core::SurfaceType::GardenSoil:
                        // Vivid Mediterranean pine/palm park greens around Jardin d'Essai & Bois des Arcades!
                        col = ColorRGBA::FromSRGB8(52, 146, 58);
                        break;
                    case Core::SurfaceType::SpeedBumpRubber:
                        col = ColorRGBA::FromSRGB8(240, 192, 20);
                        break;
                    case Core::SurfaceType::BayWater:
                        col = ColorRGBA::FromSRGB8(210, 194, 152); // Warm sandy seafloor under bay water
                        break;
                }
                // Warm golden coastal corniche sand strip near shoreline
                if (z < -348.0f && z > -395.0f && surf != Core::SurfaceType::Asphalt)
                {
                    col = ColorRGBA::FromSRGB8(226, 208, 166);
                }
                const Vec3 lin = SrgbColorToLin(col) * micro;
                gv.push_back({x, y, z, n.x, n.y, n.z, x * 0.04f, z * 0.04f, lin.x, lin.y, lin.z, 1.0f});
            }
        }
        for (int j = 0; j < N; ++j)
        {
            for (int i = 0; i < N; ++i)
            {
                const uint32_t r0 = static_cast<uint32_t>(j * (N + 1) + i);
                const uint32_t r1 = r0 + (N + 1);
                idx.push_back(r0); idx.push_back(r1); idx.push_back(r0 + 1);
                idx.push_back(r0 + 1); idx.push_back(r1); idx.push_back(r1 + 1);
            }
        }
        GpuDrawBatch tb = UploadRawBatch(gv, idx);
        tb.roughness = 0.88f;
        meshTerrain_.batches.push_back(tb);
    }

    // 2. Smoothly draped Algiers Road Ribbons (textured asphalt!) + Sidewalk Curbs + White Dashes + Dodanes + Stairs
    std::vector<GpuVertex> rvAsph, rvLines, rvCurb, rvDodY, rvDodB, rvStair;
    std::vector<uint32_t> riAsph, riLines, riCurb, riDodY, riDodB, riStair;

    const Vec3 cWhite  = SrgbColorToLin(ColorRGBA::FromSRGB8(248, 250, 252));
    const Vec3 cCurb   = SrgbColorToLin(ColorRGBA::FromSRGB8(212, 206, 194));
    const Vec3 cYellow = SrgbColorToLin(ColorRGBA::FromSRGB8(252, 206, 18));
    const Vec3 cBlack  = SrgbColorToLin(ColorRGBA::FromSRGB8(26, 28, 32));
    const Vec3 cStone  = SrgbColorToLin(ColorRGBA::FromSRGB8(226, 218, 202));

    for (const auto& road : world_.GetRoads())
    {
        const size_t n = road.waypoints.size();
        if (n < 2) continue;
        const size_t segCount = road.closedLoop ? n : (n - 1);
        float distAccum = 0.0f;

        for (size_t s = 0; s < segCount; ++s)
        {
            const auto& wa = road.waypoints[s];
            const auto& wb = road.waypoints[(s + 1) % n];
            const Vec2 delta{wb.pos.x - wa.pos.x, wb.pos.z - wa.pos.z};
            const float segLen = delta.Length();
            if (segLen < 0.5f) continue;
            const Vec2 dir = delta * (1.0f / segLen);
            const Vec2 right{-dir.y, dir.x};
            const int subs = std::max(2, static_cast<int>(std::ceil(segLen / 5.5f)));

            for (int k = 0; k < subs; ++k)
            {
                const float t0 = static_cast<float>(k) / subs;
                const float t1 = static_cast<float>(k + 1) / subs;
                const float hw0 = Lerp(wa.halfWidthM, wb.halfWidthM, t0);
                const float hw1 = Lerp(wa.halfWidthM, wb.halfWidthM, t1);
                const float x0 = Lerp(wa.pos.x, wb.pos.x, t0);
                const float z0 = Lerp(wa.pos.z, wb.pos.z, t0);
                const float x1 = Lerp(wa.pos.x, wb.pos.x, t1);
                const float z1 = Lerp(wa.pos.z, wb.pos.z, t1);

                auto roadPt = [&](float px, float pz, float lift) -> Vec3
                {
                    return {px, world_.SampleTerrainHeight(px, pz) + lift, pz};
                };

                const Vec3 aL = roadPt(x0 - right.x * hw0, z0 - right.y * hw0, 0.14f);
                const Vec3 aR = roadPt(x0 + right.x * hw0, z0 + right.y * hw0, 0.14f);
                const Vec3 bR = roadPt(x1 + right.x * hw1, z1 + right.y * hw1, 0.14f);
                const Vec3 bL = roadPt(x1 - right.x * hw1, z1 - right.y * hw1, 0.14f);
                const float v0 = distAccum * 0.14f;
                const float v1 = (distAccum + segLen / subs) * 0.14f;

                AppendQuad(rvAsph, riAsph, aL, aR, bR, bL, {0, 1, 0},
                           {0.0f, v0}, {1.6f, v0}, {1.6f, v1}, {0.0f, v1}, {1.0f, 1.0f, 1.0f});

                // Sidewalk concrete borders on both edges
                const float sw = 1.65f;
                AppendQuad(rvCurb, riCurb,
                           roadPt(x0 - right.x * (hw0 + sw), z0 - right.y * (hw0 + sw), 0.24f),
                           roadPt(x0 - right.x * hw0, z0 - right.y * hw0, 0.24f),
                           roadPt(x1 - right.x * hw1, z1 - right.y * hw1, 0.24f),
                           roadPt(x1 - right.x * (hw1 + sw), z1 - right.y * (hw1 + sw), 0.24f),
                           {0, 1, 0}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cCurb);
                AppendQuad(rvCurb, riCurb,
                           roadPt(x0 + right.x * hw0, z0 + right.y * hw0, 0.24f),
                           roadPt(x0 + right.x * (hw0 + sw), z0 + right.y * (hw0 + sw), 0.24f),
                           roadPt(x1 + right.x * (hw1 + sw), z1 + right.y * (hw1 + sw), 0.24f),
                           roadPt(x1 + right.x * hw1, z1 + right.y * hw1, 0.24f),
                           {0, 1, 0}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cCurb);

                // Crisp dashed white centerline
                if ((static_cast<int>(distAccum / 4.2f) & 1) == 0)
                {
                    const float lw = 0.14f;
                    AppendQuad(rvLines, riLines,
                               roadPt(x0 - right.x * lw, z0 - right.y * lw, 0.19f),
                               roadPt(x0 + right.x * lw, z0 + right.y * lw, 0.19f),
                               roadPt(x1 + right.x * lw, z1 + right.y * lw, 0.19f),
                               roadPt(x1 - right.x * lw, z1 - right.y * lw, 0.19f),
                               {0, 1, 0}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cWhite);
                }
                distAccum += segLen / subs;
            }
        }
    }

    // Authentic yellow/black Algerian "dodanes" (speedbumps)
    for (const auto& sb : world_.GetSpeedBumps())
    {
        const float yaw = std::atan2(sb.dirXZ.x, sb.dirXZ.y);
        const Vec2 right{-sb.dirXZ.y, sb.dirXZ.x};
        constexpr int stripes = 8;
        const float sw = sb.widthM / stripes;
        for (int i = 0; i < stripes; ++i)
        {
            const float off = -sb.widthM * 0.5f + (i + 0.5f) * sw;
            const float px = sb.center.x + right.x * off;
            const float pz = sb.center.z + right.y * off;
            const float py = world_.SampleTerrainHeight(px, pz) + 0.12f;
            if (i % 2 == 0)
                AppendBoxRaw(rvDodY, riDodY, {px, py, pz}, {sw * 0.98f, sb.heightM * 1.6f, sb.lengthM}, yaw, cYellow);
            else
                AppendBoxRaw(rvDodB, riDodB, {px, py, pz}, {sw * 0.98f, sb.heightM * 1.6f, sb.lengthM}, yaw, cBlack);
        }
    }

    // Authentic Casbah & Ketchaoua stone staircases ("droudj")
    for (const auto& st : world_.GetStaircases())
    {
        const float yaw = std::atan2(st.forwardXZ.x, st.forwardXZ.y);
        for (int i = 0; i < st.stepCount; ++i)
        {
            const float dist = (i + 0.5f) * st.stepRunM;
            const float px = st.bottomCenter.x + st.forwardXZ.x * dist;
            const float pz = st.bottomCenter.z + st.forwardXZ.y * dist;
            const float py = st.bottomCenter.y + (i + 0.5f) * st.stepRiseM;
            AppendBoxRaw(rvStair, riStair, {px, py, pz},
                         {st.widthM, st.stepRiseM * 1.15f, st.stepRunM * 1.08f}, yaw, cStone);
        }
    }

    if (!riAsph.empty())
    {
        auto b = UploadRawBatch(rvAsph, riAsph);
        b.texSlot = TEX_ASPHALT;
        b.roughness = 0.80f;
        b.baseLinear = {0.82f, 0.84f, 0.88f};
        meshRoads_.batches.push_back(b);
    }
    if (!riCurb.empty())
    {
        auto b = UploadRawBatch(rvCurb, riCurb);
        b.roughness = 0.85f;
        meshRoads_.batches.push_back(b);
    }
    if (!riLines.empty())
    {
        auto b = UploadRawBatch(rvLines, riLines);
        b.roughness = 0.52f;
        b.emissive = {0.06f, 0.06f, 0.06f};
        meshRoads_.batches.push_back(b);
    }
    if (!riDodY.empty())
    {
        auto b = UploadRawBatch(rvDodY, riDodY);
        b.roughness = 0.45f;
        meshRoads_.batches.push_back(b);
    }
    if (!riDodB.empty())
    {
        auto b = UploadRawBatch(rvDodB, riDodB);
        b.roughness = 0.78f;
        meshRoads_.batches.push_back(b);
    }
    if (!riStair.empty())
    {
        auto b = UploadRawBatch(rvStair, riStair);
        b.roughness = 0.84f;
        meshRoads_.batches.push_back(b);
    }

    // 3. Monumental Landmarks & Authentic Algerian Architecture (shared AssetForge C++20 builders!)
    meshMaqam_     = UploadSceneModel(AssetForge::BuildMaqamEchahid());
    meshMosque_    = UploadSceneModel(AssetForge::BuildAlgiersMosque());
    meshKetchaoua_ = UploadSceneModel(AssetForge::BuildKetchaouaMosque());
    meshDjamaa_    = UploadSceneModel(AssetForge::BuildDjamaaElDjazair());
    meshHaussmann_ = UploadSceneModel(AssetForge::BuildAlgiersHaussmannBuilding(false));
    meshCafe_      = UploadSceneModel(AssetForge::BuildAlgiersHaussmannBuilding(true));
    meshCasbah_    = UploadSceneModel(AssetForge::BuildAlgiersCasbahHouse());
    meshPalm_      = UploadSceneModel(AssetForge::BuildPropPalmTree());
    meshLamp_      = UploadSceneModel(AssetForge::BuildPropLamppost());
}

void NativeEngine::BuildCharacterAndVehicleMeshes()
{
    meshTmax_ = UploadSceneModel(AssetForge::BuildYamahaTMAX560(), 0.78f);
    meshCars_.clear();
    meshCars_.reserve(carCatalog_.size());
    for (const auto& spec : carCatalog_)
    {
        meshCars_.push_back(UploadSceneModel(AssetForge::BuildAlgerianCar(spec), 0.92f));
    }
    meshKrondari_ = UploadSceneModel(AssetForge::BuildWeaponKrondari(), 0.2f);
    meshPistol_   = UploadSceneModel(AssetForge::BuildWeaponPistol9mm(), 0.1f);
}

void NativeEngine::BuildProceduralPropsAndDecals()
{
    palms_.clear();
    lamps_.clear();
    dumpsters_.clear();
    signs_.clear();
    decals_.clear();

    // Palms ringing Maqam Echahid esplanade & Jardin d'Essai promenade
    for (int i = 0; i < 16; ++i)
    {
        const float ang = i * (Core::kTwoPi / 16.0f);
        const float r = 56.0f;
        const float x = std::cos(ang) * r;
        const float z = std::sin(ang) * r;
        // Leave clear view avenue directly South (+Z) where hero spawns
        if (z > 32.0f && std::abs(x) < 28.0f) continue;
        palms_.push_back({{x, world_.SampleTerrainHeight(x, z), z}, ang * 1.7f, 0.95f + 0.18f * (i % 3)});
    }
    // Iconic Jardin d'Essai palm tree avenue (North-East descending toward Algiers Bay)
    for (int i = 0; i < 18; ++i)
    {
        const float z = -110.0f - i * 13.5f;
        for (int s = -1; s <= 1; s += 2)
        {
            const float x = 148.0f + s * 11.5f;
            palms_.push_back({{x, world_.SampleTerrainHeight(x, z), z}, i * 0.7f, 1.12f});
        }
    }

    // Boulevard lampposts, Algiers green dumpsters, and bilingual blue road signs along road splines
    for (const auto& road : world_.GetRoads())
    {
        const size_t n = road.waypoints.size();
        for (size_t i = 0; i < n; ++i)
        {
            const auto& wa = road.waypoints[i];
            const auto& wb = road.waypoints[(i + 1) % n];
            const Vec2 d = Vec2{wb.pos.x - wa.pos.x, wb.pos.z - wa.pos.z}.Normalized();
            const Vec2 r{-d.y, d.x};
            const float yaw = std::atan2(d.x, -d.y);
            const float px = wa.pos.x + r.x * (wa.halfWidthM + 1.15f);
            const float pz = wa.pos.z + r.y * (wa.halfWidthM + 1.15f);
            lamps_.push_back({{px, world_.SampleTerrainHeight(px, pz), pz}, yaw, 1.0f});
            if (i % 3 == 0)
            {
                const float dx = wa.pos.x - r.x * (wa.halfWidthM + 1.35f);
                const float dz = wa.pos.z - r.y * (wa.halfWidthM + 1.35f);
                dumpsters_.push_back({{dx, world_.SampleTerrainHeight(dx, dz), dz}, yaw, 1.0f});
            }
            if (i % 4 == 1)
            {
                const float sx = wa.pos.x - r.x * (wa.halfWidthM + 1.15f);
                const float sz = wa.pos.z - r.y * (wa.halfWidthM + 1.15f);
                signs_.push_back({{sx, world_.SampleTerrainHeight(sx, sz), sz}, yaw, 1.0f});
            }
        }
    }

    // High-resolution REAL Algerian graffiti murals, Maghrebi Zellige & Cafe El Bahdja storefront decals
    // placed directly on building facades around Maqam Echahid, Belcourt, Casbah & mosques!
    for (const auto& bp : world_.GetBuildings())
    {
        const float yBase = world_.SampleTerrainHeight(bp.position.x, bp.position.z);
        const Mat4 bm = Mat4::TransformModel({bp.position.x, yBase, bp.position.z}, bp.yawRad);

        if (bp.archetype == Core::BuildingArchetype::CafeElBahdjaCorner ||
            bp.archetype == Core::BuildingArchetype::HanoutGroceryBlock)
        {
            // Authentic Cafe El Bahdja & حانوت textured storefront across front facade!
            const Mat4 m = bm * Mat4::Translate({0.0f, 2.05f, 5.75f}) * Mat4::Scale({11.8f, 3.7f, 1.0f});
            decals_.push_back({m, TEX_CAFE_SHOP, 0.58f, 0.05f, {0.08f, 0.07f, 0.05f}});
        }
        if (bp.archetype == Core::BuildingArchetype::NeighborhoodMosque)
        {
            // Crisp Maghrebi Zellige geometric ceramic frieze on mosque front & side!
            decals_.push_back({bm * Mat4::Translate({0.0f, 3.8f, 8.92f}) * Mat4::Scale({10.5f, 2.6f, 1.0f}),
                               TEX_ZELLIGE, 0.32f, 0.08f, {0, 0, 0}});
        }
        if (bp.hasGraffitiWall)
        {
            const int gSlot = (bp.graffitiVariant % 2 == 0) ? TEX_GRAFFITI_1 : TEX_GRAFFITI_2;
            const float halfX = (bp.archetype == Core::BuildingArchetype::CasbahTerracedHouse) ? 4.82f : 8.14f;
            const Mat4 sideM = bm * Mat4::Translate({halfX, 2.55f, 0.0f}) * Mat4::RotateY(Core::kHalfPi) *
                               Mat4::Scale({7.6f, 3.9f, 1.0f});
            decals_.push_back({sideM, gSlot, 0.78f, 0.0f, {0.03f, 0.03f, 0.03f}});
        }
    }

    // Two prominent showcase mural walls right beside the Riadh El Feth entrance so players see iconic art immediately!
    const float yM1 = world_.SampleTerrainHeight(-27.0f, 26.0f);
    decals_.push_back({Mat4::TransformModel({-27.0f, yM1 + 2.4f, 26.0f}, DegToRad(34.0f), {8.8f, 4.4f, 1.0f}),
                       TEX_GRAFFITI_1, 0.72f, 0.0f, {0.04f, 0.04f, 0.04f}});
    const float yM2 = world_.SampleTerrainHeight(27.0f, 26.0f);
    decals_.push_back({Mat4::TransformModel({27.0f, yM2 + 2.4f, 26.0f}, DegToRad(-34.0f), {8.8f, 4.4f, 1.0f}),
                       TEX_GRAFFITI_2, 0.72f, 0.0f, {0.04f, 0.04f, 0.04f}});
    // Cafe El Bahdja banner wall & Zellige showcase plinth on esplanade flank
    const float yC1 = world_.SampleTerrainHeight(-34.0f, 14.0f);
    decals_.push_back({Mat4::TransformModel({-34.0f, yC1 + 2.3f, 14.0f}, DegToRad(52.0f), {9.2f, 4.2f, 1.0f}),
                       TEX_CAFE_SHOP, 0.55f, 0.0f, {0.06f, 0.05f, 0.03f}});
    const float yZ1 = world_.SampleTerrainHeight(34.0f, 14.0f);
    decals_.push_back({Mat4::TransformModel({34.0f, yZ1 + 2.3f, 14.0f}, DegToRad(-52.0f), {8.2f, 4.2f, 1.0f}),
                       TEX_ZELLIGE, 0.30f, 0.08f, {0.02f, 0.03f, 0.02f}});
}

void NativeEngine::Resize(int width, int height)
{
    viewW_ = std::max(width, 1);
    viewH_ = std::max(height, 1);
}

void NativeEngine::SetQuality(int qualityLevel)
{
    quality_ = static_cast<GraphicsQuality>(Clamp(qualityLevel, 0, 2));
    if (glReady_)
    {
        const int target = (quality_ == GraphicsQuality::Medium) ? 768
                         : (quality_ == GraphicsQuality::High)   ? 1024 : 1536;
        if (target != shadowSize_) BuildShadowFBO(target);
    }
}

void NativeEngine::SetTimeOfDay(int preset)
{
    timePreset_ = static_cast<TimeOfDayPreset>(preset % 3);
}

void NativeEngine::SetPaused(bool paused)
{
    paused_ = paused;
}

void NativeEngine::SetMoveStick(float x, float y)
{
    std::lock_guard<std::mutex> lk(inputMtx_);
    input_.moveX = Clamp(x, -1.0f, 1.0f);
    input_.moveY = Clamp(y, -1.0f, 1.0f);
}

void NativeEngine::SetDrivingControls(float throttle, float brake, float steer, bool handbrake, bool wheelie)
{
    std::lock_guard<std::mutex> lk(inputMtx_);
    input_.throttle = Clamp(throttle, 0.0f, 1.0f);
    input_.brake = Clamp(brake, 0.0f, 1.0f);
    input_.steer = Clamp(steer, -1.0f, 1.0f);
    input_.handbrake = handbrake;
    input_.wheelie = wheelie;
}

void NativeEngine::SetHoldFlags(bool sprint, bool attack, bool aim, bool jump)
{
    std::lock_guard<std::mutex> lk(inputMtx_);
    input_.sprint = sprint;
    input_.attack = attack;
    input_.aim = aim;
    input_.jump = jump;
}

void NativeEngine::AddCameraDrag(float dxPixels, float dyPixels)
{
    std::lock_guard<std::mutex> lk(inputMtx_);
    input_.pendingCamDeltaX += dxPixels;
    input_.pendingCamDeltaY += dyPixels;
}

void NativeEngine::TriggerAction(int actionId, int param)
{
    std::lock_guard<std::mutex> lk(inputMtx_);
    switch (actionId)
    {
        case 1: input_.pulseMountToggle = true; break;
        case 2: input_.pulseSmokeToggle = true; break;
        case 3: input_.pulseSmokePuff   = true; break;
        case 4: input_.pendingWeaponSlot = param; break; // 0=unarmed, 1=krondari, 2=pistol
        case 5: input_.pulseReload      = true; break;
        case 6: input_.pulseHorn        = true; break;
        case 7: input_.pulseGreet       = true; break;
        case 8: input_.pulseNextVehicle = true; break;
        case 9: input_.pulseNextLacoste = true; break;
        case 10: input_.pulseNextTime   = true; break;
        case 11: input_.pulseNextDistrict = true; break;
        default: break;
    }
}

void NativeEngine::PushAudio(AudioEventCode code)
{
    if (code == AE_NONE) return;
    if (audioQueue_.size() < 48)
    {
        audioQueue_.push_back(static_cast<int>(code));
    }
}

int NativeEngine::DrainAudioEvents(int* outBuf, int maxCount)
{
    std::lock_guard<std::mutex> lk(inputMtx_);
    const int n = std::min(maxCount, static_cast<int>(audioQueue_.size()));
    for (int i = 0; i < n; ++i) outBuf[i] = audioQueue_[static_cast<size_t>(i)];
    audioQueue_.erase(audioQueue_.begin(), audioQueue_.begin() + n);
    return n;
}

int NativeEngine::CopyHudTelemetry(float* outBuf, int maxFloats) const
{
    std::lock_guard<std::mutex> lk(hudMtx_);
    const int n = std::min(maxFloats, static_cast<int>(hudSnapshot_.size()));
    if (n > 0) std::memcpy(outBuf, hudSnapshot_.data(), static_cast<size_t>(n) * sizeof(float));
    return n;
}

std::string NativeEngine::GetActivePlateString() const
{
    std::lock_guard<std::mutex> lk(hudMtx_);
    return activePlateStr_;
}

std::string NativeEngine::GetActiveVehicleNameAr() const
{
    std::lock_guard<std::mutex> lk(hudMtx_);
    return activeVehNameAr_;
}

std::string NativeEngine::GetLastInitError() const
{
    return lastError_;
}

void NativeEngine::MountNearestOrExit()
{
    if (activeVehicleIdx_ == 0)
    {
        // Dismount Yamaha TMAX 560 gracefully on the left side
        const auto& ts = tmax_.GetState();
        const Vec3 left{-std::cos(ts.yawRad), 0.0f, -std::sin(ts.yawRad)};
        hero_.BeginDismountVehicle(ts.position + left * 1.45f, world_);
        hero_.MutableState().yawRad = ts.yawRad;
        activeVehicleIdx_ = -1;
        return;
    }
    if (activeVehicleIdx_ >= 1 && activeVehicleIdx_ <= static_cast<int>(cars_.size()))
    {
        const auto& cs = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState();
        const Vec3 left{-std::cos(cs.yawRad), 0.0f, -std::sin(cs.yawRad)};
        hero_.BeginDismountVehicle(cs.position + left * 2.05f, world_);
        hero_.MutableState().yawRad = cs.yawRad;
        activeVehicleIdx_ = -1;
        return;
    }

    // On foot: mount closest vehicle within 6.5m!
    if (nearVehicleIdx_ >= 0 && nearVehicleDist_ < 6.5f)
    {
        activeVehicleIdx_ = nearVehicleIdx_;
        if (activeVehicleIdx_ == 0)
        {
            hero_.BeginMountVehicle(0, true);
            camYawRad_ = tmax_.GetState().yawRad;
            PushAudio(AE_TMAX_BEEP);
            PushAudio(AE_VOICE_MOUNT_TMAX);
        }
        else
        {
            hero_.BeginMountVehicle(activeVehicleIdx_, false);
            camYawRad_ = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().yawRad;
            PushAudio(AE_HORN_DZ);
            PushAudio(AE_VOICE_ENTER_CAR);
        }
    }
}

void NativeEngine::CycleAndMountNextVehicle()
{
    const Vec3 curPos = (activeVehicleIdx_ == -1) ? hero_.GetState().position
                      : (activeVehicleIdx_ == 0)  ? tmax_.GetState().position
                      : cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().position;
    const float curYaw = (activeVehicleIdx_ == -1) ? hero_.GetState().yawRad
                       : (activeVehicleIdx_ == 0)  ? tmax_.GetState().yawRad
                       : cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().yawRad;

    const int nextIdx = (activeVehicleIdx_ + 1) % (1 + static_cast<int>(cars_.size()));
    activeVehicleIdx_ = nextIdx;
    if (nextIdx == 0)
    {
        tmax_.Reset(curPos, curYaw, world_);
        hero_.BeginMountVehicle(0, true);
        PushAudio(AE_TMAX_BEEP);
        PushAudio(AE_VOICE_MOUNT_TMAX);
    }
    else
    {
        auto& car = cars_[static_cast<size_t>(nextIdx - 1)];
        car.Reset(curPos, curYaw, world_);
        hero_.BeginMountVehicle(nextIdx, false);
        PushAudio(AE_HORN_DZ);
        PushAudio(AE_VOICE_ENTER_CAR);
    }
    camYawRad_ = curYaw;
}

void NativeEngine::TeleportToDistrict(int idx)
{
    struct Spot { float x, z, yawDeg; AudioEventCode voice; };
    const Spot spots[5] = {
        {   0.0f,   46.5f,   0.0f, AE_VOICE_MAQAM  }, // 0: Maqam Echahid / Riadh El Feth
        {-165.0f, -206.0f,   0.0f, AE_VOICE_CASBAH }, // 1: Ketchaoua Mosque 23-step stairs & Casbah!
        {-115.0f,  -55.0f,  35.0f, AE_VOICE_CAFE   }, // 2: Belouizdad / Belcourt sloped boulevard
        { 148.0f, -145.0f,   0.0f, AE_VOICE_HAMMA  }, // 3: Jardin d'Essai palm promenade (Algiers Bay vista!)
        {  96.0f,   92.0f, -45.0f, AE_VOICE_MOSQUE }, // 4: El Madania heights overlooking memorial & mosque
    };
    const Spot& sp = spots[idx % 5];
    const float y = world_.SampleTerrainHeight(sp.x, sp.z);
    const float yaw = DegToRad(sp.yawDeg);
    if (activeVehicleIdx_ == -1)
    {
        hero_.Reset({sp.x, y, sp.z}, yaw, world_);
        hero_.MutableState().outfit = GetLacostePreset(currentLacostePreset_);
        // Bring TMAX & Yellow Taxi nearby if convenient
        tmax_.Reset({sp.x + 3.6f, y, sp.z - 4.0f}, yaw - 0.5f, world_);
    }
    else if (activeVehicleIdx_ == 0)
    {
        tmax_.Reset({sp.x, y, sp.z}, yaw, world_);
    }
    else
    {
        cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].Reset({sp.x, y, sp.z}, yaw, world_);
    }
    camYawRad_ = yaw;
    PushAudio(sp.voice);
}

void NativeEngine::StepSimulation(float dt)
{
    TouchInputState in;
    {
        std::lock_guard<std::mutex> lk(inputMtx_);
        in = input_;
        input_.pulseMountToggle = false;
        input_.pulseSmokeToggle = false;
        input_.pulseSmokePuff = false;
        input_.pulseReload = false;
        input_.pulseHorn = false;
        input_.pulseGreet = false;
        input_.pulseNextVehicle = false;
        input_.pulseNextLacoste = false;
        input_.pulseNextTime = false;
        input_.pulseNextDistrict = false;
        input_.pendingWeaponSlot = -1;
        input_.pendingCamDeltaX = 0.0f;
        input_.pendingCamDeltaY = 0.0f;
    }

    worldTimeS_ += dt;
    voiceCooldownS_ = std::max(0.0f, voiceCooldownS_ - dt);
    fastTmaxVoiceCooldownS_ = std::max(0.0f, fastTmaxVoiceCooldownS_ - dt);
    wheelieVoiceCooldownS_ = std::max(0.0f, wheelieVoiceCooldownS_ - dt);
    camShake_ = ExpDecay(camShake_, 0.0f, 11.0f, dt);

    if (!playedIntroVoice_ && worldTimeS_ > 0.9f)
    {
        playedIntroVoice_ = true;
        PushAudio(AE_VOICE_START);
        voiceCooldownS_ = 7.0f;
    }

    // Apply touch camera drag (smooth sensitivity)
    if (std::abs(in.pendingCamDeltaX) > 0.01f || std::abs(in.pendingCamDeltaY) > 0.01f)
    {
        camYawRad_ += in.pendingCamDeltaX * 0.0048f;
        camPitchRad_ = Clamp(camPitchRad_ + in.pendingCamDeltaY * 0.0038f, -0.18f, 1.08f);
        camDragIdleTimer_ = 0.0f;
    }
    else
    {
        camDragIdleTimer_ += dt;
    }

    if (in.pulseNextLacoste)
    {
        currentLacostePreset_ = (currentLacostePreset_ + 1) & 3;
        hero_.MutableState().outfit = GetLacostePreset(currentLacostePreset_);
    }
    if (in.pulseNextTime)
    {
        timePreset_ = static_cast<TimeOfDayPreset>((static_cast<int>(timePreset_) + 1) % 3);
    }
    if (in.pulseNextDistrict)
    {
        currentDistrictTeleport_ = (currentDistrictTeleport_ + 1) % 5;
        TeleportToDistrict(currentDistrictTeleport_);
    }
    if (in.pulseNextVehicle)
    {
        CycleAndMountNextVehicle();
    }
    if (in.pulseMountToggle)
    {
        MountNearestOrExit();
    }
    if (in.pulseGreet)
    {
        PushAudio(AE_VOICE_GREET);
    }

    // Step Hero Core (handles locomotion, smoking, 3D curl-noise smoke, Krondari 3-click, 9mm ballistics!)
    Core::HeroInput hi{};
    hi.moveForward = in.moveY;
    hi.moveRight   = in.moveX;
    hi.cameraYawRad = camYawRad_;
    hi.cameraPitchRad = camPitchRad_;
    hi.sprint = in.sprint;
    hi.jumpPressed = in.jump;
    hi.toggleSmoke = in.pulseSmokeToggle;
    hi.takePuffPressed = in.pulseSmokePuff;
    hi.primaryAttack = in.attack;
    hi.aimOrHeavy = in.aim;
    hi.reloadPressed = in.pulseReload;
    hi.requestWeaponSlot = in.pendingWeaponSlot;

    Core::SmokingEvents smEv{};
    Core::CombatEvents cbEv{};
    hero_.Step(hi, world_, dt, smEv, cbEv);

    if (smEv.lighterSparkTriggered)
    {
        PushAudio(AE_LIGHTER_FLICK);
        // Spawn bright golden flint sparks right near hero's hand!
        const Vec3 tip = hero_.GetState().smoking.tipWorldPos;
        for (int k = 0; k < 7; ++k)
        {
            FxParticle p;
            p.pos = tip;
            p.vel = {RandRange(fxRng_, -1.2f, 1.2f), RandRange(fxRng_, 0.4f, 1.8f), RandRange(fxRng_, -1.2f, 1.2f)};
            p.color = {1.0f, 0.72f, 0.18f};
            p.alpha = 1.0f; p.size = 0.032f; p.grow = -0.05f;
            p.life = RandRange(fxRng_, 0.16f, 0.34f); p.softness = 2.0f; p.additive = true;
            fxParticles_.push_back(p);
        }
    }
    if (smEv.lighterFlameIgnited && voiceCooldownS_ <= 0.0f)
    {
        PushAudio(AE_VOICE_SMOKE);
        voiceCooldownS_ = 8.0f;
    }
    if (smEv.inhaleStarted) PushAudio(AE_SMOKE_INHALE);
    if (smEv.exhaleStarted)
    {
        PushAudio(AE_SMOKE_EXHALE);
        if (voiceCooldownS_ <= 0.0f && fxRng_.NextFloat01() < 0.35f)
        {
            PushAudio(AE_VOICE_EXHALE);
            voiceCooldownS_ = 12.0f;
        }
    }

    if (cbEv.krondariRatchetClick)
    {
        PushAudio(AE_KRONDARI_CLICK);
        if (cbEv.krondariClickIndex == 3 && voiceCooldownS_ <= 0.0f)
        {
            PushAudio(AE_VOICE_KRONDARI);
            voiceCooldownS_ = 9.0f;
        }
    }
    if (cbEv.meleeWhoosh) PushAudio(AE_KRONDARI_SLASH);
    if (cbEv.hasMeleeHitFrame)
    {
        // Crisp steel glint spark along Krondari slash arc
        const Vec3 hp = cbEv.lastMelee.origin + cbEv.lastMelee.forward * 1.05f;
        for (int k = 0; k < 5; ++k)
        {
            FxParticle p;
            p.pos = hp;
            p.vel = {RandRange(fxRng_, -1.4f, 1.4f), RandRange(fxRng_, 0.2f, 1.2f), RandRange(fxRng_, -1.4f, 1.4f)};
            p.color = {0.95f, 0.98f, 1.0f};
            p.alpha = 0.9f; p.size = 0.05f; p.life = 0.14f; p.softness = 1.9f; p.additive = true;
            fxParticles_.push_back(p);
        }
    }
    if (in.pendingWeaponSlot == 2 && voiceCooldownS_ <= 0.0f)
    {
        PushAudio(AE_VOICE_PISTOL);
        voiceCooldownS_ = 9.0f;
    }
    if (cbEv.pistolFired)
    {
        PushAudio(AE_PISTOL_SHOT);
        camShake_ = std::min(0.28f, camShake_ + 0.14f);
        BulletTracer tr;
        tr.start = cbEv.lastShot.origin;
        tr.end = cbEv.lastShot.origin + cbEv.lastShot.direction * 48.0f;
        tr.age = 0.0f; tr.life = 0.08f;
        tracers_.push_back(tr);
        // Gunpowder puff from 9mm muzzle
        FxParticle mp;
        mp.pos = tr.start + cbEv.lastShot.direction * 0.18f;
        mp.vel = cbEv.lastShot.direction * 2.2f + Vec3{0, 0.6f, 0};
        mp.color = {0.86f, 0.88f, 0.92f};
        mp.alpha = 0.58f; mp.size = 0.11f; mp.grow = 0.55f; mp.life = 0.55f; mp.softness = 1.3f;
        fxParticles_.push_back(mp);
    }
    if (cbEv.pistolReloadStart)
    {
        PushAudio(AE_PISTOL_RELOAD);
        if (voiceCooldownS_ <= 0.0f)
        {
            PushAudio(AE_VOICE_RELOAD);
            voiceCooldownS_ = 7.0f;
        }
    }
    if (cbEv.casingBounced) PushAudio(AE_CASING_CLINK);

    // Combine touch steering pad + joystick so players can steer either way smoothly!
    const float combSteer = Clamp(in.steer + in.moveX, -1.0f, 1.0f);
    const float combThrot = Clamp(std::max(in.throttle, std::max(0.0f, in.moveY)), 0.0f, 1.0f);
    const float combBrake = Clamp(std::max(in.brake, std::max(0.0f, -in.moveY)), 0.0f, 1.0f);

    Core::VehicleControlInput vIn{};
    vIn.throttle = combThrot;
    vIn.brake = combBrake;
    vIn.steer = combSteer;
    vIn.handbrake = in.handbrake;
    vIn.wheelieLean = in.wheelie;
    vIn.horn = in.pulseHorn;
    vIn.headlights = (timePreset_ != TimeOfDayPreset::Midday) ? true : true;

    const Core::VehicleControlInput parkedIn{0.0f, 0.85f, 0.0f, true, false, false, false, false, false};

    // Step Yamaha TMAX 560
    tmax_.Step((activeVehicleIdx_ == 0) ? vIn : parkedIn, world_, dt);
    if (activeVehicleIdx_ == 0)
    {
        const auto& ts = tmax_.GetState();
        hero_.MutableState().position = ts.position + Vec3{0, 0.82f, 0};
        hero_.MutableState().yawRad = ts.yawRad;
        if (in.pulseHorn) PushAudio(AE_TMAX_BEEP);
        if (ts.collidedThisStep && ts.impactSpeedMs > 5.0f)
        {
            PushAudio(AE_CRASH);
            camShake_ = std::min(0.45f, ts.impactSpeedMs * 0.03f);
            if (voiceCooldownS_ <= 0.0f) { PushAudio(AE_VOICE_CRASH); voiceCooldownS_ = 8.0f; }
        }
        if (RadToDeg(ts.wheelieAngleRad) > 13.0f && wheelieVoiceCooldownS_ <= 0.0f)
        {
            PushAudio(AE_VOICE_WHEELIE);
            wheelieVoiceCooldownS_ = 14.0f;
        }
        if (ts.speedKmh > 120.0f && fastTmaxVoiceCooldownS_ <= 0.0f)
        {
            PushAudio(AE_VOICE_FAST_TMAX);
            fastTmaxVoiceCooldownS_ = 16.0f;
        }
    }

    // Step all 7 Algerian cars
    for (size_t i = 0; i < cars_.size(); ++i)
    {
        const bool driven = (activeVehicleIdx_ == static_cast<int>(i + 1));
        cars_[i].Step(driven ? vIn : parkedIn, world_, dt);
        if (driven)
        {
            const auto& cs = cars_[i].GetState();
            hero_.MutableState().position = cs.position + Vec3{0, 0.9f, 0};
            hero_.MutableState().yawRad = cs.yawRad;
            if (in.pulseHorn)
            {
                PushAudio(AE_HORN_DZ);
                if (voiceCooldownS_ <= 0.0f && fxRng_.NextFloat01() < 0.45f)
                {
                    PushAudio(AE_VOICE_HONK_REACT);
                    voiceCooldownS_ = 10.0f;
                }
            }
            if (cs.collidedThisStep && cs.impactSpeedMs > 5.5f)
            {
                PushAudio(AE_CRASH);
                camShake_ = std::min(0.55f, cs.impactSpeedMs * 0.035f);
                if (voiceCooldownS_ <= 0.0f) { PushAudio(AE_VOICE_CRASH); voiceCooldownS_ = 8.0f; }
            }
            // Spawn crisp white tire smoke during handbrake drifts!
            if (cs.tireSqueal01 > 0.25f && cs.speedKmh > 14.0f)
            {
                driftSmokeAccum_ += dt * (12.0f + cs.tireSqueal01 * 18.0f);
                while (driftSmokeAccum_ >= 1.0f && fxParticles_.size() < 140)
                {
                    driftSmokeAccum_ -= 1.0f;
                    const Vec3 fwd{std::sin(cs.yawRad), 0, -std::cos(cs.yawRad)};
                    const Vec3 rgt{std::cos(cs.yawRad), 0,  std::sin(cs.yawRad)};
                    const float side = (fxRng_.NextFloat01() > 0.5f) ? 0.72f : -0.72f;
                    FxParticle p;
                    p.pos = cs.position - fwd * 1.25f + rgt * side + Vec3{0, 0.16f, 0};
                    p.vel = {RandRange(fxRng_, -0.8f, 0.8f), RandRange(fxRng_, 0.5f, 1.3f), RandRange(fxRng_, -0.8f, 0.8f)};
                    p.color = {0.90f, 0.92f, 0.95f};
                    p.alpha = 0.42f; p.size = 0.28f; p.grow = 1.15f; p.life = 1.05f; p.softness = 1.2f;
                    fxParticles_.push_back(p);
                }
            }
        }
    }

    // Nearest mountable vehicle query (for HUD "ركوب" button)
    nearVehicleIdx_ = -1;
    nearVehicleDist_ = 999.0f;
    const Vec3 pPos = hero_.GetState().position;
    if (activeVehicleIdx_ == -1)
    {
        auto consider = [&](int id, const Vec3& vpos)
        {
            const float d = LengthXZ(vpos - pPos);
            if (d < nearVehicleDist_) { nearVehicleDist_ = d; nearVehicleIdx_ = id; }
        };
        consider(0, tmax_.GetState().position);
        for (size_t i = 0; i < cars_.size(); ++i) consider(static_cast<int>(i + 1), cars_[i].GetState().position);
    }

    // Step 24 live AI Algiers traffic vehicles
    std::vector<int> honks;
    traffic_.Step(world_, pPos, dt, honks);
    if (!honks.empty())
    {
        for (int hid : honks)
        {
            for (const auto& ag : traffic_.GetAgents())
            {
                if (ag.id == hid && LengthXZ(ag.position - pPos) < 34.0f)
                {
                    PushAudio(AE_TRAFFIC_HONK);
                    break;
                }
            }
        }
    }

    // Maqam Echahid flickering eternal flame embers
    flameSparkAccum_ += dt * 7.5f;
    if (flameSparkAccum_ >= 1.0f && fxParticles_.size() < 150)
    {
        flameSparkAccum_ = 0.0f;
        const float my = world_.SampleTerrainHeight(0.0f, 0.0f);
        FxParticle f;
        f.pos = {RandRange(fxRng_, -0.45f, 0.45f), my + 2.3f, RandRange(fxRng_, -0.45f, 0.45f)};
        f.vel = {RandRange(fxRng_, -0.3f, 0.3f), RandRange(fxRng_, 1.8f, 3.2f), RandRange(fxRng_, -0.3f, 0.3f)};
        f.color = {1.0f, RandRange(fxRng_, 0.38f, 0.72f), 0.08f};
        f.alpha = 0.92f; f.size = 0.85f; f.grow = -0.7f; f.life = 0.85f; f.softness = 1.6f; f.additive = true;
        fxParticles_.push_back(f);
    }

    // Update FX particles & bullet tracers
    for (size_t i = 0; i < fxParticles_.size(); )
    {
        auto& p = fxParticles_[i];
        p.age += dt;
        if (p.age >= p.life) { fxParticles_[i] = fxParticles_.back(); fxParticles_.pop_back(); continue; }
        p.pos += p.vel * dt;
        p.size = std::max(0.01f, p.size + p.grow * dt);
        p.rot += dt * 1.1f;
        ++i;
    }
    for (size_t i = 0; i < tracers_.size(); )
    {
        tracers_[i].age += dt;
        if (tracers_[i].age >= tracers_[i].life) { tracers_[i] = tracers_.back(); tracers_.pop_back(); continue; }
        ++i;
    }

    // Contextual Algiers district announcement voice trigger
    const auto distNow = world_.QueryDistrict(pPos.x, pPos.z);
    if (distNow != lastAnnouncedDistrict_ && voiceCooldownS_ <= 0.0f)
    {
        lastAnnouncedDistrict_ = distNow;
        if (distNow == Core::AlgiersDistrict::CasbahLowerStairs) { PushAudio(AE_VOICE_CASBAH); voiceCooldownS_ = 16.0f; }
        else if (distNow == Core::AlgiersDistrict::ElHammaGarden) { PushAudio(AE_VOICE_HAMMA); voiceCooldownS_ = 16.0f; }
        else if (distNow == Core::AlgiersDistrict::BelouizdadBelcourt) { PushAudio(AE_VOICE_CAFE); voiceCooldownS_ = 16.0f; }
        else if (distNow == Core::AlgiersDistrict::RiadhElFeth) { PushAudio(AE_VOICE_MAQAM); voiceCooldownS_ = 20.0f; }
    }

    // Update smooth third-person camera
    UpdateCamera(dt);

    // Update thread-safe HUD & Minimap snapshot
    {
        std::lock_guard<std::mutex> lk(hudMtx_);
        auto& s = hudSnapshot_;
        const auto& hs = hero_.GetState();
        float spd = hs.speedMs * 3.6f;
        float rpm = 0.0f, leanDeg = 0.0f, wheelieDeg = 0.0f;
        int gear = 1;
        float tireSqueal = 0.0f;
        Vec3 pos = hs.position;
        float yaw = hs.yawRad;

        if (activeVehicleIdx_ == 0)
        {
            const auto& ts = tmax_.GetState();
            pos = ts.position; yaw = ts.yawRad;
            spd = ts.speedKmh; rpm = ts.engineRPM;
            leanDeg = RadToDeg(ts.leanRad);
            wheelieDeg = RadToDeg(ts.wheelieAngleRad);
            tireSqueal = ts.absActive ? 0.6f : 0.0f;
            activePlateStr_ = ts.plate.formatted;
            activeVehNameAr_ = "ياماها TMAX 560 Tech MAX";
        }
        else if (activeVehicleIdx_ >= 1)
        {
            const auto& cs = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState();
            const auto& sp = carCatalog_[static_cast<size_t>(activeVehicleIdx_ - 1)];
            pos = cs.position; yaw = cs.yawRad;
            spd = cs.speedKmh; rpm = cs.engineRPM;
            gear = cs.gear;
            leanDeg = RadToDeg(cs.bodyRollRad);
            tireSqueal = cs.tireSqueal01;
            activePlateStr_ = cs.plate.formatted;
            activeVehNameAr_ = sp.displayNameAr;
        }
        else
        {
            activeVehNameAr_ = (nearVehicleIdx_ == 0 && nearVehicleDist_ < 6.5f)
                ? "TMAX 560 قريب"
                : (nearVehicleIdx_ >= 1 && nearVehicleDist_ < 6.5f)
                    ? carCatalog_[static_cast<size_t>(nearVehicleIdx_ - 1)].displayNameAr
                    : "على الأقدام · Lacoste";
            activePlateStr_ = "الجزائر 16";
        }

        s[0]  = pos.x;
        s[1]  = pos.y;
        s[2]  = pos.z;
        s[3]  = yaw;
        s[4]  = spd;
        s[5]  = rpm;
        s[6]  = leanDeg;
        s[7]  = static_cast<float>(gear);
        s[8]  = (activeVehicleIdx_ == -1) ? 0.0f : (activeVehicleIdx_ == 0 ? 1.0f : 2.0f);
        s[9]  = static_cast<float>(activeVehicleIdx_);
        s[10] = static_cast<float>(nearVehicleIdx_);
        s[11] = nearVehicleDist_;
        s[12] = static_cast<float>(hs.arsenal.activeSlot);
        s[13] = static_cast<float>(hs.arsenal.pistolMagAmmo);
        s[14] = static_cast<float>(hs.arsenal.pistolReserveAmmo);
        s[15] = static_cast<float>(hs.smoking.state);
        s[16] = hs.smoking.cigaretteRemaining;
        s[17] = static_cast<float>(hs.smoking.cigarettesInPack);
        s[18] = static_cast<float>(distNow);
        s[19] = hs.health;
        s[20] = hs.stamina;
        s[21] = static_cast<float>(timePreset_);
        s[22] = static_cast<float>(quality_);
        s[23] = static_cast<float>(currentLacostePreset_);
        s[24] = wheelieDeg;
        s[25] = tireSqueal;
        s[26] = smoothedFps_;
        s[27] = camYawRad_;
        s[28] = static_cast<float>(hero_.GetSmokeParticles().size());
        s[29] = (hs.arsenal.actionState == Core::WeaponActionState::Reloading) ? 1.0f : 0.0f;

        // Pack 8 player-drivable vehicles (x, z) at indices [32..47]
        s[32] = tmax_.GetState().position.x;
        s[33] = tmax_.GetState().position.z;
        for (size_t i = 0; i < 7 && i < cars_.size(); ++i)
        {
            s[34 + i * 2 + 0] = cars_[i].GetState().position.x;
            s[34 + i * 2 + 1] = cars_[i].GetState().position.z;
        }
        // Pack up to 24 AI traffic vehicles (x, z) at indices [48..95]
        const auto& agents = traffic_.GetAgents();
        const size_t ac = std::min<size_t>(24, agents.size());
        s[30] = static_cast<float>(ac);
        for (size_t i = 0; i < ac; ++i)
        {
            s[48 + i * 2 + 0] = agents[i].position.x;
            s[48 + i * 2 + 1] = agents[i].position.z;
        }
    }
}

void NativeEngine::UpdateCamera(float dt)
{
    Vec3 focus = hero_.GetState().position + Vec3{0, 1.55f, 0};
    float dist = 4.6f;
    float desiredFov = 56.0f;
    float desiredPitch = camPitchRad_;

    if (activeVehicleIdx_ == 0)
    {
        const auto& ts = tmax_.GetState();
        focus = ts.position + Vec3{0, 1.25f, 0};
        dist = 4.8f + Clamp(ts.speedKmh / 160.0f, 0.0f, 1.0f) * 1.1f;
        desiredFov = Lerp(58.0f, 74.0f, Clamp(ts.speedKmh / 155.0f, 0.0f, 1.0f));
        if (camDragIdleTimer_ > 1.1f && ts.speedKmh > 3.0f)
        {
            camYawRad_ += WrapAngleDiff(ts.yawRad, camYawRad_) * Clamp(dt * 4.8f, 0.0f, 1.0f);
        }
    }
    else if (activeVehicleIdx_ >= 1)
    {
        const auto& cs = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState();
        focus = cs.position + Vec3{0, 1.55f, 0};
        dist = 6.7f + Clamp(cs.speedKmh / 180.0f, 0.0f, 1.0f) * 1.3f;
        desiredFov = Lerp(56.0f, 70.0f, Clamp(cs.speedKmh / 170.0f, 0.0f, 1.0f));
        if (camDragIdleTimer_ > 1.1f && cs.speedKmh > 3.0f)
        {
            camYawRad_ += WrapAngleDiff(cs.yawRad, camYawRad_) * Clamp(dt * 4.2f, 0.0f, 1.0f);
        }
    }
    else if (hero_.GetState().arsenal.isAimingADS)
    {
        const Vec3 rgt{std::cos(camYawRad_), 0, std::sin(camYawRad_)};
        focus = hero_.GetState().position + Vec3{0, 1.52f, 0} + rgt * 0.55f;
        dist = 2.15f;
        desiredFov = 42.0f;
    }
    else if (hero_.GetState().smoking.state == Core::SmokingState::LightingTip ||
             hero_.GetState().smoking.state == Core::SmokingState::Inhaling)
    {
        // Subtle cinematic pull-in while lighting the cigarette!
        dist = 3.55f;
    }

    const float cp = std::cos(desiredPitch);
    const float sp = std::sin(desiredPitch);
    const Vec3 back{-std::sin(camYawRad_) * cp, sp, std::cos(camYawRad_) * cp};
    Vec3 wantPos = focus + back * dist;

    // Keep camera strictly above terrain + generous floor margin
    const float gH = world_.SampleTerrainHeight(wantPos.x, wantPos.z);
    if (wantPos.y < gH + 0.9f) wantPos.y = gH + 0.9f;

    if (camShake_ > 0.002f)
    {
        wantPos.x += std::sin(worldTimeS_ * 67.0f) * camShake_;
        wantPos.y += std::cos(worldTimeS_ * 83.0f) * camShake_ * 0.7f;
    }

    camPos_ = {
        ExpDecay(camPos_.x, wantPos.x, 12.0f, dt),
        ExpDecay(camPos_.y, wantPos.y, 12.0f, dt),
        ExpDecay(camPos_.z, wantPos.z, 12.0f, dt)
    };
    camTarget_ = {
        ExpDecay(camTarget_.x, focus.x, 16.0f, dt),
        ExpDecay(camTarget_.y, focus.y, 16.0f, dt),
        ExpDecay(camTarget_.z, focus.z, 16.0f, dt)
    };
    camFovDeg_ = ExpDecay(camFovDeg_, desiredFov, 7.0f, dt);
}

void NativeEngine::RenderFrame(float dtSec)
{
    if (!glReady_) return;
    const float dt = Clamp(dtSec, 0.001f, 0.05f);
    smoothedFps_ = Lerp(smoothedFps_, 1.0f / std::max(dtSec, 0.002f), 0.08f);

    if (!paused_)
    {
        StepSimulation(dt);
    }

    // Configure vivid Mediterranean lighting for Midday / Golden Sunset / Algiers Night
    switch (timePreset_)
    {
        case TimeOfDayPreset::Midday:
            sunDir_      = Vec3{0.50f, 0.78f, 0.37f}.Normalized();
            sunColor_    = {3.05f, 2.88f, 2.52f};
            skyColor_    = {0.42f, 0.72f, 1.08f};
            bounceColor_ = {0.50f, 0.43f, 0.32f};
            fogColor_    = {0.48f, 0.80f, 1.02f};
            skyZenith_   = {0.03f, 0.28f, 0.86f};
            skyHorizon_  = {0.48f, 0.82f, 1.02f};
            sunDiscCol_  = {1.0f, 0.96f, 0.82f};
            fogStart_ = 190.0f; fogEnd_ = 980.0f;
            exposure_ = 0.92f; vibrance_ = 1.24f; nightFactor_ = 0.0f;
            break;
        case TimeOfDayPreset::GoldenSunset:
            sunDir_      = Vec3{-0.76f, 0.28f, -0.58f}.Normalized();
            sunColor_    = {3.45f, 1.72f, 0.72f};
            skyColor_    = {0.36f, 0.42f, 0.78f};
            bounceColor_ = {0.48f, 0.28f, 0.16f};
            fogColor_    = {0.82f, 0.46f, 0.28f};
            skyZenith_   = {0.08f, 0.16f, 0.52f};
            skyHorizon_  = {0.98f, 0.48f, 0.22f};
            sunDiscCol_  = {1.0f, 0.62f, 0.22f};
            fogStart_ = 140.0f; fogEnd_ = 820.0f;
            exposure_ = 1.02f; vibrance_ = 1.32f; nightFactor_ = 0.25f;
            break;
        case TimeOfDayPreset::AlgiersNight:
            sunDir_      = Vec3{-0.35f, 0.62f, -0.70f}.Normalized(); // Crisp Mediterranean moonlight
            sunColor_    = {0.48f, 0.64f, 1.05f};
            skyColor_    = {0.10f, 0.18f, 0.38f};
            bounceColor_ = {0.08f, 0.10f, 0.16f};
            fogColor_    = {0.04f, 0.08f, 0.18f};
            skyZenith_   = {0.008f, 0.018f, 0.065f};
            skyHorizon_  = {0.045f, 0.095f, 0.22f};
            sunDiscCol_  = {0.72f, 0.84f, 1.0f};
            fogStart_ = 110.0f; fogEnd_ = 680.0f;
            exposure_ = 1.28f; vibrance_ = 1.20f; nightFactor_ = 1.0f;
            break;
    }

    // Dynamic Point Light 0: Pistol muzzle flash > Lighter flame > Maqam eternal flame!
    const auto& hs = hero_.GetState();
    if (hs.arsenal.muzzleFlashTimerS > 0.0f)
    {
        const Vec3 fwd{std::sin(hs.yawRad), 0, -std::cos(hs.yawRad)};
        pt0Pos_ = hs.position + Vec3{0, 1.42f, 0} + fwd * 0.65f;
        pt0Rad_ = 14.0f;
        pt0Col_ = {6.5f, 4.2f, 1.6f};
    }
    else if (hs.smoking.lighterFlame01 > 0.05f)
    {
        pt0Pos_ = hs.smoking.tipWorldPos;
        pt0Rad_ = 5.5f;
        const float flick = 0.85f + 0.15f * std::sin(worldTimeS_ * 42.0f);
        pt0Col_ = Vec3{3.6f, 1.75f, 0.42f} * (hs.smoking.lighterFlame01 * flick);
    }
    else
    {
        pt0Pos_ = {0.0f, world_.SampleTerrainHeight(0, 0) + 3.2f, 0.0f};
        pt0Rad_ = 28.0f;
        const float flick = 0.88f + 0.12f * std::sin(worldTimeS_ * 14.0f);
        pt0Col_ = Vec3{2.4f, 1.15f, 0.25f} * flick * (0.4f + nightFactor_ * 1.4f);
    }

    // Dynamic Point Light 1: Driven vehicle LED headlight pool on Algiers asphalt (especially vivid at night!)
    if (activeVehicleIdx_ == 0)
    {
        const auto& ts = tmax_.GetState();
        const Vec3 fwd{std::sin(ts.yawRad), 0, -std::cos(ts.yawRad)};
        pt1Pos_ = ts.position + fwd * 9.5f + Vec3{0, 1.1f, 0};
        pt1Rad_ = 18.0f + nightFactor_ * 14.0f;
        pt1Col_ = Vec3{1.8f, 2.0f, 2.3f} * (0.25f + nightFactor_ * 1.6f);
    }
    else if (activeVehicleIdx_ >= 1)
    {
        const auto& cs = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState();
        const Vec3 fwd{std::sin(cs.yawRad), 0, -std::cos(cs.yawRad)};
        pt1Pos_ = cs.position + fwd * 11.5f + Vec3{0, 1.1f, 0};
        pt1Rad_ = 22.0f + nightFactor_ * 16.0f;
        pt1Col_ = Vec3{2.0f, 2.15f, 2.35f} * (0.25f + nightFactor_ * 1.7f);
    }
    else
    {
        pt1Rad_ = 0.0f;
    }

    // Shadow orthographic box snapped smoothly around active player position
    const Vec3 pPos = hs.position;
    const float shHalf = (quality_ == GraphicsQuality::Ultra4K) ? 95.0f : 72.0f;
    const Mat4 lightView = Mat4::LookAt(pPos + sunDir_ * 130.0f, pPos, {0, 1, 0});
    const Mat4 lightProj = Mat4::Ortho(-shHalf, shHalf, -shHalf, shHalf, 12.0f, 320.0f);
    const Mat4 lightVP = lightProj * lightView;

    if (shadowFbo_ != 0)
    {
        RenderShadowPass(lightVP);
    }

    // Main viewport pass
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, viewW_, viewH_);
    glClearColor(fogColor_.x, fogColor_.y, fogColor_.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float aspect = static_cast<float>(viewW_) / std::max(viewH_, 1);
    const Mat4 view = Mat4::LookAt(camPos_, camTarget_, {0, 1, 0});
    const Mat4 proj = Mat4::Perspective(camFovDeg_, aspect, 0.18f, 1650.0f);
    const Mat4 viewProj = proj * view;

    const Vec3 camFwd = (camTarget_ - camPos_).Normalized();
    const Vec3 camRight = camFwd.Cross({0, 1, 0}).Normalized();
    const Vec3 camUp = camRight.Cross(camFwd).Normalized();

    // 1. Sky Dome
    RenderSkyDome(camFwd, camRight, camUp, camFovDeg_, aspect);

    // 2. Main PBR World Pass
    glUseProgram(progPbr_);
    glUniformMatrix4fv(pbrLoc_.uViewProj, 1, GL_FALSE, viewProj.m);
    glUniformMatrix4fv(pbrLoc_.uLightVP, 1, GL_FALSE, lightVP.m);
    glUniform3f(pbrLoc_.uCamPos, camPos_.x, camPos_.y, camPos_.z);
    glUniform3f(pbrLoc_.uSunDir, sunDir_.x, sunDir_.y, sunDir_.z);
    glUniform3f(pbrLoc_.uSunColor, sunColor_.x, sunColor_.y, sunColor_.z);
    glUniform3f(pbrLoc_.uSkyColor, skyColor_.x, skyColor_.y, skyColor_.z);
    glUniform3f(pbrLoc_.uBounceColor, bounceColor_.x, bounceColor_.y, bounceColor_.z);
    glUniform3f(pbrLoc_.uFogColor, fogColor_.x, fogColor_.y, fogColor_.z);
    glUniform1f(pbrLoc_.uFogStart, fogStart_);
    glUniform1f(pbrLoc_.uFogEnd, fogEnd_);
    glUniform1f(pbrLoc_.uExposure, exposure_);
    glUniform1f(pbrLoc_.uVibrance, vibrance_);
    glUniform1f(pbrLoc_.uUseShadow, shadowFbo_ ? 1.0f : 0.0f);
    glUniform1f(pbrLoc_.uShadowTexel, 1.0f / std::max(shadowSize_, 1));
    glUniform4f(pbrLoc_.uPt0PosR, pt0Pos_.x, pt0Pos_.y, pt0Pos_.z, pt0Rad_);
    glUniform3f(pbrLoc_.uPt0Col, pt0Col_.x, pt0Col_.y, pt0Col_.z);
    glUniform4f(pbrLoc_.uPt1PosR, pt1Pos_.x, pt1Pos_.y, pt1Pos_.z, pt1Rad_);
    glUniform3f(pbrLoc_.uPt1Col, pt1Col_.x, pt1Col_.y, pt1Col_.z);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadowColorTex_);
    glUniform1i(pbrLoc_.uShadowMap, 1);
    glUniform1i(pbrLoc_.uAlbedoTex, 0);

    const float maxDrawDist = (quality_ == GraphicsQuality::Medium) ? 380.0f
                            : (quality_ == GraphicsQuality::High)   ? 540.0f : 720.0f;
    const float nightEmissive = 1.0f + nightFactor_ * 2.2f;

    // Terrain & draped roads/curbs/dodanes/stairs
    RenderPbrMesh(meshTerrain_, Mat4::Identity());
    RenderPbrMesh(meshRoads_, Mat4::Identity());

    // Iconic Landmarks (always drawn across the skyline!)
    RenderPbrMesh(meshMaqam_, Mat4::Translate({0, world_.SampleTerrainHeight(0, 0), 0}),
                  nullptr, false, nullptr, 1.0f + nightFactor_ * 3.0f);
    RenderPbrMesh(meshKetchaoua_, Mat4::Translate({-165.0f, world_.SampleTerrainHeight(-165.0f, -238.0f), -238.0f}),
                  nullptr, false, nullptr, nightEmissive);
    RenderPbrMesh(meshDjamaa_, Mat4::Translate({460.0f, 1.5f, -490.0f}),
                  nullptr, false, nullptr, nightEmissive);

    // Neighborhood buildings, mosques, Cafe El Bahdja & Casbah houses
    for (const auto& bp : world_.GetBuildings())
    {
        if (LengthXZ(bp.position - pPos) > maxDrawDist) continue;
        const float y = world_.SampleTerrainHeight(bp.position.x, bp.position.z);
        const Mat4 m = Mat4::TransformModel({bp.position.x, y, bp.position.z}, bp.yawRad);
        switch (bp.archetype)
        {
            case Core::BuildingArchetype::NeighborhoodMosque:
                RenderPbrMesh(meshMosque_, m, nullptr, false, nullptr, nightEmissive);
                break;
            case Core::BuildingArchetype::CafeElBahdjaCorner:
            case Core::BuildingArchetype::HanoutGroceryBlock:
                RenderPbrMesh(meshCafe_, m, nullptr, false, nullptr, nightEmissive);
                break;
            case Core::BuildingArchetype::CasbahTerracedHouse:
                RenderPbrMesh(meshCasbah_, m, nullptr, false, nullptr, nightEmissive);
                break;
            case Core::BuildingArchetype::KetchaouaLandmarkMosque:
                break; // Already placed above with exact coordinates
            case Core::BuildingArchetype::KioskNewsstand:
            {
                const Vec3 kt = SrgbColorToLin(ColorRGBA::FromSRGB8(24, 138, 174));
                RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 1.4f, 0}) * Mat4::Scale({3.6f, 2.8f, 2.6f}), &kt);
                const Vec3 kr = SrgbColorToLin(ColorRGBA::FromSRGB8(246, 206, 24));
                RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 2.95f, 0}) * Mat4::Scale({4.1f, 0.32f, 3.1f}), &kr);
                break;
            }
            default:
                RenderPbrMesh(meshHaussmann_, m, nullptr, false, nullptr, nightEmissive);
                break;
        }
    }

    // Textured Algerian Graffiti Murals, Zellige Panels & Cafe El Bahdja Storefronts!
    for (const auto& dq : decals_)
    {
        const Vec3 dp{dq.model.m[12], dq.model.m[13], dq.model.m[14]};
        if (LengthXZ(dp - pPos) > maxDrawDist * 0.75f) continue;
        // Backing wall panel for standalone esplanade showcase murals
        batchTexQuad_.texSlot = dq.texSlot;
        batchTexQuad_.roughness = dq.roughness;
        batchTexQuad_.metallic = dq.metallic;
        batchTexQuad_.emissive = dq.emissive * nightEmissive;
        RenderBatch(batchTexQuad_, dq.model);
    }
    // Concrete display plinth backing for the 4 esplanade showcase art walls
    const Vec3 cPlaster = SrgbColorToLin(ColorRGBA::FromSRGB8(242, 236, 224));
    auto drawShowcaseWall = [&](float x, float z, float yawDeg, float w, float h)
    {
        const float y = world_.SampleTerrainHeight(x, z);
        const Mat4 m = Mat4::TransformModel({x, y + h * 0.5f, z}, DegToRad(yawDeg)) *
                       Mat4::Translate({0, 0, -0.26f}) * Mat4::Scale({w + 0.4f, h + 0.35f, 0.44f});
        RenderBatch(batchUnitBox_, m, &cPlaster);
    };
    drawShowcaseWall(-27.0f, 26.0f,  34.0f, 8.8f, 4.4f);
    drawShowcaseWall( 27.0f, 26.0f, -34.0f, 8.8f, 4.4f);
    drawShowcaseWall(-34.0f, 14.0f,  52.0f, 9.2f, 4.2f);
    drawShowcaseWall( 34.0f, 14.0f, -52.0f, 8.2f, 4.2f);

    // Palms, lampposts, dumpsters & bilingual blue Algiers street signs
    const float propDist = maxDrawDist * 0.62f;
    for (const auto& p : palms_)
    {
        if (LengthXZ(p.pos - pPos) > propDist) continue;
        RenderPbrMesh(meshPalm_, Mat4::TransformModel(p.pos, p.yaw, {p.scale, p.scale, p.scale}));
    }
    for (const auto& l : lamps_)
    {
        if (LengthXZ(l.pos - pPos) > propDist * 0.8f) continue;
        RenderPbrMesh(meshLamp_, Mat4::TransformWorld(l.pos, l.yaw), nullptr, false, nullptr, 1.0f + nightFactor_ * 4.0f);
    }
    const Vec3 cDump = SrgbColorToLin(ColorRGBA::FromSRGB8(22, 118, 66));
    const Vec3 cLid  = SrgbColorToLin(ColorRGBA::FromSRGB8(28, 32, 38));
    for (const auto& d : dumpsters_)
    {
        if (LengthXZ(d.pos - pPos) > 160.0f) continue;
        const Mat4 m = Mat4::TransformWorld(d.pos, d.yaw);
        RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 0.58f, 0}) * Mat4::Scale({1.35f, 1.15f, 0.92f}), &cDump);
        RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 1.20f, 0}) * Mat4::Scale({1.42f, 0.14f, 0.98f}), &cLid);
    }
    const Vec3 cPole = SrgbColorToLin(ColorRGBA::FromSRGB8(165, 172, 180));
    const Vec3 cSign = SrgbColorToLin(ColorRGBA::FromSRGB8(10, 88, 188));
    for (const auto& sg : signs_)
    {
        if (LengthXZ(sg.pos - pPos) > 160.0f) continue;
        const Mat4 m = Mat4::TransformWorld(sg.pos, sg.yaw);
        RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 1.75f, 0}) * Mat4::Scale({0.09f, 3.5f, 0.09f}), &cPole);
        RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 3.15f, 0}) * Mat4::Scale({1.65f, 0.72f, 0.08f}), &cSign);
    }

    // Animated 3-color Algiers Traffic Signals synced with AlgiersTrafficSimulation!
    for (const auto& inter : traffic_.GetIntersections())
    {
        if (LengthXZ(inter.position - pPos) > 240.0f) continue;
        const float y = world_.SampleTerrainHeight(inter.position.x + 8.5f, inter.position.z + 8.5f);
        const Mat4 m = Mat4::Translate({inter.position.x + 8.5f, y, inter.position.z + 8.5f});
        RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 2.6f, 0}) * Mat4::Scale({0.18f, 5.2f, 0.18f}), &cLid);
        RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 4.9f, 0}) * Mat4::Scale({0.55f, 1.45f, 0.55f}), &cLid);

        const bool nsG = (inter.phase == Core::TrafficLightPhase::NorthSouthGreen);
        const bool nsA = (inter.phase == Core::TrafficLightPhase::NorthSouthAmber);
        const Vec3 sigCol = nsG ? Vec3{0.1f, 3.2f, 0.45f} : nsA ? Vec3{3.2f, 1.9f, 0.1f} : Vec3{3.4f, 0.18f, 0.14f};
        batchUnitBox_.emissive = sigCol;
        const float lampY = nsG ? 4.48f : nsA ? 4.90f : 5.32f;
        RenderBatch(batchUnitBox_, m * Mat4::Translate({0, lampY, 0}) * Mat4::Scale({0.62f, 0.30f, 0.62f}), &sigCol);
        batchUnitBox_.emissive = {0, 0, 0};
    }

    // Yamaha TMAX 560 Tech MAX + yellow Wilaya 16 motorcycle plate + LED brake glow!
    {
        const auto& ts = tmax_.GetState();
        const float totalPitch = ts.pitchRad + ts.wheelieAngleRad;
        const Mat4 tm = Mat4::TransformWorld(ts.position, ts.yawRad, totalPitch, ts.leanRad);
        RenderPbrMesh(meshTmax_, tm, nullptr, false, nullptr, ts.brakeLightOn ? 2.6f : (1.0f + nightFactor_ * 1.8f));

        // Crisp textured yellow Algerian TMAX rear plate (01656 / 926 16)
        batchTexQuad_.texSlot = TEX_PLATE_TMAX;
        batchTexQuad_.roughness = 0.28f;
        batchTexQuad_.emissive = {0.15f, 0.12f, 0.02f};
        RenderBatch(batchTexQuad_, tm * Mat4::Translate({0.0f, 0.58f, 1.07f}) * Mat4::RotateX(DegToRad(-18.0f)) *
                                   Mat4::Scale({0.29f, 0.21f, 1.0f}));

        // Render articulated Lacoste Hero seated on the TMAX leaning right with the bike!
        if (activeVehicleIdx_ == 0)
        {
            RenderArticulatedHero(true, tm * Mat4::Translate({0.0f, 0.72f, 0.18f}), false, nullptr);
        }
    }

    // All 7 Drivable Algerian Cars + Official White Front & Yellow Rear Wilaya 16 Plates!
    for (size_t i = 0; i < cars_.size(); ++i)
    {
        const auto& cs = cars_[i].GetState();
        const auto& sp = carCatalog_[i];
        if (LengthXZ(cs.position - pPos) > maxDrawDist) continue;
        const Mat4 cm = Mat4::TransformWorld(
            cs.position, cs.yawRad,
            cs.terrainPitchRad + cs.bodyPitchRad,
            cs.terrainRollRad + cs.bodyRollRad);
        RenderPbrMesh(meshCars_[i], cm, nullptr, false, nullptr,
                      cs.brakeLightsOn ? 2.4f : (1.0f + nightFactor_ * 1.9f));

        const float gCl = (sp.model == Core::AlgerianCarModel::DaciaSanderoStepway) ? 0.22f : 0.16f;
        // White Front Plate (faces -Z)
        batchTexQuad_.texSlot = TEX_PLATE_WHITE;
        batchTexQuad_.roughness = 0.25f;
        batchTexQuad_.emissive = {0.06f, 0.06f, 0.06f};
        RenderBatch(batchTexQuad_, cm * Mat4::Translate({0.0f, gCl + 0.24f, -sp.lengthM * 0.498f}) *
                                   Mat4::RotateY(Core::kPi) * Mat4::Scale({0.56f, 0.125f, 1.0f}));
        // Vivid Yellow Rear Plate (faces +Z)
        batchTexQuad_.texSlot = TEX_PLATE_YELLOW;
        batchTexQuad_.emissive = {0.10f, 0.08f, 0.01f};
        RenderBatch(batchTexQuad_, cm * Mat4::Translate({0.0f, gCl + 0.34f, sp.lengthM * 0.498f}) *
                                   Mat4::Scale({0.56f, 0.125f, 1.0f}));
    }

    // 24 Live AI Algiers Traffic Cars (reusing our crisp Algerian car GPU meshes w/ per-car paint tint!)
    for (const auto& ag : traffic_.GetAgents())
    {
        if (LengthXZ(ag.position - pPos) > propDist) continue;
        const size_t meshIdx = (ag.model == Core::AlgerianCarModel::RenaultSymbolTaxi) ? 0 : 1;
        const Vec3 tint = SrgbColorToLin(ag.paintColor);
        const Mat4 am = Mat4::TransformWorld(ag.position, ag.yawRad, ag.pitchRad, 0.0f);
        RenderPbrMesh(meshCars_[meshIdx], am, &tint, false, nullptr, ag.braking ? 2.5f : nightEmissive);
    }

    // Articulated Lacoste Hero on foot (with lit cigarette, Krondari knife, or 9mm pistol!)
    if (activeVehicleIdx_ == -1)
    {
        RenderArticulatedHero(false, Mat4::Identity(), false, nullptr);
    }

    // 3D Ballistic Ejecting 9mm Brass Shell Casings!
    const Vec3 cBrass{0.92f, 0.68f, 0.14f};
    batchUnitBox_.metallic = 0.92f;
    batchUnitBox_.roughness = 0.22f;
    for (const auto& sc : hero_.GetShellCasings())
    {
        const Mat4 sm = Mat4::Translate(sc.pos) *
                        Mat4::RotateX(sc.ageS * 19.0f) *
                        Mat4::RotateZ(sc.ageS * 14.0f) *
                        Mat4::Scale({0.014f, 0.014f, 0.028f});
        RenderBatch(batchUnitBox_, sm, &cBrass);
    }

    // Crisp Glowing 9mm Bullet Tracer Streaks!
    batchUnitBox_.emissive = {6.0f, 4.4f, 1.5f};
    for (const auto& tr : tracers_)
    {
        const Vec3 mid = (tr.start + tr.end) * 0.5f;
        const Vec3 dir = (tr.end - tr.start);
        const float len = dir.Length();
        const float yaw = std::atan2(dir.x, -dir.z);
        const float pitch = std::atan2(dir.y, std::max(0.001f, LengthXZ(dir)));
        const Mat4 tm = Mat4::TransformWorld(mid, yaw, pitch, 0.0f, {0.032f, 0.032f, len});
        RenderBatch(batchUnitBox_, tm, &cBrass);
    }
    batchUnitBox_.emissive = {0, 0, 0};
    batchUnitBox_.metallic = 0.0f;
    batchUnitBox_.roughness = 0.7f;

    // 3. Shimmering Bay of Algiers Mediterranean Water
    RenderWater(viewProj);

    // 4. Volumetric Soft 3D Cigarette Smoke (240 Curl-Noise Particles!) + Sparks + Flame + Drift Smoke + Night Halos
    RenderParticles(viewProj, camRight, camUp);
}

void NativeEngine::RenderShadowPass(const Mat4& lightVP)
{
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo_);
    glViewport(0, 0, shadowSize_, shadowSize_);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(progShadow_);

    const Vec3 pPos = hero_.GetState().position;
    const float shCull = 115.0f;

    if (LengthXZ(pPos) < 155.0f)
    {
        RenderPbrMesh(meshMaqam_, Mat4::Translate({0, world_.SampleTerrainHeight(0, 0), 0}),
                      nullptr, true, &lightVP);
    }
    for (const auto& bp : world_.GetBuildings())
    {
        if (LengthXZ(bp.position - pPos) > shCull) continue;
        const float y = world_.SampleTerrainHeight(bp.position.x, bp.position.z);
        const Mat4 m = Mat4::TransformModel({bp.position.x, y, bp.position.z}, bp.yawRad);
        if (bp.archetype == Core::BuildingArchetype::NeighborhoodMosque)
            RenderPbrMesh(meshMosque_, m, nullptr, true, &lightVP);
        else if (bp.archetype == Core::BuildingArchetype::CasbahTerracedHouse)
            RenderPbrMesh(meshCasbah_, m, nullptr, true, &lightVP);
        else if (bp.archetype != Core::BuildingArchetype::KetchaouaLandmarkMosque &&
                 bp.archetype != Core::BuildingArchetype::KioskNewsstand)
            RenderPbrMesh(meshHaussmann_, m, nullptr, true, &lightVP);
    }
    if (LengthXZ(Vec3{-165, 0, -238} - pPos) < 130.0f)
    {
        RenderPbrMesh(meshKetchaoua_, Mat4::Translate({-165, world_.SampleTerrainHeight(-165, -238), -238}),
                      nullptr, true, &lightVP);
    }

    // TMAX & nearby cars cast crisp dark contact shadows!
    {
        const auto& ts = tmax_.GetState();
        if (LengthXZ(ts.position - pPos) < shCull)
        {
            const Mat4 tm = Mat4::TransformWorld(ts.position, ts.yawRad, ts.pitchRad + ts.wheelieAngleRad, ts.leanRad);
            RenderPbrMesh(meshTmax_, tm, nullptr, true, &lightVP);
        }
    }
    for (size_t i = 0; i < cars_.size(); ++i)
    {
        const auto& cs = cars_[i].GetState();
        if (LengthXZ(cs.position - pPos) > shCull) continue;
        const Mat4 cm = Mat4::TransformWorld(cs.position, cs.yawRad,
                                             cs.terrainPitchRad + cs.bodyPitchRad,
                                             cs.terrainRollRad + cs.bodyRollRad);
        RenderPbrMesh(meshCars_[i], cm, nullptr, true, &lightVP);
    }
    if (activeVehicleIdx_ == -1)
    {
        RenderArticulatedHero(false, Mat4::Identity(), true, &lightVP);
    }
}

void NativeEngine::RenderSkyDome(const Vec3& fwd, const Vec3& right, const Vec3& up, float fovDeg, float aspect)
{
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glUseProgram(progSky_);
    glUniform3f(glGetUniformLocation(progSky_, "uCamFwd"), fwd.x, fwd.y, fwd.z);
    glUniform3f(glGetUniformLocation(progSky_, "uCamRight"), right.x, right.y, right.z);
    glUniform3f(glGetUniformLocation(progSky_, "uCamUp"), up.x, up.y, up.z);
    glUniform1f(glGetUniformLocation(progSky_, "uTanHalfFov"), std::tan(DegToRad(fovDeg) * 0.5f));
    glUniform1f(glGetUniformLocation(progSky_, "uAspect"), aspect);
    glUniform3f(glGetUniformLocation(progSky_, "uSunDir"), sunDir_.x, sunDir_.y, sunDir_.z);
    glUniform3f(glGetUniformLocation(progSky_, "uZenithCol"), skyZenith_.x, skyZenith_.y, skyZenith_.z);
    glUniform3f(glGetUniformLocation(progSky_, "uHorizonCol"), skyHorizon_.x, skyHorizon_.y, skyHorizon_.z);
    glUniform3f(glGetUniformLocation(progSky_, "uSunDiscCol"), sunDiscCol_.x, sunDiscCol_.y, sunDiscCol_.z);
    glUniform1f(glGetUniformLocation(progSky_, "uTime"), worldTimeS_);
    glUniform1f(glGetUniformLocation(progSky_, "uNightFactor"), nightFactor_);
    glBindVertexArray(fsQuadVao_);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
}

void NativeEngine::RenderWater(const Mat4& viewProj)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glUseProgram(progWater_);
    glUniformMatrix4fv(glGetUniformLocation(progWater_, "uViewProj"), 1, GL_FALSE, viewProj.m);
    glUniform3f(glGetUniformLocation(progWater_, "uCamPos"), camPos_.x, camPos_.y, camPos_.z);
    glUniform3f(glGetUniformLocation(progWater_, "uSunDir"), sunDir_.x, sunDir_.y, sunDir_.z);
    glUniform3f(glGetUniformLocation(progWater_, "uSunColor"), sunColor_.x, sunColor_.y, sunColor_.z);
    glUniform3f(glGetUniformLocation(progWater_, "uSkyColor"), skyColor_.x, skyColor_.y, skyColor_.z);
    glUniform3f(glGetUniformLocation(progWater_, "uFogColor"), fogColor_.x, fogColor_.y, fogColor_.z);
    glUniform1f(glGetUniformLocation(progWater_, "uTime"), worldTimeS_);
    glBindVertexArray(waterVao_);
    glDrawElements(GL_TRIANGLES, waterIdxCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
}

void NativeEngine::RenderBatch(const GpuDrawBatch& b, const Mat4& model, const Vec3* colorTint, float emissiveBoost)
{
    if (!b.vao || b.indexCount <= 0) return;
    glUniformMatrix4fv(pbrLoc_.uModel, 1, GL_FALSE, model.m);
    glUniform2f(pbrLoc_.uUVScale, b.uvScaleX, b.uvScaleY);
    const Vec3 col = colorTint ? *colorTint : b.baseLinear;
    glUniform4f(pbrLoc_.uBaseColor, col.x, col.y, col.z, b.alpha);
    glUniform3f(pbrLoc_.uEmissive, b.emissive.x * emissiveBoost, b.emissive.y * emissiveBoost, b.emissive.z * emissiveBoost);
    glUniform1f(pbrLoc_.uMetallic, b.metallic);
    glUniform1f(pbrLoc_.uRoughness, b.roughness);
    glUniform1f(pbrLoc_.uClearcoat, b.clearcoat);

    const bool hasTex = (b.texSlot >= 0 && b.texSlot < TEX_COUNT && texUploaded_[b.texSlot]);
    glUniform1f(pbrLoc_.uHasTex, hasTex ? 1.0f : 0.0f);
    if (hasTex)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textures_[b.texSlot]);
    }

    if (b.doubleSided) glDisable(GL_CULL_FACE);
    if (b.alphaBlend)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    glBindVertexArray(b.vao);
    glDrawElements(GL_TRIANGLES, b.indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);

    if (b.alphaBlend) glDisable(GL_BLEND);
    if (b.doubleSided) glEnable(GL_CULL_FACE);
}

void NativeEngine::RenderPbrMesh(const GpuMesh& mesh, const Mat4& model, const Vec3* paintOverride,
                                 bool castShadowOnly, const Mat4* lightVP, float emissiveBoost)
{
    if (castShadowOnly && lightVP)
    {
        const Mat4 lmvp = (*lightVP) * model;
        glUniformMatrix4fv(glGetUniformLocation(progShadow_, "uLightMVP"), 1, GL_FALSE, lmvp.m);
        for (const auto& b : mesh.batches)
        {
            if (b.alphaBlend || !b.vao) continue;
            glBindVertexArray(b.vao);
            glDrawElements(GL_TRIANGLES, b.indexCount, GL_UNSIGNED_INT, nullptr);
        }
        glBindVertexArray(0);
        return;
    }

    for (const auto& b : mesh.batches)
    {
        const Vec3* overrideCol = (paintOverride && b.isPaintSlot) ? paintOverride : nullptr;
        RenderBatch(b, model, overrideCol, emissiveBoost);
    }
}

void NativeEngine::RenderArticulatedHero(bool seatedOnTmax, const Mat4& seatTransform,
                                         bool shadowOnly, const Mat4* lightVP)
{
    const auto& hs = hero_.GetState();
    const auto& o = hs.outfit;

    const Vec3 cPri   = SrgbColorToLin(o.jacketPrimary);
    const Vec3 cSec   = SrgbColorToLin(o.jacketSecondary);
    const Vec3 cAcc   = SrgbColorToLin(o.stripeAccent);
    const Vec3 cPants = SrgbColorToLin(o.pantsColor);
    const Vec3 cShoe  = SrgbColorToLin(o.sneakerColor);
    const Vec3 cSole  = SrgbColorToLin(ColorRGBA::FromSRGB8(28, 34, 42));
    const Vec3 cCap   = SrgbColorToLin(o.capColor);
    const Vec3 cCroc  = SrgbColorToLin(ColorRGBA::FromSRGB8(16, 206, 68));
    const Vec3 cSkin  = SrgbColorToLin(ColorRGBA::FromSRGB8(212, 166, 130));
    const Vec3 cHair  = SrgbColorToLin(ColorRGBA::FromSRGB8(22, 18, 16));
    const Vec3 cCig   = SrgbColorToLin(ColorRGBA::FromSRGB8(250, 248, 242));

    auto drawPart = [&](const Mat4& m, const Vec3& col, const Vec3& emis = {0, 0, 0})
    {
        if (shadowOnly && lightVP)
        {
            const Mat4 lmvp = (*lightVP) * m;
            glUniformMatrix4fv(glGetUniformLocation(progShadow_, "uLightMVP"), 1, GL_FALSE, lmvp.m);
            glBindVertexArray(batchUnitBox_.vao);
            glDrawElements(GL_TRIANGLES, batchUnitBox_.indexCount, GL_UNSIGNED_INT, nullptr);
            glBindVertexArray(0);
        }
        else
        {
            batchUnitBox_.emissive = emis;
            batchUnitBox_.roughness = 0.74f;
            RenderBatch(batchUnitBox_, m, &col);
            batchUnitBox_.emissive = {0, 0, 0};
        }
    };

    const float moveAmp = seatedOnTmax ? 0.0f : Clamp(hs.speedMs / 5.5f, 0.0f, 1.0f);
    const float stride = std::sin(hs.walkCyclePhase) * 0.62f * moveAmp;
    const float bob = std::abs(std::cos(hs.walkCyclePhase)) * 0.045f * moveAmp;

    const Mat4 root = seatedOnTmax
        ? seatTransform * Mat4::RotateX(DegToRad(-14.0f)) * Mat4::Translate({0.0f, -0.78f, 0.0f})
        : Mat4::TransformWorld(hs.position + Vec3{0, bob, 0}, hs.yawRad, hs.stairPitchRad * 0.35f, 0.0f);

    // Legs (with crisp Lacoste side stripes & white street sneakers!)
    for (int side = -1; side <= 1; side += 2)
    {
        const float lx = side * 0.115f;
        const float hipRot = seatedOnTmax ? DegToRad(68.0f) : (side < 0 ? stride : -stride);
        const float kneeRot = seatedOnTmax ? DegToRad(-76.0f) : std::max(0.0f, -hipRot * 0.55f);
        const Mat4 hip = root * Mat4::Translate({lx, 0.88f, 0.0f}) * Mat4::RotateX(hipRot);
        drawPart(hip * Mat4::Translate({0, -0.21f, 0}) * Mat4::Scale({0.155f, 0.44f, 0.165f}), cPants);
        drawPart(hip * Mat4::Translate({side * 0.080f, -0.21f, 0}) * Mat4::Scale({0.014f, 0.42f, 0.032f}), cSec);

        const Mat4 knee = hip * Mat4::Translate({0, -0.42f, 0}) * Mat4::RotateX(kneeRot);
        drawPart(knee * Mat4::Translate({0, -0.20f, 0}) * Mat4::Scale({0.132f, 0.40f, 0.142f}), cPants);
        drawPart(knee * Mat4::Translate({side * 0.068f, -0.20f, 0}) * Mat4::Scale({0.014f, 0.38f, 0.028f}), cSec);
        // White sneaker + dark Air sole
        drawPart(knee * Mat4::Translate({0, -0.40f, -0.04f}) * Mat4::Scale({0.12f, 0.075f, 0.27f}), cShoe);
        drawPart(knee * Mat4::Translate({0, -0.445f, -0.04f}) * Mat4::Scale({0.126f, 0.036f, 0.28f}), cSole);
    }

    // Tailored Lacoste color-block tracksuit zip jacket torso
    const Mat4 torso = root * Mat4::Translate({0.0f, 1.19f, 0.0f});
    drawPart(torso * Mat4::Scale({0.42f, 0.58f, 0.24f}), cPri);
    // Crisp white chest block panel + navy stripe + front zip + signature green crocodile emblem!
    drawPart(torso * Mat4::Translate({0.0f, 0.11f, -0.008f}) * Mat4::Scale({0.428f, 0.24f, 0.248f}), cSec);
    drawPart(torso * Mat4::Translate({0.0f, -0.01f, -0.010f}) * Mat4::Scale({0.432f, 0.055f, 0.252f}), cAcc);
    drawPart(torso * Mat4::Translate({0.0f, 0.0f, -0.126f}) * Mat4::Scale({0.022f, 0.56f, 0.012f}), cAcc);
    drawPart(torso * Mat4::Translate({0.115f, 0.14f, -0.134f}) * Mat4::Scale({0.052f, 0.030f, 0.010f}), cCroc);
    // Stand-up Lacoste tracksuit collar
    drawPart(torso * Mat4::Translate({0.0f, 0.31f, 0.0f}) * Mat4::Scale({0.19f, 0.09f, 0.19f}), cPri);

    // Neck, Head, Short Beard & Iconic Black/Green Cap!
    const Mat4 head = root * Mat4::Translate({0.0f, 1.63f, 0.0f});
    drawPart(root * Mat4::Translate({0.0f, 1.50f, 0.0f}) * Mat4::Scale({0.11f, 0.10f, 0.11f}), cSkin);
    drawPart(head * Mat4::Scale({0.21f, 0.23f, 0.22f}), cSkin);
    drawPart(head * Mat4::Translate({0.0f, -0.07f, -0.02f}) * Mat4::Scale({0.218f, 0.095f, 0.215f}), cHair); // Groomed Algerian fade beard
    drawPart(head * Mat4::Translate({0.0f, 0.02f, 0.03f}) * Mat4::Scale({0.216f, 0.14f, 0.18f}), cHair);
    if (o.wearingCap)
    {
        drawPart(head * Mat4::Translate({0.0f, 0.09f, 0.0f}) * Mat4::Scale({0.226f, 0.10f, 0.235f}), cCap);
        drawPart(head * Mat4::Translate({0.0f, 0.055f, -0.155f}) * Mat4::Scale({0.205f, 0.022f, 0.135f}), cCap);
        drawPart(head * Mat4::Translate({0.0f, 0.095f, -0.122f}) * Mat4::Scale({0.048f, 0.024f, 0.010f}), cCroc);
    }

    // Left Arm (holds lighter when lighting cigarette, or holds TMAX left handlebar!)
    const bool smokingRaise = (hs.smoking.state == Core::SmokingState::FlickingLighter ||
                               hs.smoking.state == Core::SmokingState::LightingTip ||
                               hs.smoking.state == Core::SmokingState::Inhaling);
    const float lArmPitch = seatedOnTmax ? DegToRad(62.0f)
                          : (hs.smoking.state == Core::SmokingState::LightingTip ||
                             hs.smoking.state == Core::SmokingState::FlickingLighter) ? DegToRad(88.0f)
                          : (stride * 0.85f);
    const Mat4 lSh = root * Mat4::Translate({-0.27f, 1.41f, 0.0f}) * Mat4::RotateX(lArmPitch);
    drawPart(lSh * Mat4::Translate({0, -0.16f, 0}) * Mat4::Scale({0.115f, 0.32f, 0.115f}), cPri);
    drawPart(lSh * Mat4::Translate({0, -0.40f, 0}) * Mat4::Scale({0.100f, 0.24f, 0.100f}), cSec);
    drawPart(lSh * Mat4::Translate({0, -0.54f, 0}) * Mat4::Scale({0.078f, 0.09f, 0.078f}), cSkin);

    // Right Arm (holds Lit Cigarette, Krondari Knife, 9mm Pistol, or TMAX throttle!)
    const bool hasPistol = (!seatedOnTmax && hs.arsenal.activeSlot == Core::WeaponSlot::Pistol9mm);
    const bool hasKnife  = (!seatedOnTmax && hs.arsenal.activeSlot == Core::WeaponSlot::KrondariKnife);
    float rArmPitch = seatedOnTmax ? DegToRad(62.0f) : (-stride * 0.85f);
    float rArmYaw = 0.0f;
    if (hasPistol)
    {
        rArmPitch = DegToRad(88.0f) + hs.arsenal.recoilPitchRad * 2.5f;
    }
    else if (hasKnife)
    {
        const bool slashing = (hs.arsenal.actionState == Core::WeaponActionState::MeleeSlashLight1 ||
                               hs.arsenal.actionState == Core::WeaponActionState::MeleeSlashLight2 ||
                               hs.arsenal.actionState == Core::WeaponActionState::MeleeThrustHeavy);
        if (slashing)
        {
            const float sw = std::sin(hs.arsenal.actionTimerS * 22.0f);
            rArmPitch = DegToRad(72.0f) + sw * 0.55f;
            rArmYaw = sw * 0.95f;
        }
        else
        {
            rArmPitch = DegToRad(34.0f);
        }
    }
    else if (smokingRaise)
    {
        rArmPitch = DegToRad(112.0f);
        rArmYaw = DegToRad(26.0f);
    }

    const Mat4 rSh = root * Mat4::Translate({0.27f, 1.41f, 0.0f}) * Mat4::RotateY(rArmYaw) * Mat4::RotateX(rArmPitch);
    drawPart(rSh * Mat4::Translate({0, -0.16f, 0}) * Mat4::Scale({0.115f, 0.32f, 0.115f}), cPri);
    drawPart(rSh * Mat4::Translate({0, -0.40f, 0}) * Mat4::Scale({0.100f, 0.24f, 0.100f}), cSec);
    const Mat4 rHand = rSh * Mat4::Translate({0, -0.55f, 0});
    drawPart(rHand * Mat4::Scale({0.078f, 0.09f, 0.078f}), cSkin);

    // Lit cigarette + glowing orange ember tip + flickering lighter flame!
    if (hs.smoking.state != Core::SmokingState::None && hs.smoking.state != Core::SmokingState::FlickingButt)
    {
        const float cigLen = 0.045f + 0.055f * hs.smoking.cigaretteRemaining;
        const Mat4 cm = rHand * Mat4::Translate({-0.02f, -0.02f, -0.055f}) * Mat4::RotateX(DegToRad(-12.0f));
        drawPart(cm * Mat4::Scale({0.011f, 0.011f, cigLen}), cCig);
        if (hs.smoking.emberGlow01 > 0.05f)
        {
            const float g = 2.0f + hs.smoking.emberGlow01 * 5.0f;
            drawPart(cm * Mat4::Translate({0, 0, -cigLen * 0.52f}) * Mat4::Scale({0.013f, 0.013f, 0.016f}),
                     {1.0f, 0.3f, 0.04f}, {g, g * 0.28f, 0.02f});
        }
        if (hs.smoking.lighterFlame01 > 0.08f && !shadowOnly)
        {
            const float fs = 0.028f + 0.022f * hs.smoking.lighterFlame01;
            drawPart(cm * Mat4::Translate({-0.04f, 0.02f, -cigLen * 0.5f}) * Mat4::Scale({fs, fs * 1.9f, fs}),
                     {1.0f, 0.72f, 0.14f}, {6.0f, 3.6f, 0.6f});
        }
    }

    // Active Weapon in right hand: Okapi/Krondari ratchet folder OR 9mm tactical sidearm!
    if (hasKnife && !shadowOnly)
    {
        const Mat4 km = rHand * Mat4::Translate({0.0f, -0.04f, -0.06f}) *
                        Mat4::RotateX(DegToRad(-88.0f + (1.0f - hs.arsenal.krondariBladeOpen01) * 145.0f)) *
                        Mat4::Scale({1.65f, 1.65f, 1.65f}); // Slightly heroic scale for sharp 3rd-person visibility
        RenderPbrMesh(meshKrondari_, km);
    }
    else if (hasPistol && !shadowOnly)
    {
        const Mat4 pm = rHand * Mat4::Translate({0.0f, -0.04f, -0.08f}) *
                        Mat4::RotateX(DegToRad(-90.0f)) *
                        Mat4::Scale({1.55f, 1.55f, 1.55f});
        RenderPbrMesh(meshPistol_, pm);
        if (hs.arsenal.muzzleFlashTimerS > 0.0f)
        {
            drawPart(pm * Mat4::Translate({0, 0.022f, -0.15f}) * Mat4::Scale({0.09f, 0.09f, 0.14f}),
                     {1.0f, 0.85f, 0.35f}, {9.0f, 5.8f, 1.6f});
        }
    }
}

void NativeEngine::RenderParticles(const Mat4& viewProj, const Vec3& camRight, const Vec3& camUp)
{
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glUseProgram(progParticle_);

    const GLint lVP   = glGetUniformLocation(progParticle_, "uViewProj");
    const GLint lR    = glGetUniformLocation(progParticle_, "uCamRight");
    const GLint lU    = glGetUniformLocation(progParticle_, "uCamUp");
    const GLint lPos  = glGetUniformLocation(progParticle_, "uWorldPos");
    const GLint lSz   = glGetUniformLocation(progParticle_, "uSize");
    const GLint lRot  = glGetUniformLocation(progParticle_, "uRot");
    const GLint lCol  = glGetUniformLocation(progParticle_, "uColor");
    const GLint lSoft = glGetUniformLocation(progParticle_, "uSoftness");

    glUniformMatrix4fv(lVP, 1, GL_FALSE, viewProj.m);
    glUniform3f(lR, camRight.x, camRight.y, camRight.z);
    glUniform3f(lU, camUp.x, camUp.y, camUp.z);
    glBindVertexArray(fsQuadVao_);

    // 1. Alpha-blended 3D Curl-Noise Cigarette Smoke Particles (up to 240 live puffs!)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const Vec3 smokeTint = (timePreset_ == TimeOfDayPreset::GoldenSunset)
        ? Vec3{0.96f, 0.84f, 0.72f}
        : (timePreset_ == TimeOfDayPreset::AlgiersNight)
            ? Vec3{0.62f, 0.72f, 0.86f}
            : Vec3{0.92f, 0.96f, 1.0f};
    for (const auto& sp : hero_.GetSmokeParticles())
    {
        const float a = Clamp(sp.opacity * (sp.fromMouth ? 0.56f : 0.44f), 0.0f, 0.78f);
        if (a < 0.01f) continue;
        glUniform3f(lPos, sp.position.x, sp.position.y, sp.position.z);
        glUniform1f(lSz, std::max(0.045f, sp.radiusM * 2.4f));
        glUniform1f(lRot, sp.rotation);
        glUniform4f(lCol, smokeTint.x, smokeTint.y, smokeTint.z, a);
        glUniform1f(lSoft, sp.fromMouth ? 1.35f : 1.65f);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    // 2. Alpha-blended FX (tire drift smoke, gunpowder wisps)
    for (const auto& p : fxParticles_)
    {
        if (p.additive) continue;
        const float u = Clamp(p.age / std::max(p.life, 0.01f), 0.0f, 1.0f);
        const float a = p.alpha * (1.0f - u);
        glUniform3f(lPos, p.pos.x, p.pos.y, p.pos.z);
        glUniform1f(lSz, p.size);
        glUniform1f(lRot, p.rot);
        glUniform4f(lCol, p.color.x, p.color.y, p.color.z, a);
        glUniform1f(lSoft, p.softness);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    // 3. Additive glowing FX (lighter sparks, eternal flame embers, night lamppost warm halos!)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (const auto& p : fxParticles_)
    {
        if (!p.additive) continue;
        const float u = Clamp(p.age / std::max(p.life, 0.01f), 0.0f, 1.0f);
        const float a = p.alpha * (1.0f - u * u);
        glUniform3f(lPos, p.pos.x, p.pos.y, p.pos.z);
        glUniform1f(lSz, p.size);
        glUniform1f(lRot, p.rot);
        glUniform4f(lCol, p.color.x, p.color.y, p.color.z, a);
        glUniform1f(lSoft, p.softness);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    if (nightFactor_ > 0.15f)
    {
        const Vec3 pPos = hero_.GetState().position;
        for (const auto& l : lamps_)
        {
            if (LengthXZ(l.pos - pPos) > 165.0f) continue;
            glUniform3f(lPos, l.pos.x, l.pos.y + 6.4f, l.pos.z);
            glUniform1f(lSz, 2.3f);
            glUniform1f(lRot, 0.0f);
            glUniform4f(lCol, 1.0f, 0.78f, 0.36f, 0.34f * nightFactor_);
            glUniform1f(lSoft, 2.4f);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }
        // Subtle emerald/gold monument night floodlight aura on Maqam Echahid!
        const float my = world_.SampleTerrainHeight(0, 0);
        glUniform3f(lPos, 0.0f, my + 48.0f, 0.0f);
        glUniform1f(lSz, 24.0f);
        glUniform4f(lCol, 0.25f, 0.95f, 0.58f, 0.18f * nightFactor_);
        glUniform1f(lSoft, 2.6f);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

} // namespace ElBahdja::Android
