#include "render/gltf.hpp"

#include <cstdint>
#include <cstring>
#include <vector>

#include "assets/loader.hpp"
#include "core/log.hpp"
#include "third_party/nlohmann/json.hpp"

namespace homti::render {
namespace {

using nlohmann::json;

// --- base64 (RFC 4648, no line breaks needed for our generated data) -------

std::vector<std::uint8_t> decodeBase64(const std::string& text) {
    static const signed char kLookup[256] = {
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 62,
        -1, -1, -1, 63, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, -1, -1, -1, -1, 0,
        1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
        23, 24, 25, -1, -1, -1, -1, -1, -1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38,
        39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, -1, -1, -1, -1, -1};

    std::vector<std::uint8_t> out;
    out.reserve(text.size() / 4 * 3);
    int acc = 0;
    int bits = 0;
    for (const char c : text) {
        const int v = kLookup[static_cast<unsigned char>(c)];
        if (v < 0)
            continue; // whitespace or padding
        acc = (acc << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<std::uint8_t>((acc >> bits) & 0xFF));
        }
    }
    return out;
}

// --- glTF accessor views ---------------------------------------------------

int componentBytes(int componentType) {
    switch (componentType) {
        case 5120:
        case 5121:
            return 1;
        case 5122:
        case 5123:
            return 2;
        case 5125:
        case 5126:
            return 4;
        default:
            return 0;
    }
}

int typeComponents(const std::string& type) {
    if (type == "SCALAR")
        return 1;
    if (type == "VEC2")
        return 2;
    if (type == "VEC3")
        return 3;
    if (type == "VEC4")
        return 4;
    if (type == "MAT4")
        return 16;
    return 0;
}

struct AccessorView {
    const std::uint8_t* data = nullptr; // null when the accessor is zero-filled
    std::size_t stride = 0;
    int count = 0;
    int components = 0;
    int componentType = 0;
};

float readFloat(const AccessorView& a, int element, int component) {
    float v = 0.0f;
    std::memcpy(&v,
                a.data + static_cast<std::size_t>(element) * a.stride +
                    static_cast<std::size_t>(component) * 4U,
                sizeof(float));
    return v;
}

std::uint32_t readIndex(const AccessorView& a, int element) {
    const std::uint8_t* p = a.data + static_cast<std::size_t>(element) * a.stride;
    switch (a.componentType) {
        case 5121:
            return static_cast<std::uint32_t>(p[0]);
        case 5123: {
            std::uint16_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            return static_cast<std::uint32_t>(v);
        }
        case 5125: {
            std::uint32_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            return v;
        }
        default:
            return 0;
    }
}

// --- node transforms -------------------------------------------------------

/// glTF local matrix: T * R * S (or an explicit column-major `matrix`).
math::Mat4 localTransform(const json& node) {
    if (node.contains("matrix")) {
        math::Mat4 m;
        const json& a = node["matrix"];
        for (int i = 0; i < 16; ++i)
            m.m[i] = a.at(static_cast<std::size_t>(i)).get<float>();
        return m;
    }

    float t[3] = {0.0f, 0.0f, 0.0f};
    float s[3] = {1.0f, 1.0f, 1.0f};
    float q[4] = {0.0f, 0.0f, 0.0f, 1.0f}; // x, y, z, w
    if (node.contains("translation")) {
        for (int i = 0; i < 3; ++i)
            t[i] = node["translation"].at(static_cast<std::size_t>(i)).get<float>();
    }
    if (node.contains("scale")) {
        for (int i = 0; i < 3; ++i)
            s[i] = node["scale"].at(static_cast<std::size_t>(i)).get<float>();
    }
    if (node.contains("rotation")) {
        for (int i = 0; i < 4; ++i)
            q[i] = node["rotation"].at(static_cast<std::size_t>(i)).get<float>();
    }

    const float x = q[0];
    const float y = q[1];
    const float z = q[2];
    const float w = q[3];
    const float xx = x * x;
    const float yy = y * y;
    const float zz = z * z;
    const float xy = x * y;
    const float xz = x * z;
    const float yz = y * z;
    const float wx = w * x;
    const float wy = w * y;
    const float wz = w * z;

    math::Mat4 m;
    m.m[0] = (1.0f - 2.0f * (yy + zz)) * s[0];
    m.m[1] = (2.0f * (xy + wz)) * s[0];
    m.m[2] = (2.0f * (xz - wy)) * s[0];
    m.m[3] = 0.0f;
    m.m[4] = (2.0f * (xy - wz)) * s[1];
    m.m[5] = (1.0f - 2.0f * (xx + zz)) * s[1];
    m.m[6] = (2.0f * (yz + wx)) * s[1];
    m.m[7] = 0.0f;
    m.m[8] = (2.0f * (xz + wy)) * s[2];
    m.m[9] = (2.0f * (yz - wx)) * s[2];
    m.m[10] = (1.0f - 2.0f * (xx + yy)) * s[2];
    m.m[11] = 0.0f;
    m.m[12] = t[0];
    m.m[13] = t[1];
    m.m[14] = t[2];
    m.m[15] = 1.0f;
    return m;
}

// --- the parser ------------------------------------------------------------

bool parseGlb(const std::uint8_t* data, std::size_t size, GlbModel& out, std::string* error) {
    auto fail = [error](const char* msg) {
        if (error != nullptr)
            *error = msg;
        return false;
    };

    out = GlbModel{};

    if (size < 20)
        return fail("glb too small");
    std::uint32_t magic = 0;
    std::uint32_t version = 0;
    std::memcpy(&magic, data, 4);
    std::memcpy(&version, data + 4, 4);
    if (magic != 0x46546C67u)
        return fail("not a glb (bad magic)");
    if (version != 2)
        return fail("unsupported glb version (need glTF 2.0)");

    const std::uint8_t* jsonChunk = nullptr;
    std::size_t jsonLen = 0;
    const std::uint8_t* binChunk = nullptr;
    std::size_t binLen = 0;

    std::size_t off = 12;
    while (off + 8 <= size) {
        std::uint32_t chunkLen = 0;
        std::uint32_t chunkType = 0;
        std::memcpy(&chunkLen, data + off, 4);
        std::memcpy(&chunkType, data + off + 4, 4);
        off += 8;
        if (off + chunkLen > size)
            return fail("glb chunk overruns the file");
        if (chunkType == 0x4E4F534Au) { // 'JSON'
            jsonChunk = data + off;
            jsonLen = chunkLen;
        } else if (chunkType == 0x004E4942u) { // 'BIN\0'
            binChunk = data + off;
            binLen = chunkLen;
        }
        off += chunkLen;
    }
    if (jsonChunk == nullptr)
        return fail("glb has no JSON chunk");

    json root;
    try {
        root = json::parse(jsonChunk, jsonChunk + jsonLen);
    } catch (const std::exception& e) {
        if (error != nullptr)
            *error = std::string("glb JSON parse error: ") + e.what();
        return false;
    }

    if (!root.contains("meshes") || !root.contains("nodes"))
        return fail("glb has no meshes");

    // Accessor table (only the embedded BIN buffer is supported, which is
    // what every .glb in the wild uses for its main buffer).
    std::vector<AccessorView> accessors;
    if (root.contains("accessors")) {
        for (const json& a : root["accessors"]) {
            AccessorView v;
            v.count = a.value("count", 0);
            v.componentType = a.value("componentType", 0);
            v.components = typeComponents(a.value("type", std::string()));
            const int viewIndex = a.value("bufferView", -1);
            if (viewIndex >= 0) {
                if (binChunk == nullptr) {
                    if (error != nullptr)
                        *error = "glb accessor needs a BIN chunk";
                    return false;
                }
                const json& bv = root["bufferViews"].at(static_cast<std::size_t>(viewIndex));
                if (bv.value("buffer", 0) != 0) {
                    if (error != nullptr)
                        *error = "glb references an external buffer";
                    return false;
                }
                const int compBytes = componentBytes(v.componentType);
                if (compBytes == 0 || v.components == 0) {
                    if (error != nullptr)
                        *error = "glb accessor has an unknown component type";
                    return false;
                }
                const std::size_t packed =
                    static_cast<std::size_t>(compBytes) * static_cast<std::size_t>(v.components);
                const std::size_t base = static_cast<std::size_t>(bv.value("byteOffset", 0)) +
                                         static_cast<std::size_t>(a.value("byteOffset", 0));
                std::size_t stride = static_cast<std::size_t>(bv.value("byteStride", 0));
                if (stride == 0)
                    stride = packed;
                // whole range, not just the first element: interleaved
                // bufferViews (byteStride > packed) would overrun otherwise
                const std::size_t count = static_cast<std::size_t>(v.count);
                const std::size_t span = count == 0 ? 0 : (count - 1) * stride + packed;
                if (base + span > binLen) {
                    if (error != nullptr)
                        *error = "glb accessor points outside the buffer";
                    return false;
                }
                v.data = binChunk + base;
                v.stride = stride;
            }
            accessors.push_back(v);
        }
    }

    auto accessorAt = [&accessors, error](int index) -> const AccessorView* {
        if (index < 0 || static_cast<std::size_t>(index) >= accessors.size()) {
            if (error != nullptr)
                *error = "glb primitive references a missing accessor";
            return nullptr;
        }
        return &accessors[static_cast<std::size_t>(index)];
    };

    const json& nodes = root["nodes"];
    const json& meshes = root["meshes"];

    // Nodes with a mesh, walked parent-first so world transforms compose.
    struct Job {
        int node;
        math::Mat4 world;
    };
    std::vector<Job> stack;
    if (root.contains("scenes") && root["scenes"].size() > 0) {
        const json& scene = root["scenes"].at(static_cast<std::size_t>(root.value("scene", 0)));
        if (scene.contains("nodes")) {
            for (const json& n : scene["nodes"])
                stack.push_back({n.get<int>(), math::Mat4::identity()});
        }
    }
    if (stack.empty()) { // no scene: take every root node
        std::vector<bool> hasParent(nodes.size(), false);
        for (const json& n : nodes) {
            if (!n.contains("children"))
                continue;
            for (const json& c : n["children"]) {
                const std::size_t ci = c.get<std::size_t>();
                if (ci < hasParent.size())
                    hasParent[ci] = true;
            }
        }
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            if (!hasParent[i])
                stack.push_back({static_cast<int>(i), math::Mat4::identity()});
        }
    }

    bool any = false;
    math::Vec3 bmin{0.0f, 0.0f, 0.0f};
    math::Vec3 bmax{0.0f, 0.0f, 0.0f};

    while (!stack.empty()) {
        const Job job = stack.back();
        stack.pop_back();
        if (job.node < 0 || static_cast<std::size_t>(job.node) >= nodes.size())
            continue;
        const json& node = nodes.at(static_cast<std::size_t>(job.node));
        const math::Mat4 world = job.world * localTransform(node);

        if (node.contains("children")) {
            for (const json& c : node["children"])
                stack.push_back({c.get<int>(), world});
        }
        if (!node.contains("mesh"))
            continue;

        const json& mesh = meshes.at(node["mesh"].get<std::size_t>());
        for (const json& prim : mesh["primitives"]) {
            if (!prim.contains("attributes"))
                continue;
            const json& attrs = prim["attributes"];
            if (!attrs.contains("POSITION"))
                continue;
            const AccessorView* positions = accessorAt(attrs["POSITION"].get<int>());
            if (positions == nullptr || positions->data == nullptr)
                continue;

            const AccessorView* normals = nullptr;
            if (attrs.contains("NORMAL")) {
                normals = accessorAt(attrs["NORMAL"].get<int>());
                if (normals != nullptr && normals->data == nullptr)
                    normals = nullptr;
            }
            const AccessorView* uvs = nullptr;
            if (attrs.contains("TEXCOORD_0")) {
                uvs = accessorAt(attrs["TEXCOORD_0"].get<int>());
                if (uvs != nullptr && uvs->data == nullptr)
                    uvs = nullptr;
            }

            // indices (optional: glTF allows a non-indexed primitive)
            AccessorView indices;
            bool indexed = false;
            if (prim.contains("indices")) {
                const AccessorView* idx = accessorAt(prim["indices"].get<int>());
                if (idx == nullptr || idx->data == nullptr)
                    return false;
                indices = *idx;
                indexed = true;
            }

            const int vcount = positions->count;
            const std::uint32_t baseVertex = static_cast<std::uint32_t>(out.mesh.vertices.size());
            for (int i = 0; i < vcount; ++i) {
                math::Vec3 p{readFloat(*positions, i, 0),
                             readFloat(*positions, i, 1),
                             readFloat(*positions, i, 2)};
                p = world.transformPoint(p);
                if (!any) {
                    bmin = p;
                    bmax = p;
                    any = true;
                } else {
                    bmin.x = math::minf(bmin.x, p.x);
                    bmin.y = math::minf(bmin.y, p.y);
                    bmin.z = math::minf(bmin.z, p.z);
                    bmax.x = math::maxf(bmax.x, p.x);
                    bmax.y = math::maxf(bmax.y, p.y);
                    bmax.z = math::maxf(bmax.z, p.z);
                }

                Vertex v;
                v.pos = p;
                v.normal = {0.0f, 1.0f, 0.0f};
                if (normals != nullptr && i < normals->count) {
                    v.normal = world
                                   .transformDir({readFloat(*normals, i, 0),
                                                  readFloat(*normals, i, 1),
                                                  readFloat(*normals, i, 2)})
                                   .normalized();
                }
                if (uvs != nullptr && i < uvs->count) {
                    v.u = readFloat(*uvs, i, 0);
                    v.v = readFloat(*uvs, i, 1);
                }
                v.color = {1.0f, 1.0f, 1.0f, 1.0f};
                out.mesh.vertices.push_back(v);
            }

            if (indexed) {
                for (int i = 0; i < indices.count; ++i)
                    out.mesh.indices.push_back(baseVertex + readIndex(indices, i));
            } else {
                for (int i = 0; i < vcount; ++i)
                    out.mesh.indices.push_back(baseVertex + static_cast<std::uint32_t>(i));
            }
        }
    }

    if (out.mesh.vertices.empty() || out.mesh.indices.empty())
        return fail("glb contains no triangles");

    out.boundsMin = bmin;
    out.boundsMax = bmax;
    return true;
}

} // namespace

bool loadGlb(const std::string& path, GlbModel& out, std::string* error) {
    const assets::LoadResult file = assets::globalLoader().load(path);
    if (!file.ok) {
        if (error != nullptr)
            *error = file.error.empty() ? "file not readable" : file.error;
        return false;
    }
    return parseGlb(file.data.data(), file.data.size(), out, error);
}

bool loadGlbBase64(const std::string& base64, GlbModel& out, std::string* error) {
    const std::vector<std::uint8_t> bytes = decodeBase64(base64);
    if (bytes.empty()) {
        if (error != nullptr)
            *error = "empty base64 payload";
        return false;
    }
    return parseGlb(bytes.data(), bytes.size(), out, error);
}

} // namespace homti::render
