#include "render/raster.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/profiler.hpp"

// Third-party single-header libraries are compiled with the vendor's warning
// profile, not ours (docs/DECISIONS.md: warnings-as-errors applies to our code).
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wnarrowing"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wdouble-promotion"
#pragma GCC diagnostic ignored "-Woverflow"
#endif
#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include "third_party/font8x8/font8x8_basic.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb/stb_image_write.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

namespace homti::render {
namespace {

using math::Color;
using math::Vec3;

// ACES filmic approximation (Narkowicz) — matches the brief's tonemapping step.
Color acesTonemap(Color c, float exposure) {
    auto tm = [exposure](float v) {
        v *= exposure;
        const float a = 2.51f, b = 0.03f, cc = 2.43f, d = 0.59f, e = 0.14f;
        const float num = v * (a * v + b);
        const float den = v * (cc * v + d) + e;
        return math::clampf(num / den, 0.0f, 1.0f);
    };
    return {tm(c.r), tm(c.g), tm(c.b), 1.0f};
}

Color linearToSrgb(Color c) {
    auto enc = [](float v) {
        return v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f;
    };
    return {enc(c.r), enc(c.g), enc(c.b), c.a};
}

/// Nearest sample on the chosen mip level. Sizes are powers of two, so the
/// repeat wrap is a single mask — this is the hot path of the renderer and
/// must stay branch-light (one level is picked per triangle, not per pixel).
Color sampleTexture(const Texture& t, float u, float v, int level) {
    const std::uint8_t* data = t.rgba.data();
    int size = t.width;
    if (level > 0 && level <= static_cast<int>(t.mips.size())) {
        const Texture::Mip& mip = t.mips[static_cast<std::size_t>(level - 1)];
        data = mip.rgba.data();
        size = mip.size;
    }
    if (size < 2 || data == nullptr)
        return {1.0f, 1.0f, 1.0f, 1.0f};

    const int mask = size - 1;
    const int x = static_cast<int>(u * static_cast<float>(size)) & mask;
    const int y = static_cast<int>(v * static_cast<float>(size)) & mask;
    const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(size) +
                           static_cast<std::size_t>(x)) *
                          4u;
    return {data[i] / 255.0f, data[i + 1] / 255.0f, data[i + 2] / 255.0f, 1.0f};
}

/// Area-based mip selection: how many texels does one pixel cover on this
/// triangle? Chosen once per triangle so the pixel loop stays cheap.
} // namespace

int RasterBackend::pickMipLevel(const Texture& t,
                                const ShadedVertex& a,
                                const ShadedVertex& b,
                                const ShadedVertex& c) {
    const float su1 = b.u - a.u;
    const float sv1 = b.v - a.v;
    const float su2 = c.u - a.u;
    const float sv2 = c.v - a.v;
    const float uvArea = math::absv(su1 * sv2 - su2 * sv1) * static_cast<float>(t.width) *
                         static_cast<float>(t.height);
    const float screenArea =
        math::absv((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y)) * 0.5f;
    const float texelsPerPixel = std::sqrt(uvArea / math::maxf(screenArea, 1.0f));
    if (texelsPerPixel <= 1.0f)
        return 0;
    int level = static_cast<int>(std::log2(texelsPerPixel));
    const int maxLevel = static_cast<int>(t.mips.size());
    if (level > maxLevel)
        level = maxLevel;
    return level < 0 ? 0 : level;
}

namespace {

std::uint32_t hash3(int x, int y, int z) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 73856093u ^
                      static_cast<std::uint32_t>(y) * 19349663u ^
                      static_cast<std::uint32_t>(z) * 83492791u;
    h ^= h >> 13u;
    h *= 0x5bd1e995u;
    h ^= h >> 15u;
    return h;
}

} // namespace

void RasterBackend::resize(int width, int height) {
    if (width < 1)
        width = 1;
    if (height < 1)
        height = 1;
    width_ = width;
    height_ = height;
    color_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_) * 4u, 0);
    depth_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), 1.0f);
}

void RasterBackend::beginFrame(const Camera& camera, const Scene& scene) {
    frameStartNs_ = profiler::nowNs();
    stats_ = RenderStats{};

    camera_ = camera;
    view_ = camera.view();
    proj_ = camera.projection(static_cast<float>(width_) / static_cast<float>(height_));
    camPos_ = camera.position();
    scene_ = &scene;
    sky_ = scene.sky();
    key_ = scene.keyLight();
    for (int i = 0; i < kMaxPointLights; ++i)
        points_[i] = scene.pointLight(i);

    std::fill(depth_.begin(), depth_.end(), 1.0f);
    drawSky(camera);
}

void RasterBackend::drawSky(const Camera& camera) {
    const Vec3 fwd = (camera.target() - camera.position()).normalized();
    const Vec3 right = fwd.cross({0.0f, 1.0f, 0.0f}).normalized();
    const Vec3 up = right.cross(fwd).normalized();
    const float tanHalf = std::tan(math::degToRad(camera.fovYDeg()) * 0.5f);
    const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    const Vec3 sunDir = sky_.sunDirection.normalized();

    for (int y = 0; y < height_; ++y) {
        const float ndcY =
            1.0f - 2.0f * (static_cast<float>(y) + 0.5f) / static_cast<float>(height_);
        for (int x = 0; x < width_; ++x) {
            const float ndcX =
                2.0f * (static_cast<float>(x) + 0.5f) / static_cast<float>(width_) - 1.0f;
            Vec3 dir = fwd + right * (ndcX * tanHalf * aspect) + up * (ndcY * tanHalf);
            dir = dir.normalized();

            Color c;
            if (dir.y >= 0.0f) {
                const float t = math::smoothstepf(0.0f, 0.38f, dir.y);
                c = math::lerp(sky_.horizon, sky_.top, t);
            } else {
                const float t = math::clampf(-dir.y * 2.2f, 0.0f, 1.0f);
                c = math::lerp(sky_.horizon, sky_.ground, t);
            }

            // sun / lamp glow near the horizon
            const float sd = math::maxf(dir.dot(sunDir), 0.0f);
            const float glow = std::pow(sd, 48.0f) * sky_.sunGlow * 2.4f +
                               std::pow(sd, 6.0f) * sky_.sunGlow * 0.35f;
            c.r = math::minf(1.0f, c.r + sky_.sunColor.r * glow);
            c.g = math::minf(1.0f, c.g + sky_.sunColor.g * glow);
            c.b = math::minf(1.0f, c.b + sky_.sunColor.b * glow);

            // dusk stars, quantised on the direction so they do not swim
            if (sky_.starAmount > 0.0f && dir.y > 0.06f) {
                const int qx = static_cast<int>(dir.x * 420.0f);
                const int qy = static_cast<int>(dir.y * 420.0f);
                const int qz = static_cast<int>(dir.z * 420.0f);
                const std::uint32_t h = hash3(qx, qy, qz);
                if ((h & 0x3FFu) < static_cast<std::uint32_t>(2.0f * sky_.starAmount)) {
                    const float bright =
                        0.55f + 0.45f * static_cast<float>((h >> 10u) & 0xFFu) / 255.0f;
                    c.r = math::minf(1.0f, c.r + bright * 0.5f);
                    c.g = math::minf(1.0f, c.g + bright * 0.55f);
                    c.b = math::minf(1.0f, c.b + bright * 0.7f);
                }
            }

            const Color out = linearToSrgb(acesTonemap(c, exposure_));
            const std::size_t idx =
                (static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                 static_cast<std::size_t>(x)) *
                4;
            color_[idx + 0] = static_cast<std::uint8_t>(out.r * 255.0f + 0.5f);
            color_[idx + 1] = static_cast<std::uint8_t>(out.g * 255.0f + 0.5f);
            color_[idx + 2] = static_cast<std::uint8_t>(out.b * 255.0f + 0.5f);
            color_[idx + 3] = 255;
        }
    }
}

Color RasterBackend::shadeVertex(const Vec3& worldPos,
                                 const Vec3& normal,
                                 const Color& albedo,
                                 const Material& mat,
                                 const Vec3& viewPos,
                                 float& outFog) const {
    const Vec3 n = normal.normalized();
    const Vec3 toCam = (camPos_ - worldPos).normalized();

    // hemisphere ambient: cool skylight above, warm bounce from the asphalt
    const float hemi = 0.5f + 0.5f * n.y;
    const Color skyTerm = sky_.top * (0.55f * hemi);
    const Color groundTerm = sky_.ground * (0.65f * (1.0f - hemi));
    Color result{
        albedo.r * (skyTerm.r + groundTerm.r),
        albedo.g * (skyTerm.g + groundTerm.g),
        albedo.b * (skyTerm.b + groundTerm.b),
        1.0f,
    };

    // key (sun) light
    if (key_.enabled) {
        const Vec3 l = (-key_.direction).normalized();
        const float ndl = math::maxf(n.dot(l), 0.0f);
        if (ndl > 0.0f) {
            result.r += albedo.r * key_.color.r * key_.intensity * ndl;
            result.g += albedo.g * key_.color.g * key_.intensity * ndl;
            result.b += albedo.b * key_.color.b * key_.intensity * ndl;

            // Blinn specular, tighter for smooth materials
            const Vec3 h = (l + toCam).normalized();
            const float shin = math::lerpf(8.0f, 96.0f, 1.0f - mat.roughness);
            const float spec = std::pow(math::maxf(n.dot(h), 0.0f), shin) * (1.0f - mat.roughness) *
                               (0.25f + mat.metalness);
            result.r += key_.color.r * key_.intensity * spec;
            result.g += key_.color.g * key_.intensity * spec;
            result.b += key_.color.b * key_.intensity * spec;
        }
    }

    // point lights (street lamps), max 2 real + fakes handled as emissive
    for (const PointLight& p : points_) {
        if (!p.enabled)
            continue;
        const Vec3 toL = p.position - worldPos;
        const float d = toL.length();
        if (d > p.radius || d < 1e-4f)
            continue;
        const Vec3 l = toL / d;
        const float att = math::squaref(1.0f - math::clampf(d / p.radius, 0.0f, 1.0f));
        const float ndl = math::maxf(n.dot(l), 0.0f);
        const float k = p.intensity * att * (p.fake ? 0.35f : 1.0f);
        result.r += albedo.r * p.color.r * k * ndl;
        result.g += albedo.g * p.color.g * k * ndl;
        result.b += albedo.b * p.color.b * k * ndl;
    }

    // emissive (windows, lamp globes, HUD markers)
    if (mat.emissiveIntensity > 0.0f) {
        result.r += mat.emissive.r * mat.emissiveIntensity;
        result.g += mat.emissive.g * mat.emissiveIntensity;
        result.b += mat.emissive.b * mat.emissiveIntensity;
    }

    // distance haze is mixed per pixel (after the texture sample) so a
    // textured surface is not hazed twice
    const float dist = viewPos.length();
    outFog = 1.0f - std::exp(-sky_.fogDensity * dist);

    return {result.r, result.g, result.b, 1.0f};
}

void RasterBackend::draw(const Mesh& mesh, const math::Mat4& xform, const Material& material) {
    if (mesh.empty())
        return;
    ++stats_.drawCalls;

    tex_ = nullptr;
    if (material.albedoMap >= 0 && scene_ != nullptr)
        tex_ = scene_->texture(material.albedoMap);

    const int vcount = static_cast<int>(mesh.vertices.size());
    scratchWorld_.resize(static_cast<std::size_t>(vcount));
    scratchView_.resize(static_cast<std::size_t>(vcount));
    scratchShaded_.resize(static_cast<std::size_t>(vcount));

    for (int i = 0; i < vcount; ++i) {
        const Vertex& v = mesh.vertices[static_cast<std::size_t>(i)];
        const Vec3 world = xform.transformPoint(v.pos);
        const Vec3 nrm = xform.transformDir(v.normal).normalized();
        const Vec3 view = view_.transformPoint(world);
        scratchWorld_[static_cast<std::size_t>(i)] = world;
        scratchView_[static_cast<std::size_t>(i)] = view;

        const Color albedo{v.color.r * material.albedo.r,
                           v.color.g * material.albedo.g,
                           v.color.b * material.albedo.b,
                           1.0f};
        float fog = 0.0f;
        const Color lit = shadeVertex(world, nrm, albedo, material, view, fog);

        // project
        const float cw =
            proj_.m[3] * view.x + proj_.m[7] * view.y + proj_.m[11] * view.z + proj_.m[15];
        const float invW = (cw != 0.0f) ? 1.0f / cw : 0.0f;
        const float cx =
            proj_.m[0] * view.x + proj_.m[4] * view.y + proj_.m[8] * view.z + proj_.m[12];
        const float cy =
            proj_.m[1] * view.x + proj_.m[5] * view.y + proj_.m[9] * view.z + proj_.m[13];
        const float cz =
            proj_.m[2] * view.x + proj_.m[6] * view.y + proj_.m[10] * view.z + proj_.m[14];

        ShadedVertex sv;
        sv.x = (cx * invW * 0.5f + 0.5f) * static_cast<float>(width_);
        sv.y = (1.0f - (cy * invW * 0.5f + 0.5f)) * static_cast<float>(height_);
        sv.z = cz * invW;
        sv.invW = invW;
        sv.c = lit;
        sv.u = v.u * material.uvTiling.x;
        sv.v = v.v * material.uvTiling.y;
        sv.fog = fog;
        scratchShaded_[static_cast<std::size_t>(i)] = sv;
    }

    const bool additive = material.additive > 0.5f;
    const std::uint32_t icount = static_cast<std::uint32_t>(mesh.indices.size());
    for (std::uint32_t i = 0; i + 2 < icount; i += 3) {
        const auto i0 = mesh.indices[i];
        const auto i1 = mesh.indices[i + 1];
        const auto i2 = mesh.indices[i + 2];
        if (i0 >= static_cast<std::uint32_t>(vcount) || i1 >= static_cast<std::uint32_t>(vcount) ||
            i2 >= static_cast<std::uint32_t>(vcount)) {
            continue;
        }

        const Vec3& p0 = scratchView_[i0];
        const Vec3& p1 = scratchView_[i1];
        const Vec3& p2 = scratchView_[i2];

        // near-plane clip (view space, camera looks down -Z)
        const float nearZ = camera_.params().zNear;
        const int behind0 = (p0.z > -nearZ) ? 1 : 0;
        const int behind1 = (p1.z > -nearZ) ? 1 : 0;
        const int behind2 = (p2.z > -nearZ) ? 1 : 0;
        const int behind = behind0 + behind1 + behind2;
        if (behind == 3) {
            ++stats_.trianglesCulled;
            continue;
        }

        if (behind == 0) {
            // backface cull: front faces have the normal facing the camera
            const Vec3 e1 = p1 - p0;
            const Vec3 e2 = p2 - p0;
            const Vec3 fn = e1.cross(e2);
            if (fn.dot(p0) > 0.0f) {
                ++stats_.trianglesCulled;
                continue;
            }
            rasterTriangle(scratchShaded_[i0], scratchShaded_[i1], scratchShaded_[i2], additive);
            ++stats_.triangles;
        } else {
            // clip the partially-visible triangle against the near plane
            const Vec3 pts[3] = {p0, p1, p2};
            const ShadedVertex sv[3] = {scratchShaded_[i0], scratchShaded_[i1], scratchShaded_[i2]};
            Vec3 cp[4];
            ShadedVertex cs[4];
            int n = 0;
            for (int e = 0; e < 3; ++e) {
                const int a = e;
                const int b = (e + 1) % 3;
                const bool ain = pts[a].z <= -nearZ;
                const bool bin = pts[b].z <= -nearZ;
                if (ain) {
                    cp[n] = pts[a];
                    cs[n] = sv[a];
                    ++n;
                }
                if (ain != bin) {
                    const float t = (-nearZ - pts[a].z) / (pts[b].z - pts[a].z);
                    cp[n] = pts[a] + (pts[b] - pts[a]) * t;
                    cs[n] = ShadedVertex{};
                    cs[n].c = math::lerp(sv[a].c, sv[b].c, t);
                    cs[n].u = math::lerpf(sv[a].u, sv[b].u, t);
                    cs[n].v = math::lerpf(sv[a].v, sv[b].v, t);
                    cs[n].fog = math::lerpf(sv[a].fog, sv[b].fog, t);
                    // screen position re-projected from the clipped view point
                    const float cw = proj_.m[3] * cp[n].x + proj_.m[7] * cp[n].y +
                                     proj_.m[11] * cp[n].z + proj_.m[15];
                    const float iw = (cw != 0.0f) ? 1.0f / cw : 0.0f;
                    const float cx = proj_.m[0] * cp[n].x + proj_.m[4] * cp[n].y +
                                     proj_.m[8] * cp[n].z + proj_.m[12];
                    const float cy = proj_.m[1] * cp[n].x + proj_.m[5] * cp[n].y +
                                     proj_.m[9] * cp[n].z + proj_.m[13];
                    const float cz = proj_.m[2] * cp[n].x + proj_.m[6] * cp[n].y +
                                     proj_.m[10] * cp[n].z + proj_.m[14];
                    cs[n].x = (cx * iw * 0.5f + 0.5f) * static_cast<float>(width_);
                    cs[n].y = (1.0f - (cy * iw * 0.5f + 0.5f)) * static_cast<float>(height_);
                    cs[n].z = cz * iw;
                    cs[n].invW = iw;
                    ++n;
                }
            }
            if (n >= 3) {
                rasterTriangle(cs[0], cs[1], cs[2], additive);
                ++stats_.triangles;
            }
            if (n >= 4) {
                rasterTriangle(cs[0], cs[2], cs[3], additive);
                ++stats_.triangles;
            }
        }
    }
}

void RasterBackend::rasterTriangle(const ShadedVertex& v0,
                                   const ShadedVertex& v1,
                                   const ShadedVertex& v2,
                                   bool additive) {
    const float area = (v1.x - v0.x) * (v2.y - v0.y) - (v2.x - v0.x) * (v1.y - v0.y);
    if (math::absv(area) < 1e-6f)
        return;

    int minX = static_cast<int>(math::minf(v0.x, math::minf(v1.x, v2.x)));
    int maxX = static_cast<int>(math::maxf(v0.x, math::maxf(v1.x, v2.x)));
    int minY = static_cast<int>(math::minf(v0.y, math::minf(v1.y, v2.y)));
    int maxY = static_cast<int>(math::maxf(v0.y, math::maxf(v1.y, v2.y)));
    if (minX < 0)
        minX = 0;
    if (minY < 0)
        minY = 0;
    if (maxX >= width_)
        maxX = width_ - 1;
    if (maxY >= height_)
        maxY = height_ - 1;
    if (minX > maxX || minY > maxY)
        return;

    const float invArea = 1.0f / area;
    const float zBias = -1e-5f;
    // Hoisted out of the pixel loop: plot() writes bytes, and a byte store
    // may alias any member under the strict-aliasing rules, which would force
    // a reload of every member on every pixel.
    const Texture* const tex = tex_;
    const Color fogColor = sky_.fogColor;
    const float exposure = exposure_;
    // Counted in a local and folded into stats_ once: a per-pixel member
    // increment would have to be reloaded after every plot() byte store.
    int pixels = 0;
    const int mipLevel = (tex != nullptr) ? pickMipLevel(*tex, v0, v1, v2) : 0;

    for (int y = minY; y <= maxY; ++y) {
        const float py = static_cast<float>(y) + 0.5f;
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float w0 = ((v1.x - px) * (v2.y - py) - (v2.x - px) * (v1.y - py)) * invArea;
            const float w1 = ((v2.x - px) * (v0.y - py) - (v0.x - px) * (v2.y - py)) * invArea;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
                continue;

            const float z = w0 * v0.z + w1 * v1.z + w2 * v2.z;
            const std::size_t di = static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                                   static_cast<std::size_t>(x);
            if (z + zBias >= depth_[di])
                continue;

            // perspective-correct attribute interpolation
            const float iw0 = w0 * v0.invW;
            const float iw1 = w1 * v1.invW;
            const float iw2 = w2 * v2.invW;
            const float invSum = 1.0f / (iw0 + iw1 + iw2 + 1e-12f);
            Color c;
            c.r = (v0.c.r * iw0 + v1.c.r * iw1 + v2.c.r * iw2) * invSum;
            c.g = (v0.c.g * iw0 + v1.c.g * iw1 + v2.c.g * iw2) * invSum;
            c.b = (v0.c.b * iw0 + v1.c.b * iw1 + v2.c.b * iw2) * invSum;
            const float fog = (v0.fog * iw0 + v1.fog * iw1 + v2.fog * iw2) * invSum;

            if (tex != nullptr) {
                const float u = (v0.u * iw0 + v1.u * iw1 + v2.u * iw2) * invSum;
                const float v = (v0.v * iw0 + v1.v * iw1 + v2.v * iw2) * invSum;
                const Color texel = sampleTexture(*tex, u, v, mipLevel);
                c.r *= texel.r;
                c.g *= texel.g;
                c.b *= texel.b;
            }

            c.r = math::lerpf(c.r, fogColor.r, fog);
            c.g = math::lerpf(c.g, fogColor.g, fog);
            c.b = math::lerpf(c.b, fogColor.b, fog);

            const Color out = linearToSrgb(acesTonemap(c, exposure));
            plot(x, y, z, out, 1.0f, additive);
            ++pixels;
        }
    }
    stats_.pixelsShaded += pixels;
}

void RasterBackend::plot(int x, int y, float depth, const Color& c, float alpha, bool additive) {
    if (x < 0 || y < 0 || x >= width_ || y >= height_)
        return;
    const std::size_t di = static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                           static_cast<std::size_t>(x);
    const std::size_t ci = di * 4;
    auto to8 = [](float v) {
        return static_cast<std::uint8_t>(math::clampf(v, 0.0f, 1.0f) * 255.0f + 0.5f);
    };
    if (additive) {
        const float r = static_cast<float>(color_[ci + 0]) / 255.0f + c.r * alpha;
        const float g = static_cast<float>(color_[ci + 1]) / 255.0f + c.g * alpha;
        const float b = static_cast<float>(color_[ci + 2]) / 255.0f + c.b * alpha;
        color_[ci + 0] = to8(r);
        color_[ci + 1] = to8(g);
        color_[ci + 2] = to8(b);
        return; // additive glow never writes depth
    }
    color_[ci + 0] = to8(math::lerpf(static_cast<float>(color_[ci + 0]) / 255.0f, c.r, alpha));
    color_[ci + 1] = to8(math::lerpf(static_cast<float>(color_[ci + 1]) / 255.0f, c.g, alpha));
    color_[ci + 2] = to8(math::lerpf(static_cast<float>(color_[ci + 2]) / 255.0f, c.b, alpha));
    color_[ci + 3] = 255;
    if (depth < depth_[di])
        depth_[di] = depth;
}

void RasterBackend::drawBlobShadow(float x, float z, float radius, float strength) {
    // project the centre and a point on the rim to get a screen radius
    const Vec3 world{x, 0.02f, z};
    const Vec3 view = view_.transformPoint(world);
    if (view.z > -camera_.params().zNear)
        return;
    const float cw = proj_.m[3] * view.x + proj_.m[7] * view.y + proj_.m[11] * view.z + proj_.m[15];
    if (cw <= 1e-6f)
        return;
    const float iw = 1.0f / cw;
    const float cx =
        (proj_.m[0] * view.x + proj_.m[4] * view.y + proj_.m[8] * view.z + proj_.m[12]) * iw;
    const float cy =
        (proj_.m[1] * view.x + proj_.m[5] * view.y + proj_.m[9] * view.z + proj_.m[13]) * iw;
    const float sx = (cx * 0.5f + 0.5f) * static_cast<float>(width_);
    const float sy = (1.0f - (cy * 0.5f + 0.5f)) * static_cast<float>(height_);

    const Vec3 rimView = view_.transformPoint({x + radius, 0.02f, z});
    float radiusPx = 8.0f;
    if (rimView.z < -camera_.params().zNear) {
        const float rcw =
            proj_.m[3] * rimView.x + proj_.m[7] * rimView.y + proj_.m[11] * rimView.z + proj_.m[15];
        if (rcw > 1e-6f) {
            const float riw = 1.0f / rcw;
            const float rx = (proj_.m[0] * rimView.x + proj_.m[4] * rimView.y +
                              proj_.m[8] * rimView.z + proj_.m[12]) *
                             riw;
            radiusPx = math::absv((rx * 0.5f + 0.5f) * static_cast<float>(width_) - sx);
        }
    }
    if (radiusPx < 2.0f)
        radiusPx = 2.0f;

    const int r = static_cast<int>(radiusPx + 1.0f);
    const int cxi = static_cast<int>(sx);
    const int cyi = static_cast<int>(sy);
    const float depth =
        (proj_.m[2] * view.x + proj_.m[6] * view.y + proj_.m[10] * view.z + proj_.m[14]) * iw;
    for (int py = cyi - r; py <= cyi + r; ++py) {
        for (int px = cxi - r; px <= cxi + r; ++px) {
            if (px < 0 || py < 0 || px >= width_ || py >= height_)
                continue;
            const float dx = (static_cast<float>(px) + 0.5f - sx) / radiusPx;
            const float dy = (static_cast<float>(py) + 0.5f - sy) / radiusPx;
            const float d2 = dx * dx + dy * dy;
            if (d2 > 1.0f)
                continue;
            const std::size_t di = static_cast<std::size_t>(py) * static_cast<std::size_t>(width_) +
                                   static_cast<std::size_t>(px);
            if (depth >= depth_[di])
                continue;
            const float falloff = 1.0f - d2;
            plot(px,
                 py,
                 depth,
                 Color{0.0f, 0.0f, 0.0f, 1.0f},
                 math::clampf(strength * falloff, 0.0f, 1.0f) * 0.55f,
                 false);
        }
    }
}

void RasterBackend::endFrame() {
    const auto end = profiler::nowNs();
    stats_.gpuLikeMs = static_cast<float>(end - frameStartNs_) / 1.0e6f;
}

// ---------------------------------------------------------------------------
// 2D overlay
// ---------------------------------------------------------------------------
void RasterBackend::drawRect(int x, int y, int w, int h, Color c) {
    for (int py = y; py < y + h; ++py) {
        for (int px = x; px < x + w; ++px) {
            plot(px, py, -1.0f, c, c.a, false);
        }
    }
}

void RasterBackend::drawLine(int x0, int y0, int x1, int y1, Color c) {
    const int dx = std::abs(x1 - x0);
    const int dy = -std::abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1;
    const int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        plot(x0, y0, -1.0f, c, c.a, false);
        if (x0 == x1 && y0 == y1)
            break;
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void RasterBackend::drawCircle(int cx, int cy, int r, Color c, bool filled) {
    const int r2 = r * r;
    for (int y = -r; y <= r; ++y) {
        for (int x = -r; x <= r; ++x) {
            const int d2 = x * x + y * y;
            if (filled) {
                if (d2 <= r2)
                    plot(cx + x, cy + y, -1.0f, c, c.a, false);
            } else {
                if (d2 <= r2 && d2 >= (r - 1) * (r - 1)) {
                    plot(cx + x, cy + y, -1.0f, c, c.a, false);
                }
            }
        }
    }
}

void RasterBackend::drawText(int x, int y, int scale, Color c, const char* text) {
    if (text == nullptr || scale < 1)
        return;
    int penX = x;
    const int penY = y;
    for (const char* p = text; *p != '\0'; ++p) {
        const unsigned char ch = static_cast<unsigned char>(*p);
        if (ch == '\n') {
            penX = x;
            // caller spaces lines by passing y per call; keep single-line here
            continue;
        }
        if (ch >= 128)
            continue;
        const unsigned char* glyph = reinterpret_cast<const unsigned char*>(font8x8_basic[ch]);
        for (int row = 0; row < 8; ++row) {
            const unsigned char bits = glyph[row];
            for (int col = 0; col < 8; ++col) {
                if ((bits >> col) & 1u) {
                    for (int sy = 0; sy < scale; ++sy) {
                        for (int sx = 0; sx < scale; ++sx) {
                            plot(penX + col * scale + sx,
                                 penY + row * scale + sy,
                                 -1.0f,
                                 c,
                                 c.a,
                                 false);
                        }
                    }
                }
            }
        }
        penX += 8 * scale;
    }
}

bool RasterBackend::savePng(const std::string& path) {
    const int ok = stbi_write_png(path.c_str(), width_, height_, 4, color_.data(), width_ * 4);
    return ok != 0;
}

} // namespace homti::render
