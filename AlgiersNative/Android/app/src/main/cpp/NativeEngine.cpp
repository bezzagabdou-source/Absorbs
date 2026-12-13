#include "NativeEngine.h"
#include "AchievementSystem.h"
#include "AlgiersBuilders.h"
#include "GraphicsConfig.h"
#include "ShadersGLES.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <functional>

#if defined(__ANDROID__)
#  define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "ElBahdja", __VA_ARGS__)
#  define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "ElBahdja", __VA_ARGS__)
#else
#  define LOGI(...) ((void)0)
#  define LOGE(...) ((void)0)
#endif

#if defined(ELBAHDJA_METAL)
#  include "FatakaMetalRenderer.h"  // IRenderDevice Metal backend + free helpers
#  include "FatakaMetalUniforms.h"  // packed FatakaFrameUniforms/FatakaDrawUniforms
#endif

namespace ElBahdja::Android
{

// v20.0.0 FATAKA: set by NativeEngine::InitMetal(). UploadRawBatch (a free function
// shared by all mesh builders) reports every uploaded batch here so the Metal
// backend can create the matching IRenderDevice mesh. No-op when unset (Android, GLES path).
#if defined(ELBAHDJA_METAL)
std::function<void(const std::vector<struct GpuVertex>&, const std::vector<std::uint32_t>&, GpuDrawBatch&)> gMetalBatchSink;
#endif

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

// Drive every pedestrian's gait from actual displacement, not a fixed animation clock.
// This keeps shoe contacts synchronized while accelerating, braking, or being blocked by a wall.
void AdvanceNpcGait(AlgerianNpc& npc, float travelledM, float dt) noexcept
{
    const float safeDt = std::max(dt, 1.0e-3f);
    const float speed = std::max(0.0f, travelledM) / safeDt;
    const float moveTarget = Clamp(speed / std::max(0.75f, npc.walkSpeed * 1.04f), 0.0f, 1.0f);
    const float sprintStart = std::max(2.25f, npc.walkSpeed * 1.45f);
    const float sprintTarget = Smoothstep(sprintStart, 4.35f, speed);
    npc.moveBlend01 = ExpDecay(npc.moveBlend01, moveTarget,
                               moveTarget > npc.moveBlend01 ? 9.0f : 7.0f, safeDt);
    npc.sprintBlend01 = ExpDecay(npc.sprintBlend01, sprintTarget,
                                 sprintTarget > npc.sprintBlend01 ? 8.5f : 6.5f, safeDt);

    if (travelledM > 1.0e-4f)
    {
        const float heightM = Clamp(1.76f * npc.heightScale, 1.45f, 2.08f);
        const float strideM = Lerp(0.84f, 1.24f, npc.sprintBlend01) * heightM;
        npc.gaitPhase = std::fmod(npc.gaitPhase +
                                  (travelledM / std::max(0.50f, strideM)) * Core::kTwoPi,
                                  Core::kTwoPi * 16.0f);
    }
    else if (npc.moveBlend01 < 0.06f)
    {
        const float plantedPhase = std::round(npc.gaitPhase / Core::kPi) * Core::kPi;
        npc.gaitPhase = ExpDecay(npc.gaitPhase, plantedPhase, 5.8f, safeDt);
    }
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
#if defined(ELBAHDJA_METAL)
    if (gMetalBatchSink) gMetalBatchSink(verts, indices, b);
#endif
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

    // v21.0.0: 3 geared hyper sport machines (factory public specs — see VehicleSpecs.h sources)
    {
        const auto bikeCatalog = Core::GetSportBikeCatalog();
        bikes_.reserve(bikeCatalog.size());
        for (const auto& spec : bikeCatalog)
        {
            bikes_.emplace_back(spec);
        }
    }

    // Start on the open forecourt outside the main DGSN HQ entrance, facing the station.
    constexpr float kDgsnSpawnX = 69.0f;
    constexpr float kDgsnSpawnZ = 14.5f;
    constexpr float kDgsnSpawnYaw = -1.832595715f; // -105 degrees, station frontage orientation
    const float spawnY = world_.SampleTerrainHeight(kDgsnSpawnX, kDgsnSpawnZ)
                       + SampleSurfaceLift(kDgsnSpawnX, kDgsnSpawnZ);
    hero_.Reset({kDgsnSpawnX, spawnY, kDgsnSpawnZ}, kDgsnSpawnYaw, world_);
    camYawRad_ = kDgsnSpawnYaw;
    hero_.MutableState().outfit = GetLacostePreset(0);

    // v16.0.0: Yamaha TMAX 560 parked cleanly beside hero on flat granite promenade (r=48.7m — NEVER inside Maqam stairs!)
    tmax_.Reset({4.8f, 42.0f, 48.5f}, DegToRad(-24.0f), world_);

    // v21.0.0: Hyperbikes parked as a proper Maqam showcase row (R1 leads, ZX-10R, then the MT-09 naked)
    if (bikes_.size() >= 3)
    {
        bikes_[0].Reset({ 8.6f, 42.0f, 50.6f}, DegToRad(-32.0f), world_); // Yamaha YZF-R1 — Icon Blue
        bikes_[1].Reset({12.4f, 42.0f, 51.4f}, DegToRad(-14.0f), world_); // Kawasaki ZX-10R — KRT lime
        bikes_[2].Reset({16.2f, 42.0f, 52.4f}, DegToRad(  6.0f), world_); // Yamaha MT-09 — Cyan Storm
    }

    // v18.0.0: Iconic showcase parking bays facing Maqam Echahid — led by the hero BMW M4 Competition G82 @m4abod!
    struct ParkSpot { float x, z, yawDeg; };
    const ParkSpot spots[7] = {
        { -5.8f,  52.6f,  22.0f}, // 0: BMW M4 Competition G82 @m4abod (Isle of Man Green + Yellow CSL DRL!)
        {  6.2f,  52.6f, -22.0f}, // 1: Mercedes-AMG G63 Brabus 800 (Matte Obsidian Black!)
        {-12.6f,  54.2f,   8.0f}, // 2: Lamborghini Huracan STO (Arancio Xanto Orange!)
        { 12.8f,  54.2f,  -8.0f}, // 3: Audi RS6 Avant C8 (Nardo Grey!)
        {-19.2f,  54.2f,   0.0f}, // 4: Nissan GT-R R35 Nismo (Bayside Blue!)
        { 19.2f,  54.2f,   0.0f}, // 5: Renault Symbol Taxi (Classic Algiers Yellow CC0 GLB!)
        {-25.6f,  54.2f,   0.0f}, // 6: VW Golf 8 R (Lapiz Blue!)
    };
    Core::DeterministicRng plateRng(202616ULL, 16ULL);
    for (size_t i = 0; i < cars_.size() && i < 7; ++i)
    {
        cars_[i].Reset({spots[i].x, 42.0f, spots[i].z}, DegToRad(spots[i].yawDeg), world_);
        cars_[i].MutableState().plate = Core::AlgiersWorldData::GenerateWilayaPlate(plateRng, 1, 16);
    }

    // Spawn 36 live bidirectional AI traffic cars across all 6 Algiers boulevard arteries (0 mosque/cafe hits!) — v20.0.0 fuller Algiers streets
    traffic_.Initialize(world_, 36, 160001ULL);
    missions_.Initialize();
    dinarScore_ = missions_.GetSave().dinar; // 3,000 DZD starting balance -> Objective #1: Collect 4000 DZD!

    // DZAIR-SHIELD v14.0.0: Lock process (PR_SET_DUMPABLE=0), hash self ELF .text baseline & init encrypted RAM Vault!
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        const auto& hsInit = hero_.GetState();
        const uint64_t seed = Shield::NativeRuntimeScanner::ReadOsEntropy64();
        shield_.Initialize(seed, dinarScore_, heroHealth_,
                           hsInit.arsenal.pistolMagAmmo, hsInit.arsenal.pistolReserveAmmo,
                           missions_.GetSave().respectXp);
        nativeScanner_.InitAndLockProcess(reinterpret_cast<const void*>(&Shield::NativeRuntimeScanner::ReadOsEntropy64));
        if (!nativeScanner_.BaselineHashHex().empty())
            shield_.SetBinaryHashPrefix(nativeScanner_.BaselineHashHex());
        double mRaw = 0.0, mBoot = 0.0;
        Shield::NativeRuntimeScanner::ReadMonotonicClocks(mRaw, mBoot);
        nextNativeScanS_ = mRaw + 2.2;
        RunPeriodicNativeScanLocked(nullptr);
    }

    // Pre-size HUD telemetry buffer (160 floats: 0..127 v5 compatible + 128..159 v6 missions/debug!)
    // 213-float HUD ABI: existing telemetry plus [212] deterministic campaign-achievement mask.
    hudSnapshot_.assign(213, 0.0f);
    npcVisCache_.reserve(256);
    useExtHumans_ = true;
    heroGlbStyle_ = 0; // Slot 60: neutral upright realistic young man ("Lama")!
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

    // Query GL texture limits & anisotropic filtering extension safely (sharpens roads & tiles at grazing angles!)
    maxTexSize_ = 4096;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize_);
    if (maxTexSize_ < 1024) maxTexSize_ = 2048;

    maxAniso_ = 1.0f;
    const char* extStr = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
    if (extStr && std::strstr(extStr, "GL_EXT_texture_filter_anisotropic") != nullptr)
    {
        float ma = 1.0f;
        glGetFloatv(0x84FF /* GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT */, &ma);
        maxAniso_ = Clamp(ma, 1.0f, 16.0f); // v20.0.0: up to 16x anisotropic (matches anisoCap) — razor-sharp roads/facades at grazing angles
    }
    activeAniso_ = std::min(maxAniso_, GfxConfig::GetQualityProfile(static_cast<int>(quality_)).anisoCap);

    // Expansive Shimmering Algiers Bay water mesh (reaches full horizon ±2600m — zero empty sea cutoff!)
    {
        constexpr int gx = 224, gz = 34;
        std::vector<float> wv;
        std::vector<uint32_t> wi;
        wv.reserve((gx + 1) * (gz + 1) * 3);
        for (int j = 0; j <= gz; ++j)
        {
            const float tz = static_cast<float>(j) / gz;
            const float z = Lerp(-2600.0f, -352.0f, tz * tz * 0.45f + tz * 0.55f);
            for (int i = 0; i <= gx; ++i)
            {
                const float tx = static_cast<float>(i) / gx;
                const float x = Lerp(-2600.0f, 2600.0f, tx);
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
                const float cellX = 0.25f * (wv[(row0 * 3)] + wv[(row1 * 3)] +
                                                   wv[((row0 + 1) * 3)] + wv[((row1 + 1) * 3)]);
                const float cellZ = 0.25f * (wv[(row0 * 3) + 2] + wv[(row1 * 3) + 2] +
                                                   wv[((row0 + 1) * 3) + 2] + wv[((row1 + 1) * 3) + 2]);
                // Leave a narrow inlet open through the shore band so the ramp is not covered by water.
                if (std::abs(cellX) < 16.0f && cellZ > -410.0f && cellZ < -345.0f) continue;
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

    // Initialize rich non-white fallback 1x1 pixels so frame 0 NEVER flashes white while textures upload!
    glGenTextures(TEX_COUNT, textures_);
    for (int i = 0; i < TEX_COUNT; ++i)
    {
        uint8_t px[4] = {160, 152, 138, 255};
        if (i == TEX_ASPHALT)       { px[0] = 44;  px[1] = 48;  px[2] = 54;  }
        else if (i == TEX_PLAZA_GRANITE) { px[0] = 172; px[1] = 175; px[2] = 179; }
        else if (i == TEX_MED_GRASS)     { px[0] = 42;  px[1] = 112; px[2] = 46;  }
        else if (i == TEX_LIMESTONE)     { px[0] = 178; px[1] = 164; px[2] = 140; }
        else if (i == TEX_TRAVERTINE)    { px[0] = 174; px[1] = 177; px[2] = 181; }
        else if (i == TEX_MASHRABIYA)    { px[0] = 136; px[1] = 140; px[2] = 146; }
        else if (i == TEX_ZELLIGE)       { px[0] = 24;  px[1] = 132; px[2] = 124; }
        else if (i == TEX_AD_SODA)       { px[0] = 18;  px[1] = 132; px[2] = 64;  }
        else if (i == TEX_AD_TELECOM)    { px[0] = 205; px[1] = 28;  px[2] = 36;  }
        else if (i == TEX_AD_MOBILIS)    { px[0] = 20;  px[1] = 148; px[2] = 74;  }
        else if (i == TEX_AD_OOREDOO)    { px[0] = 212; px[1] = 24;  px[2] = 32;  }
        else if (i == TEX_SIGN_ROAD)     { px[0] = 14;  px[1] = 86;  px[2] = 182; }
        else if (i == TEX_LACOSTE_LOGO)  { px[0] = 12;  px[1] = 34;  px[2] = 68;  }
        else if (i == TEX_BRICK_YAJOUR)  { px[0] = 166; px[1] = 82;  px[2] = 52;  }
        else if (i == TEX_ROOF_QARMOUD)  { px[0] = 178; px[1] = 84;  px[2] = 48;  }
        else if (i == TEX_MOSQUE_MIHRAB) { px[0] = 212; px[1] = 196; px[2] = 162; }
        else if (i == TEX_FACADE_RICH)   { px[0] = 206; px[1] = 192; px[2] = 168; }
        else if (i == TEX_MINARET_SEBKA) { px[0] = 210; px[1] = 194; px[2] = 160; }
        else if (i == TEX_ALGERIAN_QAMIS){ px[0] = 240; px[1] = 236; px[2] = 224; }
        else if (i == TEX_CAFE_FLOOR)    { px[0] = 36;  px[1] = 108; px[2] = 74;  }
        else if (i == TEX_CAFE_MURAL || i == TEX_CAFE_PAINTING || i == TEX_CAFE_MUSICIANS)
                                         { px[0] = 188; px[1] = 146; px[2] = 92;  }
        else if (i == TEX_DZ_COMMUNE_SIGN)      { px[0] = 182; px[1] = 84;  px[2] = 52;  }
        else if (i == TEX_DZ_STOP_SIGN)         { px[0] = 184; px[1] = 44;  px[2] = 38;  }
        else if (i == TEX_DZ_SIDEWALK_TILE)     { px[0] = 178; px[1] = 166; px[2] = 148; }
        else if (i == TEX_DZ_WEATHERED_PLASTER) { px[0] = 204; px[1] = 188; px[2] = 160; }
        else if (i == TEX_ALGERIA_FLAG)         { px[0] = 0;   px[1] = 122; px[2] = 61;  }
        else if (i == TEX_HANOUT_OMAR)          { px[0] = 212; px[1] = 198; px[2] = 168; }
        else if (i == TEX_GROUND_REAL)          { px[0] = 136; px[1] = 116; px[2] = 92;  }
        else if (i == TEX_ASPHALT_CRACKED)      { px[0] = 52;  px[1] = 54;  px[2] = 58;  }
        else if (i == TEX_WALL_STREET)          { px[0] = 186; px[1] = 160; px[2] = 128; }
        else if (i == TEX_HOUMA_SIGNS_1)        { px[0] = 196; px[1] = 180; px[2] = 154; }
        else if (i == TEX_HOUMA_SIGNS_2)        { px[0] = 192; px[1] = 178; px[2] = 152; }
        else if (i == TEX_CLAY_PLASTER)         { px[0] = 184; px[1] = 136; px[2] = 88;  }
        else if (i == TEX_CLUB_MURAL_1)         { px[0] = 28;  px[1] = 112; px[2] = 62;  }
        else if (i == TEX_CLUB_MURAL_2)         { px[0] = 168; px[1] = 34;  px[2] = 38;  }
        texUploaded_[i] = false;
        glBindTexture(GL_TEXTURE_2D, textures_[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    const auto& qProf = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
    drawDistanceM_ = qProf.drawDistanceM;
    activeAniso_ = std::min(maxAniso_, qProf.anisoCap);
    BuildShadowFBO(qProf.shadowCascadeSize, qProf.cascadeCount);

    // Initialize default time-of-day palette and bake procedural 5-mip HDR sky reflection cubemap (IBL)
    const auto& initPal = GfxConfig::GetTimeOfDayPalette(static_cast<int>(timePreset_));
    sunDir_      = initPal.sunDirRaw.Normalized();
    sunColor_    = initPal.sunColor;
    skyColor_    = initPal.skyColor;
    bounceColor_ = initPal.bounceColor;
    fogColor_    = initPal.fogColor;
    skyZenith_   = initPal.skyZenith;
    skyHorizon_  = initPal.skyHorizon;
    sunDiscCol_  = initPal.sunDiscCol;
    nightFactor_ = initPal.nightFactor;
    envBakedTimePreset_ = -1;
    envBakedWeather_ = -1;
    RebuildEnvCubemap();

    batchUnitBox_ = CreateUnitBoxBatch({1.0f, 1.0f, 1.0f}, 0.0f, 0.7f);
    batchTexQuad_ = CreateTexturedQuadBatch();
    {
        // v13.0.0: Flat horizontal UV [0..1] quad for soft feathered radial ellipse vehicle AO (ZERO hard box!)
        std::vector<GpuVertex> sv;
        std::vector<uint32_t> si;
        AppendQuad(sv, si,
                   {-0.5f, 0.0f,  0.5f}, { 0.5f, 0.0f,  0.5f},
                   { 0.5f, 0.0f, -0.5f}, {-0.5f, 0.0f, -0.5f},
                   {0.0f, 1.0f, 0.0f},
                   {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f},
                   {1.0f, 1.0f, 1.0f});
        batchShadowEllipse_ = UploadRawBatch(sv, si);
        batchShadowEllipse_.doubleSided = true;
    }
#if !defined(__ANDROID__)
    {
        // v13.0.0: Classic round black-and-white neighborhood street football ('بالون الحومة')!
        AssetForge::SceneModel ballM;
        ballM.name = "SoccerBall";
        AssetForge::MeshBuilder bb(ballM);
        const int matW = ballM.AddMaterial({"Ball_White", Core::ColorRGBA::FromSRGB8(242, 240, 234), 0.0f, 0.36f});
        const int matB = ballM.AddMaterial({"Ball_Black", Core::ColorRGBA::FromSRGB8(28, 30, 34),    0.0f, 0.42f});
        bb.AddSphere(matW, {0, 0, 0}, 0.125f, 0.125f, 0.125f, 8, 12);
        const Vec3 patchDirs[6] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for (const auto& d : patchDirs)
            bb.AddSphere(matB, d * 0.095f, 0.044f, 0.044f, 0.044f, 4, 6);
        meshSoccerBall_ = UploadSceneModel(ballM);
    }
#endif // !__ANDROID__

    BuildStaticWorldMeshes();
    BuildCharacterAndVehicleMeshes();
    BuildProceduralPropsAndDecals();
    BuildCafeTerraceAndHarbor();
    BuildDzairStreetDetails();
    BuildAlgiersStreetRealismV9();
    BuildSummerPromenadeV22();
    InitAlgerianNpcs();

    glReady_ = true;
    LOGI("ALGER HOMTI v11.0.0 PHASE-1 UE5 LIGHTING + FAST-Z CSM + IBL Engine ready! (quality=%s, csm=%dx%d x%d, maxTex=%d, aniso=%.1fx, colliders=%zu, barriers=%d, npcs=%zu, hanouts=%zu, flags=%zu, extSlots=%d)",
         qProf.name, shadowSize_, shadowSize_, shadowCascades_, maxTexSize_, activeAniso_, colliders_.size(), GetBarrierTotalCount(), npcs_.size(), hanoutShops_.size(), algeriaFlags_.size(), EXT_GLB_COUNT);
    return true;
}

#if defined(ELBAHDJA_METAL)
// ============================================================================
// v20.0.0 FATAKA — Metal (MSL) backend wiring. All of this compiles ONLY for
// the iOS target (ELBAHDJA_METAL). The GLES path above stays byte-identical.
// The Metal path is render-equivalent in intent. Sky dome + terrain splat were
// ported to MSL in the follow-up commit (fataka_sky_*, fataka_terrain_fragment);
// water/particles/flags still have no MSL entry points and no-op in Metal mode.
// ============================================================================

static void MetalFillIdentityMat4(float* out16)
{
    std::memset(out16, 0, 16 * sizeof(float));
    out16[0] = out16[5] = out16[10] = out16[15] = 1.0f;
}

void NativeEngine::SetMetalLayer(void* caMetalLayer)
{
    metalLayer_ = caMetalLayer;
}

void NativeEngine::SetMetalEnabled(bool enabled)
{
    metalEnabled_ = enabled && metalDevice_ != nullptr;
}

void NativeEngine::EnsureMetalTargets(std::uint32_t width, std::uint32_t height)
{
    if (!metalDevice_) return;
    if (width == 0 || height == 0) return;
    if (metalDepthTex_ != 0 && metalDepthW_ == width && metalDepthH_ == height) return;
    if (metalDepthTex_ != 0) metalDevice_->DestroyTexture(metalDepthTex_);
    ElBahdja::Render::TextureDesc dd{};
    dd.format = ElBahdja::Render::PixelFormat::Depth32Float;
    dd.width = width;
    dd.height = height;
    dd.mipLevels = 1;
    dd.usage = static_cast<std::uint32_t>(ElBahdja::Render::TextureUsage::DepthTarget);
    dd.debugName = "metal_main_depth";
    metalDepthTex_ = metalDevice_->CreateTexture(dd, nullptr, 0);
    metalDepthW_ = width;
    metalDepthH_ = height;
}

void NativeEngine::CreateMetalPipelines()
{
    using namespace ElBahdja::Render;
    if (!metalDevice_) return;
    const float slope = GfxConfig::kShadowPolySlopeFactor;
    const float units = GfxConfig::kShadowPolyUnits;

    auto makePbr = [&](CullMode cull, bool blend) -> std::uint64_t {
        PipelineDesc pd{};
        pd.vertexShader = "fataka_pbr_vertex";
        pd.fragmentShader = "fataka_pbr_fragment";
        pd.topology = Topology::Triangles;
        pd.cull = cull;
        pd.msaaSamples = 4;
        pd.depth.enabled = true;
        pd.depth.write = true;
        pd.depth.compare = CompareOp::LessEqual;
        pd.depthFormat = PixelFormat::Depth32Float;
        pd.colorFormat0 = PixelFormat::BGRA8Unorm;
        if (blend) {
            pd.blend.enabled = true;               // SrcAlpha / OneMinusSrcAlpha (defaults)
            pd.blend.srcColor = BlendFactor::SrcAlpha;
            pd.blend.dstColor = BlendFactor::OneMinusSrcAlpha;
            pd.blend.srcAlpha = BlendFactor::One;
            pd.blend.dstAlpha = BlendFactor::OneMinusSrcAlpha;
        }
        pd.debugName = "fataka_pbr";
        return metalDevice_->CreatePipeline(pd);
    };

    metalPsoOpaque_    = makePbr(CullMode::Back, false);
    metalPsoOpaqueDbl_ = makePbr(CullMode::None, false);
    metalPsoBlend_     = makePbr(CullMode::Back, true);
    metalPsoBlendDbl_  = makePbr(CullMode::None, true);

    PipelineDesc sd{};
    sd.vertexShader = "fataka_pbr_vertex";
    sd.fragmentShader = "fataka_shadow_fragment"; // backend sniffs "shadow" → depth-only PSO
    sd.topology = Topology::Triangles;
    sd.cull = CullMode::Back;
    sd.msaaSamples = 1; // depth-only shadow map: no MSAA (perf + no depth-resolve semantics)
    sd.depth.enabled = true;
    sd.depth.write = true;
    sd.depth.compare = CompareOp::LessEqual;
    sd.depthFormat = PixelFormat::Depth32Float;
    sd.depthBias = true;
    sd.depthBiasConst = units;
    sd.depthBiasSlope = slope;
    sd.colorFormat0 = ElBahdja::Render::PixelFormat::Depth32Float; // depth-only PSO (backend drops color attachments)
    sd.debugName = "fataka_shadow";
    metalPsoShadow_ = metalDevice_->CreatePipeline(sd);

    // Fullscreen sky dome — no depth test/write, no cull, 4x MSAA (matches main pass).
    {
        PipelineDesc pd{};
        pd.vertexShader = "fataka_sky_vertex";
        pd.fragmentShader = "fataka_sky_fragment";
        pd.topology = Topology::Triangles;
        pd.cull = CullMode::None;
        pd.msaaSamples = 4;
        pd.depth.enabled = false; // compare Always, write off (drawn first; sky owns the clear)
        pd.depthFormat = PixelFormat::Depth32Float;
        pd.colorFormat0 = PixelFormat::BGRA8Unorm;
        pd.debugName = "fataka_sky";
        metalPsoSky_ = metalDevice_->CreatePipeline(pd);
    }
    // Splat terrain — depth on (LessEqual, write), no cull (robust to any winding), 4x MSAA.
    {
        PipelineDesc pd{};
        pd.vertexShader = "fataka_terrain_vertex"; // routed to fataka_pbr_vertex (MSL reuse)
        pd.fragmentShader = "fataka_terrain_fragment";
        pd.topology = Topology::Triangles;
        pd.cull = CullMode::None;
        pd.msaaSamples = 4;
        pd.depth.enabled = true;
        pd.depth.write = true;
        pd.depth.compare = CompareOp::LessEqual;
        pd.depthFormat = PixelFormat::Depth32Float;
        pd.colorFormat0 = PixelFormat::BGRA8Unorm;
        pd.debugName = "fataka_terrain";
        metalPsoTerrain_ = metalDevice_->CreatePipeline(pd);
    }
    // Bay of Algiers water — Gerstner swells; src-alpha blend, depth LessEqual + write (GLES parity).
    {
        PipelineDesc pd{};
        pd.vertexShader = "fataka_water_vertex";
        pd.fragmentShader = "fataka_water_fragment";
        pd.topology = Topology::Triangles;
        pd.cull = CullMode::None;
        pd.msaaSamples = 4;
        pd.depth.enabled = true;
        pd.depth.write = true;
        pd.depth.compare = CompareOp::LessEqual;
        pd.depthFormat = PixelFormat::Depth32Float;
        pd.colorFormat0 = PixelFormat::BGRA8Unorm;
        pd.blend.enabled = true;
        pd.blend.srcColor = BlendFactor::SrcAlpha;
        pd.blend.dstColor = BlendFactor::OneMinusSrcAlpha;
        pd.blend.srcAlpha = BlendFactor::One;
        pd.blend.dstAlpha = BlendFactor::OneMinusSrcAlpha;
        pd.debugName = "fataka_water";
        metalPsoWater_ = metalDevice_->CreatePipeline(pd);
    }
    // Billboard particles — smoke/flame/spark/halo; depth test, no write, 4x MSAA.
    // Two flavors: normal alpha blend + additive (GL_SRC_ALPHA, GL_ONE).
    auto makeParticle = [&](bool additive) -> std::uint64_t {
        PipelineDesc pd{};
        pd.vertexShader = "fataka_particle_vertex";
        pd.fragmentShader = "fataka_particle_fragment";
        pd.topology = Topology::Triangles;
        pd.cull = CullMode::None;
        pd.msaaSamples = 4;
        pd.depth.enabled = true;
        pd.depth.write = false;
        pd.depth.compare = CompareOp::LessEqual;
        pd.depthFormat = PixelFormat::Depth32Float;
        pd.colorFormat0 = PixelFormat::BGRA8Unorm;
        pd.blend.enabled = true;
        pd.blend.srcColor = BlendFactor::SrcAlpha;
        pd.blend.dstColor = additive ? BlendFactor::One : BlendFactor::OneMinusSrcAlpha;
        pd.blend.srcAlpha = BlendFactor::One;
        pd.blend.dstAlpha = additive ? BlendFactor::One : BlendFactor::OneMinusSrcAlpha;
        pd.debugName = additive ? "fataka_particle_add" : "fataka_particle_normal";
        return metalDevice_->CreatePipeline(pd);
    };
    metalPsoParticle_ = makeParticle(false);
    metalPsoParticleAdd_ = makeParticle(true);
}

#if defined(ELBAHDJA_METAL)
void NativeEngine::MetalSkyDraw(const Vec3& fwd, const Vec3& right, const Vec3& up, float fovDeg, float aspect)
{
    if (!metalDevice_ || metalPsoSky_ == 0 || metalSkyMesh_ == 0) return;
    auto* renderer = static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get());
    const auto& qProf = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
    ElBahdja::Render::Metal::FatakaSkyUniforms su{};
    const float fv[3] = {fwd.x, fwd.y, fwd.z};
    const float rv[3] = {right.x, right.y, right.z};
    const float uv[3] = {up.x, up.y, up.z};
    const float zv[3] = {skyZenith_.x, skyZenith_.y, skyZenith_.z};
    const float hv[3] = {skyHorizon_.x, skyHorizon_.y, skyHorizon_.z};
    const float dvc[3] = {sunDiscCol_.x, sunDiscCol_.y, sunDiscCol_.z};
    const float sdv[3] = {sunDir_.x, sunDir_.y, sunDir_.z};
    std::memcpy(su.camFwd, fv, sizeof(fv));
    std::memcpy(su.camRight, rv, sizeof(rv));
    std::memcpy(su.camUp, uv, sizeof(uv));
    std::memcpy(su.zenithCol, zv, sizeof(zv));
    std::memcpy(su.horizonCol, hv, sizeof(hv));
    std::memcpy(su.sunDiscCol, dvc, sizeof(dvc));
    su.misc[0] = std::tan(DegToRad(fovDeg) * 0.5f);
    su.misc[1] = aspect;
    su.misc[2] = worldTimeS_;
    su.misc[3] = nightFactor_;
    std::memcpy(su.sunDir, sdv, sizeof(sdv));
    su.screenParams[0] = 1.0f / static_cast<float>(std::max(viewW_, 1));
    su.screenParams[1] = 1.0f / static_cast<float>(std::max(viewH_, 1));
    su.screenParams[2] = qProf.enableFilmPolish ? 1.0f : 0.0f;
    su.screenParams[3] = qProf.enableSunShafts ? 1.0f : 0.0f;
    ElBahdja::Render::MetalRendererSetSkyUniforms(*renderer, su);
    metalDevice_->SetPipeline(metalPsoSky_);
    metalDevice_->SetMeshAndDrawIndexed(metalSkyMesh_, 0, 6, 1);
    ++frameDrawCalls_;
    frameTriangles_ += 2;
}

void NativeEngine::MetalTerrainDraw(const std::uint64_t mesh, int indexCount)
{
    if (!metalDevice_ || metalPsoTerrain_ == 0 || mesh == 0) return;
    auto* renderer = static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get());
    const int groundTex = texUploaded_[TEX_GROUND_REAL] ? TEX_GROUND_REAL : TEX_MED_GRASS;
    const int asphTex   = texUploaded_[TEX_ASPHALT_CRACKED] ? TEX_ASPHALT_CRACKED : TEX_ASPHALT;
    auto texOrWhite = [this](std::uint64_t h) { return h != 0 ? h : metalWhiteTex_; };
    metalDevice_->SetPipeline(metalPsoTerrain_);
    // FatakaDraw carries identity model + neutral material (terrain fragment ignores most fields).
    MetalDrawParams p{};
    p.mesh = mesh;
    p.indexCount = static_cast<std::uint32_t>(indexCount);
    p.roughness = 0.86f;
    p.base = {1.0f, 1.0f, 1.0f};
    p.alpha = 1.0f;
    ElBahdja::Render::Metal::FatakaDrawUniforms du{};
    MetalFillDraw(p, du);
    ElBahdja::Render::MetalRendererSetDrawUniforms(*renderer, du);
    metalDevice_->SetTexture(0, texOrWhite(metalTex_[TEX_PLAZA_GRANITE]));
    metalDevice_->SetTexture(1, texOrWhite(metalTex_[groundTex]));
    metalDevice_->SetTexture(2, texOrWhite(metalTex_[TEX_LIMESTONE]));
    metalDevice_->SetTexture(3, texOrWhite(metalTex_[asphTex]));
    metalDevice_->SetTexture(4, metalShadowTex_);
    metalDevice_->SetTexture(5, metalEnvTex_);
    metalDevice_->SetMeshAndDrawIndexed(mesh, 0, static_cast<std::uint32_t>(indexCount), 1);
    ++frameDrawCalls_;
    frameTriangles_ += static_cast<std::uint32_t>(indexCount / 3);
}
#endif // ELBAHDJA_METAL

void NativeEngine::MetalWaterDraw()
{
    if (!metalDevice_ || metalPsoWater_ == 0 || metalWaterMesh_ == 0) return;
    metalDevice_->SetPipeline(metalPsoWater_);
    metalDevice_->SetTexture(0, metalEnvTex_);
    metalDevice_->SetMeshAndDrawIndexed(metalWaterMesh_, 0, metalWaterIdxCount_, 1);
    ++frameDrawCalls_;
    frameTriangles_ += metalWaterIdxCount_ / 3;
}

void NativeEngine::MetalParticleEmit(const Vec3& camRight, const Vec3& camUp, const Vec3& worldPos, float size,
                                     float rot, const Vec3& rgb, float alpha, float softness, bool additive)
{
    if (!metalDevice_ || metalParticleQuadMesh_ == 0) return;
    auto* renderer = static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get());
    ElBahdja::Render::Metal::FatakaParticleUniforms pu{};
    pu.worldPosSize[0] = worldPos.x; pu.worldPosSize[1] = worldPos.y; pu.worldPosSize[2] = worldPos.z;
    pu.worldPosSize[3] = size;
    pu.color[0] = rgb.x; pu.color[1] = rgb.y; pu.color[2] = rgb.z; pu.color[3] = alpha;
    pu.camRight[0] = camRight.x; pu.camRight[1] = camRight.y; pu.camRight[2] = camRight.z;
    pu.camUp[0] = camUp.x; pu.camUp[1] = camUp.y; pu.camUp[2] = camUp.z;
    pu.misc[0] = rot; pu.misc[1] = softness;
    ElBahdja::Render::MetalRendererSetParticleUniforms(*renderer, pu);
    metalDevice_->SetPipeline(additive ? metalPsoParticleAdd_ : metalPsoParticle_);
    metalDevice_->SetMeshAndDrawIndexed(metalParticleQuadMesh_, 0, 6, 1);
    ++frameDrawCalls_;
    frameTriangles_ += 2;
}

void NativeEngine::MetalParticlesDraw(const Vec3& camRight, const Vec3& camUp)
{
    if (!metalDevice_ || metalPsoParticle_ == 0) return;

    // 1. Curl-noise cigarette smoke wisps (hero)
    const Vec3 smokeTint = (timePreset_ == TimeOfDayPreset::GoldenSunset)
        ? Vec3{0.96f, 0.84f, 0.72f}
        : (timePreset_ == TimeOfDayPreset::AlgiersNight)
            ? Vec3{0.62f, 0.72f, 0.86f}
            : Vec3{0.92f, 0.96f, 1.0f};
    for (const auto& sp : hero_.GetSmokeParticles())
    {
        const float a = Clamp(sp.opacity * (sp.fromMouth ? 0.56f : 0.44f), 0.0f, 0.78f);
        if (a < 0.01f) continue;
        MetalParticleEmit(camRight, camUp, sp.position, std::max(0.045f, sp.radiusM * 2.4f), sp.rotation,
                          smokeTint, a, sp.fromMouth ? 1.35f : 1.65f, false);
    }

    // 2. Alpha-blended FX (tire drift smoke, gunpowder wisps)
    for (const auto& p : fxParticles_)
    {
        if (p.additive) continue;
        const float u = Clamp(p.age / std::max(p.life, 0.01f), 0.0f, 1.0f);
        const float a = p.alpha * (1.0f - u);
        MetalParticleEmit(camRight, camUp, p.pos, p.size, p.rot, p.color, a, p.softness, false);
    }

    // 3. Additive glowing FX (lighter sparks, eternal flame embers, night halos)
    for (const auto& p : fxParticles_)
    {
        if (!p.additive) continue;
        const float u = Clamp(p.age / std::max(p.life, 0.01f), 0.0f, 1.0f);
        const float a = p.alpha * (1.0f - u * u);
        MetalParticleEmit(camRight, camUp, p.pos, p.size, p.rot, p.color, a, p.softness, true);
    }

    if (nightFactor_ > 0.15f)
    {
        const Vec3 pPos = hero_.GetState().position;
        for (const auto& l : lamps_)
        {
            if (LengthXZ(l.pos - pPos) > 165.0f) continue;
            MetalParticleEmit(camRight, camUp, Vec3{l.pos.x, l.pos.y + 6.4f, l.pos.z}, 2.3f, 0.0f,
                              Vec3{1.0f, 0.78f, 0.36f}, 0.34f * nightFactor_, 2.4f, true);
        }
        // v20 fix: REMOVED the 24m "monument floodlight aura" quad that floated 48m above Maqam
        // Echahid — a giant soft square hanging in the sky (user-reported artifact). The real
        // emerald Maqam floodlights remain via the night point lights + decal lighting.
    }

    // Flashing Blue/Red Police Barrage DGSN rooftop beacon halos
    {
        const Vec3 pPos = hero_.GetState().position;
        const bool blueOn = (std::fmod(worldTimeS_ * 4.2f, 1.0f) < 0.5f);
        const float haloAlpha = 0.26f + nightFactor_ * 0.42f;
        for (const auto& br : barrages_)
        {
            if (LengthXZ(br.pos - pPos) > 190.0f) continue;
            const float c = std::cos(br.yaw), s = std::sin(br.yaw);
            const float lx = blueOn ? 4.42f : 5.18f;
            const float bx = br.pos.x + lx * c;
            const float bz = br.pos.z + lx * s;
            MetalParticleEmit(camRight, camUp, Vec3{bx, br.pos.y + 3.05f, bz}, 1.45f + nightFactor_ * 1.15f, 0.0f,
                              blueOn ? Vec3{0.14f, 0.58f, 1.0f} : Vec3{1.0f, 0.16f, 0.12f},
                              haloAlpha, 2.2f, true);
        }
    }
}

void NativeEngine::MetalPushFrameUniforms(const Mat4& viewProj, const Mat4& lightVP0, const Mat4& lightVP1) const
{
    if (!metalDevice_) return;
    auto* renderer = static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get());
    ElBahdja::Render::Metal::FatakaFrameUniforms fu{};
    std::memcpy(fu.viewProj, viewProj.m, sizeof(fu.viewProj));
    std::memcpy(fu.lightVP0, lightVP0.m, sizeof(fu.lightVP0));
    std::memcpy(fu.lightVP1, lightVP1.m, sizeof(fu.lightVP1));
    fu.camPosExposure[0] = camPos_.x;
    fu.camPosExposure[1] = camPos_.y;
    fu.camPosExposure[2] = camPos_.z;
    fu.camPosExposure[3] = exposure_;
    fu.sunDirNight[0] = sunDir_.x;
    fu.sunDirNight[1] = sunDir_.y;
    fu.sunDirNight[2] = sunDir_.z;
    fu.sunDirNight[3] = nightFactor_;
    fu.sunColor[0] = sunColor_.x;
    fu.sunColor[1] = sunColor_.y;
    fu.sunColor[2] = sunColor_.z;
    fu.skyColor[0] = skyColor_.x;
    fu.skyColor[1] = skyColor_.y;
    fu.skyColor[2] = skyColor_.z;
    fu.bounceColor[0] = bounceColor_.x;
    fu.bounceColor[1] = bounceColor_.y;
    fu.bounceColor[2] = bounceColor_.z;
    fu.fogColorFogStart[0] = fogColor_.x;
    fu.fogColorFogStart[1] = fogColor_.y;
    fu.fogColorFogStart[2] = fogColor_.z;
    fu.fogColorFogStart[3] = fogStart_;
    const auto& qProf = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
    fu.screenParams[0] = 1.0f / static_cast<float>(std::max(viewW_, 1));
    fu.screenParams[1] = 1.0f / static_cast<float>(std::max(viewH_, 1));
    fu.screenParams[2] = qProf.enableFilmPolish ? 1.0f : 0.0f;
    fu.screenParams[3] = qProf.enableSunShafts ? 1.0f : 0.0f;
    fu.pointLightPosR0[0] = pt0Pos_.x; fu.pointLightPosR0[1] = pt0Pos_.y; fu.pointLightPosR0[2] = pt0Pos_.z; fu.pointLightPosR0[3] = pt0Rad_;
    fu.pointLightPosR1[0] = pt1Pos_.x; fu.pointLightPosR1[1] = pt1Pos_.y; fu.pointLightPosR1[2] = pt1Pos_.z; fu.pointLightPosR1[3] = pt1Rad_;
    fu.pointLightPosR2[0] = pt2Pos_.x; fu.pointLightPosR2[1] = pt2Pos_.y; fu.pointLightPosR2[2] = pt2Pos_.z; fu.pointLightPosR2[3] = pt2Rad_;
    fu.pointLightCol0[0] = pt0Col_.x; fu.pointLightCol0[1] = pt0Col_.y; fu.pointLightCol0[2] = pt0Col_.z;
    fu.pointLightCol1[0] = pt1Col_.x; fu.pointLightCol1[1] = pt1Col_.y; fu.pointLightCol1[2] = pt1Col_.z;
    fu.pointLightCol2[0] = pt2Col_.x; fu.pointLightCol2[1] = pt2Col_.y; fu.pointLightCol2[2] = pt2Col_.z;
    fu.fogEnd = fogEnd_;
    fu.vibrance = vibrance_;
    fu.time = worldTimeS_;
    fu.shadowTexel = 1.0f / static_cast<float>(std::max(shadowSize_, 1));
    fu.hasCascade1 = 0.0f; // single cascade (Metal path, v20 alpha)
    fu.useShadow = (metalShadowTex_ != 0) ? 1.0f : 0.0f;
    fu.pad0 = (weatherMode_ == 3) ? 1.0f : 0.0f;
    ElBahdja::Render::MetalRendererSetFrameUniforms(*renderer, fu);
}

void NativeEngine::MetalFillDraw(const MetalDrawParams& p, ElBahdja::Render::Metal::FatakaDrawUniforms& du) const
{
    std::memcpy(du.model, p.model.m, sizeof(du.model));
    if (p.hasLocalNorm)
        std::memcpy(du.localNorm, p.localNorm.m, sizeof(du.localNorm));
    else
        MetalFillIdentityMat4(du.localNorm);
    if (p.hasBones && p.bones)
        std::memcpy(du.bones, p.bones, sizeof(du.bones));
    else
        for (int i = 0; i < 14; ++i) MetalFillIdentityMat4(du.bones[i]);
    std::memcpy(du.rigA, p.rigA, sizeof(du.rigA));
    std::memcpy(du.rigB, p.rigB, sizeof(du.rigB));
    std::memcpy(du.rigC, p.rigC, sizeof(du.rigC));
    du.baseColor[0] = p.base.x; du.baseColor[1] = p.base.y; du.baseColor[2] = p.base.z; du.baseColor[3] = p.alpha;
    du.emissive[0] = p.emissive.x * p.emissiveBoost;
    du.emissive[1] = p.emissive.y * p.emissiveBoost;
    du.emissive[2] = p.emissive.z * p.emissiveBoost;
    du.uvScalePad[0] = p.uvScaleX; du.uvScalePad[1] = p.uvScaleY;
    du.metallic = p.metallic;
    du.roughness = p.roughness;
    du.clearcoat = p.clearcoat;
    du.triplanar = p.triplanar;
    du.matKind = p.matKind;
    du.bumpStrength = p.bumpStrength;
    du.hasTex = p.hasTex;
    du.texMode = p.texMode;
}

void NativeEngine::MetalDraw(const MetalDrawParams& p)
{
    using namespace ElBahdja::Render;
    if (!metalDevice_ || metalPsoOpaque_ == 0) return;
    auto* renderer = static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get());

    std::uint64_t pso = 0;
    if (p.blend)       pso = p.doubleSided ? metalPsoBlendDbl_ : metalPsoBlend_;
    else               pso = p.doubleSided ? metalPsoOpaqueDbl_ : metalPsoOpaque_;
    if (pso == 0) pso = metalPsoOpaque_;
    metalDevice_->SetPipeline(pso);

    ElBahdja::Render::Metal::FatakaDrawUniforms du{};
    MetalFillDraw(p, du);
    ElBahdja::Render::MetalRendererSetDrawUniforms(*renderer, du);

    metalDevice_->SetTexture(0, p.albedo != 0 ? p.albedo : metalWhiteTex_);
    metalDevice_->SetTexture(1, metalShadowTex_);                 // depth2d — PBR sampler(1)
    metalDevice_->SetTexture(2, metalEnvTex_);                    // texturecube — always bound (IBL unconditional)
    if (p.lacoste != 0) metalDevice_->SetTexture(3, p.lacoste);   // albedo Lacoste decal (optional)
    else if (metalTex_[TEX_LACOSTE_LOGO] != 0) metalDevice_->SetTexture(3, metalTex_[TEX_LACOSTE_LOGO]);
    else metalDevice_->SetTexture(3, metalWhiteTex_);

    metalDevice_->SetMeshAndDrawIndexed(p.mesh, 0, p.indexCount, 1);
    ++frameDrawCalls_;
    frameTriangles_ += p.indexCount / 3;
}

void NativeEngine::MetalDrawShadow(const MetalDrawParams& p)
{
    using namespace ElBahdja::Render;
    if (!metalDevice_ || metalPsoShadow_ == 0) return;
    auto* renderer = static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get());
    metalDevice_->SetPipeline(metalPsoShadow_);
    ElBahdja::Render::Metal::FatakaDrawUniforms du{};
    MetalFillDraw(p, du);
    ElBahdja::Render::MetalRendererSetDrawUniforms(*renderer, du);
    metalDevice_->SetMeshAndDrawIndexed(p.mesh, 0, p.indexCount, 1);
    ++frameDrawCalls_;
    frameTriangles_ += p.indexCount / 3;
}

void NativeEngine::MetalShadowPass(const Mat4& nearVP, float nearCullRadiusM)
{
    using namespace ElBahdja::Render;
    if (!metalDevice_ || metalShadowTex_ == 0 || metalPsoShadow_ == 0) return;

    metalDevice_->SetPipeline(metalPsoShadow_); // before the pass: backend derives sample count from bound pipeline
    RenderPassDesc sp{};
    sp.colorCount = 0;                    // depth-only extension (S2b documented)
    sp.hasDepth = true;
    sp.depth.texture = metalShadowTex_;
    sp.depth.load = LoadOp::Clear;
    sp.depth.store = StoreOp::Store;
    sp.depth.clearDepth = 1.0f;
    metalDevice_->BeginRenderPass(sp);
    metalDevice_->SetViewport(Viewport{0.0f, 0.0f, static_cast<float>(shadowSize_), static_cast<float>(shadowSize_), 0.0f, 1.0f});
    metalDevice_->SetScissor(ScissorRect{0, 0, static_cast<std::uint32_t>(shadowSize_), static_cast<std::uint32_t>(shadowSize_)});
    // Frame block with lightVP as viewProj: wp = casters are drawn with draw.model; lightVP transforms light space.
    MetalPushFrameUniforms(nearVP, nearVP, nearVP);
    // Reuses the exact GLES caster list (Maqam / mosques / casbah / sandbags / vehicles / etc.)
    RenderShadowCasters(nearVP, nearCullRadiusM, false);
    metalDevice_->EndRenderPass();
    // NOTE: far cascade (cascade 1) is NOT ported yet — single cascade only in the Metal path v1.
}

bool NativeEngine::InitMetal()
{
    metalReady_ = false;
    metalEnabled_ = false;
    lastError_.clear();

    metalDevice_ = ElBahdja::Render::CreateMetalRenderer();
    if (!metalDevice_) {
        lastError_ = "CreateMetalRenderer failed";
        return false;
    }
    if (!metalLayer_ ||
        !ElBahdja::Render::MetalRendererAttachLayer(
            *static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get()), metalLayer_))
    {
        lastError_ = "MetalRendererAttachLayer failed (CAMetalLayer missing or Metal unsupported)";
        metalDevice_.reset();
        return false;
    }
    // Enable IMMEDIATELY so texture/env uploads from the world builds below all
    // take the Metal branch (InitGL parity path leaves glReady_ == false — no GL context).
    metalEnabled_ = true;

    // 1x1 white albedo fallback (untextured batches still sample a valid texture).
    {
        const std::uint8_t px[4] = {255, 255, 255, 255};
        ElBahdja::Render::TextureDesc td{};
        td.format = ElBahdja::Render::PixelFormat::RGBA8Unorm;
        td.width = 1; td.height = 1; td.mipLevels = 1;
        td.usage = static_cast<std::uint32_t>(ElBahdja::Render::TextureUsage::ShaderRead);
        td.debugName = "metal_white";
        metalWhiteTex_ = metalDevice_->CreateTexture(td, px, sizeof(px));
    }

    // Wire the batch sink BEFORE any mesh build so every uploaded batch also
    // gets a Metal mesh handle. Captures `this`; lifecycle == this engine.
    gMetalBatchSink = [this](const std::vector<GpuVertex>& verts, const std::vector<std::uint32_t>& indices, GpuDrawBatch& b) {
        ElBahdja::Render::MeshDesc md{};
        md.vertexStride = static_cast<std::uint32_t>(sizeof(GpuVertex)); // 48 == FatakaGpuVertex layout
        md.vertexCount = static_cast<std::uint32_t>(verts.size());
        md.indexCount = static_cast<std::uint32_t>(indices.size());
        md.indexed = true;
        md.debugName = "engine_batch";
        b.metalMesh = metalDevice_->CreateMesh(md, verts.data(), verts.size() * sizeof(GpuVertex),
                                               indices.data(), indices.size() * sizeof(std::uint32_t));
    };

    CreateMetalPipelines();

    // Fullscreen sky quad (4 NDC verts + 6 indices; content irrelevant — fataka_sky_vertex synthesizes from vertex_id).
    if (metalDevice_)
    {
        const ElBahdja::Render::Metal::FatakaGpuVertex quad[4] = {};
        const std::uint32_t quadIdx[6] = {0, 1, 2, 0, 2, 3};
        ElBahdja::Render::MeshDesc skyMd{};
        skyMd.vertexStride = static_cast<std::uint32_t>(sizeof(ElBahdja::Render::Metal::FatakaGpuVertex));
        skyMd.vertexCount = 4;
        skyMd.indexCount = 6;
        skyMd.indexed = true;
        skyMd.debugName = "metal_sky_quad";
        metalSkyMesh_ = metalDevice_->CreateMesh(skyMd, quad, sizeof(quad), quadIdx, sizeof(quadIdx));
        // Particle billboard quad (same shape; fataka_particle_vertex synthesizes corners from vertex_id).
        ElBahdja::Render::MeshDesc pqMd{};
        pqMd.vertexStride = static_cast<std::uint32_t>(sizeof(ElBahdja::Render::Metal::FatakaGpuVertex));
        pqMd.vertexCount = 4;
        pqMd.indexCount = 6;
        pqMd.indexed = true;
        pqMd.debugName = "metal_particle_quad";
        metalParticleQuadMesh_ = metalDevice_->CreateMesh(pqMd, quad, sizeof(quad), quadIdx, sizeof(quadIdx));
        // Algiers Bay water mesh — same warped grid as the GLES build (±2600 m to the horizon).
        {
            constexpr int gx = 56, gz = 34;
            std::vector<ElBahdja::Render::Metal::FatakaGpuVertex> wv(static_cast<std::size_t>((gx + 1) * (gz + 1)));
            std::vector<std::uint32_t> wi;
            wi.reserve(static_cast<std::size_t>(gx * gz * 6));
            for (int j = 0; j <= gz; ++j)
            {
                const float tz = static_cast<float>(j) / gz;
                const float z = Lerp(-2600.0f, -352.0f, tz * tz * 0.45f + tz * 0.55f);
                for (int i = 0; i <= gx; ++i)
                {
                    const float tx = static_cast<float>(i) / gx;
                    const float x = Lerp(-2600.0f, 2600.0f, tx);
                    auto& vx = wv[static_cast<std::size_t>(j * (gx + 1) + i)];
                    vx.position[0] = x; vx.position[1] = -0.25f; vx.position[2] = z;
                    vx.normal[1] = 1.0f;
                    vx.uv[0] = x * 0.01f; vx.uv[1] = z * 0.01f;
                    vx.color[3] = 1.0f;
                }
            }
            for (int j = 0; j < gz; ++j)
            {
                for (int i = 0; i < gx; ++i)
                {
                    const std::uint32_t row0 = static_cast<std::uint32_t>(j * (gx + 1) + i);
                    const std::uint32_t row1 = row0 + (gx + 1);
                    wi.push_back(row0); wi.push_back(row1); wi.push_back(row0 + 1);
                    wi.push_back(row0 + 1); wi.push_back(row1); wi.push_back(row1 + 1);
                }
            }
            ElBahdja::Render::MeshDesc wmd{};
            wmd.vertexStride = static_cast<std::uint32_t>(sizeof(ElBahdja::Render::Metal::FatakaGpuVertex));
            wmd.vertexCount = static_cast<std::uint32_t>(wv.size());
            wmd.indexCount = static_cast<std::uint32_t>(wi.size());
            wmd.indexed = true;
            wmd.debugName = "metal_water_bay";
            metalWaterMesh_ = metalDevice_->CreateMesh(wmd, wv.data(), wv.size() * sizeof(ElBahdja::Render::Metal::FatakaGpuVertex),
                                                      wi.data(), wi.size() * sizeof(std::uint32_t));
            metalWaterIdxCount_ = static_cast<std::uint32_t>(wi.size());
        }
    }

    // Identical time-of-day state init as InitGL (IBL bake happens via metal branch).
    const auto& initPal = GfxConfig::GetTimeOfDayPalette(static_cast<int>(timePreset_));
    sunDir_      = initPal.sunDirRaw.Normalized();
    sunColor_    = initPal.sunColor;
    skyColor_    = initPal.skyColor;
    bounceColor_ = initPal.bounceColor;
    fogColor_    = initPal.fogColor;
    skyZenith_   = initPal.skyZenith;
    skyHorizon_  = initPal.skyHorizon;
    sunDiscCol_  = initPal.sunDiscCol;
    nightFactor_ = initPal.nightFactor;
    envBakedTimePreset_ = -1;
    envBakedWeather_ = -1;
    RebuildEnvCubemap(); // metal branch rebuilds as cube texture

    const auto& qProf = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
    shadowSize_    = qProf.shadowCascadeSize;
    shadowCascades_ = 1; // metal path: single cascade (far cascade unported)
    {
        ElBahdja::Render::TextureDesc sd{};
        sd.format = ElBahdja::Render::PixelFormat::Depth32Float;
        sd.width = static_cast<std::uint32_t>(shadowSize_);
        sd.height = static_cast<std::uint32_t>(shadowSize_);
        sd.mipLevels = 1;
        sd.usage = static_cast<std::uint32_t>(ElBahdja::Render::TextureUsage::DepthTarget) |
                   static_cast<std::uint32_t>(ElBahdja::Render::TextureUsage::ShaderRead); // sampled as depth2d
        sd.debugName = "metal_shadow_map";
        metalShadowTex_ = metalDevice_->CreateTexture(sd, nullptr, 0);
    }

    // Same world builds as GLES init — GL calls inside are inert without a context;
    // every uploaded batch additionally flows through gMetalBatchSink into Metal meshes.
    BuildStaticWorldMeshes();
    BuildCharacterAndVehicleMeshes();
    BuildProceduralPropsAndDecals();
    BuildCafeTerraceAndHarbor();
    BuildDzairStreetDetails();
    BuildAlgiersStreetRealismV9();
    BuildSummerPromenadeV22();
    InitAlgerianNpcs();

    metalReady_ = true;
    LOGI("ALGER HOMTI v20.0.0 FATAKA — Metal backend ready (%dx%d shadow, %d C++ meshes)",
         shadowSize_, shadowSize_, EXT_GLB_COUNT);
    return true;
}
#endif // ELBAHDJA_METAL

void ExternalGlbSlot::Destroy()
{
    if (ebo) glDeleteBuffers(1, &ebo);
    if (skinVbo) glDeleteBuffers(1, &skinVbo);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (albedoTex) glDeleteTextures(1, &albedoTex);
    vao = vbo = skinVbo = ebo = albedoTex = 0;
    indexCount = 0;
    hasLbsSkin = false;
    hasWheelRig = false;
    hasTex = false;
    ready = false;
}

void NativeEngine::ShutdownGL()
{
    if (!glReady_) return;
    for (int s = 0; s < EXT_GLB_COUNT; ++s) extGlbs_[s].Destroy();
    extGlbLoadedCount_ = 0;
    meshAlleyWires_.Destroy();
    meshTerrain_.Destroy();
    meshDistantHills_.Destroy();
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
    meshJersey_.Destroy();
    meshGuardrail_.Destroy();
    meshBarrage_.Destroy();
    meshBollard_.Destroy();
    meshBillboard_.Destroy();
    meshGantry_.Destroy();
    meshBusShelter_.Destroy();
    meshDgsnStation_.Destroy();
    meshGrandCafe_.Destroy();
    meshSeTramCitadis_.Destroy();
    meshSeTramStation_.Destroy();
    meshPolyclinicBordj_.Destroy();
    meshOttomanFort_.Destroy();
    meshCommuneSign_.Destroy();
    meshStopSign_.Destroy();
    meshLimeTree_.Destroy();
    meshDinarPickup_.Destroy();
    meshCurbs_.Destroy();
    meshSidewalks_.Destroy();
    meshOverheadWires_.Destroy();
    meshWheel3d_.Destroy();
    for (int qp = 0; qp < 4; ++qp) meshQamisPart_[qp].Destroy();
    meshTmax_.Destroy();
    for (auto& bm : meshBikes_) bm.Destroy();
    meshMotoDriver_.Destroy();
    meshMotoCoxi_.Destroy();
    meshMotoJockey_.Destroy();
    meshStreetRealismV9_.Destroy();
    meshSummerPromenadeV22_.Destroy();
    for (auto& cm : meshCars_) cm.Destroy();
    meshCars_.clear();
    meshKrondari_.Destroy();
    meshPistol_.Destroy();
    meshHumanTorso_.Destroy();
    meshHumanPelvis_.Destroy();
    meshHumanUpperArm_.Destroy();
    meshHumanForearm_.Destroy();
    meshHumanHand_.Destroy();
    meshHumanThigh_.Destroy();
    meshHumanCalf_.Destroy();
    meshHumanSneaker_.Destroy();
    for (int h = 0; h < 4; ++h) meshHumanHead_[h].Destroy();
    meshHumanPhone_.Destroy();

    auto delBatch = [](GpuDrawBatch& b)
    {
        if (b.ebo) glDeleteBuffers(1, &b.ebo);
        if (b.vbo) glDeleteBuffers(1, &b.vbo);
        if (b.vao) glDeleteVertexArrays(1, &b.vao);
        b.vao = b.vbo = b.ebo = 0;
    };
    delBatch(batchUnitBox_);
    delBatch(batchTexQuad_);
    delBatch(batchAlgeriaFlag_);
    delBatch(batchShadowEllipse_);
#if !defined(__ANDROID__)
    meshSoccerBall_.Destroy();
#endif
    delBatch(batchHanoutFacade_);

    if (fsQuadVbo_) glDeleteBuffers(1, &fsQuadVbo_);
    if (fsQuadVao_) glDeleteVertexArrays(1, &fsQuadVao_);
    if (waterEbo_) glDeleteBuffers(1, &waterEbo_);
    if (waterVbo_) glDeleteBuffers(1, &waterVbo_);
    if (waterVao_) glDeleteVertexArrays(1, &waterVao_);
    fsQuadVao_ = fsQuadVbo_ = waterVao_ = waterVbo_ = waterEbo_ = 0;

    if (shadowDepthTex_) glDeleteTextures(1, &shadowDepthTex_);
    if (shadowFbo_) glDeleteFramebuffers(1, &shadowFbo_);
    if (envCubeTex_) glDeleteTextures(1, &envCubeTex_);
    shadowFbo_ = shadowDepthTex_ = envCubeTex_ = 0;
    farCascadeValid_ = false;
    envBakedTimePreset_ = envBakedWeather_ = -1;
    std::memset(texSlotVramMB_, 0, sizeof(texSlotVramMB_));
    std::memset(extGlbVramMB_, 0, sizeof(extGlbVramMB_));
    estTexVramMB_ = 0.0f;

    glDeleteTextures(TEX_COUNT, textures_);
    std::memset(textures_, 0, sizeof(textures_));
    std::memset(texUploaded_, 0, sizeof(texUploaded_));

    auto delProg = [](GLuint& p) { if (p) { glDeleteProgram(p); p = 0; } };
    delProg(progShadow_);
    delProg(progPbr_);
    delProg(progTerrain_);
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
    progTerrain_ = LinkProgram(Shaders::kTerrainVert, Shaders::kTerrainFrag, lastError_);
    if (!progTerrain_) return false;
    progSky_ = LinkProgram(Shaders::kSkyVert, Shaders::kSkyFrag, lastError_);
    if (!progSky_) return false;
    progWater_ = LinkProgram(Shaders::kWaterVert, Shaders::kWaterFrag, lastError_);
    if (!progWater_) return false;
    progParticle_ = LinkProgram(Shaders::kParticleVert, Shaders::kParticleFrag, lastError_);
    if (!progParticle_) return false;

    auto loc = [&](const char* n) { return glGetUniformLocation(progPbr_, n); };
    pbrLoc_.uModel        = loc("uModel");
    pbrLoc_.uLocalNorm    = loc("uLocalNorm");
    pbrLoc_.uViewProj     = loc("uViewProj");
    pbrLoc_.uLightVP      = loc("uLightVP");
    pbrLoc_.uLightVP1     = loc("uLightVP1");
    pbrLoc_.uUVScale      = loc("uUVScale");
    pbrLoc_.uRigA         = loc("uRigA");
    pbrLoc_.uRigB         = loc("uRigB");
    pbrLoc_.uRigC         = loc("uRigC");
    pbrLoc_.uBones        = loc("uBones[0]");

    shadowLoc_.uLightMVP  = glGetUniformLocation(progShadow_, "uLightMVP");
    shadowLoc_.uLocalNorm = glGetUniformLocation(progShadow_, "uLocalNorm");
    shadowLoc_.uRigA      = glGetUniformLocation(progShadow_, "uRigA");
    shadowLoc_.uRigB      = glGetUniformLocation(progShadow_, "uRigB");
    shadowLoc_.uRigC      = glGetUniformLocation(progShadow_, "uRigC");
    shadowLoc_.uBones     = glGetUniformLocation(progShadow_, "uBones[0]");
    pbrLoc_.uBaseColor    = loc("uBaseColor");
    pbrLoc_.uEmissive     = loc("uEmissive");
    pbrLoc_.uMetallic     = loc("uMetallic");
    pbrLoc_.uRoughness    = loc("uRoughness");
    pbrLoc_.uClearcoat    = loc("uClearcoat");
    pbrLoc_.uHasTex       = loc("uHasTex");
    pbrLoc_.uTriplanar    = loc("uTriplanar");
    pbrLoc_.uMatKind      = loc("uMatKind");
    pbrLoc_.uBumpStrength = loc("uBumpStrength");
    pbrLoc_.uUseShadow    = loc("uUseShadow");
    pbrLoc_.uShadowTexel  = loc("uShadowTexel");
    pbrLoc_.uHasCascade1  = loc("uHasCascade1");
    pbrLoc_.uNightFactor  = loc("uNightFactor");
    pbrLoc_.uTime         = loc("uTime");
    pbrLoc_.uScreenParams = loc("uScreenParams");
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
    pbrLoc_.uRain         = loc("uRain");
    pbrLoc_.uPt0PosR      = loc("uPointLight0PosR");
    pbrLoc_.uPt0Col       = loc("uPointLight0Col");
    pbrLoc_.uPt1PosR      = loc("uPointLight1PosR");
    pbrLoc_.uPt1Col       = loc("uPointLight1Col");
    pbrLoc_.uPt2PosR      = loc("uPointLight2PosR");
    pbrLoc_.uPt2Col       = loc("uPointLight2Col");
    pbrLoc_.uAlbedoTex    = loc("uAlbedoTex");
    pbrLoc_.uShadowMap    = loc("uShadowMap");
    pbrLoc_.uLacosteTex   = loc("uLacosteTex");
    pbrLoc_.uEnvMap       = loc("uEnvMap");

    auto tloc = [&](const char* n) { return glGetUniformLocation(progTerrain_, n); };
    terrLoc_.uViewProj     = tloc("uViewProj");
    terrLoc_.uLightVP      = tloc("uLightVP");
    terrLoc_.uLightVP1     = tloc("uLightVP1");
    terrLoc_.uTexPlaza     = tloc("uTexPlaza");
    terrLoc_.uTexGrass     = tloc("uTexGrass");
    terrLoc_.uTexRock      = tloc("uTexRock");
    terrLoc_.uTexAsphalt   = tloc("uTexAsphalt");
    terrLoc_.uShadowMap    = tloc("uShadowMap");
    terrLoc_.uEnvMap       = tloc("uEnvMap");
    terrLoc_.uUseShadow    = tloc("uUseShadow");
    terrLoc_.uShadowTexel  = tloc("uShadowTexel");
    terrLoc_.uHasCascade1  = tloc("uHasCascade1");
    terrLoc_.uScreenParams = tloc("uScreenParams");
    terrLoc_.uCamPos       = tloc("uCamPos");
    terrLoc_.uSunDir       = tloc("uSunDir");
    terrLoc_.uSunColor     = tloc("uSunColor");
    terrLoc_.uSkyColor     = tloc("uSkyColor");
    terrLoc_.uBounceColor  = tloc("uBounceColor");
    terrLoc_.uFogColor     = tloc("uFogColor");
    terrLoc_.uFogStart     = tloc("uFogStart");
    terrLoc_.uFogEnd       = tloc("uFogEnd");
    terrLoc_.uExposure     = tloc("uExposure");
    terrLoc_.uVibrance     = tloc("uVibrance");
    terrLoc_.uRain         = tloc("uRain");
    terrLoc_.uPt0PosR     = tloc("uPointLight0PosR");
    terrLoc_.uPt0Col      = tloc("uPointLight0Col");
    terrLoc_.uPt1PosR     = tloc("uPointLight1PosR");
    terrLoc_.uPt1Col      = tloc("uPointLight1Col");
    terrLoc_.uPt2PosR     = tloc("uPointLight2PosR");
    terrLoc_.uPt2Col      = tloc("uPointLight2Col");

    auto sloc = [&](const char* n) { return glGetUniformLocation(progSky_, n); };
    skyLoc_.uCamFwd       = sloc("uCamFwd");
    skyLoc_.uCamRight     = sloc("uCamRight");
    skyLoc_.uCamUp        = sloc("uCamUp");
    skyLoc_.uTanHalfFov   = sloc("uTanHalfFov");
    skyLoc_.uAspect       = sloc("uAspect");
    skyLoc_.uSunDir       = sloc("uSunDir");
    skyLoc_.uZenithCol    = sloc("uZenithCol");
    skyLoc_.uHorizonCol   = sloc("uHorizonCol");
    skyLoc_.uSunDiscCol   = sloc("uSunDiscCol");
    skyLoc_.uTime         = sloc("uTime");
    skyLoc_.uNightFactor  = sloc("uNightFactor");
    skyLoc_.uScreenParams = sloc("uScreenParams");

    auto wloc = [&](const char* n) { return glGetUniformLocation(progWater_, n); };
    waterLoc_.uViewProj   = wloc("uViewProj");
    waterLoc_.uCamPos     = wloc("uCamPos");
    waterLoc_.uSunDir     = wloc("uSunDir");
    waterLoc_.uSunColor   = wloc("uSunColor");
    waterLoc_.uSkyColor   = wloc("uSkyColor");
    waterLoc_.uFogColor   = wloc("uFogColor");
    waterLoc_.uTime       = wloc("uTime");
    waterLoc_.uRain       = wloc("uRain");
    waterLoc_.uEnvMap     = wloc("uEnvMap");

    // v12.0.0: Cache all 8 progParticle_ uniform locations once at shader link time (ZERO per-frame queries!)
    auto ploc = [&](const char* n) { return glGetUniformLocation(progParticle_, n); };
    particleLoc_.uViewProj = ploc("uViewProj");
    particleLoc_.uCamRight = ploc("uCamRight");
    particleLoc_.uCamUp    = ploc("uCamUp");
    particleLoc_.uWorldPos = ploc("uWorldPos");
    particleLoc_.uSize     = ploc("uSize");
    particleLoc_.uRot      = ploc("uRot");
    particleLoc_.uColor    = ploc("uColor");
    particleLoc_.uSoftness = ploc("uSoftness");
    return true;
}

void NativeEngine::BuildShadowFBO(int size, int cascades)
{
    if (shadowDepthTex_) glDeleteTextures(1, &shadowDepthTex_);
    if (shadowFbo_) glDeleteFramebuffers(1, &shadowFbo_);
    shadowFbo_ = shadowDepthTex_ = 0;
    farCascadeValid_ = false;

    cascades = (cascades >= 2) ? 2 : 1;
    const int maxTile = std::max(256, maxTexSize_ / cascades);
    size = std::clamp(size, 256, maxTile);
    shadowSize_ = size;
    shadowCascades_ = cascades;
    const int atlasW = size * cascades;
    const int atlasH = size;

    GLint prevFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
    glGenFramebuffers(1, &shadowFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo_);

    // v16.0.0 TITAN Fast-Z Depth-Only 2048 HD Shadow Atlas:
    // Use GL_DEPTH_COMPONENT16 for crisp 2048px tiles -> HALF VRAM (8 MB single / 16 MB dual) & 2x faster mobile bandwidth!
    glGenTextures(1, &shadowDepthTex_);
    glBindTexture(GL_TEXTURE_2D, shadowDepthTex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16, atlasW, atlasH, 0,
                 GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowDepthTex_, 0);

    const GLenum noneBuf = GL_NONE;
    glDrawBuffers(1, &noneBuf);
    glReadBuffer(GL_NONE);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        // Fallback to 24-bit hardware depth texture if driver requires it
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, atlasW, atlasH, 0,
                     GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        LOGE("Fast-Z Shadow FBO incomplete (%dx%d) — continuing cleanly without dynamic shadows", atlasW, atlasH);
        glDeleteTextures(1, &shadowDepthTex_);
        glDeleteFramebuffers(1, &shadowFbo_);
        shadowFbo_ = shadowDepthTex_ = 0;
        shadowCascades_ = 0;
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));
}

void NativeEngine::RebuildEnvCubemap()
{
#if defined(ELBAHDJA_METAL)
    const bool metalEnv = metalEnabled_ && metalDevice_ != nullptr;
#else
    const bool metalEnv = false;
#endif
    if (!metalEnv && !envCubeTex_)
    {
        glGenTextures(1, &envCubeTex_);
    }
    if (!metalEnv)
    {
        glBindTexture(GL_TEXTURE_CUBE_MAP, envCubeTex_);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    }

    const Vec3 L = sunDir_.Normalized();
    const float dayAmt = Clamp(1.0f - nightFactor_, 0.0f, 1.0f);
    const float sunsetBand = Clamp(1.0f - std::abs(L.y - 0.17f) * 3.0f, 0.0f, 1.0f) * (1.0f - nightFactor_ * 0.72f);
    const float overcastAmt = (weatherMode_ == 2) ? 0.55f : (weatherMode_ == 3 ? 0.78f : (weatherMode_ == 1 ? 0.30f : 0.0f));
    const float invScale = 1.0f / GfxConfig::kEnvHdrScale;

    auto faceDir = [](int face, float u, float v) -> Vec3 {
        switch (face)
        {
            case 0: return Vec3{ 1.0f, -v, -u}.Normalized(); // +X
            case 1: return Vec3{-1.0f, -v,  u}.Normalized(); // -X
            case 2: return Vec3{ u,  1.0f,  v}.Normalized(); // +Y
            case 3: return Vec3{ u, -1.0f, -v}.Normalized(); // -Y
            case 4: return Vec3{ u, -v,  1.0f}.Normalized(); // +Z
            default: return Vec3{-u, -v, -1.0f}.Normalized(); // -Z (Bay of Algiers sea!)
        }
    };

    std::vector<uint8_t> pixels;
    std::vector<uint8_t> metalAll; // all mips contiguous, mip-major, faces inner (Metal upload order)
    if (metalEnv) metalAll.reserve(GfxConfig::kEnvCubeBaseSize * GfxConfig::kEnvCubeBaseSize * 4 * 6 * 2);
    for (int mip = 0; mip < GfxConfig::kEnvCubeMipCount; ++mip)
    {
        const int sz = std::max(1, GfxConfig::kEnvCubeBaseSize >> mip);
        const float rough = static_cast<float>(mip) / static_cast<float>(GfxConfig::kEnvCubeMipCount - 1);
        const float sunExp = Lerp(84.0f, 2.2f, std::pow(rough, 0.58f));
        const float sunGain = Lerp(2.25f, 0.24f, rough) * (1.0f - overcastAmt * 0.72f) * (0.18f + 0.82f * dayAmt);
        const float blurY = 0.04f + rough * 0.42f;
        pixels.resize(static_cast<size_t>(sz) * static_cast<size_t>(sz) * 4u);

        for (int face = 0; face < 6; ++face)
        {
            for (int y = 0; y < sz; ++y)
            {
                const float v = (2.0f * (static_cast<float>(y) + 0.5f) / static_cast<float>(sz)) - 1.0f;
                for (int x = 0; x < sz; ++x)
                {
                    const float u = (2.0f * (static_cast<float>(x) + 0.5f) / static_cast<float>(sz)) - 1.0f;
                    const Vec3 d = faceDir(face, u, v);
                    const float elev = Clamp(d.y, 0.0f, 1.0f);
                    const float sunCos = std::max(0.0f, d.x * L.x + d.y * L.y + d.z * L.z);

                    // Upper hemisphere: Rayleigh zenith -> marine dusty Algiers horizon
                    const float skyT = std::pow(Clamp((d.y + blurY * 0.25f) / (1.0f + blurY * 0.25f), 0.0f, 1.0f), 0.52f);
                    Vec3 upper = skyHorizon_ * (1.0f - skyT) + skyZenith_ * skyT;

                    // Subtle golden-crimson sunset belt + soft cloud brightness
                    const float hBand = std::exp(-elev * (8.5f - rough * 5.0f));
                    upper = upper + Vec3{0.92f, 0.44f, 0.16f} * (sunsetBand * hBand * (0.26f + 0.44f * sunCos));
                    if (overcastAmt > 0.01f)
                    {
                        const float luma = upper.x * 0.299f + upper.y * 0.587f + upper.z * 0.114f;
                        const Vec3 cloudGrey{luma * 0.96f + 0.08f, luma * 0.99f + 0.09f, luma * 1.04f + 0.11f};
                        upper = upper * (1.0f - overcastAmt * 0.6f) + cloudGrey * (overcastAmt * 0.6f);
                    }

                    // Subtle warm Algiers limestone city facade band right along the horizon!
                    const float cityMask = std::exp(-std::pow((d.y - 0.03f) / (0.065f + rough * 0.12f), 2.0f)) * (1.0f - rough * 0.65f);
                    const float cityVar = 0.78f + 0.22f * std::sin(std::atan2(d.x, d.z) * 11.0f);
                    const Vec3 cityTint = (nightFactor_ > 0.5f)
                        ? Vec3{0.18f, 0.14f, 0.09f} * cityVar
                        : Vec3{0.58f, 0.52f, 0.43f} * cityVar * (0.55f + 0.45f * sunCos);
                    const float isSeaDir = Clamp(-d.z * 1.4f, 0.0f, 1.0f);
                    upper = upper * (1.0f - cityMask * 0.34f * (1.0f - isSeaDir))
                          + cityTint * (cityMask * 0.34f * (1.0f - isSeaDir));

                    // Lower hemisphere: warm dusty Algiers ground bounce + deep sapphire Bay of Algiers on -Z
                    const Vec3 seaCol = Vec3{0.04f, 0.15f, 0.30f} * (0.22f + 0.78f * dayAmt);
                    const Vec3 lower = bounceColor_ * (1.0f - isSeaDir * 0.65f) + seaCol * (isSeaDir * 0.65f);

                    const float upMix = Clamp((d.y + blurY) / (2.0f * blurY), 0.0f, 1.0f);
                    Vec3 col = lower * (1.0f - upMix) + upper * upMix;

                    // Pre-convolved specular Mie sun disc & golden corona (broadens automatically per mip!)
                    const float sunLobe = std::pow(sunCos, sunExp) * sunGain
                                        + std::pow(sunCos, 6.0f) * 0.18f * dayAmt * (1.0f - overcastAmt * 0.65f);
                    col = col + sunDiscCol_ * sunLobe;

                    const size_t idx = (static_cast<size_t>(y) * static_cast<size_t>(sz) + static_cast<size_t>(x)) * 4u;
                    pixels[idx + 0] = static_cast<uint8_t>(Clamp(col.x * invScale, 0.0f, 1.0f) * 255.0f + 0.5f);
                    pixels[idx + 1] = static_cast<uint8_t>(Clamp(col.y * invScale, 0.0f, 1.0f) * 255.0f + 0.5f);
                    pixels[idx + 2] = static_cast<uint8_t>(Clamp(col.z * invScale, 0.0f, 1.0f) * 255.0f + 0.5f);
                    pixels[idx + 3] = 255;
                }
            }
            if (metalEnv)
            {
                // `pixels` holds exactly one face — append faces in +X,-X,+Y,-Y,+Z,-Z order (mip-major)
                metalAll.insert(metalAll.end(), pixels.begin(), pixels.end());
            }
            else
            {
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, mip, GL_RGBA8, sz, sz, 0,
                             GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            }
        }
    }
    if (metalEnv)
    {
#if defined(ELBAHDJA_METAL)
        if (metalEnvTex_ != 0) metalDevice_->DestroyTexture(metalEnvTex_);
        ElBahdja::Render::TextureDesc ed{};
        ed.kind = ElBahdja::Render::TextureKind::TexCube;
        ed.format = ElBahdja::Render::PixelFormat::RGBA8Unorm; // procedural HDR pre-scaled by kEnvHdrScale — matches GLES RGBA8
        ed.width = GfxConfig::kEnvCubeBaseSize;
        ed.height = GfxConfig::kEnvCubeBaseSize;
        ed.depth = 1;
        ed.mipLevels = GfxConfig::kEnvCubeMipCount;
        ed.usage = static_cast<std::uint32_t>(ElBahdja::Render::TextureUsage::ShaderRead);
        ed.debugName = "metal_env_cube";
        metalEnvTex_ = metalDevice_->CreateTexture(ed, metalAll.data(), metalAll.size());
#endif
    }
    else
    {
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, GfxConfig::kEnvCubeMipCount - 1);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    }

    envBakedTimePreset_ = static_cast<int>(timePreset_);
    envBakedWeather_ = weatherMode_;
}

void NativeEngine::ApplyTextureFilterQuality()
{
    const auto& prof = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
    const GLint minFilter = prof.trilinearMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_NEAREST;
    activeAniso_ = std::min(maxAniso_, prof.anisoCap);
    for (int i = 0; i < TEX_COUNT; ++i)
    {
        if (!texUploaded_[i] || !textures_[i]) continue;
        glBindTexture(GL_TEXTURE_2D, textures_[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
        if (maxAniso_ > 1.01f)
            glTexParameterf(GL_TEXTURE_2D, 0x84FE /* GL_TEXTURE_MAX_ANISOTROPY_EXT */, activeAniso_);
    }
    for (int i = 0; i < EXT_GLB_COUNT; ++i)
    {
        if (!extGlbs_[i].hasTex || !extGlbs_[i].albedoTex) continue;
        glBindTexture(GL_TEXTURE_2D, extGlbs_[i].albedoTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
        if (maxAniso_ > 1.01f)
            glTexParameterf(GL_TEXTURE_2D, 0x84FE /* GL_TEXTURE_MAX_ANISOTROPY_EXT */, activeAniso_);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}

Mat4 NativeEngine::BuildSnappedLightVP(const Vec3& center, float halfExtent, int mapSize) const
{
    const Mat4 rawLightView = Mat4::LookAt(sunDir_ * 175.0f, {0, 0, 0}, {0, 1, 0});
    const float texelWorld = (2.0f * halfExtent) / static_cast<float>(std::max(mapSize, 256));
    const float lsX = rawLightView.m[0] * center.x + rawLightView.m[4] * center.y + rawLightView.m[8]  * center.z;
    const float lsY = rawLightView.m[1] * center.x + rawLightView.m[5] * center.y + rawLightView.m[9]  * center.z;
    const float lsZ = rawLightView.m[2] * center.x + rawLightView.m[6] * center.y + rawLightView.m[10] * center.z;
    const float snapX = std::floor(lsX / texelWorld + 0.5f) * texelWorld;
    const float snapY = std::floor(lsY / texelWorld + 0.5f) * texelWorld;
    const Vec3 snappedCenter{
        rawLightView.m[0] * snapX + rawLightView.m[1] * snapY + rawLightView.m[2] * lsZ,
        rawLightView.m[4] * snapX + rawLightView.m[5] * snapY + rawLightView.m[6] * lsZ,
        rawLightView.m[8] * snapX + rawLightView.m[9] * snapY + rawLightView.m[10] * lsZ
    };
    const float depthBack = std::max(165.0f, halfExtent * 1.45f);
    const Mat4 lightView = Mat4::LookAt(snappedCenter + sunDir_ * depthBack, snappedCenter, {0, 1, 0});
    const Mat4 lightProj = Mat4::Ortho(-halfExtent, halfExtent, -halfExtent, halfExtent, 10.0f, depthBack * 2.35f);
    return lightProj * lightView;
}

void NativeEngine::UploadTextureRGBA(int slot, int width, int height, const uint8_t* rgbaPixels)
{
#if defined(ELBAHDJA_METAL)
    const bool metalUpload = metalEnabled_ && metalDevice_ != nullptr;
#else
    const bool metalUpload = false;
#endif
    if ((!glReady_ && !metalUpload) || slot < 0 || slot >= TEX_COUNT || !rgbaPixels || width <= 0 || height <= 0) return;
#if defined(ELBAHDJA_METAL)
    if (metalUpload)
    {
        if (metalTex_[slot] != 0) metalDevice_->DestroyTexture(metalTex_[slot]);
        std::uint32_t mips = 1;
        for (std::uint32_t dim = static_cast<std::uint32_t>(std::max(width, height)); dim > 1; dim >>= 1) ++mips;
        ElBahdja::Render::TextureDesc td{};
        td.format = ElBahdja::Render::PixelFormat::RGBA8Unorm; // raw texels — matches GLES path
        td.width = static_cast<std::uint32_t>(width);
        td.height = static_cast<std::uint32_t>(height);
        td.mipLevels = mips;
        td.usage = static_cast<std::uint32_t>(ElBahdja::Render::TextureUsage::ShaderRead);
        td.anisotropy = static_cast<std::uint8_t>(activeAniso_ >= 7.5f ? 8 : (activeAniso_ >= 3.5f ? 4 : (activeAniso_ >= 1.5f ? 2 : 1)));
        td.generateMips = true; // GLES used glGenerateMipmap
        td.debugName = "world_texture";
        metalTex_[slot] = metalDevice_->CreateTexture(td, rgbaPixels, static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u);
        // Metal impl provides its own mip chain; keep GL-side bookkeeping identical.
        texUploaded_[slot] = true;
        if (!glReady_) return; // no GL context path (Metal mode): nothing else to do
    }
#endif
    if (!glReady_) return;
    glBindTexture(GL_TEXTURE_2D, textures_[slot]);

    // v16.0.0 TITAN VRAM OPTIMIZER: Automatically pack opaque textures into 16-bit GL_RGB565
    // (2 bytes/px vs 4 bytes/px = INSTANT 50% GPU RAM & texture bandwidth reduction on 4GB/6GB phones!)
    const size_t pxCount = static_cast<size_t>(width) * static_cast<size_t>(height);
    const bool keepAlphaSlot = (slot == TEX_LACOSTE_LOGO || slot == TEX_TMAX_TFT);
    bool hasAlpha = keepAlphaSlot;
    if (!hasAlpha)
    {
        const size_t step = std::max<size_t>(1, pxCount / 2048);
        for (size_t i = 0; i < pxCount; i += step)
        {
            if (rgbaPixels[i * 4 + 3] < 248) { hasAlpha = true; break; }
        }
    }
    if (!hasAlpha)
    {
        std::vector<uint16_t> rgb565(pxCount);
        for (size_t i = 0; i < pxCount; ++i)
        {
            const uint8_t r = rgbaPixels[i * 4 + 0];
            const uint8_t g = rgbaPixels[i * 4 + 1];
            const uint8_t b = rgbaPixels[i * 4 + 2];
            rgb565[i] = static_cast<uint16_t>(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3));
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB565, width, height, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, rgb565.data());
    }
    else
    {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
    }
    glGenerateMipmap(GL_TEXTURE_2D);
    const auto& prof = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, prof.trilinearMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // Repeat ONLY seamless tileable surface materials; clamp all ads, billboards, faces, Lacoste, signs & plates!
    const bool repeat = (slot == TEX_ASPHALT || slot == TEX_ZELLIGE ||
                         slot == TEX_MOSQUE_CARPET || slot == TEX_MOSQUE_CALLIG ||
                         slot == TEX_BRICK_YAJOUR || slot == TEX_ROOF_QARMOUD ||
                         slot == TEX_GROUND_REAL || slot == TEX_ASPHALT_CRACKED || slot == TEX_WALL_STREET ||
                         slot == TEX_CLAY_PLASTER ||
                         slot == TEX_DZ_SIDEWALK_TILE || slot == TEX_DZ_WEATHERED_PLASTER ||
                         (slot >= TEX_TRAVERTINE && slot <= TEX_MASHRABIYA));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    if (maxAniso_ > 1.01f)
    {
        glTexParameterf(GL_TEXTURE_2D, 0x84FE /* GL_TEXTURE_MAX_ANISOTROPY_EXT */, activeAniso_);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    estTexVramMB_ -= texSlotVramMB_[slot];
    texSlotVramMB_[slot] = GfxConfig::EstimateRgbaMipBytesMB(width, height) * (hasAlpha ? 1.0f : 0.5f);
    estTexVramMB_ += texSlotVramMB_[slot];
    texUploaded_[slot] = true;
    LOGI("Uploaded texture slot %d (%dx%d %s, repeat=%d, estVram=%.1fMB)",
         slot, width, height, hasAlpha ? "RGBA8" : "RGB565", repeat ? 1 : 0, estTexVramMB_);
}

void NativeEngine::UploadExternalMesh(
    int slot, const float* pnuVerts, int vertCount,
    const uint32_t* indices, int indexCount,
    const uint8_t* rgbaPixels, int texW, int texH,
    float targetMaxMeters, float yawFixRad,
    float metallic, float roughness, float clearcoat, int flags)
{
#if defined(ELBAHDJA_METAL)
    const bool metalGlb = metalEnabled_ && metalDevice_ != nullptr;
#else
    const bool metalGlb = false;
#endif
    if ((!glReady_ && !metalGlb) || slot < 0 || slot >= EXT_GLB_COUNT || !pnuVerts || !indices || vertCount <= 0 || indexCount <= 0)
        return;

    // DZAIR-SHIELD v14.0.0: Strict geometry & index bounds sanitizer (blocks crafted/modded GLB DoS & NaN!)
    if (!Shield::GlbSanitizer::ValidateUploadedMesh(slot, EXT_GLB_COUNT, pnuVerts, vertCount,
                                                    indices, indexCount, texW, texH))
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        shield_.RaiseThreat(Shield::FLAG_GLB_MALFORMED, 28, "GLB_BAD", "Blocked malformed/overflow GLB mesh");
        return;
    }

    auto& es = extGlbs_[slot];
    const bool wasReady = es.ready;
    es.Destroy();

    // Compute exact bounding box so every single car, bus, building, palm, chair, ship & human sits FLUSH on y=0!
    float minX = pnuVerts[0], maxX = pnuVerts[0];
    float minY = pnuVerts[1], maxY = pnuVerts[1];
    float minZ = pnuVerts[2], maxZ = pnuVerts[2];
    for (int i = 1; i < vertCount; ++i)
    {
        const float px = pnuVerts[i * 8 + 0];
        const float py = pnuVerts[i * 8 + 1];
        const float pz = pnuVerts[i * 8 + 2];
        if (px < minX) minX = px;
        if (px > maxX) maxX = px;
        if (py < minY) minY = py;
        if (py > maxY) maxY = py;
        if (pz < minZ) minZ = pz;
        if (pz > maxZ) maxZ = pz;
    }
    const float spanX = maxX - minX;
    const float spanY = maxY - minY;
    const float spanZ = maxZ - minZ;
    const float maxSpan = std::max({spanX, spanY, spanZ, 0.001f});
    es.centerX = 0.5f * (minX + maxX);
    es.centerZ = 0.5f * (minZ + maxZ);
    es.minY    = minY;
    es.uniformScale = (targetMaxMeters > 0.02f) ? (targetMaxMeters / maxSpan) : 1.0f;
    es.yawFixRad = yawFixRad;
    es.metallic  = Clamp(metallic, 0.0f, 1.0f);
    es.roughness = Clamp(roughness, 0.08f, 0.96f);
    es.clearcoat = Clamp(clearcoat, 0.0f, 1.0f);
    es.isCar     = (flags & 1) != 0;
    es.isHuman   = (flags & 2) != 0;
    es.isFoliage = (flags & 4) != 0;

#if defined(ELBAHDJA_METAL)
    if (metalGlb)
    {
        if (metalExtMesh_[slot] != 0) metalDevice_->DestroyMesh(metalExtMesh_[slot]);
        if (metalExtTex_[slot] != 0) metalDevice_->DestroyTexture(metalExtTex_[slot]);
        metalExtMesh_[slot] = 0;
        metalExtTex_[slot] = 0;

        // Repack 8-float PNU -> 12-float FatakaGpuVertex (constant opaque white color)
        std::vector<float> repacked(static_cast<std::size_t>(vertCount) * 12);
        for (int i = 0; i < vertCount; ++i)
        {
            const float* src = pnuVerts + static_cast<std::size_t>(i) * 8;
            float* dst = repacked.data() + static_cast<std::size_t>(i) * 12;
            for (int k = 0; k < 8; ++k) dst[k] = src[k];
            dst[8] = dst[9] = dst[10] = dst[11] = 1.0f;
        }
        ElBahdja::Render::MeshDesc md{};
        md.vertexStride = sizeof(GpuVertex); // 48 == FatakaGpuVertex
        md.vertexCount = static_cast<std::uint32_t>(vertCount);
        md.indexCount = static_cast<std::uint32_t>(indexCount);
        md.indexed = true;
        md.debugName = "glb_slot";
        metalExtMesh_[slot] = metalDevice_->CreateMesh(md, repacked.data(), repacked.size() * sizeof(float),
                                                       indices, static_cast<std::size_t>(indexCount) * sizeof(std::uint32_t));
        if (rgbaPixels && texW > 0 && texH > 0)
        {
            std::uint32_t mips = 1;
            for (std::uint32_t dim = static_cast<std::uint32_t>(std::max(texW, texH)); dim > 1; dim >>= 1) ++mips;
            ElBahdja::Render::TextureDesc td{};
            td.format = ElBahdja::Render::PixelFormat::RGBA8Unorm;
            td.width = static_cast<std::uint32_t>(texW);
            td.height = static_cast<std::uint32_t>(texH);
            td.mipLevels = mips;
            td.usage = static_cast<std::uint32_t>(ElBahdja::Render::TextureUsage::ShaderRead);
            td.anisotropy = 4;
            td.generateMips = true;
            td.debugName = "glb_albedo";
            metalExtTex_[slot] = metalDevice_->CreateTexture(td, rgbaPixels, static_cast<std::size_t>(texW) * static_cast<std::size_t>(texH) * 4u);
            es.hasTex = true;
        }
    }
#endif

    // 8-float interleaved PNU vertex buffer (32 bytes/vert — saves 33% VRAM vs 12-float!)
    if (glReady_) glGenVertexArrays(1, &es.vao);
    glGenBuffers(1, &es.vbo);
    glGenBuffers(1, &es.ebo);
    glBindVertexArray(es.vao);
    glBindBuffer(GL_ARRAY_BUFFER, es.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertCount) * 8 * sizeof(float), pnuVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, es.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indexCount) * sizeof(uint32_t), indices, GL_STATIC_DRAW);
    constexpr GLsizei stride = 8 * sizeof(float);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6 * sizeof(float)));
    glDisableVertexAttribArray(3); // Uses constant white (1,1,1,1) set at draw time!

    // v7.0.0: Per-vertex 14-bone LBS weights for humans + auto-detected wheel clusters for cars/motos!
    es.restHeightM = spanY * es.uniformScale;
    if (es.isHuman)
    {
        const float cy = std::cos(es.yawFixRad);
        const float sy = std::sin(es.yawFixRad);
        std::vector<Vec3> normPos(static_cast<size_t>(vertCount));
        for (int i = 0; i < vertCount; ++i)
        {
            const float lx = (pnuVerts[i * 8 + 0] - es.centerX) * es.uniformScale;
            const float ly = (pnuVerts[i * 8 + 1] - es.minY)    * es.uniformScale;
            const float lz = (pnuVerts[i * 8 + 2] - es.centerZ) * es.uniformScale;
            normPos[static_cast<size_t>(i)] = { lx * cy + lz * sy, ly, -lx * sy + lz * cy };
        }
        es.skeleton = Core::AutoFitHumanSkeleton(normPos.data(), normPos.size(), es.restHeightM);
        std::vector<Core::VertexLbsWeight> skinW;
        Core::ComputePerVertexLbsWeights(normPos.data(), normPos.size(), es.skeleton, skinW);
        glGenBuffers(1, &es.skinVbo);
        glBindBuffer(GL_ARRAY_BUFFER, es.skinVbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(skinW.size() * sizeof(Core::VertexLbsWeight)),
                     skinW.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Core::VertexLbsWeight), reinterpret_cast<void*>(0));
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(Core::VertexLbsWeight), reinterpret_cast<void*>(4 * sizeof(float)));
        es.hasLbsSkin = true;
#if defined(ELBAHDJA_METAL)
        if (metalGlb && metalExtMesh_[slot] != 0)
            ElBahdja::Render::MetalRendererSetLBSWeights(
                *static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get()),
                metalExtMesh_[slot], skinW.data(), skinW.size() * sizeof(Core::VertexLbsWeight));
#endif
    }
    else if (es.isCar)
    {
        const float cy = std::cos(es.yawFixRad);
        const float sy = std::sin(es.yawFixRad);
        float nMinX = 1e6f, nMaxX = -1e6f, nMinZ = 1e6f, nMaxZ = -1e6f, nMaxY = 0.01f;
        std::vector<float> normXYZ(static_cast<size_t>(vertCount) * 3);
        for (int i = 0; i < vertCount; ++i)
        {
            const float lx = (pnuVerts[i * 8 + 0] - es.centerX) * es.uniformScale;
            const float ly = (pnuVerts[i * 8 + 1] - es.minY)    * es.uniformScale;
            const float lz = (pnuVerts[i * 8 + 2] - es.centerZ) * es.uniformScale;
            const float rx = lx * cy + lz * sy;
            const float rz = -lx * sy + lz * cy;
            normXYZ[static_cast<size_t>(i) * 3 + 0] = rx;
            normXYZ[static_cast<size_t>(i) * 3 + 1] = ly;
            normXYZ[static_cast<size_t>(i) * 3 + 2] = rz;
            nMinX = std::min(nMinX, rx); nMaxX = std::max(nMaxX, rx);
            nMinZ = std::min(nMinZ, rz); nMaxZ = std::max(nMaxZ, rz);
            nMaxY = std::max(nMaxY, ly);
        }
        const float halfW = std::max(0.25f, 0.5f * (nMaxX - nMinX));
        const float halfL = std::max(0.60f, 0.5f * (nMaxZ - nMinZ));
        const bool isBike = (halfW < 0.52f);
        const float wRad = Clamp(nMaxY * (isBike ? 0.27f : 0.24f), 0.24f, 0.44f);
        // Detect true front/rear tire-contact Z centers from vertices resting near ground y < 0.14m!
        float sumFZ = 0.0f, sumRZ = 0.0f, sumAbsX = 0.0f;
        int cntF = 0, cntR = 0, cntX = 0;
        for (int i = 0; i < vertCount; ++i)
        {
            const float rx = normXYZ[static_cast<size_t>(i) * 3 + 0];
            const float ry = normXYZ[static_cast<size_t>(i) * 3 + 1];
            const float rz = normXYZ[static_cast<size_t>(i) * 3 + 2];
            if (ry <= 0.14f && (isBike || std::abs(rx) > halfW * 0.48f))
            {
                if (rz < -halfL * 0.28f) { sumFZ += rz; ++cntF; }
                else if (rz > halfL * 0.28f) { sumRZ += rz; ++cntR; }
                sumAbsX += std::abs(rx); ++cntX;
            }
        }
        es.wheelFrontZ = (cntF >= 6) ? (sumFZ / static_cast<float>(cntF)) : (-halfL * 0.62f);
        es.wheelRearZ  = (cntR >= 6) ? (sumRZ / static_cast<float>(cntR)) : ( halfL * 0.62f);
        es.wheelY      = wRad;
        es.wheelTrackHalfX = isBike ? 0.0f : ((cntX >= 10) ? (sumAbsX / static_cast<float>(cntX)) : (halfW * 0.78f));

        std::vector<float> skinData(static_cast<size_t>(vertCount) * 8, 0.0f);
        int taggedWheels = 0;
        const float outerR = wRad * 1.07f;
        const float innerX = isBike ? 0.0f : (halfW * 0.54f);
        for (int i = 0; i < vertCount; ++i)
        {
            const float rx = normXYZ[static_cast<size_t>(i) * 3 + 0];
            const float ry = normXYZ[static_cast<size_t>(i) * 3 + 1];
            const float rz = normXYZ[static_cast<size_t>(i) * 3 + 2];
            if (ry > wRad * 2.04f) continue;
            if (!isBike && std::abs(rx) < innerX) continue;
            if (isBike && std::abs(rx) > 0.22f) continue;
            const float dFz = rz - es.wheelFrontZ;
            const float dRz = rz - es.wheelRearZ;
            const float dy  = ry - es.wheelY;
            const float rF  = std::sqrt(dFz * dFz + dy * dy);
            const float rR  = std::sqrt(dRz * dRz + dy * dy);
            int wid = 0;
            float dist = outerR + 1.0f;
            if (rF <= outerR && rF <= rR) { wid = (rx < 0.0f) ? 1 : 2; dist = rF; }
            else if (rR <= outerR)        { wid = (rx < 0.0f) ? 3 : 4; dist = rR; }
            if (wid > 0)
            {
                // Sharp solid rotation across rim/tire, smooth 3cm feather at wheel-arch fender lip (ZERO tearing!)
                const float wMask = Clamp((outerR - dist) / std::max(0.035f, wRad * 0.14f), 0.0f, 1.0f);
                if (wMask > 0.05f)
                {
                    skinData[static_cast<size_t>(i) * 8 + 0] = static_cast<float>(wid);
                    skinData[static_cast<size_t>(i) * 8 + 4] = wMask;
                    ++taggedWheels;
                }
            }
        }
        if (taggedWheels >= 24)
        {
            glGenBuffers(1, &es.skinVbo);
            glBindBuffer(GL_ARRAY_BUFFER, es.skinVbo);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(skinData.size()) * sizeof(float), skinData.data(), GL_STATIC_DRAW);
            glEnableVertexAttribArray(4);
            glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(float), reinterpret_cast<void*>(0));
            glEnableVertexAttribArray(5);
            glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(float), reinterpret_cast<void*>(4 * sizeof(float)));
            es.hasWheelRig = true;
#if defined(ELBAHDJA_METAL)
            if (metalGlb && metalExtMesh_[slot] != 0)
                ElBahdja::Render::MetalRendererSetLBSWeights(
                    *static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get()),
                    metalExtMesh_[slot], skinData.data(), skinData.size() * sizeof(float));
#endif
        }
        else
        {
            glDisableVertexAttribArray(4);
            glDisableVertexAttribArray(5);
        }
    }
    else
    {
        glDisableVertexAttribArray(4);
        glDisableVertexAttribArray(5);
    }
    glBindVertexArray(0);
    es.indexCount = static_cast<GLsizei>(indexCount);

    if (rgbaPixels && texW > 0 && texH > 0)
    {
        glGenTextures(1, &es.albedoTex);
        glBindTexture(GL_TEXTURE_2D, es.albedoTex);
        const size_t pxCount = static_cast<size_t>(texW) * static_cast<size_t>(texH);
        bool hasAlpha = false;
        if (!es.isCar)
        {
            const size_t step = std::max<size_t>(1, pxCount / 1024);
            for (size_t i = 0; i < pxCount; i += step)
            {
                if (rgbaPixels[i * 4 + 3] < 248) { hasAlpha = true; break; }
            }
        }
        // v17.0.0: ALL vehicles MUST be 100% solid opaque! Composite any transparent windshield/decal pixels
        //          over deep dark tinted automotive glass (22, 34, 48) and pack into solid RGB565 (50% less VRAM too!).
        if (!hasAlpha)
        {
            std::vector<uint16_t> rgb565(pxCount);
            for (size_t i = 0; i < pxCount; ++i)
            {
                uint8_t r = rgbaPixels[i * 4 + 0];
                uint8_t g = rgbaPixels[i * 4 + 1];
                uint8_t b = rgbaPixels[i * 4 + 2];
                if (es.isCar)
                {
                    const uint32_t a = rgbaPixels[i * 4 + 3];
                    if (a < 252u)
                    {
                        const uint32_t ia = 255u - a;
                        r = static_cast<uint8_t>((r * a + 22u * ia) / 255u);
                        g = static_cast<uint8_t>((g * a + 34u * ia) / 255u);
                        b = static_cast<uint8_t>((b * a + 48u * ia) / 255u);
                    }
                }
                rgb565[i] = static_cast<uint16_t>(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3));
            }
            glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB565, texW, texH, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, rgb565.data());
        }
        else
        {
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texW, texH, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
        }
        glGenerateMipmap(GL_TEXTURE_2D);
        const auto& prof = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, prof.trilinearMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        if (maxAniso_ > 1.01f)
            glTexParameterf(GL_TEXTURE_2D, 0x84FE, activeAniso_);
        glBindTexture(GL_TEXTURE_2D, 0);
        estTexVramMB_ -= extGlbVramMB_[slot];
        extGlbVramMB_[slot] = GfxConfig::EstimateRgbaMipBytesMB(texW, texH) * (hasAlpha ? 1.0f : 0.5f);
        estTexVramMB_ += extGlbVramMB_[slot];
        es.hasTex = true;
    }

    es.ready = true;
    if (!wasReady) ++extGlbLoadedCount_;
}

int NativeEngine::GetLoadedExternalMeshCount() const
{
    return extGlbLoadedCount_;
}

void NativeEngine::UpdateFrustumPlanes(const Mat4& vp)
{
    // v12.0.0: Exact Gribb-Hartmann 6-plane frustum extraction from column-major OpenGL ViewProj matrix!
    // Row r of column-major M is (m[r], m[4+r], m[8+r], m[12+r]).
    auto makePlane = [](float a, float b, float c, float d) -> FrustumPlane
    {
        const float len = std::sqrt(a * a + b * b + c * c);
        if (len < 1e-6f) return {0.0f, 1.0f, 0.0f, 1e6f};
        const float inv = 1.0f / len;
        return {a * inv, b * inv, c * inv, d * inv};
    };
    const float* m = vp.m;
    frustumPlanes_[0] = makePlane(m[3] + m[0], m[7] + m[4], m[11] + m[8],  m[15] + m[12]); // Left
    frustumPlanes_[1] = makePlane(m[3] - m[0], m[7] - m[4], m[11] - m[8],  m[15] - m[12]); // Right
    frustumPlanes_[2] = makePlane(m[3] + m[1], m[7] + m[5], m[11] + m[9],  m[15] + m[13]); // Bottom
    frustumPlanes_[3] = makePlane(m[3] - m[1], m[7] - m[5], m[11] - m[9],  m[15] - m[13]); // Top
    frustumPlanes_[4] = makePlane(m[3] + m[2], m[7] + m[6], m[11] + m[10], m[15] + m[14]); // Near
    frustumPlanes_[5] = makePlane(m[3] - m[2], m[7] - m[6], m[11] - m[10], m[15] - m[14]); // Far
    frustumValid_ = true;
}

bool NativeEngine::IsSphereVisible(const Vec3& center, float radius, float maxDist) const
{
    const Vec3 d = center - camPos_;
    const float dist2 = d.x * d.x + d.y * d.y + d.z * d.z;
    const float lim = maxDist + radius;
    if (dist2 > lim * lim) return false;
    if (dist2 <= (radius + 4.5f) * (radius + 4.5f)) return true;
    if (frustumValid_)
    {
        // Reject any sphere strictly outside ANY of the 6 frustum planes (small +0.35m margin avoids edge pop!)
        const float negR = -(radius + 0.35f);
        for (int p = 0; p < 6; ++p)
        {
            const auto& pl = frustumPlanes_[p];
            if (pl.a * center.x + pl.b * center.y + pl.c * center.z + pl.d < negR)
                return false;
        }
        return true;
    }
    const float invD = 1.0f / std::sqrt(dist2);
    const float proj = (d.x * camFwdCache_.x + d.y * camFwdCache_.y + d.z * camFwdCache_.z) * invD;
    return proj >= (camCosHalfCone_ - radius * invD);
}

void NativeEngine::ResetGpuRigUniforms(bool shadowOnly) const
{
    if (shadowOnly)
    {
        if (!shadowRigDirty_) return;
        if (shadowLoc_.uRigA >= 0) glUniform4f(shadowLoc_.uRigA, 1.78f, 0.0f, 0.0f, 0.0f);
        shadowRigDirty_ = false;
    }
    else
    {
        if (!pbrRigDirty_) return;
        if (pbrLoc_.uRigA >= 0) glUniform4f(pbrLoc_.uRigA, 1.78f, 0.0f, 0.0f, 0.0f);
        pbrRigDirty_ = false;
    }
}

void NativeEngine::RenderExternalGlb(int slot, const Mat4& worldModel, float extraScale,
                                     const Vec3* tintOverride, float matKindOverride,
                                     bool shadowOnly, const Mat4* lightVP,
                                     const Core::GpuHumanRigUniforms* humanRig,
                                     float windPhase,
                                     const Core::HumanPoseParams* lbsPose)
{
    if (slot < 0 || slot >= EXT_GLB_COUNT) return;
    const auto& es = extGlbs_[slot];
    if (!es.ready || es.indexCount <= 0) return;
#if defined(ELBAHDJA_METAL)
    // v20 fix: Metal path draws from metalExtMesh_ and NEVER needs a GL VAO — on iOS glReady_
    // is false, so requiring es.vao here made every external GLB (humans, cars, ships, buildings)
    // silently invisible on Metal builds. Require either a Metal mesh or a GL VAO instead.
    const bool metalMeshOk = metalEnabled_ && metalDevice_ != nullptr && metalExtMesh_[slot] != 0;
    if (!metalMeshOk && !es.vao) return;
#else
    if (!es.vao) return;
#endif

    const float sc = es.uniformScale * extraScale;
    const Mat4 localNorm = Mat4::RotateY(es.yawFixRad)
                         * Mat4::Scale({sc, sc, sc})
                         * Mat4::Translate({-es.centerX, -es.minY, -es.centerZ});
    // v20: solve the 14-bone LBS pose, then AUDIT every float — one NaN/Inf bone would make the
    // whole skinned draw collapse to zero area (the "invisible characters" class of bug). On any
    // non-finite value we fall back to rigid bind-pose drawing instead of silently vanishing.
    const bool wantLbs = (es.hasLbsSkin && lbsPose != nullptr);
    std::array<Core::LbsMat4, Core::kLbsBoneCount> boneMats{};
    bool lbsFinite = wantLbs;
    if (wantLbs)
    {
        boneMats = Core::SolveHumanBoneMatrices(es.skeleton, *lbsPose);
        for (const auto& bm : boneMats)
            for (int k = 0; k < 16; ++k)
                if (!std::isfinite(bm.m[k])) { lbsFinite = false; break; }
        if (lbsPose && (!std::isfinite(lbsPose->gaitPhase) || !std::isfinite(lbsPose->actionPhase)
                        || !std::isfinite(lbsPose->heightM)))
            lbsFinite = false;
    }
    const bool useLbs = wantLbs && lbsFinite;
    const bool useWind = (!useLbs && es.isFoliage && windPhase > -500.0f);
    const Mat4 model = useLbs ? worldModel : (worldModel * localNorm);
    (void)humanRig;

    if (shadowOnly && lightVP)
    {
#if defined(ELBAHDJA_METAL)
        if (metalEnabled_ && metalDevice_ != nullptr && metalExtMesh_[slot] != 0)
        {
            MetalDrawParams p{};
            p.mesh = metalExtMesh_[slot];
            p.indexCount = static_cast<std::uint32_t>(es.indexCount);
            p.model = model;
            if (useLbs)
            {
                p.hasLocalNorm = true;
                p.localNorm = localNorm;
                p.hasBones = true;
                p.bones = boneMats[0].m;
                p.rigA[0] = std::max(0.5f, es.skeleton.heightM); p.rigA[3] = 1.0f;
            }
            else if (useWind)
            {
                p.rigA[0] = 1.0f; p.rigA[1] = windPhase; p.rigA[3] = -1.0f;
                p.rigB[2] = worldTimeS_;
            }
            MetalDrawShadow(p);
            return;
        }
#endif
        const Mat4 lmvp = (*lightVP) * model;
        glUniformMatrix4fv(shadowLoc_.uLightMVP >= 0 ? shadowLoc_.uLightMVP : glGetUniformLocation(progShadow_, "uLightMVP"),
                           1, GL_FALSE, lmvp.m);
        if (useLbs)
        {
            if (shadowLoc_.uLocalNorm >= 0) glUniformMatrix4fv(shadowLoc_.uLocalNorm, 1, GL_FALSE, localNorm.m);
            if (shadowLoc_.uBones >= 0) glUniformMatrix4fv(shadowLoc_.uBones, Core::kLbsBoneCount, GL_FALSE, boneMats[0].m);
            if (shadowLoc_.uRigA >= 0) glUniform4f(shadowLoc_.uRigA, std::max(0.5f, es.skeleton.heightM), 0.0f, 0.0f, 1.0f);
            shadowRigDirty_ = true;
        }
        else if (useWind)
        {
            if (shadowLoc_.uRigA >= 0) glUniform4f(shadowLoc_.uRigA, 1.0f, windPhase, 0.0f, -1.0f);
            if (shadowLoc_.uRigB >= 0) glUniform4f(shadowLoc_.uRigB, 0.0f, 0.0f, worldTimeS_, 0.0f);
            shadowRigDirty_ = true;
        }
        else
        {
            ResetGpuRigUniforms(true);
        }
        glBindVertexArray(es.vao);
        glDrawElements(GL_TRIANGLES, es.indexCount, GL_UNSIGNED_INT, nullptr);
        ++frameDrawCalls_;
        frameTriangles_ += static_cast<uint32_t>(es.indexCount / 3);
        glBindVertexArray(0);
        if (useLbs || useWind) ResetGpuRigUniforms(true);
        return;
    }

    const Vec3 col = tintOverride ? (*tintOverride) : Vec3{1.0f, 1.0f, 1.0f};
    const float mk = (matKindOverride >= 0.0f) ? matKindOverride
                   : es.isHuman ? 8.0f
                   : es.isCar ? 5.0f
                   : es.isFoliage ? 6.0f : 0.0f;

    glUniformMatrix4fv(pbrLoc_.uModel, 1, GL_FALSE, model.m);
    if (useLbs)
    {
        if (pbrLoc_.uLocalNorm >= 0) glUniformMatrix4fv(pbrLoc_.uLocalNorm, 1, GL_FALSE, localNorm.m);
        if (pbrLoc_.uBones >= 0) glUniformMatrix4fv(pbrLoc_.uBones, Core::kLbsBoneCount, GL_FALSE, boneMats[0].m);
        if (pbrLoc_.uRigA >= 0) glUniform4f(pbrLoc_.uRigA, std::max(0.5f, es.skeleton.heightM * extraScale), 0.0f, 0.0f, 1.0f);
        pbrRigDirty_ = true;
    }
    else if (useWind)
    {
        if (pbrLoc_.uRigA >= 0) glUniform4f(pbrLoc_.uRigA, 1.0f, windPhase, 0.0f, -1.0f);
        if (pbrLoc_.uRigB >= 0) glUniform4f(pbrLoc_.uRigB, 0.0f, 0.0f, worldTimeS_, 0.0f);
        pbrRigDirty_ = true;
    }
    else
    {
        ResetGpuRigUniforms(false);
    }
    if (mk > 10.5f && mk < 11.5f && texUploaded_[TEX_LAMA_LACOSTE_BACK])
    {
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, textures_[TEX_LAMA_LACOSTE_BACK]);
        if (pbrLoc_.uLacosteTex >= 0) glUniform1i(pbrLoc_.uLacosteTex, 2);
    }
    glUniform2f(pbrLoc_.uUVScale, 1.0f, 1.0f);
    glUniform4f(pbrLoc_.uBaseColor, col.x, col.y, col.z, 1.0f);
    glUniform3f(pbrLoc_.uEmissive, 0.0f, 0.0f, 0.0f);
    glUniform1f(pbrLoc_.uMetallic, es.metallic);
    glUniform1f(pbrLoc_.uRoughness, es.roughness);
    glUniform1f(pbrLoc_.uClearcoat, es.clearcoat);
    glUniform1f(pbrLoc_.uTriplanar, 0.0f);
    glUniform1f(pbrLoc_.uMatKind, mk);
    glUniform1f(pbrLoc_.uBumpStrength, es.isHuman ? 0.14f : (es.isCar ? 0.08f : 0.34f));
    glUniform1f(pbrLoc_.uHasTex, es.hasTex ? 1.0f : 0.0f);
    if (es.hasTex)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, es.albedoTex);
    }

    // v17.0.0: Disable backface culling & strictly disable blending for vehicles so mirrored/single-sided
    //          GLB car panels are ALWAYS 100% solid opaque from every camera angle (ZERO transparent X-ray cars!).
#if defined(ELBAHDJA_METAL)
    if (metalEnabled_ && metalDevice_ != nullptr && metalExtMesh_[slot] != 0)
    {
        MetalDrawParams p{};
        p.mesh = metalExtMesh_[slot];
        p.indexCount = static_cast<std::uint32_t>(es.indexCount);
        p.model = model;
        p.base = col;
        p.emissiveBoost = 1.0f;
        p.metallic = es.metallic; p.roughness = es.roughness; p.clearcoat = es.clearcoat;
        p.matKind = mk;
        p.bumpStrength = es.isHuman ? 0.14f : (es.isCar ? 0.08f : 0.34f);
        p.hasTex = es.hasTex ? 1.0f : 0.0f;
        p.albedo = (es.hasTex && metalExtTex_[slot] != 0) ? metalExtTex_[slot] : 0;
        p.blend = false;
        p.doubleSided = (es.isFoliage || es.isCar);
        if (mk > 10.5f && mk < 11.5f && texUploaded_[TEX_LAMA_LACOSTE_BACK] && metalTex_[TEX_LAMA_LACOSTE_BACK] != 0)
        {
            p.texMode = 1.0f;
            p.lacoste = metalTex_[TEX_LAMA_LACOSTE_BACK];
        }
        if (useLbs)
        {
            p.hasLocalNorm = true;
            p.localNorm = localNorm;
            p.hasBones = true;
            p.bones = boneMats[0].m;
            p.rigA[0] = std::max(0.5f, es.skeleton.heightM * extraScale); p.rigA[3] = 1.0f;
        }
        else if (useWind)
        {
            p.rigA[0] = 1.0f; p.rigA[1] = windPhase; p.rigA[3] = -1.0f;
            p.rigB[2] = worldTimeS_;
        }
        MetalDraw(p);
        return;
    }
#endif
    const bool noCull = (es.isFoliage || es.isCar);
    if (es.isCar) { glDisable(GL_BLEND); glDepthMask(GL_TRUE); }
    if (noCull) glDisable(GL_CULL_FACE);
    glVertexAttrib4f(3, 1.0f, 1.0f, 1.0f, 1.0f);
    glBindVertexArray(es.vao);
    glDrawElements(GL_TRIANGLES, es.indexCount, GL_UNSIGNED_INT, nullptr);
    ++frameDrawCalls_;
    frameTriangles_ += static_cast<uint32_t>(es.indexCount / 3);
    glBindVertexArray(0);
    if (noCull) glEnable(GL_CULL_FACE);
    if (useLbs || useWind) ResetGpuRigUniforms(false);
}

void NativeEngine::RenderExternalGlbVehicle(int slot, const Mat4& worldModel, float spinRad, float steerRad,
                                            bool shadowOnly, const Mat4* lightVP)
{
    if (slot < 0 || slot >= EXT_GLB_COUNT) return;
    const auto& es = extGlbs_[slot];
#if defined(ELBAHDJA_METAL)
    const bool metalVeh = metalEnabled_ && metalDevice_ != nullptr;
    if (!metalVeh)
#endif
    {
        if (!es.ready || !es.vao || es.indexCount <= 0) return;
    }
#if defined(ELBAHDJA_METAL)
    else
    {
        if (!es.ready || metalExtMesh_[slot] == 0 || es.indexCount <= 0) return;
    }
#endif
    if (!es.hasWheelRig)
    {
        RenderExternalGlb(slot, worldModel, 1.0f, nullptr, 5.0f, shadowOnly, lightVP);
        return;
    }

    const float sc = es.uniformScale;
    const Mat4 localNorm = Mat4::RotateY(es.yawFixRad)
                         * Mat4::Scale({sc, sc, sc})
                         * Mat4::Translate({-es.centerX, -es.minY, -es.centerZ});
    if (shadowOnly && lightVP)
    {
#if defined(ELBAHDJA_METAL)
        if (metalEnabled_ && metalDevice_ != nullptr && metalExtMesh_[slot] != 0)
        {
            MetalDrawParams p{};
            p.mesh = metalExtMesh_[slot];
            p.indexCount = static_cast<std::uint32_t>(es.indexCount);
            p.model = worldModel;
            p.hasLocalNorm = true;
            p.localNorm = localNorm;
            p.rigA[0] = 1.0f; p.rigA[1] = spinRad; p.rigA[2] = steerRad; p.rigA[3] = 3.0f;
            p.rigB[0] = es.wheelFrontZ; p.rigB[1] = es.wheelRearZ; p.rigB[2] = es.wheelY; p.rigB[3] = es.wheelTrackHalfX;
            MetalDrawShadow(p);
            return;
        }
#endif
        const Mat4 lmvp = (*lightVP) * worldModel;
        glUniformMatrix4fv(shadowLoc_.uLightMVP >= 0 ? shadowLoc_.uLightMVP : glGetUniformLocation(progShadow_, "uLightMVP"),
                           1, GL_FALSE, lmvp.m);
        if (shadowLoc_.uLocalNorm >= 0) glUniformMatrix4fv(shadowLoc_.uLocalNorm, 1, GL_FALSE, localNorm.m);
        if (shadowLoc_.uRigA >= 0) glUniform4f(shadowLoc_.uRigA, 1.0f, spinRad, steerRad, 3.0f);
        if (shadowLoc_.uRigB >= 0) glUniform4f(shadowLoc_.uRigB, es.wheelFrontZ, es.wheelRearZ, es.wheelY, es.wheelTrackHalfX);
        shadowRigDirty_ = true;
        glBindVertexArray(es.vao);
        glDrawElements(GL_TRIANGLES, es.indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
        ResetGpuRigUniforms(true);
        return;
    }

    glUniformMatrix4fv(pbrLoc_.uModel, 1, GL_FALSE, worldModel.m);
    if (pbrLoc_.uLocalNorm >= 0) glUniformMatrix4fv(pbrLoc_.uLocalNorm, 1, GL_FALSE, localNorm.m);
    if (pbrLoc_.uRigA >= 0) glUniform4f(pbrLoc_.uRigA, 1.0f, spinRad, steerRad, 3.0f);
    if (pbrLoc_.uRigB >= 0) glUniform4f(pbrLoc_.uRigB, es.wheelFrontZ, es.wheelRearZ, es.wheelY, es.wheelTrackHalfX);
    pbrRigDirty_ = true;
#if defined(ELBAHDJA_METAL)
    if (metalEnabled_ && metalDevice_ != nullptr && metalExtMesh_[slot] != 0)
    {
        MetalDrawParams p{};
        p.mesh = metalExtMesh_[slot];
        p.indexCount = static_cast<std::uint32_t>(es.indexCount);
        p.model = worldModel;
        p.hasLocalNorm = true;
        p.localNorm = localNorm;
        p.rigA[0] = 1.0f; p.rigA[1] = spinRad; p.rigA[2] = steerRad; p.rigA[3] = 3.0f;
        p.rigB[0] = es.wheelFrontZ; p.rigB[1] = es.wheelRearZ; p.rigB[2] = es.wheelY; p.rigB[3] = es.wheelTrackHalfX;
        p.metallic = es.metallic; p.roughness = es.roughness; p.clearcoat = std::max(es.clearcoat, 0.62f);
        p.matKind = 5.0f;
        p.bumpStrength = 0.08f;
        p.hasTex = es.hasTex ? 1.0f : 0.0f;
        p.albedo = (es.hasTex && metalExtTex_[slot] != 0) ? metalExtTex_[slot] : 0;
        p.doubleSided = true; // v17.0.0: GLB cars are 100% opaque solid from every angle
        MetalDraw(p);
        return;
    }
#endif
    glUniform2f(pbrLoc_.uUVScale, 1.0f, 1.0f);
    glUniform4f(pbrLoc_.uBaseColor, 1.0f, 1.0f, 1.0f, 1.0f);
    glUniform3f(pbrLoc_.uEmissive, 0.0f, 0.0f, 0.0f);
    glUniform1f(pbrLoc_.uMetallic, es.metallic);
    glUniform1f(pbrLoc_.uRoughness, es.roughness);
    glUniform1f(pbrLoc_.uClearcoat, std::max(es.clearcoat, 0.62f));
    glUniform1f(pbrLoc_.uTriplanar, 0.0f);
    glUniform1f(pbrLoc_.uMatKind, 5.0f);
    glUniform1f(pbrLoc_.uBumpStrength, 0.08f);
    glUniform1f(pbrLoc_.uHasTex, es.hasTex ? 1.0f : 0.0f);
    if (es.hasTex)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, es.albedoTex);
    }
    // v17.0.0: Guarantee 100% SOLID opaque rendering on every GLB vehicle (never blended, never single-sided culled!)
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glVertexAttrib4f(3, 1.0f, 1.0f, 1.0f, 1.0f);
    glBindVertexArray(es.vao);
    glDrawElements(GL_TRIANGLES, es.indexCount, GL_UNSIGNED_INT, nullptr);
    ++frameDrawCalls_;
    frameTriangles_ += static_cast<uint32_t>(es.indexCount / 3);
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    ResetGpuRigUniforms(false);
}

void NativeEngine::RenderGroundContactShadow(const Vec3& worldPos, float radiusX, float radiusZ, float yawRad, float opacity)
{
    // v13.0.0: True soft feathered radial ellipse AO shadow (uMatKind = 13.0 on flat UV quad — ZERO square box!)
    if (!batchShadowEllipse_.vao || opacity <= 0.01f) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2.0f, -3.0f);
    const Mat4 sm = Mat4::TransformWorld({worldPos.x, worldPos.y + 0.024f, worldPos.z}, yawRad)
                  * Mat4::Scale({radiusX * 2.35f, 1.0f, radiusZ * 2.35f});
    ResetGpuRigUniforms(false);
    glUniformMatrix4fv(pbrLoc_.uModel, 1, GL_FALSE, sm.m);
    glUniform2f(pbrLoc_.uUVScale, 1.0f, 1.0f);
    glUniform4f(pbrLoc_.uBaseColor, 0.015f, 0.018f, 0.028f, Clamp(opacity * 0.88f, 0.0f, 0.56f));
    glUniform3f(pbrLoc_.uEmissive, 0.0f, 0.0f, 0.0f);
    glUniform1f(pbrLoc_.uMetallic, 0.0f);
    glUniform1f(pbrLoc_.uRoughness, 1.0f);
    glUniform1f(pbrLoc_.uClearcoat, 0.0f);
    glUniform1f(pbrLoc_.uTriplanar, 0.0f);
    glUniform1f(pbrLoc_.uMatKind, 13.0f);
    glUniform1f(pbrLoc_.uBumpStrength, 0.0f);
    glUniform1f(pbrLoc_.uHasTex, 0.0f);
    glBindVertexArray(batchShadowEllipse_.vao);
    glDrawElements(GL_TRIANGLES, batchShadowEllipse_.indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

float NativeEngine::SampleSurfaceLift(float x, float z) const
{
    // v16.0.0: Exact height offset between rendered 3D road/sidewalk/Maqam meshes and raw terrain height
    //          so NO hero sneaker, NPC foot, kid, TMAX wheel, or car tire EVER sinks below the surface!
    const float r = std::hypot(x, z);
    if (r <= 42.3f)
    {
        // v17.0.0: Clean unobstructed 360° circular tiered Maqam Echahid esplanade & sloped lawn embankment!
        if (r <= 29.2f) return 3.39f;
        if (r <= 39.2f)
        {
            const float lt = Clamp((38.2f - r) / 9.0f, 0.0f, 1.0f);
            return 0.58f + lt * 2.81f;
        }
        if (r <= 40.5f) return 0.58f;
        return 0.22f;
    }
    if (r <= 56.0f) return 0.0f; // Flat Riadh El Feth granite promenade at exact terrain y=42.0m

    const auto surf = world_.SampleSurfaceType(x, z);
    if (surf == Core::SurfaceType::Asphalt) return 0.145f;
    if (surf == Core::SurfaceType::SpeedBumpRubber) return 0.145f + world_.SampleSpeedBumpOffset(x, z);
    if (surf == Core::SurfaceType::ConcreteSidewalk) return 0.255f;
    return 0.0f;
}

float NativeEngine::SampleWalkableFloorY(float x, float z, bool& outInsideMosque) const
{
    outInsideMosque = false;
    float floorY = world_.SampleTerrainHeight(x, z) + SampleSurfaceLift(x, z);
    for (const auto& mz : mosqueZones_)
    {
        const float dx = x - mz.cx;
        const float dz = z - mz.cz;
        const float lx =  dx * mz.cosY + dz * mz.sinY;
        const float lz = -dx * mz.sinY + dz * mz.cosY;
        if (mz.isDjamaa)
        {
            // v13.0.0: Walkable Djamaa el Djazair (جامع الجزائر الأعظم) marble podium, Sahn steps & prayer carpet!
            if (std::abs(lx) <= 11.4f && lz >= 37.5f && lz <= 40.0f)
            {
                const float st = Clamp((40.0f - lz) / 2.5f, 0.0f, 1.0f);
                floorY = std::max(floorY, mz.baseY + st * mz.floorOffset);
            }
            else if (std::abs(lx) <= 30.8f && lz >= -29.8f && lz <= 38.0f)
            {
                floorY = std::max(floorY, mz.baseY + mz.floorOffset);
                if (std::abs(lx) <= mz.halfX && lz >= mz.minZ && lz <= mz.maxZ)
                    outInsideMosque = true;
            }
        }
        else if (mz.isKetchaoua)
        {
            // Smoothly climb iconic 23-step Ketchaoua staircase (z in [12.5..20.6], x in [-5.2..+5.2])!
            if (std::abs(lx) <= 5.4f && lz >= 12.2f && lz <= 20.8f)
            {
                const float st = Clamp((20.8f - lz) / 8.2f, 0.0f, 1.0f);
                floorY = std::max(floorY, mz.baseY + st * mz.floorOffset);
            }
            if (std::abs(lx) <= 10.6f && lz >= -11.8f && lz <= 12.5f)
            {
                floorY = std::max(floorY, mz.baseY + mz.floorOffset);
                if (lz <= 8.8f) outInsideMosque = true;
            }
        }
        else
        {
            // Front 3 marble steps ramp up gently from z=11.3 -> z=9.4, flat carpet interior inside [-9.6..+9.6]x[-8.7..+6.9]!
            if (std::abs(lx) <= 4.9f && lz >= 9.2f && lz <= 11.4f)
            {
                const float st = Clamp((11.4f - lz) / 2.2f, 0.0f, 1.0f);
                floorY = std::max(floorY, mz.baseY + st * mz.floorOffset);
            }
            else if (std::abs(lx) <= 11.0f && lz >= -9.0f && lz <= 9.6f)
            {
                floorY = std::max(floorY, mz.baseY + mz.floorOffset);
                if (std::abs(lx) <= mz.halfX && lz >= mz.minZ && lz <= mz.maxZ)
                    outInsideMosque = true;
            }
        }
    }
    // Walkable Grand Chaabi Café (مقهى البهجة الشعبي الكبير · 22m x 16m, yaw=0, entrance z=+8.0)
    const float cdx = x - grandCafePos_.x;
    const float cdz = z - grandCafePos_.z;
    if (std::abs(cdx) <= 3.3f && cdz >= 7.8f && cdz <= 9.5f)
    {
        const float rt = Clamp((9.5f - cdz) / 1.7f, 0.0f, 1.0f);
        floorY = std::max(floorY, grandCafePos_.y + rt * 0.25f);
    }
    else if (std::abs(cdx) <= 10.7f && cdz >= -7.7f && cdz <= 7.9f)
    {
        floorY = std::max(floorY, grandCafePos_.y + 0.25f);
    }
    // v20.2.0: Walkable Polyclinique Municipale Bordj El Kiffan (door ramp on -Z, hall x in [-3.3,3.3], z in [-2.4,2.4])
    const float pdx = x - polyclinicPos_.x;
    const float pdz = z - polyclinicPos_.z;
    if (std::abs(pdx) <= 2.1f && pdz >= 4.35f && pdz <= 5.45f)
    {
        const float rt = Clamp((5.45f - pdz) / 1.1f, 0.0f, 1.0f);
        floorY = std::max(floorY, polyclinicPos_.y + rt * 0.18f);
    }
    else if (std::abs(pdx) <= 3.35f && pdz >= -2.3f && pdz <= 2.4f)
    {
        floorY = std::max(floorY, polyclinicPos_.y + 0.18f);
    }
    return floorY;
}

GpuMesh NativeEngine::UploadSceneModel(const AssetForge::SceneModel& model, float clearcoatForPaint, float paintFinishCode)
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

        const std::string& mn = mat.name;
        // v18.0.0: Strictly forbid transparent vehicle materials anywhere in procedural & UltraCarFleet meshes!
        const bool isUltraCar = (mn.find("UltraCar_") != std::string::npos);
        const bool isVehMat = (isUltraCar ||
                               mn.find("Car_") != std::string::npos || mn.find("TMAX_") != std::string::npos ||
                               mn.find("Symbol") != std::string::npos || mn.find("Golf") != std::string::npos ||
                               mn.find("Clio") != std::string::npos || mn.find("Peugeot") != std::string::npos ||
                               mn.find("Dacia") != std::string::npos || mn.find("Hyundai") != std::string::npos ||
                               mn.find("Moto_") != std::string::npos ||
                               mn.find("Bike_") != std::string::npos); // v21.0.0 hyperbikes: zero-transparency contract
        if (isVehMat)
        {
            b.alpha = 1.0f;
            b.alphaBlend = false;
            if (isUltraCar)
            {
                const bool isLed = (mn.find("LED") != std::string::npos);
                if (!isLed && (mn.find("_Paint") != std::string::npos ||
                               mn.find("_Carbon") != std::string::npos ||
                               mn.find("_Glass") != std::string::npos ||
                               mn.find("_Stripe") != std::string::npos ||
                               mn.find("_Caliper") != std::string::npos ||
                               mn.find("_Mirror") != std::string::npos))
                {
                    b.matKind = 5.0f + Clamp(paintFinishCode, 0.0f, 4.0f) * 0.1f; // Opaque automotive paint/clearcoat shader branch!
                }
            }
        }
        if      (mn == "Human_Primary")   { b.humanTintChannel = 1; b.matKind = 9.0f; }
        else if (mn == "Human_Secondary") { b.humanTintChannel = 2; b.matKind = 9.0f; }
        else if (mn == "Human_Accent")    { b.humanTintChannel = 3; b.matKind = 9.0f; }
        else if (mn == "Human_Skin")      { b.humanTintChannel = 4; b.matKind = 8.0f; }
        else if (mn == "Human_FaceTex")
        {
            b.texSlot = TEX_HUMAN_FACE;
            b.matKind = 8.0f; // Warm organic subsurface skin scattering!
            b.roughness = 0.54f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn == "Human_LacosteTex")
        {
            b.texSlot = TEX_LACOSTE_SUIT;
            b.matKind = 9.0f; // Woven cotton pique Lacoste tracksuit!
            b.roughness = 0.78f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
            b.humanTintChannel = 5; // Real Lacoste texture preserves full color when emerald preset, shifts cleanly for alternate colorways!
        }

        const bool isPaint = (mn.find("_Paint") != std::string::npos ||
                              mn.find("TMAX_Fairing") != std::string::npos);
        b.isPaintSlot = isPaint;
        b.clearcoat = isPaint ? ((isUltraCar && mat.roughness > 0.30f) ? 0.14f : clearcoatForPaint)
                    : (isUltraCar && (mn.find("_Carbon") != std::string::npos || mn.find("_Glass") != std::string::npos))
                      ? 0.56f : 0.0f;

        // Auto-bind seamless world-space & UV HD PBR textures by architectural material class!
        if (mn == "Human_FaceTex" || mn == "Human_LacosteTex" ||
            mn == "Human_Primary" || mn == "Human_Secondary" ||
            mn == "Human_Accent"  || mn == "Human_Skin")
        {
            // Keep human SSS / cotton pique setup intact!
        }
        else if (mn == "Mosque_PrayerCarpet")
        {
            b.texSlot = TEX_MOSQUE_CARPET;
            b.matKind = 9.0f;
            b.bumpStrength = 0.36f;
            b.roughness = 0.88f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn == "Mosque_Calligraphy")
        {
            b.texSlot = TEX_MOSQUE_CALLIG;
            b.matKind = 7.0f;
            b.roughness = 0.28f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn == "Mosque_StainedGlass")
        {
            b.texSlot = TEX_MOSQUE_GLASS;
            b.matKind = 7.0f;
            b.roughness = 0.14f;
            b.emissive = {0.38f, 0.30f, 0.18f};
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn == "TMAX_TFTDash")
        {
            b.texSlot = TEX_TMAX_TFT;
            b.matKind = 7.0f;
            b.roughness = 0.10f;
            b.emissive = {0.26f, 0.34f, 0.42f};
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn == "Algiers_WindowGlass")
        {
            b.texSlot = TEX_WIN_HAUSSMANN;
            b.matKind = 4.0f;
            b.clearcoat = 0.62f;
            b.baseLinear = {0.88f, 0.90f, 0.92f};
        }
        else if (mn == "Casbah_WinDark")
        {
            b.texSlot = TEX_WIN_CASBAH;
            b.matKind = 4.0f;
            b.clearcoat = 0.48f;
            b.baseLinear = {0.86f, 0.88f, 0.90f};
        }
        else if (isPaint)
        {
            // v21.0.0 FORZA-GRADE: fractional band 5.0x selects paint finish class (metallic/pearl/candy/matte/frozen)
            b.matKind = 5.0f + Clamp(paintFinishCode, 0.0f, 4.0f) * 0.1f;
        }
        else if (mn.find("Algiers_BrickYajour") != std::string::npos)
        {
            b.texSlot = TEX_BRICK_YAJOUR;
            b.triplanarFreq = 0.34f;
            b.bumpStrength = 0.58f;
            b.matKind = 2.0f;
            b.baseLinear = {0.96f, 0.94f, 0.92f};
        }
        else if (mn.find("Algiers_RoofQarmoud") != std::string::npos)
        {
            b.texSlot = TEX_ROOF_QARMOUD;
            b.triplanarFreq = 0.38f;
            b.bumpStrength = 0.55f;
            b.matKind = 2.0f;
            b.baseLinear = {0.98f, 0.94f, 0.90f};
        }
        else if (mn.find("Algiers_FacadeRich") != std::string::npos)
        {
            b.texSlot = TEX_FACADE_RICH;
            b.triplanarFreq = 0.16f;
            b.bumpStrength = 0.44f;
            b.matKind = 2.0f;
            b.baseLinear = b.baseLinear * 1.06f;
        }
        else if (mn.find("Mosque_MihrabWall") != std::string::npos)
        {
            b.texSlot = TEX_MOSQUE_MIHRAB;
            b.triplanarFreq = 0.0f;
            b.bumpStrength = 0.22f;
            b.matKind = 7.0f;
            b.baseLinear = {0.96f, 0.95f, 0.93f};
        }
        else if (mn.find("Mosque_MinaretSebka") != std::string::npos)
        {
            b.texSlot = TEX_MINARET_SEBKA;
            b.triplanarFreq = 0.14f;
            b.bumpStrength = 0.44f;
            b.matKind = 1.0f;
            b.baseLinear = {0.96f, 0.94f, 0.90f};
        }
        else if (mn == "Mosque_WhiteMarble")
        {
            b.texSlot = TEX_TRAVERTINE;
            b.triplanarFreq = 0.16f;
            b.bumpStrength = 0.22f;
            b.roughness = 0.28f;
            b.clearcoat = 0.35f;
            b.matKind = 1.0f;
            b.baseLinear = {0.97f, 0.96f, 0.93f};
        }
        else if (mn == "Mosque_ZelligeTeal")
        {
            b.texSlot = TEX_ZELLIGE;
            b.triplanarFreq = 0.38f;
            b.bumpStrength = 0.24f;
            b.roughness = 0.22f;
            b.clearcoat = 0.55f;
            b.matKind = 2.0f;
            b.baseLinear = {0.82f, 0.96f, 0.94f};
        }
        else if (mn == "Mosque_WuduWater")
        {
            b.roughness = 0.06f;
            b.clearcoat = 0.92f;
            b.matKind = 4.0f;
            b.baseLinear = {0.14f, 0.48f, 0.54f};
        }
        else if (mn.find("DGSN_PlaqueSign") != std::string::npos)
        {
            b.texSlot = TEX_DGSN_SIGN;
            b.triplanarFreq = 0.0f;
            b.matKind = 7.0f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn.find("Hero_QamisFabric") != std::string::npos)
        {
            b.texSlot = TEX_ALGERIAN_QAMIS;
            b.triplanarFreq = 0.0f;
            b.bumpStrength = 0.18f;
            b.matKind = 8.0f;
            b.roughness = 0.80f;
            b.baseLinear = {0.94f, 0.92f, 0.87f};
        }
        else if (mn.find("Cafe_ZelligeFloor") != std::string::npos)
        {
            b.texSlot = TEX_CAFE_FLOOR;
            b.triplanarFreq = 0.0f;
            b.bumpStrength = 0.20f;
            b.roughness = 0.30f;
            b.matKind = 2.0f;
            b.baseLinear = {0.95f, 0.94f, 0.92f};
        }
        else if (mn.find("Dz_CommuneSignTex") != std::string::npos)
        {
            b.texSlot = TEX_DZ_COMMUNE_SIGN;
            b.triplanarFreq = 0.0f;
            b.matKind = 7.0f;
            b.roughness = 0.46f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn.find("Dz_StopSignTex") != std::string::npos)
        {
            b.texSlot = TEX_DZ_STOP_SIGN;
            b.triplanarFreq = 0.0f;
            b.matKind = 7.0f;
            b.roughness = 0.38f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn.find("Dz_SidewalkTile") != std::string::npos)
        {
            b.texSlot = TEX_DZ_SIDEWALK_TILE;
            b.triplanarFreq = 0.36f;
            b.bumpStrength = 0.32f;
            b.roughness = 0.84f;
            b.matKind = 2.0f;
            b.baseLinear = {0.92f, 0.90f, 0.86f};
        }
        else if (mn.find("Tree_Olive") != std::string::npos)
        {
            b.matKind = 6.0f;
            b.roughness = 0.78f;
        }
        else if (mn.find("Cafe_ChaabiMural") != std::string::npos)
        {
            b.texSlot = TEX_CAFE_MURAL;
            b.triplanarFreq = 0.0f;
            b.matKind = 7.0f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn.find("Cafe_ChaabiMusicians") != std::string::npos)
        {
            b.texSlot = TEX_CAFE_MUSICIANS;
            b.triplanarFreq = 0.0f;
            b.matKind = 7.0f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn.find("Cafe_CasbahPainting") != std::string::npos)
        {
            b.texSlot = TEX_CAFE_PAINTING;
            b.triplanarFreq = 0.0f;
            b.matKind = 7.0f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn.find("Cafe_CasbahGraffiti") != std::string::npos)
        {
            b.texSlot = TEX_GRAFFITI_CASBAH;
            b.triplanarFreq = 0.0f;
            b.matKind = 7.0f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn.find("Cafe_FlagshipSign") != std::string::npos)
        {
            b.texSlot = TEX_CAFE_SHOP;
            b.triplanarFreq = 0.0f;
            b.matKind = 7.0f;
            b.baseLinear = {1.0f, 1.0f, 1.0f};
        }
        else if (mn.find("Mashrabiya") != std::string::npos)
        {
            b.texSlot = TEX_MASHRABIYA;
            b.triplanarFreq = 0.28f;
            b.bumpStrength = 0.62f;
            b.matKind = 1.0f;
            b.baseLinear = {0.92f, 0.88f, 0.80f};
        }
        else if (mn.find("Maqam_Travertine") != std::string::npos ||
                 mn.find("Maqam_TurretStone") != std::string::npos ||
                 mn.find("Maqam_WarmConcrete") != std::string::npos ||
                 mn.find("Maqam_ConcreteVault") != std::string::npos ||
                 mn.find("Maqam_ConcreteFlute") != std::string::npos ||
                 mn.find("Turret_CarvedLimestone") != std::string::npos ||
                 mn.find("Turret_Mashrabiya") != std::string::npos ||
                 mn.find("Barrier_Concrete") != std::string::npos)
        {
            // v16.0.0: Authentic cool weathered reinforced-concrete GREY (real-life Maqam Echahid El Madania!)
            //          Use neutral granite/concrete grain texture — ZERO yellow-beige travertine tint!
            b.texSlot = TEX_PLAZA_GRANITE;
            b.triplanarFreq = (mn.find("Barrier") != std::string::npos) ? 0.52f : 0.14f;
            b.bumpStrength = 0.58f;
            b.matKind = 1.0f;
            if (mn.find("ConcreteFlute") != std::string::npos)
                b.baseLinear = {0.20f, 0.215f, 0.235f};
            else if (mn.find("ConcreteVault") != std::string::npos || mn.find("Mashrabiya") != std::string::npos)
                b.baseLinear = {0.42f, 0.44f, 0.465f};
            else
                b.baseLinear = {0.68f, 0.70f, 0.725f};
        }
        else if (mn.find("Djamaa_Stone") != std::string::npos)
        {
            b.texSlot = TEX_TRAVERTINE;
            b.triplanarFreq = 0.11f;
            b.bumpStrength = 0.50f;
            b.matKind = 1.0f;
            b.baseLinear = b.baseLinear * 1.06f;
        }
        else if (mn.find("Plaza") != std::string::npos ||
                 mn.find("Granite") != std::string::npos ||
                 mn.find("Ground_Step") != std::string::npos ||
                 mn.find("Stair") != std::string::npos ||
                 mn.find("Ketch_Stair") != std::string::npos)
        {
            b.texSlot = TEX_PLAZA_GRANITE;
            b.triplanarFreq = 0.24f;
            b.bumpStrength = 0.48f;
            b.matKind = 1.0f;
            b.baseLinear = b.baseLinear * 0.96f;
        }
        else if (mn.find("LawnGrass") != std::string::npos ||
                 mn.find("Park_Grass") != std::string::npos ||
                 mn.find("TerraceLawn") != std::string::npos ||
                 mn.find("Maqam_TerraceLawn") != std::string::npos)
        {
            b.texSlot = TEX_MED_GRASS;
            b.triplanarFreq = 0.28f;
            b.bumpStrength = 0.45f;
            b.roughness = 0.92f;
            b.baseLinear = {0.92f, 0.95f, 0.88f};
        }
        else if (mn.find("Zellige") != std::string::npos)
        {
            b.texSlot = TEX_ZELLIGE;
            b.triplanarFreq = 0.36f;
            b.bumpStrength = 0.34f;
            b.roughness = 0.32f;
            b.baseLinear = {0.96f, 0.96f, 0.96f};
        }
        else if (mn.find("Wall") != std::string::npos ||
                 mn.find("Stucco") != std::string::npos ||
                 mn.find("Stone") != std::string::npos ||
                 mn.find("Cornice") != std::string::npos ||
                 mn.find("String") != std::string::npos ||
                 mn.find("Plinth") != std::string::npos ||
                 mn.find("RoofBulk") != std::string::npos)
        {
            b.texSlot = TEX_LIMESTONE;
            b.triplanarFreq = 0.19f;
            b.bumpStrength = 0.44f;
            b.matKind = 2.0f;
            b.baseLinear = b.baseLinear * 1.12f;
        }
        else if (!isUltraCar && (mn.find("Glass") != std::string::npos || mn.find("Window") != std::string::npos))
        {
            b.matKind = 4.0f; // Sky-reflecting glass + glowing warm apartment lights at dusk/night!
            b.clearcoat = 0.55f;
        }
        else if (mn.find("Palm_Frond") != std::string::npos || mn.find("Foliage") != std::string::npos)
        {
            b.matKind = 6.0f; // Warm Mediterranean palm frond translucency!
        }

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
    b.doubleSided = false; // v19.0.0 FATAKA: front-only — sign text NEVER reads mirrored from behind!
    return b;
}

// v19.0.0 FATAKA: Draw the sign twice — once as-is (front), once rotated 180° about Y (rear).
// The rotated copy faces -Z with the SAME uvs; a back viewer's right-hand is world -X, so the
// lettering reads perfectly left-to-right from BOTH sides. No U-mirroring, no double-side cull hacks.
void NativeEngine::EmitTexturedQuadDouble(const Mat4& model)
{
    RenderBatch(batchTexQuad_, model);
    RenderBatch(batchTexQuad_, model * Mat4::RotateY(Core::kPi));
}

void NativeEngine::BuildStaticWorldMeshes()
{
    // 1. ZERO-GLITCH 1.12 km x 1.12 km Algiers Topographic Terrain (240x240 core-focused warped grid!)
    //    Core city bowl gets ~2.2m vertex spacing + automatic -0.24m depression beneath asphalt roads (ZERO poke-through!)
    //    aColor splat weights: r = PlazaGranite, g = MedGrass, b = LimestoneRock/Sand, a = AsphaltBed
    {
        constexpr int N = 240;
        constexpr float half = 640.0f; // v7.0.0: 1.28 km x 1.28 km seamless Algiers (all 24 districts, ZERO edge void!)
        auto warpCoord = [](float t) -> float
        {
            // t in [-1..+1]: concentrates ~65% of vertices inside [-280..+280]m playable Algiers core!
            const float s = (t < 0.0f) ? -1.0f : 1.0f;
            const float a = std::abs(t);
            return s * half * (0.58f * a + 0.42f * a * a * a);
        };
        std::vector<GpuVertex> gv;
        std::vector<uint32_t> idx;
        gv.reserve((N + 1) * (N + 1));

        for (int j = 0; j <= N; ++j)
        {
            const float tz = static_cast<float>(j) / N * 2.0f - 1.0f;
            const float z = warpCoord(tz);
            for (int i = 0; i <= N; ++i)
            {
                const float tx = static_cast<float>(i) / N * 2.0f - 1.0f;
                const float x = warpCoord(tx);
                float y = world_.SampleTerrainHeight(x, z);
                const Vec3 n = world_.SampleTerrainNormal(x, z);
                const auto surf = world_.SampleSurfaceType(x, z);

                float wPlaza = 0.0f, wGrass = 0.0f, wRock = 0.0f, wAsph = 0.0f;
                switch (surf)
                {
                    case Core::SurfaceType::PlazaMarble:      wPlaza = 1.0f; break;
                    case Core::SurfaceType::Asphalt:          wAsph  = 1.0f; y -= 0.24f; break;
                    case Core::SurfaceType::CasbahLimestone:  wRock  = 0.72f; wPlaza = 0.28f; break;
                    case Core::SurfaceType::ConcreteSidewalk: wPlaza = 0.85f; wRock  = 0.15f; y -= 0.10f; break;
                    case Core::SurfaceType::GardenSoil:       wGrass = 1.0f; break;
                    case Core::SurfaceType::SpeedBumpRubber:  wAsph  = 1.0f; y -= 0.24f; break;
                    case Core::SurfaceType::BayWater:         wRock  = 1.0f; y -= 0.35f; break;
                }
                if (z < -348.0f && z > -400.0f && surf != Core::SurfaceType::Asphalt)
                {
                    wRock = 0.85f; wGrass = 0.15f; wPlaza = 0.0f;
                }
                gv.push_back({x, y, z, n.x, n.y, n.z, x * 0.04f, z * 0.04f, wPlaza, wGrass, wRock, wAsph});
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
        tb.roughness = 0.86f;
        meshTerrain_.batches.push_back(tb);
    }

    // 1B. Continuous Distant Algiers Coastal Hills Ring (Bouzareah massif West, Sahel & Atlas East/South -> ±1550m!)
    //     Eliminates any visible world edge or milky horizon cutoff!
    {
        constexpr int segs = 72;
        constexpr int rings = 4;
        const float radii[rings] = {545.0f, 820.0f, 1180.0f, 1580.0f};
        std::vector<GpuVertex> hv;
        std::vector<uint32_t> hi;
        hv.reserve(rings * (segs + 1));
        for (int r = 0; r < rings; ++r)
        {
            const float rad = radii[r];
            for (int s = 0; s <= segs; ++s)
            {
                const float ang = static_cast<float>(s) / segs * Core::kTwoPi;
                const float x = std::cos(ang) * rad;
                const float z = std::sin(ang) * rad;
                // Keep North side (z < -360) open to the deep sapphire Mediterranean Bay of Algiers!
                float bayOpen = Clamp((z + 360.0f) / 380.0f, 0.0f, 1.0f);
                // Bouzareah cape rises proudly to the North-West!
                if (x < -420.0f && z < -120.0f) bayOpen = std::max(bayOpen, Clamp((-x - 420.0f) / 480.0f, 0.0f, 0.85f));
                // Cap Matifou peninsula softly frames the distant North-East bay!
                if (x > 640.0f && z < -200.0f) bayOpen = std::max(bayOpen, Clamp((x - 640.0f) / 620.0f, 0.0f, 0.50f));

                float y = -8.0f;
                if (r == 0)
                {
                    y = world_.SampleTerrainHeight(Clamp(x, -530.0f, 530.0f), Clamp(z, -530.0f, 530.0f)) - 1.2f;
                }
                else
                {
                    const float wave = 0.55f + 0.45f * std::sin(ang * 5.0f + r * 0.9f) * std::cos(ang * 3.0f - 0.6f);
                    const float ridge = (r == 1) ? 46.0f : (r == 2) ? 105.0f : 148.0f;
                    y = Lerp(-10.0f, 22.0f + ridge * wave, bayOpen);
                }
                const float wGrass = (r <= 1) ? 0.72f : 0.42f;
                const float wRock  = 1.0f - wGrass;
                const Vec3 col = (r <= 1)
                    ? SrgbColorToLin(ColorRGBA::FromSRGB8(56, 104, 48))
                    : SrgbColorToLin(ColorRGBA::FromSRGB8(82, 108, 72));
                (void)wGrass; (void)wRock;
                hv.push_back({x, y, z, 0.0f, 1.0f, 0.0f, x * 0.008f, z * 0.008f, col.x, col.y, col.z, 1.0f});
            }
        }
        for (int r = 0; r < rings - 1; ++r)
        {
            for (int s = 0; s < segs; ++s)
            {
                const uint32_t a = static_cast<uint32_t>(r * (segs + 1) + s);
                const uint32_t b = a + (segs + 1);
                hi.push_back(a); hi.push_back(a + 1); hi.push_back(b);
                hi.push_back(a + 1); hi.push_back(b + 1); hi.push_back(b);
            }
        }
        // Compute smooth outward normals
        for (size_t k = 0; k + 2 < hi.size(); k += 3)
        {
            auto& va = hv[hi[k]]; auto& vb = hv[hi[k + 1]]; auto& vc = hv[hi[k + 2]];
            const Vec3 e1{vb.px - va.px, vb.py - va.py, vb.pz - va.pz};
            const Vec3 e2{vc.px - va.px, vc.py - va.py, vc.pz - va.pz};
            Vec3 fn = e1.Cross(e2);
            if (fn.y < 0.0f) fn = fn * -1.0f;
            va.nx += fn.x; va.ny += fn.y; va.nz += fn.z;
            vb.nx += fn.x; vb.ny += fn.y; vb.nz += fn.z;
            vc.nx += fn.x; vc.ny += fn.y; vc.nz += fn.z;
        }
        for (auto& v : hv)
        {
            const Vec3 n = Vec3{v.nx, v.ny, v.nz}.Normalized();
            v.nx = n.x; v.ny = n.y; v.nz = n.z;
        }
        GpuDrawBatch hb = UploadRawBatch(hv, hi);
        hb.texSlot = TEX_MED_GRASS;
        hb.triplanarFreq = 0.015f;
        hb.bumpStrength = 0.25f;
        hb.roughness = 0.94f;
        hb.doubleSided = true;
        meshDistantHills_.batches.push_back(hb);
    }

    // 2. Smoothly draped Algiers Road Ribbons (photorealistic HD asphalt!) + Curbs + Dashes + Dodanes + Stairs
    std::vector<GpuVertex> rvAsph, rvLines, rvCurb, rvDodY, rvDodB, rvStair;
    std::vector<uint32_t> riAsph, riLines, riCurb, riDodY, riDodB, riStair;

    const Vec3 cWhite  = SrgbColorToLin(ColorRGBA::FromSRGB8(216, 218, 212));
    const Vec3 cCurb   = SrgbColorToLin(ColorRGBA::FromSRGB8(136, 132, 124));
    const Vec3 cYellow = SrgbColorToLin(ColorRGBA::FromSRGB8(242, 188, 14));
    const Vec3 cBlack  = SrgbColorToLin(ColorRGBA::FromSRGB8(22, 24, 28));
    const Vec3 cStone  = SrgbColorToLin(ColorRGBA::FromSRGB8(152, 144, 128));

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

                // Sidewalk concrete borders on both edges + solid -0.65m vertical ground skirts (ZERO floating roads!)
                const float sw = 1.65f;
                const Vec3 lOut0 = roadPt(x0 - right.x * (hw0 + sw), z0 - right.y * (hw0 + sw), 0.25f);
                const Vec3 lIn0  = roadPt(x0 - right.x * hw0,        z0 - right.y * hw0,        0.25f);
                const Vec3 lIn1  = roadPt(x1 - right.x * hw1,        z1 - right.y * hw1,        0.25f);
                const Vec3 lOut1 = roadPt(x1 - right.x * (hw1 + sw), z1 - right.y * (hw1 + sw), 0.25f);
                const Vec3 rIn0  = roadPt(x0 + right.x * hw0,        z0 + right.y * hw0,        0.25f);
                const Vec3 rOut0 = roadPt(x0 + right.x * (hw0 + sw), z0 + right.y * (hw0 + sw), 0.25f);
                const Vec3 rOut1 = roadPt(x1 + right.x * (hw1 + sw), z1 + right.y * (hw1 + sw), 0.25f);
                const Vec3 rIn1  = roadPt(x1 + right.x * hw1,        z1 + right.y * hw1,        0.25f);
                // Top walk surfaces
                AppendQuad(rvCurb, riCurb, lOut0, lIn0, lIn1, lOut1,
                           {0, 1, 0}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cCurb);
                AppendQuad(rvCurb, riCurb, rIn0, rOut0, rOut1, rIn1,
                           {0, 1, 0}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cCurb);
                // Inner curb vertical risers meeting asphalt cleanly
                const Vec3 cCurbSide = cCurb * 0.78f;
                AppendQuad(rvCurb, riCurb, lIn0, aL, bL, lIn1,
                           {right.x, 0, right.y}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cCurbSide);
                AppendQuad(rvCurb, riCurb, aR, rIn0, rIn1, bR,
                           {-right.x, 0, -right.y}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cCurbSide);
                // Outer -0.65m concrete retaining skirts anchored solidly into Algiers slopes!
                AppendQuad(rvCurb, riCurb, lOut0 - Vec3{0, 0.72f, 0}, lOut0, lOut1, lOut1 - Vec3{0, 0.72f, 0},
                           {-right.x, 0, -right.y}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cCurbSide);
                AppendQuad(rvCurb, riCurb, rOut0, rOut0 - Vec3{0, 0.72f, 0}, rOut1 - Vec3{0, 0.72f, 0}, rOut1,
                           {right.x, 0, right.y}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cCurbSide);

                // Crisp dashed white centerline (slightly lifted + polygon-offset at draw time = zero Z-fighting!)
                if ((static_cast<int>(distAccum / 4.2f) & 1) == 0)
                {
                    const float lw = 0.14f;
                    AppendQuad(rvLines, riLines,
                               roadPt(x0 - right.x * lw, z0 - right.y * lw, 0.21f),
                               roadPt(x0 + right.x * lw, z0 + right.y * lw, 0.21f),
                               roadPt(x1 + right.x * lw, z1 + right.y * lw, 0.21f),
                               roadPt(x1 - right.x * lw, z1 - right.y * lw, 0.21f),
                               {0, 1, 0}, {0, 0}, {1, 0}, {1, 1}, {0, 1}, cWhite);
                }
                distAccum += segLen / subs;
            }
        }
    }

    // v13.0.0: Authentic crowned 3-tier beveled yellow/black Algerian "dodanes" (speedbumps) w/ sloped asphalt aprons!
    for (const auto& sb : world_.GetSpeedBumps())
    {
        const float yaw = std::atan2(sb.dirXZ.x, sb.dirXZ.y);
        const Vec2 right{-sb.dirXZ.y, sb.dirXZ.x};
        constexpr int stripes = 10;
        const float sw = sb.widthM / stripes;
        const float hPeak = std::max(0.085f, sb.heightM * 1.15f);
        for (int i = 0; i < stripes; ++i)
        {
            const float off = -sb.widthM * 0.5f + (i + 0.5f) * sw;
            const float px = sb.center.x + right.x * off;
            const float pz = sb.center.z + right.y * off;
            const float py = world_.SampleTerrainHeight(px, pz) + 0.14f;
            auto& dstV = (i % 2 == 0) ? rvDodY : rvDodB;
            auto& dstI = (i % 2 == 0) ? riDodY : riDodB;
            const Vec3 col = (i % 2 == 0) ? cYellow : cBlack;
            // Lower wide smooth ramp base + mid shoulder + sleek rounded crown top (real molded Algiers dodane!)
            AppendBoxRaw(dstV, dstI, {px, py + hPeak * 0.24f, pz}, {sw * 0.99f, hPeak * 0.48f, sb.lengthM * 1.18f}, yaw, col * 0.88f);
            AppendBoxRaw(dstV, dstI, {px, py + hPeak * 0.54f, pz}, {sw * 0.99f, hPeak * 0.42f, sb.lengthM * 0.80f}, yaw, col * 0.96f);
            AppendBoxRaw(dstV, dstI, {px, py + hPeak * 0.80f, pz}, {sw * 0.98f, hPeak * 0.30f, sb.lengthM * 0.44f}, yaw, col);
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
        b.matKind = 3.0f;
        b.bumpStrength = 0.56f;
        b.roughness = 0.78f;
        b.baseLinear = {0.72f, 0.74f, 0.78f};
        meshRoads_.batches.push_back(b);
    }
    if (!riCurb.empty())
    {
        auto b = UploadRawBatch(rvCurb, riCurb);
        b.texSlot = TEX_PLAZA_GRANITE;
        b.triplanarFreq = 0.45f;
        b.bumpStrength = 0.42f;
        b.roughness = 0.82f;
        meshRoads_.batches.push_back(b);
    }
    if (!riLines.empty())
    {
        auto b = UploadRawBatch(rvLines, riLines);
        b.roughness = 0.52f;
        b.emissive = {0.03f, 0.03f, 0.03f};
        meshRoads_.batches.push_back(b);
    }
    if (!riDodY.empty())
    {
        auto b = UploadRawBatch(rvDodY, riDodY);
        b.roughness = 0.42f;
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
        b.texSlot = TEX_PLAZA_GRANITE;
        b.triplanarFreq = 0.35f;
        b.bumpStrength = 0.45f;
        b.roughness = 0.80f;
        meshRoads_.batches.push_back(b);
    }

    // 3. Monumental Landmarks, 4-Sided Algerian Architecture & Solid Road Barriers (shared AssetForge C++20!)
    meshMaqam_     = UploadSceneModel(AssetForge::BuildMaqamEchahid());
    meshMosque_    = UploadSceneModel(AssetForge::BuildAlgiersMosque());
    meshKetchaoua_ = UploadSceneModel(AssetForge::BuildKetchaouaMosque());
    meshDjamaa_    = UploadSceneModel(AssetForge::BuildDjamaaElDjazair());
    meshHaussmann_ = UploadSceneModel(AssetForge::BuildAlgiersHaussmannBuilding(false));
    meshCafe_      = UploadSceneModel(AssetForge::BuildAlgiersHaussmannBuilding(true));
    meshCasbah_    = UploadSceneModel(AssetForge::BuildAlgiersCasbahHouse());
    meshPalm_      = UploadSceneModel(AssetForge::BuildPropPalmTree());
    meshLamp_      = UploadSceneModel(AssetForge::BuildPropLamppost());
    meshJersey_    = UploadSceneModel(AssetForge::BuildJerseyBarrier());
    meshGuardrail_ = UploadSceneModel(AssetForge::BuildSteelGuardrail());
    meshBarrage_    = UploadSceneModel(AssetForge::BuildPoliceBarrage());
    meshBollard_    = UploadSceneModel(AssetForge::BuildStoneBollard());
    meshBillboard_  = UploadSceneModel(AssetForge::BuildBillboardStand(8.4f, 3.8f, 4.2f));
    meshGantry_     = UploadSceneModel(AssetForge::BuildHighwayGantry(19.6f, 6.2f, 11.4f, 3.2f));
    meshBusShelter_  = UploadSceneModel(AssetForge::BuildBusStopShelter());
    meshDgsnStation_ = UploadSceneModel(AssetForge::BuildDgsnPoliceStation());
    meshGrandCafe_   = UploadSceneModel(AssetForge::BuildGrandChaabiCafe());
    meshSeTramCitadis_ = UploadSceneModel(AssetForge::BuildSeTramCitadis402());
    meshSeTramStation_ = UploadSceneModel(AssetForge::BuildSeTramStationBordjElKiffan());
    meshPolyclinicBordj_ = UploadSceneModel(AssetForge::BuildPolyclinicBordj());
    meshOttomanFort_   = UploadSceneModel(AssetForge::BuildOttomanBordj1723());
    meshCommuneSign_ = UploadSceneModel(AssetForge::BuildCommuneWelcomeSign());
    meshStopSign_    = UploadSceneModel(AssetForge::BuildAlgerianStopSign());
    meshLimeTree_    = UploadSceneModel(AssetForge::BuildWhitewashedAlgiersTree());
    meshDinarPickup_ = UploadSceneModel(AssetForge::BuildDinarPickupProp());
    meshWheel3d_     = UploadSceneModel(AssetForge::BuildWheel3D(), 0.25f);
    for (int qp = 0; qp < 4; ++qp)
    {
        meshQamisPart_[qp] = UploadSceneModel(AssetForge::BuildQamisGarmentPart(qp));
    }
}

void NativeEngine::BuildCharacterAndVehicleMeshes()
{
    meshTmax_       = UploadSceneModel(AssetForge::BuildYamahaTMAX560(), 0.88f);
    meshBikes_.clear();
    meshBikes_.reserve(Core::GetSportBikeCatalog().size());
    for (const auto& bikeSpec : Core::GetSportBikeCatalog())
    {
        meshBikes_.push_back(UploadSceneModel(AssetForge::BuildSportBike(bikeSpec), 0.90f, static_cast<float>(bikeSpec.paintFinish)));
    }
    meshMotoDriver_ = UploadSceneModel(AssetForge::BuildMotoDriver150(), 0.86f);
    meshMotoCoxi_   = UploadSceneModel(AssetForge::BuildMotoCoxi115(),   0.88f);
    meshMotoJockey_ = UploadSceneModel(AssetForge::BuildMotoJockey125(), 0.86f);
    meshCars_.clear();
    meshCars_.reserve(carCatalog_.size());
    for (const auto& spec : carCatalog_)
    {
        meshCars_.push_back(UploadSceneModel(AssetForge::BuildAlgerianCar(spec), 0.92f, static_cast<float>(spec.paintFinish)));
    }
    meshKrondari_ = UploadSceneModel(AssetForge::BuildWeaponKrondari(), 0.25f);
    meshPistol_   = UploadSceneModel(AssetForge::BuildWeaponPistol9mm(), 0.15f);

    // Smooth-Shaded Anatomical 3D Human Body-Part Meshes (ZERO Minecraft cubes — Hero & 32 NPC Bots!)
    meshHumanTorso_    = UploadSceneModel(AssetForge::BuildHumanTorsoPart());
    meshHumanPelvis_   = UploadSceneModel(AssetForge::BuildHumanPelvisPart());
    meshHumanUpperArm_ = UploadSceneModel(AssetForge::BuildHumanLimbPart(0.28f, 0.060f, 0.060f, 0.064f, 0.066f, 0.049f, 0.050f, 0.54f, true));
    meshHumanForearm_  = UploadSceneModel(AssetForge::BuildHumanLimbPart(0.26f, 0.050f, 0.050f, 0.052f, 0.052f, 0.036f, 0.034f, 0.68f, false));
    meshHumanHand_     = UploadSceneModel(AssetForge::BuildHumanHandPart());
    meshHumanThigh_    = UploadSceneModel(AssetForge::BuildHumanLimbPart(0.41f, 0.090f, 0.095f, 0.094f, 0.098f, 0.064f, 0.068f, 0.58f, true));
    meshHumanCalf_     = UploadSceneModel(AssetForge::BuildHumanLimbPart(0.40f, 0.064f, 0.066f, 0.068f, 0.074f, 0.044f, 0.046f, 0.66f, true));
    meshHumanSneaker_  = UploadSceneModel(AssetForge::BuildHumanSneakerPart());
    for (int h = 0; h < 4; ++h)
    {
        meshHumanHead_[h] = UploadSceneModel(AssetForge::BuildHumanHeadPart(h));
    }
    meshHumanPhone_    = UploadSceneModel(AssetForge::BuildSmartphonePart());
}

void NativeEngine::BuildProceduralPropsAndDecals()
{
    palms_.clear();
    lamps_.clear();
    dumpsters_.clear();
    signs_.clear();
    jerseys_.clear();
    guardrails_.clear();
    barrages_.clear();
    bollards_.clear();
    billboards_.clear();
    gantries_.clear();
    busShelters_.clear();
    colliders_.clear();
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
            // Flush Cafe El Bahdja & حانوت textured storefront outside D=12 front wall (z = +6.09m!)
            const Mat4 m = bm * Mat4::Translate({0.0f, 1.95f, 6.09f}) * Mat4::Scale({11.4f, 3.35f, 1.0f});
            decals_.push_back({m, TEX_CAFE_SHOP, 0.56f, 0.04f, {0.06f, 0.05f, 0.03f}});
        }
        if (bp.archetype == Core::BuildingArchetype::NeighborhoodMosque)
        {
            // Crisp Maghrebi Zellige geometric ceramic frieze flush on mosque front wall!
            decals_.push_back({bm * Mat4::Translate({0.0f, 3.85f, 9.06f}) * Mat4::Scale({10.5f, 2.5f, 1.0f}),
                               TEX_ZELLIGE, 0.30f, 0.08f, {0, 0, 0}});
        }
        if (bp.hasGraffitiWall)
        {
            const int gSlot = (bp.graffitiVariant % 2 == 0) ? TEX_GRAFFITI_1 : TEX_GRAFFITI_2;
            // Flush on +X wall of Haussmann (W=15 -> halfX=+7.58) or Casbah (W=9.4 -> halfX=+4.78)!
            const float halfX = (bp.archetype == Core::BuildingArchetype::CasbahTerracedHouse) ? 4.78f : 7.58f;
            const float mw    = (bp.archetype == Core::BuildingArchetype::CasbahTerracedHouse) ? 5.6f : 7.8f;
            const Mat4 sideM = bm * Mat4::Translate({halfX, 2.05f, 0.0f}) * Mat4::RotateY(Core::kHalfPi) *
                               Mat4::Scale({mw, 3.1f, 1.0f});
            decals_.push_back({sideM, gSlot, 0.76f, 0.0f, {0.02f, 0.02f, 0.02f}});
        }
    }

    // v17.0.0: Removed the 4 freestanding decal boards that obstructed the front panorama of Maqam Echahid!
    //          Authentic Algerian MCA 1921 street murals now adorn realistic tall apartment gable walls instead.

    // =========================================================================
    // 4. v16.0.0 REALISTIC PERIMETER & ROADSIDE SAFETY BARRIERS (ZERO mid-road blockers!)
    //    - Carved grey stone Maqam Echahid promenade bollards (r=44.6m, wide open staircases!)
    //    - Algiers Bay Corniche seawall concrete Jersey barriers along z=-332m
    //    - Galvanized steel W-beam guardrails flanking south terrace parking drop-offs
    //    - Solid concrete Maqam pier & eternal flame colliders
    // =========================================================================
    jerseys_.clear();
    guardrails_.clear();
    barrages_.clear();
    bollards_.clear();

    if constexpr (!kNoRoadBarriers)
    {
        // A) Maqam Echahid carved stone perimeter bollards (r=44.6m) — wide clear portals at all 3 staircases!
        for (int i = 0; i < 36; ++i)
        {
            const float deg = i * 10.0f;
            // Leave generous 32-deg open pedestrian entries at the 3 stairs (90=+Z south, 210=NW, 330=NE)
            if (std::abs(deg - 90.0f) < 18.0f || std::abs(deg - 210.0f) < 18.0f ||
                std::abs(deg - 330.0f) < 18.0f) continue;
            const float a = DegToRad(deg);
            const float bx = std::cos(a) * 44.6f;
            const float bz = std::sin(a) * 44.6f;
            bollards_.push_back({{bx, world_.SampleTerrainHeight(bx, bz), bz}, -a, 1.0f});
            AddBarrierObb(bx, bz, -a, 0.30f, 0.30f);
        }

        // B) Organized South Parking Esplanade decorative stone curb-stop bollards (z=57.6m behind bays!)
        for (int k = -4; k <= 4; ++k)
        {
            if (k == 0) continue; // Keep central Riadh El Feth promenade wide open!
            const float bx = k * 6.0f - 1.5f;
            const float bz = 57.6f;
            bollards_.push_back({{bx, world_.SampleTerrainHeight(bx, bz), bz}, 0.0f, 1.0f});
            AddBarrierObb(bx, bz, 0.0f, 0.28f, 0.28f);
        }

        // C) South Riadh El Feth terrace flanking steel W-beam safety guardrails (clear of all roads!)
        for (int s = 0; s < 4; ++s)
        {
            const float gxW = -31.5f - s * 4.2f;
            const float gxE =  29.5f + s * 4.2f;
            const float gz  =  58.2f;
            if (!IsPointOnRoadAsphalt(gxW, gz, 2.2f))
            {
                guardrails_.push_back({{gxW, world_.SampleTerrainHeight(gxW, gz), gz}, 0.0f, 1.0f});
                AddBarrierObb(gxW, gz, 0.0f, 2.05f, 0.32f);
            }
            if (!IsPointOnRoadAsphalt(gxE, gz, 2.2f))
            {
                guardrails_.push_back({{gxE, world_.SampleTerrainHeight(gxE, gz), gz}, 0.0f, 1.0f});
                AddBarrierObb(gxE, gz, 0.0f, 2.05f, 0.32f);
            }
        }

        // D) Mediterranean Corniche seawall concrete Jersey barriers (prevents plunging off Bay cliff!)
        for (float cx = -180.0f; cx <= 180.0f; cx += 4.2f)
        {
            const float cz = -332.0f;
            if (std::abs(cx) < 12.0f) continue; // Scenic harbor viewpoint opening
            if (IsPointOnRoadAsphalt(cx, cz, 1.5f)) continue;
            jerseys_.push_back({{cx, world_.SampleTerrainHeight(cx, cz), cz}, 0.0f, 1.0f});
            AddBarrierObb(cx, cz, 0.0f, 1.95f, 0.42f);
        }
    }

    // Maqam Echahid 3 solid concrete palm-leaf base pier colliders so cars bounce cleanly off the legs!
    for (int f = 0; f < 3; ++f)
    {
        const float fa = DegToRad(f * 120.0f - 30.0f);
        const float px = std::cos(fa) * 26.5f;
        const float pz = std::sin(fa) * 26.5f;
        AddBarrierObb(px, pz, fa, 6.2f, 5.4f);
    }
    // Eternal flame central sanctuary low ring collider
    AddBarrierObb(0.0f, 0.0f, 0.0f, 3.8f, 3.8f);

    // F) UNIVERSAL SOLID OBB COLLIDERS — WITH PHYSICALLY WALKABLE HOLLOW MOSQUE INTERIORS!
    mosqueZones_.clear();
    auto addLocalObb = [&](float bx, float bz, float yaw, float lx, float lz, float hx, float hz)
    {
        const float c = std::cos(yaw), s = std::sin(yaw);
        AddBarrierObb(bx + lx * c - lz * s, bz + lx * s + lz * c, yaw, hx, hz);
    };
    for (const auto& bp : world_.GetBuildings())
    {
        const float obYaw = -bp.yawRad; // Matches Mat4::TransformModel(..., bp.yawRad)
        switch (bp.archetype)
        {
            case Core::BuildingArchetype::NeighborhoodMosque:
            {
                if constexpr (kMosquesEnabled)
                {
                    addLocalObb(bp.position.x, bp.position.z, obYaw,  0.0f, -9.00f, 10.3f, 0.48f);
                    addLocalObb(bp.position.x, bp.position.z, obYaw, -9.9f, -1.00f,  0.48f, 8.4f);
                    addLocalObb(bp.position.x, bp.position.z, obYaw,  9.9f, -1.00f,  0.48f, 8.4f);
                    addLocalObb(bp.position.x, bp.position.z, obYaw, -6.3f,  7.05f,  3.95f, 0.48f);
                    addLocalObb(bp.position.x, bp.position.z, obYaw,  6.3f,  7.05f,  3.95f, 0.48f);
                    addLocalObb(bp.position.x, bp.position.z, obYaw,  8.85f, 7.15f,  2.30f, 2.30f);
                    WalkableMosqueZone mz{};
                    mz.cx = bp.position.x; mz.cz = bp.position.z;
                    mz.baseY = world_.SampleTerrainHeight(bp.position.x, bp.position.z);
                    mz.floorOffset = 0.625f;
                    mz.halfX = 9.3f; mz.minZ = -8.5f; mz.maxZ = 6.7f;
                    mz.cosY = std::cos(obYaw); mz.sinY = std::sin(obYaw);
                    mz.isKetchaoua = false;
                    mosqueZones_.push_back(mz);
                }
                break;
            }
            case Core::BuildingArchetype::CasbahTerracedHouse:
                AddBarrierObb(bp.position.x, bp.position.z, obYaw,
                              std::max(5.1f, bp.sizeM.x * 0.49f), std::max(5.8f, bp.sizeM.z * 0.49f));
                break;
            case Core::BuildingArchetype::KetchaouaLandmarkMosque:
                break;
            case Core::BuildingArchetype::KioskNewsstand:
                AddBarrierObb(bp.position.x, bp.position.z, obYaw,
                              std::max(2.0f, bp.sizeM.x * 0.49f), std::max(1.5f, bp.sizeM.z * 0.49f));
                break;
            default: // Haussmann apartment block, Cafe El Bahdja, Hanout Grocery
                AddBarrierObb(bp.position.x, bp.position.z, obYaw,
                              std::max(7.85f, bp.sizeM.x * 0.49f), std::max(6.45f, bp.sizeM.z * 0.49f));
                break;
        }
    }
    // v13.0.0: Walkable Historic Ketchaoua Mosque + Grand Mosque of Algiers (Djamaa el Djazair / جامع الجزائر الأعظم!)
    if constexpr (kMosquesEnabled)
    {
        const float kx = -165.0f, kz = -238.0f;
        AddBarrierObb(kx,        kz - 12.1f, 0.0f, 11.2f, 0.55f);
        AddBarrierObb(kx - 10.6f,kz -  1.5f, 0.0f,  0.55f,11.2f);
        AddBarrierObb(kx + 10.6f,kz -  1.5f, 0.0f,  0.55f,11.2f);
        AddBarrierObb(kx -  6.8f,kz +  9.1f, 0.0f,  4.25f, 0.55f);
        AddBarrierObb(kx +  6.8f,kz +  9.1f, 0.0f,  4.25f, 0.55f);
        WalkableMosqueZone kmz{};
        kmz.cx = kx; kmz.cz = kz;
        kmz.baseY = world_.SampleTerrainHeight(kx, kz);
        kmz.floorOffset = 3.83f;
        kmz.halfX = 10.0f; kmz.minZ = -11.4f; kmz.maxZ = 8.4f;
        kmz.cosY = 1.0f; kmz.sinY = 0.0f;
        kmz.isKetchaoua = true;
        mosqueZones_.push_back(kmz);

        // Djamaa el Djazair (جامع الجزائر الأعظم) on eastern Bay of Algiers corniche — 100% inside playable map & walkable!
        const float dx = 245.0f, dz = -255.0f;
        const float dy = std::max(2.2f, world_.SampleTerrainHeight(dx, dz));
        AddBarrierObb(dx,         dz - 22.0f, 0.0f, 24.4f, 0.75f); // Rear Qibla wall
        AddBarrierObb(dx - 24.0f, dz,         0.0f,  0.75f,22.8f); // West wall
        AddBarrierObb(dx + 24.0f, dz,         0.0f,  0.75f,22.8f); // East wall
        AddBarrierObb(dx - 14.9f, dz + 22.0f, 0.0f,  9.2f, 0.75f); // Front left wing (leaves 11.4m Sidi Boumediene doorway open!)
        AddBarrierObb(dx + 14.9f, dz + 22.0f, 0.0f,  9.2f, 0.75f); // Front right wing
        AddBarrierObb(dx - 34.5f, dz + 12.0f, 0.0f,  8.6f, 8.6f);  // Towering 168m square Maghrebi minaret base
        WalkableMosqueZone dmz{};
        dmz.cx = dx; dmz.cz = dz;
        dmz.baseY = dy;
        dmz.floorOffset = 0.64f;
        dmz.halfX = 22.4f; dmz.minZ = -20.5f; dmz.maxZ = 20.5f;
        dmz.cosY = 1.0f; dmz.sinY = 0.0f;
        dmz.isDjamaa = true;
        mosqueZones_.push_back(dmz);
    }
    // Solid palm tree trunks, lampposts & dumpsters
    for (const auto& p : palms_)     AddBarrierObb(p.pos.x, p.pos.z, 0.0f, 0.42f * p.scale, 0.42f * p.scale);
    for (const auto& l : lamps_)     AddBarrierObb(l.pos.x, l.pos.z, 0.0f, 0.22f, 0.22f);
    for (const auto& d : dumpsters_) AddBarrierObb(d.pos.x, d.pos.z, d.yaw, 0.72f, 0.50f);

    // G) AUTHENTIC ALGIERS ROADSIDE 3D BILLBOARDS (Hamoud Boualem / Selecto, Djezzy 5G+, Mobilis 4G+, Ooredoo / Ifri!)
    auto addBillboard = [&](float x, float z, float yawDeg, int texFront, int texBack)
    {
        const float y = world_.SampleTerrainHeight(x, z);
        const float yr = DegToRad(yawDeg);
        billboards_.push_back({{x, y, z}, yr, 1.0f});
        const Mat4 bm = Mat4::TransformModel({x, y, z}, yr);
        const float panelW = 8.3f, panelH = 3.72f, cy = 4.2f + 3.8f * 0.5f;
        decals_.push_back({bm * Mat4::Translate({0, cy,  0.19f}) * Mat4::Scale({panelW, panelH, 1.0f}),
                           texFront, 0.34f, 0.02f, {0.04f, 0.04f, 0.04f}, true});
        decals_.push_back({bm * Mat4::Translate({0, cy, -0.19f}) * Mat4::RotateY(Core::kPi) * Mat4::Scale({panelW, panelH, 1.0f}),
                           texBack, 0.34f, 0.02f, {0.04f, 0.04f, 0.04f}, true});
        // Solid concrete monopole footing plinth collider
        AddBarrierObb(x, z, -yr, 0.90f, 0.90f);
    };
    addBillboard(-47.0f,   59.5f,   18.0f, TEX_AD_SODA,    TEX_AD_MOBILIS);  // Riadh El Feth West approach
    addBillboard( 48.0f,   62.0f,  -22.0f, TEX_AD_TELECOM, TEX_AD_OOREDOO);  // Riadh El Feth East approach
    addBillboard(-78.0f,   18.0f,   82.0f, TEX_AD_MOBILIS, TEX_AD_SODA);     // Belcourt descent
    addBillboard( 78.0f,   16.0f,  -80.0f, TEX_AD_OOREDOO, TEX_AD_TELECOM);  // El Madania avenue
    addBillboard(-20.0f,  112.0f,    6.0f, TEX_AD_TELECOM, TEX_AD_SODA);     // Didouche boulevard
    addBillboard( 88.0f,  -86.0f,  -45.0f, TEX_AD_SODA,    TEX_AD_OOREDOO);  // El Hamma slope
    addBillboard(174.0f, -152.0f,  -90.0f, TEX_AD_MOBILIS, TEX_AD_TELECOM);  // Jardin d'Essai promenade
    addBillboard(-128.0f,-102.0f,   64.0f, TEX_AD_OOREDOO, TEX_AD_MOBILIS);  // Upper Casbah ring
    addBillboard(-140.0f,-225.0f,   32.0f, TEX_AD_SODA,    TEX_AD_TELECOM);  // Ketchaoua square
    addBillboard(  0.0f, -334.0f,    0.0f, TEX_AD_MOBILIS, TEX_AD_SODA);     // Algiers Bay Corniche N11!
    addBillboard(-125.0f,-334.0f,   10.0f, TEX_AD_TELECOM, TEX_AD_OOREDOO);  // Port d'Alger corniche
    addBillboard( 135.0f,-334.0f,  -12.0f, TEX_AD_OOREDOO, TEX_AD_MOBILIS);  // Bayfront east expressway

    // H) 4 OFFICIAL ALGERIAN N11 BLUE OVERHEAD HIGHWAY SIGN GANTRIES (الجزائر العاصمة / مقام الشهيد / القصبة / الحمة!)
    auto addGantry = [&](float x, float z, float yawDeg)
    {
        const float y = world_.SampleTerrainHeight(x, z);
        const float yr = DegToRad(yawDeg);
        gantries_.push_back({{x, y, z}, yr, 1.0f});
        const Mat4 gm = Mat4::TransformModel({x, y, z}, yr);
        const float sw = 11.2f, sh = 3.12f, sy = 6.2f + 1.45f;
        decals_.push_back({gm * Mat4::Translate({0, sy,  0.14f}) * Mat4::Scale({sw, sh, 1.0f}),
                           TEX_SIGN_ROAD, 0.30f, 0.04f, {0.06f, 0.06f, 0.06f}, true});
        decals_.push_back({gm * Mat4::Translate({0, sy, -0.14f}) * Mat4::RotateY(Core::kPi) * Mat4::Scale({sw, sh, 1.0f}),
                           TEX_SIGN_ROAD, 0.30f, 0.04f, {0.06f, 0.06f, 0.06f}, true});
        // Solid twin outer truss steel pillars only — 18m road span beneath is 100% open & drivable!
        const float c = std::cos(yr), s = std::sin(yr);
        for (int side = -1; side <= 1; side += 2)
        {
            const float lx = side * 9.8f;
            AddBarrierObb(x + lx * c, z - lx * s, -yr, 0.72f, 0.80f);
        }
    };
    addGantry(  0.0f,   88.0f,  0.0f);  // Riadh El Feth grand entrance boulevard
    addGantry( 82.0f,  -46.0f, 90.0f);  // El Madania -> Hamma descent
    addGantry(-96.0f,  -72.0f, 90.0f);  // Belcourt -> Casbah avenue
    addGantry(  0.0f, -310.0f, 90.0f);  // N11 Algiers Bay Corniche expressway

    // I) 6 AUTHENTIC ALGIERS ETUSA BUS-STOP SHELTERS WITH GLOWING STREET-SIDE AD LIGHTBOXES!
    const struct { float x, z, yawDeg; int tex; } busSpots[6] = {
        { -22.0f,   59.2f,  180.0f, TEX_AD_SODA    },
        {  24.0f,   59.2f,  180.0f, TEX_AD_TELECOM },
        { -68.0f,   32.0f,   90.0f, TEX_AD_MOBILIS },
        {  68.0f,  -12.0f,  -90.0f, TEX_AD_OOREDOO },
        { 132.0f, -158.0f,   90.0f, TEX_AD_SODA    },
        { -118.0f,-196.0f,    0.0f, TEX_AD_MOBILIS },
    };
    for (const auto& bs : busSpots)
    {
        const float y = world_.SampleTerrainHeight(bs.x, bs.z);
        const float yr = DegToRad(bs.yawDeg);
        busShelters_.push_back({{bs.x, y, bs.z}, yr, 1.0f});
        const Mat4 bm = Mat4::TransformModel({bs.x, y, bs.z}, yr);
        decals_.push_back({bm * Mat4::Translate({2.25f, 1.30f, 0.06f}) * Mat4::RotateY(Core::kHalfPi) * Mat4::Scale({1.28f, 2.15f, 1.0f}),
                           bs.tex, 0.28f, 0.02f, {0.10f, 0.10f, 0.10f}, true});
        decals_.push_back({bm * Mat4::Translate({1.99f, 1.30f, 0.06f}) * Mat4::RotateY(-Core::kHalfPi) * Mat4::Scale({1.28f, 2.15f, 1.0f}),
                           bs.tex, 0.28f, 0.02f, {0.10f, 0.10f, 0.10f}, true});
        AddBarrierObb(bs.x, bs.z, -yr, 2.25f, 0.85f);
    }
}

void NativeEngine::AddBarrierObb(float cx, float cz, float yawRad, float hx, float hz)
{
    colliders_.push_back({cx, cz, std::cos(yawRad), std::sin(yawRad), hx, hz});
}

bool NativeEngine::IsPointClearOfBarriers(float x, float z, float radius) const
{
    if (x < -508.0f || x > 508.0f || z < -338.0f || z > 500.0f) return false;
    const float r2 = radius * radius;
    for (const auto& ob : colliders_)
    {
        const float dx = x - ob.cx;
        const float dz = z - ob.cz;
        const float maxR = ob.hx + ob.hz + radius + 0.05f;
        if (std::abs(dx) > maxR || std::abs(dz) > maxR) continue;
        const float lx =  dx * ob.cosY + dz * ob.sinY;
        const float lz = -dx * ob.sinY + dz * ob.cosY;
        const float diffX = lx - Clamp(lx, -ob.hx, ob.hx);
        const float diffZ = lz - Clamp(lz, -ob.hz, ob.hz);
        if (diffX * diffX + diffZ * diffZ < r2) return false;
    }
    return true;
}

Vec3 NativeEngine::FindSafeStandingPos(const Vec3& desired, float radius, float refYaw,
                                       const Vec3* fallbackCenter) const
{
    // v12.0.0: Multi-ring 100% collider-clear search (prevents getting trapped inside walls on car exit or spawn!)
    if (IsPointClearOfBarriers(desired.x, desired.z, radius))
    {
        return {desired.x, world_.SampleTerrainHeight(desired.x, desired.z), desired.z};
    }
    const Vec3 origin = fallbackCenter ? *fallbackCenter : desired;
    const Vec3 left{-std::cos(refYaw), 0.0f, -std::sin(refYaw)};
    const Vec3 fwd { std::sin(refYaw), 0.0f, -std::cos(refYaw)};
    static constexpr float kRingMult[4] = {1.0f, 1.55f, 2.35f, 3.40f};
    const float baseD = std::max(1.85f, radius * 2.15f);
    // Test preferred sides: left door, right door, rear, front, then 8 diagonals!
    static constexpr float kDirs[12][2] = {
        { 1.0f,  0.0f}, {-1.0f,  0.0f}, { 0.0f, -1.0f}, { 0.0f,  1.0f},
        { 0.71f,-0.71f},{-0.71f,-0.71f},{ 0.71f, 0.71f},{-0.71f, 0.71f},
        { 0.92f,-0.38f},{-0.92f,-0.38f},{ 0.38f, 0.92f},{-0.38f, 0.92f}
    };
    for (float rm : kRingMult)
    {
        const float d = baseD * rm;
        for (int k = 0; k < 12; ++k)
        {
            const float cx = Clamp(origin.x + (left.x * kDirs[k][0] + fwd.x * kDirs[k][1]) * d, -504.0f, 504.0f);
            const float cz = Clamp(origin.z + (left.z * kDirs[k][0] + fwd.z * kDirs[k][1]) * d, -334.0f, 496.0f);
            if (IsPointClearOfBarriers(cx, cz, radius))
            {
                return {cx, world_.SampleTerrainHeight(cx, cz), cz};
            }
        }
    }
    // Last-resort push-out from desired using ResolveCircleBarriers
    Vec3 pushed = desired;
    Vec3 zv{0.0f, 0.0f, 0.0f};
    float imp = 0.0f;
    ResolveCircleBarriers(pushed, zv, radius + 0.12f, imp);
    pushed.x = Clamp(pushed.x, -504.0f, 504.0f);
    pushed.z = Clamp(pushed.z, -334.0f, 496.0f);
    pushed.y = world_.SampleTerrainHeight(pushed.x, pushed.z);
    return pushed;
}

bool NativeEngine::DetectNearbyCover(const Vec3& pos, float radiusM, Vec3& outNormal) const
{
    // v12.0.0: Detects solid Algiers house walls, compound walls, Hanout shops & parked cars for tactical Cover ('اختباء')!
    float bestD2 = radiusM * radiusM;
    bool found = false;
    Vec3 bestN{0.0f, 0.0f, 1.0f};
    for (const auto& ob : colliders_)
    {
        // Ignore thin lamppost/trunk posts (< 0.48m wide) — only real cover walls/buildings/dumpsters!
        if (ob.hx < 0.48f && ob.hz < 0.48f) continue;
        const float dx = pos.x - ob.cx;
        const float dz = pos.z - ob.cz;
        const float maxR = ob.hx + ob.hz + radiusM;
        if (std::abs(dx) > maxR || std::abs(dz) > maxR) continue;
        const float lx =  dx * ob.cosY + dz * ob.sinY;
        const float lz = -dx * ob.sinY + dz * ob.cosY;
        const float diffX = lx - Clamp(lx, -ob.hx, ob.hx);
        const float diffZ = lz - Clamp(lz, -ob.hz, ob.hz);
        const float d2 = diffX * diffX + diffZ * diffZ;
        if (d2 > 1e-5f && d2 < bestD2)
        {
            bestD2 = d2;
            const float invD = 1.0f / std::sqrt(d2);
            const float nxL = diffX * invD, nzL = diffZ * invD;
            bestN = {nxL * ob.cosY - nzL * ob.sinY, 0.0f, nxL * ob.sinY + nzL * ob.cosY};
            found = true;
        }
    }
    // Also detect nearby parked player cars as solid waist-high ballistic cover!
    for (size_t i = 0; i < cars_.size(); ++i)
    {
        if (carHidden_[i]) continue;
        const Vec3& cp = cars_[i].GetState().position;
        const float dx = pos.x - cp.x, dz = pos.z - cp.z;
        const float d = std::hypot(dx, dz) - 1.55f;
        if (d < radiusM && d * d < bestD2 && (dx * dx + dz * dz) > 0.01f)
        {
            const float inv = 1.0f / std::hypot(dx, dz);
            bestD2 = std::max(0.0f, d) * std::max(0.0f, d);
            bestN = {dx * inv, 0.0f, dz * inv};
            found = true;
        }
    }
    if (found) outNormal = bestN;
    return found;
}

bool NativeEngine::ResolveCircleBarriers(Vec3& pos, Vec3& vel, float radius, float& outImpactMs) const
{
    bool hitAny = false;
    outImpactMs = 0.0f;

    // 4-iteration depenetration loop guarantees ZERO corner-wedging or wall-tunneling across all 24 districts!
    constexpr int kIters = 4;
    constexpr float kBoundX = 512.0f;
    constexpr float kBoundZMax = 505.0f;
    constexpr float kBoundZMin = -342.0f; // Crisp seawall perimeter (never clip into Algiers Bay water!)
    for (int iter = 0; iter < kIters; ++iter)
    {
        bool hitIter = false;
        if (pos.x < -kBoundX)    { pos.x = -kBoundX;    if (vel.x < 0) { outImpactMs = std::max(outImpactMs, -vel.x); vel.x *= -0.18f; hitIter = true; } }
        if (pos.x >  kBoundX)    { pos.x =  kBoundX;    if (vel.x > 0) { outImpactMs = std::max(outImpactMs,  vel.x); vel.x *= -0.18f; hitIter = true; } }
        if (pos.z >  kBoundZMax) { pos.z =  kBoundZMax; if (vel.z > 0) { outImpactMs = std::max(outImpactMs,  vel.z); vel.z *= -0.18f; hitIter = true; } }
        if (pos.z <  kBoundZMin) { pos.z =  kBoundZMin; if (vel.z < 0) { outImpactMs = std::max(outImpactMs, -vel.z); vel.z *= -0.18f; hitIter = true; } }

        for (const auto& ob : colliders_)
        {
            const float dx = pos.x - ob.cx;
            const float dz = pos.z - ob.cz;
            const float maxR = ob.hx + ob.hz + radius + 0.05f;
            if (std::abs(dx) > maxR || std::abs(dz) > maxR) continue;

            const float lx =  dx * ob.cosY + dz * ob.sinY;
            const float lz = -dx * ob.sinY + dz * ob.cosY;
            const float clx = Clamp(lx, -ob.hx, ob.hx);
            const float clz = Clamp(lz, -ob.hz, ob.hz);
            const float diffX = lx - clx;
            const float diffZ = lz - clz;
            const float d2 = diffX * diffX + diffZ * diffZ;
            if (d2 >= radius * radius) continue;

            float nxL = 0.0f, nzL = 1.0f, pen = 0.0f;
            if (d2 > 1e-6f)
            {
                const float d = std::sqrt(d2);
                nxL = diffX / d;
                nzL = diffZ / d;
                pen = (radius - d) + 0.002f;
            }
            else
            {
                const float px = ob.hx - std::abs(lx);
                const float pz = ob.hz - std::abs(lz);
                if (px < pz) { nxL = (lx >= 0) ? 1.0f : -1.0f; nzL = 0.0f; pen = px + radius + 0.002f; }
                else         { nxL = 0.0f; nzL = (lz >= 0) ? 1.0f : -1.0f; pen = pz + radius + 0.002f; }
            }

            const float nwx = nxL * ob.cosY - nzL * ob.sinY;
            const float nwz = nxL * ob.sinY + nzL * ob.cosY;
            pos.x += nwx * pen;
            pos.z += nwz * pen;

            const float vn = vel.x * nwx + vel.z * nwz;
            if (vn < 0.0f)
            {
                outImpactMs = std::max(outImpactMs, -vn);
                // Smooth low-bounce solid barrier slide (zero jitter!)
                vel.x -= (1.12f * vn) * nwx;
                vel.z -= (1.12f * vn) * nwz;
                vel.x *= 0.90f;
                vel.z *= 0.90f;
            }
            hitIter = true;
        }
        if (hitIter) hitAny = true;
        else break;
    }
    return hitAny;
}

bool NativeEngine::RaycastBarriers(const Vec3& origin, const Vec3& dirUnit, float maxDist,
                                   float& outDist, Vec3& outHitPos, Vec3& outHitNorm) const
{
    // Exact 2D OBB slab raycast (plus terrain intersection check) so bullets NEVER pass through walls!
    float bestT = maxDist;
    Vec3 bestN{0.0f, 1.0f, 0.0f};
    bool hit = false;
    const float rdx = dirUnit.x;
    const float rdz = dirUnit.z;
    for (const auto& ob : colliders_)
    {
        // Fast skip for tiny lampposts / trash bins over bullet height? Keep solid building OBBs (>0.8m)
        if (ob.hx < 0.75f && ob.hz < 0.75f) continue;
        const float ox = origin.x - ob.cx;
        const float oz = origin.z - ob.cz;
        const float lox =  ox * ob.cosY + oz * ob.sinY;
        const float loz = -ox * ob.sinY + oz * ob.cosY;
        const float ldx =  rdx * ob.cosY + rdz * ob.sinY;
        const float ldz = -rdx * ob.sinY + rdz * ob.cosY;

        float tmin = 0.05f;
        float tmax = bestT;
        float nxL = 0.0f, nzL = 0.0f;

        if (std::abs(ldx) < 1e-6f)
        {
            if (std::abs(lox) > ob.hx) continue;
        }
        else
        {
            float t1 = (-ob.hx - lox) / ldx;
            float t2 = ( ob.hx - lox) / ldx;
            float s = -1.0f;
            if (t1 > t2) { std::swap(t1, t2); s = 1.0f; }
            if (t1 > tmin) { tmin = t1; nxL = s; nzL = 0.0f; }
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) continue;
        }
        if (std::abs(ldz) < 1e-6f)
        {
            if (std::abs(loz) > ob.hz) continue;
        }
        else
        {
            float t1 = (-ob.hz - loz) / ldz;
            float t2 = ( ob.hz - loz) / ldz;
            float s = -1.0f;
            if (t1 > t2) { std::swap(t1, t2); s = 1.0f; }
            if (t1 > tmin) { tmin = t1; nxL = 0.0f; nzL = s; }
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) continue;
        }
        if (tmin >= 0.05f && tmin < bestT)
        {
            const float hy = origin.y + dirUnit.y * tmin;
            const float gY = world_.SampleTerrainHeight(ob.cx, ob.cz);
            // Ignore bullets passing cleanly over low rooftops (> 15m above terrain)
            if (hy < gY + 16.5f)
            {
                bestT = tmin;
                bestN = {nxL * ob.cosY - nzL * ob.sinY, 0.0f, nxL * ob.sinY + nzL * ob.cosY};
                hit = true;
            }
        }
    }
    // Coarse ground-slope check along ray
    if (dirUnit.y < -0.02f)
    {
        for (float t = 1.5f; t < bestT; t += 2.5f)
        {
            const Vec3 p = origin + dirUnit * t;
            const float gy = world_.SampleTerrainHeight(p.x, p.z);
            if (p.y <= gy + 0.04f)
            {
                bestT = t;
                bestN = {0.0f, 1.0f, 0.0f};
                hit = true;
                break;
            }
        }
    }
    outDist = bestT;
    outHitPos = origin + dirUnit * bestT;
    outHitNorm = bestN;
    return hit;
}

void NativeEngine::SpawnImpactSparksAndDust(const Vec3& pos, const Vec3& norm, bool isBlood)
{
    if (isBlood)
    {
        for (int k = 0; k < 6; ++k)
        {
            FxParticle bp{};
            bp.pos = pos;
            bp.vel = norm * RandRange(fxRng_, 0.6f, 2.2f)
                   + Vec3{RandRange(fxRng_, -0.9f, 0.9f), RandRange(fxRng_, -0.2f, 1.1f), RandRange(fxRng_, -0.9f, 0.9f)};
            bp.color = {0.38f, 0.025f, 0.025f};
            bp.alpha = 0.88f;
            bp.size = RandRange(fxRng_, 0.07f, 0.14f);
            bp.grow = 0.35f;
            bp.life = RandRange(fxRng_, 0.24f, 0.44f);
            bp.softness = 1.4f;
            bp.additive = false;
            fxParticles_.push_back(bp);
        }
    }
    else
    {
        // Limestone dust puff + crisp concrete ricochet sparks!
        for (int k = 0; k < 4; ++k)
        {
            FxParticle sp{};
            sp.pos = pos + norm * 0.04f;
            sp.vel = norm * RandRange(fxRng_, 2.2f, 5.4f)
                   + Vec3{RandRange(fxRng_, -1.4f, 1.4f), RandRange(fxRng_, 0.2f, 2.0f), RandRange(fxRng_, -1.4f, 1.4f)};
            sp.color = {1.0f, 0.82f, 0.38f};
            sp.alpha = 0.95f; sp.size = 0.06f; sp.grow = -0.14f; sp.life = 0.14f; sp.softness = 1.9f; sp.additive = true;
            fxParticles_.push_back(sp);
        }
        for (int k = 0; k < 3; ++k)
        {
            FxParticle dp{};
            dp.pos = pos + norm * 0.06f;
            dp.vel = norm * RandRange(fxRng_, 0.5f, 1.5f)
                   + Vec3{RandRange(fxRng_, -0.6f, 0.6f), RandRange(fxRng_, 0.4f, 1.2f), RandRange(fxRng_, -0.6f, 0.6f)};
            dp.color = {0.82f, 0.78f, 0.71f};
            dp.alpha = 0.58f; dp.size = 0.14f; dp.grow = 0.62f; dp.life = 0.55f; dp.softness = 1.2f;
            fxParticles_.push_back(dp);
        }
    }
}

void NativeEngine::BroadcastGunshotPanic(const Vec3& origin, float radiusM)
{
    const float r2 = radiusM * radiusM;
    int alerted = 0;
    for (size_t i = 0; i < npcs_.size(); ++i)
    {
        auto& n = npcs_[i];
        if (n.combatState == AlgerianNpc::CombatState::Dying ||
            n.combatState == AlgerianNpc::CombatState::Dead ||
            n.isPraying)
            continue;
        const bool isPolice = (n.isArmedPolice || n.behavior == NpcBehavior::PoliceDirecting || n.baseBehavior == NpcBehavior::PoliceDirecting);
        if (isPolice) continue;

        const float dx = n.pos.x - origin.x;
        const float dz = n.pos.z - origin.z;
        const float d2 = dx * dx + dz * dz;
        if (d2 > r2) continue;

        n.threatX = origin.x;
        n.threatZ = origin.z;
        n.holdPhoneEar = false;
        n.holdPhoneLow = false;
        n.holdPhoneCam = false;
        n.waveTimer = 0.0f;

        // Seated cafe patrons/musicians drop low ducking in place; outdoor pedestrians split ~38% prone duck / ~62% terrified sprint flee!
        const bool veryClose = (d2 < 14.0f * 14.0f);
        const bool chooseProne = (n.isSeated || n.seatedExact)
                               ? true
                               : (n.prefersProne || (((i * 2654435761u) % 100u) < (veryClose ? 48u : 38u)));
        n.combatState = chooseProne ? AlgerianNpc::CombatState::ProneDuck : AlgerianNpc::CombatState::Fleeing;
        n.panicTimerS = RandRange(fxRng_, 9.5f, 16.5f);
        ++alerted;
    }
    if (alerted > 0 && panicAudioCdS_ <= 0.0f)
    {
        PushAudio(AE_PED_PANIC);
        panicAudioCdS_ = 3.2f;
    }
    traffic_.NotifyGunshotPanic(origin.x, origin.z, radiusM);
}

void NativeEngine::DamageNpc(AlgerianNpc& np, float dmg, const Vec3& hitPos, const Vec3& shotDir, bool isHeadshot)
{
    if (np.combatState == AlgerianNpc::CombatState::Dying ||
        np.combatState == AlgerianNpc::CombatState::Dead)
        return;

    np.hp -= dmg;
    SpawnImpactSparksAndDust(hitPos, shotDir * -1.0f, true);
    hitMarkerTimerS_ = 0.24f;
    if (isHeadshot) headshotMarkerTimerS_ = 0.34f;
    PushAudio(AE_HIT_CONFIRM);

    if (np.hp <= 0.0f)
    {
        np.hp = 0.0f;
        np.combatState = AlgerianNpc::CombatState::Dying;
        np.fall01 = 0.0f;
        np.bloodPool01 = 0.0f;
        np.downedTimerS = 28.0f; // Realistic persistent body on ground for 28s!
        np.vel = {shotDir.x * 1.15f, 0.0f, shotDir.z * 1.15f};
        // Decide natural fall direction relative to character facing (-Z forward)
        const Vec2 fwd{std::sin(np.yawRad), -std::cos(np.yawRad)};
        const float frontDot = fwd.x * shotDir.x + fwd.y * shotDir.z;
        np.fallDirSign = (frontDot < 0.0f) ? 1.0f : -1.0f; // Shot from front -> fall backward onto back!
        killMarkerTimerS_ = 0.42f;
        ++totalKills_;
        PushAudio(AE_KILL_CONFIRM);

        if (np.isCriminal)
        {
            dinarScore_ += 450;
            ++saveDirtyCounter_;
        }
        else
        {
            if (!np.cashDropped)
            {
                np.cashDropped = true;
                dinarScore_ += isHeadshot ? 120 : 75;
            }
            if (wantedStars_ < 5)
                wantedStars_ = std::min(5, wantedStars_ + (np.isArmedPolice ? 2 : 1));
            wantedDecayTimer_ = 38.0f;
        }
    }
    else
    {
        // Wounded stagger recoil clutching torso, then sprint flee (or stay alert if armed police)
        if (!np.isArmedPolice)
        {
            np.combatState = AlgerianNpc::CombatState::WoundedStagger;
            np.staggerTimerS = 0.55f;
            np.panicTimerS = 14.0f;
            np.threatX = hitPos.x - shotDir.x * 6.0f;
            np.threatZ = hitPos.z - shotDir.z * 6.0f;
        }
        else if (wantedStars_ < 5)
        {
            wantedStars_ = std::min(5, wantedStars_ + 1);
            wantedDecayTimer_ = 36.0f;
        }
    }
}

void NativeEngine::ResolveVehicleToVehicleAndHero()
{
    auto pushPair = [](Vec3& pA, Vec3& vA, float rA, bool movableA,
                       Vec3& pB, Vec3& vB, float rB, bool movableB) -> float
    {
        const float dx = pB.x - pA.x;
        const float dz = pB.z - pA.z;
        const float minD = rA + rB;
        const float d2 = dx * dx + dz * dz;
        if (d2 >= minD * minD || d2 < 1e-6f) return 0.0f;
        const float d = std::sqrt(d2);
        const float nx = dx / d, nz = dz / d;
        const float pen = (minD - d) + 0.003f;
        if (movableA && movableB)
        {
            pA.x -= nx * pen * 0.5f; pA.z -= nz * pen * 0.5f;
            pB.x += nx * pen * 0.5f; pB.z += nz * pen * 0.5f;
        }
        else if (movableA)
        {
            pA.x -= nx * pen; pA.z -= nz * pen;
        }
        else if (movableB)
        {
            pB.x += nx * pen; pB.z += nz * pen;
        }
        const float rvx = vB.x - vA.x, rvz = vB.z - vA.z;
        const float relN = rvx * nx + rvz * nz;
        if (relN < 0.0f)
        {
            const float imp = -relN;
            if (movableA && movableB)
            {
                vA.x += nx * relN * 0.58f; vA.z += nz * relN * 0.58f;
                vB.x -= nx * relN * 0.58f; vB.z -= nz * relN * 0.58f;
            }
            else if (movableA)
            {
                vA.x += nx * relN * 1.10f; vA.z += nz * relN * 1.10f;
            }
            else if (movableB)
            {
                vB.x -= nx * relN * 1.10f; vB.z -= nz * relN * 1.10f;
            }
            return imp;
        }
        return 0.0f;
    };

    Core::TwoWheelerSim& tms = *ActiveTwoWheeler();
    // Every visible two-wheeler (TMAX + hyperbikes) vs all 7 non-hidden parked/driven cars
    for (size_t twI = 0; twI < (1 + bikes_.size()); ++twI)
    {
        Core::TwoWheelerSim* tw = (twI == 0) ? static_cast<Core::TwoWheelerSim*>(&tmax_)
                                             : static_cast<Core::TwoWheelerSim*>(&bikes_[twI - 1]);
        const int twIdx = (twI == 0) ? 0 : (kSportBikeIdxBase + static_cast<int>(twI - 1));
        const bool twHidden = (twI == 0) ? tmaxHidden_ : bikeHidden_[twI - 1];
        if (twHidden && activeVehicleIdx_ != twIdx) continue;
        for (size_t i = 0; i < cars_.size(); ++i)
        {
            if (carHidden_[i] && activeVehicleIdx_ != static_cast<int>(i + 1)) continue;
            auto& cms = cars_[i].MutableState();
            const float imp = pushPair(tw->GetPosition(), tw->GetVelocity(), 0.90f, activeVehicleIdx_ == twIdx,
                                       cms.position, cms.velocity, 1.58f, activeVehicleIdx_ == static_cast<int>(i + 1));
            if (imp > 4.2f)
            {
                SpawnImpactSparks((tw->GetPosition() + cms.position) * 0.5f, 8);
                PushAudio(AE_CRASH);
                camShake_ = std::min(0.45f, imp * 0.03f);
            }
        }
    }
    // Car vs Car solid bumper bumps (skip hidden swapped cars!)
    for (size_t i = 0; i < cars_.size(); ++i)
    {
        if (carHidden_[i] && activeVehicleIdx_ != static_cast<int>(i + 1)) continue;
        for (size_t j = i + 1; j < cars_.size(); ++j)
        {
            if (carHidden_[j] && activeVehicleIdx_ != static_cast<int>(j + 1)) continue;
            auto& a = cars_[i].MutableState();
            auto& b = cars_[j].MutableState();
            const float imp = pushPair(a.position, a.velocity, 1.60f, activeVehicleIdx_ == static_cast<int>(i + 1),
                                       b.position, b.velocity, 1.60f, activeVehicleIdx_ == static_cast<int>(j + 1));
            if (imp > 4.0f)
            {
                ++collisionAccum_;
                SpawnImpactSparks((a.position + b.position) * 0.5f, 10);
                PushAudio(AE_CRASH);
                camShake_ = std::min(0.48f, imp * 0.03f);
            }
        }
    }
    // Solid player active vehicle vs AI traffic car collision (prevents phasing, bumps traffic cleanly!)
    {
        auto& trAgents = traffic_.MutableAgents();
        for (size_t ti = 0; ti < trAgents.size(); ++ti)
        {
            auto& ag = trAgents[ti];
            Vec3 av{std::sin(ag.yawRad) * ag.speedMs, 0.0f, -std::cos(ag.yawRad) * ag.speedMs};
            if (IsTwoWheelerIndex(activeVehicleIdx_))
            {
                const float imp = pushPair(tms.GetPosition(), tms.GetVelocity(), 0.92f, true, ag.position, av, 1.72f, false);
                if (imp > 0.25f) { ++collisionAccum_; traffic_.NotifyBump(static_cast<int>(ti)); }
                if (imp > 4.0f) { SpawnImpactSparks((tms.GetPosition() + ag.position) * 0.5f, 8); PushAudio(AE_CRASH); camShake_ = std::min(0.42f, imp * 0.03f); }
            }
            else if (IsCarIndex(activeVehicleIdx_))
            {
                auto& cms = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].MutableState();
                const float imp = pushPair(cms.position, cms.velocity, 1.65f, true, ag.position, av, 1.72f, false);
                if (imp > 0.25f) { ++collisionAccum_; traffic_.NotifyBump(static_cast<int>(ti)); }
                if (imp > 3.8f) { SpawnImpactSparks((cms.position + ag.position) * 0.5f, 10); PushAudio(AE_CRASH); camShake_ = std::min(0.46f, imp * 0.03f); }
            }
        }
        // Hard Mosque & Grand Café Sanctuary Vehicle-Exclusion Guard (ZERO vehicle EVER enters a mosque or café!)
        EnforceVehicleSanctuaryExclusion(tms.GetPosition(), tms.GetVelocity(), 1.15f);
        for (auto& bike : bikes_)
        {
            EnforceVehicleSanctuaryExclusion(bike.GetPosition(), bike.GetVelocity(), 1.05f);
        }
        for (auto& c : cars_)
        {
            auto& cs = c.MutableState();
            EnforceVehicleSanctuaryExclusion(cs.position, cs.velocity, 2.20f);
        }
    }
    // On-foot Hero vs non-hidden two-wheelers & cars (never clip through visible vehicles, never bump hidden swapped cars!)
    if (activeVehicleIdx_ == -1)
    {
        auto& hms = hero_.MutableState();
        Vec3 dummyV{0, 0, 0};
        if (!tmaxHidden_ && pushPair(hms.position, hms.velocity, 0.44f, true, tms.GetPosition(), dummyV, 0.82f, false) > 0.1f) ++collisionAccum_;
        for (size_t bi = 0; bi < bikes_.size(); ++bi)
        {
            if (bikeHidden_[bi]) continue;
            if (pushPair(hms.position, hms.velocity, 0.44f, true, bikes_[bi].GetPosition(), dummyV, 0.72f, false) > 0.1f) ++collisionAccum_;
        }
        for (size_t ci = 0; ci < cars_.size(); ++ci)
        {
            if (carHidden_[ci]) continue;
            auto& c = cars_[ci];
            auto& cs = c.MutableState();
            if (pushPair(hms.position, hms.velocity, 0.44f, true, cs.position, dummyV, 1.52f, false) > 0.1f) ++collisionAccum_;
        }
        // Also gently push against AI traffic cars
        for (size_t ti = 0; ti < traffic_.GetAgents().size(); ++ti)
        {
            Vec3 ap = traffic_.GetAgents()[ti].position;
            if (pushPair(hms.position, hms.velocity, 0.44f, true, ap, dummyV, 1.60f, false) > 0.1f)
            {
                ++collisionAccum_;
                traffic_.NotifyBump(static_cast<int>(ti), 0.7f);
            }
        }
    }
}

bool NativeEngine::IsPointOnRoadAsphalt(float x, float z, float extraMarginM) const
{
    for (const auto& r : world_.GetRoads())
    {
        const size_t n = r.waypoints.size();
        if (n < 2) continue;
        const size_t segs = r.closedLoop ? n : (n - 1);
        for (size_t i = 0; i < segs; ++i)
        {
            const auto& a = r.waypoints[i];
            const auto& b = r.waypoints[(i + 1) % n];
            const float dx = b.pos.x - a.pos.x;
            const float dz = b.pos.z - a.pos.z;
            const float l2 = dx * dx + dz * dz;
            const float t = (l2 > 1e-5f) ? Clamp(((x - a.pos.x) * dx + (z - a.pos.z) * dz) / l2, 0.0f, 1.0f) : 0.0f;
            const float d = std::hypot(x - (a.pos.x + dx * t), z - (a.pos.z + dz * t));
            if (d < std::max(a.halfWidthM, b.halfWidthM) + extraMarginM) return true;
        }
    }
    return false;
}

bool NativeEngine::IsPointInsideAnyMosque(float x, float z, float marginM) const
{
    for (const auto& mz : mosqueZones_)
    {
        const float dx = x - mz.cx;
        const float dz = z - mz.cz;
        const float lx =  dx * mz.cosY + dz * mz.sinY;
        const float lz = -dx * mz.sinY + dz * mz.cosY;
        const float hx = (mz.isKetchaoua ? 13.5f : 11.4f) + marginM;
        const float zMin = (mz.isKetchaoua ? -14.5f : -10.5f) - marginM;
        const float zMax = (mz.isKetchaoua ?  21.5f :  11.8f) + marginM;
        if (std::abs(lx) <= hx && lz >= zMin && lz <= zMax) return true;
    }
    return false;
}

bool NativeEngine::IsPointInsideGrandCafe(float x, float z, float marginM) const
{
    return std::abs(x - grandCafePos_.x) <= (11.4f + marginM) &&
           std::abs(z - grandCafePos_.z) <= (8.5f + marginM);
}

bool NativeEngine::IsPointInsidePolyclinic(float x, float z, float marginM) const
{
    // Polyclinic is NOT a mosque — clinic sanctuary logic only (outInsideMosque flag untouched)
    return std::abs(x - polyclinicPos_.x) <= (3.55f + marginM) &&
           std::abs(z - polyclinicPos_.z) <= (2.55f + marginM);
}

void NativeEngine::EnforceVehicleSanctuaryExclusion(Vec3& pos, Vec3& vel, float vehRadiusM) const
{
    // Push any player car/TMAX strictly outside EVERY mosque sanctuary & stairs!
    for (const auto& mz : mosqueZones_)
    {
        const float exclR = (mz.isKetchaoua ? 17.5f : 13.8f) + vehRadiusM;
        const float dx = pos.x - mz.cx;
        const float dz = pos.z - mz.cz;
        const float d = std::hypot(dx, dz);
        if (d < exclR)
        {
            const float nx = (d > 1e-4f) ? (dx / d) : 0.0f;
            const float nz = (d > 1e-4f) ? (dz / d) : 1.0f;
            pos.x = mz.cx + nx * (exclR + 0.15f);
            pos.z = mz.cz + nz * (exclR + 0.15f);
            const float vn = vel.x * nx + vel.z * nz;
            if (vn < 0.0f) { vel.x -= nx * vn * 1.25f; vel.z -= nz * vn * 1.25f; }
        }
    }
    // Keep vehicles outside Grand Walkable Chaabi Café interior too!
    const float cdx = pos.x - grandCafePos_.x;
    const float cdz = pos.z - grandCafePos_.z;
    const float hx = 11.6f + vehRadiusM;
    const float hz = 8.8f + vehRadiusM;
    if (std::abs(cdx) < hx && std::abs(cdz) < hz)
    {
        const float px = hx - std::abs(cdx);
        const float pz = hz - std::abs(cdz);
        if (px < pz)
        {
            const float s = (cdx >= 0.0f) ? 1.0f : -1.0f;
            pos.x = grandCafePos_.x + s * (hx + 0.1f);
            if (vel.x * s < 0.0f) vel.x *= -0.2f;
        }
        else
        {
            const float s = (cdz >= 0.0f) ? 1.0f : -1.0f;
            pos.z = grandCafePos_.z + s * (hz + 0.1f);
            if (vel.z * s < 0.0f) vel.z *= -0.2f;
        }
    }
    // v20.2.0: Keep vehicles outside the Polyclinique Municipale BEK too!
    {
        const float pdx = pos.x - polyclinicPos_.x;
        const float pdz = pos.z - polyclinicPos_.z;
        const float hx = 3.6f + vehRadiusM;
        const float hz = 2.6f + vehRadiusM;
        if (std::abs(pdx) < hx && std::abs(pdz) < hz)
        {
            const float px = hx - std::abs(pdx);
            const float pz = hz - std::abs(pdz);
            if (px < pz)
            {
                const float sg = (pdx >= 0.0f) ? 1.0f : -1.0f;
                pos.x = polyclinicPos_.x + sg * (hx + 0.1f);
                if (vel.x * sg < 0.0f) vel.x *= -0.2f;
            }
            else
            {
                const float sg = (pdz >= 0.0f) ? 1.0f : -1.0f;
                pos.z = polyclinicPos_.z + sg * (hz + 0.1f);
                if (vel.z * sg < 0.0f) vel.z *= -0.2f;
            }
        }
    }
}

bool NativeEngine::IsPointClearForNpc(float x, float z, float radiusM, bool allowRoad, int ignoreNpcIdx) const
{
    if (z < -330.0f || z > 605.0f || x < -640.0f || x > 728.0f) return false;
    if (world_.SampleTerrainHeight(x, z) < 1.2f) return false;
    if (IsPointInsidePolyclinic(x, z, radiusM + 0.5f)) return false;
    // Keep strictly outside Maqam Echahid raised monument deck (r < 42.5m)
    if (std::hypot(x, z) < 42.5f) return false;
    if (!allowRoad && IsPointOnRoadAsphalt(x, z, 0.85f)) return false;
    if (IsPointInsideAnyMosque(x, z, radiusM + 0.5f)) return false;
    if (IsPointInsideGrandCafe(x, z, radiusM + 0.5f)) return false;

    // Check every solid OBB collider (all buildings, walls, DGSN HQ, parked cruisers, cafe tables, lime trees!)
    for (const auto& ob : colliders_)
    {
        const float dx = x - ob.cx;
        const float dz = z - ob.cz;
        const float lx =  dx * ob.cosY + dz * ob.sinY;
        const float lz = -dx * ob.sinY + dz * ob.cosY;
        if (std::abs(lx) < ob.hx + radiusM && std::abs(lz) < ob.hz + radiusM) return false;
    }
    // Check player parked two-wheelers (TMAX + hyperbikes) & cars
    {
        const auto& tp = tmax_.GetState().position;
        if (std::hypot(x - tp.x, z - tp.z) < 1.85f + radiusM) return false;
        for (const auto& bike : bikes_)
        {
            const auto& bp = bike.GetState().position;
            if (std::hypot(x - bp.x, z - bp.z) < 1.45f + radiusM) return false;
        }
        for (const auto& c : cars_)
        {
            const auto& cp = c.GetState().position;
            if (std::hypot(x - cp.x, z - cp.z) < 2.65f + radiusM) return false;
        }
    }
    // Check palm trunks
    for (const auto& pm : palms_)
    {
        if (std::hypot(x - pm.pos.x, z - pm.pos.z) < 0.95f + radiusM) return false;
    }
    // Avoid overlapping neighboring NPCs
    for (size_t i = 0; i < npcs_.size(); ++i)
    {
        if (static_cast<int>(i) == ignoreNpcIdx) continue;
        const float dx = x - npcs_[i].pos.x;
        const float dz = z - npcs_[i].pos.z;
        if (dx * dx + dz * dz < 1.45f * 1.45f) return false;
    }
    return true;
}

bool NativeEngine::PickFreeSidewalkGoal(float originX, float originZ, float minR, float maxR,
                                        float& outX, float& outZ, Core::DeterministicRng& rng) const
{
    for (int tries = 0; tries < 28; ++tries)
    {
        const float a = rng.Range(0.0f, Core::kTwoPi);
        const float r = rng.Range(minR, maxR);
        const float tx = originX + std::cos(a) * r;
        const float tz = originZ + std::sin(a) * r;
        if (IsPointClearForNpc(tx, tz, 0.72f, false, -1))
        {
            outX = tx;
            outZ = tz;
            return true;
        }
    }
    return false;
}

void NativeEngine::BuildDzairStreetDetails()
{
    communeSigns_.clear();
    stopSigns_.clear();
    limeTrees_.clear();

    // 1. Continuous beveled red-and-white Algerian curbstones + tiled concrete sidewalks + overhead cables!
    AssetForge::SceneModel curbModel, swModel, wireModel;
    curbModel.name = "AlgiersRedWhiteCurbs";
    swModel.name   = "AlgiersTiledSidewalks";
    wireModel.name = "AlgiersOverheadWires";
    AssetForge::MeshBuilder cb(curbModel);
    AssetForge::MeshBuilder sb(swModel);
    AssetForge::MeshBuilder wb(wireModel);

    // Desaturated weathered Dzair terracotta red & chalk white paint matching IMG_2728–2730!
    const int matCurbRed   = curbModel.AddMaterial({"Curb_AlgiersRed",   ColorRGBA::FromSRGB8(182, 72, 54),  0.0f, 0.86f});
    const int matCurbWhite = curbModel.AddMaterial({"Curb_AlgiersWhite", ColorRGBA::FromSRGB8(214, 206, 194), 0.0f, 0.88f});
    const int matTile      = swModel.AddMaterial(  {"Dz_SidewalkTile",   ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.84f});
    const int matWire      = wireModel.AddMaterial({"Algiers_Cable",     ColorRGBA::FromSRGB8(34, 34, 38),    0.2f, 0.75f});

    const auto& roads = world_.GetRoads();
    for (size_t ri = 0; ri < roads.size(); ++ri)
    {
        const auto& r = roads[ri];
        const size_t n = r.waypoints.size();
        const size_t segs = r.closedLoop ? n : (n > 0 ? n - 1 : 0);
        for (size_t si = 0; si < segs; ++si)
        {
            const auto& wa = r.waypoints[si];
            const auto& wbP = r.waypoints[(si + 1) % n];
            const float dx = wbP.pos.x - wa.pos.x;
            const float dz = wbP.pos.z - wa.pos.z;
            const float len = std::hypot(dx, dz);
            if (len < 6.0f) continue;
            const float dirX = dx / len, dirZ = dz / len;
            const float rgtX = -dirZ, rgtZ = dirX;
            const float yaw = std::atan2(dirX, -dirZ);
            const float hw = 0.5f * (wa.halfWidthM + wbP.pos.y * 0.0f + wbP.halfWidthM);

            // Alternating 2.6m red & white concrete curbstones embedded cleanly flush on both shoulders
            const float blockLen = 2.6f;
            const int cnt = std::max(1, static_cast<int>(len / blockLen));
            const float actualLen = len / static_cast<float>(cnt);
            for (int k = 0; k < cnt; ++k)
            {
                const float t = (static_cast<float>(k) + 0.5f) / static_cast<float>(cnt);
                const float mx = wa.pos.x + dx * t;
                const float mz = wa.pos.z + dz * t;
                // Skip road-crossing overlaps near signaled intersections
                if (t < 0.09f || t > 0.91f) continue;
                const int matC = ((k + static_cast<int>(si)) % 2 == 0) ? matCurbRed : matCurbWhite;
                for (int side = -1; side <= 1; side += 2)
                {
                    const float cx = mx + rgtX * side * (hw + 0.16f);
                    const float cz = mz + rgtZ * side * (hw + 0.16f);
                    const float cy = world_.SampleTerrainHeight(cx, cz);
                    if (cy < 0.8f) continue;
                    cb.AddBox(matC, {cx, cy + 0.04f, cz}, {0.30f, 0.28f, actualLen * 0.96f}, -yaw);
                    // v18.0.0: Subtle beveled top cap edge on Algerian curbstones for crisp sunlight catch!
                    cb.AddBox(matC, {cx + rgtX * side * 0.02f, cy + 0.185f, cz + rgtZ * side * 0.02f},
                              {0.25f, 0.03f, actualLen * 0.95f}, -yaw);
                }
                // Tile sidewalk strips (every 2 blocks = ~5.2m for low draw overhead!)
                if (k % 2 == 0)
                {
                    for (int side = -1; side <= 1; side += 2)
                    {
                        const float sx = mx + rgtX * side * (hw + 1.65f);
                        const float sz = mz + rgtZ * side * (hw + 1.65f);
                        const float sy = world_.SampleTerrainHeight(sx, sz);
                        if (sy < 0.8f) continue;
                        sb.AddBox(matTile, {sx, sy + 0.01f, sz}, {2.75f, 0.22f, actualLen * 1.98f}, -yaw);
                    }
                }
            }

            // v13.0.0: Authentic sagging multi-strand Algerian Sonelgaz overhead black electrical wires (matching IMG_2729!)
            if (len > 15.0f && ri < 10)
            {
                const float mx = wa.pos.x + dx * 0.5f;
                const float mz = wa.pos.z + dz * 0.5f;
                const float lx = mx - rgtX * (hw + 2.35f), lz = mz - rgtZ * (hw + 2.35f);
                const float rx = mx + rgtX * (hw + 2.35f), rz = mz + rgtZ * (hw + 2.35f);
                const float gyL = world_.SampleTerrainHeight(lx, lz);
                const float gyR = world_.SampleTerrainHeight(rx, rz);
                if (gyL > 1.0f && gyR > 1.0f)
                {
                    // Twin slender dark utility poles supporting cross-arm cables on major crossings
                    if (si % 2 == 0)
                    {
                        wb.AddCylinderY(matWire, {lx, gyL, lz}, 0.09f, 0.065f, 7.65f, 5);
                        wb.AddCylinderY(matWire, {rx, gyR, rz}, 0.09f, 0.065f, 7.80f, 5);
                        wb.AddBox(matWire, {lx, gyL + 7.45f, lz}, {0.10f, 0.10f, 1.35f}, -yaw);
                        wb.AddBox(matWire, {rx, gyR + 7.60f, rz}, {0.10f, 0.10f, 1.35f}, -yaw);
                    }
                    // 3 parallel sagging catenary cross-street cables (4-segment smooth curve!)
                    for (int wi = -1; wi <= 1; ++wi)
                    {
                        const float along = wi * 0.52f;
                        const float sag   = 0.58f + std::abs(wi) * 0.18f + (si % 3) * 0.08f;
                        const Vec3 p0{lx + dirX * along, gyL + 7.38f + wi * 0.09f, lz + dirZ * along};
                        const Vec3 p4{rx - dirX * along * 0.5f, gyR + 7.52f + wi * 0.06f, rz - dirZ * along * 0.5f};
                        const Vec3 p1 = p0 * 0.75f + p4 * 0.25f - Vec3{0, sag * 0.72f, 0};
                        const Vec3 p2 = p0 * 0.50f + p4 * 0.50f - Vec3{0, sag,         0};
                        const Vec3 p3 = p0 * 0.25f + p4 * 0.75f - Vec3{0, sag * 0.72f, 0};
                        wb.AddCylinderBetween(matWire, p0, p1, 0.024f, 0.024f, 4);
                        wb.AddCylinderBetween(matWire, p1, p2, 0.024f, 0.024f, 4);
                        wb.AddCylinderBetween(matWire, p2, p3, 0.024f, 0.024f, 4);
                        wb.AddCylinderBetween(matWire, p3, p4, 0.024f, 0.024f, 4);
                    }
                    // Longitudinal sagging street cable running along each sidewalk pole-to-pole!
                    // v17.0.0: Overhead sagging street wires completely removed (no floating wires in the sky!)
                    (void)wb;
                    (void)matWire;
                }
            }
        }
    }
    meshCurbs_         = UploadSceneModel(curbModel);
    meshSidewalks_     = UploadSceneModel(swModel);
    meshOverheadWires_.Destroy(); // v17.0.0: Zero floating sky wires!

    // 2. Iconic Bilingual Municipal Welcome Signs (بلدية الجزائر الوسطى ترحب بكم — matching IMG_2729!)
    const struct { float x, z, yawDeg; } cSigns[] = {
        {  14.5f,   76.5f,  180.0f }, // Riadh El Feth grand southern boulevard entry (visible near spawn!)
        { -16.0f,  -76.5f,    0.0f }, // El Madania cliffside overlook entry
        { -98.0f, -198.0f,   24.0f }, // Belouizdad / Belcourt commercial avenue
        {-152.0f, -210.0f,    0.0f }, // Lower Casbah / Ketchaoua approach
        {-205.0f,   44.0f,   65.0f }, // Rue Didouche Mourad / Place Audin
        {-292.0f, -182.0f,  155.0f }, // Bab El Oued coastal boulevard
        {  14.0f,  296.0f,  180.0f }, // Hydra — El Biar southern rocade
        { 182.0f, -290.0f,  -20.0f }, // Port d'Alger — Promenade des Sablettes
        { 226.0f, -198.0f,  180.0f }, // Djamaa el Djazair grand boulevard welcome sign!
        {  42.0f,   32.0f,  -95.0f }, // DGSN 1548 / El Madania square entry
        { 125.0f,   95.0f,  -45.0f }, // El Hamma / Belouizdad avenue entry
        {-128.0f,  135.0f,   40.0f }, // Boulevard du Télemly entry
    };
    for (const auto& cs : cSigns)
    {
        if (IsPointOnRoadAsphalt(cs.x, cs.z, 1.2f)) continue;
        const float y = world_.SampleTerrainHeight(cs.x, cs.z) - 0.05f;
        const float yr = DegToRad(cs.yawDeg);
        communeSigns_.push_back({{cs.x, y, cs.z}, yr, 1.0f});
        AddBarrierObb(cs.x, cs.z, -yr, 1.45f, 0.26f);
    }

    // 3. Octagonal Bilingual Algerian STOP Signs (قف / STOP — matching IMG_2730!) near signaled intersections
    for (size_t ii = 0; ii < traffic_.GetIntersections().size(); ++ii)
    {
        const auto& inter = traffic_.GetIntersections()[ii];
        const float sx = inter.position.x + ((ii % 2 == 0) ? 8.2f : -8.2f);
        const float sz = inter.position.z + ((ii % 3 == 0) ? 8.2f : -8.2f);
        if (IsPointOnRoadAsphalt(sx, sz, 0.6f) || IsPointInsideAnyMosque(sx, sz, 2.0f)) continue;
        const float sy = world_.SampleTerrainHeight(sx, sz) - 0.04f;
        const float yr = (ii % 2 == 0) ? 0.0f : Core::kPi;
        stopSigns_.push_back({{sx, sy, sz}, yr, 1.0f});
        AddBarrierObb(sx, sz, 0.0f, 0.20f, 0.20f);
    }
    // Signature visible STOP sign right at south-east plaza edge matching reference composition!
    {
        const float sx = 22.0f, sz = 75.5f;
        if (!IsPointOnRoadAsphalt(sx, sz, 0.5f))
        {
            stopSigns_.push_back({{sx, world_.SampleTerrainHeight(sx, sz) - 0.04f, sz}, 0.0f, 1.05f});
            AddBarrierObb(sx, sz, 0.0f, 0.22f, 0.22f);
        }
    }

    // 4. Whitewashed-Trunk Mediterranean Street Trees (IMG_2728 & IMG_2730!) along wide sunlit sidewalks
    for (size_t ri = 0; ri < roads.size(); ++ri)
    {
        const auto& r = roads[ri];
        const size_t n = r.waypoints.size();
        const size_t segs = r.closedLoop ? n : (n > 0 ? n - 1 : 0);
        for (size_t si = 0; si < segs; si += 2)
        {
            const auto& wa = r.waypoints[si];
            const auto& wbP = r.waypoints[(si + 1) % n];
            const float dx = wbP.pos.x - wa.pos.x;
            const float dz = wbP.pos.z - wa.pos.z;
            const float len = std::hypot(dx, dz);
            if (len < 16.0f) continue;
            const float rgtX = -dz / len, rgtZ = dx / len;
            const float side = ((si + ri) % 2 == 0) ? 1.0f : -1.0f;
            const float off = std::max(wa.halfWidthM, wbP.halfWidthM) + 2.85f;
            const float tx = (wa.pos.x + wbP.pos.x) * 0.5f + rgtX * side * off;
            const float tz = (wa.pos.z + wbP.pos.z) * 0.5f + rgtZ * side * off;
            if (std::hypot(tx, tz) < 46.0f) continue;
            if (IsPointOnRoadAsphalt(tx, tz, 1.6f)) continue;
            if (IsPointInsideAnyMosque(tx, tz, 3.5f) || IsPointInsideGrandCafe(tx, tz, 4.0f)) continue;
            bool clearB = true;
            for (const auto& bp : world_.GetBuildings())
            {
                if (std::hypot(tx - bp.position.x, tz - bp.position.z) < 0.5f * std::max(bp.sizeM.x, bp.sizeM.z) + 3.2f)
                { clearB = false; break; }
            }
            if (!clearB) continue;
            const float ty = world_.SampleTerrainHeight(tx, tz) - 0.06f;
            if (ty < 1.2f) continue;
            const float sc = 0.90f + static_cast<float>((ri * 7 + si * 3) % 5) * 0.09f;
            limeTrees_.push_back({{tx, ty, tz}, static_cast<float>(si) * 1.13f, sc});
            AddBarrierObb(tx, tz, 0.0f, 0.52f, 0.52f); // Solid trunk collider so bots walk AROUND trees!
        }
    }

    // 5. Build 2D Sidewalk Navigation Grid for fast A* pedestrian pathing
    navGrid_.Build([&](float wx, float wz) -> uint8_t {
        if (wz < -330.0f || world_.SampleTerrainHeight(wx, wz) < 1.2f) return 0;
        if (std::hypot(wx, wz) < 41.0f) return 0;
        if (IsPointInsideAnyMosque(wx, wz, 0.5f) || IsPointInsideGrandCafe(wx, wz, 0.5f)) return 0;
        for (const auto& ob : colliders_)
        {
            const float dx = wx - ob.cx, dz = wz - ob.cz;
            const float lx =  dx * ob.cosY + dz * ob.sinY;
            const float lz = -dx * ob.sinY + dz * ob.cosY;
            if (std::abs(lx) < ob.hx + 0.5f && std::abs(lz) < ob.hz + 0.5f) return 0;
        }
        return IsPointOnRoadAsphalt(wx, wz, 0.3f) ? 6 : 1;
    });
}

int NativeEngine::GetNpcInsideSolidCount() const noexcept
{
    int count = 0;
    for (const auto& n : npcs_)
    {
        if (n.isPraying || n.seatedExact || n.isCafeWaiter || n.isStageMusician) continue;
        bool inside = false;
        for (const auto& ob : colliders_)
        {
            const float dx = n.pos.x - ob.cx;
            const float dz = n.pos.z - ob.cz;
            const float lx =  dx * ob.cosY + dz * ob.sinY;
            const float lz = -dx * ob.sinY + dz * ob.cosY;
            if (std::abs(lx) < ob.hx - 0.08f && std::abs(lz) < ob.hz - 0.08f)
            {
                inside = true;
                break;
            }
        }
        if (inside) ++count;
    }
    return count;
}

int NativeEngine::GetMovedNpcCount(float minDistM) const noexcept
{
    int count = 0;
    for (const auto& n : npcs_)
    {
        if (n.totalDistMovedM >= minDistM) ++count;
    }
    return count;
}

int NativeEngine::GetTrafficInMosqueOrCafeCount() const noexcept
{
    int count = 0;
    for (const auto& ag : traffic_.GetAgents())
    {
        if (IsPointInsideAnyMosque(ag.position.x, ag.position.z, 0.5f) ||
            IsPointInsideGrandCafe(ag.position.x, ag.position.z, 0.5f))
        {
            ++count;
        }
    }
    return count;
}

void NativeEngine::SpawnImpactSparks(const Vec3& pos, int count)
{
    for (int k = 0; k < count && fxParticles_.size() < 155; ++k)
    {
        FxParticle sp;
        sp.pos = pos + Vec3{0, 0.55f, 0};
        sp.vel = {RandRange(fxRng_, -4.2f, 4.2f), RandRange(fxRng_, 1.5f, 4.6f), RandRange(fxRng_, -4.2f, 4.2f)};
        sp.color = {1.0f, RandRange(fxRng_, 0.55f, 0.88f), 0.16f};
        sp.alpha = 1.0f; sp.size = 0.065f; sp.grow = -0.14f;
        sp.life = RandRange(fxRng_, 0.18f, 0.36f); sp.softness = 2.0f; sp.additive = true;
        fxParticles_.push_back(sp);
    }
}

void NativeEngine::Resize(int width, int height)
{
    viewW_ = std::max(width, 1);
    viewH_ = std::max(height, 1);
#if defined(ELBAHDJA_METAL)
    if (metalDevice_)
        ElBahdja::Render::MetalRendererSetDrawableSize(
            *static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get()),
            static_cast<std::uint32_t>(viewW_), static_cast<std::uint32_t>(viewH_));
    metalDepthW_ = 0; // force depth recreate at new size
    metalDepthH_ = 0;
#endif
}

void NativeEngine::SetQuality(int /*qualityLevel (ignored: single FATAKA mode)*/)
{
    // v20.0.0 FATAKA-OVERHAUL: lower tiers deleted permanently — every device gets the full path.
    quality_ = GraphicsQuality::Ultra4K;
    const auto& prof = GfxConfig::kFatakaProfile;
    drawDistanceM_ = prof.drawDistanceM;
    activeAniso_ = std::min(maxAniso_, prof.anisoCap);
    maxNpcDraw_ = 34;      // Full GPU-skinned crowd — never decimated by device tier
    maxTrafficDraw_ = 36;  // v20.0.0: full Algiers traffic density (matches 36 spawned agents)
    if (glReady_)
    {
        if (prof.shadowCascadeSize != shadowSize_ || prof.cascadeCount != shadowCascades_)
            BuildShadowFBO(prof.shadowCascadeSize, prof.cascadeCount);
        ApplyTextureFilterQuality();
    }
}

void NativeEngine::SetCustomWaypoint(float x, float z, bool enabled)
{
    if (!std::isfinite(x) || !std::isfinite(z)) return;
    std::lock_guard<std::mutex> lock(inputMtx_);
    customWaypointXZ_ = {Clamp(x, -520.0f, 680.0f), Clamp(z, -430.0f, 520.0f)};
    customWaypointEnabled_ = enabled;
}

void NativeEngine::SetTimeOfDay(int preset)
{
    (void)preset;
    // ALGER HOMTI V1 art direction: gameplay remains clear, sunny daytime.
    if (timePreset_ != TimeOfDayPreset::Midday)
    {
        timePreset_ = TimeOfDayPreset::Midday;
        farCascadeValid_ = false;
    }
}

void NativeEngine::SetGraphicsSetting(int key, float value)
{
    // DZAIR-SHIELD v14.0.0: Reject NaN/Inf JNI parameter injection immediately!
    if (!std::isfinite(value))
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        shield_.RaiseThreat(Shield::FLAG_FORGED_JNI_CALL, 22, "JNI_NAN", "Non-finite setting value blocked");
        return;
    }
    double nowRawS = 0.0, nowBootS = 0.0;
    Shield::NativeRuntimeScanner::ReadMonotonicClocks(nowRawS, nowBootS);
    switch (key)
    {
        case SET_QUALITY:
            SetQuality(static_cast<int>(std::round(value)));
            break;
        case SET_DRAW_DIST:
            drawDistanceM_ = Clamp(value, 85.0f, 440.0f);
            break;
        case SET_SHADOW_SIZE:
        {
            const int sz = static_cast<int>(std::round(value));
            if (sz <= 0)
            {
                if (shadowDepthTex_) glDeleteTextures(1, &shadowDepthTex_);
                if (shadowFbo_) glDeleteFramebuffers(1, &shadowFbo_);
                shadowFbo_ = shadowDepthTex_ = 0;
                shadowSize_ = 0;
                shadowCascades_ = 0;
                farCascadeValid_ = false;
            }
            else if (glReady_)
            {
                // v16.0.0: Always allow crisp 2048 HD (and 3072/4096 UHD on capable GPUs, clamped to GL_MAX_TEXTURE_SIZE!)
                const int clamped = (sz < 1280) ? 1024 : (sz < 2560) ? 2048 : (sz < 3584) ? 3072 : 4096;
                const int casc = (clamped >= 3072) ? 1 : 2; // Single FATAKA mode: 4096 MAX still drops cascade-1
                if (clamped != shadowSize_ || casc != shadowCascades_) BuildShadowFBO(clamped, casc);
            }
            break;
        }
        case SET_FOV_DEG:
            userFovDeg_ = Clamp(value, 48.0f, 76.0f);
            break;
        case SET_CAM_SENS:
            camSensitivity_ = Clamp(value, 0.35f, 2.4f);
            break;
        case SET_EXPOSURE:
            userExposureMul_ = Clamp(value, 0.65f, 1.45f);
            break;
        case SET_VIBRANCE:
            userVibranceMul_ = Clamp(value, 0.75f, 1.55f);
            break;
        case SET_TIME_PRESET:
            SetTimeOfDay(static_cast<int>(std::round(value)));
            break;
        case SET_WEATHER:
            (void)value;
            weatherMode_ = 0;
            break;
        case SET_TRAFFIC_DENSITY:
            maxTrafficDraw_ = Clamp(static_cast<int>(std::round(value)), 0, 36);
            break;
        case SET_NPC_DENSITY:
            maxNpcDraw_ = Clamp(static_cast<int>(std::round(value)), 0, 120);
            break;
        case SET_AUTO_CAM:
            autoCamFollow_ = (value > 0.5f);
            break;
        case SET_LACOSTE_PRESET:
        {
            currentLacostePreset_ = ((static_cast<int>(std::round(value)) % 6) + 6) % 6;
            hero_.MutableState().outfit = GetLacostePreset(currentLacostePreset_);
            break;
        }
        case SET_GARAGE_VEHICLE:
        {
            // Explicit garage IDs only: legacy 41..96 aliases pointed at unrelated GLBs.
            if (!std::isfinite(value)) break;
            const float rounded = std::round(value);
            if (rounded < 0.0f || rounded > 99.0f || std::abs(value - rounded) > 1.0e-3f) break;
            const int v = static_cast<int>(rounded);
            if (!(v == 0 || (v >= 1 && v <= 40) || (v >= 97 && v <= 99))) break;
            { std::lock_guard<std::mutex> slk(shieldMtx_); shield_.GrantTeleportToken(18); }
            const int prevIdx = activeVehicleIdx_;
            const Vec3 rawBase = IsTwoWheelerIndex(prevIdx) ? ActiveTwoWheeler()->GetPosition()
                               : (IsCarIndex(prevIdx)) ? cars_[static_cast<size_t>(prevIdx - 1)].GetState().position
                               : hero_.GetState().position + Vec3{std::sin(hero_.GetState().yawRad) * 3.2f, 0, -std::cos(hero_.GetState().yawRad) * 3.2f};
            const float yaw = IsTwoWheelerIndex(prevIdx) ? ActiveTwoWheeler()->GetYaw()
                            : (IsCarIndex(prevIdx)) ? cars_[static_cast<size_t>(prevIdx - 1)].GetState().yawRad
                            : hero_.GetState().yawRad;
            // v12.0.0: Safe spawn clearance check so showroom vehicles NEVER spawn trapped inside a wall!
            const float spawnRad = (v == 0 || (v >= 31 && v <= 36) || (v >= 97 && v <= 99)) ? 0.95f : 1.55f;
            const Vec3 heroRef = hero_.GetState().position;
            const Vec3 basePos = (prevIdx == -1) ? FindSafeStandingPos(rawBase, spawnRad, yaw, &heroRef) : rawBase;
            heroCrouchToggle_ = false;
            heroInCover_ = false;
            // v7.0.0: Hide previous vehicle immediately when swapping so two cars NEVER stack at the same spot!
            if (prevIdx == 0) tmaxHidden_ = true;
            else if (IsTwoWheelerIndex(prevIdx)) bikeHidden_[prevIdx - kSportBikeIdxBase] = true;
            else if (IsCarIndex(prevIdx)) carHidden_[prevIdx - 1] = true;
            sittingInCafe_ = false;
            salat_.CancelPrayer();
            mountAnimT_ = 1.0f;
            if (v == 0)
            {
                activeMotoGlbSlot_ = -1; // Signature 2026 Yamaha TMAX 560 Tech MAX!
                activeCustomMoto_ = 0;
                tmaxHidden_ = false;
                tmax_.Reset(basePos, yaw, world_);
                activeVehicleIdx_ = 0;
                hero_.BeginMountVehicle(0, true);
                PushAudio(AE_TMAX_BEEP);
            }
            else if ((v >= 1 && v <= 30) || (v >= 37 && v <= 40))
            {
                // 30 catalog CC0 vehicles (1..22->0..21, 23..30->72..79) + 4 GitHub Innerscene CC0 1.0 cars (37..40->96..99, incl. v13 DGSN Police SUV!)
                const int chosenGlb = (v >= 37) ? (96 + (v - 37))
                                    : (v <= 22) ? (v - 1)
                                                : (72 + (v - 23));
                const int physIdx = (v >= 37) ? ((v - 37 + 1) % static_cast<int>(cars_.size()))
                                              : ((v - 1) % static_cast<int>(cars_.size()));
                // v12.0.0: Persist exact GLB model & color PER CAR (never reverts or morphs when exiting!)
                carGlbSlot_[physIdx] = chosenGlb;
                carUltraId_[physIdx] = -1;
                carWheelSpin_[physIdx] = 0.0f;
                carSteerRad_[physIdx] = 0.0f;
                customCarGlbOverride_ = -1;
                carHidden_[physIdx] = false;
                cars_[static_cast<size_t>(physIdx)].Reset(basePos, yaw, world_);
                activeVehicleIdx_ = 1 + physIdx;
                wheelSpinRad_ = 0.0f;
                steerSmoothRad_ = 0.0f;
                hero_.BeginMountVehicle(activeVehicleIdx_, false);
                PushAudio(AE_CAR_DOOR_SLAM);
                PushAudio(AE_HORN_DZ);
            }
            else if (v >= 31 && v <= 33)
            {
                activeMotoGlbSlot_ = 22 + (v - 31); // Bonus CC0 motorcycles (Sport / Police / Scooter)
                activeCustomMoto_ = 0;
                tmaxHidden_ = false;
                tmax_.Reset(basePos, yaw, world_);
                activeVehicleIdx_ = 0;
                hero_.BeginMountVehicle(0, true);
                PushAudio(AE_TMAX_BEEP);
            }
            else if (v >= 34 && v <= 36)
            {
                // v9.0.0: 3 iconic drivable smooth-lofted Algerian street scooters:
                // 34 = VMS Driver 150 (درايفر), 35 = VMS Coxi 115 (كوكسي), 36 = VMS Jockey 125 (جوكي)!
                activeMotoGlbSlot_ = -1;
                activeCustomMoto_ = v - 33; // 1=Driver, 2=Coxi, 3=Jockey
                tmaxHidden_ = false;
                tmax_.Reset(basePos, yaw, world_);
                activeVehicleIdx_ = 0;
                hero_.BeginMountVehicle(0, true);
                PushAudio(AE_SCOOTER_REV);
            }
            else if (v >= 97 && v <= 99)
            {
                // v21.0.0 FORZA-GRADE: 3 geared factory hyper sport bikes with published specs!
                // 97 = Yamaha YZF-R1 (Icon Blue, CP4 crossplane, 200 PS) · 98 = Kawasaki Ninja ZX-10R (KRT Lime, 203 PS)
                // 99 = Yamaha MT-09 (Cyan Storm, CP3 triple, 119 PS)
                const int bikeSlot = v - 97;
                bikeHidden_[bikeSlot] = false;
                bikes_[static_cast<size_t>(bikeSlot)].Reset(basePos, yaw, world_);
                activeVehicleIdx_ = kSportBikeIdxBase + bikeSlot;
                activeMotoGlbSlot_ = -1;
                activeCustomMoto_ = 0;
                hero_.BeginMountVehicle(activeVehicleIdx_, true);
                PushAudio(AE_SCOOTER_REV);
                PushAudio(AE_HORN_DZ);
            }
            camYawRad_ = yaw;
            break;
        }
        case SET_TELEPORT_SPOT:
        {
            {
                std::lock_guard<std::mutex> slk(shieldMtx_);
                if (!shield_.AllowTeleport(nowRawS)) break;
                shield_.GrantTeleportToken(18);
            }
            TeleportToDistrict(static_cast<int>(std::round(value)));
            break;
        }
        case SET_WATER_ULTRA:
            waterUltra_ = (value > 0.5f);
            break;
        case SET_USE_EXT_HUMANS:
            // v7.0.0: Robot character permanently removed — ALWAYS use realistic skeletal humans!
            useExtHumans_ = true;
            break;
        case SET_HERO_STYLE:
            heroGlbStyle_ = ((static_cast<int>(std::round(value)) % 4) + 4) % 4;
            break;
        case SET_MISSION_SELECT:
        {
            const int mid = Clamp(static_cast<int>(std::round(value)), 0, Core::kLamaMissionCount - 1);
            missions_.SelectMission(mid);
            for (auto& rv : missionRivals_) rv.active = false;
            {
                std::lock_guard<std::mutex> slk(shieldMtx_);
                const auto sdM = missions_.GetSave();
                const int pk = (sdM.turboLevel & 0xF) | ((sdM.tmaxTuneLevel & 0xF) << 4) | ((sdM.unlockedOutfitsMask & 0xFF) << 8);
                shield_.SetAuthorizedMissionState(sdM.currentMissionIdx, sdM.completedMissions, pk);
            }
            ++saveDirtyCounter_;
            break;
        }
        case SET_MISSION_SKIP_PARLEY:
            missions_.SkipParleyDialogue();
            break;
        case SET_SAVE_RESPECT:
        {
            // DZAIR-SHIELD v14.0.0: Plaintext JNI save setter permanently blocked! Use nativeLoadSignedSave().
            std::lock_guard<std::mutex> slk(shieldMtx_);
            shield_.RejectLegacySaveCall("SET_SAVE_RESPECT");
            break;
        }
        case SET_CLEAR_WANTED:
        {
            {
                std::lock_guard<std::mutex> slk(shieldMtx_);
                if (!shield_.AllowClearWanted(nowRawS)) break;
                shield_.SetAuthorizedWanted(0);
            }
            wantedStars_ = 0;
            wantedDecayTimer_ = 0.0f;
            for (auto& cc : chaseCruisers_) cc.active = false;
            break;
        }
        case SET_HANOUT_BUY:
        {
            {
                std::lock_guard<std::mutex> slk(shieldMtx_);
                if (!shield_.AllowShop(nowRawS)) break;
            }
            HandleHanoutPurchase(static_cast<int>(std::round(value)));
            break;
        }
        case SET_HANOUT_EVENT:
        {
            const int ev = static_cast<int>(std::round(value));
            if (ev == 1) {
                PushAudio(AE_SHOP_BELL);
                PushAudio(AE_HANOUT_LAMA_GREET);
            } else if (ev == 2) {
                hanoutGreetToggle_ = !hanoutGreetToggle_;
                PushAudio(hanoutGreetToggle_ ? AE_HANOUT_OMAR_GREET : AE_HANOUT_OMAR_GREET2);
            } else if (ev == 3) {
                PushAudio(AE_HANOUT_OMAR_BYE);
            } else if (ev == 4) {
                PushAudio(AE_HANOUT_LAMA_THANKS);
            }
            break;
        }
        case SET_EQUIP_WEAPON:
        {
            const int slot = static_cast<int>(std::round(value));
            auto& hs = hero_.MutableState();
            if (slot == 0) {
                hs.arsenal.activeSlot = Core::WeaponSlot::Unarmed;
                hs.arsenal.pendingSlot = Core::WeaponSlot::Unarmed;
                hs.arsenal.actionState = Core::WeaponActionState::Ready;
                hs.arsenal.krondariBladeOpen01 = 0.0f;
                PushAudio(AE_WEAPON_EQUIP);
            } else if (slot == 1) {
                hs.arsenal.activeSlot = Core::WeaponSlot::KrondariKnife;
                hs.arsenal.pendingSlot = Core::WeaponSlot::KrondariKnife;
                hs.arsenal.actionState = Core::WeaponActionState::Ready;
                hs.arsenal.krondariBladeOpen01 = 1.0f;
                PushAudio(AE_KRONDARI_CLICK);
                PushAudio(AE_WEAPON_EQUIP);
            } else if (slot == 2) {
                hs.arsenal.activeSlot = Core::WeaponSlot::Pistol9mm;
                hs.arsenal.pendingSlot = Core::WeaponSlot::Pistol9mm;
                hs.arsenal.actionState = Core::WeaponActionState::Ready;
                PushAudio(AE_WEAPON_EQUIP);
                PushAudio(AE_VOICE_PISTOL);
            } else if (slot == 3) {
                // Trigger authentic Rym 16 cigarette puff if player has cigarettes in pack!
                if (hs.smoking.cigarettesInPack > 0) {
                    if (hs.smoking.state == Core::SmokingState::None) {
                        --hs.smoking.cigarettesInPack;
                        hs.smoking.state = Core::SmokingState::IdleHolding;
                        hs.smoking.cigaretteRemaining = 1.0f;
                    }
                    PushAudio(AE_LIGHTER_FLICK);
                }
            }
            break;
        }
        case SET_BUY_AMMO:
        {
            constexpr int kAmmoCost = 400;
            bool okBuy = false;
            {
                std::lock_guard<std::mutex> slk(shieldMtx_);
                if (!shield_.AllowShop(nowRawS)) break;
                okBuy = (dinarScore_ >= kAmmoCost) &&
                        shield_.AuthorizeDinarDelta(dinarScore_, -kAmmoCost, Shield::EconomyReason::AmmoBuy);
            }
            if (okBuy) {
                auto sd = missions_.GetSave();
                sd.dinar = dinarScore_;
                missions_.ApplySave(sd);
                auto& hs = hero_.MutableState();
                hs.arsenal.pistolReserveAmmo = std::min(240, hs.arsenal.pistolReserveAmmo + 15);
                hs.arsenal.pistolMagAmmo = hs.arsenal.pistolMagCapacity;
                {
                    std::lock_guard<std::mutex> slk(shieldMtx_);
                    shield_.SetAuthorizedAmmo(hs.arsenal.pistolMagAmmo, hs.arsenal.pistolReserveAmmo);
                }
                ++saveDirtyCounter_;
                PushAudio(AE_CASH_REGISTER);
                PushAudio(AE_WEAPON_EQUIP);
                PushAudio(AE_VOICE_RELOAD);
            } else {
                PushAudio(AE_HANOUT_NO_MONEY);
            }
            break;
        }
        case SET_HERO_COVER:
        {
            // v12.0.0: Tactical Crouch & Wall/Car Cover toggle ('اختباء')
            if (activeVehicleIdx_ == -1 && !sittingInCafe_)
            {
                heroCrouchToggle_ = (value < -0.5f) ? !heroCrouchToggle_ : (value > 0.5f);
            }
            else
            {
                heroCrouchToggle_ = false;
                heroInCover_ = false;
            }
            break;
        }
        case SET_NITRO_TRIGGER:
            nitroHeld_ = (value > 0.5f);
            if (nitroHeld_ && nitro01_ > 0.12f) nitroBurstT_ = 0.35f;
            break;
        case SET_HEADLIGHTS:
            headlightsOn_ = (value < -0.5f) ? !headlightsOn_ : (value > 0.5f);
            break;
        case SET_POLICE_SIREN:
            sirenOn_ = (value < -0.5f) ? !sirenOn_ : (value > 0.5f);
            break;
        case SET_CAM_VIEW_MODE:
            camViewMode_ = (value < -0.5f) ? ((camViewMode_ + 1) % 3)
                                           : Clamp(static_cast<int>(std::round(value)), 0, 2);
            break;
        case SET_SALAT_SELECT:
            salat_.SelectPrayer(static_cast<Core::PrayerType>(Clamp(static_cast<int>(std::round(value)), 0, 4)));
            break;
        case SET_SALAT_ACTION:
        {
            const int act = static_cast<int>(std::round(value));
            if (act == 1 && insideMosque_ && activeVehicleIdx_ == -1)
            {
                auto& hms = hero_.MutableState();
                hms.arsenal.activeSlot = Core::WeaponSlot::Unarmed;
                hms.velocity = {0, 0, 0};
                // Find enclosing mosque to snap Qibla yaw directly toward its Mihrab (-Z local)!
                float qYaw = 0.0f;
                for (const auto& mz : mosqueZones_)
                {
                    if (LengthXZ(hms.position - Vec3{mz.cx, hms.position.y, mz.cz}) < 16.0f)
                    {
                        qYaw = std::atan2(mz.sinY, mz.cosY);
                        break;
                    }
                }
                bool inM = false;
                const float fY = SampleWalkableFloorY(hms.position.x, hms.position.z, inM);
                if (salat_.StartPrayer(salat_.GetSnapshot().prayer, inM, hms.position, fY, qYaw))
                {
                    hms.yawRad = qYaw;
                    hms.position.y = fY;
                }
            }
            else if (act == 2)
            {
                salat_.AdvanceManual();
            }
            else if (act == 3)
            {
                salat_.CancelPrayer();
            }
            break;
        }
        case SET_SALAT_AUTO:
            salat_.SetAutoAdvance(value > 0.5f);
            break;
        case SET_CAFE_SIT:
            if (insideGrandCafe_ && activeVehicleIdx_ == -1)
            {
                sittingInCafe_ = (value < -0.5f) ? !sittingInCafe_ : (value > 0.5f);
                if (sittingInCafe_)
                {
                    auto& hms = hero_.MutableState();
                    hms.arsenal.activeSlot = Core::WeaponSlot::Unarmed;
                    hms.velocity = {0, 0, 0};
                    // Exact empty velvet chair at table (3.8, 0.8), left seat cx = 3.8 - 0.94 = 2.86, facing +X (toward table & tea tray!)
                    hms.position = {grandCafePos_.x + 2.86f, grandCafePos_.y + 0.245f, grandCafePos_.z + 0.80f};
                    hms.yawRad = Core::kHalfPi;
                }
            }
            else
            {
                sittingInCafe_ = false;
            }
            break;
        case SET_AI_TRAFFIC_PACE:
            traffic_.SetAiPaceScale(value);
            break;
        case SET_AI_NPC_PACE:
            aiNpcPaceScale_ = Clamp(value, 0.55f, 1.45f);
            break;
        case SET_DEBUG_OVERLAY:
            debugOverlayOn_ = (value < -0.5f) ? !debugOverlayOn_ : (value > 0.5f);
            break;
        case SET_SHOP_BUY:
        {
            const int prevD = dinarScore_;
            {
                std::lock_guard<std::mutex> slk(shieldMtx_);
                if (!shield_.AllowShop(nowRawS)) break;
            }
            if (missions_.PurchaseUpgrade(static_cast<int>(std::round(value)), dinarScore_))
            {
                const int spent = dinarScore_ - prevD; // negative
                int checkD = prevD;
                std::lock_guard<std::mutex> slk(shieldMtx_);
                if (!shield_.AuthorizeDinarDelta(checkD, spent, Shield::EconomyReason::ShopUpgradeBuy))
                {
                    dinarScore_ = checkD;
                    auto sd = missions_.GetSave();
                    sd.dinar = dinarScore_;
                    missions_.ApplySave(sd);
                    break;
                }
                const auto sd = missions_.GetSave();
                const int pk = (sd.turboLevel & 0xF) | ((sd.tmaxTuneLevel & 0xF) << 4) | ((sd.unlockedOutfitsMask & 0xFF) << 8);
                shield_.SetAuthorizedMissionState(sd.currentMissionIdx, sd.completedMissions, pk);
                ++saveDirtyCounter_;
                PushAudio(AE_VOICE_GREET);
            }
            break;
        }
        case SET_SAVE_DINAR:
        case SET_SAVE_MISSION:
        case SET_SAVE_COMPLETED:
        case SET_SAVE_UPGRADES:
        {
            // DZAIR-SHIELD v14.0.0: Plaintext JNI save setters permanently blocked! Use nativeLoadSignedSave().
            std::lock_guard<std::mutex> slk(shieldMtx_);
            shield_.RejectLegacySaveCall(key == SET_SAVE_DINAR ? "SET_SAVE_DINAR"
                                       : key == SET_SAVE_MISSION ? "SET_SAVE_MISSION"
                                       : key == SET_SAVE_COMPLETED ? "SET_SAVE_COMPLETED"
                                       : "SET_SAVE_UPGRADES");
            break;
        }
        case SET_HERO_PHONE_CALL:
            heroPhoneCallOn_ = (value < -0.5f) ? !heroPhoneCallOn_ : (value > 0.5f);
            if (heroPhoneCallOn_) hero_.MutableState().arsenal.activeSlot = Core::WeaponSlot::Unarmed;
            break;
        case SET_AUTO_FPS_GUARD:
            autoFpsGuard_ = (value > 0.5f);
            break;
        default:
            break;
    }
}

void NativeEngine::BuildCafeTerraceAndHarbor()
{
    cafeTables_.clear();
    cafeChairs_.clear();
    cafeCups_.clear();
    harborShips_.clear();
    extBuildings_.clear();

    // 1. Vibrant outdoor Cafe El Bahdja Terrace on the west sunlit Maqam plaza (clear of parked cars & roads!)
    auto addCafeCluster = [&](float cx, float cz, float baseYaw)
    {
        const float cy = world_.SampleTerrainHeight(cx, cz);
        cafeTables_.push_back({{cx, cy, cz}, baseYaw});
        cafeCups_.push_back({cx - 0.22f, cy + 0.78f, cz + 0.08f});
        cafeCups_.push_back({cx + 0.20f, cy + 0.78f, cz - 0.12f});
        // Two facing chairs cleanly positioned around each round cafe table
        for (int s = -1; s <= 1; s += 2)
        {
            const float ang = baseYaw + (s > 0 ? 0.0f : Core::kPi);
            const float px = cx + std::sin(ang) * 0.90f;
            const float pz = cz + std::cos(ang) * 0.90f;
            const float py = world_.SampleTerrainHeight(px, pz);
            cafeChairs_.push_back({{px, py, pz}, ang + Core::kPi});
        }
        AddBarrierObb(cx, cz, baseYaw, 0.58f, 0.58f);
    };
    addCafeCluster(-46.5f, 34.5f,  0.20f);
    addCafeCluster(-50.5f, 34.5f, -0.10f);
    addCafeCluster(-54.5f, 34.5f,  0.15f);
    addCafeCluster(-59.5f, 34.5f, -0.12f);
    addCafeCluster(-63.5f, 34.5f,  0.22f);
    addCafeCluster(-112.0f, -47.0f, 0.55f); // Belouizdad corner cafe terrace!
    addCafeCluster(-115.6f, -49.2f, 0.18f);

    // 2. Official Dedicated DGSN 1548 Algerian Police Station HQ + 2 District Commissariats (100% Authentic Algerian!)
    parkedCruisers_.clear();
    extraDgsnStations_.clear();
    {
        const float px = 56.0f, pz = 18.0f;
        const float pyaw = DegToRad(-105.0f);
        AddBarrierObb(px, pz, -pyaw, 10.2f, 6.8f); // Solid HQ collision!
        // Parked DGSN cruisers (slot 99 = v13.0.0 CC0 1.0 Innerscene Police SUV w/ white & royal-blue DGSN livery!)
        const ParkedCruiserInst c1{{42.5f, world_.SampleTerrainHeight(42.5f, 23.0f), 23.0f}, DegToRad(62.0f), 99};
        const ParkedCruiserInst c2{{41.0f, world_.SampleTerrainHeight(41.0f, 13.5f), 13.5f}, DegToRad(68.0f), 6};
        parkedCruisers_.push_back(c1);
        parkedCruisers_.push_back(c2);
        AddBarrierObb(c1.pos.x, c1.pos.z, -c1.yaw, 1.25f, 2.55f);
        AddBarrierObb(c2.pos.x, c2.pos.z, -c2.yaw, 1.30f, 2.68f);
        // District DGSN 1548 Police Stations (full authentic Sûreté Nationale 3D facades w/ beacons, sentry & waving flags!)
        const struct { float x, z, yawDeg, cx, cz, cyawDeg; } extraStations[] = {
            { -208.0f,  -18.0f,  80.0f, -195.0f,  -16.5f,  15.0f }, // Sûreté Urbaine Didouche Mourad / Sidi M'Hamed
            { -278.0f, -158.0f, 155.0f, -271.5f, -146.0f,  65.0f }, // Sûreté de Daïra Bab El Oued
        };
        for (const auto& es : extraStations)
        {
            if (IsPointOnRoadAsphalt(es.x, es.z, 10.5f)) continue;
            const float sy = world_.SampleTerrainHeight(es.x, es.z);
            const float syaw = DegToRad(es.yawDeg);
            extraDgsnStations_.push_back({{es.x, sy, es.z}, syaw});
            AddBarrierObb(es.x, es.z, -syaw, 10.2f, 6.8f);
            if (!IsPointOnRoadAsphalt(es.cx, es.cz, 2.8f))
            {
                const ParkedCruiserInst pc{{es.cx, world_.SampleTerrainHeight(es.cx, es.cz), es.cz}, DegToRad(es.cyawDeg), 99};
                parkedCruisers_.push_back(pc);
                AddBarrierObb(pc.pos.x, pc.pos.z, -pc.yaw, 1.28f, 2.58f);
            }
        }
    }

    // 2b. GRAND WALKABLE ALGERIAN CHAABI CAFÉ (مقهى البهجة الشعبي الكبير · 22m x 16m, sunlit road-free west Maqam plaza!)
    {
        grandCafePos_ = {-56.0f, world_.SampleTerrainHeight(-56.0f, 20.0f), 20.0f};
        const float gx = grandCafePos_.x, gz = grandCafePos_.z;
        // Exact HOLLOW 4-wall perimeter barriers leaving wide 5.7m front portal ([-2.85..+2.85]) 100% walkable!
        AddBarrierObb(gx,          gz - 7.85f, 0.0f, 11.1f, 0.45f); // Rear wall
        AddBarrierObb(gx - 10.85f, gz,         0.0f,  0.45f, 8.1f); // Left wall
        AddBarrierObb(gx + 10.85f, gz,         0.0f,  0.45f, 8.1f); // Right wall
        AddBarrierObb(gx - 6.95f,  gz + 7.85f, 0.0f,  4.10f, 0.45f);// Front left wing
        AddBarrierObb(gx + 6.95f,  gz + 7.85f, 0.0f,  4.10f, 0.45f);// Front right wing
        // Solid espresso counter bar + back sideboard inside rear-left
        AddBarrierObb(gx - 5.5f,   gz - 4.85f, 0.0f,  4.25f, 0.58f);
        AddBarrierObb(gx - 5.5f,   gz - 6.95f, 0.0f,  4.00f, 0.42f);
        // Solid raised acoustic Chaabi stage (rear-right) so walkers don't clip through instruments
        AddBarrierObb(gx + 5.6f,   gz - 5.20f, 0.0f,  2.80f, 1.80f);
        // Exact solid colliders for ALL 8 interior marble bistro tables (prevents ANY person clipping through tables!)
        static constexpr float kCafeTbl[8][2] = {
            {-7.6f, 0.4f}, {-7.6f, 4.2f}, {-3.8f, 0.8f}, {-3.8f, 4.4f},
            { 3.8f, 0.8f}, { 3.8f, 4.4f}, { 7.6f, 0.4f}, { 7.6f, 4.2f},
        };
        for (const auto& tp : kCafeTbl)
        {
            AddBarrierObb(gx + tp[0], gz + tp[1], 0.0f, 0.56f, 0.56f);
        }
    }

    // 2c. 24 Lush Maqam Echahid Botanical Garden Plants anchored cleanly into the green terraced embankment!
    gardenProps_.clear();
    for (int gp = 0; gp < 24; ++gp)
    {
        const float a = static_cast<float>(gp) * (Core::kTwoPi / 24.0f) + 0.07f;
        const float rad = (gp % 2 == 0) ? 35.8f : 33.4f;
        const float gx = std::sin(a) * rad;
        const float gz = std::cos(a) * rad;
        // Keep all 3 grand ceremonial staircases unobstructed!
        const float deg = std::fmod(RadToDeg(std::atan2(gz, gx)) + 360.0f, 120.0f);
        if (std::abs(deg - 90.0f) < 18.0f) continue;
        const int slot = 84 + (gp % 4);
        const float sc = (slot == 84) ? 1.12f : ((slot == 85) ? 0.92f : 1.02f);
        // Seated slightly below embankment surface so zero root gap can float!
        const float gy = world_.SampleTerrainHeight(gx, gz) + ((gp % 2 == 0) ? 0.78f : 1.52f);
        gardenProps_.push_back({{gx, gy, gz}, a, slot, sc});
    }
    // Potted magenta bougainvillea flanking Grand Café El Bahdja entrance cleanly grounded on floor edge
    gardenProps_.push_back({{grandCafePos_.x - 3.65f, grandCafePos_.y - 0.02f, grandCafePos_.z + 8.65f},  0.2f, 86, 1.05f});
    gardenProps_.push_back({{grandCafePos_.x + 3.65f, grandCafePos_.y - 0.02f, grandCafePos_.z + 8.65f}, -0.2f, 86, 1.05f});
    const struct { float x, z, yaw; int slot; } cityLandmarks[] = {
        {-228.0f,  58.0f,  80.0f, 83}, // Hotel building on Didouche Mourad
        {-238.0f, -52.0f,  72.0f, 82}, // Downtown storefront row (Place Audin)
        { -65.0f, 248.0f,  10.0f, 81}, // Spanish-Mediterranean villa (Hydra)
        {  68.0f, 245.0f, -12.0f, 81}, // Villa El Biar
        { 252.0f, -85.0f, -90.0f, 80}, // Brick apartment block (Kouba/Hussein Dey)
        { 268.0f,-225.0f, -20.0f, 83}, // Sablettes Bayfront Hotel
        {-342.0f,-132.0f,  15.0f, 80}, // Bab El Oued red brick apartments
        {-255.0f,-242.0f,   5.0f, 82}, // Bab El Oued commercial storefront row
    };
    for (const auto& cl : cityLandmarks)
    {
        if (IsPointOnRoadAsphalt(cl.x, cl.z, 10.5f)) continue;
        if (IsPointInsideAnyMosque(cl.x, cl.z, 14.0f)) continue;
        bool overlapBld = false;
        for (const auto& bp : world_.GetBuildings())
        {
            const float br = 0.5f * std::max(bp.sizeM.x, bp.sizeM.z);
            if (std::hypot(cl.x - bp.position.x, cl.z - bp.position.z) < br + 11.5f) { overlapBld = true; break; }
        }
        if (overlapBld) continue;
        const float cy = world_.SampleTerrainHeight(cl.x, cl.z) - 0.18f;
        const float ry = DegToRad(cl.yaw);
        extBuildings_.push_back({{cl.x, cy, cl.z}, ry, cl.slot, 1.12f});
        AddBarrierObb(cl.x, cl.z, -ry, 8.8f, 7.2f);
    }

    // (All wall murals & graffiti are cleanly integrated on actual building & Grand Café interior walls — zero floating quads!)

    // 4. Majestic Mediterranean Ships in the Bay of Algiers (Cargo, Ferry, Yacht, Fishing Boats!)
    harborShips_.push_back({{-120.0f, -0.8f, -565.0f},  0.22f, 56, 1.0f, 1.8f}); // Cargo freighter
    harborShips_.push_back({{  95.0f, -0.7f, -495.0f}, -0.35f, 57, 1.0f, 2.4f}); // Algiers-Marseille ferry
    harborShips_.push_back({{ -25.0f, -0.5f, -445.0f},  0.65f, 58, 1.0f, 3.1f}); // Luxury white yacht
    harborShips_.push_back({{-225.0f, -0.4f, -425.0f},  1.05f, 59, 1.0f, 1.4f}); // Casbah fishing trawler
    harborShips_.push_back({{ 225.0f, -0.4f, -440.0f}, -0.92f, 59, 1.15f,1.2f}); // Harbor fishing boat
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
    input_.pendingCamDeltaX += dxPixels * camSensitivity_;
    input_.pendingCamDeltaY += dyPixels * camSensitivity_;
}

void NativeEngine::TriggerAction(int actionId, int param)
{
    double nowRawS = 0.0, nowBootS = 0.0;
    Shield::NativeRuntimeScanner::ReadMonotonicClocks(nowRawS, nowBootS);
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        if (!shield_.AllowAction(nowRawS)) return;
    }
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
        case 12: input_.pulseStealCar       = true; break; // GTA carjack (سيارات الشوارع!)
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
    { std::lock_guard<std::mutex> slk(shieldMtx_); shield_.GrantTeleportToken(14); }
    if (IsTwoWheelerIndex(activeVehicleIdx_))
    {
        // Dismount two-wheeler gracefully at a 100% collider-clear spot (NEVER trapped inside a wall!)
        const Core::TwoWheelerSim& ts = *ActiveTwoWheeler();
        const Vec3 left{-std::cos(ts.GetYaw()), 0.0f, -std::sin(ts.GetYaw())};
        const Vec3 safeExit = FindSafeStandingPos(ts.GetPosition() + left * 1.55f, 0.54f, ts.GetYaw(), &ts.GetPosition());
        hero_.BeginDismountVehicle(safeExit, world_);
        hero_.MutableState().yawRad = ts.GetYaw();
        heroCrouchToggle_ = false;
        heroInCover_ = false;
        activeVehicleIdx_ = -1;
        return;
    }
    if (IsCarIndex(activeVehicleIdx_))
    {
        // v12.0.0: Preserve exact wheel spin/steer AND exact carGlbSlot_[ci] (ZERO color/model morph on exit!)
        const size_t ci = static_cast<size_t>(activeVehicleIdx_ - 1);
        carWheelSpin_[ci] = wheelSpinRad_;
        carSteerRad_[ci] = steerSmoothRad_;
        const auto& cs = cars_[ci].GetState();
        const Vec3 left{-std::cos(cs.yawRad), 0.0f, -std::sin(cs.yawRad)};
        const Vec3 safeExit = FindSafeStandingPos(cs.position + left * 2.15f, 0.56f, cs.yawRad, &cs.position);
        hero_.BeginDismountVehicle(safeExit, world_);
        hero_.MutableState().yawRad = cs.yawRad;
        heroCrouchToggle_ = false;
        heroInCover_ = false;
        activeVehicleIdx_ = -1;
        PushAudio(AE_CAR_DOOR_SLAM);
        return;
    }

    // On foot: mount closest vehicle within 6.5m!
    if (nearVehicleIdx_ >= 0 && nearVehicleDist_ < 6.5f)
    {
        heroCrouchToggle_ = false;
        heroInCover_ = false;
        activeVehicleIdx_ = nearVehicleIdx_;
        if (IsTwoWheelerIndex(activeVehicleIdx_))
        {
            hero_.BeginMountVehicle(activeVehicleIdx_, true);
            camYawRad_ = ActiveTwoWheeler()->GetYaw();
            if (activeVehicleIdx_ == 0) { PushAudio(AE_TMAX_BEEP); PushAudio(AE_VOICE_MOUNT_TMAX); }
            else { PushAudio(AE_SCOOTER_REV); PushAudio(AE_VOICE_MOUNT_TMAX); }
        }
        else
        {
            const size_t ci = static_cast<size_t>(activeVehicleIdx_ - 1);
            wheelSpinRad_ = carWheelSpin_[ci];
            steerSmoothRad_ = carSteerRad_[ci];
            hero_.BeginMountVehicle(activeVehicleIdx_, false);
            camYawRad_ = cars_[ci].GetState().yawRad;
            PushAudio(AE_CAR_DOOR_SLAM);
            PushAudio(AE_HORN_DZ);
            PushAudio(AE_VOICE_ENTER_CAR);
        }
    }
}

void NativeEngine::CarjackNearestTrafficVehicle()
{
    // v19.0.0 FATAKA: Full GTA-style street carjacking — rip an AI Algiers traffic car off the road!
    if (activeVehicleIdx_ != -1) return; // On foot only — it's a jack, not a taxi!
    const Vec3 pPos = hero_.GetState().position;
    auto& agents = traffic_.MutableAgents();
    const size_t jackLim = std::min(agents.size(), static_cast<size_t>(maxTrafficDraw_)); // Same cap the renderer draws — jack what you can SEE

    // Exact same mix the renderer uses, so the stolen car LOOKS identical to what you jacked!
    static constexpr int kTrafficUltraMix[12] = {1, 11, 19, 24, 26, 28, 34, 40, 46, 51, 52, 54};
    static constexpr int kTrafficCarSlots[37] = {
        1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,
        72,73,74,75,76,77,78,79,
        96,97,98,
        100,101,102,103,104        // v20.0.0: high-detail GitHub CC0 realistic cars
    };

    int best = -1;
    float bestD2 = 4.4f * 4.4f;
    for (size_t ti = 0; ti < jackLim; ++ti)
    {
        const float dx = agents[ti].position.x - pPos.x;
        const float dz = agents[ti].position.z - pPos.z;
        const float d2 = dx * dx + dz * dz;
        if (d2 < bestD2) { bestD2 = d2; best = static_cast<int>(ti); }
    }
    if (best < 0)
    {
        PushAudio(AE_TMAX_BEEP);   // UI-denied blip when no traffic car is in reach to jack
        return;
    }
    const Core::TrafficAgent ag = agents[static_cast<size_t>(best)]; // snapshot before erasing

    const bool isTaxi = (ag.model == Core::AlgerianCarModel::RenaultSymbolTaxi);
    const bool isUltra = !isTaxi && (best % 3 == 1);
    int ultraId = -1, chosenGlb = -1;
    if (isUltra) ultraId = kTrafficUltraMix[(best / 3) % 12];
    else chosenGlb = isTaxi ? 0 : kTrafficCarSlots[best % 37];

    // Physically swap the nearest player-towable car slot to exactly the stolen model
    const int baseId = (ultraId >= 0) ? ultraId : chosenGlb;
    const int physIdx = (baseId == 0) ? 0
        : (1 + ((baseId - 1) % std::max(1, static_cast<int>(cars_.size()) - 1)));

    carHidden_[physIdx] = false;
    carWheelSpin_[physIdx] = 0.0f;
    carSteerRad_[physIdx] = 0.0f;
    customCarGlbOverride_ = -1;
    if (ultraId >= 0)
    {
        carUltraId_[physIdx] = ultraId;
    }
    else
    {
        carUltraId_[physIdx] = -1;
        carGlbSlot_[physIdx] = chosenGlb;
    }
    cars_[static_cast<size_t>(physIdx)].Reset(Vec3{ag.position.x, ag.position.y, ag.position.z}, ag.yawRad, world_);
    agents.erase(agents.begin() + best);

    heroCrouchToggle_ = false;
    heroInCover_ = false;
    sittingInCafe_ = false;
    salat_.CancelPrayer();
    mountAnimT_ = 1.0f;
    activeVehicleIdx_ = 1 + physIdx;
    wheelSpinRad_ = 0.0f;
    steerSmoothRad_ = 0.0f;
    hero_.BeginMountVehicle(activeVehicleIdx_, false);
    camYawRad_ = ag.yawRad;
    camShake_ = std::min(0.35f, camShake_ + 0.12f);

    // Grand theft Algiers: the DGSN does NOT forgive! +1 star, pursuit cruisers inbound!
    if (wantedStars_ < 5) { wantedStars_ = std::min(5, wantedStars_ + 1); wantedDecayTimer_ = std::max(wantedDecayTimer_, 26.0f); }
    PushAudio(AE_CAR_DOOR_SLAM);
    PushAudio(AE_HORN_DZ);
    PushAudio(AE_VOICE_ENTER_CAR);
    ++saveDirtyCounter_;
}

void NativeEngine::CycleAndMountNextVehicle()
{
    const int prevIdx = activeVehicleIdx_;
    const Vec3 curPos = (prevIdx == -1) ? hero_.GetState().position
                      : IsTwoWheelerIndex(prevIdx) ? ActiveTwoWheeler()->GetPosition()
                      : cars_[static_cast<size_t>(prevIdx - 1)].GetState().position;
    const float curYaw = (prevIdx == -1) ? hero_.GetState().yawRad
                       : IsTwoWheelerIndex(prevIdx) ? ActiveTwoWheeler()->GetYaw()
                       : cars_[static_cast<size_t>(prevIdx - 1)].GetState().yawRad;

    // v7.0.0: Hide previous vehicle immediately when cycling so new car cleanly replaces old car!
    if (prevIdx == 0) tmaxHidden_ = true;
    else if (IsTwoWheelerIndex(prevIdx)) bikeHidden_[prevIdx - kSportBikeIdxBase] = true;
    else if (IsCarIndex(prevIdx)) carHidden_[prevIdx - 1] = true;

    // v21.0.0 cycle: TMAX -> 3 hyperbikes -> Algerian cars -> back to the TMAX!
    static constexpr int kCycleOrder[] = { 0, kSportBikeIdxBase + 0, kSportBikeIdxBase + 1, kSportBikeIdxBase + 2,
                                           1, 2, 3, 4, 5, 6, 7 };
    constexpr int kCycleCount = static_cast<int>(sizeof(kCycleOrder) / sizeof(kCycleOrder[0]));
    int curSlot = 0;
    for (int k = 0; k < kCycleCount; ++k)
        if (kCycleOrder[k] == prevIdx) { curSlot = k; break; }
    const int nextIdx = kCycleOrder[(curSlot + 1) % kCycleCount];
    { std::lock_guard<std::mutex> slk(shieldMtx_); shield_.GrantTeleportToken(14); }
    activeVehicleIdx_ = nextIdx;
    customCarGlbOverride_ = -1;
    if (IsTwoWheelerIndex(nextIdx))
    {
        if (nextIdx != 0) bikeHidden_[nextIdx - kSportBikeIdxBase] = false;
        else tmaxHidden_ = false;
        activeMotoGlbSlot_ = -1;
        ActiveTwoWheeler()->Reset(curPos, curYaw, world_);
        hero_.BeginMountVehicle(nextIdx, true);
        PushAudio(AE_TMAX_BEEP);
        PushAudio(AE_VOICE_MOUNT_TMAX);
    }
    else
    {
        carHidden_[nextIdx - 1] = false;
        auto& car = cars_[static_cast<size_t>(nextIdx - 1)];
        car.Reset(curPos, curYaw, world_);
        hero_.BeginMountVehicle(nextIdx, false);
        PushAudio(AE_HORN_DZ);
        PushAudio(AE_VOICE_ENTER_CAR);
    }
    camYawRad_ = curYaw;
}

void NativeEngine::SnapCameraImmediate()
{
    const Vec3 focus = IsTwoWheelerIndex(activeVehicleIdx_) ? (ActiveTwoWheeler()->GetPosition() + Vec3{0, 1.38f, 0})
                     : IsCarIndex(activeVehicleIdx_) ? (cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().position + Vec3{0, 1.55f, 0})
                     : (hero_.GetState().position + Vec3{0, 1.55f, 0});
    const float dist = (activeVehicleIdx_ == -1) ? 4.55f : 6.1f;
    const float pitch = 0.24f;
    const Vec3 back{-std::sin(camYawRad_) * std::cos(pitch), std::sin(pitch), std::cos(camYawRad_) * std::cos(pitch)};
    camPos_ = focus + back * dist;
    const float gh = world_.SampleTerrainHeight(camPos_.x, camPos_.z);
    if (camPos_.y < gh + 1.15f) camPos_.y = gh + 1.15f;
    camTarget_ = focus;
}

void NativeEngine::TeleportToDistrict(int idx)
{
    { std::lock_guard<std::mutex> slk(shieldMtx_); shield_.GrantTeleportToken(18); }
    // v7.0.0: ALL 24 Drivable Algiers Districts & Landmarks (strictly ZERO mosques!)
    struct Spot { float x, z, yawDeg; AudioEventCode voice; bool onFootOnly; };
    const Spot spots[24] = {
        {   0.0f,   46.5f,    0.0f, AE_VOICE_MAQAM,  false }, // 0: Maqam Echahid / Riadh El Feth
        { -92.0f,   82.0f,   20.0f, AE_VOICE_CASBAH, false }, // 1: Zankat Ouled Gens Mauvais (Narrow Alley!)
        { grandCafePos_.x, grandCafePos_.z + 5.2f, 0.0f, AE_VOICE_CAFE, true }, // 2: Grand Chaabi Café El Bahdja
        {-165.0f, -210.0f,    0.0f, AE_VOICE_CASBAH, false }, // 3: Lower Casbah Square & Terraces
        {  69.0f,   14.5f, -105.0f, AE_VOICE_MAQAM,  false }, // 4: Main DGSN HQ front forecourt
        {   0.0f, -312.0f,    0.0f, AE_VOICE_HAMMA,  false }, // 5: Bay of Algiers Seafront Corniche
        {-115.0f,  -55.0f,   35.0f, AE_VOICE_CAFE,   false }, // 6: Belouizdad / Belcourt Boulevard
        { 148.0f, -145.0f,    0.0f, AE_VOICE_HAMMA,  false }, // 7: Jardin d'Essai du Hamma
        {-218.0f,   62.0f,   12.0f, AE_VOICE_MAQAM,  false }, // 8: Rue Didouche Mourad & Place Audin
        {-308.0f, -195.0f,  180.0f, AE_VOICE_CASBAH, false }, // 9: Bab El Oued Seafront Square
        { -15.0f,  248.0f,    0.0f, AE_VOICE_MAQAM,  false }, // 10: Hydra — El Biar Heights
        { 245.0f, -206.0f,    0.0f, AE_VOICE_MOSQUE, false }, // 11: Djamaa el Djazair (جامع الجزائر الأعظم — open Sidi Boumediene doorway!)
        {-345.0f,  -42.0f,   90.0f, AE_VOICE_CASBAH, false }, // 12: Climat de France (200 Columns Alley!)
        {-238.0f, -148.0f,   45.0f, AE_VOICE_CASBAH, false }, // 13: Casbah Haute (Upper Alleyways!)
        { 425.0f,  -45.0f,  -90.0f, AE_VOICE_CAFE,   false }, // 14: El Harrach Avenue & Market
        { 322.0f,  -88.0f,  -60.0f, AE_VOICE_HAMMA,  false }, // 15: Hussein Dey Boulevard
        { 225.0f,   55.0f,  -30.0f, AE_VOICE_MAQAM,  false }, // 16: Ruisseau — Les Fusillés
        {-142.0f,  162.0f,   18.0f, AE_VOICE_MAQAM,  false }, // 17: Boulevard du Télemly
        { 165.0f,  265.0f,  -40.0f, AE_VOICE_MAQAM,  false }, // 18: Bir Mourad Raïs Exchange
        { 295.0f,  355.0f,  -75.0f, AE_VOICE_CAFE,   false }, // 19: Birkhadem South Strip
        {-315.0f,  235.0f,  135.0f, AE_VOICE_MAQAM,  false }, // 20: Bouzareah Observatory Ridge
        {-438.0f,  155.0f,   95.0f, AE_VOICE_CAFE,   false }, // 21: Chéraga Commercial Quarter
        {-385.0f,  365.0f,  125.0f, AE_VOICE_CAFE,   false }, // 22: Ouled Fayet Avenue
        {  92.0f,  145.0f,  -15.0f, AE_VOICE_MAQAM,  false }  // 23: El Madania — Kouba Heights
    };
    const int si = ((idx % 24) + 24) % 24;
    const Spot& sp = spots[si];
    sittingInCafe_ = false;
    salat_.CancelPrayer();
    bool inM = false;
    const float y = SampleWalkableFloorY(sp.x, sp.z, inM);
    const float yaw = DegToRad(sp.yawDeg);
    if (sp.onFootOnly && activeVehicleIdx_ != -1)
    {
        hero_.BeginDismountVehicle({sp.x, y, sp.z}, world_);
        activeVehicleIdx_ = -1;
    }
    if (activeVehicleIdx_ == -1)
    {
        hero_.Reset({sp.x, y, sp.z}, yaw, world_);
        hero_.MutableState().position.y = y;
        hero_.MutableState().outfit = GetLacostePreset(currentLacostePreset_);
        if (inM) hero_.MutableState().arsenal.activeSlot = Core::WeaponSlot::Unarmed;
        if (!inM)
        {
            // v16.0.0: Keep Yamaha TMAX parked cleanly beside hero (+4.8m E, +1.5m S) — NEVER inside Maqam stairs!
            const float tx = sp.x + 4.8f;
            const float tz = (std::hypot(sp.x, sp.z) < 52.0f) ? std::max(sp.z + 1.5f, 48.5f) : (sp.z + 2.2f);
            bool dummyM = false;
            const float ty = SampleWalkableFloorY(tx, tz, dummyM);
            tmax_.Reset({tx, ty, tz}, yaw - 0.42f, world_);
            // Hyperbikes stage themselves beside the TMAX in a rider-ready arc!
            for (size_t bi = 0; bi < bikes_.size(); ++bi)
            {
                const float bx = tx + 3.8f + static_cast<float>(bi) * 3.6f;
                const float bz = tz + 1.6f + static_cast<float>(bi) * 1.1f;
                bool dummyM2 = false;
                const float by = SampleWalkableFloorY(bx, bz, dummyM2);
                bikes_[bi].Reset({bx, by, bz}, yaw - 0.42f + DegToRad(18.0f * static_cast<float>(bi + 1)), world_);
            }
        }
    }
    else if (IsTwoWheelerIndex(activeVehicleIdx_))
    {
        ActiveTwoWheeler()->Reset({sp.x, y, sp.z}, yaw, world_);
    }
    else
    {
        cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].Reset({sp.x, y, sp.z}, yaw, world_);
    }
    camYawRad_ = yaw;
    SnapCameraImmediate();
    PushAudio(sp.voice);
}

void NativeEngine::StepSimulation(float dt)
{
    // DZAIR-SHIELD v14.0.0: Pre-tick encrypted RAM Vault + Honeypot audit (catches & heals GameGuardian edits!)
    int32_t shieldPrevDinar   = dinarScore_;
    int32_t shieldPrevRespect = missions_.GetSave().respectXp;
    float   shieldPrevHp      = heroHealth_;
    {
        auto sdPre = missions_.GetSave();
        auto& hsPre = hero_.MutableState();
        int32_t rDinar = dinarScore_;
        int32_t rResp  = sdPre.respectXp;
        float   rHp    = heroHealth_;
        int32_t rMag   = hsPre.arsenal.pistolMagAmmo;
        int32_t rRes   = hsPre.arsenal.pistolReserveAmmo;
        int32_t rWnt   = wantedStars_;
        {
            // v17.0.0: Non-blocking try_to_lock guarantees background security scan NEVER freezes the GL thread!
            std::unique_lock<std::mutex> slk(shieldMtx_, std::try_to_lock);
            if (slk.owns_lock())
            {
                shield_.AuditAndHealState(rDinar, rResp, rHp, rMag, rRes, rWnt);
            }
        }
        if (rDinar != dinarScore_ || rResp != sdPre.respectXp)
        {
            dinarScore_ = rDinar;
            sdPre.dinar = rDinar;
            sdPre.respectXp = rResp;
            missions_.ApplySave(sdPre);
        }
        if (std::abs(rHp - heroHealth_) > 0.01f) { heroHealth_ = rHp; hsPre.health = rHp; }
        hsPre.arsenal.pistolMagAmmo     = rMag;
        hsPre.arsenal.pistolReserveAmmo = rRes;
        wantedStars_ = rWnt;
        shieldPrevDinar   = dinarScore_;
        shieldPrevRespect = sdPre.respectXp;
        shieldPrevHp      = heroHealth_;
    }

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
        input_.pulseStealCar = false;
        input_.pendingWeaponSlot = -1;
        input_.pendingCamDeltaX = 0.0f;
        input_.pendingCamDeltaY = 0.0f;
    }

    worldTimeS_ += dt;
    // v20.2.0: SETRAM Citadis 402 service — smooth cruise + dwell at both Cité Clair Matin & Dergana termini (~14 min round trip)
    {
        constexpr float kServicePeriodS = 28.0f;   // accelerated game-time round trip so the tram is usually visible
        constexpr float kDwellS = 4.5f;
        const float cycleT = std::fmod(worldTimeS_, kServicePeriodS);
        const float legT = kServicePeriodS * 0.5f - kDwellS;
        if (cycleT < kDwellS)              { tramRunT_ = 0.0f; tramRunDir_ = 1; }   // dwell Cité Clair Matin
        else if (cycleT < kDwellS + legT)  { tramRunT_ = (cycleT - kDwellS) / legT; tramRunDir_ = 1; }   // eastbound
        else if (cycleT < kDwellS * 2.0f + legT) { tramRunT_ = 1.0f; tramRunDir_ = -1; }                  // dwell Dergana
        else                               { tramRunT_ = 1.0f - (cycleT - kDwellS * 2.0f - legT) / legT; tramRunDir_ = -1; } // westbound
        tramRunT_ = Clamp(tramRunT_, 0.0f, 1.0f);
        tramPos_ = {550.0f + tramRunT_ * 156.0f, world_.SampleTerrainHeight(550.0f + tramRunT_ * 156.0f, -35.6f), -35.6f};
    }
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
        // V1 keeps the requested always-sunny daytime presentation.
        SetTimeOfDay(static_cast<int>(TimeOfDayPreset::Midday));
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
    if (in.pulseStealCar)
    {
        CarjackNearestTrafficVehicle();
    }
    if (in.pulseGreet)
    {
        PushAudio(AE_VOICE_GREET);
        // Nearby Algerian pedestrian bots turn and wave warmly ("السلام عليكم خويا!")
        const Vec3 hp = hero_.GetState().position;
        for (auto& npc : npcs_)
        {
            const float d = LengthXZ(npc.pos - hp);
            if (d < 14.0f && npc.behavior != NpcBehavior::PoliceDirecting)
            {
                npc.waveTimer = 2.6f;
                npc.targetYawRad = std::atan2(hp.x - npc.pos.x, -(hp.z - npc.pos.z));
            }
        }
    }

    // Step Hero Core (handles locomotion, smoking, 3D curl-noise smoke, Krondari 3-click, 9mm ballistics!)
    Core::HeroInput hi{};
    hi.moveForward = in.moveY;
    hi.moveRight   = in.moveX;
    const bool blockControlsForSalat = salat_.IsActiveOrCompleted();
    if (sittingInCafe_ && (std::abs(in.moveX) > 0.45f || std::abs(in.moveY) > 0.45f || in.jump))
    {
        sittingInCafe_ = false; // Stand up smoothly when player nudges stick!
    }
    const bool sanctuaryLock = insideMosque_ || blockControlsForSalat || sittingInCafe_;
    if (blockControlsForSalat || sittingInCafe_)
    {
        hi.moveRight = 0.0f;
        hi.moveForward = 0.0f;
    }
    hi.cameraYawRad = camYawRad_;
    hi.cameraPitchRad = camPitchRad_;
    hi.sprint = (blockControlsForSalat || sittingInCafe_) ? false : in.sprint;
    hi.jumpPressed = (blockControlsForSalat || sittingInCafe_) ? false : in.jump;
    hi.toggleSmoke = sanctuaryLock ? false : in.pulseSmokeToggle;
    hi.takePuffPressed = sanctuaryLock ? false : in.pulseSmokePuff;
    hi.primaryAttack = sanctuaryLock ? false : in.attack;
    hi.aimOrHeavy = sanctuaryLock ? false : in.aim;
    hi.reloadPressed = sanctuaryLock ? false : in.pulseReload;
    hi.requestWeaponSlot = sanctuaryLock ? -1 : in.pendingWeaponSlot;

    Core::SmokingEvents smEv{};
    Core::CombatEvents cbEv{};
    hero_.Step(hi, world_, dt, smEv, cbEv);

    // Solid collision against EVERY Algiers building, Hanout shop, Yajour brick house & 30 compound walls!
    if (activeVehicleIdx_ == -1)
    {
        float heroImp = 0.0f;
        auto& hms = hero_.MutableState();
        // v12.0.0: Tactical Crouch & Cover speed modulation + wall/car cover detection ('اختباء')
        const bool isPeekingFire = heroCrouchToggle_ &&
            (hms.arsenal.isAimingADS || muzzleFlashT_ > 0.01f || hms.arsenal.muzzleFlashTimerS > 0.01f || in.attack);
        const float targetCrouch = heroCrouchToggle_ ? (isPeekingFire ? 0.36f : 1.0f) : 0.0f;
        heroCrouch01_ = ExpDecay(heroCrouch01_, targetCrouch, 10.5f, dt);
        if (heroCrouchToggle_ && !blockControlsForSalat && !sittingInCafe_)
        {
            // Grounded stealth crouch-walk pace (never slides fast while crouched!)
            const float spdXZ = std::hypot(hms.velocity.x, hms.velocity.z);
            const float maxCrouchSpd = 2.65f;
            if (spdXZ > maxCrouchSpd)
            {
                const float sc = maxCrouchSpd / spdXZ;
                hms.velocity.x *= sc;
                hms.velocity.z *= sc;
            }
            heroInCover_ = DetectNearbyCover(hms.position, 2.35f, heroCoverNormal_);
        }
        else
        {
            heroInCover_ = false;
        }

        if (!blockControlsForSalat && !sittingInCafe_)
        {
            ResolveCircleBarriers(hms.position, hms.velocity, 0.48f, heroImp);
            // Anti-trap safety net: if somehow still deeply overlapping an OBB corner, gently pop out to nearest clear point!
            if (!IsPointClearOfBarriers(hms.position.x, hms.position.z, 0.34f))
            {
                const Vec3 safeP = FindSafeStandingPos(hms.position, 0.50f, hms.yawRad);
                hms.position.x = safeP.x;
                hms.position.z = safeP.z;
                hms.velocity.x = 0.0f;
                hms.velocity.z = 0.0f;
            }
        }
        // Smooth exact grounding on terrain, 23-step staircase & Grand Chaabi Café floor (ZERO floating/sinking legs!)
        bool inMosque = false;
        const float gH = SampleWalkableFloorY(hms.position.x, hms.position.z, inMosque);
        insideMosque_ = inMosque;
        if (hms.position.y < gH || (hms.grounded && std::abs(hms.position.y - gH) < 0.45f) || blockControlsForSalat || sittingInCafe_)
        {
            hms.position.y = gH;
        }
        // Grand Walkable Chaabi Café detection & smooth spatial audio proximity [0..1]
        const float cdx = hms.position.x - grandCafePos_.x;
        const float cdz = hms.position.z - grandCafePos_.z;
        insideGrandCafe_ = (std::abs(cdx) <= 10.6f && cdz >= -7.7f && cdz <= 7.8f);
        if (!insideGrandCafe_) sittingInCafe_ = false;
        const float cDist = std::hypot(cdx, cdz);
        cafeProx01_ = insideGrandCafe_ ? 1.0f : Clamp(1.0f - (cDist - 10.0f) / 24.0f, 0.0f, 0.72f);

        // Respectful automatic weapon holstering & smoking lock when entering any mosque sanctuary!
        if (inMosque)
        {
            if (hms.arsenal.activeSlot != Core::WeaponSlot::Unarmed)
                hms.arsenal.activeSlot = Core::WeaponSlot::Unarmed;
            if (hms.smoking.state != Core::SmokingState::None)
                hms.smoking.state = Core::SmokingState::None;
        }
        // Tick exact fiqh-accurate Salat state machine & smooth automatic Qamis wearing!
        if (salat_.Update(dt, inMosque))
        {
            dinarScore_ += 1000; // Gentle blessing milestone tracker
        }
        if (salat_.IsActiveOrCompleted())
        {
            hms.position = salat_.GetAnchorPos();
            hms.yawRad = salat_.GetQiblaYawRad();
            hms.velocity = {0, 0, 0};
        }

        // Smooth biomechanical locomotion signals for natural Idle / Walk / Athletic Sprint animation!
        const float rawSpd = LengthXZ(hms.velocity);
        heroSpeedSmooth_ = ExpDecay(heroSpeedSmooth_, rawSpd, 11.0f, dt);
        const float wantSprint = Smoothstep(3.1f, 5.4f, heroSpeedSmooth_);
        heroSprintBlend_ = ExpDecay(heroSprintBlend_, wantSprint, 8.5f, dt);

        if (heroSpeedSmooth_ > 0.12f)
        {
            // Cadence scales accurately with stride length (no ice-skating foot slide!)
            const float strideLen = Lerp(0.88f, 1.52f, heroSprintBlend_);
            const float stepFreq = heroSpeedSmooth_ / std::max(strideLen, 0.5f);
            heroGaitPhase_ = std::fmod(heroGaitPhase_ + stepFreq * Core::kPi * dt, Core::kTwoPi);
        }
        else
        {
            // Settle smoothly toward neutral double-support standing pose when stopping
            heroGaitPhase_ = ExpDecay(heroGaitPhase_, 0.0f, 7.0f, dt);
        }
        const float yawRate = WrapAngleDiff(hms.yawRad, prevHeroYaw_) / std::max(dt, 0.004f);
        prevHeroYaw_ = hms.yawRad;
        const float wantLean = Clamp(yawRate * 0.045f * Clamp(heroSpeedSmooth_ / 4.5f, 0.0f, 1.0f), -0.22f, 0.22f);
        heroSteerLean_ = ExpDecay(heroSteerLean_, wantLean, 9.0f, dt);

        // Subtle sunlit Algiers dust puffs behind sneakers during fast sprinting!
        if (heroSprintBlend_ > 0.42f && hms.grounded && fxParticles_.size() < 220)
        {
            stepDustAccum_ += dt * heroSprintBlend_ * 6.5f;
            if (stepDustAccum_ >= 1.0f)
            {
                stepDustAccum_ -= 1.0f;
                FxParticle dp;
                dp.pos = {hms.position.x + RandRange(fxRng_, -0.18f, 0.18f),
                          hms.position.y + 0.06f,
                          hms.position.z + RandRange(fxRng_, -0.18f, 0.18f)};
                dp.vel = {-hms.velocity.x * 0.12f + RandRange(fxRng_, -0.25f, 0.25f),
                          RandRange(fxRng_, 0.22f, 0.55f),
                          -hms.velocity.z * 0.12f + RandRange(fxRng_, -0.25f, 0.25f)};
                dp.color = {0.72f, 0.67f, 0.58f};
                dp.alpha = 0.26f;
                dp.size = 0.12f;
                dp.grow = 0.42f;
                dp.life = 0.48f;
                dp.softness = 1.6f;
                fxParticles_.push_back(dp);
            }
        }
    }
    else
    {
        heroSpeedSmooth_ = 0.0f;
        heroSprintBlend_ = 0.0f;
        heroSteerLean_ = 0.0f;
    }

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
    if (cbEv.meleeWhoosh)
    {
        double mR = 0.0, mB = 0.0;
        Shield::NativeRuntimeScanner::ReadMonotonicClocks(mR, mB);
        std::lock_guard<std::mutex> slk(shieldMtx_);
        if (shield_.ValidateKrondariSlash(mR)) PushAudio(AE_KRONDARI_SLASH);
    }
    if (cbEv.hasMeleeHitFrame)
    {
        // Crisp steel glint spark along Krondari slash arc + lethal close-range melee hit check!
        const Vec3 hp = cbEv.lastMelee.origin + cbEv.lastMelee.forward * 1.05f;
        const Vec3 mFwd = cbEv.lastMelee.forward.Normalized();
        for (int k = 0; k < 6; ++k)
        {
            FxParticle p;
            p.pos = hp;
            p.vel = {RandRange(fxRng_, -1.4f, 1.4f), RandRange(fxRng_, 0.2f, 1.2f), RandRange(fxRng_, -1.4f, 1.4f)};
            p.color = {0.95f, 0.98f, 1.0f};
            p.alpha = 0.9f; p.size = 0.055f; p.life = 0.14f; p.softness = 1.9f; p.additive = true;
            fxParticles_.push_back(p);
        }
        // Check Krondari blade hit on armed rival gang bots
        for (auto& rv : missionRivals_)
        {
            if (!rv.active || rv.isDead) continue;
            const Vec3 to = rv.pos - hero_.GetState().position;
            const float d = LengthXZ(to);
            if (d < 3.05f && (d < 0.6f || (to.x * mFwd.x + to.z * mFwd.z) / d > 0.22f))
            {
                rv.hp -= 58.0f;
                rv.staggerTimerS = 0.42f;
                activeRivalFlashT_ = 0.28f;
                hitMarkerTimerS_ = 0.24f;
                SpawnImpactSparksAndDust(rv.pos + Vec3{0, 1.15f, 0}, mFwd * -1.0f, true);
                PushAudio(AE_HIT_CONFIRM);
                if (rv.hp <= 0.0f)
                {
                    rv.isDead = true;
                    rv.fall01 = 0.0f;
                    rv.deadTimerS = 28.0f;
                    rv.fallDirSign = 1.0f;
                    killMarkerTimerS_ = 0.42f;
                    ++totalKills_;
                    PushAudio(AE_KILL_CONFIRM);
                    missions_.NotifyRivalDefeated();
                    dinarScore_ += 280;
                    ++saveDirtyCounter_;
                }
            }
        }
        // Check Krondari blade hit on nearby NPCs / criminals / police
        for (auto& np : npcs_)
        {
            if (np.combatState == AlgerianNpc::CombatState::Dying ||
                np.combatState == AlgerianNpc::CombatState::Dead) continue;
            const Vec3 to = np.pos - hero_.GetState().position;
            const float d = LengthXZ(to);
            if (d < 2.95f && (d < 0.6f || (to.x * mFwd.x + to.z * mFwd.z) / d > 0.25f))
            {
                DamageNpc(np, 68.0f, np.pos + Vec3{0, 1.15f, 0}, mFwd, false);
                BroadcastGunshotPanic(hero_.GetState().position, 18.0f);
                break;
            }
        }
    }
    if (in.pendingWeaponSlot == 2 && voiceCooldownS_ <= 0.0f)
    {
        PushAudio(AE_VOICE_PISTOL);
        voiceCooldownS_ = 9.0f;
    }
    if (cbEv.pistolFired)
    {
        double mR = 0.0, mB = 0.0;
        Shield::NativeRuntimeScanner::ReadMonotonicClocks(mR, mB);
        {
            std::lock_guard<std::mutex> slk(shieldMtx_);
            (void)shield_.ValidatePistolShot(mR);
        }
        PushAudio(AE_PISTOL_SHOT);
        camShake_ = std::min(0.32f, camShake_ + 0.14f);
        camRecoilPitch_ = std::min(0.14f, camRecoilPitch_ + 0.034f);
        heroRecoilKick01_ = 1.0f;
        muzzleFlashT_ = 0.080f;
        const Vec3 ro = hasExactHeroSockets_ ? heroExactMuzzlePos_ : cbEv.lastShot.origin;
        const Vec3 rd = cbEv.lastShot.direction.Normalized();
        muzzleFlashPos_ = ro + rd * 0.06f;
        if (wantedStars_ < 5) wantedStars_ = std::min(5, wantedStars_ + 1);
        wantedDecayTimer_ = 28.0f;

        // 1. Exact OBB + terrain barrier raycast FIRST so bullets stop on walls with sparks & limestone dust!
        float wallDist = 72.0f;
        Vec3 wallHitPos = ro + rd * 72.0f;
        Vec3 wallHitNorm{0.0f, 1.0f, 0.0f};
        const bool hitWall = RaycastBarriers(ro, rd, 72.0f, wallDist, wallHitPos, wallHitNorm);

        // 2. Find closest valid human hit (armed rival gang bot OR citizen/police/criminal) strictly BEFORE wall!
        float bestHitT = wallDist;
        int hitRivalIdx = -1;
        int hitNpcIdx = -1;
        bool bestHeadshot = false;
        Vec3 bestHitPos = wallHitPos;

        for (int ri = 0; ri < 6; ++ri)
        {
            const auto& rv = missionRivals_[ri];
            if (!rv.active || rv.isDead) continue;
            const Vec3 headC = rv.pos + Vec3{0.0f, 1.58f, 0.0f};
            const Vec3 bodyC = rv.pos + Vec3{0.0f, 1.00f, 0.0f};
            const float th = (headC - ro).Dot(rd);
            if (th > 0.35f && th < bestHitT && ((headC - ro) - rd * th).LengthSq() < 0.28f * 0.28f)
            {
                bestHitT = th; hitRivalIdx = ri; hitNpcIdx = -1; bestHeadshot = true; bestHitPos = ro + rd * th;
                continue;
            }
            const float tb = (bodyC - ro).Dot(rd);
            if (tb > 0.35f && tb < bestHitT && ((bodyC - ro) - rd * tb).LengthSq() < 0.62f * 0.62f)
            {
                bestHitT = tb; hitRivalIdx = ri; hitNpcIdx = -1; bestHeadshot = false; bestHitPos = ro + rd * tb;
            }
        }
        for (size_t ni = 0; ni < npcs_.size(); ++ni)
        {
            const auto& np = npcs_[ni];
            if (np.combatState == AlgerianNpc::CombatState::Dying ||
                np.combatState == AlgerianNpc::CombatState::Dead ||
                np.isPraying) continue;
            const bool isDucking = (np.combatState == AlgerianNpc::CombatState::ProneDuck);
            const float headY = isDucking ? 0.44f : (1.56f * np.heightScale);
            const float bodyY = isDucking ? 0.30f : (0.98f * np.heightScale);
            const Vec3 headC = np.pos + Vec3{0.0f, headY, 0.0f};
            const Vec3 bodyC = np.pos + Vec3{0.0f, bodyY, 0.0f};
            const float th = (headC - ro).Dot(rd);
            if (th > 0.35f && th < bestHitT && ((headC - ro) - rd * th).LengthSq() < 0.28f * 0.28f)
            {
                bestHitT = th; hitNpcIdx = static_cast<int>(ni); hitRivalIdx = -1; bestHeadshot = true; bestHitPos = ro + rd * th;
                continue;
            }
            const float tb = (bodyC - ro).Dot(rd);
            const float bodyR = isDucking ? 0.56f : 0.52f;
            if (tb > 0.35f && tb < bestHitT && ((bodyC - ro) - rd * tb).LengthSq() < bodyR * bodyR)
            {
                bestHitT = tb; hitNpcIdx = static_cast<int>(ni); hitRivalIdx = -1; bestHeadshot = false; bestHitPos = ro + rd * tb;
            }
        }

        // Apply hit damage OR wall impact dust/sparks!
        if (hitRivalIdx >= 0)
        {
            auto& rv = missionRivals_[hitRivalIdx];
            const float dmg = bestHeadshot ? 120.0f : 44.0f;
            rv.hp -= dmg;
            rv.staggerTimerS = 0.38f;
            activeRivalFlashT_ = 0.25f;
            hitMarkerTimerS_ = 0.24f;
            if (bestHeadshot) headshotMarkerTimerS_ = 0.34f;
            SpawnImpactSparksAndDust(bestHitPos, rd * -1.0f, true);
            PushAudio(AE_HIT_CONFIRM);
            if (rv.hp <= 0.0f)
            {
                rv.hp = 0.0f;
                rv.isDead = true;
                rv.fall01 = 0.0f;
                rv.deadTimerS = 28.0f;
                rv.bloodPool01 = 0.0f;
                const Vec2 rf{std::sin(rv.yawRad), -std::cos(rv.yawRad)};
                rv.fallDirSign = (rf.x * rd.x + rf.y * rd.z < 0.0f) ? 1.0f : -1.0f;
                killMarkerTimerS_ = 0.42f;
                ++totalKills_;
                PushAudio(AE_KILL_CONFIRM);
                missions_.NotifyRivalDefeated();
                dinarScore_ += bestHeadshot ? 320 : 250;
                ++saveDirtyCounter_;
            }
        }
        else if (hitNpcIdx >= 0)
        {
            auto& np = npcs_[static_cast<size_t>(hitNpcIdx)];
            const float dmg = bestHeadshot ? 120.0f : 56.0f;
            DamageNpc(np, dmg, bestHitPos, rd, bestHeadshot);
        }
        else if (hitWall)
        {
            SpawnImpactSparksAndDust(wallHitPos, wallHitNorm, false);
        }

        // Crisp stopped tracer terminating cleanly at hit target / building facade!
        BulletTracer tr;
        tr.start = ro;
        tr.end = bestHitPos;
        tr.age = 0.0f; tr.life = 0.11f;
        tracers_.push_back(tr);

        // Broadcast realistic 58m gunshot panic -> NPCs sprint flee OR drop flat prone covering heads, traffic accelerates!
        BroadcastGunshotPanic(ro, 58.0f);

        // Eject hot spinning golden brass 9mm shell casing to the right!
        const Vec3 rightDir = rd.Cross({0.0f, 1.0f, 0.0f}).Normalized();
        {
            FxParticle br{};
            br.pos = ro - rd * 0.14f + rightDir * 0.04f;
            br.vel = rightDir * RandRange(fxRng_, 1.6f, 2.7f) + Vec3{0.0f, RandRange(fxRng_, 1.4f, 2.2f), 0.0f} - rd * 0.5f;
            br.color = {0.98f, 0.78f, 0.28f};
            br.alpha = 0.96f; br.size = 0.028f; br.grow = 0.0f; br.life = 0.48f; br.softness = 2.0f; br.additive = false;
            fxParticles_.push_back(br);
        }
        // Bright golden muzzle flash sparks + crisp gunpowder smoke puff!
        for (int s = 0; s < 5; ++s)
        {
            FxParticle sp;
            sp.pos = muzzleFlashPos_;
            sp.vel = rd * RandRange(fxRng_, 3.2f, 6.8f) +
                     Vec3{RandRange(fxRng_, -1.1f, 1.1f), RandRange(fxRng_, -0.5f, 1.2f), RandRange(fxRng_, -1.1f, 1.1f)};
            sp.color = {1.0f, 0.80f, 0.30f};
            sp.alpha = 0.95f; sp.size = 0.13f; sp.grow = -0.48f; sp.life = 0.085f; sp.softness = 1.8f; sp.additive = true;
            fxParticles_.push_back(sp);
        }
        FxParticle mp;
        mp.pos = muzzleFlashPos_;
        mp.vel = rd * 2.1f + Vec3{0, 0.65f, 0};
        mp.color = {0.86f, 0.88f, 0.92f};
        mp.alpha = 0.62f; mp.size = 0.12f; mp.grow = 0.60f; mp.life = 0.58f; mp.softness = 1.3f;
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

    // v17.0.0 CRITICAL FIX: brake MUST be 0.0f for parked vehicles! (brake=0.85f triggered automatic reverse gear on ALL 7 parked cars!)
    const Core::VehicleControlInput parkedIn{0.0f, 0.0f, 0.0f, true, false, false, false, false, false};

    // Step Yamaha TMAX 560 + 3 hyperbikes (player-driven gets vIn, parked get neutral) + substepped anti-tunneling solid barrier collision!
    const Vec3 prevTmax = tmax_.GetState().position;
    std::array<Vec3, 3> prevBikePos{};
    for (size_t bi = 0; bi < bikes_.size() && bi < prevBikePos.size(); ++bi)
    {
        prevBikePos[bi] = bikes_[bi].GetState().position;
    }
    tmax_.Step((activeVehicleIdx_ == 0) ? vIn : parkedIn, world_, dt);
    for (size_t bi = 0; bi < bikes_.size(); ++bi)
    {
        const bool drivenBike = (activeVehicleIdx_ == kSportBikeIdxBase + static_cast<int>(bi));
        bikes_[bi].Step(drivenBike ? vIn : parkedIn, world_, dt);
    }
    // Anti-tunneling barrier resolve for EVERY two-wheeler (TMAX + hyperbikes)
    auto resolveTwoWheelerBarriers = [&](Core::TwoWheelerSim& tw, const Vec3& prevPos, bool playerDriven)
    {
        float bImp = 0.0f;
        bool hitB = false;
        Vec3& twPos = tw.GetPosition();
        Vec3& twVel = tw.GetVelocity();
        const float tDisp = LengthXZ(twPos - prevPos);
        if (playerDriven && tDisp > 1.0f)
        {
            const int sub = std::min(4, static_cast<int>(std::ceil(tDisp / 0.95f)));
            Vec3 sw = prevPos;
            for (int si = 1; si <= sub; ++si)
            {
                sw.x = Lerp(prevPos.x, twPos.x, static_cast<float>(si) / static_cast<float>(sub));
                sw.z = Lerp(prevPos.z, twPos.z, static_cast<float>(si) / static_cast<float>(sub));
                float sImp = 0.0f;
                if (ResolveCircleBarriers(sw, twVel, 0.92f, sImp))
                {
                    bImp = std::max(bImp, sImp);
                    twPos.x = sw.x;
                    twPos.z = sw.z;
                    hitB = true;
                    break;
                }
            }
        }
        float fImp = 0.0f;
        if (ResolveCircleBarriers(twPos, twVel, 0.92f, fImp))
        {
            bImp = std::max(bImp, fImp);
            hitB = true;
        }
        if (hitB)
        {
            tw.RecomputeSpeed();
            if (playerDriven && bImp > 3.8f)
            {
                SpawnImpactSparks(twPos, 10);
                PushAudio(AE_CRASH);
                camShake_ = std::min(0.45f, bImp * 0.032f);
                if (voiceCooldownS_ <= 0.0f) { PushAudio(AE_VOICE_CRASH); voiceCooldownS_ = 7.5f; }
            }
        }
    };
    resolveTwoWheelerBarriers(tmax_, prevTmax, activeVehicleIdx_ == 0);
    for (size_t bi = 0; bi < bikes_.size(); ++bi)
    {
        resolveTwoWheelerBarriers(bikes_[bi], prevBikePos[bi], activeVehicleIdx_ == kSportBikeIdxBase + static_cast<int>(bi));
    }
    if (IsTwoWheelerIndex(activeVehicleIdx_))
    {
        const Core::TwoWheelerSim& ts = *ActiveTwoWheeler();
        hero_.MutableState().position = ts.GetPosition() + Vec3{0, 0.82f, 0};
        hero_.MutableState().yawRad = ts.GetYaw();
        if (in.pulseHorn) PushAudio(AE_TMAX_BEEP);
        if (ts.GetCollidedThisStep() && ts.GetImpactSpeedMs() > 5.0f)
        {
            SpawnImpactSparks(ts.GetPosition(), 8);
            PushAudio(AE_CRASH);
            camShake_ = std::min(0.45f, ts.GetImpactSpeedMs() * 0.03f);
            if (voiceCooldownS_ <= 0.0f) { PushAudio(AE_VOICE_CRASH); voiceCooldownS_ = 8.0f; }
        }
        if (RadToDeg(ts.GetWheelieAngleRad()) > 13.0f && wheelieVoiceCooldownS_ <= 0.0f)
        {
            PushAudio(AE_VOICE_WHEELIE);
            wheelieVoiceCooldownS_ = 14.0f;
        }
        if (ts.GetSpeedKmh() > 120.0f && fastTmaxVoiceCooldownS_ <= 0.0f)
        {
            PushAudio(AE_VOICE_FAST_TMAX);
            fastTmaxVoiceCooldownS_ = 16.0f;
        }
    }

    // Step all 7 Algerian cars + substepped anti-tunneling solid barrier collision!
    for (size_t i = 0; i < cars_.size(); ++i)
    {
        const bool driven = (activeVehicleIdx_ == static_cast<int>(i + 1));
        const Vec3 prevPos = cars_[i].GetState().position;
        // v17.0.0: Skip redundant 120Hz physics substeps on already-settled parked cars (rock-solid stillness + higher FPS!)
        if (!driven && cars_[i].GetState().grounded && cars_[i].GetState().speedMs < 0.08f)
        {
            auto& pms = cars_[i].MutableState();
            pms.velocity = {0.0f, 0.0f, 0.0f};
            pms.yawRate = 0.0f;
            pms.speedMs = 0.0f;
            pms.speedKmh = 0.0f;
            pms.gear = 1;
            pms.reverseLightsOn = false;
            pms.brakeLightsOn = false;
        }
        else
        {
            cars_[i].Step(driven ? vIn : parkedIn, world_, dt);
        }
        if (driven)
        {
            float cImp = 0.0f;
            auto& cms = cars_[i].MutableState();
            const Vec3 disp = cms.position - prevPos;
            const float distXZ = LengthXZ(disp);
            bool hitWall = false;
            if (distXZ > 1.2f)
            {
                const int sub = std::min(4, static_cast<int>(std::ceil(distXZ / 1.15f)));
                Vec3 sweepPos = prevPos;
                for (int si = 1; si <= sub; ++si)
                {
                    sweepPos.x = Lerp(prevPos.x, cms.position.x, static_cast<float>(si) / static_cast<float>(sub));
                    sweepPos.z = Lerp(prevPos.z, cms.position.z, static_cast<float>(si) / static_cast<float>(sub));
                    float sImp = 0.0f;
                    if (ResolveCircleBarriers(sweepPos, cms.velocity, 1.55f, sImp))
                    {
                        cImp = std::max(cImp, sImp);
                        cms.position.x = sweepPos.x;
                        cms.position.z = sweepPos.z;
                        hitWall = true;
                        break;
                    }
                }
            }
            float fImp = 0.0f;
            if (ResolveCircleBarriers(cms.position, cms.velocity, 1.55f, fImp))
            {
                cImp = std::max(cImp, fImp);
                hitWall = true;
            }
            if (hitWall)
            {
                cms.speedMs = LengthXZ(cms.velocity);
                cms.speedKmh = cms.speedMs * 3.6f;
                if (cImp > 3.6f)
                {
                    SpawnImpactSparks(cms.position, 14);
                    PushAudio(AE_CRASH);
                    camShake_ = std::min(0.55f, cImp * 0.036f);
                    if (voiceCooldownS_ <= 0.0f) { PushAudio(AE_VOICE_CRASH); voiceCooldownS_ = 7.5f; }
                }
            }
            // High-speed vehicle-vs-pedestrian lethal impact (realistic physics & panic!)
            if (std::abs(cms.speedMs) > 6.2f)
            {
                const Vec3 vDir = (LengthXZ(cms.velocity) > 0.1f) ? cms.velocity.Normalized() : Vec3{std::sin(cms.yawRad), 0, -std::cos(cms.yawRad)};
                for (auto& np : npcs_)
                {
                    if (np.combatState == AlgerianNpc::CombatState::Dying ||
                        np.combatState == AlgerianNpc::CombatState::Dead ||
                        np.isSeated || np.seatedExact || np.isPraying) continue;
                    if (LengthXZ(np.pos - cms.position) < 2.05f)
                    {
                        const float dmg = (std::abs(cms.speedMs) > 10.5f) ? 140.0f : 65.0f;
                        DamageNpc(np, dmg, np.pos + Vec3{0, 0.9f, 0}, vDir, false);
                        camShake_ = std::min(0.45f, camShake_ + 0.18f);
                        BroadcastGunshotPanic(cms.position, 24.0f);
                    }
                }
            }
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
        if (!tmaxHidden_) consider(0, tmax_.GetState().position);
        for (size_t i = 0; i < bikes_.size(); ++i)
        {
            if (!bikeHidden_[i]) consider(kSportBikeIdxBase + static_cast<int>(i), bikes_[i].GetState().position);
        }
        for (size_t i = 0; i < cars_.size(); ++i)
        {
            if (!carHidden_[i]) consider(static_cast<int>(i + 1), cars_[i].GetState().position);
        }
    }

    // Solid vehicle-vs-vehicle & player-vs-vehicle bumper collisions (ZERO ghosting!)
    ResolveVehicleToVehicleAndHero();
    // Re-sync hero coordinates if driven vehicle was pushed out by a collision
    if (IsTwoWheelerIndex(activeVehicleIdx_))
    {
        Core::TwoWheelerSim& ts = *ActiveTwoWheeler();
        // Smooth Turbo Nitro boost (TMAX: 215 km/h ceiling · hyperbikes: 299 km/h factory limiter)!
        const float nitroCap = (activeVehicleIdx_ == 0) ? 215.0f : 299.0f;
        const float nitroAccel = (activeVehicleIdx_ == 0) ? 11.5f : 16.0f;
        if ((nitroHeld_ || nitroBurstT_ > 0.0f) && nitro01_ > 0.02f && ts.GetSpeedKmh() < nitroCap)
        {
            const Vec3 twPos = ts.GetPosition();
            const float twYaw = ts.GetYaw();
            const Vec3 fwd{std::sin(twYaw), 0, -std::cos(twYaw)};
            Vec3& twVel = ts.GetVelocity();
            twVel += fwd * (nitroAccel * dt);
            ts.RecomputeSpeed();
            nitro01_ = std::max(0.0f, nitro01_ - dt * 0.28f);
            camShake_ = std::max(camShake_, 0.038f);
            (void)twPos;
        }
        else
        {
            nitro01_ = std::min(1.0f, nitro01_ + dt * 0.11f);
        }
        hero_.MutableState().position = ts.GetPosition() + Vec3{0, 0.82f, 0};
        insideGrandCafe_ = false;
        insideMosque_ = false;
        salat_.Update(dt, false);
        const float cd = LengthXZ(ts.GetPosition() - grandCafePos_);
        cafeProx01_ = Clamp(1.0f - (cd - 10.0f) / 24.0f, 0.0f, 0.45f);
    }
    else if (IsCarIndex(activeVehicleIdx_))
    {
        auto& cms = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].MutableState();
        // Smooth Turbo Nitro boost + blue-amber exhaust flame puffs on active car!
        if ((nitroHeld_ || nitroBurstT_ > 0.0f) && nitro01_ > 0.02f && cms.speedKmh < 245.0f)
        {
            const Vec3 fwd{std::sin(cms.yawRad), 0, -std::cos(cms.yawRad)};
            cms.velocity += fwd * (14.0f * dt);
            cms.speedMs = LengthXZ(cms.velocity);
            cms.speedKmh = cms.speedMs * 3.6f;
            nitro01_ = std::max(0.0f, nitro01_ - dt * 0.26f);
            camShake_ = std::max(camShake_, 0.042f);
            if (fxParticles_.size() < 200)
            {
                FxParticle nf;
                nf.pos = cms.position - fwd * 2.15f + Vec3{0.0f, 0.32f, 0.0f};
                nf.vel = -fwd * 4.5f + Vec3{RandRange(fxRng_, -0.4f, 0.4f), 0.3f, RandRange(fxRng_, -0.4f, 0.4f)};
                nf.color = {0.28f, 0.68f, 1.0f};
                nf.alpha = 0.88f; nf.size = 0.22f; nf.grow = 0.45f; nf.life = 0.14f; nf.additive = true;
                fxParticles_.push_back(nf);
            }
        }
        else
        {
            nitro01_ = std::min(1.0f, nitro01_ + dt * 0.11f);
        }
        // Smooth 3D wheel spin & front Ackerman steering angle for RenderDrivenCarWheels!
        const Vec3 cfwd{std::sin(cms.yawRad), 0, -std::cos(cms.yawRad)};
        const float signedSpd = cms.velocity.Dot(cfwd);
        wheelSpinRad_ = std::fmod(wheelSpinRad_ + (signedSpd / 0.34f) * dt, Core::kTwoPi);
        const float targetSteer = 0.5f * (cms.wheels[0].steerRad + cms.wheels[1].steerRad);
        steerSmoothRad_ = ExpDecay(steerSmoothRad_, targetSteer, 14.0f, dt);

        // Algiers Coastal & Boulevard Speed Trap Radars (+2,500 DA reward if > 82 km/h!)
        if (speedTrapCooldown_ <= 0.0f && cms.speedKmh > 82.0f)
        {
            static constexpr float kTraps[][2] = {
                {0.0f, -86.0f}, {0.0f, 86.0f}, {72.0f, -310.0f}, {-275.0f, -278.0f}, {0.0f, 308.0f}
            };
            for (const auto& tr : kTraps)
            {
                if (std::hypot(cms.position.x - tr[0], cms.position.z - tr[1]) < 12.5f)
                {
                    dinarScore_ += 2500;
                    speedTrapFlashT_ = 1.6f;
                    speedTrapCooldown_ = 9.0f;
                    if (cms.speedKmh > 130.0f && wantedStars_ < 3) { wantedStars_++; wantedDecayTimer_ = 22.0f; }
                    break;
                }
            }
        }
        insideGrandCafe_ = false;
        insideMosque_ = false;
        salat_.Update(dt, false);
        const float cd = LengthXZ(cms.position - grandCafePos_);
        cafeProx01_ = Clamp(1.0f - (cd - 10.0f) / 24.0f, 0.0f, 0.45f);
    }

    // Decay transient v5 gameplay timers cleanly
    if (mountAnimT_ > 0.0f) mountAnimT_ = std::max(0.0f, mountAnimT_ - dt * 1.9f);
    if (muzzleFlashT_ > 0.0f) muzzleFlashT_ = std::max(0.0f, muzzleFlashT_ - dt);
    if (nitroBurstT_ > 0.0f) nitroBurstT_ = std::max(0.0f, nitroBurstT_ - dt);
    if (speedTrapFlashT_ > 0.0f) speedTrapFlashT_ = std::max(0.0f, speedTrapFlashT_ - dt);
    if (speedTrapCooldown_ > 0.0f) speedTrapCooldown_ = std::max(0.0f, speedTrapCooldown_ - dt);
    camRecoilPitch_ = ExpDecay(camRecoilPitch_, 0.0f, 12.0f, dt);
    if (wantedStars_ > 0)
    {
        wantedDecayTimer_ -= dt;
        if (wantedDecayTimer_ <= 0.0f)
        {
            wantedStars_--;
            wantedDecayTimer_ = 22.0f;
        }
    }
    else if (IsCarIndex(activeVehicleIdx_))
    {
        const auto& cs = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState();
        hero_.MutableState().position = cs.position + Vec3{0, 0.90f, 0};
    }

    // v8.0.0: Step 14-bone Hero Animation State Blender (exact weapon grips, 3-stage smoking, recoil, phone, sitting!)
    {
        const auto& hsNow = hero_.GetState();
        const float yawRate = WrapAngleDiff(hsNow.yawRad, prevHeroYaw_) / std::max(dt, 0.004f);
        const Vec2 hFwd{std::sin(hsNow.yawRad), -std::cos(hsNow.yawRad)};
        const float yF = world_.SampleTerrainHeight(hsNow.position.x + hFwd.x * 0.45f, hsNow.position.z + hFwd.y * 0.45f);
        const float yB = world_.SampleTerrainHeight(hsNow.position.x - hFwd.x * 0.45f, hsNow.position.z - hFwd.y * 0.45f);
        const float slopeRad = std::atan2(yF - yB, 0.90f);

        heroRecoilKick01_ = ExpDecay(heroRecoilKick01_, 0.0f, 18.0f, dt);
        const bool isSlashing = (hsNow.arsenal.actionState == Core::WeaponActionState::MeleeSlashLight1 ||
                                 hsNow.arsenal.actionState == Core::WeaponActionState::MeleeSlashLight2 ||
                                 hsNow.arsenal.actionState == Core::WeaponActionState::MeleeThrustHeavy);

        Core::RightArmAction armAct = Core::RightArmAction::NaturalSwing;
        float smokeDrag = 0.0f;
        if (sittingInCafe_)
        {
            armAct = Core::RightArmAction::SipTea;
        }
        else if (hsNow.arsenal.activeSlot == Core::WeaponSlot::Pistol9mm)
        {
            armAct = (in.aim || in.attack || muzzleFlashT_ > 0.01f || hsNow.arsenal.adsBlend01 > 0.15f)
                   ? Core::RightArmAction::PistolAim
                   : Core::RightArmAction::PistolReady;
        }
        else if (hsNow.arsenal.activeSlot == Core::WeaponSlot::KrondariKnife)
        {
            armAct = (in.attack || isSlashing)
                   ? Core::RightArmAction::KnifeSlash
                   : Core::RightArmAction::KnifeHold;
        }
        else if (hsNow.smoking.state == Core::SmokingState::FlickingLighter ||
                 hsNow.smoking.state == Core::SmokingState::LightingTip)
        {
            armAct = Core::RightArmAction::SmokeLight;
            smokeDrag = 1.0f;
        }
        else if (hsNow.smoking.state == Core::SmokingState::Inhaling)
        {
            armAct = Core::RightArmAction::SmokeInhale;
            smokeDrag = 1.0f;
        }
        else if (hsNow.smoking.state == Core::SmokingState::Exhaling)
        {
            armAct = Core::RightArmAction::SmokeExhale;
        }
        else if (hsNow.smoking.state != Core::SmokingState::None)
        {
            armAct = Core::RightArmAction::SmokePuff;
        }
        else if (heroPhoneCallOn_)
        {
            armAct = Core::RightArmAction::PhoneEar;
        }
        else if (in.pulseGreet)
        {
            armAct = Core::RightArmAction::WaveGreet;
        }

        const float lookYaw = Clamp(WrapAngleDiff(camYawRad_, hsNow.yawRad) * 0.45f, -0.58f, 0.58f);
        // Feed the animator the live post-collision ground velocity; smoothing it here would
        // make the foot phase lag the character during starts/stops and visibly slide the soles.
        heroBlender_.Step(dt, LengthXZ(hsNow.velocity), 2.4f, 6.2f, hsNow.grounded,
                          heroCrouchToggle_ || hsNow.mode == Core::LocomotionMode::Crouching, sittingInCafe_, yawRate, slopeRad,
                          armAct, lookYaw, worldTimeS_, 1.80f, hsNow.velocity.y, hsNow.landingImpactMs);
        // Smooth continuous crouch / peek-fire blend (drops cleanly behind cover, lifts slightly to peek-fire!)
        if (heroCrouch01_ > 0.005f)
            heroBlender_.current.crouch01 = std::max(heroBlender_.current.crouch01 * 0.25f, heroCrouch01_);
        heroBlender_.current.recoilKick01 = heroRecoilKick01_;
        heroBlender_.current.slashPhase01 = isSlashing
            ? Clamp(hsNow.arsenal.actionTimerS / 0.34f, 0.0f, 1.0f)
            : std::fmod(worldTimeS_ * 3.2f, 1.0f);
        heroBlender_.current.smokeDrag01 = ExpDecay(heroBlender_.current.smokeDrag01, smokeDrag, 9.5f, dt);

        // Sync exact world-space bone sockets -> cigarette ember smoke, exhale plume, lighter light & gun muzzle match 0.000mm!
        if (activeVehicleIdx_ == -1 && extGlbs_[60].ready)
        {
            Core::HumanPoseParams sp = heroBlender_.current;
            sp.heightM = extGlbs_[60].skeleton.heightM;
            const auto sock = Core::ComputeHumanSockets14(extGlbs_[60].skeleton, sp);
            const float rollZ = Clamp(heroSteerLean_ * 0.45f, -0.11f, 0.11f);
            const Mat4 hm = Mat4::TransformWorld(hsNow.position, hsNow.yawRad, 0.0f, rollZ, {1.02f, 1.02f, 1.02f});
            auto xformPt = [](const Mat4& m, const Vec3& v) noexcept {
                return Vec3{
                    m.m[0]*v.x + m.m[4]*v.y + m.m[8]*v.z  + m.m[12],
                    m.m[1]*v.x + m.m[5]*v.y + m.m[9]*v.z  + m.m[13],
                    m.m[2]*v.x + m.m[6]*v.y + m.m[10]*v.z + m.m[14]
                };
            };
            Mat4 rhM{};
            for (int k = 0; k < 16; ++k) rhM.m[k] = sock.rightHandMat.m[k];
            const Mat4 gunM = hm * rhM * Mat4::RotateX(-Core::kHalfPi)
                            * Mat4::Translate({0.0f, 0.048f, -0.040f}) * Mat4::Scale({1.14f, 1.14f, 1.14f});
            heroExactMuzzlePos_ = xformPt(gunM, {0.0f, 0.024f, -0.132f});
            heroExactMouthPos_  = xformPt(hm, sock.mouthPos);
            const bool cigAtLips = (hsNow.smoking.state == Core::SmokingState::LightingTip ||
                                    hsNow.smoking.state == Core::SmokingState::FlickingLighter ||
                                    hsNow.smoking.state == Core::SmokingState::Inhaling);
            const float cigLen = 0.025f + 0.062f * Clamp(hsNow.smoking.cigaretteRemaining, 0.0f, 1.0f);
            heroExactTipPos_ = cigAtLips
                             ? xformPt(hm, sock.mouthPos + Vec3{0.008f, -0.005f, -cigLen})
                             : xformPt(hm * rhM, {0.015f, -0.032f, -cigLen});
            hasExactHeroSockets_ = true;
            if (hsNow.smoking.state != Core::SmokingState::None)
            {
                auto& sm = hero_.MutableState().smoking;
                sm.mouthWorldPos = heroExactMouthPos_;
                sm.tipWorldPos   = heroExactTipPos_;
            }
        }
        else
        {
            hasExactHeroSockets_ = false;
        }

        if (muzzleFlashT_ > 0.01f) gunshotAlertTimerS_ = 4.5f;
        else gunshotAlertTimerS_ = std::max(0.0f, gunshotAlertTimerS_ - dt);
    }

    // v7.0.0/v8.0.0: Timers for missions, combat feedback & panic audio
    if (hitMarkerTimerS_ > 0.0f) hitMarkerTimerS_ = std::max(0.0f, hitMarkerTimerS_ - dt);
    if (killMarkerTimerS_ > 0.0f) killMarkerTimerS_ = std::max(0.0f, killMarkerTimerS_ - dt);
    if (headshotMarkerTimerS_ > 0.0f) headshotMarkerTimerS_ = std::max(0.0f, headshotMarkerTimerS_ - dt);
    if (panicAudioCdS_ > 0.0f) panicAudioCdS_ = std::max(0.0f, panicAudioCdS_ - dt);
    if (pickupFlashT_ > 0.0f) pickupFlashT_ = std::max(0.0f, pickupFlashT_ - dt);
    if (currentGangDialogTimerS_ > 0.0f) currentGangDialogTimerS_ = std::max(0.0f, currentGangDialogTimerS_ - dt);
    if (activeRivalFlashT_ > 0.0f) activeRivalFlashT_ = std::max(0.0f, activeRivalFlashT_ - dt);
    if (playerHitFlashT_ > 0.0f) playerHitFlashT_ = std::max(0.0f, playerHitFlashT_ - dt);
    if (arrestTeleportT_ > 0.0f)
    {
        arrestTeleportT_ = std::max(0.0f, arrestTeleportT_ - dt);
        if (arrestTeleportT_ == 0.0f) TeleportToDistrict(4); // Simulate ride to DGSN 1548 under the black fade
    }
    if (bustedBannerT_ > 0.0f) bustedBannerT_ = std::max(0.0f, bustedBannerT_ - dt);
    if (escapedBannerT_ > 0.0f) escapedBannerT_ = std::max(0.0f, escapedBannerT_ - dt);
    if (policeDamageCdS_ > 0.0f) policeDamageCdS_ = std::max(0.0f, policeDamageCdS_ - dt);

    if (missions_.StepGang(dt, pPos, insideGrandCafe_, wantedStars_, dinarScore_))
    {
        ++saveDirtyCounter_;
        if (missions_.GetJustPickedAmount() > 0)
        {
            lastPickupAmount_ = missions_.GetJustPickedAmount();
            pickupFlashT_ = 2.4f;
            PushAudio(AE_VOICE_GREET);
        }
        const int doneId = missions_.GetJustCompletedMissionId();
        if (doneId >= 0)
        {
            for (auto& rv : missionRivals_) rv.active = false;
            currentGangDialogMissionId_ = doneId;
            currentGangDialogIsDone_ = true;
            currentGangDialogTimerS_ = 7.0f;
            PushAudio(static_cast<AudioEventCode>(AE_MISSION_DONE_BASE + doneId));
        }
    }
    {
        const auto atr = missions_.ConsumeAudioTrigger();
        if (atr.missionId >= 0 && !atr.isComplete)
        {
            currentGangDialogMissionId_ = atr.missionId;
            currentGangDialogIsDone_ = false;
            currentGangDialogTimerS_ = std::max(7.2f, missions_.GetActiveMission().parleyDurationS);
            PushAudio(static_cast<AudioEventCode>(AE_MISSION_MEET_BASE + atr.missionId));
        }
        if (missions_.ConsumeJustEnteredAction())
        {
            const auto& am = missions_.GetActiveMission();
            if (am.rivalCount > 0) SpawnMissionRivals(am.rivalCount, am.targetX, am.targetZ);
            if (am.actionWantedStars > wantedStars_)
            {
                wantedStars_ = std::min(5, am.actionWantedStars);
                wantedDecayTimer_ = 38.0f;
                PushAudio(AE_POLICE_ALERT);
            }
        }
    }

    // v9.0.0: Hanout Ammi Omar proximity, live dodane speedbump thump, concrete footsteps & ambient voices!
    StepRealismAudioAndHanout(dt);

    // Advance AI traffic & TMAX wheel rotation phases for physical GPU spinning wheels!
    trafficWheelSpin_ = std::fmod(trafficWheelSpin_ + dt * 11.5f, Core::kTwoPi * 32.0f);
    tmaxWheelSpin_    = std::fmod(tmaxWheelSpin_ + tmax_.GetState().speedMs * dt / 0.30f, Core::kTwoPi * 32.0f);

    // Step GTA armed police cruisers, street-criminal pursuit & active rival gang ambush bots!
    StepPoliceAndGangEntities(dt);

    // Track collisions-per-second & optional adaptive FPS guard for Debug Overlay
    collisionWindowS_ += dt;
    if (collisionWindowS_ >= 1.0f)
    {
        collisionsPerSec_ = static_cast<float>(collisionAccum_) / collisionWindowS_;
        collisionAccum_ = 0;
        collisionWindowS_ = 0.0f;
    }
    lastFrameMs_ = 1000.0f / std::max(smoothedFps_, 1.0f);
    if (autoFpsGuard_)
    {
        // Preserve full-resolution textures/shadows; shed distant scene work only when
        // sustained frame time is poor, then restore the budget slowly after headroom returns.
        if (smoothedFps_ < 25.0f)
        {
            autoFpsLowTimer_ += dt;
            autoFpsAdjustTimer_ += dt;
            if (autoFpsLowTimer_ >= 2.5f && autoFpsAdjustTimer_ >= 1.5f)
            {
                autoFpsAdjustTimer_ = 0.0f;
                drawDistanceM_ = std::max(180.0f, drawDistanceM_ - 28.0f);
                maxNpcDraw_ = std::max(10, maxNpcDraw_ - 3);
                maxTrafficDraw_ = std::max(12, maxTrafficDraw_ - 4);
            }
        }
        else if (smoothedFps_ > 40.0f)
        {
            autoFpsLowTimer_ = std::max(0.0f, autoFpsLowTimer_ - dt * 2.0f);
            autoFpsAdjustTimer_ += dt;
            if (autoFpsAdjustTimer_ >= 1.25f)
            {
                autoFpsAdjustTimer_ = 0.0f;
                drawDistanceM_ = std::min(360.0f, drawDistanceM_ + 18.0f);
                maxNpcDraw_ = std::min(34, maxNpcDraw_ + 2);
                maxTrafficDraw_ = std::min(36, maxTrafficDraw_ + 2);
            }
        }
        else
        {
            autoFpsLowTimer_ = std::max(0.0f, autoFpsLowTimer_ - dt * 0.5f);
            autoFpsAdjustTimer_ = 0.0f;
        }
    }

    // Step 220 autonomous living Algerian AI pedestrian bots (ORCA/RVO + obstacle avoidance + ZERO clipping!)
    StepAlgerianNpcs(dt);

    // Feed live parked-vehicle dynamic obstacles so AI traffic yields realistically & NEVER clips parked cars!
    {
        std::vector<Core::TrafficObstacle> dynObs;
        dynObs.reserve(12);
        for (size_t twI = 0; twI < (1 + bikes_.size()); ++twI)
        {
            const bool isBike = (twI > 0);
            const int twIdx = isBike ? (kSportBikeIdxBase + static_cast<int>(twI - 1)) : 0;
            const bool hidden = isBike ? bikeHidden_[twI - 1] : tmaxHidden_;
            if (activeVehicleIdx_ == twIdx || hidden) continue;
            const Vec3 tp = isBike ? bikes_[twI - 1].GetState().position : tmax_.GetState().position;
            dynObs.push_back({tp.x, tp.z, 1.35f});
        }
        for (size_t ci = 0; ci < cars_.size(); ++ci)
        {
            if (activeVehicleIdx_ == static_cast<int>(ci + 1) || carHidden_[ci]) continue;
            const auto& cp = cars_[ci].GetState().position;
            dynObs.push_back({cp.x, cp.z, 2.35f});
        }
        for (const auto& pc : parkedCruisers_)
        {
            dynObs.push_back({pc.pos.x, pc.pos.z, 2.45f});
        }
        traffic_.SetDynamicObstacles(dynObs);
    }

    // Step 28 live bidirectional AI Algiers traffic vehicles (IDM radar + corner braking + deadlock breaker!)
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

    // Compute smooth proximity to nearest Algiers mosque (Djamaa el Djazair, Ketchaoua, neighborhood mosques!)
    if constexpr (kMosquesEnabled)
    {
        float minMosqueD = 9999.0f;
        for (const auto& mz : mosqueZones_)
        {
            const float d = LengthXZ(pPos - Vec3{mz.cx, 0.0f, mz.cz});
            minMosqueD = std::min(minMosqueD, mz.isDjamaa ? d * 0.62f : d);
        }
        minMosqueD = std::min(minMosqueD, LengthXZ(pPos - Vec3{-165.0f, 0.0f, -238.0f}));
        minMosqueD = std::min(minMosqueD, LengthXZ(pPos - Vec3{ 245.0f, 0.0f, -255.0f}) * 0.62f);
        const float targetProx = insideMosque_ ? 1.0f : Clamp(1.0f - (minMosqueD - 28.0f) / 115.0f, 0.0f, 1.0f);
        mosqueProx01_ = ExpDecay(mosqueProx01_, targetProx, 2.5f, dt);
    }
    else
    {
        mosqueProx01_ = 0.0f;
        insideMosque_ = false;
    }

    // Rising ultra-soft 4K coffee-cup steam wisps on Cafe El Bahdja terrace + Mediterranean ships + optional rain!
    steamAccum_ += dt;
    if (steamAccum_ >= 0.14f)
    {
        steamAccum_ = 0.0f;
        const Vec3 hp = hero_.GetState().position;
        for (size_t ci = 0; ci < cafeCups_.size(); ++ci)
        {
            const Vec3& cp = cafeCups_[ci];
            if (LengthXZ(cp - hp) > 55.0f) continue;
            if (((static_cast<int>(worldTimeS_ * 7.0f) + static_cast<int>(ci)) % 3) != 0) continue;
            auto rngR = [this](float a, float b) { return Lerp(a, b, fxRng_.NextFloat01()); };
            FxParticle sp{};
            sp.pos = cp + Vec3{rngR(-0.025f, 0.025f), 0.09f, rngR(-0.025f, 0.025f)};
            sp.vel = {rngR(-0.06f, 0.08f), rngR(0.28f, 0.44f), rngR(-0.06f, 0.06f)};
            sp.color = {0.95f, 0.94f, 0.92f};
            sp.alpha = 0.24f;
            sp.size = 0.055f;
            sp.grow = 0.18f;
            sp.life = 1.65f;
            sp.rot = rngR(0.0f, 6.28f);
            sp.softness = 2.2f;
            if (fxParticles_.size() < 260) fxParticles_.push_back(sp);
        }
        // Optional gentle Mediterranean raindrop streaks when weatherMode_ == 3
        if (weatherMode_ == 3 && !insideMosque_)
        {
            auto rngR = [this](float a, float b) { return Lerp(a, b, fxRng_.NextFloat01()); };
            for (int r = 0; r < 6 && fxParticles_.size() < 280; ++r)
            {
                FxParticle rp{};
                rp.pos = hp + Vec3{rngR(-18.0f, 18.0f), rngR(9.0f, 16.0f), rngR(-18.0f, 18.0f)};
                rp.vel = {0.8f, -15.5f, 0.4f};
                rp.color = {0.72f, 0.82f, 0.94f};
                rp.alpha = 0.28f;
                rp.size = 0.08f;
                rp.grow = 0.0f;
                rp.life = 0.78f;
                rp.softness = 1.1f;
                fxParticles_.push_back(rp);
            }
        }
    }
    // Gently glide harbor ships along the Bay of Algiers
    for (auto& sh : harborShips_)
    {
        sh.pos.x += std::cos(sh.yaw) * sh.speed * dt;
        if (sh.pos.x > 460.0f) sh.pos.x = -460.0f;
        if (sh.pos.x < -460.0f) sh.pos.x = 460.0f;
    }

    // DZAIR-SHIELD v14.0.0: Post-tick hash-chained Economy Ledger sync, Health/Ammo/Wanted vault seal,
    //                       and Anti-Teleport / Anti-Fly / Anti-OOB / Anti-Speed verification!
    {
        auto sdPost = missions_.GetSave();
        auto& hsPost = hero_.MutableState();
        std::lock_guard<std::mutex> slk(shieldMtx_);

        if (dinarScore_ != shieldPrevDinar)
        {
            const int32_t delta = dinarScore_ - shieldPrevDinar;
            int32_t authD = shieldPrevDinar;
            const auto rsn = (delta > 0) ? Shield::EconomyReason::MissionReward : Shield::EconomyReason::PoliceFine;
            (void)shield_.AuthorizeDinarDelta(authD, delta, rsn);
            dinarScore_ = authD;
            sdPost.dinar = authD;
            missions_.ApplySave(sdPost);
        }
        if (sdPost.respectXp != shieldPrevRespect)
        {
            const int32_t dxp = sdPost.respectXp - shieldPrevRespect;
            int32_t authXp = shieldPrevRespect;
            (void)shield_.AuthorizeRespectDelta(authXp, dxp, Shield::EconomyReason::RespectGain);
            sdPost.respectXp = authXp;
            missions_.ApplySave(sdPost);
        }
        if (std::abs(heroHealth_ - shieldPrevHp) > 0.001f)
        {
            float authHp = shieldPrevHp;
            shield_.SetAuthorizedHealth(authHp, heroHealth_, heroHealth_ < shieldPrevHp);
            heroHealth_ = authHp;
            hsPost.health = authHp;
        }
        shield_.SetAuthorizedAmmo(hsPost.arsenal.pistolMagAmmo, hsPost.arsenal.pistolReserveAmmo);
        shield_.SetAuthorizedWanted(wantedStars_);
        const int pk = (sdPost.turboLevel & 0xF) | ((sdPost.tmaxTuneLevel & 0xF) << 4)
                     | ((sdPost.unlockedOutfitsMask & 0xFF) << 8);
        shield_.SetAuthorizedMissionState(sdPost.currentMissionIdx, sdPost.completedMissions, pk);

        // Physics position & velocity validation with snapback on unauthorized coordinate hacks
        if (IsTwoWheelerIndex(activeVehicleIdx_))
        {
            Core::TwoWheelerSim& ts = *ActiveTwoWheeler();
            Vec3 p = ts.GetPosition();
            if (!shield_.ValidatePositionAndSpeed(p, ts.GetSpeedMs(), dt, 1))
            {
                ts.GetPosition() = p;
                ts.GetVelocity() = {0.0f, 0.0f, 0.0f};
                ts.RecomputeSpeed();
            }
        }
        else if (IsCarIndex(activeVehicleIdx_))
        {
            auto& cs = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].MutableState();
            Vec3 p = cs.position;
            if (!shield_.ValidatePositionAndSpeed(p, cs.speedKmh / 3.6f, dt, 2))
            {
                cs.position = p;
                cs.velocity = {0.0f, 0.0f, 0.0f};
            }
        }
        else
        {
            Vec3 p = hsPost.position;
            if (!shield_.ValidatePositionAndSpeed(p, hsPost.speedMs, dt, 0))
            {
                hsPost.position = p;
                hsPost.velocity = {0.0f, 0.0f, 0.0f};
            }
        }
    }

    // v16.0.0: Exact walkable-surface grounding safety net (includes road +14.5cm, sidewalk +25.5cm & Maqam podium/stairs!)
    {
        auto& hsG = hero_.MutableState();
        if (activeVehicleIdx_ < 0)
        {
            if (!std::isfinite(hsG.position.x) || !std::isfinite(hsG.position.y) || !std::isfinite(hsG.position.z))
            {
                hsG.position = {0.0f, world_.SampleTerrainHeight(0.0f, 48.0f), 48.0f};
                hsG.velocity = {0.0f, 0.0f, 0.0f};
            }
            bool inM = false;
            const float gY = std::max(SampleWalkableFloorY(hsG.position.x, hsG.position.z, inM), -0.25f);
            if (hsG.position.y < gY) { hsG.position.y = gY; if (hsG.velocity.y < 0.0f) hsG.velocity.y = 0.0f; hsG.grounded = true; }
        }
        for (size_t twI = 0; twI < (1 + bikes_.size()); ++twI)
        {
            Core::TwoWheelerSim& tw = (twI == 0) ? static_cast<Core::TwoWheelerSim&>(tmax_)
                                                 : static_cast<Core::TwoWheelerSim&>(bikes_[twI - 1]);
            Vec3& twPos = tw.GetPosition();
            Vec3& twVel = tw.GetVelocity();
            if (!std::isfinite(twPos.x) || !std::isfinite(twPos.z)) continue;
            const float tY = std::max(world_.SampleTerrainHeight(twPos.x, twPos.z) + SampleSurfaceLift(twPos.x, twPos.z), -0.20f);
            if (!std::isfinite(twPos.y) || twPos.y < tY) { twPos.y = tY; twVel.y = std::max(0.0f, twVel.y); tw.SetGrounded(true); }
        }
        for (auto& car : cars_)
        {
            auto& csG = car.MutableState();
            if (!std::isfinite(csG.position.x) || !std::isfinite(csG.position.z)) continue;
            const float cY = std::max(world_.SampleTerrainHeight(csG.position.x, csG.position.z) + SampleSurfaceLift(csG.position.x, csG.position.z), -0.20f);
            if (!std::isfinite(csG.position.y) || csG.position.y < cY) { csG.position.y = cY; csG.velocity.y = std::max(0.0f, csG.velocity.y); csG.grounded = true; }
        }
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

        if (IsTwoWheelerIndex(activeVehicleIdx_))
        {
            const Core::TwoWheelerSim& ts = *ActiveTwoWheeler();
            pos = ts.GetPosition(); yaw = ts.GetYaw();
            spd = ts.GetSpeedKmh(); rpm = ts.GetEngineRPM();
            gear = ts.GetGear();
            leanDeg = RadToDeg(ts.GetLeanRad());
            wheelieDeg = RadToDeg(ts.GetWheelieAngleRad());
            tireSqueal = ts.GetTireSqueal01();
            activePlateStr_ = ts.GetPlate().formatted;
            if (activeVehicleIdx_ == 0)
            {
                activeVehNameAr_ = "ياماها TMAX 560 Tech MAX";
            }
            else
            {
                const auto& bikeCatalog = Core::GetSportBikeCatalog();
                const size_t bi = static_cast<size_t>(activeVehicleIdx_ - kSportBikeIdxBase);
                activeVehNameAr_ = (bi < bikeCatalog.size()) ? bikeCatalog[bi].displayNameAr : std::string("دباب رياضي");
            }
        }
        else if (IsCarIndex(activeVehicleIdx_))
        {
            const auto& cs = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState();
            const auto& sp = carCatalog_[static_cast<size_t>(activeVehicleIdx_ - 1)];
            pos = cs.position; yaw = cs.yawRad;
            spd = cs.speedKmh; rpm = cs.engineRPM;
            gear = cs.gear;
            leanDeg = RadToDeg(cs.bodyRollRad);
            tireSqueal = cs.tireSqueal01;
            activePlateStr_ = cs.plate.formatted;
            const int uId = carUltraId_[activeVehicleIdx_ - 1];
            activeVehNameAr_ = (uId >= 0 && uId < ULTRA_CAR_COUNT)
                ? std::string(kShowcaseGlbNamesAr[uId % 38])
                : std::string(sp.displayNameAr);
        }
        else
        {
            const int nearU = IsCarIndex(nearVehicleIdx_) ? carUltraId_[nearVehicleIdx_ - 1] : -1;
            const bool nearTwoWheeler = IsTwoWheelerIndex(nearVehicleIdx_);
            std::string nearBikeAr = "دباب رياضي قريب";
            if (nearTwoWheeler && nearVehicleIdx_ != 0)
            {
                const auto& bikeCatalog = Core::GetSportBikeCatalog();
                const size_t nbi = static_cast<size_t>(nearVehicleIdx_ - kSportBikeIdxBase);
                if (nbi < bikeCatalog.size()) nearBikeAr = bikeCatalog[nbi].displayNameAr + " قريب";
            }
            activeVehNameAr_ = (nearVehicleIdx_ == 0 && nearVehicleDist_ < 6.5f)
                ? "TMAX 560 قريب"
                : (nearTwoWheeler && nearVehicleDist_ < 6.5f)
                    ? nearBikeAr
                    : (IsCarIndex(nearVehicleIdx_) && nearVehicleDist_ < 6.5f)
                        ? ((nearU >= 0 && nearU < ULTRA_CAR_COUNT)
                            ? std::string(kShowcaseGlbNamesAr[nearU % 38])
                            : std::string(carCatalog_[static_cast<size_t>(nearVehicleIdx_ - 1)].displayNameAr))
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
        s[8]  = (activeVehicleIdx_ == -1) ? 0.0f : (IsTwoWheelerIndex(activeVehicleIdx_) ? 1.0f : 2.0f);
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
        s[31] = mosqueProx01_; // Live real human Algerian Adhan mosque proximity [0..1]
        s[96] = insideMosque_ ? 1.0f : 0.0f;
        s[97] = static_cast<float>(extGlbLoadedCount_);
        s[98] = static_cast<float>(weatherMode_);
        s[99] = drawDistanceM_;
        s[100] = static_cast<float>(shadowSize_);
        s[101] = userFovDeg_;
        s[102] = static_cast<float>(activeMotoGlbSlot_);
        s[103] = static_cast<float>(customCarGlbOverride_);
        // v5.0.0 extended HUD slots [104..127] — synchronized quality, gameplay, café & exact Salat state!
        const auto sal = salat_.GetSnapshot();
        s[104] = static_cast<float>(wantedStars_);
        s[105] = static_cast<float>(dinarScore_);
        s[106] = nitro01_;
        s[107] = headlightsOn_ ? 1.0f : 0.0f;
        s[108] = sirenOn_ ? 1.0f : 0.0f;
        s[109] = static_cast<float>(camViewMode_);
        s[110] = insideGrandCafe_ ? 1.0f : 0.0f;
        s[111] = sittingInCafe_ ? 1.0f : 0.0f;
        s[112] = cafeProx01_;
        s[113] = sal.wearingQamis ? 1.0f : 0.0f;
        s[114] = sal.qamisBlend01;
        s[115] = static_cast<float>(sal.prayer);
        s[116] = static_cast<float>(sal.step);
        s[117] = static_cast<float>(sal.currentRakah);
        s[118] = static_cast<float>(sal.totalRakaat);
        s[119] = sal.autoAdvance ? 1.0f : 0.0f;
        s[120] = sal.canAdvanceNow ? 1.0f : 0.0f;
        s[121] = sal.stillness01;
        s[122] = sal.overall01;
        s[123] = static_cast<float>(sal.completedCount);
        s[124] = sal.hasShortSurah ? 1.0f : 0.0f;
        s[125] = static_cast<float>(quality_);
        s[126] = IsCarIndex(activeVehicleIdx_)
                 ? static_cast<float>(cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().gear)
                 : (IsTwoWheelerIndex(activeVehicleIdx_) ? static_cast<float>(ActiveTwoWheeler()->GetGear()) : 0.0f);
        s[127] = speedTrapFlashT_;

        // v6.0.0 + v7.0.0 extended telemetry slots [128..185] — LAMA 24-Mission Campaign, Subtitles, GTA Police & Diagnostics!
        if (s.size() >= 186)
        {
            const auto& am = missions_.GetActiveMission();
            const auto& sv = missions_.GetSave();
            const Vec2 wp = missions_.GetActiveWaypointXZ();
            s[128] = static_cast<float>(am.id);
            s[129] = static_cast<float>(am.targetDinar);
            s[130] = static_cast<float>(am.rewardDinar);
            s[131] = wp.x;
            s[132] = wp.y;
            s[133] = am.hasWaypoint ? 1.0f : 0.0f;
            s[134] = static_cast<float>(sv.completedMissions);
            s[135] = missions_.GetMissionBannerTimerS();
            s[136] = pickupFlashT_;
            s[137] = static_cast<float>(lastPickupAmount_);
            s[138] = static_cast<float>(sv.turboLevel);
            s[139] = static_cast<float>(sv.tmaxTuneLevel);
            s[140] = debugOverlayOn_ ? 1.0f : 0.0f;
            s[141] = lastFrameMs_;
            s[142] = static_cast<float>(npcs_.size());
            s[143] = static_cast<float>(activeMovingBots_);
            s[144] = static_cast<float>(traffic_.GetAgents().size());
            s[145] = collisionsPerSec_;
            s[146] = heroPhoneCallOn_ ? 1.0f : 0.0f;
            s[147] = static_cast<float>(saveDirtyCounter_);
            s[148] = static_cast<float>(sv.turboLevel | (sv.tmaxTuneLevel << 4) | (sv.unlockedOutfitsMask << 8));
            s[149] = static_cast<float>(GetBarrierTotalCount());
            // v7.0.0 LAMA Gang Campaign & GTA Police slots [150..169]
            s[150] = static_cast<float>(missions_.GetStage());          // 0=DriveToMeet, 1=Parley, 2=Action
            s[151] = missions_.GetParleyTimerS();
            s[152] = missions_.GetActionTimerS();
            s[153] = static_cast<float>(missions_.GetRivalsRemaining());
            s[154] = static_cast<float>(sv.respectXp);
            s[155] = static_cast<float>(currentGangDialogMissionId_);   // -1 = none, 0..23 active subtitle mission
            s[156] = currentGangDialogIsDone_ ? 1.0f : 0.0f;            // 0=meet line, 1=done line
            s[157] = currentGangDialogTimerS_;
            s[158] = am.meetX;
            s[159] = am.meetZ;
            s[160] = am.targetX;
            s[161] = am.targetZ;
            s[162] = static_cast<float>(Core::kLamaMissionCount);       // 24
            s[163] = heroHealth_;
            s[164] = bustedBannerT_;
            s[165] = escapedBannerT_;
            s[166] = playerHitFlashT_;
            s[167] = static_cast<float>(activePoliceArrests_);
            s[168] = static_cast<float>(Core::AlgiersWorldData::kDistrictCount); // 32
            s[169] = kMosquesEnabled ? 1.0f : 0.0f;                     // 0.0 (mosques closed!)
            // Active police cruiser positions for radar flashing blips [170..178]
            for (int ci = 0; ci < 3; ++ci)
            {
                s[170 + ci * 3 + 0] = chaseCruisers_[ci].active ? 1.0f : 0.0f;
                s[170 + ci * 3 + 1] = chaseCruisers_[ci].pos.x;
                s[170 + ci * 3 + 2] = chaseCruisers_[ci].pos.z;
            }
            s[19] = heroHealth_;
            s[31] = (bustedBannerT_ > 0.1f) ? static_cast<float>(lastArrestFineDinar_) : 0.0f; // v19.0.0: BUSTED fine receipt (DZD)
            s[96] = 0.0f; // Mosques closed -> never inside mosque
            // v8.0.0: Combat reticle, hit/kill/headshot X-markers, kill counter & live cigarette meter [179..185]
            s[179] = hitMarkerTimerS_;
            s[180] = killMarkerTimerS_;
            s[181] = headshotMarkerTimerS_;
            s[182] = static_cast<float>(totalKills_);
            s[183] = heroRecoilKick01_;
            s[184] = (hs.smoking.state != Core::SmokingState::None) ? hs.smoking.cigaretteRemaining : 0.0f;
            s[185] = (hs.arsenal.activeSlot == Core::WeaponSlot::Pistol9mm &&
                      (heroBlender_.current.rightArm == Core::RightArmAction::PistolAim || muzzleFlashT_ > 0.01f))
                   ? 1.0f : 0.0f;
            // v9.0.0: Hanout Ammi Omar proximity [186..188] + active custom moto [189] (0=TMAX,1=Driver,2=Coxi,3=Jockey)
            s[186] = nearHanoutOmar_ ? 1.0f : 0.0f;
            s[187] = nearHanoutDistM_;
            s[188] = static_cast<float>(nearHanoutIdx_);
            s[189] = static_cast<float>(activeCustomMoto_);
            s[190] = static_cast<float>(hs.smoking.cigarettesInPack);
            // v11.0.0: Live Performance Profiler telemetry [191..199]
            const float csmVramMB = (shadowFbo_ != 0 && shadowSize_ > 0 && shadowCascades_ > 0)
                ? (static_cast<float>(shadowSize_) * static_cast<float>(shadowSize_ * shadowCascades_) * 3.0f) / (1024.0f * 1024.0f)
                : 0.0f;
            s[191] = profSimMs_;
            s[192] = profShadowMs_;
            s[193] = profSceneMs_;
            s[194] = static_cast<float>(lastDrawCalls_);
            s[195] = static_cast<float>(lastTriangles_) * 0.001f; // thousands of tris (kTris)
            s[196] = estTexVramMB_ + csmVramMB;
            s[197] = static_cast<float>(shadowCascades_);
            s[198] = static_cast<float>(shadowSize_);
            s[199] = activeAniso_;
            // v12.0.0: Tactical Crouch & Wall/Car Cover live state [200..201]
            s[200] = heroCrouch01_;
            s[201] = heroInCover_ ? 1.0f : 0.0f;
            // v14.0.0: DZAIR-SHIELD live integrity telemetry [202..207] (fits exact 208-float ABI!)
            {
                std::lock_guard<std::mutex> slk(shieldMtx_);
                const uint32_t fl = shield_.Flags();
                s[202] = static_cast<float>(static_cast<int>(shield_.GetLevel()));
                s[203] = static_cast<float>(shield_.ThreatScore());
                s[204] = static_cast<float>(fl & 0xFFFFu);
                s[205] = static_cast<float>((fl >> 16) & 0xFFFFu);
                s[206] = static_cast<float>(shield_.LedgerCount());
                s[207] = static_cast<float>(shield_.RekeyCount() % 100000u);
            }
            // v20.2.0: Bordj El Kiffan interior/SETRAM proximity telemetry [208..211]
            {
                const Vec3 hp = hero_.GetState().position;
                const bool onFoot = (activeVehicleIdx_ == -1);
                const float dClinic = LengthXZ(hp - Vec3{polyclinicPos_.x, hp.y, polyclinicPos_.z});
                const float dCafe   = LengthXZ(hp - Vec3{grandCafePos_.x, hp.y, grandCafePos_.z});
                const float dNear   = std::min(dClinic, dCafe);
                const float dTram   = LengthXZ(hp - Vec3{tramStationPos_.x, hp.y, tramStationPos_.z});
                s[208] = !onFoot ? 0.0f : ((dClinic <= 8.5f) ? 2.0f : ((dCafe <= 8.5f) ? 1.0f : 0.0f)); // 0=none, 1=café, 2=polyclinic
                s[209] = onFoot ? dNear : 999.0f;                                                 // distance to nearest enterable interior
                s[210] = (IsPointInsideGrandCafe(hp.x, hp.z, 0.0f) || IsPointInsidePolyclinic(hp.x, hp.z, 0.0f)) ? 1.0f : 0.0f; // inside enterable interior
                s[211] = (dTram <= 13.0f) ? 1.0f : 0.0f;                                          // SETRAM Citadis 402 station nearby
            }
        }
        if (s.size() > 212)
            s[212] = static_cast<float>(Core::AchievementSystem::Evaluate(missions_.GetSave()));

        // Pack 8 radar-anchored player vehicles (x, z) at indices [32..47]: TMAX + 7 Algerian cars.
        // Hyperbikes remain reported through the active vehicle index/name telemetry.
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
    float dist = (camViewMode_ == 1) ? 3.1f : ((camViewMode_ == 2) ? 1.75f : 4.55f);
    float desiredFov = userFovDeg_;
    float desiredPitch = Clamp(camPitchRad_ - camRecoilPitch_, -0.35f, 0.92f);

    if (salat_.IsActiveOrCompleted())
    {
        // Reverent serene 3/4 side-rear camera inside mosque showing hero's exact posture AND glowing Mihrab!
        const float py = salat_.GetPose().pelvisY;
        focus = salat_.GetAnchorPos() + Vec3{0.0f, 0.55f + py * 0.45f, -0.18f};
        dist = 3.15f;
        desiredPitch = 0.20f;
        desiredFov = 50.0f;
        if (camDragIdleTimer_ > 1.8f)
        {
            const float targetYaw = salat_.GetQiblaYawRad() + DegToRad(34.0f);
            camYawRad_ += WrapAngleDiff(targetYaw, camYawRad_) * Clamp(dt * 2.2f, 0.0f, 1.0f);
        }
    }
    else if (sittingInCafe_)
    {
        // Cozy café framing showing hero seated by mint-tea table + grand Chaabi Musicians painting!
        focus = hero_.GetState().position + Vec3{0.0f, 1.15f, -0.45f};
        dist = 3.25f;
        desiredPitch = 0.14f;
        desiredFov = 54.0f;
    }
    else if (IsTwoWheelerIndex(activeVehicleIdx_))
    {
        const Core::TwoWheelerSim& ts = *ActiveTwoWheeler();
        const bool isHyper = (activeVehicleIdx_ != 0); // hyperbikes: lower, sleeker sport-tuck camera
        const float swoop = mountAnimT_ * 1.4f;
        focus = ts.GetPosition() + Vec3{0, (camViewMode_ == 2) ? (isHyper ? 1.30f : 1.48f) : (isHyper ? 1.12f : 1.25f), 0};
        dist = (camViewMode_ == 2) ? 0.50f
             : ((camViewMode_ == 1) ? 3.35f : (isHyper ? 4.45f : 4.75f)) + Clamp(ts.GetSpeedKmh() / 160.0f, 0.0f, 1.0f) * 1.10f + swoop;
        desiredFov = Lerp(userFovDeg_ + 2.0f, userFovDeg_ + 19.0f, Clamp(ts.GetSpeedKmh() / 170.0f, 0.0f, 1.0f))
                   + ((nitroHeld_ && nitro01_ > 0.05f) ? 6.5f : 0.0f);
        if (autoCamFollow_ && camDragIdleTimer_ > 0.9f && (ts.GetSpeedKmh() > 2.5f || camViewMode_ == 2))
        {
            camYawRad_ += WrapAngleDiff(ts.GetYaw(), camYawRad_) * Clamp(dt * 5.2f, 0.0f, 1.0f);
        }
    }
    else if (IsCarIndex(activeVehicleIdx_))
    {
        const auto& cs = cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState();
        const float swoop = mountAnimT_ * 1.8f;
        const Vec3 cfwd{std::sin(cs.yawRad), 0, -std::cos(cs.yawRad)};
        focus = cs.position + Vec3{0, (camViewMode_ == 2) ? 1.42f : 1.55f, 0} +
                ((camViewMode_ == 2) ? cfwd * 0.45f : Vec3{0, 0, 0});
        dist = (camViewMode_ == 2) ? 0.35f
             : ((camViewMode_ == 1) ? 4.85f : 6.65f) + Clamp(cs.speedKmh / 180.0f, 0.0f, 1.0f) * 1.25f + swoop;
        desiredFov = Lerp(userFovDeg_, userFovDeg_ + 15.0f, Clamp(cs.speedKmh / 175.0f, 0.0f, 1.0f))
                   + ((nitroHeld_ && nitro01_ > 0.05f) ? 6.5f : 0.0f);
        if (autoCamFollow_ && camDragIdleTimer_ > 0.9f && (cs.speedKmh > 2.5f || camViewMode_ == 2))
        {
            camYawRad_ += WrapAngleDiff(cs.yawRad, camYawRad_) * Clamp(dt * 4.8f, 0.0f, 1.0f);
        }
    }
    else if (hero_.GetState().arsenal.isAimingADS)
    {
        const Vec3 rgt{std::cos(camYawRad_), 0, std::sin(camYawRad_)};
        focus = hero_.GetState().position + Vec3{0, 1.52f - 0.36f * heroCrouch01_, 0} + rgt * 0.55f;
        dist = 2.15f;
        desiredFov = 42.0f;
    }
    else if (heroCrouch01_ > 0.04f)
    {
        // v12.0.0: Tactical lowered over-the-shoulder Crouch / Cover camera framing!
        const Vec3 rgt{std::cos(camYawRad_), 0, std::sin(camYawRad_)};
        focus = hero_.GetState().position + Vec3{0, 1.44f - 0.44f * heroCrouch01_, 0} + rgt * (0.34f * heroCrouch01_);
        dist = Lerp(dist, heroInCover_ ? 2.85f : 3.25f, heroCrouch01_);
        desiredFov = Lerp(desiredFov, heroInCover_ ? 50.0f : 53.0f, heroCrouch01_);
    }
    else if (hero_.GetState().smoking.state == Core::SmokingState::LightingTip ||
             hero_.GetState().smoking.state == Core::SmokingState::Inhaling)
    {
        dist = 3.55f;
    }
    else if (insideGrandCafe_ || insideMosque_)
    {
        // Slightly closer crisp indoor framing so murals, chandelier & Mihrab fill the view cleanly!
        dist = std::min(dist, 3.65f);
        desiredPitch = std::min(desiredPitch, 0.28f);
    }

    const float cp = std::cos(desiredPitch);
    const float sp = std::sin(desiredPitch);
    const Vec3 back{-std::sin(camYawRad_) * cp, sp, std::cos(camYawRad_) * cp};
    Vec3 wantPos = focus + back * dist;

    // v8.0.0: 5-step camera spring-arm raymarch from hero focus -> wantPos (NEVER clips through walls!)
    {
        const Vec3 zeroV{0, 0, 0};
        float dummyImp = 0.0f;
        const Vec3 camRay = wantPos - focus;
        const float camLen = camRay.Length();
        if (camLen > 0.4f)
        {
            const Vec3 cDir = camRay * (1.0f / camLen);
            float hitT = camLen;
            Vec3 hp{}, hn{};
            if (RaycastBarriers(focus, cDir, camLen, hitT, hp, hn))
            {
                const float pullD = std::max(1.15f, hitT - 0.52f);
                wantPos = focus + cDir * pullD;
            }
        }
        Vec3 probe = wantPos;
        Vec3 zv = zeroV;
        if (ResolveCircleBarriers(probe, zv, 0.58f, dummyImp))
        {
            wantPos.x = probe.x;
            wantPos.z = probe.z;
        }
    }
    const float gH = world_.SampleTerrainHeight(wantPos.x, wantPos.z);
    if (wantPos.y < gH + 0.95f) wantPos.y = gH + 0.95f;

    if (camShake_ > 0.002f)
    {
        wantPos.x += std::sin(worldTimeS_ * 67.0f) * camShake_;
        wantPos.y += std::cos(worldTimeS_ * 83.0f) * camShake_ * 0.7f;
    }

    // v13.0.0: Ultra-smooth critically-damped chase camera (silky vertical absorption over dodanes when driving!)
    const bool inVehCam = (activeVehicleIdx_ >= 0);
    const float posXZRate = inVehCam ? 9.8f : 13.0f;
    const float posYRate  = inVehCam ? 6.4f : 11.5f;
    const float tgtRate   = inVehCam ? 13.5f : 16.5f;
    // v15.0.0: Post-smoothing hard camera anti-clipping (NEVER dips underground or inside building walls on fast turns!)
    camPos_ = {
        ExpDecay(camPos_.x, wantPos.x, posXZRate, dt),
        ExpDecay(camPos_.y, wantPos.y, posYRate,  dt),
        ExpDecay(camPos_.z, wantPos.z, posXZRate, dt)
    };
    {
        bool camHitStatic = false;
        const Vec3 safeCamXZ = world_.ResolveStaticCollisionsXZ(camPos_, 0.46f, camHitStatic);
        if (camHitStatic) { camPos_.x = safeCamXZ.x; camPos_.z = safeCamXZ.z; }
        const float camFloorY = world_.SampleTerrainHeight(camPos_.x, camPos_.z) + 0.78f;
        if (!std::isfinite(camPos_.y) || camPos_.y < camFloorY) camPos_.y = camFloorY;
    }
    // Clamp camera height strictly ABOVE terrain AFTER ExpDecay too (ZERO blue void under Maqam!)
    const float postGh = world_.SampleTerrainHeight(camPos_.x, camPos_.z);
    if (camPos_.y < postGh + 0.95f) camPos_.y = postGh + 0.95f;
    camTarget_ = {
        ExpDecay(camTarget_.x, focus.x, tgtRate, dt),
        ExpDecay(camTarget_.y, focus.y, inVehCam ? 9.5f : tgtRate, dt),
        ExpDecay(camTarget_.z, focus.z, tgtRate, dt)
    };
    const float baseFovOffset = userFovDeg_ - 56.0f;
    camFovDeg_ = ExpDecay(camFovDeg_, Clamp(desiredFov + baseFovOffset, 44.0f, 84.0f), 7.5f, dt);
}

void NativeEngine::RenderFrame(float dtSec)
{
#if defined(ELBAHDJA_METAL)
    const bool metalFrame = metalEnabled_ && metalDevice_ != nullptr;
#else
    const bool metalFrame = false;
#endif
    if (!glReady_ && !metalFrame) return;
    // V1 atmosphere contract: bright clear daytime and dry weather on both render backends.
    timePreset_ = TimeOfDayPreset::Midday;
    weatherMode_ = 0;
    using SteadyClock = std::chrono::steady_clock;
    const auto tFrameStart = SteadyClock::now();
    frameDrawCalls_ = 0;
    frameTriangles_ = 0;

    // DZAIR-SHIELD v14.0.0: Multi-clock anti-speedhack (caller dt vs CLOCK_MONOTONIC_RAW vs CLOCK_BOOTTIME)
    //                       + periodic background native hook/Frida/ELF-.text scan + heartbeat watchdog!
    double monoRawS = 0.0, bootS = 0.0;
    Shield::NativeRuntimeScanner::ReadMonotonicClocks(monoRawS, bootS);
    float frameDt = Clamp(dtSec, 0.001f, 0.055f);
    {
        // v17.0.0: Strictly lock-free non-blocking GL thread check — NEVER freeze gameplay after launch!
        std::unique_lock<std::mutex> slk(shieldMtx_, std::try_to_lock);
        if (slk.owns_lock())
        {
            frameDt = Clamp(shield_.ValidateFrameDt(dtSec, monoRawS, bootS, paused_), 0.001f, 0.055f);
            shield_.CheckHeartbeatWatchdog(monoRawS, paused_);
        }
    }
    smoothedFps_ = Lerp(smoothedFps_, 1.0f / std::max(frameDt, 0.002f), 0.12f);

    // v16.0.0: Ultra-light GL frame skip while paused behind Intro/Lobby UI — keeps GPU cool & streaming 3x faster!
    if (paused_)
    {
        ++pausedFrameSkip_;
        if ((pausedFrameSkip_ % 3) != 1)
        {
            glClearColor(0.03f, 0.05f, 0.09f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            return;
        }
    }

    if (!paused_)
    {
        // v17.0.0: Cap physics catch-up to 2 substeps max (eliminates spiral-of-death lag/freeze spikes on mobile!)
        constexpr float kFixedDt = 1.0f / 60.0f;
        simAccumS_ = std::min(simAccumS_ + frameDt, kFixedDt * 2.0f);
        int sub = 0;
        while (simAccumS_ >= kFixedDt && sub < 2)
        {
            StepSimulation(kFixedDt);
            simAccumS_ -= kFixedDt;
            ++sub;
        }
        if (sub == 0)
        {
            UpdateCamera(frameDt);
        }
    }

    // v11.0: Centralized Dzair The Game (UE5) Algiers Lighting Palettes (GraphicsConfig.h)
    const auto& todPal = GfxConfig::GetTimeOfDayPalette(static_cast<int>(timePreset_));
    sunDir_      = todPal.sunDirRaw.Normalized();
    sunColor_    = todPal.sunColor;
    skyColor_    = todPal.skyColor;
    bounceColor_ = todPal.bounceColor;
    fogColor_    = todPal.fogColor;
    skyZenith_   = todPal.skyZenith;
    skyHorizon_  = todPal.skyHorizon;
    sunDiscCol_  = todPal.sunDiscCol;
    fogStart_    = todPal.fogStart;
    fogEnd_      = todPal.fogEnd;
    exposure_    = todPal.exposure;
    vibrance_    = todPal.vibrance;
    nightFactor_ = todPal.nightFactor;

    // Dynamic Weather modulation from transparent glassmorphic Settings Overlay!
    if (weatherMode_ == 1) // Coastal Mist
    {
        fogStart_ *= 0.45f; fogEnd_ *= 0.52f;
        fogColor_ = fogColor_ * 0.88f + Vec3{0.10f, 0.13f, 0.16f};
        vibrance_ *= 0.92f;
    }
    else if (weatherMode_ == 2) // Overcast Mediterranean Clouds
    {
        sunColor_ = sunColor_ * 0.56f;
        skyColor_ = skyColor_ * 0.82f + Vec3{0.12f, 0.14f, 0.16f};
        skyZenith_ = skyZenith_ * 0.55f + Vec3{0.14f, 0.17f, 0.21f};
        skyHorizon_ = skyHorizon_ * 0.65f + Vec3{0.18f, 0.20f, 0.23f};
        fogStart_ *= 0.68f; fogEnd_ *= 0.72f;
    }
    else if (weatherMode_ == 3) // Mediterranean Rain
    {
        sunColor_ = sunColor_ * 0.42f;
        skyColor_ = skyColor_ * 0.70f + Vec3{0.08f, 0.11f, 0.15f};
        skyZenith_ = Vec3{0.06f, 0.09f, 0.14f};
        skyHorizon_ = Vec3{0.16f, 0.21f, 0.27f};
        fogColor_ = Vec3{0.15f, 0.20f, 0.26f};
        fogStart_ = 110.0f; fogEnd_ = 620.0f;
    }
    exposure_ *= userExposureMul_;
    vibrance_ *= userVibranceMul_;

    // Dynamic Point Light 0: Inside Mosque Chandelier > Pistol muzzle > Lighter > Maqam eternal flame!
    const auto& hs = hero_.GetState();
    if (insideMosque_)
    {
        pt0Pos_ = hs.position + Vec3{0.0f, 4.6f, -1.2f};
        pt0Rad_ = 28.0f;
        pt0Col_ = {2.45f, 1.88f, 0.96f}; // Warm serene golden brass Thouraya chandelier illumination!
    }
    else if (hs.arsenal.muzzleFlashTimerS > 0.0f)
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
    if (IsTwoWheelerIndex(activeVehicleIdx_))
    {
        const Core::TwoWheelerSim& ts = *ActiveTwoWheeler();
        const Vec3 fwd{std::sin(ts.GetYaw()), 0, -std::cos(ts.GetYaw())};
        pt1Pos_ = ts.GetPosition() + fwd * 9.5f + Vec3{0, 1.1f, 0};
        pt1Rad_ = 18.0f + nightFactor_ * 14.0f;
        pt1Col_ = Vec3{1.8f, 2.0f, 2.3f} * (0.25f + nightFactor_ * 1.6f);
    }
    else if (IsCarIndex(activeVehicleIdx_))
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

    // Dynamic Point Light 2: Flashing Blue/Red Police Barrage DGSN beacon nearest to the player!
    pt2Rad_ = 0.0f;
    {
        float bestD = 90.0f;
        const Vec3 pp = hs.position;
        for (const auto& br : barrages_)
        {
            const float d = LengthXZ(br.pos - pp);
            if (d < bestD)
            {
                bestD = d;
                const bool blueOn = (std::fmod(worldTimeS_ * 4.2f, 1.0f) < 0.5f);
                pt2Pos_ = br.pos + Vec3{0.0f, 3.3f, 0.0f};
                pt2Rad_ = 18.0f + nightFactor_ * 14.0f;
                const float gain = 0.9f + nightFactor_ * 2.2f;
                pt2Col_ = blueOn ? Vec3{0.18f, 0.72f, 2.8f} * gain : Vec3{2.8f, 0.18f, 0.14f} * gain;
            }
        }
    }

    const auto tSimEnd = SteadyClock::now();

    // Auto-rebake dynamic 5-mip procedural HDR Sky Cubemap whenever time-of-day or weather changes (<0.3ms!)
#if defined(ELBAHDJA_METAL)
    const bool envMissing = metalEnabled_ ? (metalEnvTex_ == 0) : (envCubeTex_ == 0);
#else
    const bool envMissing = envCubeTex_ == 0;
#endif
    if (envMissing || envBakedTimePreset_ != static_cast<int>(timePreset_) || envBakedWeather_ != weatherMode_)
    {
        RebuildEnvCubemap();
    }

    // v11.0: 2-Cascade Hardware Fast-Z CSM (Cascade 0 = ~2.3cm/texel near LAMA; Cascade 1 = up to 296m Algiers skyline!)
    const auto& qProf = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
    const Vec3 pPos = hs.position;
    const Mat4 lightVP = BuildSnappedLightVP(pPos, qProf.csmNearHalfM, shadowSize_);
    const bool useFarCascade = (shadowCascades_ >= 2 && qProf.csmFarHalfM > 1.0f);
    const bool updateFar = useFarCascade &&
        (!farCascadeValid_ || (shadowFrameCounter_ % std::max(qProf.farShadowUpdateInterval, 1) == 0));
    if (updateFar)
    {
        lastFarLightVP_ = BuildSnappedLightVP(pPos, qProf.csmFarHalfM, shadowSize_);
        farCascadeValid_ = true;
    }
    const Mat4 lightVP1 = useFarCascade ? lastFarLightVP_ : lightVP;
    ++shadowFrameCounter_;

    // Preserve caller's default screen FBO (0 on Android EGL, non-zero GLKView FBO on iOS!)
    GLint screenFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &screenFbo);

    const auto tShStart = SteadyClock::now();
#if defined(ELBAHDJA_METAL)
    if (metalFrame && !paused_)
    {
        MetalShadowPass(lightVP, qProf.nearCullRadiusM); // single cascade (v20 metal alpha)
    }
    else if (shadowFbo_ != 0 && !paused_)
#else
    if (shadowFbo_ != 0 && !paused_)
#endif
    {
        RenderShadowPass(lightVP, lightVP1, updateFar);
    }
    const auto tShEnd = SteadyClock::now();

#if defined(ELBAHDJA_METAL)
    if (metalFrame)
    {
        // Main pass — resolves MSAA straight into the CAMetalLayer drawable (TBDR tile memory).
        EnsureMetalTargets(static_cast<std::uint32_t>(std::max(viewW_, 1)), static_cast<std::uint32_t>(std::max(viewH_, 1)));
        metalDevice_->BeginFrame();
        metalDrawable_ = ElBahdja::Render::MetalRendererAttachDrawable(
            *static_cast<ElBahdja::Render::MetalRenderer*>(metalDevice_.get()));
        metalDevice_->SetPipeline(metalPsoOpaque_); // 4X-MSAA → MSAA resolve into the drawable (TBDR tile memory)
        ElBahdja::Render::RenderPassDesc mp{};
        mp.colorCount = 1;
        mp.colors[0].texture = metalDrawable_;
        mp.colors[0].load = ElBahdja::Render::LoadOp::Clear;
        mp.colors[0].store = ElBahdja::Render::StoreOp::Store;
        mp.colors[0].clearColor[0] = fogColor_.x;
        mp.colors[0].clearColor[1] = fogColor_.y;
        mp.colors[0].clearColor[2] = fogColor_.z;
        mp.colors[0].clearColor[3] = 1.0f;
        mp.hasDepth = true;
        mp.depth.texture = metalDepthTex_;
        mp.depth.load = ElBahdja::Render::LoadOp::Clear;
        mp.depth.store = ElBahdja::Render::StoreOp::Store;
        mp.depth.clearDepth = 1.0f;
        metalDevice_->BeginRenderPass(mp);
        metalDevice_->SetViewport(ElBahdja::Render::Viewport{0.0f, 0.0f, static_cast<float>(viewW_), static_cast<float>(viewH_), 0.0f, 1.0f});
        metalDevice_->SetScissor(ElBahdja::Render::ScissorRect{0, 0, static_cast<std::uint32_t>(std::max(viewW_, 0)), static_cast<std::uint32_t>(std::max(viewH_, 0))});
    }
    else
#endif
    {
        // Main viewport pass
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(screenFbo));
        glViewport(0, 0, viewW_, viewH_);
        glClearColor(fogColor_.x, fogColor_.y, fogColor_.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    const float aspect = static_cast<float>(viewW_) / std::max(viewH_, 1);
    const Mat4 view = Mat4::LookAt(camPos_, camTarget_, {0, 1, 0});
    // Near=0.42 / Far=2100 gives >2.3x higher Z-buffer precision across the entire Algiers skyline (ZERO Z-fighting!)
    const Mat4 proj = Mat4::Perspective(camFovDeg_, aspect, 0.42f, 2100.0f);
    const Mat4 viewProj = proj * view;
#if defined(ELBAHDJA_METAL)
    if (metalFrame) MetalPushFrameUniforms(viewProj, lightVP, lightVP1);
#endif

    const Vec3 camFwd = (camTarget_ - camPos_).Normalized();
    const Vec3 camRight = camFwd.Cross({0, 1, 0}).Normalized();
    const Vec3 camUp = camRight.Cross(camFwd).Normalized();
    camFwdCache_ = camFwd;
    camCosHalfCone_ = std::cos(DegToRad(std::min(88.0f, camFovDeg_ * 0.5f * std::max(aspect, 1.0f) + 14.0f)));
    UpdateFrustumPlanes(viewProj);

    // 1. Deep Vivid Mediterranean Sky Dome (Rayleigh + Ozone + 3-Tap Beer-Lambert Cumulus!)
    RenderSkyDome(camFwd, camRight, camUp, camFovDeg_, aspect);

    // 1B. Dedicated 4-Texture HD Splatting Algiers Terrain (2-Cascade HW PCF + Wet Puddle Cubemap IBL!)
    RenderTerrain(viewProj, lightVP, lightVP1);

    // 2. Main PBR World Pass (Triplanar HD Textures + Dynamic HDR Sky Cubemap IBL + 2-Cascade HW PCF Shadows)
    glUseProgram(progPbr_);
    glUniformMatrix4fv(pbrLoc_.uViewProj, 1, GL_FALSE, viewProj.m);
    glUniformMatrix4fv(pbrLoc_.uLightVP, 1, GL_FALSE, lightVP.m);
    if (pbrLoc_.uLightVP1 >= 0) glUniformMatrix4fv(pbrLoc_.uLightVP1, 1, GL_FALSE, lightVP1.m);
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
    if (pbrLoc_.uRain >= 0) glUniform1f(pbrLoc_.uRain, (weatherMode_ == 3) ? 1.0f : 0.0f);
    glUniform1f(pbrLoc_.uUseShadow, shadowFbo_ ? 1.0f : 0.0f);
    glUniform1f(pbrLoc_.uShadowTexel, 1.0f / std::max(shadowSize_, 1));
    if (pbrLoc_.uHasCascade1 >= 0) glUniform1f(pbrLoc_.uHasCascade1, (useFarCascade && farCascadeValid_) ? 1.0f : 0.0f);
    glUniform1f(pbrLoc_.uNightFactor, nightFactor_);
    glUniform1f(pbrLoc_.uTime, worldTimeS_);
    if (pbrLoc_.uScreenParams >= 0)
    {
        glUniform4f(pbrLoc_.uScreenParams,
                    1.0f / std::max(viewW_, 1), 1.0f / std::max(viewH_, 1),
                    qProf.enableFilmPolish ? 1.0f : 0.0f,
                    qProf.enableSunShafts ? 1.0f : 0.0f);
    }
    glUniform4f(pbrLoc_.uPt0PosR, pt0Pos_.x, pt0Pos_.y, pt0Pos_.z, pt0Rad_);
    glUniform3f(pbrLoc_.uPt0Col, pt0Col_.x, pt0Col_.y, pt0Col_.z);
    glUniform4f(pbrLoc_.uPt1PosR, pt1Pos_.x, pt1Pos_.y, pt1Pos_.z, pt1Rad_);
    glUniform3f(pbrLoc_.uPt1Col, pt1Col_.x, pt1Col_.y, pt1Col_.z);
    glUniform4f(pbrLoc_.uPt2PosR, pt2Pos_.x, pt2Pos_.y, pt2Pos_.z, pt2Rad_);
    glUniform3f(pbrLoc_.uPt2Col, pt2Col_.x, pt2Col_.y, pt2Col_.z);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadowDepthTex_);
    glUniform1i(pbrLoc_.uShadowMap, 1);
    glUniform1i(pbrLoc_.uAlbedoTex, 0);
    if (pbrLoc_.uLacosteTex >= 0) glUniform1i(pbrLoc_.uLacosteTex, 2);
    if (pbrLoc_.uEnvMap >= 0 && envCubeTex_)
    {
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_CUBE_MAP, envCubeTex_);
        glUniform1i(pbrLoc_.uEnvMap, 3);
    }
    pbrRigDirty_ = true;
    ResetGpuRigUniforms(false);

    // Short-lived dark shoe impressions on rain-darkened ground (bounded, camera-culled, and fading).
    if (weatherMode_ == 3 && !rainFootprints_.empty())
    {
        batchUnitBox_.alphaBlend = true;
        batchUnitBox_.roughness = 0.94f;
        const Vec3 wetPrintTint{0.12f, 0.15f, 0.19f};
        const Vec3 heroPos = hero_.GetState().position;
        for (const auto& mark : rainFootprints_)
        {
            if (LengthXZ(mark.pos - heroPos) > 52.0f) continue;
            batchUnitBox_.alpha = 0.24f * (1.0f - mark.ageS / 9.0f);
            const Mat4 printModel = Mat4::TransformWorld(mark.pos, mark.yawRad, 0.0f, 0.0f,
                                                          {0.15f, 0.008f, 0.31f});
            RenderBatch(batchUnitBox_, printModel, &wetPrintTint);
        }
        batchUnitBox_.alpha = 1.0f;
        batchUnitBox_.alphaBlend = false;
        batchUnitBox_.roughness = 0.7f;
    }

    const float maxDrawDist = std::max(drawDistanceM_ * 1.95f, 260.0f);
    const float extLodDist  = drawDistanceM_;
    const float nightEmissive = 1.0f + nightFactor_ * 2.4f;

    // Distant 360° Bouzareah / Sahel mountain ring + draped HD asphalt roads with polygon offset (ZERO Z-fighting!)
    RenderPbrMesh(meshDistantHills_, Mat4::Identity());
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2.0f, -3.0f);
    RenderPbrMesh(meshRoads_, Mat4::Identity());
    glDisable(GL_POLYGON_OFFSET_FILL);

    // Iconic Landmarks — Maqam Echahid upgraded marble sanctuary (mosques completely CLOSED & HIDDEN in v7.0.0!)
    RenderPbrMesh(meshMaqam_, Mat4::Translate({0, world_.SampleTerrainHeight(0, 0), 0}),
                  nullptr, false, nullptr, 1.0f + nightFactor_ * 3.0f);
    if constexpr (kMosquesEnabled)
    {
        RenderPbrMesh(meshKetchaoua_, Mat4::Translate({-165.0f, world_.SampleTerrainHeight(-165.0f, -238.0f), -238.0f}),
                      nullptr, false, nullptr, 1.15f + nightEmissive);
        const float djY = std::max(2.2f, world_.SampleTerrainHeight(245.0f, -255.0f));
        RenderPbrMesh(meshDjamaa_, Mat4::Translate({245.0f, djY, -255.0f}),
                      nullptr, false, nullptr, 1.25f + nightFactor_ * 2.2f);
    }

    // Dedicated Realistic DGSN Algerian Police Station (slot 34) + parked realistic DGSN & BRI patrol cruisers!
    for (const auto& eb : extBuildings_)
    {
        if (!IsSphereVisible(eb.pos + Vec3{0, 6.0f, 0}, 14.0f, maxDrawDist)) continue;
        const Mat4 em = Mat4::TransformModel(eb.pos, eb.yaw);
        if (extGlbs_[eb.slot].ready)
            RenderExternalGlb(eb.slot, em, eb.scale, nullptr, 2.0f, false, nullptr);
        else
            RenderPbrMesh(meshHaussmann_, em, nullptr, false, nullptr, nightEmissive);
    }
    // Official DGSN 1548 Algerian Police Station HQ (east Maqam plaza) + District Commissariats!
    {
        const float px = 56.0f, pz = 18.0f;
        const float py = world_.SampleTerrainHeight(px, pz);
        if (IsSphereVisible({px, py + 5.0f, pz}, 18.0f, maxDrawDist))
        {
            RenderPbrMesh(meshDgsnStation_, Mat4::TransformModel({px, py, pz}, DegToRad(-105.0f)),
                          nullptr, false, nullptr, 1.35f + nightFactor_ * 1.4f);
        }
        for (const auto& ds : extraDgsnStations_)
        {
            if (IsSphereVisible(ds.pos + Vec3{0, 5.0f, 0}, 18.0f, maxDrawDist))
            {
                RenderPbrMesh(meshDgsnStation_, Mat4::TransformModel(ds.pos, ds.yaw),
                              nullptr, false, nullptr, 1.35f + nightFactor_ * 1.4f);
            }
        }
    }
    // GRAND WALKABLE ALGERIAN CHAABI CAFÉ (مقهى البهجة الشعبي الكبير — open double door, murals, Chaabi radio!)
    if (IsSphereVisible(grandCafePos_ + Vec3{0, 3.5f, 0}, 20.0f, maxDrawDist))
    {
        RenderPbrMesh(meshGrandCafe_, Mat4::TransformModel(grandCafePos_, 0.0f),
                      nullptr, false, nullptr, 1.45f + nightFactor_ * 1.35f);
    }
    // v20.2.0 BORDJ EL KIFFAN — Ottoman Bordj 1723, LIVE SETRAM Citadis 402, Cité Clair Matin station & walkable Polyclinique!
    {
        const float fortY = world_.SampleTerrainHeight(fortPos_.x, fortPos_.z);
        fortPos_.y = fortY;
        if (IsSphereVisible({fortPos_.x, fortY + 7.5f, fortPos_.z}, 30.0f, maxDrawDist))
            RenderPbrMesh(meshOttomanFort_, Mat4::TransformModel(fortPos_, DegToRad(-38.0f)),
                          nullptr, false, nullptr, 1.0f + nightFactor_ * 0.55f);
        const float polyY = world_.SampleTerrainHeight(polyclinicPos_.x, polyclinicPos_.z);
        polyclinicPos_.y = polyY;
        if (IsSphereVisible({polyclinicPos_.x, polyY + 2.6f, polyclinicPos_.z}, 18.0f, maxDrawDist))
            RenderPbrMesh(meshPolyclinicBordj_, Mat4::TransformModel(polyclinicPos_, 0.0f),
                          nullptr, false, nullptr, 1.05f + nightFactor_ * 0.85f);
        const float stY = world_.SampleTerrainHeight(tramStationPos_.x, tramStationPos_.z);
        tramStationPos_.y = stY;
        if (IsSphereVisible({tramStationPos_.x, stY + 1.7f, tramStationPos_.z}, 34.0f, maxDrawDist))
            RenderPbrMesh(meshSeTramStation_, Mat4::TransformModel({tramStationPos_.x, stY, tramStationPos_.z}, 0.0f),
                          nullptr, false, nullptr, 1.1f + nightFactor_ * 1.15f);
        if (IsSphereVisible({tramPos_.x, tramPos_.y + 1.9f, tramPos_.z}, 48.0f, maxDrawDist))
            RenderPbrMesh(meshSeTramCitadis_, Mat4::TransformModel(tramPos_, tramRunDir_ * Core::kHalfPi),
                          nullptr, false, nullptr, 1.15f + nightFactor_ * 1.35f);
    }
    // 24 Lush Maqam Echahid Botanical Garden Plants (tiered LOD throttles 19.9k-tri rose bush 87 beyond 52m for max FPS!)
    for (const auto& gp : gardenProps_)
    {
        if (!extGlbs_[gp.slot].ready) continue;
        const float plantMaxD = (gp.slot == 87) ? std::min(extLodDist, 52.0f) : std::min(extLodDist, 95.0f);
        if (!IsSphereVisible(gp.pos + Vec3{0, 1.2f, 0}, 3.5f, plantMaxD)) continue;
        RenderExternalGlb(gp.slot, Mat4::TransformWorld(gp.pos, gp.yaw), gp.scale, nullptr, 6.0f, false, nullptr, nullptr, gp.pos.x * 0.13f);
    }
    // Solidly-collidable parked DGSN Police sedan (slot 6) & BRI SUV (slot 7) beside the Police Station!
    for (const auto& pc : parkedCruisers_)
    {
        if (!IsSphereVisible(pc.pos + Vec3{0, 0.9f, 0}, 4.2f, extLodDist)) continue;
        const Mat4 pm = Mat4::TransformWorld(pc.pos, pc.yaw);
        if (extGlbs_[pc.slot].ready)
            RenderExternalGlb(pc.slot, pm, 1.0f, nullptr, 5.0f, false, nullptr);
        else if (!meshCars_.empty() && extGlbs_[0].ready)
            RenderExternalGlb(0, pm, 1.0f, nullptr, 5.0f, false, nullptr);
        else if (!meshCars_.empty())
            RenderPbrMesh(meshCars_[0], pm, nullptr, false, nullptr, nightEmissive);
    }

    // Neighborhood Walkable Mosques + Diverse 3D Downloaded CC0 Algiers Houses (distinct recessed 3D windows per block!)
    const auto& bldList = world_.GetBuildings();
    for (size_t bi = 0; bi < bldList.size(); ++bi)
    {
        const auto& bp = bldList[bi];
        const float y = world_.SampleTerrainHeight(bp.position.x, bp.position.z);
        if (!IsSphereVisible({bp.position.x, y + 7.5f, bp.position.z}, 16.5f, maxDrawDist)) continue;
        const Mat4 m = Mat4::TransformModel({bp.position.x, y, bp.position.z}, bp.yawRad);
        (void)extLodDist;
        // v17.0.0: Always render high-realism PBR-textured Algiers Haussmann, Casbah & Café architecture
        //          instead of swapping in low-poly cartoon GLB toy buildings!
        switch (bp.archetype)
        {
            case Core::BuildingArchetype::NeighborhoodMosque:
                if constexpr (kMosquesEnabled)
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
                break; // Placed above with exact walkable 23-step staircase & sanctuary
            case Core::BuildingArchetype::KioskNewsstand:
            {
                // Refined authentic Algiers stone-plinth & dark wrought-iron newsstand kiosk (zero Lego neon blocks!)
                const Vec3 kStone = SrgbColorToLin(ColorRGBA::FromSRGB8(196, 186, 168));
                const Vec3 kIron  = SrgbColorToLin(ColorRGBA::FromSRGB8(38, 46, 52));
                const Vec3 kRoof  = SrgbColorToLin(ColorRGBA::FromSRGB8(56, 74, 68));
                RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 0.55f, 0}) * Mat4::Scale({3.5f, 1.10f, 2.5f}), &kStone);
                RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 1.85f, 0}) * Mat4::Scale({3.3f, 1.50f, 2.3f}), &kIron);
                RenderBatch(batchUnitBox_, m * Mat4::Translate({0, 2.74f, 0}) * Mat4::Scale({4.05f, 0.24f, 3.05f}), &kRoof);
                break;
            }
            default:
                RenderPbrMesh(meshHaussmann_, m, nullptr, false, nullptr, nightEmissive);
                break;
        }
    }

    // Outdoor Cafe El Bahdja Terrace Furniture (real downloaded tables 42, chairs 41 & steaming coffee cups 43!)
    {
        const Vec3 cWood = SrgbColorToLin(ColorRGBA::FromSRGB8(102, 62, 34));
        const Vec3 cIron = SrgbColorToLin(ColorRGBA::FromSRGB8(32, 36, 44));
        const Vec3 cCup  = SrgbColorToLin(ColorRGBA::FromSRGB8(236, 232, 224));
        for (const auto& tb : cafeTables_)
        {
            if (!IsSphereVisible(tb.pos, 1.5f, 110.0f)) continue;
            const Mat4 tm = Mat4::TransformWorld(tb.pos, tb.yaw);
            if (extGlbs_[42].ready)
                RenderExternalGlb(42, tm, 1.0f, nullptr, 0.0f, false, nullptr);
            else
            {
                RenderBatch(batchUnitBox_, tm * Mat4::Translate({0, 0.38f, 0}) * Mat4::Scale({0.10f, 0.76f, 0.10f}), &cIron);
                RenderBatch(batchUnitBox_, tm * Mat4::Translate({0, 0.76f, 0}) * Mat4::Scale({0.88f, 0.05f, 0.88f}), &cWood);
            }
        }
        for (const auto& ch : cafeChairs_)
        {
            if (!IsSphereVisible(ch.pos, 1.2f, 100.0f)) continue;
            const Mat4 cm = Mat4::TransformWorld(ch.pos, ch.yaw);
            if (extGlbs_[41].ready)
                RenderExternalGlb(41, cm, 1.0f, nullptr, 0.0f, false, nullptr);
            else
            {
                RenderBatch(batchUnitBox_, cm * Mat4::Translate({0, 0.24f, 0}) * Mat4::Scale({0.42f, 0.44f, 0.42f}), &cIron);
                RenderBatch(batchUnitBox_, cm * Mat4::Translate({0, 0.46f, 0}) * Mat4::Scale({0.46f, 0.05f, 0.46f}), &cWood);
                RenderBatch(batchUnitBox_, cm * Mat4::Translate({0, 0.72f, 0.20f}) * Mat4::Scale({0.46f, 0.48f, 0.05f}), &cWood);
            }
        }
        for (const auto& cp : cafeCups_)
        {
            if (!IsSphereVisible(cp, 0.4f, 65.0f)) continue;
            const Mat4 km = Mat4::Translate(cp);
            if (extGlbs_[43].ready)
                RenderExternalGlb(43, km, 1.0f, nullptr, 0.0f, false, nullptr);
            else
                RenderBatch(batchUnitBox_, km * Mat4::Translate({0, 0.05f, 0}) * Mat4::Scale({0.09f, 0.10f, 0.09f}), &cCup);
        }
    }

    // Authentic Algiers 3D Roadside Billboards, N11 Blue Highway Sign Gantries & ETUSA Bus-Stop Shelters!
    for (const auto& bb : billboards_)
    {
        if (LengthXZ(bb.pos - pPos) > maxDrawDist * 0.85f) continue;
        RenderPbrMesh(meshBillboard_, Mat4::TransformModel(bb.pos, bb.yaw), nullptr, false, nullptr, nightEmissive);
    }
    for (const auto& gn : gantries_)
    {
        if (LengthXZ(gn.pos - pPos) > maxDrawDist * 0.90f) continue;
        RenderPbrMesh(meshGantry_, Mat4::TransformModel(gn.pos, gn.yaw));
    }
    for (const auto& bs : busShelters_)
    {
        if (LengthXZ(bs.pos - pPos) > maxDrawDist * 0.72f) continue;
        RenderPbrMesh(meshBusShelter_, Mat4::TransformModel(bs.pos, bs.yaw), nullptr, false, nullptr, nightEmissive);
    }

    // v16.0.0: Realistic Maqam perimeter stone bollards, steel W-beam terrace guardrails, Corniche seawall barriers
    //          + crisp white painted parking-bay stall lines around our 7 neatly organized Riadh El Feth cars!
    if constexpr (!kNoRoadBarriers)
    {
        for (const auto& bl : bollards_)
        {
            if (LengthXZ(bl.pos - pPos) > std::min(maxDrawDist * 0.65f, 130.0f)) continue;
            if (!IsSphereVisible(bl.pos + Vec3{0, 0.55f, 0}, 0.9f, maxDrawDist)) continue;
            RenderPbrMesh(meshBollard_, Mat4::TransformModel(bl.pos, -bl.yaw));
        }
        for (const auto& gr : guardrails_)
        {
            if (LengthXZ(gr.pos - pPos) > std::min(maxDrawDist * 0.78f, 165.0f)) continue;
            if (!IsSphereVisible(gr.pos + Vec3{0, 0.5f, 0}, 2.6f, maxDrawDist)) continue;
            RenderPbrMesh(meshGuardrail_, Mat4::TransformModel(gr.pos, -gr.yaw));
        }
        for (const auto& jb : jerseys_)
        {
            if (LengthXZ(jb.pos - pPos) > std::min(maxDrawDist * 0.85f, 190.0f)) continue;
            if (!IsSphereVisible(jb.pos + Vec3{0, 0.5f, 0}, 2.4f, maxDrawDist)) continue;
            RenderPbrMesh(meshJersey_, Mat4::TransformModel(jb.pos, -jb.yaw));
        }
    }
    if (LengthXZ(Vec3{0.0f, 42.0f, 54.2f} - pPos) < 95.0f)
    {
        const Vec3 paintW{0.84f, 0.86f, 0.88f};
        static constexpr float kBayEdges[10] = {-28.5f, -22.5f, -16.5f, -10.5f, -4.5f, 4.5f, 10.5f, 16.5f, 22.5f, 28.5f};
        for (float ex : kBayEdges)
        {
            RenderBatch(batchUnitBox_,
                        Mat4::Translate({ex, 42.022f, 54.2f}) * Mat4::Scale({0.14f, 0.018f, 5.2f}),
                        &paintW);
        }
        // Subtle front bumper stop stripes for West & East rows
        RenderBatch(batchUnitBox_, Mat4::Translate({-16.5f, 42.022f, 51.55f}) * Mat4::Scale({24.1f, 0.018f, 0.14f}), &paintW);
        RenderBatch(batchUnitBox_, Mat4::Translate({ 16.5f, 42.022f, 51.55f}) * Mat4::Scale({24.1f, 0.018f, 0.14f}), &paintW);
    }

    // Textured Algerian Billboards, Road Signs, Graffiti Murals, Zellige Panels & Cafe El Bahdja Storefronts!
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.5f);
    for (const auto& dq : decals_)
    {
        const Vec3 dp{dq.model.m[12], dq.model.m[13], dq.model.m[14]};
        if (LengthXZ(dp - pPos) > maxDrawDist * 0.86f) continue;
        batchTexQuad_.texSlot = dq.texSlot;
        batchTexQuad_.roughness = dq.roughness;
        batchTexQuad_.metallic = dq.metallic;
        batchTexQuad_.matKind = dq.isSign ? 7.0f : 0.0f;
        batchTexQuad_.emissive = dq.emissive * (dq.isSign ? (1.0f + nightFactor_ * 1.4f) : nightEmissive);
        EmitTexturedQuadDouble(dq.model);
    }
    batchTexQuad_.matKind = 0.0f;
    glDisable(GL_POLYGON_OFFSET_FILL);
    // Sleek dark wrought-iron & granite-plinth architectural art frames (double-sided textured — ZERO bare white slabs!)
    const Vec3 cFrameIron  = SrgbColorToLin(ColorRGBA::FromSRGB8(32, 38, 46));
    const Vec3 cBaseStone  = SrgbColorToLin(ColorRGBA::FromSRGB8(96, 94, 88));
    auto drawShowcaseWall = [&](float x, float z, float yawDeg, float w, float h, int backTex)
    {
        const float y = world_.SampleTerrainHeight(x, z);
        const Mat4 baseM = Mat4::TransformModel({x, y, z}, DegToRad(yawDeg));
        batchUnitBox_.metallic = 0.72f; batchUnitBox_.roughness = 0.36f;
        RenderBatch(batchUnitBox_, baseM * Mat4::Translate({0, h * 0.5f + 0.22f, -0.16f}) * Mat4::Scale({w + 0.36f, h + 0.30f, 0.24f}), &cFrameIron);
        batchUnitBox_.metallic = 0.0f; batchUnitBox_.roughness = 0.78f;
        RenderBatch(batchUnitBox_, baseM * Mat4::Translate({0, 0.14f, -0.12f}) * Mat4::Scale({w + 0.65f, 0.28f, 0.55f}), &cBaseStone);
        // Back face displays matching artwork too so there is NEVER a blank wall from behind!
        batchTexQuad_.texSlot = backTex;
        batchTexQuad_.roughness = 0.62f;
        batchTexQuad_.metallic = 0.02f;
        batchTexQuad_.emissive = {0.02f, 0.02f, 0.02f};
        EmitTexturedQuadDouble(baseM * Mat4::Translate({0, h * 0.5f + 0.22f, -0.30f}) *
                                   Mat4::RotateY(Core::kPi) * Mat4::Scale({w, h, 1.0f}));
    };
    (void)drawShowcaseWall;

    // DZAIR THE GAME AUTHENTIC ALGIERS STREET DETAILS (ZERO road barriers!):
    // Red-and-white curbstones, geometric tiled sidewalks, overhead wires, municipal signs, STOP signs, lime-trunk trees & DZD mission pickups!
    // Make sure Algerian raised sidewalks show our brand-new grooved 30x30 Algiers sidewalk tiles!
    for (auto& sb : meshSidewalks_.batches)
    {
        if (texUploaded_[TEX_DZ_SIDEWALK_TILE] || sb.texSlot == TEX_PLAZA_GRANITE || sb.texSlot < 0)
        {
            sb.texSlot = TEX_DZ_SIDEWALK_TILE;
            sb.triplanarFreq = 0.72f;
            sb.bumpStrength = 0.62f;
            sb.roughness = 0.86f;
        }
    }
    RenderPbrMesh(meshSidewalks_, Mat4::Identity());
    RenderPbrMesh(meshCurbs_, Mat4::Identity());
    // v17.0.0: Floating overhead sky wires completely removed (clean realistic Algiers skyline!)

    const float propDist = std::min(drawDistanceM_, maxDrawDist * 0.72f);
    for (const auto& cs : communeSigns_)
    {
        if (!IsSphereVisible(cs.pos + Vec3{0, 1.5f, 0}, 2.4f, propDist)) continue;
        RenderPbrMesh(meshCommuneSign_, Mat4::TransformModel(cs.pos, cs.yaw, {cs.scale, cs.scale, cs.scale}));
    }
    for (const auto& ss : stopSigns_)
    {
        if (!IsSphereVisible(ss.pos + Vec3{0, 1.4f, 0}, 1.6f, propDist * 0.85f)) continue;
        RenderPbrMesh(meshStopSign_, Mat4::TransformModel(ss.pos, ss.yaw, {ss.scale, ss.scale, ss.scale}));
    }
    for (size_t li = 0; li < limeTrees_.size(); ++li)
    {
        const auto& lt = limeTrees_[li];
        if (!IsSphereVisible(lt.pos + Vec3{0, 3.6f, 0}, 4.8f, propDist)) continue;
        const float sway = std::sin(worldTimeS_ * 1.25f + static_cast<float>(li) * 0.91f) * 0.015f;
        RenderPbrMesh(meshLimeTree_, Mat4::TransformWorld(lt.pos, lt.yaw, sway, sway * 0.55f, {lt.scale, lt.scale, lt.scale}));
    }
    // Floating glowing golden DZD cash pickup envelopes for "اجمع 4000 دج" & city economy!
    for (const auto& pk : missions_.GetPickups())
    {
        if (pk.collected) continue;
        const float py = world_.SampleTerrainHeight(pk.x, pk.z) + 0.42f + std::sin(worldTimeS_ * 2.6f + pk.bobPhase) * 0.16f;
        if (!IsSphereVisible({pk.x, py, pk.z}, 1.5f, propDist)) continue;
        RenderPbrMesh(meshDinarPickup_, Mat4::TransformModel({pk.x, py, pk.z}, worldTimeS_ * 1.45f + pk.bobPhase),
                      nullptr, false, nullptr, 1.45f);
    }

    // Lush Realistic Algerian Palms (نخيل — slots 36..40 w/ GPU wind sway!), lampposts & dumpsters
    for (size_t pi = 0; pi < palms_.size(); ++pi)
    {
        const auto& p = palms_[pi];
        if (!IsSphereVisible(p.pos + Vec3{0, 5.5f, 0}, 6.5f, propDist)) continue;
        const int treeSlot = 36 + static_cast<int>(pi % 5); // 36=date palm, 37=royal, 38=fan, 39=olive, 40=cypress
        if (extGlbs_[treeSlot].ready && LengthXZ(p.pos - pPos) < extLodDist * 0.85f)
            RenderExternalGlb(treeSlot, Mat4::TransformModel(p.pos, p.yaw), p.scale, nullptr, 6.0f, false, nullptr, nullptr, static_cast<float>(pi) * 1.37f);
        else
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
        if (!IsSphereVisible(d.pos + Vec3{0, 0.55f, 0}, 1.4f, 145.0f)) continue;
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

    // Two-wheelers: Yamaha TMAX 560 (or bonus CC0 moto slot 22..24) + the 3 v21.0.0 hyper sport bikes!
    for (size_t twI = 0; twI < (1 + bikes_.size()); ++twI)
    {
        const bool isBike = (twI > 0);
        const int bikeSlot = isBike ? static_cast<int>(twI - 1) : -1;
        const int twIdx = isBike ? (kSportBikeIdxBase + bikeSlot) : 0;
        const bool hidden = isBike ? bikeHidden_[bikeSlot] : tmaxHidden_;
        const bool isActiveTw = (activeVehicleIdx_ == twIdx);
        if (hidden && !isActiveTw) continue; // Previous swapped machine stays cleanly hidden!

        const Core::TwoWheelerSim& ts = isBike ? static_cast<const Core::TwoWheelerSim&>(bikes_[bikeSlot])
                                               : static_cast<const Core::TwoWheelerSim&>(tmax_);
        const Vec3 rawTwPos = ts.GetPosition();
        if (!IsSphereVisible(rawTwPos + Vec3{0, 0.6f, 0}, isBike ? 2.2f : 2.6f, maxDrawDist)) continue;
        const float totalPitch = ts.GetPitchRad() + ts.GetWheelieAngleRad();
        const Vec3 tRenderPos{rawTwPos.x,
                              std::max(rawTwPos.y, world_.SampleTerrainHeight(rawTwPos.x, rawTwPos.z) + SampleSurfaceLift(rawTwPos.x, rawTwPos.z)),
                              rawTwPos.z};
        const Mat4 tm = Mat4::TransformWorld(tRenderPos, ts.GetYaw(), totalPitch, ts.GetLeanRad());
        RenderGroundContactShadow(tRenderPos, isBike ? 0.46f : 0.56f, isBike ? 1.02f : 1.18f, ts.GetYaw(), 0.44f);
        if (!isBike && activeMotoGlbSlot_ >= 22 && activeMotoGlbSlot_ <= 24 && extGlbs_[activeMotoGlbSlot_].ready)
        {
            RenderExternalGlbVehicle(activeMotoGlbSlot_, tm, tmaxWheelSpin_, Clamp(-ts.GetLeanRad() * 0.55f, -0.45f, 0.45f), false, nullptr);
        }
        else if (isBike)
        {
            // v21.0.0 hyperbike: GLB-baked DZ plate + forged wheels — LOD-0 PBR from the parametric builder!
            RenderPbrMesh(meshBikes_[bikeSlot], tm, nullptr, false, nullptr,
                          ts.GetBrakeLightOn() ? 2.6f : (1.0f + nightFactor_ * 1.8f));
        }
        else
        {
            RenderPbrMesh(GetActiveMotoMesh(), tm, nullptr, false, nullptr, ts.GetBrakeLightOn() ? 2.6f : (1.0f + nightFactor_ * 1.8f));
            // Crisp textured yellow Algerian rear plate (01656 / 926 16) tuned cleanly for each bike!
            batchTexQuad_.texSlot = TEX_PLATE_TMAX;
            batchTexQuad_.roughness = 0.28f;
            batchTexQuad_.matKind = 7.0f;
            batchTexQuad_.emissive = {0.10f, 0.08f, 0.02f};
            const float py = (activeCustomMoto_ == 0) ? 0.58f : (activeCustomMoto_ == 1 ? 0.48f : (activeCustomMoto_ == 2 ? 0.39f : 0.43f));
            const float pz = (activeCustomMoto_ == 0) ? 1.125f : (activeCustomMoto_ == 1 ? 0.912f : (activeCustomMoto_ == 2 ? 0.792f : 0.872f));
            const float ps = (activeCustomMoto_ == 0) ? 1.0f : 0.76f;
            RenderBatch(batchTexQuad_, tm * Mat4::Translate({0.0f, py, pz}) * Mat4::RotateX(DegToRad(-24.0f)) *
                                       Mat4::Scale({0.28f * ps, 0.205f * ps, 1.0f}));
            batchTexQuad_.matKind = 0.0f;
        }

        // Render photorealistic LAMA hero in EXACT Lacoste tracksuit seated on the machine (ZERO robot!)
        if (isActiveTw)
        {
            RenderArticulatedHero(true, tm * Mat4::Translate({0.0f, 0.32f, isBike ? 0.02f : 0.12f}), false, nullptr);
        }
    }

    // All Drivable Algerian Cars — v12.0.0: Per-car persistent carGlbSlot_[i] + wheel spin/steer (ZERO color morph on exit!)
    for (size_t i = 0; i < cars_.size(); ++i)
    {
        const bool isActiveCar = (activeVehicleIdx_ == static_cast<int>(i + 1));
        if (carHidden_[i] && !isActiveCar) continue; // v7.0.0: Previous swapped car stays cleanly hidden!
        const auto& cs = cars_[i].GetState();
        const auto& sp = carCatalog_[i];
        if (!IsSphereVisible(cs.position + Vec3{0, 0.8f, 0}, 3.2f, maxDrawDist)) continue;
        const Vec3 cRenderPos{cs.position.x,
                              std::max(cs.position.y, world_.SampleTerrainHeight(cs.position.x, cs.position.z) + SampleSurfaceLift(cs.position.x, cs.position.z)),
                              cs.position.z};
        const Mat4 cm = Mat4::TransformWorld(
            cRenderPos, cs.yawRad,
            cs.terrainPitchRad + cs.bodyPitchRad,
            cs.terrainRollRad + cs.bodyRollRad);
        const int uId = carUltraId_[i];
        const bool isUltra = (uId >= 0 && uId < ULTRA_CAR_COUNT);
        const float spin = isActiveCar ? wheelSpinRad_ : carWheelSpin_[i];
        const float steer = isActiveCar ? steerSmoothRad_ : carSteerRad_[i];
        if (isUltra)
        {
            // v20.0.0: realistic substitute GLB — footprint shadow from the Algerian car catalog spec
            RenderGroundContactShadow(cRenderPos, sp.trackWidthM * 0.60f, sp.lengthM * 0.52f, cs.yawRad, 0.58f);
            RenderUltraCar(uId, cm, spin, steer, cs.brakeLightsOn,
                           (isActiveCar && headlightsOn_) || nightFactor_ > 0.30f, false, nullptr);
        }
        else
        {
            static constexpr int kDefaultPlayerCarGlb[7] = {0, 1, 2, 3, 4, 5, 8};
            const int glbSlot = (carGlbSlot_[i] >= 0 && carGlbSlot_[i] < EXT_GLB_COUNT)
                              ? carGlbSlot_[i]
                              : kDefaultPlayerCarGlb[i % 7];
            const bool usedGlb = extGlbs_[glbSlot].ready && LengthXZ(cs.position - pPos) < std::max(extLodDist * 1.45f, 190.0f);
            RenderGroundContactShadow(cRenderPos, sp.trackWidthM * 0.64f, sp.lengthM * 0.50f, cs.yawRad, 0.54f);
            if (usedGlb)
            {
                RenderExternalGlbVehicle(glbSlot, cm, spin, steer, false, nullptr);
            }
            else if (extGlbs_[0].ready) // v20.0.0: NEVER draw the placeholder procedural car if any realistic GLB is available
            {
                RenderExternalGlbVehicle(0, cm, spin, steer, false, nullptr);
            }
            else
            {
                RenderPbrMesh(meshCars_[i], cm, nullptr, false, nullptr,
                              cs.brakeLightsOn ? 2.4f : (1.0f + nightFactor_ * 1.9f));
            }
        }
        // Only overlay procedural 3D wheels on fallback procedural car (ZERO double-wheels on CC0 GLB or UltraCar!)
        const bool usedGlb = isUltra || (carGlbSlot_[i] >= 0 && carGlbSlot_[i] < EXT_GLB_COUNT && extGlbs_[carGlbSlot_[i]].ready)
                                     || (!(carGlbSlot_[i] >= 0 && carGlbSlot_[i] < EXT_GLB_COUNT && extGlbs_[carGlbSlot_[i]].ready) && extGlbs_[0].ready);
        if (isActiveCar)
        {
            // Keep per-car saved spin/steer updated live every frame
            carWheelSpin_[i] = wheelSpinRad_;
            carSteerRad_[i] = steerSmoothRad_;
            // Subtle steering-animated seated LAMA driver inside left-hand Algiers cabin (scaled cleanly below roof, zero clip!)
            if (camViewMode_ != 2 && !usedGlb)
            {
                const Mat4 drvM = cm * Mat4::Translate({-0.36f, 0.14f, 0.08f}) * Mat4::Scale({0.84f, 0.80f, 0.84f});
                RenderArticulatedHero(true, drvM, false, nullptr);
            }
            const float halfT = sp.trackWidthM * 0.5f + 0.04f;
            const float halfW = sp.wheelbaseM * 0.5f;
            if (!usedGlb)
            {
                RenderDrivenCarWheels(cRenderPos, cs.yawRad,
                                      cs.terrainPitchRad + cs.bodyPitchRad,
                                      cs.terrainRollRad + cs.bodyRollRad,
                                      halfT, -halfW, halfW, 0.34f,
                                      steerSmoothRad_, wheelSpinRad_, false, nullptr);
            }
            // Glowing red rear brake-light LEDs when braking (skip on UltraCar — built-in recessed OLED taillights boost directly!)
            if (cs.brakeLightsOn && !isUltra)
            {
                const Vec3 brCol{1.0f, 0.12f, 0.10f};
                batchUnitBox_.emissive = {3.8f, 0.25f, 0.18f};
                for (int sx = -1; sx <= 1; sx += 2)
                {
                    RenderBatch(batchUnitBox_, cm * Mat4::Translate({sx * (halfT - 0.22f), 0.78f, sp.lengthM * 0.49f}) *
                                               Mat4::Scale({0.34f, 0.11f, 0.05f}), &brCol);
                }
                batchUnitBox_.emissive = {0, 0, 0};
            }
            // High-beam warm-white LED headlight cones when headlights toggled ON (skip on UltraCar — built-in laser DRL!)
            if ((headlightsOn_ || nightFactor_ > 0.35f) && !isUltra)
            {
                const Vec3 hlCol{1.0f, 0.96f, 0.84f};
                batchUnitBox_.emissive = {3.2f, 3.0f, 2.5f};
                for (int sx = -1; sx <= 1; sx += 2)
                {
                    RenderBatch(batchUnitBox_, cm * Mat4::Translate({sx * (halfT - 0.16f), 0.68f, -sp.lengthM * 0.49f}) *
                                               Mat4::Scale({0.34f, 0.14f, 0.08f}), &hlCol);
                }
                batchUnitBox_.emissive = {0, 0, 0};
            }
            // Flashing DGSN police red/blue rooftop LED strobe lightbar when siren ON!
            if (sirenOn_)
            {
                const bool flip = std::fmod(worldTimeS_ * 9.0f, 2.0f) < 1.0f;
                const Vec3 cBlue{0.15f, 0.55f, 1.0f};
                const Vec3 cRed {1.0f, 0.15f, 0.18f};
                batchUnitBox_.emissive = flip ? Vec3{0.8f, 2.4f, 6.2f} : Vec3{0.1f, 0.2f, 0.5f};
                RenderBatch(batchUnitBox_, cm * Mat4::Translate({-0.32f, 1.54f, -0.05f}) * Mat4::Scale({0.46f, 0.13f, 0.24f}), &cBlue);
                batchUnitBox_.emissive = flip ? Vec3{0.5f, 0.1f, 0.1f} : Vec3{6.2f, 0.5f, 0.4f};
                RenderBatch(batchUnitBox_, cm * Mat4::Translate({ 0.32f, 1.54f, -0.05f}) * Mat4::Scale({0.46f, 0.13f, 0.24f}), &cRed);
                batchUnitBox_.emissive = {0, 0, 0};
            }
        }

        if (!isUltra)
        {
            const float gCl = (sp.model == Core::AlgerianCarModel::DaciaSanderoStepway) ? 0.22f : 0.16f;
            // White Front Plate (faces -Z) & Yellow Rear Plate (faces +Z)
            batchTexQuad_.texSlot = TEX_PLATE_WHITE;
            batchTexQuad_.roughness = 0.25f;
            batchTexQuad_.matKind = 7.0f;
            batchTexQuad_.emissive = {0.06f, 0.06f, 0.06f};
            RenderBatch(batchTexQuad_, cm * Mat4::Translate({0.0f, gCl + 0.24f, -sp.lengthM * 0.498f}) *
                                       Mat4::RotateY(Core::kPi) * Mat4::Scale({0.56f, 0.125f, 1.0f}));
            batchTexQuad_.texSlot = TEX_PLATE_YELLOW;
            batchTexQuad_.emissive = {0.10f, 0.08f, 0.01f};
            RenderBatch(batchTexQuad_, cm * Mat4::Translate({0.0f, gCl + 0.34f, sp.lengthM * 0.498f}) *
                                       Mat4::Scale({0.56f, 0.125f, 1.0f}));
            batchTexQuad_.matKind = 0.0f;
        }
    }

    // Up to 36 Live AI Algiers Traffic Cars — iconic CC0 realistic vehicles only (taxis, police, bus, vans, sports)
    const auto& trAgents = traffic_.GetAgents();
    const size_t trLim = std::min<size_t>(trAgents.size(), static_cast<size_t>(maxTrafficDraw_));
    static constexpr int kTrafficUltraMix[12] = {1, 11, 19, 24, 26, 28, 34, 40, 46, 51, 52, 54};
    for (size_t ti = 0; ti < trLim; ++ti)
    {
        const auto& ag = trAgents[ti];
        if (!IsSphereVisible(ag.position + Vec3{0, 0.9f, 0}, 3.6f, propDist)) continue;
        // v16.0.0: Exact road asphalt lift (+14.5cm) so AI traffic car tires rest solidly ON TOP of asphalt!
        const Vec3 agPos{ag.position.x, ag.position.y + 0.145f, ag.position.z};
        const Mat4 am = Mat4::TransformWorld(agPos, ag.yawRad, ag.pitchRad, 0.0f);
        // Every 3rd non-taxi AI car cruises in a distinctive realistic CC0 showroom car (sequential, varied)
        if (ag.model != Core::AlgerianCarModel::RenaultSymbolTaxi && (ti % 3 == 1))
        {
            const int uIdx = kTrafficUltraMix[(ti / 3) % 12];
            const float spdFrac = Clamp(ag.speedMs / 10.5f, 0.0f, 1.8f);
            const float aiSpin = (ag.speedMs < 0.18f) ? 0.0f : (trafficWheelSpin_ * spdFrac + static_cast<float>(ti) * 0.9f);
            RenderUltraCar(uIdx, am, aiSpin, ag.steerRad, ag.braking, nightFactor_ > 0.30f, false, nullptr);
            if ((ag.position - pPos).LengthSq() < 80.0f * 80.0f)
            {
                RenderGroundContactShadow(agPos, 1.02f, 2.08f, ag.yawRad, 0.46f);
            }
            continue;
        }
        static constexpr int kTrafficCarSlots[37] = {
            1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,
            72,73,74,75,76,77,78,79, // Sports, coupe, rally, luxury & armored SUVs
            96,97,98,                 // v12.0.0: GitHub Innerscene CC0 1.0 Sedan, Hatchback & Algiers Fourgon!
            100,101,102,103,104       // v20.0.0: high-detail GitHub CC0 realistic cars
        };
        int glbSlot = (ag.model == Core::AlgerianCarModel::RenaultSymbolTaxi)
                    ? 0
                    : kTrafficCarSlots[ti % 37];
        if (!extGlbs_[glbSlot].ready && glbSlot >= 96) glbSlot = kTrafficCarSlots[ti % 22];
        if (extGlbs_[glbSlot].ready)
        {
            const float distSq = (ag.position - pPos).LengthSq();
            if (distSq < 76.0f * 76.0f)
            {
                const float spdFrac = Clamp(ag.speedMs / 10.5f, 0.0f, 1.8f);
                const float aiSpin = (ag.speedMs < 0.18f) ? 0.0f : (trafficWheelSpin_ * spdFrac + static_cast<float>(ti) * 0.9f);
                RenderExternalGlbVehicle(glbSlot, am, aiSpin, ag.steerRad, false, nullptr);
                RenderGroundContactShadow(agPos, 0.98f, 2.05f, ag.yawRad, 0.42f);
            }
            else
            {
                RenderExternalGlb(glbSlot, am, 1.0f, nullptr, 5.0f, false, nullptr);
            }
            // Crisp real-time red brake light strips when AI car decelerates or yields!
            if (ag.braking)
            {
                const Vec3 bc{1.0f, 0.10f, 0.08f};
                batchUnitBox_.emissive = {3.2f, 0.22f, 0.15f};
                for (int sx = -1; sx <= 1; sx += 2)
                {
                    RenderBatch(batchUnitBox_, am * Mat4::Translate({sx * 0.62f, 0.74f, 2.02f}) *
                                               Mat4::Scale({0.28f, 0.09f, 0.05f}), &bc);
                }
                batchUnitBox_.emissive = {0, 0, 0};
            }
            // v8.0.0: Realistic blinking amber LED turn signals during U-turns & intersections!
            if (ag.turnSignal != 0 && std::fmod(worldTimeS_ * 2.8f + static_cast<float>(ti) * 0.37f, 1.0f) < 0.52f)
            {
                const float sideX = (ag.turnSignal < 0) ? -0.78f : 0.78f;
                const Vec3 ac{1.0f, 0.62f, 0.08f};
                batchUnitBox_.emissive = {4.2f, 2.2f, 0.18f};
                RenderBatch(batchUnitBox_, am * Mat4::Translate({sideX, 0.70f, -2.02f}) *
                                           Mat4::Scale({0.14f, 0.08f, 0.05f}), &ac);
                RenderBatch(batchUnitBox_, am * Mat4::Translate({sideX, 0.74f,  2.02f}) *
                                           Mat4::Scale({0.14f, 0.08f, 0.05f}), &ac);
                batchUnitBox_.emissive = {0, 0, 0};
            }
        }
        else if (extGlbs_[1].ready) // v20.0.0: substitute realistic GLB before the placeholder mesh
        {
            const float aiSpin = (ag.speedMs < 0.18f) ? 0.0f : (trafficWheelSpin_ * Clamp(ag.speedMs / 10.5f, 0.0f, 1.8f) + static_cast<float>(ti) * 0.9f);
            RenderExternalGlbVehicle((ag.model == Core::AlgerianCarModel::RenaultSymbolTaxi && extGlbs_[0].ready) ? 0 : 1,
                                     am, aiSpin, ag.steerRad, false, nullptr);
        }
        else
        {
            const size_t meshIdx = (ag.model == Core::AlgerianCarModel::RenaultSymbolTaxi) ? 0 : 1;
            const Vec3 tint = SrgbColorToLin(ag.paintColor);
            RenderPbrMesh(meshCars_[meshIdx], am, &tint, false, nullptr, ag.braking ? 2.5f : nightEmissive);
        }
    }

    // Bobbing Harbor Ships across the turquoise Bay of Algiers (Cargo, Ferry, Yacht & Fishing Trawlers!)
    for (size_t si = 0; si < harborShips_.size(); ++si)
    {
        const auto& sh = harborShips_[si];
        if (!extGlbs_[sh.slot].ready) continue;
        const float bobY  = std::sin(worldTimeS_ * 1.1f + static_cast<float>(si) * 1.7f) * 0.28f;
        const float pitch = std::sin(worldTimeS_ * 0.9f + static_cast<float>(si)) * 0.042f;
        const float roll  = std::cos(worldTimeS_ * 1.2f + static_cast<float>(si) * 2.1f) * 0.060f;
        const Mat4 sm = Mat4::TransformWorld({sh.pos.x, sh.pos.y + bobY, sh.pos.z}, sh.yaw, pitch, roll);
        RenderExternalGlb(sh.slot, sm, sh.scale, nullptr, 0.0f, false, nullptr);
    }

    // 32 Living Algerian AI Pedestrian Bots (talking on smartphones, chatting, cafe, mosque, DGSN officers!)
    RenderAlgerianNpcs(false, nullptr);
    RenderGangMissionWorld(false, nullptr);
    RenderAlgiersStreetRealismV9(false, nullptr);

    // Smooth Anatomical Lacoste Hero on foot (ZERO Minecraft blocks — lit cigarette, Krondari knife, or 9mm pistol!)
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

#if defined(ELBAHDJA_METAL)
    if (metalFrame)
    {
        metalDevice_->EndRenderPass();
        metalDevice_->EndFrame(); // commits + presents the drawable
        metalDrawable_ = 0;
    }
#endif
    // v11.0 Live Frame Profiler timings (EMA-smoothed ms + exact draw call & triangle counts)
    const auto tFrameEnd = SteadyClock::now();
    const float simMs = std::chrono::duration<float, std::milli>(tSimEnd - tFrameStart).count();
    const float shMs  = std::chrono::duration<float, std::milli>(tShEnd - tShStart).count();
    const float scMs  = std::chrono::duration<float, std::milli>(tFrameEnd - tShEnd).count();
    profSimMs_    = Lerp(profSimMs_, simMs, 0.14f);
    profShadowMs_ = Lerp(profShadowMs_, shMs, 0.14f);
    profSceneMs_  = Lerp(profSceneMs_, scMs, 0.14f);
    lastDrawCalls_ = frameDrawCalls_;
    lastTriangles_ = frameTriangles_;
}

void NativeEngine::RenderShadowCasters(const Mat4& lightVP, float shCull, bool farMacroOnly)
{
    const Vec3 pPos = hero_.GetState().position;

    if (LengthXZ(pPos) < (farMacroOnly ? 260.0f : 135.0f))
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
        {
            if constexpr (kMosquesEnabled) RenderPbrMesh(meshMosque_, m, nullptr, true, &lightVP);
        }
        else if (bp.archetype == Core::BuildingArchetype::CasbahTerracedHouse)
            RenderPbrMesh(meshCasbah_, m, nullptr, true, &lightVP);
        else if (bp.archetype != Core::BuildingArchetype::KetchaouaLandmarkMosque &&
                 bp.archetype != Core::BuildingArchetype::KioskNewsstand)
            RenderPbrMesh(meshHaussmann_, m, nullptr, true, &lightVP);
    }
    if constexpr (kMosquesEnabled)
    {
        if (LengthXZ(Vec3{-165, 0, -238} - pPos) < shCull + 40.0f)
        {
            RenderPbrMesh(meshKetchaoua_, Mat4::Translate({-165, world_.SampleTerrainHeight(-165, -238), -238}),
                          nullptr, true, &lightVP);
        }
        if (LengthXZ(Vec3{245.0f, 0.0f, -255.0f} - pPos) < shCull + 110.0f)
        {
            const float djY = std::max(2.2f, world_.SampleTerrainHeight(245.0f, -255.0f));
            RenderPbrMesh(meshDjamaa_, Mat4::Translate({245.0f, djY, -255.0f}),
                          nullptr, true, &lightVP);
        }
    }
    if constexpr (!kNoRoadBarriers)
    {
        if (!farMacroOnly)
        {
            for (const auto& jb : jerseys_)
            {
                if (LengthXZ(jb.pos - pPos) < shCull)
                    RenderPbrMesh(meshJersey_, Mat4::TransformModel(jb.pos, -jb.yaw), nullptr, true, &lightVP);
            }
            for (const auto& gr : guardrails_)
            {
                if (LengthXZ(gr.pos - pPos) < shCull)
                    RenderPbrMesh(meshGuardrail_, Mat4::TransformModel(gr.pos, -gr.yaw), nullptr, true, &lightVP);
            }
            for (const auto& bl : bollards_)
            {
                if (LengthXZ(bl.pos - pPos) < std::min(shCull, 44.0f))
                    RenderPbrMesh(meshBollard_, Mat4::TransformModel(bl.pos, -bl.yaw), nullptr, true, &lightVP);
            }
            for (const auto& br : barrages_)
            {
                if (LengthXZ(br.pos - pPos) < shCull + 12.0f)
                    RenderPbrMesh(meshBarrage_, Mat4::TransformModel(br.pos, -br.yaw), nullptr, true, &lightVP);
            }
        }
    }
    for (const auto& bb : billboards_)
    {
        if (LengthXZ(bb.pos - pPos) < shCull)
            RenderPbrMesh(meshBillboard_, Mat4::TransformModel(bb.pos, bb.yaw), nullptr, true, &lightVP);
    }
    if (!farMacroOnly)
    {
        for (const auto& bs : busShelters_)
        {
            if (LengthXZ(bs.pos - pPos) < shCull)
                RenderPbrMesh(meshBusShelter_, Mat4::TransformModel(bs.pos, bs.yaw), nullptr, true, &lightVP);
        }
    }
    // DGSN 1548 Police Stations (HQ + district commissariats) & Grand Walkable Chaabi Café cast crisp long shadows!
    {
        const float px = 56.0f, pz = 18.0f;
        if (LengthXZ(Vec3{px, 0.0f, pz} - pPos) < shCull + 28.0f)
            RenderPbrMesh(meshDgsnStation_, Mat4::TransformModel({px, world_.SampleTerrainHeight(px, pz), pz}, DegToRad(-105.0f)),
                          nullptr, true, &lightVP);
        for (const auto& ds : extraDgsnStations_)
        {
            if (LengthXZ(ds.pos - pPos) < shCull + 28.0f)
                RenderPbrMesh(meshDgsnStation_, Mat4::TransformModel(ds.pos, ds.yaw), nullptr, true, &lightVP);
        }
        if (LengthXZ(grandCafePos_ - pPos) < shCull + 28.0f)
            RenderPbrMesh(meshGrandCafe_, Mat4::TransformModel(grandCafePos_, 0.0f), nullptr, true, &lightVP);
    }
    for (const auto& lt : limeTrees_)
    {
        if (LengthXZ(lt.pos - pPos) < shCull)
            RenderPbrMesh(meshLimeTree_, Mat4::TransformModel(lt.pos, lt.yaw, {lt.scale, lt.scale, lt.scale}),
                          nullptr, true, &lightVP);
    }
    if (!farMacroOnly)
    {
        for (const auto& cs : communeSigns_)
        {
            if (LengthXZ(cs.pos - pPos) < shCull)
                RenderPbrMesh(meshCommuneSign_, Mat4::TransformModel(cs.pos, cs.yaw, {cs.scale, cs.scale, cs.scale}),
                              nullptr, true, &lightVP);
        }
        for (size_t twI = 0; twI < (1 + bikes_.size()); ++twI)
        {
            const bool isBike = (twI > 0);
            const int bikeSlot = isBike ? static_cast<int>(twI - 1) : -1;
            const int twIdx = isBike ? (kSportBikeIdxBase + bikeSlot) : 0;
            const bool hidden = isBike ? bikeHidden_[bikeSlot] : tmaxHidden_;
            const bool isAct = (activeVehicleIdx_ == twIdx);
            if (hidden && !isAct) continue;
            const Core::TwoWheelerSim& ts = isBike ? static_cast<const Core::TwoWheelerSim&>(bikes_[bikeSlot])
                                                   : static_cast<const Core::TwoWheelerSim&>(tmax_);
            if (LengthXZ(ts.GetPosition() - pPos) < shCull)
            {
                const Mat4 tm = Mat4::TransformWorld(ts.GetPosition(), ts.GetYaw(),
                                                     ts.GetPitchRad() + ts.GetWheelieAngleRad(), ts.GetLeanRad());
                RenderPbrMesh(isBike ? meshBikes_[bikeSlot] : GetActiveMotoMesh(), tm, nullptr, true, &lightVP);
                if (isAct)
                {
                    RenderArticulatedHero(true, tm * Mat4::Translate({0.0f, 0.34f, 0.12f}), true, &lightVP);
                }
            }
        }
    }
    for (size_t i = 0; i < cars_.size(); ++i)
    {
        const bool isAct = (activeVehicleIdx_ == static_cast<int>(i + 1));
        if (carHidden_[i] && !isAct) continue;
        const auto& cs = cars_[i].GetState();
        if (LengthXZ(cs.position - pPos) > shCull) continue;
        const Mat4 cm = Mat4::TransformWorld(cs.position, cs.yawRad,
                                             cs.terrainPitchRad + cs.bodyPitchRad,
                                             cs.terrainRollRad + cs.bodyRollRad);
        const int uId = carUltraId_[i];
        const int gs = carGlbSlot_[i];
        if (uId >= 0 && uId < ULTRA_CAR_COUNT && !farMacroOnly && LengthXZ(cs.position - pPos) < 62.0f)
        {
            RenderUltraCar(uId, cm, isAct ? wheelSpinRad_ : carWheelSpin_[i],
                           isAct ? steerSmoothRad_ : carSteerRad_[i], false, false, true, &lightVP);
        }
        else if (!farMacroOnly && gs >= 0 && gs < EXT_GLB_COUNT && extGlbs_[gs].ready && LengthXZ(cs.position - pPos) < 58.0f)
        {
            RenderExternalGlbVehicle(gs, cm, isAct ? wheelSpinRad_ : carWheelSpin_[i],
                                     isAct ? steerSmoothRad_ : carSteerRad_[i], true, &lightVP);
        }
        else
        {
            // v20.0.0: never leave the player car shadowless/placeholder — substitute a ready realistic GLB
            static constexpr int kDefaultPlayerCarGlb[7] = {0, 1, 2, 3, 4, 5, 8};
            const int sub = (gs >= 0 && gs < EXT_GLB_COUNT) ? gs : kDefaultPlayerCarGlb[i % 7];
            if (sub >= 0 && sub < EXT_GLB_COUNT && extGlbs_[sub].ready && LengthXZ(cs.position - pPos) < 58.0f)
                RenderExternalGlbVehicle(sub, cm, isAct ? wheelSpinRad_ : carWheelSpin_[i],
                                         isAct ? steerSmoothRad_ : carSteerRad_[i], true, &lightVP);
            else
                RenderPbrMesh(meshCars_[i], cm, nullptr, true, &lightVP);
        }
    }
    if (!farMacroOnly)
    {
        if (activeVehicleIdx_ == -1)
        {
            RenderArticulatedHero(false, Mat4::Identity(), true, &lightVP);
        }
        RenderAlgerianNpcs(true, &lightVP);
        RenderGangMissionWorld(true, &lightVP);
    }
    RenderAlgiersStreetRealismV9(true, &lightVP);
}

// v20.0.0: Procedural UltraCarFleet loft renderer RETIRED (user-reported "ugly stylized cars").
// Every call site now draws a real CC0 3D car GLB — wheel spin/steer are handled natively by
// RenderExternalGlbVehicle (built-in wheel rig auto-detection at upload time).
void NativeEngine::RenderUltraCar(int ultraId, const Mat4& worldModel, float spinRad, float steerRad,
                                  bool brakeLights, bool headlightsOn, bool shadowOnly, const Mat4* lightVP)
{
    (void)brakeLights; (void)headlightsOn;
    if (ultraId < 0 || ultraId >= ULTRA_CAR_COUNT) return;
    int slot = kShowcaseGlbSlots[ultraId % 38];
    if (!extGlbs_[slot].ready) // stream still in flight — fall back to the guaranteed staples before drawing nothing
        slot = extGlbs_[0].ready ? 0 : (extGlbs_[1].ready ? 1 : (extGlbs_[96].ready ? 96 : slot));
    RenderExternalGlbVehicle(slot, worldModel, spinRad, steerRad, shadowOnly, lightVP);
}

void NativeEngine::RenderShadowPass(const Mat4& nearVP, const Mat4& farVP, bool updateFar)
{
    if (shadowFbo_ == 0 || shadowSize_ <= 0 || shadowCascades_ <= 0)
    {
        return;
    }
    const auto& prof = GfxConfig::GetQualityProfile(static_cast<int>(quality_));

    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo_);
    // Fast-Z double-rate hardware depth-only pass: disable color writes + apply slope polygon offset!
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(GfxConfig::kShadowPolySlopeFactor, GfxConfig::kShadowPolyUnits);
    glUseProgram(progShadow_);
    shadowRigDirty_ = true;
    ResetGpuRigUniforms(true);

    // Cascade 0 (Near ultra-sharp tile: ~2.3cm/texel around LAMA, vehicles & Hanout!)
    glEnable(GL_SCISSOR_TEST);
    glViewport(0, 0, shadowSize_, shadowSize_);
    glScissor(0, 0, shadowSize_, shadowSize_);
    glClear(GL_DEPTH_BUFFER_BIT);
    RenderShadowCasters(nearVP, prof.nearCullRadiusM, false);

    // Cascade 1 (Far long-range tile: up to 296m x 296m golden-hour architectural shadows!)
    if (shadowCascades_ >= 2 && updateFar)
    {
        glViewport(shadowSize_, 0, shadowSize_, shadowSize_);
        glScissor(shadowSize_, 0, shadowSize_, shadowSize_);
        glClear(GL_DEPTH_BUFFER_BIT);
        RenderShadowCasters(farVP, prof.farCullRadiusM, true);
    }

    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

void NativeEngine::RenderSkyDome(const Vec3& fwd, const Vec3& right, const Vec3& up, float fovDeg, float aspect)
{
#if defined(ELBAHDJA_METAL)
    if (metalEnabled_ && metalDevice_ && metalPsoSky_ != 0)
    {
        MetalSkyDraw(fwd, right, up, fovDeg, aspect);
        return;
    }
#endif
    const auto& prof = GfxConfig::GetQualityProfile(static_cast<int>(quality_));
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glUseProgram(progSky_);
    glUniform3f(skyLoc_.uCamFwd, fwd.x, fwd.y, fwd.z);
    glUniform3f(skyLoc_.uCamRight, right.x, right.y, right.z);
    glUniform3f(skyLoc_.uCamUp, up.x, up.y, up.z);
    glUniform1f(skyLoc_.uTanHalfFov, std::tan(DegToRad(fovDeg) * 0.5f));
    glUniform1f(skyLoc_.uAspect, aspect);
    glUniform3f(skyLoc_.uSunDir, sunDir_.x, sunDir_.y, sunDir_.z);
    glUniform3f(skyLoc_.uZenithCol, skyZenith_.x, skyZenith_.y, skyZenith_.z);
    glUniform3f(skyLoc_.uHorizonCol, skyHorizon_.x, skyHorizon_.y, skyHorizon_.z);
    glUniform3f(skyLoc_.uSunDiscCol, sunDiscCol_.x, sunDiscCol_.y, sunDiscCol_.z);
    glUniform1f(skyLoc_.uTime, worldTimeS_);
    glUniform1f(skyLoc_.uNightFactor, nightFactor_);
    if (skyLoc_.uScreenParams >= 0)
    {
        glUniform4f(skyLoc_.uScreenParams,
                    1.0f / std::max(viewW_, 1), 1.0f / std::max(viewH_, 1),
                    prof.enableFilmPolish ? 1.0f : 0.0f,
                    prof.enableSunShafts ? 1.0f : 0.0f);
    }
    glBindVertexArray(fsQuadVao_);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    ++frameDrawCalls_;
    frameTriangles_ += 2;
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
}

void NativeEngine::RenderTerrain(const Mat4& viewProj, const Mat4& lightVP, const Mat4& lightVP1)
{
    if (meshTerrain_.batches.empty()) return;
    const auto& tb = meshTerrain_.batches[0];
    if (tb.indexCount <= 0) return;
#if defined(ELBAHDJA_METAL)
    if (metalEnabled_ && metalDevice_ && metalPsoTerrain_ != 0)
    {
        if (tb.metalMesh != 0) MetalTerrainDraw(tb.metalMesh, tb.indexCount);
        return;
    }
#endif
    if (!tb.vao) return;
    const auto& prof = GfxConfig::GetQualityProfile(static_cast<int>(quality_));

    glUseProgram(progTerrain_);
    glUniformMatrix4fv(terrLoc_.uViewProj, 1, GL_FALSE, viewProj.m);
    glUniformMatrix4fv(terrLoc_.uLightVP, 1, GL_FALSE, lightVP.m);
    if (terrLoc_.uLightVP1 >= 0) glUniformMatrix4fv(terrLoc_.uLightVP1, 1, GL_FALSE, lightVP1.m);
    glUniform1f(terrLoc_.uUseShadow, shadowFbo_ ? 1.0f : 0.0f);
    glUniform1f(terrLoc_.uShadowTexel, 1.0f / std::max(shadowSize_, 1));
    if (terrLoc_.uHasCascade1 >= 0) glUniform1f(terrLoc_.uHasCascade1, (shadowCascades_ >= 2 && farCascadeValid_) ? 1.0f : 0.0f);
    if (terrLoc_.uScreenParams >= 0)
    {
        glUniform4f(terrLoc_.uScreenParams,
                    1.0f / std::max(viewW_, 1), 1.0f / std::max(viewH_, 1),
                    prof.enableFilmPolish ? 1.0f : 0.0f,
                    prof.enableSunShafts ? 1.0f : 0.0f);
    }
    glUniform3f(terrLoc_.uCamPos, camPos_.x, camPos_.y, camPos_.z);
    glUniform3f(terrLoc_.uSunDir, sunDir_.x, sunDir_.y, sunDir_.z);
    glUniform3f(terrLoc_.uSunColor, sunColor_.x, sunColor_.y, sunColor_.z);
    glUniform3f(terrLoc_.uSkyColor, skyColor_.x, skyColor_.y, skyColor_.z);
    glUniform3f(terrLoc_.uBounceColor, bounceColor_.x, bounceColor_.y, bounceColor_.z);
    glUniform3f(terrLoc_.uFogColor, fogColor_.x, fogColor_.y, fogColor_.z);
    glUniform1f(terrLoc_.uFogStart, fogStart_);
    glUniform1f(terrLoc_.uFogEnd, fogEnd_);
    glUniform1f(terrLoc_.uExposure, exposure_);
    glUniform1f(terrLoc_.uVibrance, vibrance_);
    if (terrLoc_.uRain >= 0) glUniform1f(terrLoc_.uRain, (weatherMode_ == 3) ? 1.0f : 0.0f);
    glUniform4f(terrLoc_.uPt0PosR, pt0Pos_.x, pt0Pos_.y, pt0Pos_.z, pt0Rad_);
    glUniform3f(terrLoc_.uPt0Col, pt0Col_.x, pt0Col_.y, pt0Col_.z);
    glUniform4f(terrLoc_.uPt1PosR, pt1Pos_.x, pt1Pos_.y, pt1Pos_.z, pt1Rad_);
    glUniform3f(terrLoc_.uPt1Col, pt1Col_.x, pt1Col_.y, pt1Col_.z);
    glUniform4f(terrLoc_.uPt2PosR, pt2Pos_.x, pt2Pos_.y, pt2Pos_.z, pt2Rad_);
    glUniform3f(terrLoc_.uPt2Col, pt2Col_.x, pt2Col_.y, pt2Col_.z);

    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, textures_[TEX_PLAZA_GRANITE]);
    glUniform1i(terrLoc_.uTexPlaza, 0);
    // v9.0.0: Upgrade terrain ground to photorealistic Mediterranean Algerian soil/gravel/dry earth!
    const int groundTex = texUploaded_[TEX_GROUND_REAL] ? TEX_GROUND_REAL : TEX_MED_GRASS;
    const int asphTex   = texUploaded_[TEX_ASPHALT_CRACKED] ? TEX_ASPHALT_CRACKED : TEX_ASPHALT;
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, textures_[groundTex]);
    glUniform1i(terrLoc_.uTexGrass, 1);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, textures_[TEX_LIMESTONE]);
    glUniform1i(terrLoc_.uTexRock, 2);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, textures_[asphTex]);
    glUniform1i(terrLoc_.uTexAsphalt, 3);
    glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D, shadowDepthTex_);
    glUniform1i(terrLoc_.uShadowMap, 4);
    if (terrLoc_.uEnvMap >= 0 && envCubeTex_)
    {
        glActiveTexture(GL_TEXTURE5); glBindTexture(GL_TEXTURE_CUBE_MAP, envCubeTex_);
        glUniform1i(terrLoc_.uEnvMap, 5);
    }

    glBindVertexArray(tb.vao);
    glDrawElements(GL_TRIANGLES, tb.indexCount, GL_UNSIGNED_INT, nullptr);
    ++frameDrawCalls_;
    frameTriangles_ += static_cast<uint32_t>(tb.indexCount / 3);
    glBindVertexArray(0);
}

void NativeEngine::RenderWater(const Mat4& viewProj)
{
    (void)viewProj;
#if defined(ELBAHDJA_METAL)
    if (metalEnabled_ && metalDevice_ && metalPsoWater_ != 0)
    {
        MetalWaterDraw();
        return;
    }
#endif
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glUseProgram(progWater_);
    glUniformMatrix4fv(waterLoc_.uViewProj, 1, GL_FALSE, viewProj.m);
    glUniform3f(waterLoc_.uCamPos, camPos_.x, camPos_.y, camPos_.z);
    glUniform3f(waterLoc_.uSunDir, sunDir_.x, sunDir_.y, sunDir_.z);
    glUniform3f(waterLoc_.uSunColor, sunColor_.x, sunColor_.y, sunColor_.z);
    glUniform3f(waterLoc_.uSkyColor, skyColor_.x, skyColor_.y, skyColor_.z);
    glUniform3f(waterLoc_.uFogColor, fogColor_.x, fogColor_.y, fogColor_.z);
    glUniform1f(waterLoc_.uTime, worldTimeS_);
    if (waterLoc_.uRain >= 0) glUniform1f(waterLoc_.uRain, (weatherMode_ == 3) ? 1.0f : 0.0f);
    if (waterLoc_.uEnvMap >= 0 && envCubeTex_)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, envCubeTex_);
        glUniform1i(waterLoc_.uEnvMap, 0);
    }
    glBindVertexArray(waterVao_);
    glDrawElements(GL_TRIANGLES, waterIdxCount_, GL_UNSIGNED_INT, nullptr);
    ++frameDrawCalls_;
    frameTriangles_ += static_cast<uint32_t>(waterIdxCount_ / 3);
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
}

void NativeEngine::RenderBatch(const GpuDrawBatch& b, const Mat4& model, const Vec3* colorTint, float emissiveBoost,
                               const float (*rigA)[4], const float (*rigB)[4])
{
#if defined(ELBAHDJA_METAL)
    if (metalEnabled_ && metalDevice_ != nullptr && b.metalMesh != 0 && b.indexCount > 0)
    {
        int effSlot = b.texSlot;
        if (effSlot == TEX_ASPHALT && texUploaded_[TEX_ASPHALT_CRACKED]) effSlot = TEX_ASPHALT_CRACKED;
        else if (effSlot == TEX_MED_GRASS && texUploaded_[TEX_GROUND_REAL]) effSlot = TEX_GROUND_REAL;
        const bool hasTex = (effSlot >= 0 && effSlot < TEX_COUNT && texUploaded_[effSlot] && metalTex_[effSlot] != 0);
        const Vec3 col = colorTint ? *colorTint : b.baseLinear;
        MetalDrawParams p{};
        p.mesh = b.metalMesh;
        p.indexCount = static_cast<std::uint32_t>(b.indexCount);
        p.model = model;
        p.base = col;
        p.alpha = b.alpha;
        p.emissive = b.emissive;
        p.emissiveBoost = emissiveBoost;
        p.uvScaleX = b.uvScaleX; p.uvScaleY = b.uvScaleY;
        p.metallic = b.metallic; p.roughness = b.roughness; p.clearcoat = b.clearcoat;
        p.triplanar = hasTex ? b.triplanarFreq : 0.0f;
        p.matKind = b.matKind;
        p.bumpStrength = b.bumpStrength;
        p.hasTex = hasTex ? 1.0f : 0.0f;
        p.albedo = hasTex ? metalTex_[effSlot] : 0;
        if (rigA) { for (int i = 0; i < 4; ++i) p.rigA[i] = (*rigA)[i]; }
        if (rigB) { for (int i = 0; i < 4; ++i) p.rigB[i] = (*rigB)[i]; }
        p.blend = b.alphaBlend;
        p.doubleSided = b.doubleSided;
        MetalDraw(p);
        return;
    }
#endif
    if (!b.vao || b.indexCount <= 0) return;
    glUniformMatrix4fv(pbrLoc_.uModel, 1, GL_FALSE, model.m);
    glUniform2f(pbrLoc_.uUVScale, b.uvScaleX, b.uvScaleY);
    const Vec3 col = colorTint ? *colorTint : b.baseLinear;
    glUniform4f(pbrLoc_.uBaseColor, col.x, col.y, col.z, b.alpha);
    glUniform3f(pbrLoc_.uEmissive, b.emissive.x * emissiveBoost, b.emissive.y * emissiveBoost, b.emissive.z * emissiveBoost);
    glUniform1f(pbrLoc_.uMetallic, b.metallic);
    glUniform1f(pbrLoc_.uRoughness, b.roughness);
    glUniform1f(pbrLoc_.uClearcoat, b.clearcoat);

    // v9.0.0: Automatically substitute photorealistic cracked Algiers tarmac on road asphalt batches!
    int effSlot = b.texSlot;
    if (effSlot == TEX_ASPHALT && texUploaded_[TEX_ASPHALT_CRACKED]) effSlot = TEX_ASPHALT_CRACKED;
    else if (effSlot == TEX_MED_GRASS && texUploaded_[TEX_GROUND_REAL]) effSlot = TEX_GROUND_REAL;
    const bool hasTex = (effSlot >= 0 && effSlot < TEX_COUNT && texUploaded_[effSlot]);
    glUniform1f(pbrLoc_.uHasTex, hasTex ? 1.0f : 0.0f);
    glUniform1f(pbrLoc_.uTriplanar, hasTex ? b.triplanarFreq : 0.0f);
    glUniform1f(pbrLoc_.uMatKind, b.matKind);
    glUniform1f(pbrLoc_.uBumpStrength, hasTex ? b.bumpStrength : 0.0f);
    if (hasTex)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textures_[effSlot]);
    }

    if (b.doubleSided) glDisable(GL_CULL_FACE);
    if (b.alphaBlend)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    glBindVertexArray(b.vao);
    glDrawElements(GL_TRIANGLES, b.indexCount, GL_UNSIGNED_INT, nullptr);
    ++frameDrawCalls_;
    frameTriangles_ += static_cast<uint32_t>(b.indexCount / 3);
    glBindVertexArray(0);

    if (b.alphaBlend) glDisable(GL_BLEND);
    if (b.doubleSided) glEnable(GL_CULL_FACE);
}

void NativeEngine::RenderPbrMesh(const GpuMesh& mesh, const Mat4& model, const Vec3* paintOverride,
                                 bool castShadowOnly, const Mat4* lightVP, float emissiveBoost)
{
    if (castShadowOnly && lightVP)
    {
#if defined(ELBAHDJA_METAL)
        if (metalEnabled_ && metalDevice_ != nullptr)
        {
            for (const auto& b : mesh.batches)
            {
                if (b.alphaBlend || b.metalMesh == 0) continue;
                MetalDrawParams p{};
                p.mesh = b.metalMesh;
                p.indexCount = static_cast<std::uint32_t>(b.indexCount);
                p.model = model;
                p.emissiveBoost = emissiveBoost;
                p.hasTex = 0.0f;
                MetalDrawShadow(p);
            }
            return;
        }
#endif
        ResetGpuRigUniforms(true);
        const Mat4 lmvp = (*lightVP) * model;
        glUniformMatrix4fv(shadowLoc_.uLightMVP >= 0 ? shadowLoc_.uLightMVP : glGetUniformLocation(progShadow_, "uLightMVP"),
                           1, GL_FALSE, lmvp.m);
        for (const auto& b : mesh.batches)
        {
            if (b.alphaBlend || !b.vao) continue;
            glBindVertexArray(b.vao);
            glDrawElements(GL_TRIANGLES, b.indexCount, GL_UNSIGNED_INT, nullptr);
            ++frameDrawCalls_;
            frameTriangles_ += static_cast<uint32_t>(b.indexCount / 3);
        }
        glBindVertexArray(0);
        return;
    }

    ResetGpuRigUniforms(false);
    for (const auto& b : mesh.batches)
    {
        const Vec3* overrideCol = (paintOverride && b.isPaintSlot) ? paintOverride : nullptr;
        RenderBatch(b, model, overrideCol, emissiveBoost);
    }
}

void NativeEngine::RenderHumanMeshTinted(const GpuMesh& mesh, const Mat4& model, const HumanPalette& pal,
                                         bool pantsPrimary, bool shadowOnly, const Mat4* lightVP)
{
    if (shadowOnly && lightVP)
    {
#if defined(ELBAHDJA_METAL)
        if (metalEnabled_ && metalDevice_ != nullptr)
        {
            for (const auto& b : mesh.batches)
            {
                if (b.metalMesh == 0) continue;
                MetalDrawParams p{};
                p.mesh = b.metalMesh;
                p.indexCount = static_cast<std::uint32_t>(b.indexCount);
                p.model = model;
                MetalDrawShadow(p);
            }
            return;
        }
#endif
        const Mat4 lmvp = (*lightVP) * model;
        glUniformMatrix4fv(shadowLoc_.uLightMVP >= 0 ? shadowLoc_.uLightMVP : glGetUniformLocation(progShadow_, "uLightMVP"),
                           1, GL_FALSE, lmvp.m);
        for (const auto& b : mesh.batches)
        {
            glBindVertexArray(b.vao);
            glDrawElements(GL_TRIANGLES, b.indexCount, GL_UNSIGNED_INT, nullptr);
            ++frameDrawCalls_;
            frameTriangles_ += static_cast<uint32_t>(b.indexCount / 3);
        }
        glBindVertexArray(0);
        return;
    }
    const Vec3 whiteTint{1.0f, 1.0f, 1.0f};
    const Vec3 suitTint{
        Lerp(1.0f, Clamp(pal.primary.x * 2.4f + 0.30f, 0.25f, 1.15f), pal.showLacosteBadge ? 0.0f : 0.85f),
        Lerp(1.0f, Clamp(pal.primary.y * 2.4f + 0.30f, 0.25f, 1.15f), pal.showLacosteBadge ? 0.0f : 0.85f),
        Lerp(1.0f, Clamp(pal.primary.z * 2.4f + 0.30f, 0.25f, 1.15f), pal.showLacosteBadge ? 0.0f : 0.85f)
    };
    for (const auto& b : mesh.batches)
    {
        const Vec3* tint = nullptr;
        switch (b.humanTintChannel)
        {
            case 1: tint = pantsPrimary ? &pal.pants : &pal.primary; break;
            case 2: tint = &pal.secondary; break;
            case 3: tint = &pal.accent;    break;
            case 4: tint = &pal.skin;      break;
            case 5:
                // Show TRUE photorealistic emerald/white/navy Lacoste crocodile cotton pique texture!
                tint = (pal.showLacosteBadge && texUploaded_[TEX_LACOSTE_SUIT])
                     ? (currentLacostePreset_ == 0 ? &whiteTint : &suitTint)
                     : &pal.primary;
                break;
            default: break;
        }
        RenderBatch(b, model, tint);
    }
}

void NativeEngine::RenderAnatomicalHuman(const Mat4& rootMat, const HumanPalette& pal, const HumanPose& pose,
                                         bool shadowOnly, const Mat4* lightVP)
{
    // Pelvis sits at height pose.pelvisY (~0.90m standing) above ground y=0; forward = -Z!
    const Mat4 pelvisM = rootMat * Mat4::Translate({0.0f, pose.pelvisY, 0.0f}) * Mat4::RotateY(pose.pelvisYaw);
    RenderHumanMeshTinted(meshHumanPelvis_, pelvisM, pal, true, shadowOnly, lightVP);

    // Sculpted Left & Right Legs (smooth anatomical thighs + knees + calves + curved AirMax/TN sneakers!)
    for (int side = -1; side <= 1; side += 2)
    {
        const float hipPitch   = (side < 0) ? pose.hipLPitch   : pose.hipRPitch;
        const float kneePitch  = (side < 0) ? pose.kneeLPitch  : pose.kneeRPitch;
        const float anklePitch = (side < 0) ? pose.ankleLPitch : pose.ankleRPitch;
        const float rollOut    = side * pose.hipSpread;

        const Mat4 hipM = pelvisM
            * Mat4::Translate({side * 0.102f, -0.02f, 0.0f})
            * Mat4::RotateZ(rollOut)
            * Mat4::RotateX(hipPitch);
        RenderHumanMeshTinted(meshHumanThigh_, hipM, pal, true, shadowOnly, lightVP);

        const Mat4 kneeM = hipM
            * Mat4::Translate({0.0f, -0.40f, 0.0f})
            * Mat4::RotateX(kneePitch);
        RenderHumanMeshTinted(meshHumanCalf_, kneeM, pal, true, shadowOnly, lightVP);

        const Mat4 ankleM = kneeM
            * Mat4::Translate({0.0f, -0.39f, 0.0f})
            * Mat4::RotateX(anklePitch);
        RenderHumanMeshTinted(meshHumanSneaker_, ankleM, pal, false, shadowOnly, lightVP);
    }

    // Contoured Athletic Torso with natural breathing expansion, forward sprint lean & spine counter-twist!
    const Mat4 torsoM = pelvisM
        * Mat4::Translate({0.0f, 0.03f, 0.0f})
        * Mat4::RotateY(pose.torsoTwistY)
        * Mat4::RotateX(-pose.torsoLeanX)
        * Mat4::RotateZ(-pose.torsoRollZ);
    const Mat4 torsoBreathM = torsoM * Mat4::Scale({pose.breathScale, 1.0f, pose.breathScale});
    RenderHumanMeshTinted(meshHumanTorso_, torsoBreathM, pal, false, shadowOnly, lightVP);

    // Real crisp embroidered LACOSTE green crocodile logo patch on left chest (-Z) & bold back badge (+Z)!
    if (pal.showLacosteBadge && !shadowOnly)
    {
        batchTexQuad_.texSlot = TEX_LACOSTE_LOGO;
        batchTexQuad_.roughness = 0.58f;
        batchTexQuad_.metallic = 0.0f;
        batchTexQuad_.matKind = 7.0f;
        batchTexQuad_.emissive = {0.02f, 0.03f, 0.02f};
        // Left chest crocodile badge (visible from front!)
        RenderBatch(batchTexQuad_, torsoBreathM
            * Mat4::Translate({0.095f, 0.365f, -0.141f})
            * Mat4::RotateY(Core::kPi)
            * Mat4::Scale({0.072f, 0.072f, 1.0f}));
        // Iconic large embroidered LACOSTE back emblem (crystal-clear in 3rd-person gameplay view!)
        RenderBatch(batchTexQuad_, torsoBreathM
            * Mat4::Translate({0.0f, 0.345f, 0.134f})
            * Mat4::Scale({0.175f, 0.175f, 1.0f}));
        batchTexQuad_.matKind = 0.0f;
        batchTexQuad_.emissive = {0, 0, 0};
    }

    // Anatomical Sculpted Head (neck, oval cranium, jaw, nose, ears, eyes, eyebrows, beard & headgear!)
    const int hg = Clamp(pal.headGear, 0, 3);
    const Mat4 headM = torsoM
        * Mat4::Translate({0.0f, 0.50f, 0.0f})
        * Mat4::RotateY(pose.headYaw)
        * Mat4::RotateX(pose.headPitch);
    RenderHumanMeshTinted(meshHumanHead_[hg], headM, pal, false, shadowOnly, lightVP);

    // Left Arm (Shoulder -> Upper Arm -> Elbow -> Forearm -> Sculpted Hand)
    const Mat4 lShM = torsoM
        * Mat4::Translate({-0.232f, 0.435f, 0.0f})
        * Mat4::RotateZ(-pose.shLRoll)
        * Mat4::RotateX(pose.shLPitch);
    RenderHumanMeshTinted(meshHumanUpperArm_, lShM, pal, false, shadowOnly, lightVP);
    const Mat4 lElbM = lShM
        * Mat4::Translate({0.0f, -0.27f, 0.0f})
        * Mat4::RotateX(pose.elbLPitch);
    RenderHumanMeshTinted(meshHumanForearm_, lElbM, pal, false, shadowOnly, lightVP);
    const Mat4 lHandM = lElbM * Mat4::Translate({0.0f, -0.25f, 0.0f});
    RenderHumanMeshTinted(meshHumanHand_, lHandM, pal, false, shadowOnly, lightVP);

    // Right Arm (Shoulder -> Upper Arm -> Elbow -> Forearm -> Sculpted Hand + Props!)
    const Mat4 rShM = torsoM
        * Mat4::Translate({0.232f, 0.435f, 0.0f})
        * Mat4::RotateZ(pose.shRRoll)
        * Mat4::RotateX(pose.shRPitch);
    RenderHumanMeshTinted(meshHumanUpperArm_, rShM, pal, false, shadowOnly, lightVP);
    const Mat4 rElbM = rShM
        * Mat4::Translate({0.0f, -0.27f, 0.0f})
        * Mat4::RotateX(pose.elbRPitch);
    RenderHumanMeshTinted(meshHumanForearm_, rElbM, pal, false, shadowOnly, lightVP);
    const Mat4 rHandM = rElbM * Mat4::Translate({0.0f, -0.25f, 0.0f});
    RenderHumanMeshTinted(meshHumanHand_, rHandM, pal, false, shadowOnly, lightVP);

    // Sleek Glowing Smartphone in right hand (NPC talking on phone / checking texts / taking photo of Maqam!)
    if (pose.showPhoneR && !shadowOnly)
    {
        const Mat4 pm = pose.phoneVerticalCam
            ? (rHandM * Mat4::Translate({-0.02f, -0.05f, -0.03f}) * Mat4::RotateX(DegToRad(-82.0f)))
            : (rHandM * Mat4::Translate({-0.025f, -0.045f, -0.015f}) * Mat4::RotateY(DegToRad(72.0f)) * Mat4::RotateX(DegToRad(-12.0f)));
        RenderPbrMesh(meshHumanPhone_, pm, nullptr, false, nullptr, 1.4f + nightFactor_ * 1.8f);
    }

    // Lit cigarette (Hero or casual smoking NPC outside Cafe El Bahdja)
    if (pose.showCigaretteR && !shadowOnly)
    {
        const Vec3 cCig{0.92f, 0.90f, 0.85f};
        const Mat4 cm = rHandM * Mat4::Translate({-0.015f, -0.055f, -0.042f}) * Mat4::RotateX(DegToRad(-14.0f));
        batchUnitBox_.roughness = 0.82f;
        RenderBatch(batchUnitBox_, cm * Mat4::Scale({0.009f, 0.009f, 0.075f}), &cCig);
        batchUnitBox_.emissive = {3.6f, 0.95f, 0.08f};
        const Vec3 cEmb{1.0f, 0.30f, 0.04f};
        RenderBatch(batchUnitBox_, cm * Mat4::Translate({0, 0, -0.040f}) * Mat4::Scale({0.011f, 0.011f, 0.014f}), &cEmb);
        batchUnitBox_.emissive = {0, 0, 0};
    }

    // Hero Weapons (Okapi/Krondari ratchet knife OR 9mm pistol)
    if (pose.showKrondariR && !shadowOnly)
    {
        const auto& hs = hero_.GetState();
        const Mat4 km = rHandM * Mat4::Translate({0.0f, -0.05f, -0.055f}) *
                        Mat4::RotateX(DegToRad(-88.0f + (1.0f - hs.arsenal.krondariBladeOpen01) * 145.0f)) *
                        Mat4::Scale({1.65f, 1.65f, 1.65f});
        RenderPbrMesh(meshKrondari_, km);
    }
    else if (pose.showPistolR && !shadowOnly)
    {
        const auto& hs = hero_.GetState();
        const Mat4 pm = rHandM * Mat4::Translate({0.0f, -0.05f, -0.07f}) *
                        Mat4::RotateX(DegToRad(-90.0f)) *
                        Mat4::Scale({1.55f, 1.55f, 1.55f});
        RenderPbrMesh(meshPistol_, pm);
        if (hs.arsenal.muzzleFlashTimerS > 0.0f)
        {
            const Vec3 cFl{1.0f, 0.85f, 0.35f};
            batchUnitBox_.emissive = {9.0f, 5.8f, 1.6f};
            RenderBatch(batchUnitBox_, pm * Mat4::Translate({0, 0.022f, -0.15f}) * Mat4::Scale({0.09f, 0.09f, 0.14f}), &cFl);
            batchUnitBox_.emissive = {0, 0, 0};
        }
    }
}

void NativeEngine::RenderArticulatedHero(bool seatedOnTmax, const Mat4& seatTransform,
                                         bool shadowOnly, const Mat4* lightVP)
{
    const auto& hs = hero_.GetState();

    // v7.0.0/v8.0.0: Pick ONLY neutral upright realistic human GLBs for LAMA (ZERO robot, exact 14-bone LBS!)
    static constexpr int kHeroPresets[4] = {60, 61, 62, 71};
    int chosenSlot = kHeroPresets[heroGlbStyle_ % 4];
    if (!extGlbs_[chosenSlot].ready)
    {
        static constexpr int kNeutralHumans[10] = {60, 61, 62, 71, 63, 65, 90, 92, 66, 67};
        chosenSlot = -1;
        for (int fs : kNeutralHumans) { if (extGlbs_[fs].ready) { chosenSlot = fs; break; } }
    }
    if (chosenSlot < 0) // v20: never go invisible while the human GLB stream finishes/fails — draw procedural LAMA
    {
        HumanPalette pal{};
        pal.primary   = SrgbColorToLin(ColorRGBA::FromSRGB8(16, 46, 26));   // Lacoste deep green piqué
        pal.secondary = SrgbColorToLin(ColorRGBA::FromSRGB8(232, 236, 240));// fresh white
        pal.accent    = SrgbColorToLin(ColorRGBA::FromSRGB8(10, 18, 48));   // croc navy accent
        pal.pants     = SrgbColorToLin(ColorRGBA::FromSRGB8(10, 16, 28));   // black track bottoms
        pal.skin      = SrgbColorToLin(ColorRGBA::FromSRGB8(148, 96, 64));  // LAMA signature tan skin
        pal.headGear  = 0;
        pal.showLacosteBadge = true;
        HumanPose fb{};
        const auto& cur = heroBlender_.current;
        const float mv = Clamp(cur.move01, 0.0f, 1.0f);
        const float sp = Clamp(cur.sprint01, 0.0f, 1.0f);
        const float phw = cur.gaitPhase;
        const float kPi = Core::kPi;
        fb.torsoLeanX = 0.10f * mv + 0.24f * sp;
        fb.breathScale = 1.0f + 0.035f * std::sin(worldTimeS_ * 2.1f);
        fb.headYaw = std::sin(worldTimeS_ * 0.62f) * 0.15f;
        const float sw = 0.80f + 0.42f * sp;
        fb.hipLPitch = std::sin(phw) * sw * mv;
        fb.hipRPitch = std::sin(phw + kPi) * sw * mv;
        fb.kneeLPitch = 0.07f + std::max(0.0f, -std::sin(phw - 0.7f)) * (1.20f + 0.55f * sp) * mv;
        fb.kneeRPitch = 0.07f + std::max(0.0f,  std::sin(phw + 0.7f)) * (1.20f + 0.55f * sp) * mv;
        fb.ankleLPitch = -fb.hipLPitch * 0.55f;
        fb.ankleRPitch = -fb.hipRPitch * 0.55f;
        const float armSw = (0.60f + 0.38f * sp) * mv;
        fb.shLPitch = std::sin(phw + kPi) * armSw;
        fb.shRPitch = std::sin(phw) * armSw;
        fb.shLRoll = 0.16f; fb.shRRoll = -0.16f;
        fb.elbLPitch = 0.42f + mv * 0.30f;
        fb.elbRPitch = 0.42f + mv * 0.30f;
        const Mat4 hfm = Mat4::TransformWorld(hs.position, hs.yawRad, 0.0f, 0.0f, {1.02f, 1.02f, 1.02f});
        RenderAnatomicalHuman(hfm, pal, fb, shadowOnly, lightVP);
        return;
    }

    // v10.0.0: Upgraded Lacoste tracksuit shader (matKind = 11.00 .. 11.40) on 14-bone skeletal hero LAMA!
    // Preset 0 = iconic royal cobalt/white/black + green croc matching lobby & story intro film; 1..5 switch live!
    const float heroMatKind = 11.0f + static_cast<float>(Clamp(currentLacostePreset_, 0, 5)) * 0.08f;

    if (seatedOnTmax)
    {
        // v12.0.0: Realistic human LAMA seated cleanly on TMAX 560 OR inside car cabin with live steering hands!
        const bool inCar = IsCarIndex(activeVehicleIdx_);
        const Core::TwoWheelerSim* twoWheeler = IsTwoWheelerIndex(activeVehicleIdx_) ? ActiveTwoWheeler() : nullptr;
        const float twLean = twoWheeler ? twoWheeler->GetLeanRad() : 0.0f;
        const float twSpdKmh = twoWheeler ? twoWheeler->GetSpeedKmh() : 0.0f;
        Core::HumanPoseParams rp = heroBlender_.current;
        rp.heightM = extGlbs_[chosenSlot].skeleton.heightM;
        rp.mode = Core::HumanAnimMode::Seated;
        rp.rightArm = Core::RightArmAction::NaturalSwing;
        rp.crouch01 = inCar ? 0.85f : 0.35f; // Enables 10-and-2 steering hands (+ lowered seat inside car!)
        rp.turnBankRad = inCar ? Clamp(steerSmoothRad_ * 1.35f, -0.70f, 0.70f)
                               : Clamp(-twLean * 0.85f, -0.60f, 0.60f);
        rp.headYawRad = inCar ? Clamp(steerSmoothRad_ * 0.45f, -0.40f, 0.40f)
                              : Clamp(-twLean * 0.38f, -0.38f, 0.38f);
        rp.actionPhase = worldTimeS_;
        rp.move01 = 0.0f;
        const float tiltDeg = inCar ? 4.0f : (14.0f + Clamp(twSpdKmh / 170.0f, 0.0f, 1.0f) * 9.0f);
        const Mat4 rideM = seatTransform * Mat4::RotateX(DegToRad(tiltDeg));
        RenderExternalGlb(chosenSlot, rideM, inCar ? 0.94f : 0.98f, nullptr, heroMatKind, shadowOnly, lightVP, nullptr, -999.0f, &rp);
        return;
    }

    // 1. SEATED INSIDE GRAND WALKABLE CHAABI CAFÉ (14-bone GPU LBS seated pose sipping mint tea!)
    if (sittingInCafe_)
    {
        Core::HumanPoseParams sp = heroBlender_.current;
        sp.heightM = extGlbs_[chosenSlot].skeleton.heightM;
        sp.mode = Core::HumanAnimMode::Seated;
        sp.rightArm = Core::RightArmAction::SipTea;
        sp.actionPhase = worldTimeS_;
        const Mat4 hm = Mat4::TransformWorld(hs.position, hs.yawRad, 0.0f, 0.0f, {1.02f, 1.02f, 1.02f});
        RenderExternalGlb(chosenSlot, hm, 1.0f, nullptr, heroMatKind, shadowOnly, lightVP, nullptr, -999.0f, &sp);
        return;
    }

    // 2. OUTDOORS ON FOOT -> REAL 14-BONE GPU LBS ~20K-TRI HUMAN "LAMA" IN EXACT LACOSTE TRACKSUIT!
    //    (v13.0.0: REMOVED dark square shadow box beneath hero! Real 2-Cascade Fast-Z CSM casts crisp 3D human shadow!)
    const float rollZ = Clamp(heroSteerLean_ * 0.45f, -0.11f, 0.11f);
    Core::HumanPoseParams hp = heroBlender_.current;
    hp.heightM = extGlbs_[chosenSlot].skeleton.heightM;
    const Mat4 hm = Mat4::TransformWorld(hs.position, hs.yawRad, 0.0f, rollZ, {1.02f, 1.02f, 1.02f});
    RenderExternalGlb(chosenSlot, hm, 1.0f, nullptr, heroMatKind, shadowOnly, lightVP, nullptr, -999.0f, &hp);

    if (shadowOnly) return;

    // v8.0.0: Exact skeletal hand/mouth sockets (0.000mm floating gap on pistol, Krondari, cigarette, lighter & phone!)
    const auto sock = Core::ComputeHumanSockets14(extGlbs_[chosenSlot].skeleton, hp);
    Mat4 rhM{}, lhM{};
    for (int k = 0; k < 16; ++k) { rhM.m[k] = sock.rightHandMat.m[k]; lhM.m[k] = sock.leftHandMat.m[k]; }
    const Mat4 rightPalmW = hm * rhM;
    const Mat4 leftPalmW  = hm * lhM;

    // A) Smartphone tucked cleanly against right ear in hand when on call!
    if (heroPhoneCallOn_ && hs.arsenal.activeSlot == Core::WeaponSlot::Unarmed &&
        hs.smoking.state == Core::SmokingState::None)
    {
        const Mat4 pm = rightPalmW * Mat4::Translate({-0.025f, -0.02f, -0.01f})
                      * Mat4::RotateZ(DegToRad(-14.0f)) * Mat4::RotateY(DegToRad(84.0f));
        RenderPbrMesh(meshHumanPhone_, pm, nullptr, false, nullptr, 1.2f);
    }

    // B) 9mm Pistol anchored inside right palm (two-handed grip when aiming, recoil kickback + star muzzle flash!)
    if (hs.arsenal.activeSlot == Core::WeaponSlot::Pistol9mm)
    {
        const Mat4 gm = rightPalmW * Mat4::RotateX(-Core::kHalfPi)
                      * Mat4::Translate({0.0f, 0.048f, -0.040f + heroRecoilKick01_ * 0.028f})
                      * Mat4::RotateX(heroRecoilKick01_ * 0.16f)
                      * Mat4::Scale({1.14f, 1.14f, 1.14f});
        RenderPbrMesh(meshPistol_, gm, nullptr, false, nullptr, 1.0f);
        if (muzzleFlashT_ > 0.0f)
        {
            const float f01 = muzzleFlashT_ / 0.080f;
            const Vec3 fc{1.0f, 0.90f, 0.48f};
            const float fs = 0.21f * f01;
            const Mat4 mz = gm * Mat4::Translate({0.0f, 0.024f, -0.145f});
            batchUnitBox_.emissive = {9.5f * f01, 6.4f * f01, 2.0f * f01};
            // Dual crossed volumetric star-burst flash blades!
            RenderBatch(batchUnitBox_, mz * Mat4::RotateZ(worldTimeS_ * 42.0f) * Mat4::Scale({fs * 1.45f, fs * 0.34f, fs * 0.90f}), &fc);
            RenderBatch(batchUnitBox_, mz * Mat4::RotateZ(worldTimeS_ * 42.0f + Core::kHalfPi) * Mat4::Scale({fs * 1.45f, fs * 0.34f, fs * 0.90f}), &fc);
            RenderBatch(batchUnitBox_, mz * Mat4::Translate({0, 0, -fs * 0.55f}) * Mat4::Scale({fs * 0.46f, fs * 0.46f, fs * 1.65f}), &fc);
            batchUnitBox_.emissive = {0, 0, 0};
        }
    }
    // C) Algerian Krondari Ratchet Knife (cherry handle +Z seated cleanly in palm, 1055 steel blade -Z forward!)
    else if (hs.arsenal.activeSlot == Core::WeaponSlot::KrondariKnife)
    {
        const bool isSlash = (hs.arsenal.actionState == Core::WeaponActionState::MeleeSlashLight1 ||
                              hs.arsenal.actionState == Core::WeaponActionState::MeleeSlashLight2 ||
                              hs.arsenal.actionState == Core::WeaponActionState::MeleeThrustHeavy);
        const Mat4 km = rightPalmW * Mat4::RotateX(-Core::kHalfPi + (isSlash ? -0.18f : 0.12f))
                      * Mat4::RotateZ(isSlash ? 0.58f : 0.18f)
                      * Mat4::Translate({0.0f, 0.008f, -0.055f})
                      * Mat4::Scale({1.18f, 1.18f, 1.18f});
        RenderPbrMesh(meshKrondari_, km, nullptr, false, nullptr, isSlash ? 1.55f : 1.0f);
        if (isSlash)
        {
            const Vec3 glintC{0.92f, 0.96f, 1.0f};
            batchUnitBox_.emissive = {2.4f, 2.8f, 3.2f};
            RenderBatch(batchUnitBox_, km * Mat4::Translate({0.0f, 0.0f, -0.11f}) * Mat4::Scale({0.008f, 0.018f, 0.15f}), &glintC);
            batchUnitBox_.emissive = {0, 0, 0};
        }
    }

    // D) Realistic 3-stage Cigarette + Shrinking Paper + Glowing Ember + Ash Ring + Brass Flip Lighter + Flame!
    if (hs.smoking.state != Core::SmokingState::None)
    {
        const float rem = Clamp(hs.smoking.cigaretteRemaining, 0.05f, 1.0f);
        const float filterLen = 0.022f;
        const float paperLen  = 0.062f * rem;
        const bool atLips = (hs.smoking.state == Core::SmokingState::LightingTip ||
                             hs.smoking.state == Core::SmokingState::FlickingLighter ||
                             hs.smoking.state == Core::SmokingState::Inhaling);
        const bool lit = (hs.smoking.state == Core::SmokingState::LightingTip ||
                          hs.smoking.state == Core::SmokingState::IdleHolding ||
                          hs.smoking.state == Core::SmokingState::Inhaling ||
                          hs.smoking.state == Core::SmokingState::Exhaling);

        if (hs.smoking.state == Core::SmokingState::FlickingButt)
        {
            // Tossed glowing cigarette butt tumbling away in a small forward arc!
            const float fAge = std::fmod(worldTimeS_ * 1.6f, 1.0f);
            const Mat4 buttM = rightPalmW * Mat4::Translate({0.08f * fAge, -0.25f * fAge * fAge + 0.08f * fAge, -0.45f * fAge})
                             * Mat4::RotateX(worldTimeS_ * 18.0f) * Mat4::RotateZ(worldTimeS_ * 11.0f);
            const Vec3 cCork{0.78f, 0.48f, 0.22f};
            RenderBatch(batchUnitBox_, buttM * Mat4::Scale({0.0085f, 0.0085f, 0.026f}), &cCork);
        }
        else
        {
            const Mat4 cigBase = atLips
                ? (hm * Mat4::Translate(sock.mouthPos + Vec3{0.008f, -0.005f, -0.004f}) * Mat4::RotateY(0.14f) * Mat4::RotateX(-0.08f))
                : (rightPalmW * Mat4::Translate({0.015f, -0.028f, -0.010f}) * Mat4::RotateX(-0.55f) * Mat4::RotateY(0.24f));
            const Vec3 cCork{0.82f, 0.50f, 0.20f};
            const Vec3 cPaper{0.93f, 0.91f, 0.87f};
            const Vec3 cAsh{0.26f, 0.25f, 0.24f};
            // Cork filter
            RenderBatch(batchUnitBox_, cigBase * Mat4::Translate({0, 0, -filterLen * 0.5f}) * Mat4::Scale({0.0085f, 0.0085f, filterLen}), &cCork);
            // Shrinking white rolled paper
            RenderBatch(batchUnitBox_, cigBase * Mat4::Translate({0, 0, -(filterLen + paperLen * 0.5f)}) * Mat4::Scale({0.0082f, 0.0082f, paperLen}), &cPaper);
            // Thin grey ash band + pulsing orange-red hot ember (brightens dramatically during inhale drag!)
            if (lit)
            {
                const float glow = (hs.smoking.state == Core::SmokingState::Inhaling || hs.smoking.state == Core::SmokingState::LightingTip)
                                 ? (1.0f + 0.22f * std::sin(worldTimeS_ * 18.0f))
                                 : (0.42f + 0.12f * std::sin(worldTimeS_ * 5.0f));
                const float tipZ = -(filterLen + paperLen);
                RenderBatch(batchUnitBox_, cigBase * Mat4::Translate({0, 0, tipZ - 0.004f}) * Mat4::Scale({0.0084f, 0.0084f, 0.008f}), &cAsh);
                const Vec3 cEmb{1.0f, 0.34f, 0.06f};
                batchUnitBox_.emissive = {8.2f * glow, 2.3f * glow, 0.22f * glow};
                RenderBatch(batchUnitBox_, cigBase * Mat4::Translate({0, 0, tipZ - 0.009f}) * Mat4::Scale({0.0092f, 0.0092f, 0.007f}), &cEmb);
                batchUnitBox_.emissive = {0, 0, 0};
            }
        }

        // Authentic brushed-brass flip lighter in LEFT hand + dual-layer flickering flame right under tip!
        if (hs.smoking.state == Core::SmokingState::FlickingLighter ||
            hs.smoking.state == Core::SmokingState::LightingTip)
        {
            const Vec3 tipLocal = sock.mouthPos + Vec3{0.006f, -0.048f, -(filterLen + paperLen + 0.006f)};
            const Mat4 ltrM = hm * Mat4::Translate(tipLocal) * Mat4::RotateY(-0.25f);
            const Vec3 cBrass{0.84f, 0.66f, 0.26f};
            const Vec3 cLid{0.72f, 0.54f, 0.20f};
            RenderBatch(batchUnitBox_, ltrM * Mat4::Scale({0.024f, 0.048f, 0.013f}), &cBrass);
            RenderBatch(batchUnitBox_, ltrM * Mat4::Translate({-0.018f, 0.028f, 0.0f}) * Mat4::RotateZ(0.85f) * Mat4::Scale({0.022f, 0.016f, 0.013f}), &cLid);
            (void)leftPalmW;
            if (hs.smoking.lighterFlame01 > 0.08f)
            {
                const float flk = 0.86f + 0.28f * std::sin(worldTimeS_ * 43.0f);
                const float fh = (0.024f + 0.018f * hs.smoking.lighterFlame01) * flk;
                const float sw = std::sin(worldTimeS_ * 29.0f) * 0.004f;
                const Vec3 cOuter{1.0f, 0.56f, 0.08f};
                const Vec3 cCore{1.0f, 0.94f, 0.62f};
                batchUnitBox_.emissive = {7.5f, 3.4f, 0.4f};
                RenderBatch(batchUnitBox_, ltrM * Mat4::Translate({sw, 0.032f + fh * 0.5f, 0.0f}) * Mat4::Scale({0.012f, fh, 0.012f}), &cOuter);
                batchUnitBox_.emissive = {10.0f, 8.8f, 4.0f};
                RenderBatch(batchUnitBox_, ltrM * Mat4::Translate({sw * 0.4f, 0.029f + fh * 0.28f, 0.0f}) * Mat4::Scale({0.0065f, fh * 0.52f, 0.0065f}), &cCore);
                batchUnitBox_.emissive = {0, 0, 0};
            }
        }
    }
}

// ============================================================================
// LIVING ALGERIAN AI PEDESTRIAN BOTS (~32 REALISTIC NPCs — ZERO WALL PHASING!)
// Talking on smartphones, checking messages, chatting in pairs, drinking coffee
// outside Cafe El Bahdja, visiting mosques in respectful white qamis & chachia,
// photographing Maqam Echahid, strolling sidewalks & directing traffic at DGSN barrages!
// ============================================================================
void NativeEngine::InitAlgerianNpcs()
{
    npcs_.clear();
    npcWaypoints_.clear();

    // v19.0.0 FATAKA: 6 rich North-African skin tones (warm shaurya → deep mahogany)
    const Vec3 skinTones[6] = {
        SrgbColorToLin(ColorRGBA::FromSRGB8(228, 186, 156)),
        SrgbColorToLin(ColorRGBA::FromSRGB8(216, 172, 138)),
        SrgbColorToLin(ColorRGBA::FromSRGB8(202, 154, 118)),
        SrgbColorToLin(ColorRGBA::FromSRGB8(184, 136, 102)),
        SrgbColorToLin(ColorRGBA::FromSRGB8(166, 118, 86)),
        SrgbColorToLin(ColorRGBA::FromSRGB8(128, 90, 62))
    };
    struct Outfit { ColorRGBA pri, sec, acc, pants; bool lacoste; int hat; };
    const Outfit streetOutfits[12] = {
        { ColorRGBA::FromSRGB8(0, 122, 68),   ColorRGBA::FromSRGB8(232,236,240), ColorRGBA::FromSRGB8(12,34,74),   ColorRGBA::FromSRGB8(0, 104, 58),  true,  1 }, // Lacoste Emerald
        { ColorRGBA::FromSRGB8(18, 42, 86),   ColorRGBA::FromSRGB8(228,232,236), ColorRGBA::FromSRGB8(210,32,42),  ColorRGBA::FromSRGB8(18, 28, 48),  true,  0 }, // Lacoste Navy
        { ColorRGBA::FromSRGB8(32, 36, 44),   ColorRGBA::FromSRGB8(62, 68, 78),  ColorRGBA::FromSRGB8(230,185,32), ColorRGBA::FromSRGB8(28, 32, 38),  false, 0 }, // Algiers charcoal jacket
        { ColorRGBA::FromSRGB8(148, 36, 42),  ColorRGBA::FromSRGB8(236,236,232), ColorRGBA::FromSRGB8(24,28,34),   ColorRGBA::FromSRGB8(36, 52, 84),  false, 0 }, // Belcourt CRB red + jeans
        { ColorRGBA::FromSRGB8(18, 92, 54),   ColorRGBA::FromSRGB8(204,34,38),   ColorRGBA::FromSRGB8(238,238,238),ColorRGBA::FromSRGB8(24, 30, 38),  false, 1 }, // MCA green/red casual
        { ColorRGBA::FromSRGB8(186, 152, 114),ColorRGBA::FromSRGB8(228,220,204), ColorRGBA::FromSRGB8(84,62,42),   ColorRGBA::FromSRGB8(44, 58, 86),  false, 0 }, // Beige overshirt + denim
        { ColorRGBA::FromSRGB8(42, 84, 142),  ColorRGBA::FromSRGB8(226,232,238), ColorRGBA::FromSRGB8(20,38,72),   ColorRGBA::FromSRGB8(34, 40, 52),  true,  0 }, // Royal blue tracksuit
        { ColorRGBA::FromSRGB8(226, 224, 218),ColorRGBA::FromSRGB8(216,214,208), ColorRGBA::FromSRGB8(190,170,130),ColorRGBA::FromSRGB8(218,214,206), false, 2 }, // Respectful white qamis + chachia!
        // v19.0.0 FATAKA: +4 everyday authentic looks so Algiers crowds feel alive & varied:
        { ColorRGBA::FromSRGB8(94, 52, 78),   ColorRGBA::FromSRGB8(216,128,158), ColorRGBA::FromSRGB8(240,214,168),ColorRGBA::FromSRGB8(58, 34, 50),  false, 2 }, // Plum karakou + golden trim (women)
        { ColorRGBA::FromSRGB8(30, 74, 88),   ColorRGBA::FromSRGB8(228,232,236), ColorRGBA::FromSRGB8(222,64,48),  ColorRGBA::FromSRGB8(24, 56, 68),  false, 3 }, // Dockworker teal jacket + DGSN-blue cap
        { ColorRGBA::FromSRGB8(168, 30, 30),  ColorRGBA::FromSRGB8(240,240,240), ColorRGBA::FromSRGB8(16,16,16),   ColorRGBA::FromSRGB8(238,238,238), true,  0 }, // MCA red-white tracksuit stripes
        { ColorRGBA::FromSRGB8(52, 56, 62),   ColorRGBA::FromSRGB8(40, 44, 50),  ColorRGBA::FromSRGB8(200,186,148),ColorRGBA::FromSRGB8(34, 38, 46),  false, 0 }, // Slate suit + champagne accent
    };

    auto pushSafeNpc = [&](float x, float z, float yawDeg, NpcBehavior beh, int outfitIdx,
                           int skinIdx, float hScale, bool isPolice = false) -> int
    {
        Vec3 p{x, world_.SampleTerrainHeight(x, z), z};
        Vec3 zv{0, 0, 0};
        float imp = 0.0f;
        // Guarantee EVERY NPC spawns strictly outside ALL buildings, mosques & barriers!
        ResolveCircleBarriers(p, zv, 0.72f, imp);
        p.y = world_.SampleTerrainHeight(p.x, p.z);

        AlgerianNpc n{};
        n.pos = p;
        n.homePos = p;
        n.walkGoal = p;
        n.yawRad = DegToRad(yawDeg);
        n.targetYawRad = n.yawRad;
        n.walkSpeed = 1.25f + 0.35f * static_cast<float>(npcs_.size() % 3);
        n.behavior = beh;
        n.baseBehavior = beh;
        n.stateTimer = 4.0f + static_cast<float>(npcs_.size() % 7) * 1.9f;
        n.actionPhase = static_cast<float>(npcs_.size()) * 1.37f;
        n.heightScale = hScale;
        n.colSkin = skinTones[skinIdx % 6];

        if (isPolice)
        {
            // Authentic Algerian DGSN Blue Uniform + High-Vis Accent + Peaked Police Cap!
            n.colPrimary   = SrgbColorToLin(ColorRGBA::FromSRGB8(16, 48, 118));
            n.colSecondary = SrgbColorToLin(ColorRGBA::FromSRGB8(22, 62, 142));
            n.colAccent    = SrgbColorToLin(ColorRGBA::FromSRGB8(224, 212, 48));
            n.colPants     = SrgbColorToLin(ColorRGBA::FromSRGB8(12, 32, 78));
            n.headGear     = 3;
            n.wearLacoste  = false;
        }
        else
        {
            const auto& of = streetOutfits[outfitIdx % 12];
            n.colPrimary   = SrgbColorToLin(of.pri);
            n.colSecondary = SrgbColorToLin(of.sec);
            n.colAccent    = SrgbColorToLin(of.acc);
            n.colPants     = SrgbColorToLin(of.pants);
            n.headGear     = of.hat;
            n.wearLacoste  = of.lacoste;
        }
        const int idx = static_cast<int>(npcs_.size());
        npcs_.push_back(n);
        return idx;
    };

    // 1) Visible right around spawn on Riadh El Feth Esplanade (IMMEDIATE living Algiers atmosphere!)
    pushSafeNpc(-7.2f,  35.5f,  18.0f, NpcBehavior::TalkingOnPhone,   0, 0, 1.00f); // Lacoste guy talking on smartphone!
    pushSafeNpc( 9.5f,  34.2f, -28.0f, NpcBehavior::TakingPhotoMaqam, 5, 1, 0.97f); // Photographing Maqam Echahid!
    pushSafeNpc(-15.5f, 38.0f,  75.0f, NpcBehavior::CheckingPhone,    1, 2, 1.02f); // Texting on phone!
    pushSafeNpc( 16.5f, 36.8f, -110.f, NpcBehavior::SmokingCasual,    2, 1, 1.03f); // Casual smoke near esplanade

    // 2) Chatting Algerian neighbor pairs (facing each other animating lively Darja hand gestures!)
    {
        const struct { float x, z, ang; int a, b; } pairs[5] = {
            { -18.5f,  46.5f,  42.0f, 3, 5 }, // Esplanade west
            {  20.5f,  47.5f, -35.0f, 0, 4 }, // Esplanade east
            { -31.0f,  19.0f,  68.0f, 6, 2 }, // Near Cafe showcase board
            {  31.5f, -12.0f, 120.0f, 1, 5 }, // Mosque terrace
            { -154.0f,-220.0f, 15.0f, 7, 7 }, // Two elders outside Ketchaoua Mosque in white qamis!
        };
        for (const auto& pr : pairs)
        {
            const float a = DegToRad(pr.ang);
            const float dx = std::sin(a) * 0.76f, dz = -std::cos(a) * 0.76f;
            const int ia = pushSafeNpc(pr.x - dx, pr.z - dz, pr.ang,         NpcBehavior::ChattingPair, pr.a, pr.a & 3, 1.01f);
            const int ib = pushSafeNpc(pr.x + dx, pr.z + dz, pr.ang + 180.f, NpcBehavior::ChattingPair, pr.b, (pr.b + 1) & 3, 0.96f);
            npcs_[ia].isPairLeader = true;  npcs_[ia].pairIndex = ib;
            npcs_[ib].isPairLeader = false; npcs_[ib].pairIndex = ia;
        }
    }

    // 3) 4 Official DGSN Police Officers directing traffic smoothly at the 4 Barrage checkpoints!
    for (size_t i = 0; i < barrages_.size(); ++i)
    {
        const auto& br = barrages_[i];
        const float c = std::cos(br.yaw), s = std::sin(br.yaw);
        // Stand neatly beside the DGSN booth facing the open center lane!
        const float ox = br.pos.x + 2.85f * c - (-0.8f) * s;
        const float oz = br.pos.z + 2.85f * s + (-0.8f) * c;
        pushSafeNpc(ox, oz, RadToDeg(-br.yaw) - 90.0f, NpcBehavior::PoliceDirecting, 0, static_cast<int>(i) & 3, 1.04f, true);
    }

    // 4) Respectful Mosque Visitors in white qamis & chachia + Cafe El Bahdja regulars!
    for (const auto& bp : world_.GetBuildings())
    {
        if (npcs_.size() >= 24) break;
        const float c = std::cos(bp.yawRad), s = std::sin(bp.yawRad);
        if (bp.archetype == Core::BuildingArchetype::NeighborhoodMosque)
        {
            const float mx = bp.position.x + s * 12.2f;
            const float mz = bp.position.z + c * 12.2f;
            pushSafeNpc(mx, mz, RadToDeg(-bp.yawRad) + 180.0f, NpcBehavior::MosqueVisitor, 7, 2, 0.99f);
        }
        else if (bp.archetype == Core::BuildingArchetype::CafeElBahdjaCorner)
        {
            const float cx = bp.position.x + s * 8.4f + c * 2.1f;
            const float cz = bp.position.z + c * 8.4f - s * 2.1f;
            pushSafeNpc(cx, cz, RadToDeg(-bp.yawRad), (npcs_.size() & 1) ? NpcBehavior::CafeStanding : NpcBehavior::SmokingCasual,
                        static_cast<int>(npcs_.size()) % 7, static_cast<int>(npcs_.size()) & 3, 0.98f);
        }
    }

    // 5) 10 Active Sidewalk-Walking Algerian Pedestrians (some strolling while talking on phone / switching naturally!)
    auto addLoopWalker = [&](const std::vector<Vec2>& pts, int startPt, int outfitIdx, bool startsOnPhone)
    {
        const int base = static_cast<int>(npcWaypoints_.size());
        for (const auto& pt : pts) npcWaypoints_.push_back(pt);
        const Vec2 sp = pts[static_cast<size_t>(startPt) % pts.size()];
        const int id = pushSafeNpc(sp.x, sp.y, 0.0f,
                                   startsOnPhone ? NpcBehavior::TalkingOnPhone : NpcBehavior::WalkingSidewalk,
                                   outfitIdx, (outfitIdx + startPt) & 3, 0.95f + 0.09f * (outfitIdx % 2));
        auto& n = npcs_[id];
        n.baseBehavior  = NpcBehavior::WalkingSidewalk;
        n.waypointBase  = base;
        n.waypointCount = static_cast<int>(pts.size());
        n.waypointCur   = (startPt + 1) % n.waypointCount;
        const Vec2 gp = npcWaypoints_[base + n.waypointCur];
        n.walkGoal = {gp.x, world_.SampleTerrainHeight(gp.x, gp.y), gp.y};
        n.holdPhoneEar = startsOnPhone;
    };

    // Scenic Riadh El Feth esplanade promenade ring (clean open plaza circle R = 37m, zero walls!)
    std::vector<Vec2> esplanadeRing;
    for (int k = 0; k < 12; ++k)
    {
        const float a = k * (Core::kTwoPi / 12.0f);
        esplanadeRing.push_back({std::cos(a) * 38.0f, std::sin(a) * 38.0f});
    }
    addLoopWalker(esplanadeRing, 2,  0, true);  // Walking & talking on phone right across spawn plaza!
    addLoopWalker(esplanadeRing, 4,  3, false);
    addLoopWalker(esplanadeRing, 7,  6, false);
    addLoopWalker(esplanadeRing, 10, 5, true);

    // Front Riadh El Feth boulevard pedestrian promenade
    const std::vector<Vec2> southWalk = {{-40, 52.5f}, {-10, 52.5f}, {16, 52.5f}, {38, 52.5f}, {38, 48.0f}, {-40, 48.0f}};
    addLoopWalker(southWalk, 0, 1, false);
    addLoopWalker(southWalk, 2, 4, true);
    addLoopWalker(southWalk, 4, 2, false);

    // Jardin d'Essai palm tree promenade + Ketchaoua lower Casbah square!
    const std::vector<Vec2> hammaWalk = {{142, -118}, {142, -162}, {154, -162}, {154, -118}};
    addLoopWalker(hammaWalk, 0, 0, false);
    addLoopWalker(hammaWalk, 2, 5, true);

    const std::vector<Vec2> casbahWalk = {{-152, -214}, {-176, -214}, {-176, -226}, {-152, -226}};
    addLoopWalker(casbahWalk, 0, 7, false);

    // 6) v7.0.0: Assign ONLY realistic neutral CC0 human GLBs (ZERO robot, ZERO hijab police!)
    //    Also designate 6 autonomous street troublemakers chased by uniformed DGSN officers!
    int criminalCount = 0;
    for (size_t i = 0; i < npcs_.size(); ++i)
    {
        auto& n = npcs_[i];
        if (n.behavior == NpcBehavior::PoliceDirecting)
        {
            static constexpr int kPoliceSlots[3] = {66, 67, 93};
            n.extGlbSlot = kPoliceSlots[i % 3]; // Strictly uniformed male DGSN officers (NEVER hijab slot 64!)
            n.isArmedPolice = true;
        }
        else if (n.behavior == NpcBehavior::CafeStanding)
        {
            static constexpr int kCafeSlots[4] = {60, 61, 62, 71};
            n.extGlbSlot = kCafeSlots[i % 4];
        }
        else
        {
            static constexpr int kNeutralCivSlots[9] = {60, 61, 62, 63, 64, 65, 71, 90, 92};
            n.extGlbSlot = kNeutralCivSlots[i % 9];
            if (n.behavior == NpcBehavior::MosqueVisitor) n.behavior = NpcBehavior::WalkingSidewalk;
            // Designate 6 realistic street troublemakers (slots 61/62/71) for live DGSN police chases!
            if (criminalCount < 6 && n.behavior == NpcBehavior::WalkingSidewalk && (i % 13 == 5))
            {
                n.isCriminal = true;
                n.extGlbSlot = (criminalCount & 1) ? 62 : 71;
                n.walkSpeed = 3.25f;
                ++criminalCount;
            }
        }
    }

    // 7) REALISTIC SEATED CAFE PATRONS resting squarely ON Cafe El Bahdja chairs (14-bone GPU LBS seated!)
    for (size_t ci = 0; ci < cafeChairs_.size(); ++ci)
    {
        if (ci % 2 != 0 && ci > 5) continue;
        const auto& ch = cafeChairs_[ci];
        AlgerianNpc sn{};
        sn.pos = ch.pos;
        sn.homePos = ch.pos;
        sn.walkGoal = ch.pos;
        sn.yawRad = ch.yaw;
        sn.targetYawRad = ch.yaw;
        sn.behavior = NpcBehavior::CafeSeated;
        sn.baseBehavior = NpcBehavior::CafeSeated;
        sn.isSeated = true;
        static constexpr int kSeatCiv[4] = {60, 61, 63, 71};
        sn.extGlbSlot = kSeatCiv[ci % 4];
        sn.wearLacoste = (ci % 2 == 0);
        sn.headGear = static_cast<int>(ci % 2);
        sn.heightScale = 0.96f + 0.04f * static_cast<float>(ci % 3);
        sn.actionPhase = static_cast<float>(ci) * 1.4f;
        npcs_.push_back(sn);
    }

    // Spawn 6 dedicated patrolling Armed DGSN Officers near Maqam, DGSN HQ, Belcourt, Casbah & New Districts!
    static constexpr float kPatrolPts[6][2] = {
        { 44.0f,  26.0f}, { 22.0f,  42.0f}, {-68.0f, -24.0f},
        {-96.0f,  72.0f}, {132.0f, -92.0f}, {-168.0f, -182.0f}
    };
    for (int pi = 0; pi < 6; ++pi)
    {
        AlgerianNpc off{};
        const float ox = kPatrolPts[pi][0], oz = kPatrolPts[pi][1];
        off.pos = {ox, world_.SampleTerrainHeight(ox, oz), oz};
        off.homePos = off.pos;
        off.walkGoal = off.pos;
        off.behavior = NpcBehavior::PoliceDirecting;
        off.baseBehavior = NpcBehavior::PoliceDirecting;
        off.isArmedPolice = true;
        static constexpr int kPolS[3] = {66, 67, 93};
        off.extGlbSlot = kPolS[pi % 3];
        off.walkSpeed = 3.85f;
        off.heightScale = 1.02f;
        off.actionPhase = static_cast<float>(pi) * 1.1f;
        npcs_.push_back(off);
    }

    // 8) v13.0.0: Live Praying Worshipers (المصلون في صفوف منتظمة) inside Djamaa el Djazair, Ketchaoua & neighborhood mosques!
    if constexpr (kMosquesEnabled)
    for (size_t mi = 0; mi < mosqueZones_.size(); ++mi)
    {
        const auto& mz = mosqueZones_[mi];
        auto spawnWorshiper = [&](float lx, float lz, float phase, bool isImam)
        {
            const float wx = mz.cx + lx * mz.cosY - lz * mz.sinY;
            const float wz = mz.cz + lx * mz.sinY + lz * mz.cosY;
            AlgerianNpc pn{};
            pn.pos = {wx, mz.baseY + mz.floorOffset, wz};
            pn.homePos = pn.pos;
            pn.walkGoal = pn.pos;
            pn.yawRad = std::atan2(mz.sinY, mz.cosY); // Facing -Z Qibla onyx Mihrab!
            pn.targetYawRad = pn.yawRad;
            pn.behavior = NpcBehavior::MosquePraying;
            pn.baseBehavior = NpcBehavior::MosquePraying;
            pn.isPraying = true;
            pn.extGlbSlot = -1;
            pn.wearLacoste = false;
            pn.headGear = 2; // Traditional respectful white Algerian chachia!
            pn.heightScale = isImam ? 1.02f : (0.95f + std::fmod(std::abs(lx * 0.13f + lz * 0.07f), 0.08f));
            pn.actionPhase = phase; // Synchronized congregation Salat rows!
            pn.colPrimary   = isImam ? Vec3{0.92f, 0.90f, 0.84f}
                            : ((static_cast<int>(std::abs(lx * 3.0f)) % 2 == 0) ? Vec3{0.84f, 0.82f, 0.76f} : Vec3{0.72f, 0.74f, 0.70f});
            pn.colSecondary = {0.88f, 0.86f, 0.80f};
            pn.colAccent    = isImam ? Vec3{0.76f, 0.62f, 0.24f} : Vec3{0.62f, 0.56f, 0.44f};
            pn.colPants     = {0.80f, 0.78f, 0.72f};
            pn.colSkin      = {0.56f, 0.35f, 0.22f};
            npcs_.push_back(pn);
        };

        if (mz.isDjamaa)
        {
            // Grand Mosque of Algiers (جامع الجزائر الأعظم): 1 Imam + 3 synchronized rows of 6 worshipers = 19 praying!
            spawnWorshiper(0.0f, -15.8f, 0.0f, true);
            for (int row = 0; row < 3; ++row)
            {
                const float rz = -11.6f + row * 3.4f;
                for (int col = 0; col < 6; ++col)
                {
                    const float rx = (col - 2.5f) * 2.15f;
                    spawnWorshiper(rx, rz, 0.14f + row * 0.04f, false);
                }
            }
        }
        else if (mz.isKetchaoua)
        {
            // Historic Ketchaoua Mosque: 1 Imam + 5 worshipers in 2 aligned rows!
            spawnWorshiper(0.0f, -8.2f, 0.0f, true);
            const float ko[5][2] = {{-3.4f, -4.8f}, {0.0f, -4.8f}, {3.4f, -4.8f}, {-1.8f, -1.6f}, {1.8f, -1.6f}};
            for (int k = 0; k < 5; ++k) spawnWorshiper(ko[k][0], ko[k][1], 0.12f, false);
        }
        else if (mi < 4)
        {
            const float offsets[3][2] = {{-2.4f, -3.4f}, {0.0f, -5.2f}, {2.4f, -3.4f}};
            for (int k = 0; k < 3; ++k) spawnWorshiper(offsets[k][0], offsets[k][1], 0.12f * (k == 1 ? 0.0f : 1.0f), k == 1);
        }
    }

    // GRAND WALKABLE CHAABI CAFÉ STAFF, STAGE MUSICIAN & EXACTLY-SEATED PATRONS (ZERO clipping into tables/booths!)
    {
        const float gx = grandCafePos_.x, gy = grandCafePos_.y + 0.245f, gz = grandCafePos_.z;
        // 1. Waiter standing cleanly in open aisle between espresso bar (z=-4.85) & back sideboard (z=-6.95)
        AlgerianNpc waiter{};
        waiter.extGlbSlot = 94; // restaurant-waiter-character
        waiter.pos = waiter.homePos = waiter.walkGoal = {gx - 5.40f, gy, gz - 5.94f};
        waiter.yawRad = waiter.targetYawRad = Core::kPi; // Facing +Z toward guests
        waiter.behavior = waiter.baseBehavior = NpcBehavior::CafeStanding;
        waiter.heightScale = 1.00f;
        waiter.walkSpeed = 0.0f;
        waiter.isCafeWaiter = true;
        npcs_.push_back(waiter);

        // 2. Acoustic Chaabi Musician standing cleanly on the raised stage rug (y = floor + 0.43m, clear of mandole/derbouka!)
        AlgerianNpc mus{};
        mus.extGlbSlot = 68;
        mus.pos = mus.homePos = mus.walkGoal = {gx + 5.55f, grandCafePos_.y + 0.675f, gz - 4.75f};
        mus.yawRad = mus.targetYawRad = Core::kPi;
        mus.behavior = mus.baseBehavior = NpcBehavior::CafeStanding;
        mus.heightScale = 0.99f;
        mus.walkSpeed = 0.0f;
        mus.isStageMusician = true;
        npcs_.push_back(mus);

        // 3. 5 Patrons seated EXACTLY on actual velvet chairs (cx = tx ± 0.94, cz = tz) facing the exact marble table!
        //    (Chair at table {3.8, 0.8} left cx=+2.86 stays empty specifically for the Hero!)
        struct ExactSeat { float lx, lz, yawRad; int slot; };
        const ExactSeat seats[5] = {
            { -7.6f + 0.94f, 0.4f, -Core::kHalfPi, 62 }, // Table (-7.6, 0.4) right chair facing -X
            { -7.6f - 0.94f, 4.2f,  Core::kHalfPi, 65 }, // Table (-7.6, 4.2) left chair facing +X
            { -3.8f + 0.94f, 4.4f, -Core::kHalfPi, 90 }, // Table (-3.8, 4.4) right chair facing -X
            {  3.8f + 0.94f, 0.8f, -Core::kHalfPi, 91 }, // Table ( 3.8, 0.8) right chair facing -X (across from Hero!)
            {  7.6f - 0.94f, 4.2f,  Core::kHalfPi, 95 }, // Table ( 7.6, 4.2) left chair facing +X
        };
        for (int cp = 0; cp < 5; ++cp)
        {
            AlgerianNpc pn{};
            pn.extGlbSlot = seats[cp].slot;
            pn.pos = pn.homePos = pn.walkGoal = {gx + seats[cp].lx, gy, gz + seats[cp].lz};
            pn.yawRad = pn.targetYawRad = seats[cp].yawRad;
            pn.behavior = pn.baseBehavior = NpcBehavior::CafeSeated;
            pn.isSeated = true;
            pn.seatedExact = true;
            pn.heightScale = 0.95f + (cp % 3) * 0.03f;
            pn.actionPhase = static_cast<float>(cp) * 1.35f;
            pn.walkSpeed = 0.0f;
            npcs_.push_back(pn);
        }
    }

    // DGSN Police Officers standing neatly on open sidewalks outside DGSN HQ (zero roadblock booths, zero car overlap!)
    {
        const float polPos[][3] = {{47.5f, 22.0f, -1.6f}, {47.2f, 13.8f, -1.7f}, {-197.0f, -18.0f, 1.4f}};
        for (int op = 0; op < 3; ++op)
        {
            const float px = polPos[op][0], pz = polPos[op][1];
            if (!IsPointClearForNpc(px, pz, 0.65f, false, -1)) continue;
            AlgerianNpc po{};
            po.extGlbSlot = (op == 1) ? 93 : 64;
            po.pos = po.homePos = po.walkGoal = {px, world_.SampleTerrainHeight(px, pz) + SampleSurfaceLift(px, pz), pz};
            po.yawRad = po.targetYawRad = polPos[op][2];
            po.behavior = po.baseBehavior = NpcBehavior::PoliceDirecting;
            po.heightScale = 1.0f;
            po.prevCheckX = px; po.prevCheckZ = pz;
            npcs_.push_back(po);
        }
    }

    // POPULATE UP TO 220 REALISTIC HUMAN ALGERIAN CITIZENS ACROSS ALL 12 DISTRICTS (20 CC0 human GLBs!)
    // STRICTLY verified clear of EVERY building, mosque, café, tree, table, car & road lane!
    static constexpr int kAllHumanGlbs[20] = {
        60,61,62,63,64,65,66,67,68,69,70,71,
        88,89,90,91,92,93,94,95
    };
    const struct { float cx, cz, rad; } hubs[] = {
        {   0.0f,   56.0f, 36.0f }, // Maqam Echahid esplanade
        { -54.0f,   66.0f, 22.0f }, // Outside Grand Chaabi Café
        { -92.0f,   28.0f, 35.0f }, // El Madania boulevard
        {  95.0f,  -20.0f, 40.0f }, // Bois des Arcades
        { -65.0f, -128.0f, 42.0f }, // Belouizdad / Belcourt
        {-165.0f, -202.0f, 38.0f }, // Casbah / Place des Martyrs
        {  92.0f, -205.0f, 48.0f }, // Jardin d'Essai Hamma
        {-225.0f,   45.0f, 48.0f }, // Didouche Mourad / Place Audin
        {-315.0f, -200.0f, 52.0f }, // Bab El Oued coastal quarter
        {   0.0f,  255.0f, 56.0f }, // Hydra & El Biar heights
        { 275.0f,   25.0f, 52.0f }, // Kouba & Hussein Dey
        { 285.0f, -245.0f, 52.0f }, // Port d'Alger & Sablettes promenade
    };
    Core::DeterministicRng spawnRng(16062026ULL, 16ULL);
    int lastSlotA = -1, lastSlotB = -1;
    int attempts = 0;
    while (npcs_.size() < 220 && attempts < 14000)
    {
        const auto& hb = hubs[attempts % 12];
        ++attempts;
        const float ang = spawnRng.Range(0.0f, Core::kTwoPi);
        const float rr  = spawnRng.Range(4.0f, hb.rad);
        const float nx  = hb.cx + std::cos(ang) * rr;
        const float nz  = hb.cz + std::sin(ang) * rr;
        if (!IsPointClearForNpc(nx, nz, 0.85f, false, -1)) continue;

        const int pickedSlot = Core::PickDiverseHumanSlot(20, kAllHumanGlbs, lastSlotA, lastSlotB, spawnRng);
        lastSlotB = lastSlotA;
        lastSlotA = pickedSlot;

        AlgerianNpc c{};
        c.extGlbSlot = pickedSlot;
        c.pos = {nx, world_.SampleTerrainHeight(nx, nz) + SampleSurfaceLift(nx, nz), nz};
        c.homePos = c.pos;
        c.prevCheckX = nx;
        c.prevCheckZ = nz;
        float gx = nx, gz = nz;
        if (PickFreeSidewalkGoal(hb.cx, hb.cz, 6.0f, std::min(hb.rad, 34.0f), gx, gz, spawnRng))
        {
            c.goalX = gx; c.goalZ = gz; c.hasGoal = true;
        }
        else
        {
            c.goalX = nx; c.goalZ = nz; c.hasGoal = false;
        }
        c.walkGoal = {c.goalX, world_.SampleTerrainHeight(c.goalX, c.goalZ), c.goalZ};
        c.yawRad = c.targetYawRad = std::atan2(c.goalX - nx, -(c.goalZ - nz));
        c.walkSpeed = spawnRng.Range(1.12f, 1.88f);
        c.heightScale = spawnRng.Range(0.91f, 1.07f);
        c.bodyScaleXZ = spawnRng.Range(0.93f, 1.08f);
        c.actionPhase = spawnRng.Range(0.0f, 12.0f);
        c.gaitPhase = spawnRng.Range(0.0f, Core::kTwoPi);
        c.stateTimer = spawnRng.Range(6.0f, 16.0f);
        // Almost ALL outdoor citizens actively stroll & converse (zero frozen statue crowds!)
        const float roleU = spawnRng.Range(0.0f, 1.0f);
        if (roleU < 0.84f)
        {
            c.behavior = NpcBehavior::WalkingSidewalk;
            c.holdPhoneEar = (roleU < 0.16f); // Natural walking & talking on phone (Dzair vibe!)
        }
        else if (roleU < 0.92f)
        {
            c.behavior = NpcBehavior::TalkingOnPhone;
            c.holdPhoneEar = true;
            c.stateTimer = spawnRng.Range(3.5f, 7.0f); // Resumes walking right after call!
        }
        else
        {
            c.behavior = NpcBehavior::CheckingPhone;
            c.holdPhoneLow = true;
            c.stateTimer = spawnRng.Range(3.0f, 6.0f); // Resumes walking right after text!
        }
        c.baseBehavior = NpcBehavior::WalkingSidewalk;
        npcs_.push_back(c);
    }

    // UNIVERSAL FINAL CLEARANCE SANITIZER: guarantee 0 / 220 outdoor NPCs EVER start inside ANY building, wall, table, tree or car!
    for (size_t i = 0; i < npcs_.size(); ++i)
    {
        auto& n = npcs_[i];
        if (n.isPraying || n.seatedExact || n.isCafeWaiter || n.isStageMusician) continue;
        if (n.isSeated)
        {
            // Outdoor terrace seated patrons stay locked onto their exact chair
            n.seatedExact = true;
            continue;
        }
        if (!IsPointClearForNpc(n.pos.x, n.pos.z, 0.58f, false, static_cast<int>(i)))
        {
            float sx = n.pos.x, sz = n.pos.z;
            if (PickFreeSidewalkGoal(n.homePos.x, n.homePos.z, 4.0f, 44.0f, sx, sz, spawnRng) ||
                PickFreeSidewalkGoal(0.0f, 62.0f, 6.0f, 22.0f, sx, sz, spawnRng))
            {
                n.pos = {sx, world_.SampleTerrainHeight(sx, sz), sz};
                n.homePos = n.pos;
            }
        }
        n.prevCheckX = n.pos.x;
        n.prevCheckZ = n.pos.z;
        if (n.waypointCount == 0 && !n.hasGoal && n.behavior != NpcBehavior::PoliceDirecting)
        {
            float gx = n.pos.x, gz = n.pos.z;
            if (PickFreeSidewalkGoal(n.homePos.x, n.homePos.z, 6.0f, 28.0f, gx, gz, spawnRng))
            {
                n.goalX = gx; n.goalZ = gz; n.hasGoal = true;
                n.baseBehavior = NpcBehavior::WalkingSidewalk;
                if (n.stateTimer <= 0.0f) n.stateTimer = spawnRng.Range(4.0f, 11.0f);
            }
        }
    }
}

void NativeEngine::StepAlgerianNpcs(float dt)
{
    const Vec3 heroPos = hero_.GetState().position;
    const Vec3 vehPos  = IsTwoWheelerIndex(activeVehicleIdx_) ? ActiveTwoWheeler()->GetPosition()
                       : IsCarIndex(activeVehicleIdx_) ? cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().position
                       : heroPos;
    const float vehSpd = IsTwoWheelerIndex(activeVehicleIdx_) ? ActiveTwoWheeler()->GetSpeedMs()
                       : IsCarIndex(activeVehicleIdx_) ? cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().speedMs
                       : heroSpeedSmooth_;

    // Algiers time-of-day crowd schedule curve
    const float todHours = (timePreset_ == TimeOfDayPreset::FajrDawn) ? 6.5f
                         : (timePreset_ == TimeOfDayPreset::Midday) ? 10.0f
                         : (timePreset_ == TimeOfDayPreset::GoldenSunset) ? 17.5f : 21.5f;
    const auto sched = Core::SampleAlgiersDailySchedule(todHours);
    const auto& trAgents = traffic_.GetAgents();

    int movingCount = 0;
    Core::RvoNeighbor rvoBuf[16];

    for (size_t i = 0; i < npcs_.size(); ++i)
    {
        auto& n = npcs_[i];
        n.actionPhase += dt;
        if (n.waveTimer > 0.0f) n.waveTimer = std::max(0.0f, n.waveTimer - dt);

        // v8.0.0: Realistic lethal collapse & 28s persistent dead body on pavement -> clean respawn!
        if (n.combatState == AlgerianNpc::CombatState::Dying)
        {
            n.fall01 = std::min(1.0f, n.fall01 + dt * 2.15f);
            n.bloodPool01 = std::min(0.65f, n.bloodPool01 + dt * 0.45f);
            n.vel.x = ExpDecay(n.vel.x, 0.0f, 6.5f, dt);
            n.vel.z = ExpDecay(n.vel.z, 0.0f, 6.5f, dt);
            n.pos.x += n.vel.x * dt;
            n.pos.z += n.vel.z * dt;
            float wImp = 0.0f;
            ResolveCircleBarriers(n.pos, n.vel, 0.56f, wImp);
            n.pos.y = world_.SampleTerrainHeight(n.pos.x, n.pos.z);
            n.moveBlend01 = 0.0f;
            if (n.fall01 >= 1.0f) n.combatState = AlgerianNpc::CombatState::Dead;
            continue;
        }
        if (n.combatState == AlgerianNpc::CombatState::Dead)
        {
            n.bloodPool01 = std::min(1.0f, n.bloodPool01 + dt * 0.18f);
            n.downedTimerS -= dt;
            n.vel = {0, 0, 0};
            n.moveBlend01 = 0.0f;
            if (n.downedTimerS <= 0.0f)
            {
                // Respawn cleanly at homePos once out of combat so Algiers streets stay lively!
                n.combatState = AlgerianNpc::CombatState::Calm;
                n.hp = 100.0f;
                n.fall01 = 0.0f;
                n.duckBlend01 = 0.0f;
                n.bloodPool01 = 0.0f;
                n.cashDropped = false;
                n.pos = n.homePos;
                n.pos.y = world_.SampleTerrainHeight(n.pos.x, n.pos.z);
            }
            continue;
        }

        // Seated cafe patrons duck low under gunfire, otherwise sit sipping mint tea
        if (n.isSeated || n.seatedExact)
        {
            n.vel = {0, 0, 0};
            n.moveBlend01 = 0.0f;
            if (n.combatState == AlgerianNpc::CombatState::ProneDuck)
            {
                n.duckBlend01 = ExpDecay(n.duckBlend01, 1.0f, 8.5f, dt);
                n.panicTimerS -= dt;
                if (n.panicTimerS <= 0.0f) n.combatState = AlgerianNpc::CombatState::Calm;
            }
            else
            {
                n.duckBlend01 = ExpDecay(n.duckBlend01, 0.0f, 5.0f, dt);
            }
            continue;
        }
        if (n.isPraying || n.isCafeWaiter || n.isStageMusician)
        {
            n.vel = {0, 0, 0};
            n.moveBlend01 = 0.0f;
            continue;
        }

        // Wounded bullet-impact stagger -> then full-tilt panic flee!
        if (n.combatState == AlgerianNpc::CombatState::WoundedStagger)
        {
            n.staggerTimerS -= dt;
            n.vel.x = ExpDecay(n.vel.x, 0.0f, 7.0f, dt);
            n.vel.z = ExpDecay(n.vel.z, 0.0f, 7.0f, dt);
            n.moveBlend01 = 0.15f;
            if (n.staggerTimerS <= 0.0f)
            {
                n.combatState = AlgerianNpc::CombatState::Fleeing;
                n.panicTimerS = std::max(n.panicTimerS, 12.0f);
            }
            continue;
        }

        // ProneDuck: flat on pavement covering head with both arms while gunfire echoes!
        if (n.combatState == AlgerianNpc::CombatState::ProneDuck)
        {
            n.vel = {0, 0, 0};
            n.moveBlend01 = 0.0f;
            n.duckBlend01 = ExpDecay(n.duckBlend01, 1.0f, 9.0f, dt);
            n.panicTimerS -= dt;
            if (n.panicTimerS <= 0.0f && gunshotAlertTimerS_ <= 0.05f)
            {
                n.combatState = AlgerianNpc::CombatState::Calm;
                n.behavior = NpcBehavior::WalkingSidewalk;
            }
            continue;
        }
        n.duckBlend01 = ExpDecay(n.duckBlend01, 0.0f, 6.0f, dt);

        const float dHero = LengthXZ(n.pos - heroPos);
        const bool isPolice = (n.isArmedPolice || n.behavior == NpcBehavior::PoliceDirecting || n.baseBehavior == NpcBehavior::PoliceDirecting);

        // Full-tilt panic sprint away from gunshot origin (with smooth ORCA + solid building wall avoidance!)
        if (!isPolice && n.combatState == AlgerianNpc::CombatState::Fleeing)
        {
            n.panicTimerS -= dt;
            float fx = n.pos.x - n.threatX;
            float fz = n.pos.z - n.threatZ;
            const float fLen = std::hypot(fx, fz);
            if (fLen < 0.1f) { fx = std::sin(static_cast<float>(i) * 1.7f); fz = -std::cos(static_cast<float>(i) * 1.7f); }
            else { fx /= fLen; fz /= fLen; }
            const float fleeSpd = 4.55f * aiNpcPaceScale_;
            Vec2 prefVel{fx * fleeSpd, fz * fleeSpd};
            if (dHero < 140.0f)
            {
                size_t nbCount = 0;
                for (const auto& ag : trAgents)
                {
                    if (nbCount >= 12) break;
                    const float vx = ag.position.x - n.pos.x, vz = ag.position.z - n.pos.z;
                    if (vx * vx + vz * vz < 12.0f * 12.0f)
                        rvoBuf[nbCount++] = {{ag.position.x, ag.position.z}, {std::sin(ag.yawRad) * ag.speedMs, -std::cos(ag.yawRad) * ag.speedMs}, 2.1f, true};
                }
                if (nbCount > 0)
                    prefVel = Core::ComputeRvoSafeVelocity({n.pos.x, n.pos.z}, {n.vel.x, n.vel.z}, prefVel, 0.48f, fleeSpd, rvoBuf, nbCount, 1.4f);
            }
            n.vel.x = ExpDecay(n.vel.x, prefVel.x, 7.5f, dt);
            n.vel.z = ExpDecay(n.vel.z, prefVel.y, 7.5f, dt);
            n.targetYawRad = std::atan2(n.vel.x, -n.vel.z);
            n.yawRad += WrapAngleDiff(n.targetYawRad, n.yawRad) * std::min(1.0f, dt * 10.0f);
            const float fleeStartX = n.pos.x, fleeStartZ = n.pos.z;
            n.pos.x += n.vel.x * dt;
            n.pos.z += n.vel.z * dt;
            float wImp = 0.0f;
            if (ResolveCircleBarriers(n.pos, n.vel, 0.56f, wImp))
            {
                // Deflect flee angle cleanly around wall corners instead of stalling!
                const float side = (i % 2 == 0) ? 1.0f : -1.0f;
                const float tx = -n.threatZ * 0.0f + (-fz) * side * 12.0f;
                const float tz = (fx) * side * 12.0f;
                n.threatX = n.pos.x - tx;
                n.threatZ = n.pos.z - tz;
            }
            n.pos.y = world_.SampleTerrainHeight(n.pos.x, n.pos.z);
            AdvanceNpcGait(n, std::hypot(n.pos.x - fleeStartX, n.pos.z - fleeStartZ), dt);
            ++movingCount;
            if (n.panicTimerS <= 0.0f && dHero > 34.0f)
            {
                n.combatState = AlgerianNpc::CombatState::Calm;
                n.behavior = NpcBehavior::WalkingSidewalk;
                n.stateTimer = fxRng_.Range(6.0f, 14.0f);
            }
            continue;
        }

        // 1. Dodge approaching fast vehicle (or trigger panic if close to ongoing gunfire!)
        const Vec3 toNpc{n.pos.x - vehPos.x, 0.0f, n.pos.z - vehPos.z};
        const float dVeh = LengthXZ(toNpc);
        if (!isPolice && ((dVeh < 6.4f && vehSpd > 3.2f) || (gunshotAlertTimerS_ > 0.1f && dHero < 42.0f)))
        {
            if (gunshotAlertTimerS_ > 0.1f && dHero < 42.0f)
            {
                n.threatX = heroPos.x; n.threatZ = heroPos.z;
                n.combatState = (((i * 2654435761u) % 100u) < 38u)
                              ? AlgerianNpc::CombatState::ProneDuck
                              : AlgerianNpc::CombatState::Fleeing;
                n.panicTimerS = RandRange(fxRng_, 9.0f, 15.0f);
                n.holdPhoneEar = false; n.holdPhoneLow = false; n.holdPhoneCam = false;
                continue;
            }
            const float dx = n.pos.x - vehPos.x, dz = n.pos.z - vehPos.z;
            const float inv = 1.0f / std::max(std::hypot(dx, dz), 0.08f);
            n.vel.x = ExpDecay(n.vel.x, dx * inv * 3.15f, 8.0f, dt);
            n.vel.z = ExpDecay(n.vel.z, dz * inv * 3.15f, 8.0f, dt);
            n.targetYawRad = std::atan2(n.vel.x, -n.vel.z);
            n.behavior = NpcBehavior::ReactiveDodge;
            n.stateTimer = 1.35f;
            n.holdPhoneEar = false; n.holdPhoneLow = false; n.holdPhoneCam = false;
        }
        else if (n.behavior == NpcBehavior::ReactiveDodge)
        {
            n.stateTimer -= dt;
            n.vel.x = ExpDecay(n.vel.x, 0.0f, 5.0f, dt);
            n.vel.z = ExpDecay(n.vel.z, 0.0f, 5.0f, dt);
            if (n.stateTimer <= 0.0f)
            {
                n.behavior = NpcBehavior::WalkingSidewalk;
                n.stateTimer = fxRng_.Range(6.0f, 14.0f);
            }
        }
        else if (isPolice)
        {
            n.vel = {0, 0, 0};
            if (dHero < 8.0f) n.targetYawRad = std::atan2(heroPos.x - n.pos.x, -(heroPos.z - n.pos.z));
        }
        else
        {
            // v18.0.0: Lifelike everyday Algerian pedestrian AI (admiring BMW M4/supercars, window-shopping, curb glances, chatting!)
            n.stateTimer -= dt;
            if (n.stateTimer <= 0.0f)
            {
                // Check if close to hero's parked BMW M4 G82 or showcase supercar -> naturally pause & admire/photograph!
                int nearShowCar = -1;
                float bestCarD2 = 10.5f * 10.5f;
                for (size_t ci = 0; ci < cars_.size(); ++ci)
                {
                    if (carHidden_[ci] || carUltraId_[ci] < 0) continue;
                    const Vec3& cp = cars_[ci].GetState().position;
                    const float cd2 = (cp.x - n.pos.x) * (cp.x - n.pos.x) + (cp.z - n.pos.z) * (cp.z - n.pos.z);
                    if (cd2 < bestCarD2 && cd2 > 2.4f * 2.4f) { bestCarD2 = cd2; nearShowCar = static_cast<int>(ci); }
                }
                const float rPick = fxRng_.NextFloat01();
                if (nearShowCar >= 0 && rPick < 0.28f)
                {
                    const Vec3& cp = cars_[static_cast<size_t>(nearShowCar)].GetState().position;
                    n.behavior = NpcBehavior::AdmiringCar;
                    n.targetYawRad = std::atan2(cp.x - n.pos.x, -(cp.z - n.pos.z));
                    n.holdPhoneEar = false;
                    n.holdPhoneLow = false;
                    n.holdPhoneCam = (fxRng_.NextFloat01() < 0.55f); // Half snap a photo of the M4!
                    n.stateTimer = fxRng_.Range(3.2f, 7.2f);
                }
                else if (rPick < 0.09f)
                {
                    n.behavior = NpcBehavior::WindowShopping;
                    n.holdPhoneEar = false; n.holdPhoneLow = false; n.holdPhoneCam = false;
                    n.targetYawRad = n.yawRad + ((fxRng_.NextFloat01() < 0.5f) ? 1.45f : -1.45f);
                    n.stateTimer = fxRng_.Range(2.4f, 5.2f);
                }
                else if (rPick < 0.15f)
                {
                    n.behavior = NpcBehavior::CrosswalkLook;
                    n.holdPhoneEar = false; n.holdPhoneLow = false; n.holdPhoneCam = false;
                    n.stateTimer = fxRng_.Range(1.4f, 2.8f);
                }
                else
                {
                    const auto nextB = Core::ChooseUtilityBehavior(fxRng_, sched, dHero, false, false, false);
                    if (nextB == Core::PedBehavior::PhoneCall)
                    {
                        n.behavior = (fxRng_.NextFloat01() < 0.58f) ? NpcBehavior::WalkingSidewalk : NpcBehavior::TalkingOnPhone;
                        n.holdPhoneEar = true; n.holdPhoneLow = false; n.holdPhoneCam = false;
                        n.stateTimer = fxRng_.Range(3.8f, 9.0f);
                    }
                    else if (nextB == Core::PedBehavior::CheckPhone)
                    {
                        n.behavior = NpcBehavior::CheckingPhone;
                        n.holdPhoneEar = false; n.holdPhoneLow = true; n.holdPhoneCam = false;
                        n.stateTimer = fxRng_.Range(2.5f, 5.5f);
                    }
                    else if (nextB == Core::PedBehavior::Chat)
                    {
                        // Face nearest sidewalk neighbor within 4.5m if available for genuine face-to-face Algiers chat!
                        float bestNbD2 = 4.6f * 4.6f;
                        for (size_t j = 0; j < npcs_.size(); ++j)
                        {
                            if (j == i) continue;
                            const float pd2 = (npcs_[j].pos.x - n.pos.x) * (npcs_[j].pos.x - n.pos.x) +
                                              (npcs_[j].pos.z - n.pos.z) * (npcs_[j].pos.z - n.pos.z);
                            if (pd2 < bestNbD2 && pd2 > 0.65f * 0.65f)
                            {
                                bestNbD2 = pd2;
                                n.targetYawRad = std::atan2(npcs_[j].pos.x - n.pos.x, -(npcs_[j].pos.z - n.pos.z));
                            }
                        }
                        n.behavior = NpcBehavior::ChattingPair;
                        n.holdPhoneEar = false; n.holdPhoneLow = false; n.holdPhoneCam = false;
                        n.stateTimer = fxRng_.Range(2.8f, 6.0f);
                    }
                    else
                    {
                        n.behavior = NpcBehavior::WalkingSidewalk;
                        n.holdPhoneEar = false; n.holdPhoneLow = false; n.holdPhoneCam = false;
                        n.stateTimer = fxRng_.Range(9.0f, 19.5f);
                    }
                }
            }
            // Subtle realistic left-right curb glance while in CrosswalkLook
            if (n.behavior == NpcBehavior::CrosswalkLook)
            {
                n.targetYawRad += std::sin(worldTimeS_ * 2.6f + static_cast<float>(i) * 1.13f) * 0.95f * dt;
            }
            // Natural attentive glance toward hero walking past close-up
            else if (n.behavior == NpcBehavior::WindowShopping && dHero < 4.5f)
            {
                n.targetYawRad = std::atan2(heroPos.x - n.pos.x, -(heroPos.z - n.pos.z));
            }

            if (n.behavior == NpcBehavior::WalkingSidewalk && n.waveTimer <= 0.0f)
            {
                // Resolve current goal (fixed loop waypoint OR autonomous sidewalk hub goal!)
                float targetX = n.goalX, targetZ = n.goalZ;
                if (n.waypointCount > 0)
                {
                    const Vec2 gp = npcWaypoints_[n.waypointBase + n.waypointCur];
                    targetX = gp.x; targetZ = gp.y;
                    if (std::hypot(targetX - n.pos.x, targetZ - n.pos.z) < 1.8f)
                    {
                        n.waypointCur = (n.waypointCur + 1) % n.waypointCount;
                    }
                }
                else
                {
                    if (!n.hasGoal || std::hypot(targetX - n.pos.x, targetZ - n.pos.z) < 1.9f)
                    {
                        if (PickFreeSidewalkGoal(n.homePos.x, n.homePos.z, 8.0f, 34.0f, n.goalX, n.goalZ, fxRng_))
                        {
                            n.hasGoal = true;
                            targetX = n.goalX; targetZ = n.goalZ;
                        }
                    }
                }

                float dx = targetX - n.pos.x;
                float dz = targetZ - n.pos.z;
                const float gd = std::hypot(dx, dz);
                if (gd > 0.25f)
                {
                    dx /= gd; dz /= gd;

                    // 3-ray predictive whisker steering (center, +38 deg, -38 deg at 2.3m) avoids walls, trees & roads BEFORE impact!
                    auto isBlockedAhead = [&](float rx, float rz) -> bool {
                        const float fx = n.pos.x + rx * 2.3f;
                        const float fz = n.pos.z + rz * 2.3f;
                        if (std::hypot(fx, fz) < 42.2f) return true;
                        if (IsPointInsideAnyMosque(fx, fz, 0.8f) || IsPointInsideGrandCafe(fx, fz, 0.8f)) return true;
                        if (IsPointOnRoadAsphalt(fx, fz, 0.35f)) return true;
                        Vec3 tp{fx, n.pos.y, fz}, zv{0, 0, 0}; float imp = 0.0f;
                        return ResolveCircleBarriers(tp, zv, 0.65f, imp);
                    };

                    if (isBlockedAhead(dx, dz))
                    {
                        const float ca = std::cos(0.68f), sa = std::sin(0.68f);
                        const float lx = dx * ca - dz * sa, lz = dx * sa + dz * ca;
                        const float rx = dx * ca + dz * sa, rz = -dx * sa + dz * ca;
                        const bool lFree = !isBlockedAhead(lx, lz);
                        const bool rFree = !isBlockedAhead(rx, rz);
                        if (rFree) { dx = rx; dz = rz; }
                        else if (lFree) { dx = lx; dz = lz; }
                        else
                        {
                            // Turn smoothly away & pick fresh open sidewalk destination
                            const float tx = -dz, tz = dx;
                            dx = tx; dz = tz;
                            if (n.waypointCount == 0) n.hasGoal = false;
                        }
                    }

                    const float baseSpd = n.walkSpeed * sched.walkSpeedMult * aiNpcPaceScale_
                                        * (n.holdPhoneEar ? 0.84f : 1.0f);
                    Vec2 prefVel{dx * baseSpd, dz * baseSpd};

                    // Full ORCA/RVO reciprocal collision avoidance against nearby pedestrians & vehicles!
                    if (dHero < 165.0f)
                    {
                        size_t nbCount = 0;
                        // Nearby AI traffic vehicles
                        for (const auto& ag : trAgents)
                        {
                            if (nbCount >= 16) break;
                            const float vx = ag.position.x - n.pos.x, vz = ag.position.z - n.pos.z;
                            if (vx * vx + vz * vz < 14.0f * 14.0f)
                            {
                                rvoBuf[nbCount++] = {
                                    {ag.position.x, ag.position.z},
                                    {std::sin(ag.yawRad) * ag.speedMs, -std::cos(ag.yawRad) * ag.speedMs},
                                    2.15f, true
                                };
                            }
                        }
                        // Nearby player/hero
                        if (nbCount < 16 && dHero < 9.0f)
                        {
                            rvoBuf[nbCount++] = {
                                {vehPos.x, vehPos.z},
                                {0.0f, 0.0f},
                                (activeVehicleIdx_ == -1) ? 0.55f : 2.0f,
                                (activeVehicleIdx_ != -1)
                            };
                        }
                        // Nearby pedestrians (bounded neighborhood scan)
                        for (size_t j = 0; j < npcs_.size() && nbCount < 16; ++j)
                        {
                            if (j == i) continue;
                            const float px = npcs_[j].pos.x - n.pos.x;
                            const float pz = npcs_[j].pos.z - n.pos.z;
                            if (px * px + pz * pz < 4.5f * 4.5f)
                            {
                                rvoBuf[nbCount++] = {{npcs_[j].pos.x, npcs_[j].pos.z}, {npcs_[j].vel.x, npcs_[j].vel.z}, 0.48f, false};
                            }
                        }
                        if (nbCount > 0)
                        {
                            prefVel = Core::ComputeRvoSafeVelocity(
                                {n.pos.x, n.pos.z}, {n.vel.x, n.vel.z}, prefVel,
                                0.48f, baseSpd, rvoBuf, nbCount, 1.8f);
                        }
                    }

                    n.vel.x = ExpDecay(n.vel.x, prefVel.x, 6.2f, dt);
                    n.vel.z = ExpDecay(n.vel.z, prefVel.y, 6.2f, dt);
                    if (LengthXZ(n.vel) > 0.14f)
                    {
                        n.targetYawRad = std::atan2(n.vel.x, -n.vel.z);
                    }
                }
                else
                {
                    n.vel.x = ExpDecay(n.vel.x, 0.0f, 7.0f, dt);
                    n.vel.z = ExpDecay(n.vel.z, 0.0f, 7.0f, dt);
                }
            }
            else
            {
                n.vel.x = ExpDecay(n.vel.x, 0.0f, 8.0f, dt);
                n.vel.z = ExpDecay(n.vel.z, 0.0f, 8.0f, dt);
            }
        }

        // Integrate position + HARD OBB wall/building/table/tree separation + vehicle exclusion (ZERO clipping!)
        const float oldX = n.pos.x, oldZ = n.pos.z;
        n.pos.x += n.vel.x * dt;
        n.pos.z += n.vel.z * dt;

        // Keep strictly outside Maqam raised deck, mosques, and Grand Café walls
        const float rMaq = std::hypot(n.pos.x, n.pos.z);
        if (rMaq < 42.0f && rMaq > 1e-4f)
        {
            n.pos.x = (n.pos.x / rMaq) * 42.2f;
            n.pos.z = (n.pos.z / rMaq) * 42.2f;
        }
        float wallImp = 0.0f;
        if (ResolveCircleBarriers(n.pos, n.vel, 0.56f, wallImp))
        {
            if (n.waypointCount > 0) n.waypointCur = (n.waypointCur + 1) % n.waypointCount;
            else n.hasGoal = false;
        }
        auto avoidCircle = [&](const Vec3& cp, float minR)
        {
            const float dx = n.pos.x - cp.x, dz = n.pos.z - cp.z;
            const float d2 = dx * dx + dz * dz;
            if (d2 < minR * minR && d2 > 1e-5f)
            {
                const float d = std::sqrt(d2);
                const float push = (minR - d) + 0.02f;
                n.pos.x += (dx / d) * push;
                n.pos.z += (dz / d) * push;
            }
        };
        for (const auto& bike : bikes_) avoidCircle(bike.GetState().position, 1.20f);
        avoidCircle(tmax_.GetState().position, 1.40f);
        for (const auto& c : cars_) avoidCircle(c.GetState().position, 2.25f);
        for (const auto& pc : parkedCruisers_) avoidCircle(pc.pos, 2.35f);
        if (activeVehicleIdx_ == -1 && dHero < 2.2f) avoidCircle(heroPos, 0.90f);

        // Keep out of Mediterranean Sea
        if (n.pos.z < -330.0f) { n.pos.z = -329.0f; n.hasGoal = false; }

        // Automatic stuck detector: if a walking bot moves < 0.28m over 1.6s, cleanly assign a new free goal!
        const float stepMoved = std::hypot(n.pos.x - oldX, n.pos.z - oldZ);
        n.totalDistMovedM += stepMoved;
        if (n.behavior == NpcBehavior::WalkingSidewalk)
        {
            n.stuckTimerS += dt;
            if (n.stuckTimerS >= 1.6f)
            {
                const float prog = std::hypot(n.pos.x - n.prevCheckX, n.pos.z - n.prevCheckZ);
                if (prog < 0.28f)
                {
                    if (n.waypointCount > 0) n.waypointCur = (n.waypointCur + 1) % n.waypointCount;
                    else n.hasGoal = false;
                }
                n.prevCheckX = n.pos.x;
                n.prevCheckZ = n.pos.z;
                n.stuckTimerS = 0.0f;
            }
        }

        // v17.0.0: Silky vertical floor glide (sidewalks +25.5cm, asphalt +14.5cm) — zero abrupt curb pop or sunk feet!
        {
            bool npcInMosque = false;
            const float targetNpcY = SampleWalkableFloorY(n.pos.x, n.pos.z, npcInMosque);
            n.pos.y = (std::abs(n.pos.y - targetNpcY) > 1.8f)
                    ? targetNpcY
                    : ExpDecay(n.pos.y, targetNpcY, 18.0f, dt);
        }

        // v17.0.0: Exact frame-rate-independent exponential heading & locked ground-synced stride (zero foot slip or jerk!)
        const float yawAlpha = 1.0f - std::exp(-8.8f * dt);
        n.yawRad += WrapAngleDiff(n.targetYawRad, n.yawRad) * yawAlpha;
        const float spdNow = stepMoved / std::max(dt, 0.004f);
        const bool isMoving = (spdNow > 0.14f);
        if (isMoving) ++movingCount;
        AdvanceNpcGait(n, stepMoved, dt);

        // Responsive face/eye direction: nearby pedestrians glance toward the player, then return to
        // an independent idle scan. The exponential spring prevents abrupt head snaps at 60 FPS.
        const Vec3 toHero = heroPos - n.pos;
        const float lookDist = LengthXZ(toHero);
        const float attention = 1.0f - Smoothstep(3.0f, 18.0f, lookDist);
        const float heroYaw = std::atan2(toHero.x, -toHero.z);
        const float idleLook = std::sin(n.actionPhase * 0.57f + static_cast<float>(i) * 1.13f) * 0.10f;
        const float targetHeadYaw = Clamp(WrapAngleDiff(heroYaw, n.yawRad), -0.68f, 0.68f) * attention
                                 + idleLook * (1.0f - attention);
        const float targetHeadPitch = Clamp(std::atan2(heroPos.y + 1.42f - (n.pos.y + n.heightScale * 1.54f),
                                                       std::max(1.0f, lookDist)), -0.20f, 0.20f) * attention;
        n.headLookYawRad = ExpDecay(n.headLookYawRad, targetHeadYaw, 4.8f, dt);
        n.headLookPitchRad = ExpDecay(n.headLookPitchRad, targetHeadPitch, 4.2f, dt);

        const bool hasArmAct = (n.waveTimer > 0.0f) || n.holdPhoneEar || n.holdPhoneLow || n.holdPhoneCam ||
                               isPolice || (n.behavior == NpcBehavior::SmokingCasual);
        n.armBlend01 = ExpDecay(n.armBlend01, hasArmAct ? 1.0f : 0.0f, 7.5f, dt);
    }
    activeMovingBots_ = movingCount;
}

void NativeEngine::RenderAlgerianNpcs(bool shadowOnly, const Mat4* lightVP)
{
    const Vec3 pPos = hero_.GetState().position;
    const float maxDist = shadowOnly ? 36.0f : std::min(drawDistanceM_ * 0.56f, 118.0f);
    const float maxDistSq = maxDist * maxDist;
    const size_t drawLim = std::min<size_t>(npcs_.size(), static_cast<size_t>(shadowOnly ? std::min(maxNpcDraw_, 10) : maxNpcDraw_));

    // Zero-allocation reusable candidate cache (prevents per-frame heap churn!)
    npcVisCache_.clear();
    for (size_t i = 0; i < npcs_.size(); ++i)
    {
        const auto& n = npcs_[i];
        const bool isBody = (n.combatState == AlgerianNpc::CombatState::Dying ||
                             n.combatState == AlgerianNpc::CombatState::Dead);
        if (n.isPraying || (n.downedTimerS > 0.0f && !isBody)) continue;
        const float dx = n.pos.x - pPos.x;
        const float dz = n.pos.z - pPos.z;
        const float d2 = dx * dx + dz * dz;
        if (d2 > maxDistSq) continue;
        if (!shadowOnly && !IsSphereVisible(n.pos + Vec3{0, 0.9f, 0}, 1.3f, maxDist)) continue;
        npcVisCache_.push_back({i, d2});
    }
    if (npcVisCache_.size() > drawLim)
    {
        std::partial_sort(npcVisCache_.begin(), npcVisCache_.begin() + static_cast<std::ptrdiff_t>(drawLim), npcVisCache_.end(),
                          [](const NpcVisCand& a, const NpcVisCand& b) { return a.d2 < b.d2; });
        npcVisCache_.resize(drawLim);
    }

    // Find ANY ready neutral upright CC0 human GLB. v20: if NONE is ready (asset pipeline failed /
    // mid-stream), NEVER go silent — fall back to the procedural smooth-shaded anatomical humans with
    // the full 6-tone realistic skin palette baked into each NPC (سود / بيض / سمر).
    int anyHumanGlb = -1;
    static constexpr int kNeutralHumanPool[12] = {60, 61, 62, 63, 71, 65, 90, 92, 66, 67, 93, 64};
    for (int hs : kNeutralHumanPool) { if (extGlbs_[hs].ready) { anyHumanGlb = hs; break; } }
    const bool useProceduralHumans = (anyHumanGlb < 0);
    if (useProceduralHumans)
    {
        static int s_loggedNoGlbHumans = 0;
        if (s_loggedNoGlbHumans++ == 0)
            LOGI("RenderAlgerianNpcs: no external human GLB ready — drawing procedural anatomical fallback humans (visible, skinned palette).");
    }

    int anyPoliceGlb = -1;
    static constexpr int kPolPool[3] = {66, 67, 93};
    for (int ps : kPolPool) { if (extGlbs_[ps].ready) { anyPoliceGlb = ps; break; } }

    for (const auto& c : npcVisCache_)
    {
        const auto& n = npcs_[c.idx];
        if (useProceduralHumans)
        {
            // Guaranteed-visible varied-skin fallback (6 realistic Algerian skin tones + full outfit palette)
            HumanPalette pal{};
            pal.primary = n.colPrimary; pal.secondary = n.colSecondary; pal.accent = n.colAccent;
            pal.pants = n.colPants; pal.skin = n.colSkin;
            pal.headGear = n.headGear; pal.showLacosteBadge = n.wearLacoste;
            HumanPose fb{};
            if (n.combatState == AlgerianNpc::CombatState::Dying ||
                n.combatState == AlgerianNpc::CombatState::Dead)
            {
                fb.pelvisY = 0.90f - Clamp(n.fall01, 0.0f, 1.0f) * 0.68f;
                fb.torsoLeanX = Clamp(n.fall01, 0.0f, 1.0f) * 1.42f * ((n.fallDirSign >= 0.0f) ? 1.0f : -0.40f);
                fb.hipLPitch = n.fall01 * 0.85f; fb.hipRPitch = n.fall01 * 0.70f;
                fb.kneeLPitch = n.fall01 * 0.90f; fb.kneeRPitch = n.fall01 * 0.75f;
                fb.shLPitch = -n.fall01 * 1.05f; fb.shRPitch = -n.fall01 * 0.95f;
                fb.elbLPitch = 0.50f; fb.elbRPitch = 0.48f;
                if (!shadowOnly && n.bloodPool01 > 0.05f && c.d2 < 46.0f * 46.0f)
                {
                    const float pr = 0.22f + 0.56f * n.bloodPool01;
                    const Vec3 poolC{0.20f, 0.014f, 0.014f};
                    const Vec3 poolP = n.pos + Vec3{std::sin(n.yawRad) * (-0.30f * n.fallDirSign), 0.022f,
                                                    std::cos(n.yawRad) * ( 0.30f * n.fallDirSign)};
                    RenderBatch(batchUnitBox_, Mat4::TransformWorld(poolP, n.yawRad, 0, 0, {pr, 0.008f, pr * 1.18f}), &poolC);
                }
            }
            else if (n.isSeated || n.seatedExact)
            {
                fb.pelvisY = 0.55f;
                fb.hipLPitch = -1.45f; fb.hipRPitch = -1.45f;
                fb.kneeLPitch =  1.55f; fb.kneeRPitch =  1.55f;
                fb.shLPitch = 0.30f; fb.shRPitch = 0.55f; fb.elbRPitch = 1.05f;
                fb.breathScale = 1.0f + 0.04f * std::sin(n.actionPhase * 2.0f);
            }
            else if (n.isPraying)
            {
                const float rakah = std::sin(n.actionPhase * 1.35f);
                const float bow = Clamp(0.5f + rakah * 0.5f, 0.0f, 1.0f);
                fb.pelvisY = 0.78f - bow * 0.30f;
                fb.torsoLeanX = 0.45f + bow * 0.72f;
                fb.hipLPitch = 0.35f + bow * 0.55f; fb.hipRPitch = fb.hipLPitch;
                fb.kneeLPitch = 0.30f + bow * 0.50f; fb.kneeRPitch = fb.kneeLPitch;
                fb.shLPitch = -0.25f; fb.shRPitch = -0.25f;
                fb.elbLPitch = 0.25f; fb.elbRPitch = 0.25f;
            }
            else if (n.combatState == AlgerianNpc::CombatState::ProneDuck)
            {
                fb.pelvisY = 0.34f; fb.torsoLeanX = 0.92f;
                fb.hipLPitch = 1.05f; fb.hipRPitch = 1.05f;
                fb.kneeLPitch = 1.22f; fb.kneeRPitch = 1.22f;
                fb.shLPitch = -1.65f; fb.shRPitch = -1.65f;
                fb.elbLPitch = 1.85f; fb.elbRPitch = 1.85f;
            }
            else
            {
                const float mv = Clamp(n.moveBlend01, 0.0f, 1.0f);
                const float sp = Clamp(n.sprintBlend01, 0.0f, 1.0f);
                const float sw = 0.80f + 0.40f * sp;
                const float phw = n.gaitPhase;
                const float kPi = Core::kPi;
                fb.torsoLeanX = 0.10f * mv + 0.24f * sp;
                fb.breathScale = 1.0f + 0.035f * std::sin(n.actionPhase * 2.25f);
                fb.headYaw = n.headLookYawRad;
                fb.headPitch = n.headLookPitchRad;
                fb.hipLPitch = std::sin(phw) * sw * mv;
                fb.hipRPitch = std::sin(phw + kPi) * sw * mv;
                fb.kneeLPitch = 0.07f + std::max(0.0f, -std::sin(phw - 0.7f)) * (1.18f + 0.55f * sp) * mv;
                fb.kneeRPitch = 0.07f + std::max(0.0f,  std::sin(phw + 0.7f)) * (1.18f + 0.55f * sp) * mv;
                fb.ankleLPitch = -fb.hipLPitch * 0.55f;
                fb.ankleRPitch = -fb.hipRPitch * 0.55f;
                const float armSw = (0.58f + 0.36f * sp) * mv;
                fb.shLPitch = std::sin(phw + kPi) * armSw;
                fb.shRPitch = std::sin(phw) * armSw;
                fb.shLRoll = 0.16f; fb.shRRoll = -0.16f;
                fb.elbLPitch = 0.40f + mv * 0.30f;
                fb.elbRPitch = 0.40f + mv * 0.30f;
                if (n.waveTimer > 0.0f || n.holdPhoneEar)
                {
                    fb.shRPitch = -2.15f; // hand up (wave greet / phone to ear)
                    fb.elbRPitch = 1.85f;
                }
            }
            const Mat4 prHm = Mat4::TransformWorld(
                n.pos, n.yawRad, 0.0f, 0.0f,
                {n.heightScale * n.bodyScaleXZ, n.heightScale, n.heightScale * n.bodyScaleXZ});
            RenderAnatomicalHuman(prHm, pal, fb, shadowOnly, lightVP);
            continue;
        }
        int useSlot = (n.extGlbSlot >= 60 && n.extGlbSlot < EXT_GLB_COUNT && extGlbs_[n.extGlbSlot].ready)
                    ? n.extGlbSlot
                    : anyHumanGlb;
        if (n.isArmedPolice || n.behavior == NpcBehavior::PoliceDirecting)
        {
            if (useSlot == 64) useSlot = (anyPoliceGlb >= 0) ? anyPoliceGlb : 60; // NEVER hijab police!
            else if (anyPoliceGlb >= 0 && !extGlbs_[n.extGlbSlot].ready) useSlot = anyPoliceGlb;
        }
        const auto lod = Core::ComputePedAnimLod(c.d2);
        const Mat4 hm = Mat4::TransformWorld(
            n.pos, n.yawRad, 0.0f, 0.0f,
            {n.heightScale * n.bodyScaleXZ, n.heightScale, n.heightScale * n.bodyScaleXZ});

        // v13.0.0: Real CSM shadow casts crisp silhouette beneath pedestrians (no square box!)

        // v16.0.0: Real articulated 14-bone skeletal animation on EVERY visible bot — ZERO frozen/boneless statues!
        (void)lod;
        {
            Core::HumanPoseParams hp{};
            hp.heightM = extGlbs_[useSlot].skeleton.heightM;
            hp.bodyScaleXZ = n.bodyScaleXZ;
            hp.gaitPhase = n.gaitPhase;
            hp.move01 = n.moveBlend01;
            hp.sprint01 = n.sprintBlend01;
            hp.actionPhase = n.actionPhase;
            hp.armActionBlend = n.armBlend01;
            hp.headYawRad = n.headLookYawRad;
            hp.headPitchRad = n.headLookPitchRad;

            if (n.combatState == AlgerianNpc::CombatState::Dying ||
                n.combatState == AlgerianNpc::CombatState::Dead)
            {
                hp.mode = Core::HumanAnimMode::RagdollFall;
                hp.fall01 = n.fall01;
                hp.fallDirSign = n.fallDirSign;
                hp.armActionBlend = 0.0f;
                // Flat subtle dark-crimson pool on terrain beneath collapsed body (zero Z-fighting!)
                if (!shadowOnly && n.bloodPool01 > 0.05f && c.d2 < 46.0f * 46.0f)
                {
                    const float pr = 0.22f + 0.56f * n.bloodPool01;
                    const Vec3 poolC{0.20f, 0.014f, 0.014f};
                    const Vec3 poolP = n.pos + Vec3{std::sin(n.yawRad) * (-0.30f * n.fallDirSign), 0.022f,
                                                    std::cos(n.yawRad) * ( 0.30f * n.fallDirSign)};
                    RenderBatch(batchUnitBox_, Mat4::TransformWorld(poolP, n.yawRad, 0, 0, {pr, 0.008f, pr * 1.18f}), &poolC);
                }
            }
            else if (n.combatState == AlgerianNpc::CombatState::WoundedStagger)
            {
                hp.mode = Core::HumanAnimMode::WoundedStagger;
                hp.stagger01 = Clamp(n.staggerTimerS / 0.55f, 0.0f, 1.0f);
                hp.armActionBlend = 0.0f;
            }
            else if (n.combatState == AlgerianNpc::CombatState::ProneDuck)
            {
                hp.mode = Core::HumanAnimMode::ProneDuck;
                hp.crouch01 = std::max(0.15f, n.duckBlend01);
                hp.armActionBlend = 0.0f;
            }
            else if (n.combatState == AlgerianNpc::CombatState::Fleeing)
            {
                hp.mode = Core::HumanAnimMode::PanicFlee;
                hp.sprint01 = n.sprintBlend01;
                hp.armActionBlend = 0.0f;
            }
            else if (n.isSeated || n.seatedExact)
            {
                hp.mode = Core::HumanAnimMode::Seated;
                hp.rightArm = Core::RightArmAction::SipTea;
                hp.armActionBlend = 1.0f;
            }
            else
            {
                hp.mode = Core::HumanAnimMode::Locomotion;
                if (n.isArmedPolice && wantedStars_ >= 2 && c.d2 < 42.0f * 42.0f)
                {
                    hp.rightArm = Core::RightArmAction::PistolAim;
                    hp.armActionBlend = 1.0f;
                }
                else if (n.waveTimer > 0.0f) hp.rightArm = Core::RightArmAction::WaveGreet;
                else if (n.behavior == NpcBehavior::PoliceDirecting && n.chaseTargetNpc < 0 && wantedStars_ == 0) hp.rightArm = Core::RightArmAction::DirectTraffic;
                else if (n.holdPhoneEar) hp.rightArm = Core::RightArmAction::PhoneEar;
                else if (n.holdPhoneLow || n.holdPhoneCam) hp.rightArm = Core::RightArmAction::CheckPhone;
                else if (n.behavior == NpcBehavior::SmokingCasual) hp.rightArm = Core::RightArmAction::SmokePuff;
                else hp.rightArm = Core::RightArmAction::NaturalSwing;
            }

            const Vec3 crimTint{0.88f, 0.78f, 0.76f};
            RenderExternalGlb(useSlot, hm, 1.0f, n.isCriminal ? &crimTint : nullptr, 8.0f, shadowOnly, lightVP, nullptr, -999.0f, &hp);
            if (!shadowOnly && n.isArmedPolice && wantedStars_ >= 2 && c.d2 < 38.0f * 38.0f &&
                n.combatState != AlgerianNpc::CombatState::Dying &&
                n.combatState != AlgerianNpc::CombatState::Dead)
            {
                const auto ps = Core::ComputeHumanSockets14(extGlbs_[useSlot].skeleton, hp);
                Mat4 rhM{};
                for (int k = 0; k < 16; ++k) rhM.m[k] = ps.rightHandMat.m[k];
                const Mat4 pgm = hm * rhM * Mat4::RotateX(-Core::kHalfPi)
                               * Mat4::Translate({0.0f, 0.048f, -0.040f}) * Mat4::Scale({1.08f, 1.08f, 1.08f});
                RenderPbrMesh(meshPistol_, pgm);
            }
        }
        continue;
    }
}

void NativeEngine::RenderParticles(const Mat4& viewProj, const Vec3& camRight, const Vec3& camUp)
{
#if defined(ELBAHDJA_METAL)
    if (metalEnabled_ && metalDevice_ && metalPsoParticle_ != 0)
    {
        (void)viewProj;
        MetalParticlesDraw(camRight, camUp);
        return;
    }
#endif
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glUseProgram(progParticle_);

    const GLint lVP   = particleLoc_.uViewProj;
    const GLint lR    = particleLoc_.uCamRight;
    const GLint lU    = particleLoc_.uCamUp;
    const GLint lPos  = particleLoc_.uWorldPos;
    const GLint lSz   = particleLoc_.uSize;
    const GLint lRot  = particleLoc_.uRot;
    const GLint lCol  = particleLoc_.uColor;
    const GLint lSoft = particleLoc_.uSoftness;
    if (lVP < 0 || lPos < 0) { glEnable(GL_CULL_FACE); glDepthMask(GL_TRUE); glDisable(GL_BLEND); return; }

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
        // v20 fix: REMOVED the 24m floating "Maqam floodlight aura" quad (the giant square in the sky).
    }

    // Flashing Blue/Red Police Barrage DGSN rooftop beacon halos (visible day & vivid at night!)
    {
        const Vec3 pPos = hero_.GetState().position;
        const bool blueOn = (std::fmod(worldTimeS_ * 4.2f, 1.0f) < 0.5f);
        const float haloAlpha = 0.26f + nightFactor_ * 0.42f;
        for (const auto& br : barrages_)
        {
            if (LengthXZ(br.pos - pPos) > 190.0f) continue;
            const float c = std::cos(br.yaw), s = std::sin(br.yaw);
            const float lx = blueOn ? 4.42f : 5.18f;
            const float bx = br.pos.x + lx * c;
            const float bz = br.pos.z + lx * s;
            glUniform3f(lPos, bx, br.pos.y + 3.05f, bz);
            glUniform1f(lSz, 1.45f + nightFactor_ * 1.15f);
            glUniform4f(lCol, blueOn ? 0.14f : 1.0f, blueOn ? 0.58f : 0.16f, blueOn ? 1.0f : 0.12f, haloAlpha);
            glUniform1f(lSoft, 2.2f);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }
    }

    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void NativeEngine::RenderDrivenCarWheels(const Core::Vec3& pos, float yawRad, float pitchRad, float rollRad,
                                         float halfTrack, float frontZ, float rearZ, float wheelRad,
                                         float steerRad, float spinRad, bool shadowOnly, const Mat4* lightVP)
{
    if (meshWheel3d_.batches.empty()) return;
    const Mat4 bodyM = Mat4::TransformWorld(pos, yawRad, pitchRad, rollRad);
    const struct { float x, z; bool front; } corners[4] = {
        {-halfTrack, frontZ, true},
        { halfTrack, frontZ, true},
        {-halfTrack, rearZ,  false},
        { halfTrack, rearZ,  false},
    };
    for (const auto& c : corners)
    {
        const float steer = c.front ? -steerRad : 0.0f;
        const Mat4 wm = bodyM
                      * Mat4::Translate({c.x, wheelRad, c.z})
                      * Mat4::RotateY(steer)
                      * Mat4::RotateX(-spinRad);
        RenderPbrMesh(meshWheel3d_, wm, nullptr, shadowOnly, lightVP, 1.0f);
    }
}

void NativeEngine::RenderQamisSalatHero(const Core::Vec3& basePos, float yawRad, float walkPhase, float speedMs,
                                        bool shadowOnly, const Mat4* lightVP)
{
    // Automatic crisp Algerian embroidered ivory-white Qamis (T_Algerian_Qamis_D.jpg) + white Chachia!
    // Renders both natural respectful indoor walking AND every exact fiqh-ordered Salat posture smoothly.
    const auto salSnap = salat_.GetSnapshot();
    const bool praying = salat_.IsActiveOrCompleted();
    const Core::SalatBodyPose p = praying ? salat_.GetPose() : Core::TargetPoseForStep(Core::SalatStep::Idle, worldTimeS_);

    const Vec3 skinLin = SrgbColorToLin(Core::ColorRGBA::FromSRGB8(208, 160, 124));
    const Vec3 sockLin = SrgbColorToLin(Core::ColorRGBA::FromSRGB8(218, 214, 204));
    const float walk01 = praying ? 0.0f : Clamp(speedMs / 2.2f, 0.0f, 1.0f);
    const float walkBob = std::abs(std::sin(walkPhase)) * 0.022f * walk01;
    const float equipLift = salSnap.qamisEquipAnim; // Smooth natural collar/sleeve adjustment when putting on Qamis!

    // Root frame anchored cleanly onto the mosque prayer carpet (y = basePos.y, -Z = Qibla!)
    const Mat4 root = Mat4::TransformWorld({basePos.x, basePos.y, basePos.z}, yawRad);

    // 1. Pelvis anchor
    const float pelY = p.pelvisY + walkBob;
    const Mat4 pelvisM = root * Mat4::Translate({0.0f, pelY, p.pelvisZ});

    // 2. Flowing lower Qamis robe & legs (smooth transition between upright draped skirt vs kneeling/seated legs!)
    const float kneelBlend = Clamp(p.thighPitchRad / 1.35f, 0.0f, 1.0f);
    if (kneelBlend < 0.45f)
    {
        // Standing / Rukuu / Walking: full-length smoothly flared traditional Algerian Qamis skirt!
        const float skirtPitch = -p.torsoPitchRad * 0.08f + std::sin(walkPhase) * 0.04f * walk01;
        const Mat4 skirtM = pelvisM
                          * Mat4::RotateX(skirtPitch)
                          * Mat4::Scale({p.skirtFlare, 1.0f + (pelY - 0.90f) * 0.5f, p.skirtFlare * (1.0f + 0.14f * walk01)});
        RenderPbrMesh(meshQamisPart_[1], skirtM, nullptr, shadowOnly, lightVP, 1.0f);

        // Clean socks/bare feet planted firmly on the mosque prayer carpet (respectful — no street sneakers in prayer!)
        for (int s = -1; s <= 1; s += 2)
        {
            const float strideZ = (s < 0 ? std::sin(walkPhase) : -std::sin(walkPhase)) * 0.18f * walk01;
            const Mat4 footM = root * Mat4::Translate({s * 0.115f, 0.045f, strideZ - 0.04f});
            RenderPbrMesh(meshHumanSneaker_, footM, &sockLin, shadowOnly, lightVP, 1.0f);
        }
    }
    else
    {
        // Kneeling / Sujud / Julus / Tashahhud / Taslim: draped Qamis lap & folded knees grounded cleanly on carpet!
        for (int s = -1; s <= 1; s += 2)
        {
            const float hx = s * 0.125f;
            const Mat4 thighM = pelvisM
                              * Mat4::Translate({hx, 0.02f, 0.0f})
                              * Mat4::RotateX(p.thighPitchRad); // +pitch swings -Y thigh forward toward -Z!
            RenderPbrMesh(meshQamisPart_[3], thighM, nullptr, shadowOnly, lightVP, 1.0f);

            const Mat4 kneeM = thighM * Mat4::Translate({0.0f, -0.40f, 0.0f})
                             * Mat4::RotateX(-p.kneeBendRad); // folds lower leg backward under thigh!
            RenderPbrMesh(meshQamisPart_[3], kneeM * Mat4::Scale({0.84f, 0.88f, 0.84f}),
                          nullptr, shadowOnly, lightVP, 1.0f);

            const Mat4 footM = kneeM * Mat4::Translate({0.0f, -0.34f, 0.03f}) * Mat4::RotateX(DegToRad(72.0f));
            RenderPbrMesh(meshHumanSneaker_, footM * Mat4::Scale({0.88f, 0.85f, 0.90f}),
                          &sockLin, shadowOnly, lightVP, 1.0f);
        }
        // Flowing center Qamis drape bridging the knees/waist cleanly with ZERO seam gap!
        const Mat4 drapeM = pelvisM
                          * Mat4::Translate({0.0f, -0.04f, -0.10f})
                          * Mat4::RotateX(DegToRad(58.0f))
                          * Mat4::Scale({p.skirtFlare * 0.96f, 0.46f, p.skirtFlare * 0.82f});
        RenderPbrMesh(meshQamisPart_[1], drapeM, nullptr, shadowOnly, lightVP, 1.0f);
    }

    // 3. Upper embroidered Qamis torso (+Y pivoted at pelvis, RotateX(-pitch) bends FORWARD toward -Z Qibla!)
    const float walkLean = walk01 * 0.045f;
    const Mat4 torsoM = pelvisM * Mat4::RotateX(-(p.torsoPitchRad + walkLean));
    RenderPbrMesh(meshQamisPart_[0], torsoM, nullptr, shadowOnly, lightVP, 1.0f);

    // 4. Head + traditional white crocheted Algerian Chachia (meshHumanHead_[2])
    //    headYawRad > 0 turns RIGHT (+X, RotateY(-headYawRad)); headYawRad < 0 turns LEFT (-X)!
    const Mat4 headM = torsoM
                     * Mat4::Translate({0.0f, 0.625f, -0.01f})
                     * Mat4::RotateY(-p.headYawRad)
                     * Mat4::RotateX(-p.headPitchRad);
    RenderPbrMesh(meshHumanHead_[2], headM, &skinLin, shadowOnly, lightVP, 1.0f);

    // 5. Left & Right flowing Qamis sleeves, hands & Tashahhud right index finger signal!
    for (int s = -1; s <= 1; s += 2)
    {
        const bool isRight = (s > 0);
        const float walkSwing = (isRight ? -std::sin(walkPhase) : std::sin(walkPhase)) * 0.36f * walk01;
        // During Rukuu, counter-rotate shoulders so straight arms drop vertically onto the knees!
        const float rukuDrop = (salSnap.step == Core::SalatStep::Rukuu) ? p.torsoPitchRad * 0.88f : 0.0f;
        // During Sujud, angle arms downward/forward so elbows stay lifted off the carpet (Sunnah!)
        const float sujudComp = p.handsOnCarpet01 * (p.torsoPitchRad - 0.68f);
        const float shPitch = p.shoulderPitchRad + walkSwing + equipLift * 0.58f + rukuDrop + sujudComp;
        const float shSpread = s * (p.shoulderSpreadRad + equipLift * 0.24f);

        const Mat4 shM = torsoM
                       * Mat4::Translate({s * 0.215f, 0.505f, 0.0f})
                       * Mat4::RotateZ(shSpread)
                       * Mat4::RotateX(shPitch);
        RenderPbrMesh(meshQamisPart_[2], shM, nullptr, shadowOnly, lightVP, 1.0f);

        const float crossSign = isRight ? -1.0f : 1.0f;
        const float qabdBias = (isRight && p.forearmCrossRad > 0.4f) ? 0.03f : 0.0f; // Right hand gently over left in Qiyam!
        const Mat4 elbM = shM
                        * Mat4::Translate({0.0f, -0.275f, -qabdBias})
                        * Mat4::RotateZ(crossSign * p.forearmCrossRad)
                        * Mat4::RotateX(p.elbowBendRad + equipLift * 0.72f);
        RenderPbrMesh(meshQamisPart_[2], elbM * Mat4::Scale({0.88f, 0.90f, 0.88f}),
                      nullptr, shadowOnly, lightVP, 1.0f);

        const Mat4 handM = elbM * Mat4::Translate({0.0f, -0.265f, 0.0f});
        RenderPbrMesh(meshHumanHand_, handM, &skinLin, shadowOnly, lightVP, 1.0f);

        // Subtle authentic raised right index finger during Tashahhud First & Final (إشارة السبابة)!
        if (isRight && p.rightIndexRaised01 > 0.2f && !shadowOnly)
        {
            const Mat4 figM = handM * Mat4::Translate({-0.015f, -0.025f, -0.055f})
                            * Mat4::RotateX(DegToRad(-12.0f * p.rightIndexRaised01))
                            * Mat4::Scale({0.014f, 0.014f, 0.068f * p.rightIndexRaised01});
            RenderBatch(batchUnitBox_, figM, &skinLin);
        }
    }
}

// ============================================================================
// v7.0.0: LAMA GANG MISSION WORLD + AUTONOMOUS DGSN POLICE CHASES + 1*-5* PURSUIT
// ============================================================================
void NativeEngine::SpawnMissionRivals(int count, float targetX, float targetZ)
{
    for (auto& rv : missionRivals_) rv.active = false;
    const int n = Clamp(count, 0, 6);
    static constexpr int kRivalSlots[4] = {61, 62, 71, 90};
    for (int i = 0; i < n; ++i)
    {
        const float ang = static_cast<float>(i) * (Core::kTwoPi / static_cast<float>(std::max(1, n))) + 0.4f;
        const float rad = 5.5f + static_cast<float>(i % 2) * 3.2f;
        const float rx = Clamp(targetX + std::cos(ang) * rad, -495.0f, 495.0f);
        const float rz = Clamp(targetZ + std::sin(ang) * rad, -340.0f, 485.0f);
        auto& rv = missionRivals_[i];
        rv.active = true;
        rv.isDead = false;
        rv.fall01 = 0.0f;
        rv.deadTimerS = 0.0f;
        rv.bloodPool01 = 0.0f;
        rv.staggerTimerS = 0.0f;
        rv.glbSlot = kRivalSlots[i % 4];
        Vec3 rPos{rx, 0.0f, rz};
        Vec3 zv{0, 0, 0};
        float dummyI = 0.0f;
        ResolveCircleBarriers(rPos, zv, 0.65f, dummyI);
        rPos.y = world_.SampleTerrainHeight(rPos.x, rPos.z);
        rv.pos = rPos;
        rv.yawRad = ang + Core::kPi;
        rv.hp = 72.0f;
        rv.gaitPhase = static_cast<float>(i) * 1.3f;
        rv.move01 = 0.0f;
        rv.fireCdS = 1.6f + static_cast<float>(i) * 0.45f;
        rv.actionPhase = static_cast<float>(i);
    }
}

void NativeEngine::StepPoliceAndGangEntities(float dt)
{
    const Vec3 pPos = hero_.GetState().position;
    const bool inVeh = (activeVehicleIdx_ >= 0);
    const float vehSpd = IsTwoWheelerIndex(activeVehicleIdx_) ? ActiveTwoWheeler()->GetSpeedMs()
                       : IsCarIndex(activeVehicleIdx_) ? cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().speedMs
                       : hero_.GetState().speedMs;

    // 1. Trigger alert audio on wanted rise; gentle health regen when safe!
    if (wantedStars_ > lastWantedStars_)
    {
        PushAudio(AE_POLICE_ALERT);
    }
    else if (wantedStars_ == 0 && lastWantedStars_ > 0 && bustedBannerT_ <= 0.0f)
    {
        escapedBannerT_ = 3.2f;
        PushAudio(AE_POLICE_ESCAPED);
        dinarScore_ += 200;
    }
    lastWantedStars_ = wantedStars_;
    if (wantedStars_ == 0 && heroHealth_ < 100.0f)
        heroHealth_ = std::min(100.0f, heroHealth_ + dt * 6.5f);

    // 2. Check vehicle hitting pedestrians (TMAX + cars) -> lethal ragdoll collapse + panic + wanted stars!
    for (size_t i = 0; i < npcs_.size(); ++i)
    {
        auto& n = npcs_[i];
        if (n.combatState == AlgerianNpc::CombatState::Dying ||
            n.combatState == AlgerianNpc::CombatState::Dead)
        {
            // Handled cleanly inside UpdateAlgerianNpcs (persistent 28s ragdoll body!)
            continue;
        }
        if (n.downedTimerS > 0.0f)
        {
            n.downedTimerS = std::max(0.0f, n.downedTimerS - dt);
            continue;
        }
        const float dPlayer = LengthXZ(n.pos - pPos);
        if (inVeh && std::abs(vehSpd) > 6.5f && dPlayer < 2.05f && !n.isSeated && !n.seatedExact && !n.isPraying)
        {
            const Vec3 vDir{std::sin(hero_.GetState().yawRad), 0.0f, -std::cos(hero_.GetState().yawRad)};
            const float dmg = (std::abs(vehSpd) > 10.5f) ? 140.0f : 72.0f;
            DamageNpc(n, dmg, n.pos + Vec3{0, 0.9f, 0}, vDir, false);
            camShake_ = std::min(0.45f, camShake_ + 0.16f);
            BroadcastGunshotPanic(pPos, 24.0f);
            continue;
        }

        // Autonomous DGSN police officers chase street troublemakers when player isn't wanted,
        // OR aggressively sprint & shoot at wanted player (1*-5*)!
        if (n.isArmedPolice && dPlayer < 130.0f)
        {
            if (wantedStars_ > 0 && dPlayer < 88.0f)
            {
                const Vec3 toP = pPos - n.pos;
                const float dist = std::max(0.01f, LengthXZ(toP));
                n.yawRad = std::atan2(toP.x, -toP.z);
                if (dist > (wantedStars_ >= 2 ? 12.0f : 2.8f))
                {
                    const float step = std::min(dist, 4.35f * dt);
                    const float chaseStartX = n.pos.x, chaseStartZ = n.pos.z;
                    Vec3 pVel{(toP.x / dist) * 4.35f, 0.0f, (toP.z / dist) * 4.35f};
                    n.pos.x += (toP.x / dist) * step;
                    n.pos.z += (toP.z / dist) * step;
                    float wImp = 0.0f;
                    ResolveCircleBarriers(n.pos, pVel, 0.56f, wImp);
                    n.pos.x = Clamp(n.pos.x, -700.0f, 756.0f); n.pos.z = Clamp(n.pos.z, -342.0f, 628.0f);
                    n.pos.y = world_.SampleTerrainHeight(n.pos.x, n.pos.z);
                    AdvanceNpcGait(n, std::hypot(n.pos.x - chaseStartX, n.pos.z - chaseStartZ), dt);
                }
                // Arrest player on foot if 1* officer catches close and player stops
                if (!inVeh && dist < 2.2f && std::abs(vehSpd) < 1.2f && bustedBannerT_ <= 0.0f)
                {
                    // v19.0.0 FATAKA: CINEMATIC ARREST — paddy-wagon fade to black, then handcuffed before DGSN 1548 HQ!
                    const int starsAtBust = std::max(1, wantedStars_);
                    lastArrestFineDinar_ = 250 * starsAtBust;
                    dinarScore_ = std::max(0, dinarScore_ - lastArrestFineDinar_);
                    wantedStars_ = 0;
                    wantedDecayTimer_ = 0.0f;
                    heroHealth_ = 100.0f;
                    bustedBannerT_ = 4.6f;
                    arrestTeleportT_ = 1.55f;
                    PushAudio(AE_POLICE_BUSTED);
                    for (auto& cc : chaseCruisers_) cc.active = false;
                    return;
                }
                // Armed pursuit gunfire at 2*+ stars!
                if (wantedStars_ >= 2 && dist < 38.0f)
                {
                    n.fireCooldownS -= dt;
                    if (n.fireCooldownS <= 0.0f)
                    {
                        n.fireCooldownS = std::max(0.65f, 2.2f - 0.28f * static_cast<float>(wantedStars_));
                        const Vec3 sOrig = n.pos + Vec3{0, 1.35f, 0};
                        const Vec3 sTgt = pPos + Vec3{RandRange(fxRng_, -0.7f, 0.7f), 1.05f, RandRange(fxRng_, -0.7f, 0.7f)};
                        const Vec3 sVec = sTgt - sOrig;
                        const float sLen = std::max(0.1f, sVec.Length());
                        const Vec3 sDir = sVec * (1.0f / sLen);
                        float wDist = sLen;
                        Vec3 wHit = sTgt, wNorm{0, 1, 0};
                        const bool blocked = RaycastBarriers(sOrig, sDir, sLen, wDist, wHit, wNorm);
                        BulletTracer tr{};
                        tr.start = sOrig;
                        tr.end = blocked ? wHit : sTgt;
                        tr.life = 0.14f;
                        tracers_.push_back(tr);
                        if (blocked)
                        {
                            SpawnImpactSparksAndDust(wHit, wNorm, false);
                        }
                        else if (policeDamageCdS_ <= 0.0f && fxRng_.NextFloat01() < Clamp(0.68f - dist * 0.0115f, 0.15f, inVeh ? 0.34f : 0.52f) * (heroInCover_ ? 0.55f : 1.0f))
                        {
                            // v19.0.0: Officer accuracy & damage scale with range (Duck & cover matters!)
                            // v12.0.0: Tactical Cover ('اختباء') cuts incoming gunfire damage by 68% (32% crouched in open)!
                            const float covMult = heroInCover_ ? 0.32f : (heroCrouchToggle_ ? 0.68f : 1.0f);
                            heroHealth_ -= (inVeh ? 3.5f : Lerp(10.5f, 4.5f, Clamp(dist / 44.0f, 0.0f, 1.0f)) * covMult);
                            playerHitFlashT_ = heroInCover_ ? 0.16f : 0.35f;
                            policeDamageCdS_ = heroInCover_ ? 1.05f : 0.75f;
                        }
                    }
                }
            }
            else if (wantedStars_ == 0)
            {
                // Live ambient Algiers police chasing street troublemakers!
                int bestC = -1;
                float bestD = 56.0f;
                for (size_t ci = 0; ci < npcs_.size(); ++ci)
                {
                    const auto& cr = npcs_[ci];
                    if (!cr.isCriminal || cr.downedTimerS > 0.0f) continue;
                    const float cd = LengthXZ(cr.pos - n.pos);
                    if (cd < bestD) { bestD = cd; bestC = static_cast<int>(ci); }
                }
                n.chaseTargetNpc = bestC;
                if (bestC >= 0)
                {
                    auto& cr = npcs_[static_cast<size_t>(bestC)];
                    const Vec3 toC = cr.pos - n.pos;
                    const float dist = std::max(0.01f, LengthXZ(toC));
                    n.yawRad = std::atan2(toC.x, -toC.z);
                    const float policeStartX = n.pos.x, policeStartZ = n.pos.z;
                    const float criminalStartX = cr.pos.x, criminalStartZ = cr.pos.z;
                    Vec3 nVel{(toC.x / dist) * 3.85f, 0.0f, (toC.z / dist) * 3.85f};
                    n.pos.x += nVel.x * dt;
                    n.pos.z += nVel.z * dt;
                    float wImp = 0.0f;
                    ResolveCircleBarriers(n.pos, nVel, 0.56f, wImp);
                    n.pos.x = Clamp(n.pos.x, -700.0f, 756.0f); n.pos.z = Clamp(n.pos.z, -342.0f, 628.0f);
                    n.pos.y = world_.SampleTerrainHeight(n.pos.x, n.pos.z);
                    AdvanceNpcGait(n, std::hypot(n.pos.x - policeStartX, n.pos.z - policeStartZ), dt);
                    // Troublemaker flees ahead along safe world bounds (zero wall phasing!)
                    cr.yawRad = n.yawRad;
                    Vec3 cVel{(toC.x / dist) * 3.45f, 0.0f, (toC.z / dist) * 3.45f};
                    cr.pos.x += cVel.x * dt;
                    cr.pos.z += cVel.z * dt;
                    ResolveCircleBarriers(cr.pos, cVel, 0.56f, wImp);
                    cr.pos.x = Clamp(cr.pos.x, -700.0f, 756.0f); cr.pos.z = Clamp(cr.pos.z, -342.0f, 628.0f);
                    cr.pos.y = world_.SampleTerrainHeight(cr.pos.x, cr.pos.z);
                    AdvanceNpcGait(cr, std::hypot(cr.pos.x - criminalStartX, cr.pos.z - criminalStartZ), dt);
                    if (dist < 1.85f)
                    {
                        cr.downedTimerS = 14.0f;
                        cr.pos = cr.homePos;
                        ++activePoliceArrests_;
                    }
                }
            }
        }
    }

    // 3. Up to 3 dynamic flashing DGSN Police Pursuit Cruisers (1*-5* wanted!)
    const int desiredCruisers = (wantedStars_ <= 0) ? 0 : (wantedStars_ == 1 ? 1 : (wantedStars_ <= 3 ? 2 : 3));
    for (int ci = 0; ci < 3; ++ci)
    {
        auto& cc = chaseCruisers_[ci];
        if (ci >= desiredCruisers) { cc.active = false; continue; }
        if (!cc.active || LengthXZ(cc.pos - pPos) > 185.0f)
        {
            const float ang = hero_.GetState().yawRad + Core::kPi + static_cast<float>(ci - 1) * 0.55f;
            const float sx = Clamp(pPos.x + std::sin(ang) * 52.0f, -490.0f, 490.0f);
            const float sz = Clamp(pPos.z - std::cos(ang) * 52.0f, -335.0f, 480.0f);
            cc.pos = {sx, world_.SampleTerrainHeight(sx, sz), sz};
            cc.yawRad = std::atan2(pPos.x - sx, -(pPos.z - sz));
            cc.speedMs = 10.0f;
            cc.active = true;
        }
        const Vec3 toP = pPos - cc.pos;
        const float dist = std::max(0.1f, LengthXZ(toP));
        const float wantYaw = std::atan2(toP.x, -toP.z);
        float dy = wantYaw - cc.yawRad;
        while (dy > Core::kPi) dy -= Core::kTwoPi;
        while (dy < -Core::kPi) dy += Core::kTwoPi;
        cc.steerRad = Clamp(dy, -0.48f, 0.48f);
        cc.yawRad += cc.steerRad * dt * 2.8f;
        const float targetSpd = (dist > 14.0f) ? (14.5f + static_cast<float>(wantedStars_) * 2.6f)
                              : (dist > 8.5f ? 7.5f : 0.0f);
        cc.speedMs = ExpDecay(cc.speedMs, targetSpd, 3.2f, dt);
        const Vec3 fwd{std::sin(cc.yawRad), 0.0f, -std::cos(cc.yawRad)};
        Vec3 nextP = cc.pos + fwd * (cc.speedMs * dt);
        Vec3 tmpV = fwd * cc.speedMs;
        float dummyImp = 0.0f;
        ResolveCircleBarriers(nextP, tmpV, 2.0f, dummyImp);
        // Cruiser-vs-cruiser & cruiser-vs-player solid separation (zero ghosted overlapping patrol cars!)
        for (int cj = 0; cj < 3; ++cj)
        {
            if (cj == ci || !chaseCruisers_[cj].active) continue;
            const float sdx = nextP.x - chaseCruisers_[cj].pos.x;
            const float sdz = nextP.z - chaseCruisers_[cj].pos.z;
            const float sd = std::hypot(sdx, sdz);
            if (sd > 1e-4f && sd < 4.4f)
            {
                const float push = (4.4f - sd) * 0.55f;
                nextP.x += (sdx / sd) * push;
                nextP.z += (sdz / sd) * push;
                cc.speedMs *= 0.85f;
            }
        }
        const float pdx = nextP.x - pPos.x;
        const float pdz = nextP.z - pPos.z;
        const float pd = std::hypot(pdx, pdz);
        const float minPlayerD = inVeh ? 3.85f : 2.35f;
        if (pd > 1e-4f && pd < minPlayerD)
        {
            const float push = (minPlayerD - pd);
            nextP.x += (pdx / pd) * push;
            nextP.z += (pdz / pd) * push;
            cc.speedMs *= 0.45f;
        }
        nextP.x = Clamp(nextP.x, -700.0f, 756.0f); nextP.z = Clamp(nextP.z, -342.0f, 628.0f);
        nextP.y = world_.SampleTerrainHeight(nextP.x, nextP.z);
        cc.pos = nextP;
        cc.wheelSpin = std::fmod(cc.wheelSpin + cc.speedMs * dt / 0.34f, Core::kTwoPi * 32.0f);
        if (dist < 10.5f && wantedDecayTimer_ < 20.0f) wantedDecayTimer_ = 22.0f; // Police keep visual contact!
    }

    // 4. Armed Rival Gang Bots during active LAMA gang action missions (with realistic ragdoll death & wall barriers!)
    for (auto& rv : missionRivals_)
    {
        if (!rv.active) continue;
        rv.actionPhase += dt;
        if (rv.isDead)
        {
            rv.fall01 = std::min(1.0f, rv.fall01 + dt * 2.15f);
            rv.bloodPool01 = std::min(1.0f, rv.bloodPool01 + dt * 0.25f);
            rv.deadTimerS -= dt;
            if (rv.deadTimerS <= 0.0f) { rv.active = false; rv.isDead = false; }
            continue;
        }
        if (rv.staggerTimerS > 0.0f)
        {
            rv.staggerTimerS = std::max(0.0f, rv.staggerTimerS - dt);
            rv.move01 = 0.0f;
            continue;
        }
        const Vec3 toP = pPos - rv.pos;
        const float dist = std::max(0.1f, LengthXZ(toP));
        rv.yawRad = std::atan2(toP.x, -toP.z);
        if (inVeh && std::abs(vehSpd) > 6.5f && dist < 2.25f)
        {
            rv.isDead = true;
            rv.fall01 = 0.0f;
            rv.deadTimerS = 28.0f;
            rv.bloodPool01 = 0.0f;
            rv.fallDirSign = 1.0f;
            killMarkerTimerS_ = 0.42f;
            ++totalKills_;
            PushAudio(AE_KILL_CONFIRM);
            missions_.NotifyRivalDefeated();
            dinarScore_ += 300;
            continue;
        }
        if (dist > 9.0f && dist < 58.0f)
        {
            const float rivalStartX = rv.pos.x, rivalStartZ = rv.pos.z;
            const float step = 2.6f * dt;
            Vec3 rVel{(toP.x / dist) * 2.6f, 0.0f, (toP.z / dist) * 2.6f};
            rv.pos.x += (toP.x / dist) * step;
            rv.pos.z += (toP.z / dist) * step;
            float wImp = 0.0f;
            ResolveCircleBarriers(rv.pos, rVel, 0.56f, wImp);
            rv.pos.x = Clamp(rv.pos.x, -700.0f, 756.0f); rv.pos.z = Clamp(rv.pos.z, -342.0f, 628.0f);
            rv.pos.y = world_.SampleTerrainHeight(rv.pos.x, rv.pos.z);
            const float travelled = std::hypot(rv.pos.x - rivalStartX, rv.pos.z - rivalStartZ);
            const float rivalSpeed = travelled / std::max(dt, 1.0e-3f);
            rv.move01 = ExpDecay(rv.move01, Clamp(rivalSpeed / 2.4f, 0.0f, 1.0f), 8.5f, dt);
            rv.sprint01 = ExpDecay(rv.sprint01, Smoothstep(2.0f, 3.6f, rivalSpeed), 8.0f, dt);
            const float strideM = Lerp(0.84f, 1.24f, rv.sprint01) * 1.76f;
            rv.gaitPhase = std::fmod(rv.gaitPhase + travelled / std::max(0.5f, strideM) * Core::kTwoPi,
                                     Core::kTwoPi * 16.0f);
        }
        else
        {
            rv.move01 = ExpDecay(rv.move01, 0.0f, 6.0f, dt);
            rv.sprint01 = ExpDecay(rv.sprint01, 0.0f, 6.0f, dt);
            if (rv.move01 < 0.06f)
            {
                const float planted = std::round(rv.gaitPhase / Core::kPi) * Core::kPi;
                rv.gaitPhase = ExpDecay(rv.gaitPhase, planted, 5.8f, dt);
            }
        }
        if (dist < 36.0f)
        {
            rv.fireCdS -= dt;
            if (rv.fireCdS <= 0.0f)
            {
                rv.fireCdS = 1.95f;
                const Vec3 sOrig = rv.pos + Vec3{0, 1.32f, 0};
                const Vec3 sTgt  = pPos + Vec3{RandRange(fxRng_, -0.9f, 0.9f), 1.05f, RandRange(fxRng_, -0.9f, 0.9f)};
                const Vec3 sVec  = sTgt - sOrig;
                const float sLen = std::max(0.1f, sVec.Length());
                const Vec3 sDir  = sVec * (1.0f / sLen);
                float wDist = sLen;
                Vec3 wHit = sTgt, wNorm{0, 1, 0};
                const bool blocked = RaycastBarriers(sOrig, sDir, sLen, wDist, wHit, wNorm);
                BulletTracer tr{};
                tr.start = sOrig;
                tr.end = blocked ? wHit : sTgt;
                tr.life = 0.14f;
                tracers_.push_back(tr);
                if (blocked)
                {
                    SpawnImpactSparksAndDust(wHit, wNorm, false);
                }
                else if (policeDamageCdS_ <= 0.0f && fxRng_.NextFloat01() < Clamp(0.56f - dist * 0.0095f, 0.12f, inVeh ? 0.28f : 0.46f) * (heroInCover_ ? 0.5f : 1.0f))
                {
                    const float covMult = heroInCover_ ? 0.32f : (heroCrouchToggle_ ? 0.68f : 1.0f);
                    heroHealth_ -= (inVeh ? 3.0f : Lerp(8.5f, 4.0f, Clamp(dist / 40.0f, 0.0f, 1.0f)) * covMult);
                    playerHitFlashT_ = heroInCover_ ? 0.14f : 0.30f;
                    policeDamageCdS_ = heroInCover_ ? 1.15f : 0.85f;
                }
            }
        }
    }

    // 5. Player HP <= 0 -> BUSTED / WASTED clean respawn outside DGSN HQ!
    if (heroHealth_ <= 0.0f)
    {
        heroHealth_ = 100.0f;
        lastArrestFineDinar_ = 400;
        wantedStars_ = 0;
        wantedDecayTimer_ = 0.0f;
        bustedBannerT_ = 4.6f;
        arrestTeleportT_ = 1.55f;
        PushAudio(AE_POLICE_BUSTED);
        dinarScore_ = std::max(0, dinarScore_ - lastArrestFineDinar_);
        for (auto& cc : chaseCruisers_) cc.active = false;
    }
}

void NativeEngine::RenderGangMissionWorld(bool shadowOnly, const Mat4* lightVP)
{
    const Vec3 pPos = hero_.GetState().position;
    const auto& am = missions_.GetActiveMission();
    const auto st = missions_.GetStage();

    // 1. Dynamic DGSN Police Pursuit Cruisers (slot 6 + flashing red/blue rooftop LED lightbars!)
    for (int ci = 0; ci < 3; ++ci)
    {
        const auto& cc = chaseCruisers_[ci];
        if (!cc.active || LengthXZ(cc.pos - pPos) > 155.0f) continue;
        const Mat4 cm = Mat4::TransformWorld(cc.pos, cc.yawRad, 0.0f, 0.0f);
        if (!shadowOnly) RenderGroundContactShadow(cc.pos, 1.02f, 2.25f, cc.yawRad, 0.50f);
        if (extGlbs_[6].ready)
            RenderExternalGlbVehicle(6, cm, cc.wheelSpin, cc.steerRad, shadowOnly, lightVP);
        else if (extGlbs_[0].ready)
            RenderExternalGlbVehicle(0, cm, cc.wheelSpin, cc.steerRad, shadowOnly, lightVP);
        else if (!meshCars_.empty())
            RenderPbrMesh(meshCars_[0], cm, nullptr, shadowOnly, lightVP);
        if (!shadowOnly)
        {
            const bool flip = std::fmod(worldTimeS_ * 11.0f + static_cast<float>(ci), 2.0f) < 1.0f;
            const Vec3 cBlue{0.12f, 0.55f, 1.0f}, cRed{1.0f, 0.14f, 0.16f};
            batchUnitBox_.emissive = flip ? Vec3{0.8f, 2.8f, 7.2f} : Vec3{0.1f, 0.2f, 0.4f};
            RenderBatch(batchUnitBox_, cm * Mat4::Translate({-0.32f, 1.56f, -0.05f}) * Mat4::Scale({0.46f, 0.13f, 0.24f}), &cBlue);
            batchUnitBox_.emissive = flip ? Vec3{0.4f, 0.1f, 0.1f} : Vec3{7.2f, 0.4f, 0.3f};
            RenderBatch(batchUnitBox_, cm * Mat4::Translate({ 0.32f, 1.56f, -0.05f}) * Mat4::Scale({0.46f, 0.13f, 0.24f}), &cRed);
            batchUnitBox_.emissive = {0, 0, 0};
        }
    }

    // 2. Active LAMA Gang Crew Rendezvous (2 waving realistic human bosses + sleek parked crew car!)
    if ((st == Core::MissionStage::DriveToMeet || st == Core::MissionStage::ParleyDialogue) && !am.skipMeetStage)
    {
        const float my = world_.SampleTerrainHeight(am.meetX, am.meetZ);
        const Vec3 mPos{am.meetX, my, am.meetZ};
        const float dist = LengthXZ(mPos - pPos);
        if (dist < 140.0f)
        {
            const float faceYaw = std::atan2(pPos.x - am.meetX, -(pPos.z - am.meetZ));
            const int bossSlot = (am.id % 4 == 1 && extGlbs_[64].ready) ? 64
                               : (extGlbs_[63].ready ? 63 : (extGlbs_[60].ready ? 60 : -1));
            const int bodyguardSlot = extGlbs_[71].ready ? 71 : bossSlot;
            if (bossSlot >= 0)
            {
                Core::HumanPoseParams bp{};
                bp.heightM = extGlbs_[bossSlot].skeleton.heightM;
                bp.mode = Core::HumanAnimMode::Locomotion;
                bp.move01 = 0.0f;
                bp.actionPhase = worldTimeS_;
                bp.armActionBlend = (dist < 22.0f) ? 1.0f : 0.0f;
                bp.rightArm = (st == Core::MissionStage::ParleyDialogue)
                            ? Core::RightArmAction::DirectTraffic
                            : Core::RightArmAction::WaveGreet;
                RenderExternalGlb(bossSlot, Mat4::TransformWorld(mPos, faceYaw, 0, 0, {1.04f, 1.04f, 1.04f}),
                                  1.0f, nullptr, 8.0f, shadowOnly, lightVP, nullptr, -999.0f, &bp);
            }
            if (bodyguardSlot >= 0)
            {
                const Vec3 gPos{am.meetX + 1.9f, world_.SampleTerrainHeight(am.meetX + 1.9f, am.meetZ - 0.8f), am.meetZ - 0.8f};
                Core::HumanPoseParams gp{};
                gp.heightM = extGlbs_[bodyguardSlot].skeleton.heightM;
                gp.actionPhase = worldTimeS_ + 1.7f;
                RenderExternalGlb(bodyguardSlot, Mat4::TransformWorld(gPos, faceYaw - 0.25f, 0, 0, {1.03f, 1.03f, 1.03f}),
                                  1.0f, nullptr, 8.0f, shadowOnly, lightVP, nullptr, -999.0f, &gp);
            }
            const int crewCar = (extGlbs_[72].ready) ? 72 : (extGlbs_[8].ready ? 8 : -1);
            if (crewCar >= 0)
            {
                const Vec3 cPos{am.meetX - 3.6f, world_.SampleTerrainHeight(am.meetX - 3.6f, am.meetZ - 2.2f), am.meetZ - 2.2f};
                RenderExternalGlb(crewCar, Mat4::TransformWorld(cPos, 0.42f), 1.0f, nullptr, 5.0f, shadowOnly, lightVP);
            }
        }
    }

    // 3. Armed Rival Gang Bots (exact socketed pistol, wounded stagger, ragdoll collapse & crimson pool!)
    for (const auto& rv : missionRivals_)
    {
        if (!rv.active || LengthXZ(rv.pos - pPos) > 125.0f) continue;
        const int rs = extGlbs_[rv.glbSlot].ready ? rv.glbSlot : (extGlbs_[61].ready ? 61 : 60);
        if (!extGlbs_[rs].ready) continue;
        Core::HumanPoseParams rp{};
        rp.heightM = extGlbs_[rs].skeleton.heightM;
        rp.move01 = rv.move01;
        rp.sprint01 = rv.sprint01;
        rp.gaitPhase = rv.gaitPhase;
        rp.actionPhase = rv.actionPhase;
        if (rv.isDead)
        {
            rp.mode = Core::HumanAnimMode::RagdollFall;
            rp.fall01 = rv.fall01;
            rp.fallDirSign = rv.fallDirSign;
            rp.armActionBlend = 0.0f;
        }
        else if (rv.staggerTimerS > 0.0f)
        {
            rp.mode = Core::HumanAnimMode::WoundedStagger;
            rp.stagger01 = Clamp(rv.staggerTimerS / 0.42f, 0.0f, 1.0f);
            rp.armActionBlend = 0.0f;
        }
        else
        {
            rp.mode = Core::HumanAnimMode::Locomotion;
            rp.armActionBlend = 1.0f;
            rp.rightArm = Core::RightArmAction::PistolAim;
        }
        const Mat4 rm = Mat4::TransformWorld(rv.pos, rv.yawRad, 0, 0, {1.03f, 1.03f, 1.03f});
        const Vec3 rTint{0.92f, 0.72f, 0.70f};
        if (!shadowOnly && rv.isDead && rv.bloodPool01 > 0.05f)
        {
            const float pr = 0.24f + 0.58f * rv.bloodPool01;
            const Vec3 poolC{0.20f, 0.014f, 0.014f};
            const Vec3 poolP = rv.pos + Vec3{std::sin(rv.yawRad) * (-0.30f * rv.fallDirSign), 0.022f,
                                             std::cos(rv.yawRad) * ( 0.30f * rv.fallDirSign)};
            RenderBatch(batchUnitBox_, Mat4::TransformWorld(poolP, rv.yawRad, 0, 0, {pr, 0.008f, pr * 1.18f}), &poolC);
        }
        RenderExternalGlb(rs, rm, 1.0f, &rTint, 8.0f, shadowOnly, lightVP, nullptr, -999.0f, &rp);
        if (!shadowOnly && !rv.isDead)
        {
            const auto rsock = Core::ComputeHumanSockets14(extGlbs_[rs].skeleton, rp);
            Mat4 rhM{};
            for (int k = 0; k < 16; ++k) rhM.m[k] = rsock.rightHandMat.m[k];
            const Mat4 rgm = rm * rhM * Mat4::RotateX(-Core::kHalfPi)
                           * Mat4::Translate({0.0f, 0.048f, -0.040f}) * Mat4::Scale({1.10f, 1.10f, 1.10f});
            RenderPbrMesh(meshPistol_, rgm);
            const Vec3 mkCol{1.0f, 0.18f, 0.14f};
            batchUnitBox_.emissive = {4.2f, 0.45f, 0.25f};
            RenderBatch(batchUnitBox_, Mat4::Translate(rv.pos + Vec3{0, 2.25f + std::sin(worldTimeS_ * 6.0f) * 0.10f, 0})
                                     * Mat4::RotateY(worldTimeS_ * 2.5f) * Mat4::RotateX(0.78f) * Mat4::Scale({0.26f, 0.26f, 0.26f}), &mkCol);
            batchUnitBox_.emissive = {0, 0, 0};
        }
    }

    // 4. Crisp GTA-style Pulsing Golden / Emerald Mission Waypoint Ground Ring & Light Column!
    if (!shadowOnly && am.hasWaypoint)
    {
        const Vec2 wp = missions_.GetActiveWaypointXZ();
        const float wy = world_.SampleTerrainHeight(wp.x, wp.y);
        const float dist = LengthXZ(Vec3{wp.x - pPos.x, 0, wp.y - pPos.z});
        if (dist < 380.0f)
        {
            const bool isMeet = (st != Core::MissionStage::ActionObjective);
            const Vec3 col = isMeet ? Vec3{0.98f, 0.78f, 0.18f} : Vec3{0.16f, 0.92f, 0.48f};
            const float pulse = 0.85f + 0.15f * std::sin(worldTimeS_ * 4.5f);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            batchUnitBox_.emissive = col * (1.8f * pulse);
            const float beamH = Clamp(14.0f + dist * 0.14f, 14.0f, 54.0f);
            const Vec3 colAlpha = col;
            RenderBatch(batchUnitBox_, Mat4::Translate({wp.x, wy + beamH * 0.5f, wp.y})
                                     * Mat4::RotateY(worldTimeS_ * 1.4f)
                                     * Mat4::Scale({0.42f * pulse, beamH, 0.42f * pulse}), &colAlpha);
            RenderBatch(batchUnitBox_, Mat4::Translate({wp.x, wy + 2.8f + std::sin(worldTimeS_ * 3.8f) * 0.35f, wp.y})
                                     * Mat4::RotateY(worldTimeS_ * 2.2f) * Mat4::RotateZ(0.78f)
                                     * Mat4::Scale({0.95f, 0.95f, 0.95f}), &colAlpha);
            batchUnitBox_.emissive = {0, 0, 0};
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }

    Core::Vec2 userWp{};
    bool hasUserWp = false;
    {
        std::lock_guard<std::mutex> lock(inputMtx_);
        userWp = customWaypointXZ_;
        hasUserWp = customWaypointEnabled_;
    }
    if (!shadowOnly && hasUserWp)
    {
        const float wy = world_.SampleTerrainHeight(userWp.x, userWp.y);
        const float dist = LengthXZ(Vec3{userWp.x - pPos.x, 0.0f, userWp.y - pPos.z});
        if (dist < 420.0f)
        {
            const float pulse = 0.88f + 0.12f * std::sin(worldTimeS_ * 5.2f);
            const Vec3 col{0.10f, 0.82f, 1.0f};
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            batchUnitBox_.emissive = col * (1.7f * pulse);
            RenderBatch(batchUnitBox_, Mat4::Translate({userWp.x, wy + 3.0f + std::sin(worldTimeS_ * 4.0f) * 0.25f, userWp.y})
                                     * Mat4::RotateY(worldTimeS_ * 1.6f) * Mat4::RotateZ(0.78f)
                                     * Mat4::Scale({0.82f, 0.82f, 0.82f}), &col);
            batchUnitBox_.emissive = {0, 0, 0};
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }
}

// ============================================================================
// v9.0.0 — "EL HOUMA REALISM": Waving 3D Algerian Flags, Interactive Hanout Ammi Omar,
// Unfinished Red-Brick Yajour Houses, Weathered Peeling Street Walls, Scattered Sidewalk
// Trash/Dumpsters, Red-White Curbs, Flush Manholes & 4-Motorcycle Algerian Showroom!
// ============================================================================
const GpuMesh& NativeEngine::GetActiveMotoMesh() const noexcept
{
    switch (activeCustomMoto_)
    {
        case 1: return meshMotoDriver_;
        case 2: return meshMotoCoxi_;
        case 3: return meshMotoJockey_;
        default: return meshTmax_;
    }
}

const Core::TwoWheelerSim* NativeEngine::ActiveTwoWheeler() const noexcept
{
    if (activeVehicleIdx_ == 0) return &tmax_;
    const int bikeSlot = BikeSlotForIndex(activeVehicleIdx_);
    if (bikeSlot >= 0 && bikeSlot < static_cast<int>(bikes_.size())) return &bikes_[static_cast<size_t>(bikeSlot)];
    return &tmax_; // Fallback so callers can always dereference; guard driving logic with IsTwoWheelerIndex().
}

Core::TwoWheelerSim* NativeEngine::ActiveTwoWheeler() noexcept
{
    if (activeVehicleIdx_ == 0) return &tmax_;
    const int bikeSlot = BikeSlotForIndex(activeVehicleIdx_);
    if (bikeSlot >= 0 && bikeSlot < static_cast<int>(bikes_.size())) return &bikes_[static_cast<size_t>(bikeSlot)];
    return &tmax_; // Fallback so callers can always dereference; guard driving logic with IsTwoWheelerIndex().
}

const GpuMesh& NativeEngine::GetActiveTwoWheelerMesh() const noexcept
{
    if (activeVehicleIdx_ >= kSportBikeIdxBase)
    {
        const int bikeSlot = BikeSlotForIndex(activeVehicleIdx_);
        if (bikeSlot >= 0 && bikeSlot < static_cast<int>(meshBikes_.size())) return meshBikes_[static_cast<size_t>(bikeSlot)];
    }
    return GetActiveMotoMesh();
}

void NativeEngine::BuildAlgiersStreetRealismV9()
{
    meshStreetRealismV9_.Destroy();
    algeriaFlags_.clear();
    hanoutShops_.clear();
    showcaseMotos_.clear();
    houmaSigns_.clear();

    // 1. Subdivided 16x10 double-sided cloth mesh for realistic multi-octave GPU waving Algerian flags!
    {
        constexpr int NX = 16, NY = 10;
        std::vector<GpuVertex> fv;
        std::vector<uint32_t> fi;
        fv.reserve((NX + 1) * (NY + 1));
        fi.reserve(NX * NY * 6);
        for (int iy = 0; iy <= NY; ++iy)
        {
            const float v = static_cast<float>(iy) / NY;
            for (int ix = 0; ix <= NX; ++ix)
            {
                const float u = static_cast<float>(ix) / NX;
                // Hoist anchored at x=0 (u=0), fly toward +X (u=1), y in [0..1] (v=0 bottom -> tex v=1)
                fv.push_back({u, v, 0.0f, 0.0f, 0.0f, 1.0f, u, 1.0f - v, 1.0f, 1.0f, 1.0f, 1.0f});
            }
        }
        for (int iy = 0; iy < NY; ++iy)
        {
            for (int ix = 0; ix < NX; ++ix)
            {
                const uint32_t i00 = static_cast<uint32_t>(iy * (NX + 1) + ix);
                const uint32_t i10 = i00 + 1;
                const uint32_t i01 = i00 + (NX + 1);
                const uint32_t i11 = i01 + 1;
                fi.push_back(i00); fi.push_back(i10); fi.push_back(i11);
                fi.push_back(i00); fi.push_back(i11); fi.push_back(i01);
            }
        }
        batchAlgeriaFlag_ = UploadRawBatch(fv, fi);
        batchAlgeriaFlag_.texSlot = TEX_ALGERIA_FLAG;
        batchAlgeriaFlag_.matKind = 12.0f;
        batchAlgeriaFlag_.roughness = 0.82f;
        batchAlgeriaFlag_.metallic = 0.0f;
        batchAlgeriaFlag_.doubleSided = true;
        batchAlgeriaFlag_.baseLinear = {1.0f, 1.0f, 1.0f};
    }

    // 2. Crisp edge-to-edge front elevation UV quad for 'حانوت عمي عمر' (Hanout Ammi Omar)!
    {
        std::vector<GpuVertex> hv;
        std::vector<uint32_t> hi;
        AppendQuad(hv, hi,
                   {-0.5f, 0.0f, 0.0f}, { 0.5f, 0.0f, 0.0f},
                   { 0.5f, 1.0f, 0.0f}, {-0.5f, 1.0f, 0.0f},
                   {0.0f, 0.0f, 1.0f},
                   {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f},
                   {1.0f, 1.0f, 1.0f});
        batchHanoutFacade_ = UploadRawBatch(hv, hi);
        batchHanoutFacade_.texSlot = TEX_HANOUT_OMAR;
        batchHanoutFacade_.matKind = 7.0f;
        batchHanoutFacade_.roughness = 0.56f;
        batchHanoutFacade_.metallic = 0.0f;
        batchHanoutFacade_.baseLinear = {0.96f, 0.94f, 0.90f};
    }

    // Helper: ensure strict off-road & no-existing-building overlap placement (ZERO road barriers!)
    auto isSpotFree = [&](float x, float z, float radiusM, float roadMarginM) -> bool
    {
        if (x < -480.0f || x > 480.0f || z < -315.0f || z > 475.0f) return false;
        if (IsPointOnRoadAsphalt(x, z, roadMarginM)) return false;
        // Keep hero initial spawn (0, 46.5) & TMAX spawn (3.8, 40.5) & Maqam plinth (0, 0) spaciously open!
        if (x * x + z * z < 26.0f * 26.0f) return false;
        const float dxH = x - 0.0f, dzH = z - 46.5f;
        if (dxH * dxH + dzH * dzH < (radiusM + 6.5f) * (radiusM + 6.5f)) return false;
        for (const auto& ab : world_.GetStaticColliders())
        {
            if (x + radiusM > ab.min.x && x - radiusM < ab.max.x &&
                z + radiusM > ab.min.z && z - radiusM < ab.max.z)
                return false;
        }
        return true;
    };

    // Static batched geometry buckets (minimal draw calls, silky-smooth 60 FPS on Android!)
    std::vector<GpuVertex> vBrick, vWall, vClay, vConcrete, vMetal, vTrashDark, vTrashCol, vCurbRed, vCurbWht, vBlueTank;
    std::vector<GpuVertex> vShopAwning;
    std::vector<uint32_t>  iBrick, iWall, iClay, iConcrete, iMetal, iTrashDark, iTrashCol, iCurbRed, iCurbWht, iBlueTank;
    std::vector<uint32_t>  iShopAwning;
#if !defined(__ANDROID__)
    playingKids_.clear();
    kidPitches_.clear();
#endif

    const Vec3 cWhite{0.84f, 0.82f, 0.78f};
    const Vec3 cConc {0.42f, 0.41f, 0.39f};
    const Vec3 cConcD{0.28f, 0.28f, 0.27f};
    const Vec3 cRebar{0.22f, 0.13f, 0.09f};
    const Vec3 cSteel{0.62f, 0.65f, 0.69f};
    const Vec3 cGold {0.86f, 0.68f, 0.18f};
    const Vec3 cShut {0.14f, 0.28f, 0.20f};
    const Vec3 cDump {0.09f, 0.25f, 0.15f};
    const Vec3 cBag  {0.04f, 0.04f, 0.05f};
    const Vec3 cIron {0.14f, 0.14f, 0.16f};
    const Vec3 cRed  {0.64f, 0.08f, 0.08f};
    const Vec3 cWhtP {0.78f, 0.77f, 0.74f};
    const Vec3 cTank {0.06f, 0.28f, 0.68f};
    const Vec3 cYel  {0.78f, 0.60f, 0.07f};
    const Vec3 cCard {0.44f, 0.32f, 0.19f};
    const Vec3 cBotB {0.12f, 0.48f, 0.86f};
    const Vec3 cBotO {0.84f, 0.38f, 0.08f};
    const Vec3 cBotG {0.08f, 0.56f, 0.28f};

    // 3. Place 5 Authentic Interactive 'حانوت عمي عمر' (Hanout Ammi Omar) Corner Grocery Shops!
    //    Shop #0 sits right near spawn so player immediately discovers Ammi Omar + showcase bikes!
    struct ShopSeed { float x, z, yawDeg; int tag; };
    const ShopSeed shopSeeds[5] = {
        { -14.5f,  34.5f,  42.0f, 0 }, // #0 Riadh El Feth / Spawn Esplanade (steps from hero!)
        {-174.0f, -86.0f,  18.0f, 1 }, // #1 Bab El Oued — Trois Horloges
        {  92.0f, -24.0f, -90.0f, 2 }, // #2 Didouche Mourad — Centre Ville
        { 148.0f, 108.0f, 180.0f, 3 }, // #3 Belouizdad / El Hamma
        {-112.0f, 168.0f,  90.0f, 4 }, // #4 El Harrach / Les Dunes
    };
    for (int si = 0; si < 5; ++si)
    {
        float sx = shopSeeds[si].x;
        float sz = shopSeeds[si].z;
        // For #1..#4 nudge outward slightly if overlapping road or static collider
        if (si > 0 && !isSpotFree(sx, sz, 4.6f, 4.2f))
        {
            bool found = false;
            for (int ring = 1; ring <= 6 && !found; ++ring)
            {
                for (int a = 0; a < 8 && !found; ++a)
                {
                    const float ang = a * (Core::kTwoPi / 8.0f);
                    const float tx = sx + std::cos(ang) * (ring * 7.5f);
                    const float tz = sz + std::sin(ang) * (ring * 7.5f);
                    if (isSpotFree(tx, tz, 4.6f, 4.5f)) { sx = tx; sz = tz; found = true; }
                }
            }
        }
        const float sy = world_.SampleTerrainHeight(sx, sz);
        const float yaw = DegToRad(shopSeeds[si].yawDeg);
        const float cs = std::cos(yaw), sn = std::sin(yaw);
        const float w = 7.4f, d = 5.4f, h = 4.25f;
        hanoutShops_.push_back({{sx, sy, sz}, yaw, w, d, h, shopSeeds[si].tag});

        auto xf = [&](float lx, float ly, float lz) -> Vec3 {
            return {sx + lx * cs + lz * sn, sy + ly, sz - lx * sn + lz * cs};
        };

        // Main plastered concrete shop shell + raw red-brick upper parapet extension (classic Algiers hanout!)
        AppendBoxRaw(vWall,     iWall,     xf(0, h * 0.5f - 0.15f, 0), {w, h + 0.3f, d}, yaw, {0.92f, 0.89f, 0.83f});
        AppendBoxRaw(vConcrete, iConcrete, xf(0, h + 0.14f, 0), {w + 0.36f, 0.28f, d + 0.36f}, yaw, cConc);
        AppendBoxRaw(vBrick,    iBrick,    xf(0, h + 0.68f, -0.15f), {w - 0.25f, 0.82f, d - 0.35f}, yaw, cWhite);
        // Protruding rooftop rebar rods + blue water tank + satellite dish!
        for (int rx = -1; rx <= 1; rx += 2)
            for (int rz = -1; rz <= 1; rz += 2)
                AppendBoxRaw(vMetal, iMetal, xf(rx * (w * 0.42f), h + 1.55f, rz * (d * 0.38f)), {0.06f, 1.05f, 0.06f}, yaw, cRebar);
        AppendBoxRaw(vBlueTank, iBlueTank, xf(-w * 0.24f, h + 1.52f, -d * 0.18f), {1.12f, 1.18f, 1.12f}, yaw, cTank);
        // Concrete sidewalk apron pad in front of shop door + alternating Red/White Algerian curb border!
        AppendBoxRaw(vConcrete, iConcrete, xf(0, 0.06f, d * 0.5f + 1.35f), {w + 1.8f, 0.14f, 2.7f}, yaw, {0.52f, 0.50f, 0.47f});
        for (int ci = 0; ci < 8; ++ci)
        {
            const float cx = -((w + 1.6f) * 0.5f) + (ci + 0.5f) * ((w + 1.6f) / 8.0f);
            if (ci % 2 == 0) AppendBoxRaw(vCurbRed, iCurbRed, xf(cx, 0.11f, d * 0.5f + 2.72f), {1.08f, 0.20f, 0.24f}, yaw, cRed);
            else             AppendBoxRaw(vCurbWht, iCurbWht, xf(cx, 0.11f, d * 0.5f + 2.72f), {1.08f, 0.20f, 0.24f}, yaw, cWhtP);
        }
        // Layered 3D shop canopy: individual sun-faded panels, striped valance, fascia trim and metal brackets.
        // The textured sign stays on the wall; this separate mesh gives each hanout real depth and shadow-catching edges.
        const float canopyW = w * 0.68f;
        const float panelW = canopyW / 6.0f;
        const Vec3 shadeCream = SrgbColorToLin(ColorRGBA::FromSRGB8(224, 208, 174));
        const Vec3 shadeGreen = SrgbColorToLin(ColorRGBA::FromSRGB8(18, 106, 63));
        const Vec3 shadeRed = SrgbColorToLin(ColorRGBA::FromSRGB8(166, 42, 35));
        const Vec3 shadeAccent = ((si % 2) == 0) ? shadeGreen : shadeRed;
        for (int panel = 0; panel < 6; ++panel)
        {
            const float panelX = -canopyW * 0.5f + (panel + 0.5f) * panelW;
            const Vec3 cloth = ((panel + si) % 2 == 0) ? shadeCream : shadeAccent;
            AppendBoxRaw(vShopAwning, iShopAwning, xf(panelX, 3.03f, d * 0.5f + 0.84f),
                         {panelW * 0.98f, 0.052f, 0.82f}, yaw, cloth);
            AppendBoxRaw(vShopAwning, iShopAwning, xf(panelX, 2.82f, d * 0.5f + 1.245f),
                         {panelW * 0.98f, 0.30f, 0.085f}, yaw, cloth * 0.96f);
        }
        AppendBoxRaw(vShopAwning, iShopAwning, xf(0, 3.17f, d * 0.5f + 0.82f),
                     {canopyW + 0.10f, 0.075f, 0.10f}, yaw, SrgbColorToLin(ColorRGBA::FromSRGB8(42, 48, 43)));
        AppendBoxRaw(vMetal, iMetal, xf(-canopyW * 0.48f, 2.89f, d * 0.5f + 0.70f), {0.065f, 0.38f, 0.78f}, yaw, cIron);
        AppendBoxRaw(vMetal, iMetal, xf( canopyW * 0.48f, 2.89f, d * 0.5f + 0.70f), {0.065f, 0.38f, 0.78f}, yaw, cIron);
        // 3D Physical HAMOUD (yellow) & IFRI (blue) outdoor glass fridges beside the door!
        AppendBoxRaw(vTrashCol, iTrashCol, xf(-2.55f, 0.96f, d * 0.5f + 0.36f), {0.68f, 1.86f, 0.58f}, yaw, cYel);
        AppendBoxRaw(vBlueTank, iBlueTank, xf(-1.82f, 0.96f, d * 0.5f + 0.36f), {0.68f, 1.86f, 0.58f}, yaw, cBotB);
        // Stacked blue & yellow Algerian plastic produce crates + wooden khobz baguette crate!
        AppendBoxRaw(vBlueTank, iBlueTank, xf( 2.15f, 0.22f, d * 0.5f + 0.42f), {0.62f, 0.36f, 0.44f}, yaw, cBotB);
        AppendBoxRaw(vTrashCol, iTrashCol, xf( 2.15f, 0.56f, d * 0.5f + 0.40f), {0.60f, 0.32f, 0.42f}, yaw, cYel);
        AppendBoxRaw(vTrashCol, iTrashCol, xf( 2.82f, 0.28f, d * 0.5f + 0.42f), {0.58f, 0.46f, 0.42f}, yaw, cCard);
        // Sidewalk green wheelie trash bin beside the shop corner
        AppendBoxRaw(vTrashDark, iTrashDark, xf(w * 0.5f + 0.65f, 0.48f, d * 0.35f), {0.64f, 0.92f, 0.58f}, yaw, cDump);
        AppendBoxRaw(vTrashDark, iTrashDark, xf(w * 0.5f + 1.15f, 0.18f, d * 0.45f), {0.36f, 0.34f, 0.32f}, yaw + 0.5f, cBag);

        // v12.0.0 FIX: xf() uses RotateY(+yaw), so ResolveCircleBarriers requires -sn (AddBarrierObb with -yaw)!
        colliders_.push_back({sx, sz, cs, -sn, w * 0.5f + 0.24f, d * 0.5f + 0.24f});
    }

    // 3B. Park 3 Showcase Algerian Motorcycles right beside Hanout #0 (Driver 150, Coxi 115, Jockey 125!)
    if (!hanoutShops_.empty())
    {
        const auto& h0 = hanoutShops_[0];
        const float cs = std::cos(h0.yawRad), sn = std::sin(h0.yawRad);
        auto placeMoto = [&](float lx, float lz, float relYawDeg, int kind) {
            const float mx = h0.pos.x + lx * cs + lz * sn;
            const float mz = h0.pos.z - lx * sn + lz * cs;
            const float my = world_.SampleTerrainHeight(mx, mz);
            showcaseMotos_.push_back({{mx, my, mz}, h0.yawRad + DegToRad(relYawDeg), kind});
        };
        placeMoto(-5.6f, 3.6f,  26.0f, 1); // VMS Driver 150 (Metallic Orange RR)
        placeMoto(-7.3f, 2.7f,  18.0f, 2); // VMS Coxi 115   (Emerald & Cream Retro)
        placeMoto(-9.0f, 1.8f,  10.0f, 3); // VMS Jockey 125 (Cobalt Blue & Black)
    }

    // 4. 14 Monumental & Neighborhood Waving 3D Algerian Flags (exact 3:2 proportion!)
    struct FlagSeed { float x, z, poleH, w, h, yawDeg, phase; };
    const FlagSeed flagSeeds[14] = {
        { -16.0f,  18.0f, 15.5f, 4.5f, 3.0f,  25.0f, 0.0f }, // Monumental Maqam Esplanade West (visible on spawn!)
        {  16.0f,  18.0f, 15.5f, 4.5f, 3.0f,  28.0f, 1.4f }, // Monumental Maqam Esplanade East (visible on spawn!)
        { -19.5f,  37.5f, 11.0f, 3.3f, 2.2f,  22.0f, 2.6f }, // Right next to Hanout Ammi Omar #0!
        {   0.0f, -34.0f, 18.0f, 5.4f, 3.6f,  30.0f, 0.8f }, // Grand Belvedere overlooking Algiers Bay!
        { -92.0f, -68.0f, 13.0f, 3.9f, 2.6f,  24.0f, 3.1f }, // Place Audin / Centre
        {-184.0f, -94.0f, 13.5f, 4.2f, 2.8f,  20.0f, 4.2f }, // Bab El Oued — Trois Horloges
        {  84.0f, -32.0f, 12.5f, 3.6f, 2.4f,  26.0f, 5.0f }, // Didouche Mourad
        {  18.0f,-225.0f, 16.5f, 4.8f, 3.2f,  18.0f, 1.9f }, // Port d'Alger Waterfront
        { 140.0f, 114.0f, 12.5f, 3.6f, 2.4f,  29.0f, 2.2f }, // Belouizdad / El Hamma
        {-122.0f, 162.0f, 12.5f, 3.6f, 2.4f,  21.0f, 3.8f }, // El Harrach / Les Dunes
        {-255.0f,  42.0f, 13.0f, 3.9f, 2.6f,  25.0f, 4.7f }, // Climat de France
        { 225.0f, -95.0f, 13.5f, 3.9f, 2.6f,  22.0f, 0.5f }, // Hussein Dey / Ruisseau
        {  58.0f, 210.0f, 13.0f, 3.9f, 2.6f,  27.0f, 1.1f }, // Kouba Heights
        {-155.0f,-210.0f, 14.0f, 4.2f, 2.8f,  19.0f, 5.6f }, // Casbah / Marine
    };
    for (const auto& fs : flagSeeds)
    {
        float fx = fs.x, fz = fs.z;
        if (IsPointOnRoadAsphalt(fx, fz, 2.2f)) { fx += 8.0f; fz += 6.0f; }
        const float fy = world_.SampleTerrainHeight(fx, fz);
        algeriaFlags_.push_back({{fx, fy, fz}, fs.poleH, fs.w, fs.h, DegToRad(fs.yawDeg), fs.phase});
        // Solid concrete octagonal base pedestal + tapered brushed stainless flagpole + gold finial ball!
        AppendBoxRaw(vConcrete, iConcrete, {fx, fy + 0.42f, fz}, {1.25f, 0.88f, 1.25f}, 0.0f, cConc);
        AppendBoxRaw(vConcrete, iConcrete, {fx, fy + 0.92f, fz}, {0.86f, 0.22f, 0.86f}, 0.78f, cConcD);
        AppendBoxRaw(vMetal,    iMetal,    {fx, fy + fs.poleH * 0.5f, fz}, {0.14f, fs.poleH, 0.14f}, 0.0f, cSteel);
        AppendBoxRaw(vTrashCol, iTrashCol, {fx, fy + fs.poleH + 0.18f, fz}, {0.28f, 0.28f, 0.28f}, 0.78f, cGold);
    }

    // 4B. v13.0.0: Mount REAL GPU-waving embroidered T_Algeria_Flag_Cloth_D.jpg flags onto Maqam Echahid's
    //     10 outer + 6 inner poles, ALL 3 DGSN Police Stations, and Djamaa el Djazair's courtyard (ZERO red-dot flags!)
    {
        const float maqY = world_.SampleTerrainHeight(0.0f, 0.0f);
        for (int i = 0; i < 12; ++i)
        {
            const float ang = DegToRad(i * 30.0f + 15.0f);
            const float deg = std::fmod(i * 30.0f + 15.0f, 120.0f);
            if (std::abs(deg - 90.0f) < 18.0f) continue;
            algeriaFlags_.push_back({{std::cos(ang) * 40.4f, maqY, std::sin(ang) * 40.4f},
                                     13.0f, 3.0f, 2.0f, DegToRad(26.0f), i * 0.65f});
        }
        for (int f = 0; f < 6; ++f)
        {
            const float fa = DegToRad(f * 60.0f + 30.0f);
            algeriaFlags_.push_back({{std::cos(fa) * 26.5f, maqY, std::sin(fa) * 26.5f},
                                     13.55f, 3.45f, 2.30f, DegToRad(24.0f), f * 1.15f + 0.3f});
        }
        // DGSN HQ (56, 18, yaw=-105 deg) + extra DGSN district police station front masts (local {8.4, 0, 7.8})
        auto addStationFlag = [&](float sx, float sz, float syaw, float ph)
        {
            const float cs = std::cos(syaw), sn = std::sin(syaw);
            const float fx = sx + 8.4f * cs + 7.8f * sn;
            const float fz = sz - 8.4f * sn + 7.8f * cs;
            algeriaFlags_.push_back({{fx, world_.SampleTerrainHeight(sx, sz), fz}, 9.9f, 3.0f, 2.0f, DegToRad(22.0f), ph});
        };
        addStationFlag(56.0f, 18.0f, DegToRad(-105.0f), 0.9f);
        for (size_t di = 0; di < extraDgsnStations_.size(); ++di)
            addStationFlag(extraDgsnStations_[di].pos.x, extraDgsnStations_[di].pos.z, extraDgsnStations_[di].yaw, 2.1f + di * 1.3f);
        // Djamaa el Djazair twin monumental courtyard flags!
        if constexpr (kMosquesEnabled)
        {
            const float djY = std::max(2.2f, world_.SampleTerrainHeight(245.0f, -255.0f));
            for (int side = -1; side <= 1; side += 2)
            {
                const float fx = 245.0f + side * 24.5f, fz = -219.5f;
                algeriaFlags_.push_back({{fx, djY + 0.6f, fz}, 16.5f, 4.8f, 3.2f, DegToRad(20.0f), side > 0 ? 0.4f : 2.2f});
                AppendBoxRaw(vConcrete, iConcrete, {fx, djY + 1.0f, fz}, {1.35f, 0.85f, 1.35f}, 0.0f, cConc);
                AppendBoxRaw(vMetal,    iMetal,    {fx, djY + 8.8f, fz}, {0.16f, 16.5f, 0.16f}, 0.0f, cSteel);
                AppendBoxRaw(vTrashCol, iTrashCol, {fx, djY + 17.2f,fz}, {0.30f, 0.30f, 0.30f}, 0.78f, cGold);
            }
        }
    }

    // 5. v17.0.0: PHOTOREALISTIC ALGIERS APARTMENTS & NEIGHBORHOOD HOUSES (ZERO cartoonish boxes, ZERO neon laundry,
    //    ZERO shiny blue roof cubes, ZERO floating rebar needles! Real reflective/night-lit glass windows, louvered
    //    Mediterranean shutters, stone cornices, deep -4.2m hillside foundations & MASSIVE MCA 1921 skyline murals!)
    std::vector<GpuVertex> vWinGlass;
    std::vector<uint32_t>  iWinGlass;
    const Vec3 cWinGlass{0.16f, 0.22f, 0.28f};
    const Vec3 cShutterBlue{0.22f, 0.34f, 0.42f};
    const Vec3 cShutterGreen{0.20f, 0.36f, 0.28f};
    const Vec3 cSill{0.82f, 0.79f, 0.72f};
    const Vec3 cRoofTankGrey{0.44f, 0.46f, 0.49f};
    (void)cRebar;
    (void)cTank;

    // 5A. 4 PROMINENT ICONIC ALGIERS SKYLINE APARTMENT BLOCKS BEARING HUGE AUTHENTIC MCA 1921 WALL MURALS!
    //     Positioned cleanly in the panoramic view around Maqam Echahid (North-West, North-East, South-West, South-East)
    //     so players immediately see realistic Bab El Oued / El Madania tall apartment blocks with crisp MCA murals!
    {
        struct McaTower { float x, z, bw, bd, yawDeg; int floors, texSlot; };
        const McaTower towers[4] = {
            { -64.0f, -86.0f, 16.5f, 12.0f,   18.0f, 6, TEX_CLUB_MURAL_1 }, // Iconic NW skyline block facing player spawn (+Z)!
            {  66.0f, -88.0f, 15.8f, 12.0f,  -18.0f, 6, TEX_CLUB_MURAL_2 }, // Iconic NE skyline block facing player spawn (+Z)!
            { -72.0f,  98.0f, 15.6f, 11.4f,  156.0f, 5, TEX_CLUB_MURAL_1 }, // Iconic SW El Madania block facing plaza!
            {  70.0f,  96.0f, 15.2f, 11.2f, -158.0f, 5, TEX_CLUB_MURAL_2 }, // Iconic SE Belouizdad block facing plaza!
        };
        for (int ti = 0; ti < 4; ++ti)
        {
            const auto& tw = towers[ti];
            float tx = tw.x, tz = tw.z;
            // Nudge off any asphalt road if necessary so zero tower touches a street
            for (int tryN = 0; tryN < 8 && IsPointOnRoadAsphalt(tx, tz, std::max(tw.bw, tw.bd) * 0.56f + 2.5f); ++tryN)
            {
                tx += (tw.x < 0.0f ? -7.5f : 7.5f);
                tz += (tw.z < 0.0f ? -5.0f : 5.0f);
            }
            const float ty = world_.SampleTerrainHeight(tx, tz);
            if (ty < 2.0f) continue;
            const float yaw = DegToRad(tw.yawDeg);
            const float cs = std::cos(yaw), sn = std::sin(yaw);
            auto txf = [&](float lx, float ly, float lz) -> Vec3 {
                return {tx + lx * cs + lz * sn, ty + ly, tz - lx * sn + lz * cs};
            };
            const float fh = 3.25f;
            const float th = tw.floors * fh;
            const Vec3 creamTint = (ti % 2 == 0) ? Vec3{0.93f, 0.90f, 0.84f} : Vec3{0.90f, 0.86f, 0.79f};

            // Deep grounded limestone apartment mass (-5.0m into hillside so zero slope floating!)
            AppendBoxRaw(vWall, iWall, txf(0.0f, th * 0.5f - 2.5f, 0.0f), {tw.bw, th + 5.0f, tw.bd}, yaw, creamTint);
            // Architectural stone base plinth & cornice bands
            AppendBoxRaw(vConcrete, iConcrete, txf(0.0f, 1.45f, 0.0f), {tw.bw + 0.34f, 3.1f, tw.bd + 0.34f}, yaw, {0.72f, 0.70f, 0.66f});
            for (int fl = 1; fl <= tw.floors; ++fl)
                AppendBoxRaw(vConcrete, iConcrete, txf(0.0f, fl * fh, 0.0f), {tw.bw + 0.36f, 0.28f, tw.bd + 0.36f}, yaw, cConc);
            // Roof parapet walls & rooftop concrete penthouse stairhouse ('سطح العمارة')
            AppendBoxRaw(vWall, iWall, txf(0.0f, th + 0.62f,  tw.bd * 0.47f), {tw.bw, 1.15f, 0.36f}, yaw, creamTint);
            AppendBoxRaw(vWall, iWall, txf(0.0f, th + 0.62f, -tw.bd * 0.47f), {tw.bw, 1.15f, 0.36f}, yaw, creamTint);
            AppendBoxRaw(vWall, iWall, txf( tw.bw * 0.47f, th + 0.62f, 0.0f), {0.36f, 1.15f, tw.bd}, yaw, creamTint);
            AppendBoxRaw(vWall, iWall, txf(-tw.bw * 0.47f, th + 0.62f, 0.0f), {0.36f, 1.15f, tw.bd}, yaw, creamTint);
            AppendBoxRaw(vConcrete, iConcrete, txf(-tw.bw * 0.20f, th + 1.45f, -tw.bd * 0.14f), {4.4f, 2.7f, 3.6f}, yaw, cConc);
            AppendBoxRaw(vBlueTank, iBlueTank, txf( tw.bw * 0.28f, th + 0.90f, -tw.bd * 0.22f), {1.15f, 1.15f, 1.15f}, yaw, cRoofTankGrey);
            // Crisp side-facade reflective windows with stone sills & Haussmann shutters (keeps front +Z gable solid for the huge MCA mural!)
            for (int fl = 1; fl < tw.floors; ++fl)
            {
                const float wy = fl * fh + 1.62f;
                for (int wz = -1; wz <= 1; ++wz)
                {
                    const float pz = wz * (tw.bd * 0.29f);
                    for (int sx = -1; sx <= 1; sx += 2)
                    {
                        AppendBoxRaw(vWinGlass, iWinGlass, txf(sx * (tw.bw * 0.504f), wy, pz), {0.10f, 1.68f, 1.28f}, yaw, cWinGlass);
                        AppendBoxRaw(vConcrete, iConcrete, txf(sx * (tw.bw * 0.512f), wy - 0.88f, pz), {0.22f, 0.12f, 1.48f}, yaw, cSill);
                        AppendBoxRaw(vTrashCol, iTrashCol, txf(sx * (tw.bw * 0.508f), wy, pz - 0.78f), {0.07f, 1.66f, 0.28f}, yaw, (ti % 2 == 0) ? cShutterBlue : cShutterGreen);
                        AppendBoxRaw(vTrashCol, iTrashCol, txf(sx * (tw.bw * 0.508f), wy, pz + 0.78f), {0.07f, 1.66f, 0.28f}, yaw, (ti % 2 == 0) ? cShutterBlue : cShutterGreen);
                    }
                }
                // Rear -Z facade windows + wrought-iron balcony railing
                for (int wx = -1; wx <= 1; ++wx)
                {
                    const float px = wx * (tw.bw * 0.29f);
                    AppendBoxRaw(vWinGlass, iWinGlass, txf(px, wy, -tw.bd * 0.504f), {1.35f, 1.68f, 0.10f}, yaw, cWinGlass);
                    AppendBoxRaw(vConcrete, iConcrete, txf(px, wy - 0.88f, -tw.bd * 0.512f), {1.56f, 0.12f, 0.22f}, yaw, cSill);
                }
            }
            // Top-floor row of small windows above the mural + dark rolled shop shutters on ground floor
            for (int wx = -2; wx <= 2; ++wx)
            {
                AppendBoxRaw(vWinGlass, iWinGlass, txf(wx * (tw.bw * 0.18f), (tw.floors - 1) * fh + 1.72f, tw.bd * 0.504f),
                             {1.22f, 1.38f, 0.10f}, yaw, cWinGlass);
            }
            AppendBoxRaw(vMetal, iMetal, txf(-tw.bw * 0.24f, 1.35f, tw.bd * 0.51f), {3.1f, 2.55f, 0.14f}, yaw, cShut);
            AppendBoxRaw(vMetal, iMetal, txf( tw.bw * 0.24f, 1.35f, tw.bd * 0.51f), {3.1f, 2.55f, 0.14f}, yaw, cShut);
            // MASSIVE FULL-FACADE AUTHENTIC ALGERIAN MCA 1921 WALL MURAL facing directly toward Maqam Echahid!
            const float mw = (tw.texSlot == TEX_CLUB_MURAL_1) ? (tw.bw * 0.88f) : (tw.bw * 0.76f);
            const float mh = (tw.texSlot == TEX_CLUB_MURAL_1) ? (mw * 0.56f)    : (mw * 0.86f);
            const float my = 3.4f + mh * 0.52f;
            houmaSigns_.push_back({txf(0.0f, my, tw.bd * 0.5f + 0.12f), yaw, mw, mh, tw.texSlot});
            colliders_.push_back({tx, tz, cs, -sn, tw.bw * 0.5f + 0.30f, tw.bd * 0.5f + 0.30f});
        }
    }

    Core::DeterministicRng rng(9001616u);
    int yajourBuilt = 0;
    // Authentic desaturated sunlit Algiers coastal architecture palette (ZERO flat cartoon/pastel colors!)
    const Vec3 houseTints[6] = {
        {0.93f, 0.90f, 0.84f}, // Classic Haussmann Algiers cream limestone
        {0.90f, 0.86f, 0.79f}, // Warm sunlit Bab El Oued travertine
        {0.89f, 0.82f, 0.74f}, // Aged Casbah sandstone stucco
        {0.91f, 0.90f, 0.86f}, // Soft whitewashed lime plaster
        {0.88f, 0.83f, 0.78f}, // Weathered muted terracotta brick
        {0.86f, 0.85f, 0.82f}, // Coastal weathered stone-grey
    };
    for (int attempt = 0; attempt < 1150 && yajourBuilt < 92; ++attempt)
    {
        const float ang = rng.Range(0.0f, Core::kTwoPi);
        const float rad = (yajourBuilt < 30) ? rng.Range(56.0f, 210.0f) : rng.Range(88.0f, 415.0f);
        const float bx = std::cos(ang) * rad;
        const float bz = std::sin(ang) * rad + 20.0f;
        // Keep Djamaa el Djazair esplanade (245, -255) & Ketchaoua (-165, -238) spaciously clear!
        if (LengthXZ(Vec3{bx - 245.0f, 0.0f, bz + 255.0f}) < 64.0f) continue;
        if (LengthXZ(Vec3{bx + 165.0f, 0.0f, bz + 238.0f}) < 34.0f) continue;
        const float bw = rng.Range(8.6f, 14.4f);
        const float bd = rng.Range(7.6f, 11.8f);
        const float br = std::max(bw, bd) * 0.58f;
        if (!isSpotFree(bx, bz, br + 1.8f, br + 3.2f)) continue;
        bool clash = false;
        for (const auto& c : colliders_)
        {
            if (std::abs(bx - c.cx) < (br + c.hx + 1.9f) && std::abs(bz - c.cz) < (br + c.hz + 1.9f))
            { clash = true; break; }
        }
        if (clash) continue;

        const float by = world_.SampleTerrainHeight(bx, bz);
        if (by < 1.8f) continue;
        const float yaw = static_cast<float>(static_cast<int>(rng.Range(0.0f, 4.0f))) * Core::kHalfPi + rng.Range(-0.06f, 0.06f);
        const float cs = std::cos(yaw), sn = std::sin(yaw);
        // Favor realistic plastered limestone/stucco Algiers facades over raw red boxes for refined skyline!
        const int style = (yajourBuilt % 5 == 0) ? 0 : ((yajourBuilt % 4 == 2) ? 2 : 3);
        const int floors = (attempt % 4 == 0) ? 5 : ((attempt % 3 == 0) ? 4 : 3);
        const float fh = 3.16f;
        const float totalH = floors * fh;
        const Vec3 tint = houseTints[yajourBuilt % 6];
        const Vec3 shutterCol = ((yajourBuilt & 1) == 0) ? cShutterBlue : cShutterGreen;
        auto xf = [&](float lx, float ly, float lz) -> Vec3 {
            return {bx + lx * cs + lz * sn, by + ly, bz - lx * sn + lz * cs};
        };

        // Main exterior body with DEEP -4.2m foundation skirt into hillside slopes (ZERO floating distant houses!)
        if (style == 2)
            AppendBoxRaw(vClay, iClay, xf(0, totalH * 0.5f - 2.1f, 0), {bw, totalH + 4.2f, bd}, yaw, tint);
        else if (style == 0)
            AppendBoxRaw(vBrick, iBrick, xf(0, totalH * 0.5f - 2.1f, 0), {bw, totalH + 4.2f, bd}, yaw, tint);
        else
            AppendBoxRaw(vWall, iWall, xf(0, totalH * 0.5f - 2.1f, 0), {bw, totalH + 4.2f, bd}, yaw, tint);

        // Realistic ground-floor rusticated stone plinth & horizontal molded concrete cornice bands
        AppendBoxRaw(vConcrete, iConcrete, xf(0, fh * 0.46f - 0.4f, 0), {bw + 0.16f, fh + 0.6f, bd + 0.16f}, yaw, {0.75f, 0.72f, 0.67f});
        for (int fl = 1; fl <= floors; ++fl)
            AppendBoxRaw(vConcrete, iConcrete, xf(0, fl * fh, 0), {bw + 0.28f, 0.24f, bd + 0.28f}, yaw, cConc);
        // Refined corner architectural pilasters (ZERO spiky rebar wires poking into the sky!)
        for (int cx = -1; cx <= 1; cx += 2)
        {
            for (int cz = -1; cz <= 1; cz += 2)
            {
                AppendBoxRaw(vConcrete, iConcrete, xf(cx * (bw * 0.495f), totalH * 0.5f, cz * (bd * 0.495f)),
                             {0.42f, totalH + 0.24f, 0.42f}, yaw, cConcD);
            }
        }
        // Full 4-sided realistic rooftop parapet coping + terrace stairhouse ('سطح') + subtle matte-grey water tank!
        auto& pV = (style == 2) ? vClay : ((style == 0) ? vBrick : vWall);
        auto& pI = (style == 2) ? iClay : ((style == 0) ? iBrick : iWall);
        AppendBoxRaw(pV, pI, xf(0, totalH + 0.48f,  bd * 0.47f), {bw, 0.88f, 0.28f}, yaw, tint);
        AppendBoxRaw(pV, pI, xf(0, totalH + 0.48f, -bd * 0.47f), {bw, 0.88f, 0.28f}, yaw, tint);
        AppendBoxRaw(pV, pI, xf( bw * 0.47f, totalH + 0.48f, 0), {0.28f, 0.88f, bd}, yaw, tint);
        AppendBoxRaw(pV, pI, xf(-bw * 0.47f, totalH + 0.48f, 0), {0.28f, 0.88f, bd}, yaw, tint);
        if ((yajourBuilt % 2) == 0)
            AppendBoxRaw(vConcrete, iConcrete, xf(-bw * 0.18f, totalH + 1.15f, -bd * 0.16f), {3.1f, 2.2f, 2.6f}, yaw, cConc);
        if ((yajourBuilt % 3) == 0)
            AppendBoxRaw(vBlueTank, iBlueTank, xf(bw * 0.24f, totalH + 0.68f, bd * 0.16f), {0.95f, 0.92f, 0.95f}, yaw, cRoofTankGrey);

        // Realistic reflective/night-lit Algiers apartment windows with stone sills & Mediterranean louvered shutters!
        const int winCols = (bw >= 11.4f) ? 3 : 2;
        for (int fl = 1; fl < floors; ++fl)
        {
            const float wy = fl * fh + 1.58f;
            for (int wi = 0; wi < winCols; ++wi)
            {
                const float frac = (winCols == 3) ? (static_cast<float>(wi - 1) * 0.30f) : ((wi == 0 ? -0.25f : 0.25f));
                const float wx = frac * bw;
                for (int sz = -1; sz <= 1; sz += 2)
                {
                    AppendBoxRaw(vWinGlass, iWinGlass, xf(wx, wy, sz * (bd * 0.504f)), {1.28f, 1.56f, 0.10f}, yaw, cWinGlass);
                    AppendBoxRaw(vConcrete, iConcrete, xf(wx, wy - 0.84f, sz * (bd * 0.512f)), {1.48f, 0.11f, 0.22f}, yaw, cSill);
                    AppendBoxRaw(vConcrete, iConcrete, xf(wx, wy + 0.83f, sz * (bd * 0.510f)), {1.46f, 0.10f, 0.18f}, yaw, cSill);
                    AppendBoxRaw(vTrashCol, iTrashCol, xf(wx - 0.76f, wy, sz * (bd * 0.507f)), {0.24f, 1.54f, 0.06f}, yaw, shutterCol);
                    AppendBoxRaw(vTrashCol, iTrashCol, xf(wx + 0.76f, wy, sz * (bd * 0.507f)), {0.24f, 1.54f, 0.06f}, yaw, shutterCol);
                }
            }
            // Side facade windows on -X (leave +X clean when carrying an authentic MCA mural!)
            const bool hasMural = (yajourBuilt % 4 == 0) && bd >= 7.6f;
            for (int wz = -1; wz <= 1; wz += 2)
            {
                AppendBoxRaw(vWinGlass, iWinGlass, xf(-bw * 0.504f, wy, wz * bd * 0.24f), {0.10f, 1.50f, 1.18f}, yaw, cWinGlass);
                if (!hasMural)
                    AppendBoxRaw(vWinGlass, iWinGlass, xf( bw * 0.504f, wy, wz * bd * 0.24f), {0.10f, 1.50f, 1.18f}, yaw, cWinGlass);
            }
            // Subtle exterior AC condenser unit
            if (fl == 1)
                AppendBoxRaw(vCurbWht, iCurbWht, xf(bw * 0.39f, wy - 0.62f, bd * 0.525f), {0.62f, 0.44f, 0.24f}, yaw, {0.76f, 0.74f, 0.69f});
        }
        // Refined wrought-iron Algerian apartment balcony slab + handrail on upper floors (ZERO neon cartoon laundry!)
        for (int fl = 1; fl < floors; fl += 2)
        {
            const float balY = fl * fh + 0.08f;
            AppendBoxRaw(vConcrete, iConcrete, xf(0.0f, balY, bd * 0.5f + 0.48f), {bw * 0.62f, 0.15f, 0.96f}, yaw, cConcD);
            AppendBoxRaw(vMetal, iMetal, xf(0.0f, balY + 0.78f, bd * 0.5f + 0.92f), {bw * 0.62f, 0.055f, 0.055f}, yaw, cIron);
            for (int ri = -4; ri <= 4; ++ri)
            {
                AppendBoxRaw(vMetal, iMetal, xf(ri * bw * 0.072f, balY + 0.42f, bd * 0.5f + 0.92f), {0.032f, 0.72f, 0.032f}, yaw, cIron);
            }
        }
        // Ground-floor authentic Algerian shopfronts & cafés + large weathered MCA 1921 side gable murals!
        if (houmaSigns_.size() < 56 && bw >= 8.2f && (yajourBuilt % 3 != 2))
        {
            const Vec3 sPos = xf(0.0f, 1.68f, bd * 0.5f + 0.095f);
            const int sTex = ((yajourBuilt & 1) == 0) ? TEX_HOUMA_SIGNS_1 : TEX_HOUMA_SIGNS_2;
            houmaSigns_.push_back({sPos, yaw, std::min(bw * 0.84f, 7.6f), 3.18f, sTex});
        }
        if (houmaSigns_.size() < 86 && (yajourBuilt % 4 == 0) && bd >= 7.6f)
        {
            const float mW = std::min(bd * 0.82f, 8.6f);
            const int mTex = ((yajourBuilt % 8) == 0) ? TEX_CLUB_MURAL_1 : TEX_CLUB_MURAL_2;
            const float mH = (mTex == TEX_CLUB_MURAL_1) ? (mW * 0.56f) : (mW * 0.78f);
            const Vec3 mPos = xf(bw * 0.5f + 0.105f, std::min(totalH * 0.54f, 3.2f + mH * 0.5f), 0.0f);
            houmaSigns_.push_back({mPos, yaw + Core::kHalfPi, mW, mH, mTex});
        }
        AppendBoxRaw(vMetal, iMetal, xf(-bw * 0.22f, 1.32f, bd * 0.51f), {2.65f, 2.52f, 0.12f}, yaw, cShut);
        AppendBoxRaw(vMetal, iMetal, xf( bw * 0.24f, 1.22f, bd * 0.51f), {1.25f, 2.34f, 0.12f}, yaw, cIron);

        colliders_.push_back({bx, bz, cs, -sn, bw * 0.5f + 0.24f, bd * 0.5f + 0.24f});
        ++yajourBuilt;
    }

    // 6. Authentic Weathered Peeling Plaster Algerian Street Compound Walls ('أسوار الحومة') +
    //    Municipal Wheelie Dumpsters, Tied Garbage Bags ('نفايات'), Crushed Boxes & Bottles,
    //    Red-White Painted Algerian Curbs & Flush Cast-Iron Sewer Manholes! (ZERO road barriers!)
    int wallBuilt = 0, trashClusters = 0, manholes = 0, curbRuns = 0;
    for (const auto& road : world_.GetRoads())
    {
        if (road.waypoints.size() < 2) continue;
        for (size_t pi = 0; pi + 1 < road.waypoints.size(); ++pi)
        {
            const float halfW = road.waypoints[pi].halfWidthM;
            const Vec2 a{road.waypoints[pi].pos.x, road.waypoints[pi].pos.z};
            const Vec2 b{road.waypoints[pi + 1].pos.x, road.waypoints[pi + 1].pos.z};
            const float dx = b.x - a.x, dz = b.y - a.y;
            const float segLen = std::sqrt(dx * dx + dz * dz);
            if (segLen < 8.0f) continue;
            const Vec2 fwd{dx / segLen, dz / segLen};
            const Vec2 rgt{-fwd.y, fwd.x};
            const float yaw = std::atan2(fwd.x, fwd.y);

            // A) Flush cast-iron sewer manholes embedded cleanly along road shoulder (+0.025m, drivable!)
            if (manholes < 52 && (pi % 2 == 0))
            {
                const float mx = a.x + fwd.x * (segLen * 0.45f) + rgt.x * (halfW - 1.35f) * ((pi % 4 == 0) ? 1.0f : -1.0f);
                const float mz = a.y + fwd.y * (segLen * 0.45f) + rgt.y * (halfW - 1.35f) * ((pi % 4 == 0) ? 1.0f : -1.0f);
                const float my = world_.SampleTerrainHeight(mx, mz) + 0.035f;
                AppendBoxRaw(vTrashDark, iTrashDark, {mx, my, mz}, {0.78f, 0.04f, 0.78f}, yaw, cIron);
                AppendBoxRaw(vTrashDark, iTrashDark, {mx, my + 0.005f, mz}, {0.78f, 0.04f, 0.78f}, yaw + 0.785f, cIron);
                ++manholes;
            }

            // B) Painted alternating Red & White Algerian curbs along sidewalk shoulders (strictly outside lanes!)
            if (curbRuns < 72 && segLen >= 10.0f)
            {
                const float side = (pi % 4 == 0) ? 1.0f : -1.0f;
                const float off = halfW + 0.62f;
                for (int ci = 0; ci < 6; ++ci)
                {
                    const float t = 2.0f + ci * 1.45f;
                    if (t > segLen - 2.0f) break;
                    const float cx = a.x + fwd.x * t + rgt.x * off * side;
                    const float cz = a.y + fwd.y * t + rgt.y * off * side;
                    if (IsPointOnRoadAsphalt(cx, cz, 0.05f)) continue;
                    const float cy = world_.SampleTerrainHeight(cx, cz) + 0.11f;
                    if (ci % 2 == 0) AppendBoxRaw(vCurbRed, iCurbRed, {cx, cy, cz}, {0.26f, 0.22f, 1.42f}, yaw, cRed);
                    else             AppendBoxRaw(vCurbWht, iCurbWht, {cx, cy, cz}, {0.26f, 0.22f, 1.42f}, yaw, cWhtP);
                }
                ++curbRuns;
            }

            // C) Authentic sidewalk litter clusters ('وسخ'): municipal green dumpster + black garbage bags + boxes + bottles!
            if (trashClusters < 88)
            {
                const float side = ((trashClusters & 1) == 0) ? 1.0f : -1.0f;
                const float off = halfW + 2.35f;
                const float tx = a.x + fwd.x * (segLen * 0.55f) + rgt.x * off * side;
                const float tz = a.y + fwd.y * (segLen * 0.55f) + rgt.y * off * side;
                if (isSpotFree(tx, tz, 1.2f, 1.25f))
                {
                    const float ty = world_.SampleTerrainHeight(tx, tz);
                    // Green/grey Algerian municipal wheelie dumpster every 2nd cluster
                    if ((trashClusters % 2) == 0)
                    {
                        AppendBoxRaw(vTrashDark, iTrashDark, {tx, ty + 0.52f, tz}, {0.82f, 0.98f, 1.28f}, yaw, cDump);
                        AppendBoxRaw(vTrashDark, iTrashDark, {tx, ty + 1.04f, tz}, {0.86f, 0.10f, 1.32f}, yaw + 0.06f, cBag);
                    }
                    // 3-5 tied black garbage bags clustered neatly beside curb/dumpster
                    const int nBags = 3 + (trashClusters % 3);
                    for (int bi = 0; bi < nBags; ++bi)
                    {
                        const float bx = tx + rng.Range(-1.15f, 1.15f);
                        const float bz = tz + rng.Range(-1.15f, 1.15f);
                        if (IsPointOnRoadAsphalt(bx, bz, 0.4f)) continue;
                        const float by = world_.SampleTerrainHeight(bx, bz);
                        const float bs = rng.Range(0.28f, 0.46f);
                        AppendBoxRaw(vTrashDark, iTrashDark, {bx, by + bs * 0.45f, bz}, {bs, bs * 0.92f, bs * 0.95f}, rng.Range(0.0f, 3.14f), cBag);
                        AppendBoxRaw(vTrashDark, iTrashDark, {bx, by + bs * 0.96f, bz}, {bs * 0.36f, bs * 0.24f, bs * 0.36f}, rng.Range(0.0f, 3.14f), cBag);
                    }
                    // Flattened discarded cardboard boxes + scattered miniature plastic bottles (Ifri/Ramy/Hamoud)
                    for (int ki = 0; ki < 2; ++ki)
                    {
                        const float kx = tx + rng.Range(-1.8f, 1.8f);
                        const float kz = tz + rng.Range(-1.8f, 1.8f);
                        if (IsPointOnRoadAsphalt(kx, kz, 0.4f)) continue;
                        const float ky = world_.SampleTerrainHeight(kx, kz);
                        AppendBoxRaw(vTrashCol, iTrashCol, {kx, ky + 0.09f, kz}, {rng.Range(0.42f, 0.68f), rng.Range(0.08f, 0.26f), rng.Range(0.36f, 0.56f)}, rng.Range(0.0f, 3.14f), cCard);
                    }
                    for (int li = 0; li < 4; ++li)
                    {
                        const float lx = tx + rng.Range(-2.3f, 2.3f);
                        const float lz = tz + rng.Range(-2.3f, 2.3f);
                        if (IsPointOnRoadAsphalt(lx, lz, 0.3f)) continue;
                        const float ly = world_.SampleTerrainHeight(lx, lz);
                        const Vec3 bc = (li == 0) ? cBotB : (li == 1 ? cBotO : (li == 2 ? cBotG : cWhtP));
                        AppendBoxRaw(vTrashCol, iTrashCol, {lx, ly + 0.055f, lz}, {0.09f, 0.09f, 0.26f}, rng.Range(0.0f, 3.14f), bc);
                    }
                    ++trashClusters;
                }
            }

            // D) Weathered peeling plaster & authentic Algerian mud/clay ('الطينات جزائرية') street compound walls + club murals!
            if (wallBuilt < 52 && segLen >= 14.0f && (pi % 2 == 0))
            {
                const float side = ((wallBuilt & 1) == 0) ? 1.0f : -1.0f;
                const float off = halfW + 5.2f;
                const float wx = a.x + fwd.x * (segLen * 0.5f) + rgt.x * off * side;
                const float wz = a.y + fwd.y * (segLen * 0.5f) + rgt.y * off * side;
                const float wLen = rng.Range(7.5f, 12.5f);
                const float wH   = rng.Range(2.15f, 3.05f);
                if (isSpotFree(wx, wz, wLen * 0.45f, 3.6f))
                {
                    const float wy = world_.SampleTerrainHeight(wx, wz);
                    if (wallBuilt % 2 == 0)
                        AppendBoxRaw(vClay, iClay, {wx, wy + wH * 0.5f - 0.35f, wz}, {0.38f, wH + 0.7f, wLen}, yaw, {0.96f, 0.92f, 0.86f});
                    else
                        AppendBoxRaw(vWall, iWall, {wx, wy + wH * 0.5f - 0.35f, wz}, {0.36f, wH + 0.7f, wLen}, yaw, {0.95f, 0.92f, 0.87f});
                    AppendBoxRaw(vConcrete, iConcrete, {wx, wy + wH + 0.07f, wz}, {0.48f, 0.14f, wLen + 0.2f}, yaw, cConc);
                    // End pilasters
                    AppendBoxRaw(vConcrete, iConcrete, {wx + fwd.x * (wLen * 0.49f), wy + wH * 0.52f, wz + fwd.y * (wLen * 0.49f)}, {0.50f, wH + 0.22f, 0.50f}, yaw, cConcD);
                    AppendBoxRaw(vConcrete, iConcrete, {wx - fwd.x * (wLen * 0.49f), wy + wH * 0.52f, wz - fwd.y * (wLen * 0.49f)}, {0.50f, wH + 0.22f, 0.50f}, yaw, cConcD);
                    // Paint weathered Algerian football club supporter street mural facing the road on every 4th compound wall!
                    if ((wallBuilt % 4 == 0) && houmaSigns_.size() < 92)
                    {
                        const float nSide = -side; // Face inward toward street!
                        const Vec3 mPos{wx + rgt.x * 0.24f * nSide, wy + wH * 0.52f, wz + rgt.y * 0.24f * nSide};
                        const float mYaw = yaw + (nSide > 0.0f ? Core::kHalfPi : -Core::kHalfPi);
                        houmaSigns_.push_back({mPos, mYaw, std::min(wLen * 0.62f, 5.2f), std::min(wH * 0.82f, 2.35f),
                                               ((wallBuilt % 8) == 0) ? TEX_CLUB_MURAL_1 : TEX_CLUB_MURAL_2});
                    }
                    // Solid OBB collider on EVERY street compound wall with exact -yaw inverse!
                    AddBarrierObb(wx, wz, -yaw, 0.30f, wLen * 0.52f);
                    ++wallBuilt;
                }
            }
        }
    }

    // Upload all static El Houma Realism geometry in just a handful of fast GPU draw batches!
    auto pushBatch = [&](const std::vector<GpuVertex>& vv, const std::vector<uint32_t>& ii,
                         int texSlot, float triFreq, float bump, float rough, float metal, float matK)
    {
        if (ii.empty()) return;
        GpuDrawBatch b = UploadRawBatch(vv, ii);
        b.texSlot = texSlot;
        b.triplanarFreq = triFreq;
        b.bumpStrength = bump;
        b.roughness = rough;
        b.metallic = metal;
        b.matKind = matK;
        b.baseLinear = {1.0f, 1.0f, 1.0f};
        meshStreetRealismV9_.batches.push_back(b);
    };
    pushBatch(vBrick,     iBrick,     TEX_BRICK_YAJOUR, 0.42f, 0.88f, 0.89f, 0.0f, 2.0f);
    pushBatch(vWall,      iWall,      TEX_FACADE_RICH,  0.22f, 0.62f, 0.86f, 0.0f, 2.0f);
    pushBatch(vClay,      iClay,      TEX_CLAY_PLASTER, 0.32f, 0.86f, 0.91f, 0.0f, 2.0f);
    pushBatch(vConcrete,  iConcrete,  TEX_PLAZA_GRANITE,0.36f, 0.56f, 0.86f, 0.0f, 1.0f);
    pushBatch(vMetal,     iMetal,     -1,               0.0f,  0.0f,  0.34f, 0.82f, 0.0f);
    pushBatch(vShopAwning,iShopAwning,-1,               0.0f,  0.0f,  0.68f, 0.0f, 0.0f);
    pushBatch(vTrashDark, iTrashDark, -1,               0.0f,  0.0f,  0.54f, 0.14f, 0.0f);
    pushBatch(vTrashCol,  iTrashCol,  -1,               0.0f,  0.0f,  0.46f, 0.12f, 0.0f);
    pushBatch(vCurbRed,   iCurbRed,   TEX_PLAZA_GRANITE,0.45f, 0.36f, 0.78f, 0.0f, 1.0f);
    pushBatch(vCurbWht,   iCurbWht,   TEX_PLAZA_GRANITE,0.45f, 0.36f, 0.78f, 0.0f, 1.0f);
    pushBatch(vBlueTank,  iBlueTank,  -1,               0.0f,  0.0f,  0.74f, 0.0f, 2.0f);
    pushBatch(vWinGlass,  iWinGlass,  TEX_WIN_HAUSSMANN,0.0f,  0.08f, 0.10f, 0.24f, 4.0f);

#if !defined(__ANDROID__)
    // 7. v13.0.0: 12 Small Algerian Neighborhood Children playing safely off-road ('أطفال صغار يلعبون في الأحياء')!
    //    3 safe neighborhood mini street-football courtyards (3 kids each + live bouncing soccer ball!) + 1 tag circle (3 kids!)
    const struct { float x, z, rad; bool isFootball; } kidSpots[4] = {
        { -30.5f,  42.0f, 3.8f, true  }, // Right near Maqam / Hanout Ammi Omar courtyard (visible right after spawn!)
        {  34.0f,  44.5f, 3.6f, false }, // East Maqam plaza garden edge — joyful tag/chasing circle!
        {-118.0f, -64.0f, 4.0f, true  }, // Belouizdad / Belcourt neighborhood square — street football!
        {-150.0f,-196.0f, 3.8f, true  }, // Lower Casbah terrace near Ketchaoua — street football!
    };
    const Vec3 kitCols[6] = {
        {0.05f, 0.48f, 0.22f}, // Green Algiers jersey
        {0.78f, 0.12f, 0.16f}, // Red Belouizdad/MCA jersey
        {0.92f, 0.90f, 0.85f}, // Crisp white DZ jersey
        {0.10f, 0.34f, 0.78f}, // Royal blue jersey
        {0.88f, 0.66f, 0.12f}, // Golden yellow jersey
        {0.16f, 0.16f, 0.20f}, // Classic dark Soustara jersey
    };
    for (int g = 0; g < 4; ++g)
    {
        float gx = kidSpots[g].x, gz = kidSpots[g].z;
        if (IsPointOnRoadAsphalt(gx, gz, kidSpots[g].rad + 1.5f)) { gx += 6.5f; gz += 5.0f; }
        const float gy = world_.SampleTerrainHeight(gx, gz);
        if (kidSpots[g].isFootball)
            kidPitches_.push_back({{gx, gy, gz}, kidSpots[g].rad, g * 1.7f});
        for (int k = 0; k < 3; ++k)
        {
            PlayingKid pk{};
            pk.home = {gx, gy, gz};
            pk.radius = kidSpots[g].rad;
            pk.phase = g * 2.1f + k * (Core::kTwoPi / 3.0f);
            pk.speed = kidSpots[g].isFootball ? (1.15f + 0.18f * k) : (1.58f + 0.08f * k);
            pk.heightScale = 0.61f + 0.038f * ((g + k) % 3); // Authentic small child stature (~1.08-1.22m)!
            pk.group = g;
            pk.slotInGroup = k;
            pk.jerseyCol = kitCols[(g * 2 + k) % 6];
            pk.shortsCol = (k % 2 == 0) ? Vec3{0.10f, 0.12f, 0.16f} : Vec3{0.86f, 0.86f, 0.84f};
            pk.skinCol = {0.58f - 0.03f * k, 0.38f - 0.02f * k, 0.25f - 0.01f * k};
            playingKids_.push_back(pk);
        }
    }

    LOGI("v13.0.0 El Houma Realism built: %zu Hanouts, %zu waving DZ flags (0 red-dot!), %d varied Algerian houses, %d clay/plaster walls, %zu shop/club murals, %d trash clusters, %d curbs, %zu playing kids!",
         hanoutShops_.size(), algeriaFlags_.size(), yajourBuilt, wallBuilt, houmaSigns_.size(), trashClusters, curbRuns, playingKids_.size());
#else
    LOGI("El Houma built: %zu Hanouts, %zu waving DZ flags, %d varied houses, %d clay/plaster walls, %zu murals, %d trash clusters, %d curbs (child NPCs disabled)",
         hanoutShops_.size(), algeriaFlags_.size(), yajourBuilt, wallBuilt, houmaSigns_.size(), trashClusters, curbRuns);
#endif
}

void NativeEngine::BuildSummerPromenadeV22()
{
    // Lightweight, hand-built shade pavilions and seating for the new Sablettes spur.
    // Kept in three compact batches to limit the added detail to three draws.
    std::vector<GpuVertex> shadeV, seatV, railV;
    std::vector<uint32_t> shadeI, seatI, railI;
    const Vec3 cream{0.93f, 0.87f, 0.69f};
    const Vec3 red{0.72f, 0.10f, 0.12f};
    const Vec3 timber{0.31f, 0.19f, 0.10f};
    const Vec3 stone{0.55f, 0.54f, 0.49f};
    const float xs[] = {242.0f, 302.0f, 362.0f, 414.0f};
    for (int i = 0; i < 4; ++i)
    {
        const float x = xs[i];
        const float z = -365.5f + (i > 2 ? 2.0f : 0.0f);
        const float y = world_.SampleTerrainHeight(x, z);
        const float yaw = -0.08f;
        // Paved square and two-tone summer canopy, with four sturdy posts.
        AppendBoxRaw(seatV, seatI, {x, y + 0.08f, z}, {8.6f, 0.16f, 5.3f}, yaw, stone);
        for (int sx : {-1, 1}) for (int sz : {-1, 1})
            AppendBoxRaw(shadeV, shadeI, {x + sx * 3.05f, y + 1.72f, z + sz * 1.72f},
                         {0.18f, 3.25f, 0.18f}, yaw, timber);
        AppendBoxRaw(shadeV, shadeI, {x, y + 3.36f, z}, {6.5f, 0.20f, 3.9f}, yaw, cream);
        // A red canvas band gives the structures a recognizable Mediterranean summer palette.
        AppendBoxRaw(shadeV, shadeI, {x, y + 3.22f, z + 1.42f}, {6.5f, 0.16f, 0.82f}, yaw, red);
        // Timber backless bench on the inland edge of each shelter.
        AppendBoxRaw(seatV, seatI, {x, y + 0.72f, z + 2.25f}, {3.4f, 0.18f, 0.60f}, yaw, timber);
        AppendBoxRaw(seatV, seatI, {x - 1.35f, y + 0.38f, z + 2.25f}, {0.16f, 0.62f, 0.16f}, yaw, timber);
        AppendBoxRaw(seatV, seatI, {x + 1.35f, y + 0.38f, z + 2.25f}, {0.16f, 0.62f, 0.16f}, yaw, timber);
        // Low promenade guardrail segments between shelters, open toward the sea.
        if (i < 3)
        {
            const float mx = x + 30.0f;
            const float my = world_.SampleTerrainHeight(mx, z - 0.7f);
            AppendBoxRaw(railV, railI, {mx, my + 0.58f, z - 0.7f}, {18.0f, 0.12f, 0.12f}, yaw, cream);
            for (int post = -1; post <= 1; ++post)
                AppendBoxRaw(railV, railI, {mx + post * 7.0f, my + 0.32f, z - 0.7f},
                             {0.12f, 0.66f, 0.12f}, yaw, timber);
        }
    }
    auto upload = [](const std::vector<GpuVertex>& v, const std::vector<uint32_t>& i,
                    float roughness, float metallic) {
        GpuDrawBatch b = UploadRawBatch(v, i);
        b.roughness = roughness;
        b.metallic = metallic;
        return b;
    };
    meshSummerPromenadeV22_.batches.clear();
    if (!shadeI.empty()) meshSummerPromenadeV22_.batches.push_back(upload(shadeV, shadeI, 0.78f, 0.0f));
    if (!seatI.empty()) meshSummerPromenadeV22_.batches.push_back(upload(seatV, seatI, 0.84f, 0.0f));
    if (!railI.empty()) meshSummerPromenadeV22_.batches.push_back(upload(railV, railI, 0.72f, 0.08f));
}

void NativeEngine::RenderAlgiersStreetRealismV9(bool shadowOnly, const Mat4* lightVP)
{
    const Vec3 pPos = IsTwoWheelerIndex(activeVehicleIdx_) ? ActiveTwoWheeler()->GetPosition()
                    : IsCarIndex(activeVehicleIdx_) ? cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().position
                    : hero_.GetState().position;

    // 1. Static batched El Houma architecture, brick/clay/stucco houses, walls, dumpsters, trash, curbs & manholes
    RenderPbrMesh(meshStreetRealismV9_, Mat4::Identity(), nullptr, shadowOnly, lightVP);
    RenderPbrMesh(meshSummerPromenadeV22_, Mat4::Identity(), nullptr, shadowOnly, lightVP);

#if !defined(__ANDROID__)
    // 1A. v13.0.0: 12 Small Algerian Children playing smoothly off-road (street football + bouncing ball + tag circle!)
    const float kidMaxD = shadowOnly ? 65.0f : std::min(drawDistanceM_ * 0.72f, 115.0f);
    for (const auto& pk : playingKids_)
    {
        if (LengthXZ(pk.home - pPos) > kidMaxD) continue;
        float kx = pk.home.x, kz = pk.home.z, kYaw = 0.0f, stride = 0.0f;
        const bool isTag = (pk.group == 1);
        if (isTag)
        {
            // Joyful circular chasing game (3 kids chasing around open garden edge!)
            const float a = pk.phase + worldTimeS_ * 1.18f;
            const float r = pk.radius * (0.78f + 0.14f * std::sin(worldTimeS_ * 2.1f + pk.slotInGroup));
            kx = pk.home.x + std::cos(a) * r;
            kz = pk.home.z + std::sin(a) * r;
            const float tx = -std::sin(a), tz = std::cos(a);
            kYaw = std::atan2(tx, -tz);
            stride = 0.72f;
        }
        else
        {
            // Smooth 3-kid triangle neighborhood street football passing game!
            const float baseAng = pk.slotInGroup * (Core::kTwoPi / 3.0f) + pk.group * 0.4f;
            const float sway = std::sin(worldTimeS_ * pk.speed + pk.phase) * 0.85f;
            const float rad = pk.radius * 0.76f + 0.55f * std::cos(worldTimeS_ * (pk.speed * 0.8f) + pk.phase);
            kx = pk.home.x + std::cos(baseAng) * rad - std::sin(baseAng) * sway;
            kz = pk.home.z + std::sin(baseAng) * rad + std::cos(baseAng) * sway;
            // Face smoothly toward the moving soccer ball!
            const float passT = std::fmod(worldTimeS_ * 0.52f + pk.group * 0.7f, 3.0f);
            const int fromI = static_cast<int>(passT) % 3;
            const int toI   = (fromI + 1) % 3;
            const float frac = passT - std::floor(passT);
            const float a0 = fromI * (Core::kTwoPi / 3.0f) + pk.group * 0.4f;
            const float a1 = toI   * (Core::kTwoPi / 3.0f) + pk.group * 0.4f;
            const float bx = pk.home.x + Lerp(std::cos(a0), std::cos(a1), frac) * (pk.radius * 0.62f);
            const float bz = pk.home.z + Lerp(std::sin(a0), std::sin(a1), frac) * (pk.radius * 0.62f);
            kYaw = std::atan2(bx - kx, -(bz - kz));
            stride = 0.34f + 0.28f * std::abs(std::cos(worldTimeS_ * pk.speed + pk.phase));
        }
        bool kidInM = false;
        const float ky = SampleWalkableFloorY(kx, kz, kidInM);
        const int kidSlot = (pk.slotInGroup == 0 && extGlbs_[60].ready) ? 60
                          : (pk.slotInGroup == 1 && extGlbs_[61].ready) ? 61
                          : (extGlbs_[62].ready ? 62 : -1);
        if (kidSlot >= 0)
        {
            Core::HumanPoseParams kp{};
            kp.heightM = extGlbs_[kidSlot].skeleton.heightM;
            kp.move01 = stride;
            kp.sprint01 = isTag ? 0.55f : 0.18f;
            kp.gaitPhase = worldTimeS_ * (isTag ? 8.8f : 5.4f) + pk.phase;
            kp.actionPhase = worldTimeS_ + pk.phase;
            const float sY = pk.heightScale;
            const float sXZ = pk.heightScale * 0.94f;
            const Mat4 km = Mat4::TransformWorld({kx, ky, kz}, kYaw, 0.0f, 0.0f, {sXZ, sY, sXZ});
            RenderExternalGlb(kidSlot, km, 1.0f, &pk.jerseyCol, 8.0f, shadowOnly, lightVP, nullptr, -999.0f, &kp);
        }
        else if (!shadowOnly)
        {
            // Clean articulated anatomical child fallback (zero glitches while GLB streams!)
            const float s = pk.heightScale;
            const float ph = worldTimeS_ * (isTag ? 8.8f : 5.4f) + pk.phase;
            const float sw = std::sin(ph) * (isTag ? 0.48f : 0.28f);
            const Mat4 root = Mat4::TransformWorld({kx, ky, kz}, kYaw, 0.0f, 0.0f, {s, s, s});
            RenderPbrMesh(meshHumanPelvis_, root * Mat4::Translate({0, 0.88f, 0}), &pk.shortsCol);
            RenderPbrMesh(meshHumanTorso_,  root * Mat4::Translate({0, 1.18f, 0}), &pk.jerseyCol);
            RenderPbrMesh(meshHumanHead_[0],root * Mat4::Translate({0, 1.56f, 0}), &pk.skinCol);
            RenderPbrMesh(meshHumanThigh_,  root * Mat4::Translate({-0.11f, 0.86f, 0}) * Mat4::RotateX( sw), &pk.shortsCol);
            RenderPbrMesh(meshHumanThigh_,  root * Mat4::Translate({ 0.11f, 0.86f, 0}) * Mat4::RotateX(-sw), &pk.shortsCol);
            RenderPbrMesh(meshHumanCalf_,   root * Mat4::Translate({-0.11f, 0.46f, 0}) * Mat4::RotateX(-std::max(0.0f, -sw)), &pk.skinCol);
            RenderPbrMesh(meshHumanCalf_,   root * Mat4::Translate({ 0.11f, 0.46f, 0}) * Mat4::RotateX(-std::max(0.0f,  sw)), &pk.skinCol);
        }
    }
    // Live bouncing classic round white-and-black street football ('بالون الحومة') in each kid football pitch!
    if (!shadowOnly && !meshSoccerBall_.batches.empty())
    {
        for (size_t pi = 0; pi < kidPitches_.size(); ++pi)
        {
            const auto& pt = kidPitches_[pi];
            if (LengthXZ(pt.center - pPos) > kidMaxD) continue;
            const int gIdx = (pi == 0) ? 0 : (static_cast<int>(pi) + 1);
            const float passT = std::fmod(worldTimeS_ * 0.52f + gIdx * 0.7f, 3.0f);
            const int fromI = static_cast<int>(passT) % 3;
            const int toI   = (fromI + 1) % 3;
            const float frac = passT - std::floor(passT);
            const float a0 = fromI * (Core::kTwoPi / 3.0f) + gIdx * 0.4f;
            const float a1 = toI   * (Core::kTwoPi / 3.0f) + gIdx * 0.4f;
            const float bx = pt.center.x + Lerp(std::cos(a0), std::cos(a1), frac) * (pt.radius * 0.62f);
            const float bz = pt.center.z + Lerp(std::sin(a0), std::sin(a1), frac) * (pt.radius * 0.62f);
            const float arcY = std::sin(frac * Core::kPi) * 0.48f;
            const float by = world_.SampleTerrainHeight(bx, bz) + 0.125f + arcY;
            const Mat4 bm = Mat4::Translate({bx, by, bz}) * Mat4::RotateY(worldTimeS_ * 4.8f) * Mat4::RotateX(worldTimeS_ * 7.6f);
            RenderPbrMesh(meshSoccerBall_, bm);
        }
    }

#endif // !__ANDROID__

    // 1B. v17.0.0: Authentic Algerian ground-floor shopfronts + HUGE crisp MCA 1921 skyline building murals!
    if (!shadowOnly && !houmaSigns_.empty())
    {
        const float signMaxDist = std::max(drawDistanceM_ * 1.95f, 340.0f);
        for (const auto& hq : houmaSigns_)
        {
            if (hq.texSlot < 0 || hq.texSlot >= TEX_COUNT || !texUploaded_[hq.texSlot]) continue;
            const bool isClubMural = (hq.texSlot == TEX_CLUB_MURAL_1 || hq.texSlot == TEX_CLUB_MURAL_2);
            const float cullD = isClubMural ? signMaxDist : std::min(drawDistanceM_ * 1.25f, 210.0f);
            if (!IsSphereVisible(hq.pos, std::max(hq.w, hq.h) * 0.72f, cullD)) continue;
            batchTexQuad_.texSlot = hq.texSlot;
            batchTexQuad_.roughness = isClubMural ? 0.72f : 0.84f;
            batchTexQuad_.metallic = 0.0f;
            batchTexQuad_.matKind = isClubMural ? 7.0f : 2.0f;
            batchTexQuad_.bumpStrength = isClubMural ? 0.18f : 0.28f;
            batchTexQuad_.emissive = isClubMural
                ? Vec3{0.05f + nightFactor_ * 0.24f, 0.05f + nightFactor_ * 0.22f, 0.04f + nightFactor_ * 0.16f}
                : Vec3{0.02f + nightFactor_ * 0.14f, 0.02f + nightFactor_ * 0.12f, 0.01f + nightFactor_ * 0.08f};
            const Mat4 sm = Mat4::TransformModel(hq.pos, hq.yaw, {hq.w, hq.h, 1.0f});
            EmitTexturedQuadDouble(sm);
        }
        batchTexQuad_.emissive = {0.0f, 0.0f, 0.0f};
        batchTexQuad_.matKind = 0.0f;
        batchTexQuad_.bumpStrength = 0.0f;
    }

    // 2. Crisp edge-to-edge 'حانوت عمي عمر' storefront facades + LIVE Ammi Omar shopkeeper NPC!
    for (size_t i = 0; i < hanoutShops_.size(); ++i)
    {
        const auto& hs = hanoutShops_[i];
        const float dist = LengthXZ(hs.pos - pPos);
        if (dist > 260.0f) continue;
        const float cs = std::cos(hs.yawRad), sn = std::sin(hs.yawRad);

        if (!shadowOnly)
        {
            const Vec3 fp{hs.pos.x + (hs.depthM * 0.5f + 0.045f) * sn, hs.pos.y,
                          hs.pos.z + (hs.depthM * 0.5f + 0.045f) * cs};
            const Mat4 fm = Mat4::Translate(fp) * Mat4::RotateY(hs.yawRad) * Mat4::Scale({hs.widthM, hs.heightM, 1.0f});
            batchHanoutFacade_.emissive = {0.07f + 0.24f * nightFactor_, 0.07f + 0.21f * nightFactor_, 0.05f + 0.14f * nightFactor_};
            RenderBatch(batchHanoutFacade_, fm);

            // Subtle warm emerald-gold ground interaction halo right outside Ammi Omar's doorway
            if (dist < 42.0f)
            {
                const Vec3 gp{hs.pos.x + (hs.depthM * 0.5f + 2.05f) * sn, hs.pos.y + 0.145f,
                              hs.pos.z + (hs.depthM * 0.5f + 2.05f) * cs};
                const float pulse = 0.86f + 0.14f * std::sin(worldTimeS_ * 3.2f);
                const Vec3 ringCol = (nearHanoutOmar_ && nearHanoutIdx_ == static_cast<int>(i))
                                   ? Vec3{0.10f, 0.92f, 0.48f}
                                   : Vec3{0.92f, 0.72f, 0.18f};
                batchUnitBox_.emissive = ringCol * (0.95f * pulse);
                RenderBatch(batchUnitBox_, Mat4::Translate(gp) * Mat4::RotateY(hs.yawRad + worldTimeS_ * 0.6f) *
                                           Mat4::Scale({1.35f * pulse, 0.04f, 1.35f * pulse}), &ringCol);
                batchUnitBox_.emissive = {0, 0, 0};
            }
        }

        // Live Ammi Omar shopkeeper NPC standing warmly in front of the doorway (faces LAMA when close!)
        if (dist < 78.0f)
        {
            const Vec3 op{hs.pos.x + 1.05f * cs + (hs.depthM * 0.5f + 1.05f) * sn,
                          hs.pos.y + 0.13f,
                          hs.pos.z - 1.05f * sn + (hs.depthM * 0.5f + 1.05f) * cs};
            float oYaw = hs.yawRad;
            if (dist < 14.0f)
                oYaw = std::atan2(pPos.x - op.x, pPos.z - op.z);
            const Mat4 om = Mat4::Translate(op) * Mat4::RotateY(oYaw);
            // Use downloaded photorealistic human GLB slot 61/62 if ready, else smooth anatomical grocer!
            const int grocerSlot = extGlbs_[62].ready ? 62 : (extGlbs_[61].ready ? 61 : -1);
            if (grocerSlot >= 0)
            {
                Core::HumanPoseParams pose{};
                pose.move01 = 0.0f;
                pose.actionPhase = worldTimeS_ * 2.1f + static_cast<float>(i);
                pose.gaitPhase = 0.0f;
                pose.headPitchRad = (nearHanoutOmar_ && nearHanoutIdx_ == static_cast<int>(i))
                                  ? std::sin(worldTimeS_ * 4.5f) * 0.12f : 0.0f;
                RenderExternalGlb(grocerSlot, om, 1.0f, nullptr, 8.0f, shadowOnly, lightVP, nullptr, -999.0f, &pose);
            }
            else
            {
                const Vec3 apron{0.08f, 0.42f, 0.24f};
                const Vec3 pants{0.16f, 0.18f, 0.22f};
                const Vec3 skin {0.62f, 0.45f, 0.34f};
                const float bob = std::sin(worldTimeS_ * 2.1f + static_cast<float>(i)) * 0.015f;
                RenderPbrMesh(meshHumanThigh_, om * Mat4::Translate({-0.10f, 0.46f, 0}), &pants, shadowOnly, lightVP);
                RenderPbrMesh(meshHumanThigh_, om * Mat4::Translate({ 0.10f, 0.46f, 0}), &pants, shadowOnly, lightVP);
                RenderPbrMesh(meshHumanCalf_,  om * Mat4::Translate({-0.10f, 0.08f, 0}), &pants, shadowOnly, lightVP);
                RenderPbrMesh(meshHumanCalf_,  om * Mat4::Translate({ 0.10f, 0.08f, 0}), &pants, shadowOnly, lightVP);
                RenderPbrMesh(meshHumanTorso_, om * Mat4::Translate({ 0.0f, 0.90f + bob, 0}), &apron, shadowOnly, lightVP);
                RenderPbrMesh(meshHumanHead_[2], om * Mat4::Translate({0.0f, 1.48f + bob, 0}), &skin, shadowOnly, lightVP); // Traditional white chachia!
            }
        }
    }

    // 3. Three Parked Showcase Algerian Motorcycles (VMS Driver 150, Coxi 115, Jockey 125) beside Hanout #0!
    for (const auto& pm : showcaseMotos_)
    {
        if (LengthXZ(pm.pos - pPos) > 120.0f) continue;
        const Mat4 mm = Mat4::Translate(pm.pos) * Mat4::RotateY(pm.yawRad) * Mat4::RotateZ(DegToRad(5.5f)); // Side-stand lean!
        if (!shadowOnly) RenderGroundContactShadow(pm.pos, 0.44f, 0.92f, pm.yawRad, 0.40f);
        const GpuMesh& mRef = (pm.motoKind == 1) ? meshMotoDriver_ : (pm.motoKind == 2 ? meshMotoCoxi_ : meshMotoJockey_);
        RenderPbrMesh(mRef, mm, nullptr, shadowOnly, lightVP);
    }

    // 4. 14 Live GPU-Waving 3D Algerian Flags (both backlit cloth pass AND live waving shadow pass!)
    if (batchAlgeriaFlag_.vao && batchAlgeriaFlag_.indexCount > 0)
    {
        glDisable(GL_CULL_FACE);
        for (const auto& fl : algeriaFlags_)
        {
            if (LengthXZ(fl.basePos - pPos) > (shadowOnly ? 140.0f : 380.0f)) continue;
            const Vec3 attach{fl.basePos.x, fl.basePos.y + fl.poleH - fl.heightM - 0.14f, fl.basePos.z};
            const Mat4 fm = Mat4::Translate(attach) * Mat4::RotateY(fl.yawRad) * Mat4::Scale({fl.widthM, fl.heightM, 1.0f});
            if (shadowOnly && lightVP)
            {
#if defined(ELBAHDJA_METAL)
                if (metalEnabled_ && metalDevice_ && batchAlgeriaFlag_.metalMesh != 0)
                {
                    MetalDrawParams p{};
                    p.mesh = batchAlgeriaFlag_.metalMesh;
                    p.indexCount = static_cast<std::uint32_t>(batchAlgeriaFlag_.indexCount);
                    p.model = fm;
                    p.doubleSided = true;
                    p.rigA[0] = 1.0f; p.rigA[1] = fl.phase; p.rigA[3] = -2.0f; // waving flag rig
                    p.rigB[2] = worldTimeS_;
                    MetalDrawShadow(p);
                    continue;
                }
#endif
                const Mat4 lmvp = (*lightVP) * fm;
                if (shadowLoc_.uRigA >= 0) glUniform4f(shadowLoc_.uRigA, 1.0f, fl.phase, 0.0f, -2.0f);
                if (shadowLoc_.uRigB >= 0) glUniform4f(shadowLoc_.uRigB, 0.0f, 0.0f, worldTimeS_, 0.0f);
                glUniformMatrix4fv(shadowLoc_.uLightMVP >= 0 ? shadowLoc_.uLightMVP : glGetUniformLocation(progShadow_, "uLightMVP"),
                                   1, GL_FALSE, lmvp.m);
                glBindVertexArray(batchAlgeriaFlag_.vao);
                glDrawElements(GL_TRIANGLES, batchAlgeriaFlag_.indexCount, GL_UNSIGNED_INT, nullptr);
                glBindVertexArray(0);
            }
            else if (!shadowOnly)
            {
                const float rigA[4] = {1.0f, fl.phase, 0.0f, -2.0f};
                const float rigB[4] = {0.0f, 0.0f, worldTimeS_, 0.0f};
#if defined(ELBAHDJA_METAL)
                RenderBatch(batchAlgeriaFlag_, fm, nullptr, 1.0f, &rigA, &rigB);
#else
                if (pbrLoc_.uRigA >= 0) glUniform4f(pbrLoc_.uRigA, rigA[0], rigA[1], rigA[2], rigA[3]);
                if (pbrLoc_.uRigB >= 0) glUniform4f(pbrLoc_.uRigB, rigB[0], rigB[1], rigB[2], rigB[3]);
                RenderBatch(batchAlgeriaFlag_, fm);
#endif
            }
        }
        glEnable(GL_CULL_FACE);
        ResetGpuRigUniforms(shadowOnly);
    }
}

void NativeEngine::StepRealismAudioAndHanout(float dt)
{
    const auto& hs = hero_.GetState();
    const Vec3 pPos = IsTwoWheelerIndex(activeVehicleIdx_) ? ActiveTwoWheeler()->GetPosition()
                    : IsCarIndex(activeVehicleIdx_) ? cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().position
                    : hs.position;

    // Rain footprints fade naturally, leaving a short-lived trail behind the player.
    for (auto& mark : rainFootprints_) mark.ageS += dt;
    rainFootprints_.erase(std::remove_if(rainFootprints_.begin(), rainFootprints_.end(),
        [](const FootprintInst& mark) { return mark.ageS >= 9.0f; }), rainFootprints_.end());

    // 1. Live proximity check to all 5 'حانوت عمي عمر' corner grocery shops (8.2 m doorway radius!)
    nearHanoutOmar_ = false;
    nearHanoutDistM_ = 999.0f;
    nearHanoutIdx_ = -1;
    for (size_t i = 0; i < hanoutShops_.size(); ++i)
    {
        const auto& shop = hanoutShops_[i];
        const float cs = std::cos(shop.yawRad), sn = std::sin(shop.yawRad);
        const Vec3 doorPos{shop.pos.x + (shop.depthM * 0.5f + 2.0f) * sn, shop.pos.y,
                           shop.pos.z + (shop.depthM * 0.5f + 2.0f) * cs};
        const float d = LengthXZ(pPos - doorPos);
        if (d < nearHanoutDistM_)
        {
            nearHanoutDistM_ = d;
            nearHanoutIdx_ = static_cast<int>(i);
        }
    }
    nearHanoutOmar_ = (nearHanoutDistM_ <= 8.5f && activeVehicleIdx_ == -1);

    // 2. Speedbump ('dodane') physical suspension thump SFX when riding moto or car over any bump!
    if (dodaneSfxCdS_ > 0.0f) dodaneSfxCdS_ = std::max(0.0f, dodaneSfxCdS_ - dt);
    if (activeVehicleIdx_ >= 0)
    {
        const float spd = IsTwoWheelerIndex(activeVehicleIdx_) ? std::abs(ActiveTwoWheeler()->GetSpeedMs())
                                                               : std::abs(cars_[static_cast<size_t>(activeVehicleIdx_ - 1)].GetState().speedMs);
        const float bump = world_.SampleSpeedBumpOffset(pPos.x, pPos.z);
        if (bump > 0.025f && prevDodaneLift_ <= 0.025f && spd > 2.8f && dodaneSfxCdS_ <= 0.0f)
        {
            PushAudio(AE_DODANE_THUMP);
            dodaneSfxCdS_ = 0.55f;
        }
        prevDodaneLift_ = bump;
    }
    else
    {
        prevDodaneLift_ = 0.0f;
    }

    // 3. Crisp rhythmic Algiers concrete footstep SFX synced exactly to LAMA's walk/sprint cycle!
    if (activeVehicleIdx_ == -1 && hs.grounded && !hs.swimming && hs.speedMs > 0.9f)
    {
        const int halfStep = static_cast<int>(std::floor(hs.walkCyclePhase / Core::kPi));
        if (halfStep != lastFootstepHalf_)
        {
            lastFootstepHalf_ = halfStep;
            PushAudio(AE_FOOTSTEP_CONCRETE);
            if (weatherMode_ == 3)
            {
                const float yaw = hs.yawRad;
                const Vec3 fwd{std::sin(yaw), 0.0f, -std::cos(yaw)};
                const Vec3 right{std::cos(yaw), 0.0f, std::sin(yaw)};
                const float side = (halfStep & 1) ? 0.13f : -0.13f;
                const Vec3 markPos = hs.position - fwd * 0.28f + right * side;
                rainFootprints_.push_back({{markPos.x,
                    world_.SampleTerrainHeight(markPos.x, markPos.z) + SampleSurfaceLift(markPos.x, markPos.z) + 0.018f,
                    markPos.z}, yaw, 0.0f});
                if (rainFootprints_.size() > 64) rainFootprints_.erase(rainFootprints_.begin());
            }
        }
    }
    else
    {
        lastFootstepHalf_ = -1;
    }

    // 4. Authentic street vendor call near any Hanout Ammi Omar & flag wind flap near monumental flags!
    vendorVoiceCdS_ -= dt;
    if (vendorVoiceCdS_ <= 0.0f && nearHanoutDistM_ > 9.0f && nearHanoutDistM_ < 34.0f)
    {
        PushAudio(AE_VENDOR_GARANTITA);
        vendorVoiceCdS_ = 38.0f;
    }
    flagFlapCdS_ -= dt;
    if (flagFlapCdS_ <= 0.0f)
    {
        for (const auto& fl : algeriaFlags_)
        {
            if (LengthXZ(pPos - fl.basePos) < 18.0f)
            {
                PushAudio(AE_FLAG_FLAP);
                flagFlapCdS_ = 9.5f;
                break;
            }
        }
    }
}

void NativeEngine::HandleHanoutPurchase(int itemIdx)
{
    // 14 exact 100% Algerian everyday products stocked at 'حانوت عمي عمر'!
    // kind: 0=drink, 1=hot food, 2=local snack/dairy, 3=cafe/atay, 4=rym cigarettes
    struct ProdSpec { int priceDzd; float hpGain; float stamGain; int cigsAdd; int kind; };
    static constexpr ProdSpec kCatalog[14] = {
        { 150, 25.0f,  30.0f, 0, 0 }, // 0: Selecto Hamoud Boualem
        { 140, 25.0f,  35.0f, 0, 0 }, // 1: Hamoud La Blanche
        {  60, 20.0f,  45.0f, 0, 0 }, // 2: Ifri Mineral Water
        { 130, 30.0f,  40.0f, 0, 0 }, // 3: Ramy Cocktail 1.25L
        { 190, 40.0f,  35.0f, 0, 0 }, // 4: Candia Choco 1L
        {  55, 25.0f,  20.0f, 0, 2 }, // 5: Soummam Yaourt Fraise
        {  70, 20.0f,  30.0f, 0, 2 }, // 6: BIMO Gaufrette Chocolat
        {  80, 22.0f,  22.0f, 0, 2 }, // 7: Chips DZ Mahboul
        { 550, 85.0f,  80.0f, 0, 2 }, // 8: El Mordjene CEBON Hazelnut Cream
        { 100, 55.0f,  35.0f, 0, 1 }, // 9: Garantita chaude + cumin & harissa
        { 160, 70.0f,  45.0f, 0, 1 }, // 10: Mhajeb harine
        { 150, 65.0f,  40.0f, 0, 1 }, // 11: Casse-croute Kachir & Fromage
        { 120, 20.0f, 100.0f, 0, 3 }, // 12: Atay & Qahwa El Bahdja
        { 320,  5.0f,  15.0f, 5, 4 }, // 13: RYM 16 Cigarettes (+5 cigs)
    };
    if (itemIdx < 0 || itemIdx >= 14) return;
    const auto& p = kCatalog[itemIdx];
    bool okBuy = false;
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        okBuy = (dinarScore_ >= p.priceDzd) &&
                shield_.AuthorizeDinarDelta(dinarScore_, -p.priceDzd, Shield::EconomyReason::HanoutBuy);
    }
    if (!okBuy)
    {
        PushAudio(AE_HANOUT_NO_MONEY);
        return;
    }
    auto sd = missions_.GetSave();
    sd.dinar = dinarScore_;
    missions_.ApplySave(sd);
    ++saveDirtyCounter_;

    const float targetHp = std::min(100.0f, heroHealth_ + p.hpGain);
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        shield_.SetAuthorizedHealth(heroHealth_, targetHp, false);
    }
    auto& hs = hero_.MutableState();
    hs.health = heroHealth_;
    hs.stamina = std::min(100.0f, hs.stamina + p.stamGain);
    if (p.cigsAdd > 0)
        hs.smoking.cigarettesInPack = std::min(60, hs.smoking.cigarettesInPack + p.cigsAdd);

    PushAudio(AE_CASH_REGISTER);
    if (p.kind == 0) {
        PushAudio(AE_SODA_OPEN);
        PushAudio(AE_HANOUT_BUY_DRINK);
    } else if (p.kind == 1) {
        PushAudio(AE_FOOD_CRUNCH);
        PushAudio(AE_HANOUT_BUY_FOOD);
    } else if (p.kind == 2) {
        PushAudio(AE_FOOD_CRUNCH);
        PushAudio(AE_HANOUT_BUY_SNACK);
    } else if (p.kind == 3) {
        PushAudio(AE_SODA_OPEN);
        PushAudio(AE_HANOUT_BUY_CAFE);
    } else {
        PushAudio(AE_LIGHTER_FLICK);
        PushAudio(AE_HANOUT_BUY_CIG);
    }
}

// =============================================================================
// DZAIR-SHIELD v14.0.0: NativeEngine Security & Authenticated Save API
// =============================================================================
void NativeEngine::RunPeriodicNativeScanLocked(const void* jniFnTablePtr)
{
    const void* const guardedFns[] = {
        reinterpret_cast<const void*>(&Shield::NativeRuntimeScanner::ReadMonotonicClocks),
        reinterpret_cast<const void*>(&Shield::NativeRuntimeScanner::ReadOsEntropy64),
        reinterpret_cast<const void*>(&Shield::VerifyManifestHmacHex),
    };
    const auto r = nativeScanner_.RunFullScan(guardedFns, 3, jniFnTablePtr);
    if (!r.selfTextHashHex.empty()) shield_.SetBinaryHashPrefix(r.selfTextHashHex);
    if (r.flags & Shield::FLAG_DEBUGGER_ATTACHED) shield_.RaiseThreat(Shield::FLAG_DEBUGGER_ATTACHED, 60, "N_DBG",   r.summary.c_str());
    if (r.flags & Shield::FLAG_FRIDA_DETECTED)    shield_.RaiseThreat(Shield::FLAG_FRIDA_DETECTED,    85, "N_AGNT",  r.summary.c_str());
    if (r.flags & Shield::FLAG_HOOK_FRAMEWORK)    shield_.RaiseThreat(Shield::FLAG_HOOK_FRAMEWORK,    70, "N_HOOK",  r.summary.c_str());
    if (r.flags & Shield::FLAG_SCRIPT_ENGINE_MAP) shield_.RaiseThreat(Shield::FLAG_SCRIPT_ENGINE_MAP, 75, "N_SCR",   r.summary.c_str());
    if (r.flags & Shield::FLAG_CODE_HASH_TAMPER)  shield_.RaiseThreat(Shield::FLAG_CODE_HASH_TAMPER,  90, "N_CODE",  r.summary.c_str());
    if (r.flags & Shield::FLAG_JNI_TABLE_HOOK)    shield_.RaiseThreat(Shield::FLAG_JNI_TABLE_HOOK,    80, "N_JNIT",  r.summary.c_str());
    if (r.flags & Shield::FLAG_ENV_INJECTION)     shield_.RaiseThreat(Shield::FLAG_ENV_INJECTION,     65, "N_ENV",   r.summary.c_str());
    if (r.flags & Shield::FLAG_VIRTUAL_SPACE)     shield_.RaiseThreat(Shield::FLAG_VIRTUAL_SPACE,     35, "N_VSP",   r.summary.c_str());
    if (r.flags & Shield::FLAG_ROOT_ADVISORY)     shield_.RaiseThreat(Shield::FLAG_ROOT_ADVISORY,     10, "N_ROOT",  "Elevated OS env (advisory)");
}

bool NativeEngine::LoadSignedSave(const std::string& token, const std::string& deviceSalt, uint32_t minSeq)
{
    Shield::SignedSavePayload p{};
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        if (!shield_.LoadSignedSave(token, deviceSalt, minSeq, p))
            return false;
    }
    dinarScore_ = p.dinar;
    auto sd = missions_.GetSave();
    sd.dinar                = p.dinar;
    sd.respectXp            = p.respectXp;
    sd.currentMissionIdx    = p.currentMissionIdx;
    sd.completedMissions    = p.completedMissions;
    sd.turboLevel           = Clamp(p.upgradesPacked & 0xF, 0, 3);
    sd.tmaxTuneLevel        = Clamp((p.upgradesPacked >> 4) & 0xF, 0, 3);
    sd.unlockedOutfitsMask  = std::max(1, (p.upgradesPacked >> 8) & 0xFF);
    sd.collectedPickupsMask = p.pickupsMask;
    missions_.ApplySave(sd);
    return true;
}

bool NativeEngine::MigrateLegacySaveOnce(int dinar, int respect, int missionId, int completed, int upgrades)
{
    Shield::SignedSavePayload p{};
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        if (!shield_.MigrateLegacySaveOnce(dinar, respect, missionId, completed, upgrades, p))
            return false;
    }
    dinarScore_ = p.dinar;
    auto sd = missions_.GetSave();
    sd.dinar               = p.dinar;
    sd.respectXp           = p.respectXp;
    sd.currentMissionIdx   = p.currentMissionIdx;
    sd.completedMissions   = p.completedMissions;
    sd.turboLevel          = Clamp(p.upgradesPacked & 0xF, 0, 3);
    sd.tmaxTuneLevel       = Clamp((p.upgradesPacked >> 4) & 0xF, 0, 3);
    sd.unlockedOutfitsMask = std::max(1, (p.upgradesPacked >> 8) & 0xFF);
    missions_.ApplySave(sd);
    return true;
}

std::string NativeEngine::ExportSignedSave(const std::string& deviceSalt)
{
    const uint32_t pickupsMask = missions_.GetSave().collectedPickupsMask;
    const uint64_t ent = Shield::NativeRuntimeScanner::ReadOsEntropy64();
    std::lock_guard<std::mutex> slk(shieldMtx_);
    return shield_.ExportSignedSave(deviceSalt, pickupsMask, ent);
}

uint32_t NativeEngine::GetShieldSaveSeq() const
{
    std::lock_guard<std::mutex> slk(shieldMtx_);
    return shield_.SaveSeq();
}

std::string NativeEngine::GetShieldChallenge() const
{
    std::lock_guard<std::mutex> slk(shieldMtx_);
    return std::to_string(shield_.GetCurrentChallenge());
}

bool NativeEngine::SubmitShieldResponse(const std::string& challengeStr, uint32_t javaFlags,
                                        const std::string& certSha256, const std::string& assetRoot,
                                        const std::string& macHex, const void* jniFnTablePtr)
{
    double mRaw = 0.0, mBoot = 0.0;
    Shield::NativeRuntimeScanner::ReadMonotonicClocks(mRaw, mBoot);
    char* endP = nullptr;
    const uint64_t ch = static_cast<uint64_t>(std::strtoull(challengeStr.c_str(), &endP, 10));
    bool ok = false;
    bool needScan = false;
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        ok = shield_.SubmitJavaHeartbeat(mRaw, ch, javaFlags, certSha256, assetRoot, macHex, true);
        needScan = (jniFnTablePtr != nullptr && shield_.JavaVerifiedCount() == 1u);
    }
    if (needScan)
    {
        RunDeepSecurityScan(jniFnTablePtr);
    }
    return ok;
}

bool NativeEngine::VerifyAssetManifest(const std::string& canonical, const std::string& hmacHex)
{
    const bool ok = Shield::VerifyManifestHmacHex(canonical, hmacHex);
    if (!ok)
    {
        std::lock_guard<std::mutex> slk(shieldMtx_);
        shield_.RaiseThreat(Shield::FLAG_ASSET_TAMPER, 55, "MAN_HMAC", "Asset manifest HMAC invalid");
    }
    return ok;
}

void NativeEngine::MarkAssetsVerified(const std::string& rootHex)
{
    std::lock_guard<std::mutex> slk(shieldMtx_);
    shield_.MarkAssetsVerifiedOk(rootHex);
}

void NativeEngine::RunDeepSecurityScan(const void* jniFnTablePtr)
{
    // v17.0.0 CRITICAL FREEZE FIX: Execute /proc/self/maps & SHA-256 ELF scan COMPLETELY OUTSIDE shieldMtx_!
    // Lock shieldMtx_ for <2 microseconds ONLY to store the finished scan result — ZERO GL thread blocking!
    const void* const guardedFns[] = {
        reinterpret_cast<const void*>(&Shield::NativeRuntimeScanner::ReadMonotonicClocks),
        reinterpret_cast<const void*>(&Shield::NativeRuntimeScanner::ReadOsEntropy64),
        reinterpret_cast<const void*>(&Shield::VerifyManifestHmacHex),
    };
    const auto r = nativeScanner_.RunFullScan(guardedFns, 3, jniFnTablePtr);
    std::lock_guard<std::mutex> slk(shieldMtx_);
    if (!r.selfTextHashHex.empty()) shield_.SetBinaryHashPrefix(r.selfTextHashHex);
    if (r.flags & Shield::FLAG_DEBUGGER_ATTACHED) shield_.RaiseThreat(Shield::FLAG_DEBUGGER_ATTACHED, 60, "N_DBG",  r.summary.c_str());
    if (r.flags & Shield::FLAG_FRIDA_DETECTED)    shield_.RaiseThreat(Shield::FLAG_FRIDA_DETECTED,    85, "N_AGNT", r.summary.c_str());
    if (r.flags & Shield::FLAG_HOOK_FRAMEWORK)    shield_.RaiseThreat(Shield::FLAG_HOOK_FRAMEWORK,    70, "N_HOOK", r.summary.c_str());
    if (r.flags & Shield::FLAG_SCRIPT_ENGINE_MAP) shield_.RaiseThreat(Shield::FLAG_SCRIPT_ENGINE_MAP, 35, "N_SCR",  r.summary.c_str());
    if (r.flags & Shield::FLAG_CODE_HASH_TAMPER)  shield_.RaiseThreat(Shield::FLAG_CODE_HASH_TAMPER,  90, "N_CODE", r.summary.c_str());
    if (r.flags & Shield::FLAG_JNI_TABLE_HOOK)    shield_.RaiseThreat(Shield::FLAG_JNI_TABLE_HOOK,    35, "N_JNIT", r.summary.c_str());
    if (r.flags & Shield::FLAG_ENV_INJECTION)     shield_.RaiseThreat(Shield::FLAG_ENV_INJECTION,     65, "N_ENV",  r.summary.c_str());
    if (r.flags & Shield::FLAG_VIRTUAL_SPACE)     shield_.RaiseThreat(Shield::FLAG_VIRTUAL_SPACE,     30, "N_VSP",  r.summary.c_str());
    if (r.flags & Shield::FLAG_ROOT_ADVISORY)     shield_.RaiseThreat(Shield::FLAG_ROOT_ADVISORY,     10, "N_ROOT", "Elevated OS env (advisory)");
}

std::string NativeEngine::GetShieldSummary() const
{
    std::lock_guard<std::mutex> slk(shieldMtx_);
    return shield_.FormatAuditSummary();
}

std::string NativeEngine::GetShieldAttestationJson() const
{
    std::lock_guard<std::mutex> slk(shieldMtx_);
    return shield_.ExportAttestationReport();
}

} // namespace ElBahdja::Android
