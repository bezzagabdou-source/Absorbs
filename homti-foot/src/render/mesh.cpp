#include "render/mesh.hpp"

namespace homti::render {
namespace {

using math::Mat4;
using math::Vec3;

}  // namespace

Mesh makeBox(float hx, float hy, float hz, math::Color color) {
    Mesh m;
    struct Face {
        math::Vec3 n, u, v;
    };
    // u x v = n for every face, so the corner winding is CCW seen from outside
    const Face faces[6] = {
        {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}},    // +X
        {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},    // -X
        {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}},    // +Y
        {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}},    // -Y
        {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}},     // +Z
        {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}},   // -Z
    };
    const float h[3] = {hx, hy, hz};
    const auto extentAlong = [&](const math::Vec3& a) {
        return math::absv(a.x) * h[0] + math::absv(a.y) * h[1] + math::absv(a.z) * h[2];
    };

    for (const Face& f : faces) {
        const float sn = extentAlong(f.n);
        const float su = extentAlong(f.u);
        const float sv = extentAlong(f.v);
        const math::Vec3 base = f.n * sn;
        const float cu[4] = {-1.0f, 1.0f, 1.0f, -1.0f};
        const float cv[4] = {-1.0f, -1.0f, 1.0f, 1.0f};
        const float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        const auto first = static_cast<std::uint32_t>(m.vertices.size());
        for (int c = 0; c < 4; ++c) {
            Vertex vert;
            vert.pos = base + f.u * (cu[c] * su) + f.v * (cv[c] * sv);
            vert.normal = f.n;
            vert.color = color;
            vert.u = uvs[c][0];
            vert.v = uvs[c][1];
            m.vertices.push_back(vert);
        }
        m.indices.push_back(first + 0);
        m.indices.push_back(first + 1);
        m.indices.push_back(first + 2);
        m.indices.push_back(first + 0);
        m.indices.push_back(first + 2);
        m.indices.push_back(first + 3);
    }
    return m;
}

Mesh makePlane(float w, float d, math::Color color) {
    Mesh m;
    const float hw = w * 0.5f;
    const float hd = d * 0.5f;
    const Vec3 pos[4] = {{-hw, 0, -hd}, {hw, 0, -hd}, {hw, 0, hd}, {-hw, 0, hd}};
    const float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for (int i = 0; i < 4; ++i) {
        Vertex v;
        v.pos = pos[i];
        v.normal = {0, 1, 0};
        v.color = color;
        v.u = uvs[i][0];
        v.v = uvs[i][1];
        m.vertices.push_back(v);
    }
    m.indices = {0, 2, 1, 0, 3, 2};
    return m;
}

Mesh makeSphere(float radius, int segments, int rings, math::Color color) {
    Mesh m;
    segments = segments < 3 ? 3 : segments;
    rings = rings < 2 ? 2 : rings;
    for (int r = 0; r <= rings; ++r) {
        const float phi = math::kPi * static_cast<float>(r) / static_cast<float>(rings);
        const float y = math::cosf_(phi);
        const float ringR = math::sinf_(phi);
        for (int s = 0; s <= segments; ++s) {
            const float theta = math::kTwoPi * static_cast<float>(s) / static_cast<float>(segments);
            const Vec3 n{ringR * math::cosf_(theta), y, ringR * math::sinf_(theta)};
            Vertex v;
            v.pos = n * radius;
            v.normal = n;
            v.color = color;
            v.u = static_cast<float>(s) / static_cast<float>(segments);
            v.v = static_cast<float>(r) / static_cast<float>(rings);
            m.vertices.push_back(v);
        }
    }
    const auto stride = static_cast<std::uint32_t>(segments + 1);
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < segments; ++s) {
            const auto a = static_cast<std::uint32_t>(r) * stride + static_cast<std::uint32_t>(s);
            const auto b = a + stride;
            m.indices.push_back(a);
            m.indices.push_back(a + 1);
            m.indices.push_back(b);
            m.indices.push_back(a + 1);
            m.indices.push_back(b + 1);
            m.indices.push_back(b);
        }
    }
    return m;
}

Mesh makeCylinder(float radius, float halfHeight, int segments, math::Color color) {
    Mesh m;
    segments = segments < 3 ? 3 : segments;
    for (int s = 0; s <= segments; ++s) {
        const float t = static_cast<float>(s) / static_cast<float>(segments);
        const float theta = math::kTwoPi * t;
        const Vec3 n{math::cosf_(theta), 0.0f, math::sinf_(theta)};
        Vertex top;
        top.pos = {n.x * radius, halfHeight, n.z * radius};
        top.normal = n;
        top.color = color;
        top.u = t;
        top.v = 0.0f;
        Vertex bot = top;
        bot.pos.y = -halfHeight;
        bot.v = 1.0f;
        m.vertices.push_back(top);
        m.vertices.push_back(bot);
    }
    for (int s = 0; s < segments; ++s) {
        const auto a = static_cast<std::uint32_t>(s) * 2;
        const auto b = a + 2;
        m.indices.push_back(a);
        m.indices.push_back(b);
        m.indices.push_back(a + 1);
        m.indices.push_back(b);
        m.indices.push_back(b + 1);
        m.indices.push_back(a + 1);
    }
    // caps
    const auto capBase = static_cast<std::uint32_t>(m.vertices.size());
    Vertex cTop;
    cTop.pos = {0, halfHeight, 0};
    cTop.normal = {0, 1, 0};
    cTop.color = color;
    Vertex cBot = cTop;
    cBot.pos.y = -halfHeight;
    cBot.normal = {0, -1, 0};
    m.vertices.push_back(cTop);
    m.vertices.push_back(cBot);
    for (int s = 0; s < segments; ++s) {
        const auto a = static_cast<std::uint32_t>(s) * 2;
        const auto b = a + 2;
        m.indices.push_back(capBase);
        m.indices.push_back(b);
        m.indices.push_back(a);          // top cap (CCW seen from +Y)
        m.indices.push_back(capBase + 1);
        m.indices.push_back(a + 1);
        m.indices.push_back(b + 1);      // bottom cap
    }
    return m;
}

Mesh makeCapsule(float radius, float halfBodyHeight, int segments, math::Color color) {
    Mesh body = makeCylinder(radius, halfBodyHeight, segments, color);
    Mesh top = makeSphere(radius, segments, segments / 2, color);
    Mesh bottom = makeSphere(radius, segments, segments / 2, color);
    appendMesh(body, top, Mat4::translation({0, halfBodyHeight, 0}));
    appendMesh(body, bottom, Mat4::translation({0, -halfBodyHeight, 0}));
    return body;
}

void appendMesh(Mesh& dst, const Mesh& src, const Mat4& xform) {
    const auto base = static_cast<std::uint32_t>(dst.vertices.size());
    dst.vertices.reserve(dst.vertices.size() + src.vertices.size());
    for (const Vertex& v : src.vertices) {
        Vertex out = v;
        out.pos = xform.transformPoint(v.pos);
        out.normal = xform.transformDir(v.normal).normalized();
        dst.vertices.push_back(out);
    }
    dst.indices.reserve(dst.indices.size() + src.indices.size());
    for (std::uint32_t i : src.indices) dst.indices.push_back(base + i);
}

}  // namespace homti::render
