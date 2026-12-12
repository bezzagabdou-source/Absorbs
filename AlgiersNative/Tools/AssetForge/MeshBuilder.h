#pragma once

#include "GlbWriter.h"
#include <cmath>
#include <vector>

namespace ElBahdja::AssetForge
{

using Core::Vec2;
using Core::Vec3;
using Core::ColorRGBA;

struct Transform3D
{
    Vec3 offset{0.0f, 0.0f, 0.0f};
    float yawRad = 0.0f;
    float pitchRad = 0.0f;
    float rollRad = 0.0f;
    Vec3 scale{1.0f, 1.0f, 1.0f};

    Vec3 ApplyPoint(Vec3 p) const noexcept
    {
        p.x *= scale.x; p.y *= scale.y; p.z *= scale.z;
        p = ApplyDir(p);
        return p + offset;
    }

    Vec3 ApplyDir(Vec3 d) const noexcept
    {
        // Roll (Z)
        if (std::abs(rollRad) > 1e-6f)
        {
            const float c = std::cos(rollRad), s = std::sin(rollRad);
            d = {d.x * c - d.y * s, d.x * s + d.y * c, d.z};
        }
        // Pitch (X)
        if (std::abs(pitchRad) > 1e-6f)
        {
            const float c = std::cos(pitchRad), s = std::sin(pitchRad);
            d = {d.x, d.y * c - d.z * s, d.y * s + d.z * c};
        }
        // Yaw (Y)
        if (std::abs(yawRad) > 1e-6f)
        {
            const float c = std::cos(yawRad), s = std::sin(yawRad);
            d = {d.x * c + d.z * s, d.y, -d.x * s + d.z * c};
        }
        return d;
    }
};

class MeshBuilder
{
public:
    explicit MeshBuilder(SceneModel& target) : model_(target) {}

    void AddQuad(int mat, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                 const Vec2& uva = {0, 0}, const Vec2& uvb = {1, 0},
                 const Vec2& uvc = {1, 1}, const Vec2& uvd = {0, 1})
    {
        auto& sm = model_.GetOrCreateSubMesh(mat);
        const Vec3 n = (b - a).Cross(c - a).Normalized();
        const uint32_t base = static_cast<uint32_t>(sm.vertices.size());
        sm.vertices.push_back({a, n, uva});
        sm.vertices.push_back({b, n, uvb});
        sm.vertices.push_back({c, n, uvc});
        sm.vertices.push_back({d, n, uvd});
        sm.indices.push_back(base + 0); sm.indices.push_back(base + 1); sm.indices.push_back(base + 2);
        sm.indices.push_back(base + 0); sm.indices.push_back(base + 2); sm.indices.push_back(base + 3);
    }

    void AddTri(int mat, const Vec3& a, const Vec3& b, const Vec3& c,
                const Vec2& uva = {0, 0}, const Vec2& uvb = {1, 0}, const Vec2& uvc = {0.5f, 1})
    {
        auto& sm = model_.GetOrCreateSubMesh(mat);
        const Vec3 n = (b - a).Cross(c - a).Normalized();
        const uint32_t base = static_cast<uint32_t>(sm.vertices.size());
        sm.vertices.push_back({a, n, uva});
        sm.vertices.push_back({b, n, uvb});
        sm.vertices.push_back({c, n, uvc});
        sm.indices.push_back(base + 0); sm.indices.push_back(base + 1); sm.indices.push_back(base + 2);
    }

    void AddBox(int mat, const Vec3& center, const Vec3& size, float yawRad = 0.0f, float pitchRad = 0.0f, float rollRad = 0.0f)
    {
        const Vec3 h = size * 0.5f;
        Transform3D tr{center, yawRad, pitchRad, rollRad, {1, 1, 1}};
        auto P = [&](float x, float y, float z) { return tr.ApplyPoint({x, y, z}); };

        // +Z front, -Z back, +X right, -X left, +Y top, -Y bottom (CCW outward)
        AddQuad(mat, P(-h.x, -h.y,  h.z), P( h.x, -h.y,  h.z), P( h.x,  h.y,  h.z), P(-h.x,  h.y,  h.z), {0,0},{size.x,0},{size.x,size.y},{0,size.y});
        AddQuad(mat, P( h.x, -h.y, -h.z), P(-h.x, -h.y, -h.z), P(-h.x,  h.y, -h.z), P( h.x,  h.y, -h.z), {0,0},{size.x,0},{size.x,size.y},{0,size.y});
        AddQuad(mat, P( h.x, -h.y,  h.z), P( h.x, -h.y, -h.z), P( h.x,  h.y, -h.z), P( h.x,  h.y,  h.z), {0,0},{size.z,0},{size.z,size.y},{0,size.y});
        AddQuad(mat, P(-h.x, -h.y, -h.z), P(-h.x, -h.y,  h.z), P(-h.x,  h.y,  h.z), P(-h.x,  h.y, -h.z), {0,0},{size.z,0},{size.z,size.y},{0,size.y});
        AddQuad(mat, P(-h.x,  h.y,  h.z), P( h.x,  h.y,  h.z), P( h.x,  h.y, -h.z), P(-h.x,  h.y, -h.z), {0,0},{size.x,0},{size.x,size.z},{0,size.z});
        AddQuad(mat, P(-h.x, -h.y, -h.z), P( h.x, -h.y, -h.z), P( h.x, -h.y,  h.z), P(-h.x, -h.y,  h.z), {0,0},{size.x,0},{size.x,size.z},{0,size.z});
    }

    // Tapered trapezoid box — essential for sleek automotive cabins, hoods & TMAX fairings
    void AddFrustumBox(int mat, const Vec3& bottomCenter, float bw, float bd,
                       const Vec3& topCenter, float tw, float td)
    {
        const float hbw = bw * 0.5f, hbd = bd * 0.5f;
        const float htw = tw * 0.5f, htd = td * 0.5f;
        const Vec3 b0 = bottomCenter + Vec3{-hbw, 0,  hbd};
        const Vec3 b1 = bottomCenter + Vec3{ hbw, 0,  hbd};
        const Vec3 b2 = bottomCenter + Vec3{ hbw, 0, -hbd};
        const Vec3 b3 = bottomCenter + Vec3{-hbw, 0, -hbd};
        const Vec3 t0 = topCenter    + Vec3{-htw, 0,  htd};
        const Vec3 t1 = topCenter    + Vec3{ htw, 0,  htd};
        const Vec3 t2 = topCenter    + Vec3{ htw, 0, -htd};
        const Vec3 t3 = topCenter    + Vec3{-htw, 0, -htd};

        AddQuad(mat, b0, b1, t1, t0);
        AddQuad(mat, b1, b2, t2, t1);
        AddQuad(mat, b2, b3, t3, t2);
        AddQuad(mat, b3, b0, t0, t3);
        AddQuad(mat, t0, t1, t2, t3);
        AddQuad(mat, b3, b2, b1, b0);
    }

    void AddCylinderY(int mat, const Vec3& baseCenter, float rBot, float rTop, float height, int segs = 16, bool caps = true)
    {
        auto& sm = model_.GetOrCreateSubMesh(mat);
        const uint32_t start = static_cast<uint32_t>(sm.vertices.size());
        const float slope = (rBot - rTop) / std::max(height, 1e-4f);

        for (int i = 0; i <= segs; ++i)
        {
            const float u = static_cast<float>(i) / segs;
            const float a = u * Core::kTwoPi;
            const float ca = std::cos(a), sa = std::sin(a);
            const Vec3 n = Vec3{ca, slope, sa}.Normalized();
            sm.vertices.push_back({baseCenter + Vec3{ca * rBot, 0.0f, sa * rBot}, n, {u, 0.0f}});
            sm.vertices.push_back({baseCenter + Vec3{ca * rTop, height, sa * rTop}, n, {u, 1.0f}});
        }
        for (int i = 0; i < segs; ++i)
        {
            const uint32_t i0 = start + i * 2;
            sm.indices.push_back(i0 + 0); sm.indices.push_back(i0 + 1); sm.indices.push_back(i0 + 2);
            sm.indices.push_back(i0 + 2); sm.indices.push_back(i0 + 1); sm.indices.push_back(i0 + 3);
        }
        if (caps)
        {
            if (rTop > 1e-4f)
            {
                const Vec3 tc = baseCenter + Vec3{0, height, 0};
                for (int i = 0; i < segs; ++i)
                {
                    const float a0 = (static_cast<float>(i) / segs) * Core::kTwoPi;
                    const float a1 = (static_cast<float>(i + 1) / segs) * Core::kTwoPi;
                    AddTri(mat, tc, tc + Vec3{std::cos(a1) * rTop, 0, std::sin(a1) * rTop},
                           tc + Vec3{std::cos(a0) * rTop, 0, std::sin(a0) * rTop});
                }
            }
            if (rBot > 1e-4f)
            {
                for (int i = 0; i < segs; ++i)
                {
                    const float a0 = (static_cast<float>(i) / segs) * Core::kTwoPi;
                    const float a1 = (static_cast<float>(i + 1) / segs) * Core::kTwoPi;
                    AddTri(mat, baseCenter, baseCenter + Vec3{std::cos(a0) * rBot, 0, std::sin(a0) * rBot},
                           baseCenter + Vec3{std::cos(a1) * rBot, 0, std::sin(a1) * rBot});
                }
            }
        }
    }

    // Cylinder aligned along X axis (ideal for wheels, brake discs, axles, handlebars)
    void AddCylinderX(int mat, const Vec3& center, float radius, float width, int segs = 18)
    {
        auto& sm = model_.GetOrCreateSubMesh(mat);
        const float hw = width * 0.5f;
        const uint32_t start = static_cast<uint32_t>(sm.vertices.size());
        for (int i = 0; i <= segs; ++i)
        {
            const float u = static_cast<float>(i) / segs;
            const float a = u * Core::kTwoPi;
            const float ca = std::cos(a), sa = std::sin(a);
            const Vec3 n{0.0f, ca, sa};
            sm.vertices.push_back({center + Vec3{-hw, ca * radius, sa * radius}, n, {u, 0.0f}});
            sm.vertices.push_back({center + Vec3{ hw, ca * radius, sa * radius}, n, {u, 1.0f}});
        }
        for (int i = 0; i < segs; ++i)
        {
            const uint32_t i0 = start + i * 2;
            sm.indices.push_back(i0 + 0); sm.indices.push_back(i0 + 2); sm.indices.push_back(i0 + 1);
            sm.indices.push_back(i0 + 1); sm.indices.push_back(i0 + 2); sm.indices.push_back(i0 + 3);
        }
        const Vec3 cL = center + Vec3{-hw, 0, 0};
        const Vec3 cR = center + Vec3{ hw, 0, 0};
        for (int i = 0; i < segs; ++i)
        {
            const float a0 = (static_cast<float>(i) / segs) * Core::kTwoPi;
            const float a1 = (static_cast<float>(i + 1) / segs) * Core::kTwoPi;
            AddTri(mat, cL, cL + Vec3{0, std::cos(a0) * radius, std::sin(a0) * radius},
                   cL + Vec3{0, std::cos(a1) * radius, std::sin(a1) * radius});
            AddTri(mat, cR, cR + Vec3{0, std::cos(a1) * radius, std::sin(a1) * radius},
                   cR + Vec3{0, std::cos(a0) * radius, std::sin(a0) * radius});
        }
    }

    void AddCylinderBetween(int mat, const Vec3& a, const Vec3& b, float rA, float rB, int segs = 12)
    {
        const Vec3 axis = b - a;
        const float len = axis.Length();
        if (len < 1e-5f) return;
        const Vec3 up = axis / len;
        const Vec3 ref = (std::abs(up.y) < 0.9f) ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
        const Vec3 t1 = up.Cross(ref).Normalized();
        const Vec3 t2 = up.Cross(t1).Normalized();

        auto& sm = model_.GetOrCreateSubMesh(mat);
        const uint32_t start = static_cast<uint32_t>(sm.vertices.size());
        for (int i = 0; i <= segs; ++i)
        {
            const float u = static_cast<float>(i) / segs;
            const float ang = u * Core::kTwoPi;
            const Vec3 radial = t1 * std::cos(ang) + t2 * std::sin(ang);
            sm.vertices.push_back({a + radial * rA, radial, {u, 0}});
            sm.vertices.push_back({b + radial * rB, radial, {u, 1}});
        }
        for (int i = 0; i < segs; ++i)
        {
            const uint32_t i0 = start + i * 2;
            sm.indices.push_back(i0 + 0); sm.indices.push_back(i0 + 2); sm.indices.push_back(i0 + 1);
            sm.indices.push_back(i0 + 1); sm.indices.push_back(i0 + 2); sm.indices.push_back(i0 + 3);
        }
    }

    void AddSphere(int mat, const Vec3& center, float rx, float ry, float rz, int stacks = 10, int slices = 16)
    {
        auto& sm = model_.GetOrCreateSubMesh(mat);
        const uint32_t start = static_cast<uint32_t>(sm.vertices.size());
        for (int st = 0; st <= stacks; ++st)
        {
            const float v = static_cast<float>(st) / stacks;
            const float phi = v * Core::kPi;
            const float sp = std::sin(phi), cp = std::cos(phi);
            for (int sl = 0; sl <= slices; ++sl)
            {
                const float u = static_cast<float>(sl) / slices;
                const float th = u * Core::kTwoPi;
                const float stH = std::sin(th), ctH = std::cos(th);
                const Vec3 unit{sp * ctH, cp, sp * stH};
                sm.vertices.push_back({
                    center + Vec3{unit.x * rx, unit.y * ry, unit.z * rz},
                    Vec3{unit.x / std::max(rx, 1e-4f), unit.y / std::max(ry, 1e-4f), unit.z / std::max(rz, 1e-4f)}.Normalized(),
                    {u, v}
                });
            }
        }
        const int row = slices + 1;
        for (int st = 0; st < stacks; ++st)
        {
            for (int sl = 0; sl < slices; ++sl)
            {
                const uint32_t i0 = start + st * row + sl;
                const uint32_t i1 = i0 + 1;
                const uint32_t i2 = i0 + row;
                const uint32_t i3 = i2 + 1;
                sm.indices.push_back(i0); sm.indices.push_back(i1); sm.indices.push_back(i2);
                sm.indices.push_back(i1); sm.indices.push_back(i3); sm.indices.push_back(i2);
            }
        }
    }

    // Authentic Maghrebi / Ottoman ribbed pointed mosque dome
    void AddRibbedDome(int mat, const Vec3& baseCenter, float radius, float height, int ribs = 16, int stacks = 10)
    {
        auto& sm = model_.GetOrCreateSubMesh(mat);
        const int slices = ribs * 2;
        const uint32_t start = static_cast<uint32_t>(sm.vertices.size());
        for (int st = 0; st <= stacks; ++st)
        {
            const float v = static_cast<float>(st) / stacks; // 0 = base, 1 = apex
            const float theta = v * Core::kHalfPi;
            const float profileR = radius * std::pow(std::cos(theta), 0.86f);
            const float y = height * std::pow(std::sin(theta), 1.08f);
            for (int sl = 0; sl <= slices; ++sl)
            {
                const float u = static_cast<float>(sl) / slices;
                const float ang = u * Core::kTwoPi;
                const float ribFactor = 1.0f + 0.032f * std::abs(std::cos(ang * ribs * 0.5f)) * std::sin(v * Core::kPi);
                const float r = profileR * ribFactor;
                const Vec3 pos = baseCenter + Vec3{std::cos(ang) * r, y, std::sin(ang) * r};
                const Vec3 n = Vec3{std::cos(ang) * std::cos(theta), std::sin(theta) * (radius / std::max(height, 0.1f)), std::sin(ang) * std::cos(theta)}.Normalized();
                sm.vertices.push_back({pos, n, {u * 4.0f, v * 2.0f}});
            }
        }
        const int row = slices + 1;
        for (int st = 0; st < stacks; ++st)
        {
            for (int sl = 0; sl < slices; ++sl)
            {
                const uint32_t i0 = start + st * row + sl;
                const uint32_t i1 = i0 + 1;
                const uint32_t i2 = i0 + row;
                const uint32_t i3 = i2 + 1;
                sm.indices.push_back(i0); sm.indices.push_back(i2); sm.indices.push_back(i1);
                sm.indices.push_back(i1); sm.indices.push_back(i2); sm.indices.push_back(i3);
            }
        }
    }

    // Torus in YZ plane (for tire rings or Krondari pull-ring)
    void AddTorusX(int mat, const Vec3& center, float majorR, float minorR, int majSegs = 20, int minSegs = 10)
    {
        auto& sm = model_.GetOrCreateSubMesh(mat);
        const uint32_t start = static_cast<uint32_t>(sm.vertices.size());
        for (int i = 0; i <= majSegs; ++i)
        {
            const float u = static_cast<float>(i) / majSegs;
            const float phi = u * Core::kTwoPi;
            const float cp = std::cos(phi), sp = std::sin(phi);
            for (int j = 0; j <= minSegs; ++j)
            {
                const float v = static_cast<float>(j) / minSegs;
                const float th = v * Core::kTwoPi;
                const float ct = std::cos(th), st = std::sin(th);
                const float r = majorR + minorR * ct;
                const Vec3 pos = center + Vec3{minorR * st, r * cp, r * sp};
                const Vec3 n{st, ct * cp, ct * sp};
                sm.vertices.push_back({pos, n.Normalized(), {u, v}});
            }
        }
        const int row = minSegs + 1;
        for (int i = 0; i < majSegs; ++i)
        {
            for (int j = 0; j < minSegs; ++j)
            {
                const uint32_t i0 = start + i * row + j;
                const uint32_t i1 = i0 + 1;
                const uint32_t i2 = i0 + row;
                const uint32_t i3 = i2 + 1;
                sm.indices.push_back(i0); sm.indices.push_back(i1); sm.indices.push_back(i2);
                sm.indices.push_back(i1); sm.indices.push_back(i3); sm.indices.push_back(i2);
            }
        }
    }

    // Multi-part realistic wheel: rounded tire + alloy rim + 5 twin spokes + brake disc + caliper
    void AddWheelAssembly(int matTire, int matRim, int matDisc, int matCaliper,
                          const Vec3& center, float outerR, float width, bool caliperOnFront = true)
    {
        const float rimR = outerR * 0.64f;
        const float minorR = (outerR - rimR) * 0.54f;
        const float majorR = outerR - minorR;
        AddTorusX(matTire, center, majorR, std::min(minorR, width * 0.48f), 22, 10);
        AddCylinderX(matTire, center, outerR * 0.985f, width * 0.72f, 22);
        AddCylinderX(matRim, center, rimR * 0.96f, width * 0.78f, 18);
        AddCylinderX(matDisc, center, rimR * 0.72f, width * 0.84f, 16);
        AddCylinderX(matRim, center, rimR * 0.24f, width * 0.96f, 12);

        // 5 sculpted alloy spokes on both faces
        for (int s = 0; s < 5; ++s)
        {
            const float a = (static_cast<float>(s) / 5.0f) * Core::kTwoPi;
            const Vec3 spokeEnd{0.0f, std::cos(a) * rimR * 0.92f, std::sin(a) * rimR * 0.92f};
            AddCylinderBetween(matRim, center + Vec3{ width * 0.41f, 0, 0}, center + Vec3{ width * 0.41f, 0, 0} + spokeEnd, rimR * 0.09f, rimR * 0.065f, 6);
            AddCylinderBetween(matRim, center + Vec3{-width * 0.41f, 0, 0}, center + Vec3{-width * 0.41f, 0, 0} + spokeEnd, rimR * 0.09f, rimR * 0.065f, 6);
        }

        const float cz = caliperOnFront ? -rimR * 0.54f : rimR * 0.54f;
        AddBox(matCaliper, center + Vec3{0.0f, rimR * 0.22f, cz}, {width * 0.88f, rimR * 0.34f, rimR * 0.24f});
    }

    // Loft arbitrary sequence of closed cross-section rings (perfect for Maqam Echahid palm fins!)
    void AddClosedLoft(int mat, const std::vector<std::vector<Vec3>>& rings, bool capEnds = true)
    {
        if (rings.size() < 2) return;
        const size_t k = rings[0].size();
        for (size_t r = 0; r + 1 < rings.size(); ++r)
        {
            const auto& r0 = rings[r];
            const auto& r1 = rings[r + 1];
            for (size_t i = 0; i < k; ++i)
            {
                const size_t ni = (i + 1) % k;
                const float u0 = static_cast<float>(i) / k;
                const float u1 = static_cast<float>(i + 1) / k;
                const float v0 = static_cast<float>(r) / (rings.size() - 1);
                const float v1 = static_cast<float>(r + 1) / (rings.size() - 1);
                AddQuad(mat, r0[i], r0[ni], r1[ni], r1[i], {u0, v0}, {u1, v0}, {u1, v1}, {u0, v1});
            }
        }
        if (capEnds && k >= 3)
        {
            auto capRing = [&](const std::vector<Vec3>& ring, bool flip)
            {
                Vec3 c{0, 0, 0};
                for (const auto& p : ring) c += p;
                c = c / static_cast<float>(ring.size());
                for (size_t i = 0; i < k; ++i)
                {
                    const size_t ni = (i + 1) % k;
                    if (flip) AddTri(mat, c, ring[ni], ring[i]);
                    else      AddTri(mat, c, ring[i], ring[ni]);
                }
            };
            capRing(rings.front(), true);
            capRing(rings.back(), false);
        }
    }

    // Smooth-shaded organic closed loft (averaged vertex normals — zero blocky facets!)
    // Ring vertex order around +Y or axis should be CCW when viewed from the back of the first ring
    // (outward normal = (r0[ni]-r0[i]) x (r1[i]-r0[i])).
    void AddSmoothLoft(int mat, const std::vector<std::vector<Vec3>>& rings, bool capEnds = true, bool flipNormals = false)
    {
        if (rings.size() < 2) return;
        const size_t rc = rings.size();
        const size_t k = rings[0].size();
        if (k < 3) return;
        auto& sm = model_.GetOrCreateSubMesh(mat);
        const uint32_t base = static_cast<uint32_t>(sm.vertices.size());

        std::vector<Vec3> norms(rc * k, {0, 0, 0});
        for (size_t r = 0; r < rc; ++r)
        {
            for (size_t i = 0; i < k; ++i)
            {
                const float u = static_cast<float>(i) / static_cast<float>(k);
                const float v = static_cast<float>(r) / static_cast<float>(rc - 1);
                sm.vertices.push_back({rings[r][i], {0, 1, 0}, {u, v}});
            }
        }
        auto addTriN = [&](size_t a, size_t b, size_t c)
        {
            if (flipNormals) std::swap(b, c);
            const Vec3& pa = sm.vertices[base + a].pos;
            const Vec3& pb = sm.vertices[base + b].pos;
            const Vec3& pc = sm.vertices[base + c].pos;
            const Vec3 fn = (pb - pa).Cross(pc - pa);
            norms[a] += fn; norms[b] += fn; norms[c] += fn;
            sm.indices.push_back(base + static_cast<uint32_t>(a));
            sm.indices.push_back(base + static_cast<uint32_t>(b));
            sm.indices.push_back(base + static_cast<uint32_t>(c));
        };
        for (size_t r = 0; r + 1 < rc; ++r)
        {
            for (size_t i = 0; i < k; ++i)
            {
                const size_t ni = (i + 1) % k;
                const size_t a = r * k + i;
                const size_t b = r * k + ni;
                const size_t c = (r + 1) * k + ni;
                const size_t d = (r + 1) * k + i;
                addTriN(a, b, c);
                addTriN(a, c, d);
            }
        }
        for (size_t idx = 0; idx < norms.size(); ++idx)
        {
            const float len = norms[idx].Length();
            sm.vertices[base + idx].normal = (len > 1e-6f) ? (norms[idx] / len) : Vec3{0, 1, 0};
        }
        if (capEnds)
        {
            auto cap = [&](const std::vector<Vec3>& ring, bool flip)
            {
                Vec3 cen{0, 0, 0};
                for (const auto& p : ring) cen += p;
                cen = cen / static_cast<float>(k);
                for (size_t i = 0; i < k; ++i)
                {
                    const size_t ni = (i + 1) % k;
                    if (flip ^ flipNormals) AddTri(mat, cen, ring[ni], ring[i]);
                    else                    AddTri(mat, cen, ring[i], ring[ni]);
                }
            };
            cap(rings.front(), true);
            cap(rings.back(), false);
        }
    }

    // Anatomical smooth tapered elliptical limb along Y with rounded hemisphere joint caps (ZERO Minecraft edges!)
    void AddAnatomicalLimbY(int mat, float yTop, float yBot,
                            float rxTop, float rzTop,
                            float rxMid, float rzMid,
                            float rxBot, float rzBot,
                            float midBias = 0.45f, int slices = 14)
    {
        constexpr int kBodyRings = 7;
        std::vector<std::vector<Vec3>> rings;
        rings.reserve(kBodyRings + 4);
        auto pushRing = [&](float y, float rx, float rz, float zShift)
        {
            std::vector<Vec3> rg;
            rg.reserve(static_cast<size_t>(slices));
            for (int i = 0; i < slices; ++i)
            {
                // Reverse angle sign so going yBot -> yTop yields strict outward CCW normals!
                const float a = -static_cast<float>(i) / static_cast<float>(slices) * Core::kTwoPi;
                rg.push_back({std::cos(a) * rx, y, std::sin(a) * rz + zShift});
            }
            rings.push_back(std::move(rg));
        };
        const float rCapBot = std::max(rxBot, rzBot) * 0.72f;
        const float rCapTop = std::max(rxTop, rzTop) * 0.72f;
        // Rounded lower cap
        pushRing(yBot - rCapBot * 0.92f, rxBot * 0.24f, rzBot * 0.24f, 0.0f);
        pushRing(yBot - rCapBot * 0.55f, rxBot * 0.74f, rzBot * 0.74f, 0.0f);
        // Sculpted muscular shaft (yBot -> yTop)
        for (int s = 0; s < kBodyRings; ++s)
        {
            const float u = static_cast<float>(s) / static_cast<float>(kBodyRings - 1); // 0=bot, 1=top
            const float y = Core::Lerp(yBot, yTop, u);
            float rx, rz;
            if (u < midBias)
            {
                const float t = std::sin((u / std::max(midBias, 0.01f)) * Core::kHalfPi);
                rx = Core::Lerp(rxBot, rxMid, t);
                rz = Core::Lerp(rzBot, rzMid, t);
            }
            else
            {
                const float t = std::sin(((1.0f - u) / std::max(1.0f - midBias, 0.01f)) * Core::kHalfPi);
                rx = Core::Lerp(rxTop, rxMid, t);
                rz = Core::Lerp(rzTop, rzMid, t);
            }
            // Subtle natural organic curve along Z
            const float zOff = std::sin(u * Core::kPi) * (rzMid - rzBot) * 0.22f;
            pushRing(y, rx, rz, zOff);
        }
        // Rounded upper cap
        pushRing(yTop + rCapTop * 0.55f, rxTop * 0.76f, rzTop * 0.76f, 0.0f);
        pushRing(yTop + rCapTop * 0.92f, rxTop * 0.24f, rzTop * 0.24f, 0.0f);
        AddSmoothLoft(mat, rings, true, false);
    }

    // Merge another SceneModel into this one with transform (used to assemble AlgiersDistrictChunk.glb!)
    void AppendModel(const SceneModel& src, const Transform3D& tr)
    {
        std::vector<int> matMap(src.materials.size(), 0);
        for (size_t i = 0; i < src.materials.size(); ++i)
        {
            matMap[i] = model_.AddMaterial(src.materials[i]);
        }
        for (const auto& sm : src.submeshes)
        {
            auto& dst = model_.GetOrCreateSubMesh(matMap[static_cast<size_t>(sm.materialIndex)]);
            const uint32_t base = static_cast<uint32_t>(dst.vertices.size());
            dst.vertices.reserve(dst.vertices.size() + sm.vertices.size());
            dst.indices.reserve(dst.indices.size() + sm.indices.size());
            for (const auto& v : sm.vertices)
            {
                dst.vertices.push_back({tr.ApplyPoint(v.pos), tr.ApplyDir(v.normal).Normalized(), v.uv});
            }
            for (uint32_t idx : sm.indices)
            {
                dst.indices.push_back(base + idx);
            }
        }
    }

private:
    SceneModel& model_;
};

} // namespace ElBahdja::AssetForge
