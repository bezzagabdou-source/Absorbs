#include "AlgiersBuilders.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace
{

using ElBahdja::Core::Vec3;
using ElBahdja::AssetForge::SceneModel;

struct Framebuffer
{
    int w = 0, h = 0;
    std::vector<Vec3> color; // Linear HDR RGB
    std::vector<float> depth;

    Framebuffer(int w_, int h_)
        : w(w_), h(h_), color(static_cast<size_t>(w_ * h_), {0, 0, 0}),
          depth(static_cast<size_t>(w_ * h_), std::numeric_limits<float>::infinity())
    {}

    void ClearMediterraneanSky(const Vec3& zenith, const Vec3& horizon)
    {
        for (int y = 0; y < h; ++y)
        {
            const float v = 1.0f - static_cast<float>(y) / std::max(h - 1, 1);
            const float t = std::pow(1.0f - v, 2.2f);
            const Vec3 sky = Vec3::Lerp(zenith, horizon, t);
            for (int x = 0; x < w; ++x)
            {
                color[static_cast<size_t>(y * w + x)] = sky;
                depth[static_cast<size_t>(y * w + x)] = std::numeric_limits<float>::infinity();
            }
        }
    }

    static float AcesTone(float x) noexcept
    {
        const float a = 2.51f, b = 0.03f, c = 2.43f, d = 0.59f, e = 0.14f;
        return ElBahdja::Core::Clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0f, 1.0f);
    }

    bool WritePPM(const std::string& path) const
    {
        std::ofstream ofs(path, std::ios::binary);
        if (!ofs) return false;
        ofs << "P6\n" << w << " " << h << "\n255\n";
        std::vector<uint8_t> row(static_cast<size_t>(w * 3));
        for (int y = 0; y < h; ++y)
        {
            for (int x = 0; x < w; ++x)
            {
                Vec3 c = color[static_cast<size_t>(y * w + x)];
                // Subtle vivid Mediterranean vibrance boost before ACES
                const float luma = c.x * 0.2126f + c.y * 0.7152f + c.z * 0.0722f;
                c = Vec3::Lerp({luma, luma, luma}, c, 1.22f);
                c = {std::max(0.0f, c.x), std::max(0.0f, c.y), std::max(0.0f, c.z)};
                c = {AcesTone(c.x * 0.92f), AcesTone(c.y * 0.92f), AcesTone(c.z * 0.92f)};
                // Linear -> sRGB
                auto to8 = [](float v) -> uint8_t
                {
                    v = ElBahdja::Core::Clamp(v, 0.0f, 1.0f);
                    const float s = std::pow(v, 1.0f / 2.2f);
                    return static_cast<uint8_t>(ElBahdja::Core::Clamp(s * 255.0f + 0.5f, 0.0f, 255.0f));
                };
                row[static_cast<size_t>(x * 3 + 0)] = to8(c.x);
                row[static_cast<size_t>(x * 3 + 1)] = to8(c.y);
                row[static_cast<size_t>(x * 3 + 2)] = to8(c.z);
            }
            ofs.write(reinterpret_cast<const char*>(row.data()), static_cast<std::streamsize>(row.size()));
        }
        return ofs.good();
    }
};

struct Camera
{
    Vec3 eye;
    Vec3 target;
    float fovDeg = 46.0f;
};

void RenderSceneViewport(Framebuffer& fb, int vx, int vy, int vw, int vh,
                         const SceneModel& model, const Camera& cam, const Vec3& sunDir)
{
    const Vec3 fwd = (cam.target - cam.eye).Normalized();
    const Vec3 right = fwd.Cross({0, 1, 0}).Normalized();
    const Vec3 up = right.Cross(fwd).Normalized();
    const float aspect = static_cast<float>(vw) / std::max(vh, 1);
    const float f = 1.0f / std::tan(ElBahdja::Core::DegToRad(cam.fovDeg * 0.5f));
    const Vec3 L = sunDir.Normalized();
    const Vec3 sunCol{2.65f, 2.48f, 2.12f};
    const Vec3 skyCol{0.34f, 0.58f, 0.96f};
    const Vec3 bounceCol{0.42f, 0.36f, 0.26f};

    auto project = [&](const Vec3& p, float& sx, float& sy, float& cz) -> bool
    {
        const Vec3 rel = p - cam.eye;
        const float cx = rel.Dot(right);
        const float cy = rel.Dot(up);
        cz = rel.Dot(fwd);
        if (cz < 0.08f) return false;
        const float ndcX = (cx * f / aspect) / cz;
        const float ndcY = (cy * f) / cz;
        sx = vx + (ndcX * 0.5f + 0.5f) * vw;
        sy = vy + (1.0f - (ndcY * 0.5f + 0.5f)) * vh;
        return true;
    };

    for (const auto& sm : model.submeshes)
    {
        const auto& mat = model.materials[static_cast<size_t>(sm.materialIndex)];
        const Vec3 baseLin{
            ElBahdja::AssetForge::SrgbToLinear(mat.baseColor.r),
            ElBahdja::AssetForge::SrgbToLinear(mat.baseColor.g),
            ElBahdja::AssetForge::SrgbToLinear(mat.baseColor.b)
        };
        const float alpha = mat.baseColor.a;

        for (size_t i = 0; i + 2 < sm.indices.size(); i += 3)
        {
            const auto& v0 = sm.vertices[sm.indices[i + 0]];
            const auto& v1 = sm.vertices[sm.indices[i + 1]];
            const auto& v2 = sm.vertices[sm.indices[i + 2]];

            float x0, y0, z0, x1, y1, z1, x2, y2, z2;
            if (!project(v0.pos, x0, y0, z0)) continue;
            if (!project(v1.pos, x1, y1, z1)) continue;
            if (!project(v2.pos, x2, y2, z2)) continue;

            const float area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
            if (!mat.doubleSided && area > 0.0f) continue; // Screen-space back-face cull (Y flipped)
            if (std::abs(area) < 1e-4f) continue;

            const int minX = std::max(vx, static_cast<int>(std::floor(std::min({x0, x1, x2}))));
            const int maxX = std::min(vx + vw - 1, static_cast<int>(std::ceil(std::max({x0, x1, x2}))));
            const int minY = std::max(vy, static_cast<int>(std::floor(std::min({y0, y1, y2}))));
            const int maxY = std::min(vy + vh - 1, static_cast<int>(std::ceil(std::max({y0, y1, y2}))));

            const float invArea = 1.0f / area;
            const Vec3 triCenter = (v0.pos + v1.pos + v2.pos) * (1.0f / 3.0f);
            Vec3 faceN = (v1.pos - v0.pos).Cross(v2.pos - v0.pos).Normalized();
            if (mat.doubleSided && faceN.Dot(cam.eye - triCenter) < 0.0f) faceN = -faceN;

            // Stylized crisp PBR shading per-triangle (fast & razor-sharp architectural clarity)
            const Vec3 V = (cam.eye - triCenter).Normalized();
            const Vec3 H = (L + V).Normalized();
            const float ndl = std::max(faceN.Dot(L), 0.0f);
            const float ndh = std::max(faceN.Dot(H), 0.0f);
            const float ndv = std::max(faceN.Dot(V), 0.0f);
            const float hemi = faceN.y * 0.5f + 0.5f;

            const float specPow = ElBahdja::Core::Lerp(140.0f, 8.0f, mat.roughness * mat.roughness);
            const float fresnel = 0.04f + 0.96f * std::pow(1.0f - ndv, 4.0f);
            const Vec3 diffCol = baseLin * (1.0f - mat.metallic * 0.85f);
            const Vec3 specTint = Vec3::Lerp({1.0f, 1.0f, 1.0f}, baseLin, mat.metallic);
            const float specStr = std::pow(ndh, specPow) * (0.35f + 0.9f * (1.0f - mat.roughness)) * (mat.metallic * 0.8f + fresnel);

            // Subtle ambient occlusion toward ground contact
            const float ao = ElBahdja::Core::Lerp(0.76f, 1.0f, ElBahdja::Core::Smoothstep(-0.2f, 2.5f, triCenter.y));
            const Vec3 amb = Vec3::Lerp(bounceCol, skyCol, hemi) * 0.55f * ao;
            Vec3 lit{
                diffCol.x * (amb.x + sunCol.x * ndl) + specTint.x * sunCol.x * specStr + mat.emissive.x * 2.2f,
                diffCol.y * (amb.y + sunCol.y * ndl) + specTint.y * sunCol.y * specStr + mat.emissive.y * 2.2f,
                diffCol.z * (amb.z + sunCol.z * ndl) + specTint.z * sunCol.z * specStr + mat.emissive.z * 2.2f
            };

            const float iz0 = 1.0f / z0, iz1 = 1.0f / z1, iz2 = 1.0f / z2;
            for (int py = minY; py <= maxY; ++py)
            {
                const float fy = py + 0.5f;
                for (int px = minX; px <= maxX; ++px)
                {
                    const float fx = px + 0.5f;
                    const float w0 = ((x1 - fx) * (y2 - fy) - (y1 - fy) * (x2 - fx)) * invArea;
                    const float w1 = ((x2 - fx) * (y0 - fy) - (y2 - fy) * (x0 - fx)) * invArea;
                    const float w2 = 1.0f - w0 - w1;
                    if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;

                    const float z = 1.0f / (w0 * iz0 + w1 * iz1 + w2 * iz2);
                    const size_t idx = static_cast<size_t>(py * fb.w + px);
                    if (z < fb.depth[idx])
                    {
                        if (alpha >= 0.99f)
                        {
                            fb.depth[idx] = z;
                            fb.color[idx] = lit;
                        }
                        else
                        {
                            fb.color[idx] = Vec3::Lerp(fb.color[idx], lit, alpha);
                        }
                    }
                }
            }
        }
    }
}

void DrawBorder(Framebuffer& fb, int x, int y, int w, int h)
{
    const Vec3 col{0.05f, 0.08f, 0.12f};
    for (int i = x; i < x + w; ++i)
    {
        fb.color[static_cast<size_t>(y * fb.w + i)] = col;
        fb.color[static_cast<size_t>((y + h - 1) * fb.w + i)] = col;
    }
    for (int j = y; j < y + h; ++j)
    {
        fb.color[static_cast<size_t>(j * fb.w + x)] = col;
        fb.color[static_cast<size_t>(j * fb.w + x + w - 1)] = col;
    }
}

} // namespace

int main(int argc, char** argv)
{
    const std::string outDir = (argc > 1) ? argv[1] : "Content/Renders";
    std::filesystem::create_directories(outDir);

    using namespace ElBahdja::AssetForge;
    const Vec3 zenith{0.03f, 0.24f, 0.85f};
    const Vec3 horizon{0.38f, 0.78f, 1.05f};
    const Vec3 sun{0.58f, 0.72f, 0.38f};

    // 1. Panorama of assembled AlgiersDistrictChunk.glb (1280 x 720) — full 92m Maqam Echahid + boulevard unobstructed!
    {
        Framebuffer fb(1280, 720);
        fb.ClearMediterraneanSky(zenith, horizon);
        auto scene = BuildAlgiersDistrictShowcase();
        RenderSceneViewport(fb, 0, 0, 1280, 720, scene, {{-12.0f, 18.0f, 136.0f}, {0.0f, 36.0f, -12.0f}, 54.0f}, sun);
        fb.WritePPM(outDir + "/render_algiers_panorama.ppm");
        std::cout << "[RENDER] render_algiers_panorama.ppm (tris=" << scene.TotalTriangles() << ")\n";
    }

    // 2. 2x2 Architecture Sheet: Maqam Echahid, Algiers Mosque, Ketchaoua Mosque, Cafe El Bahdja
    {
        Framebuffer fb(1200, 800);
        fb.ClearMediterraneanSky(zenith, horizon);
        RenderSceneViewport(fb,   0,   0, 600, 400, BuildMaqamEchahid(),                 {{ 72, 42, 142}, {0, 45, 0}, 44.0f}, sun);
        RenderSceneViewport(fb, 600,   0, 600, 400, BuildAlgiersMosque(),                {{ 30, 18,  44}, {1, 14, 1}, 46.0f}, sun);
        RenderSceneViewport(fb,   0, 400, 600, 400, BuildKetchaouaMosque(),              {{-34, 21,  54}, {0, 18, 0}, 46.0f}, sun);
        RenderSceneViewport(fb, 600, 400, 600, 400, BuildAlgiersHaussmannBuilding(true), {{ 19,  9,  27}, {0, 7.8f, 0}, 46.0f}, sun);
        DrawBorder(fb, 0, 0, 600, 400); DrawBorder(fb, 600, 0, 600, 400);
        DrawBorder(fb, 0, 400, 600, 400); DrawBorder(fb, 600, 400, 600, 400);
        fb.WritePPM(outDir + "/render_landmarks_sheet.ppm");
        std::cout << "[RENDER] render_landmarks_sheet.ppm\n";
    }

    // 3. 2x2 Hero, TMAX 560 & Algerian Cars + Weapons Sheet
    {
        Framebuffer fb(1200, 800);
        fb.ClearMediterraneanSky({0.14f, 0.22f, 0.36f}, {0.42f, 0.56f, 0.72f});
        const auto cars = ElBahdja::Core::GetAlgerianCarCatalog();
        RenderSceneViewport(fb,   0,   0, 600, 400, BuildHeroLacoste(),        {{ 1.35f, 1.32f, -2.85f}, {0.0f, 1.08f, -0.04f}, 42.0f}, {0.5f, 0.7f, -0.5f});
        RenderSceneViewport(fb, 600,   0, 600, 400, BuildYamahaTMAX560(),      {{ 2.55f, 1.15f, -2.05f}, {0.0f, 0.68f,  0.08f}, 42.0f}, {0.6f, 0.7f, -0.4f});
        RenderSceneViewport(fb,   0, 400, 600, 400, BuildAlgerianCar(cars[0]), {{ 4.35f, 1.62f, -4.15f}, {0.0f, 0.68f,  0.0f},  40.0f}, {0.6f, 0.7f, -0.4f});
        RenderSceneViewport(fb, 600, 400, 600, 400, BuildAlgerianCar(cars[2]), {{ 4.35f, 1.62f, -4.15f}, {0.0f, 0.68f,  0.0f},  40.0f}, {0.6f, 0.7f, -0.4f});
        DrawBorder(fb, 0, 0, 600, 400); DrawBorder(fb, 600, 0, 600, 400);
        DrawBorder(fb, 0, 400, 600, 400); DrawBorder(fb, 600, 400, 600, 400);
        fb.WritePPM(outDir + "/render_hero_vehicles_sheet.ppm");
        std::cout << "[RENDER] render_hero_vehicles_sheet.ppm\n";
    }

    // 4. 2x1 Weapons Macro Sheet: Okapi Krondari Knife & 9mm Pistol
    {
        Framebuffer fb(1200, 480);
        fb.ClearMediterraneanSky({0.10f, 0.14f, 0.20f}, {0.26f, 0.34f, 0.44f});
        RenderSceneViewport(fb,   0, 0, 600, 480, BuildWeaponKrondari(),  {{0.40f, 0.06f,  0.00f}, {0.0f, 0.00f,  0.00f}, 36.0f}, {0.7f, 0.6f, -0.4f});
        RenderSceneViewport(fb, 600, 0, 600, 480, BuildWeaponPistol9mm(), {{0.35f, 0.04f, -0.01f}, {0.0f, -0.02f, -0.01f}, 36.0f}, {0.7f, 0.6f, -0.4f});
        DrawBorder(fb, 0, 0, 600, 480); DrawBorder(fb, 600, 0, 600, 480);
        fb.WritePPM(outDir + "/render_weapons_sheet.ppm");
        std::cout << "[RENDER] render_weapons_sheet.ppm\n";
    }

    return 0;
}
