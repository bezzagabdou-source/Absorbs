#pragma once

#include "CoreMath.h"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace ElBahdja::AssetForge
{

struct PbrMaterial
{
    std::string name;
    Core::ColorRGBA baseColor{0.8f, 0.8f, 0.8f, 1.0f};
    float metallic  = 0.0f;
    float roughness = 0.65f;
    Core::Vec3 emissive{0.0f, 0.0f, 0.0f};
    bool doubleSided = false;
    bool alphaBlend  = false;
};

struct Vertex
{
    Core::Vec3 pos;
    Core::Vec3 normal;
    Core::Vec2 uv;
};

struct SubMesh
{
    int materialIndex = 0;
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

struct SceneModel
{
    std::string name;
    std::vector<PbrMaterial> materials;
    std::vector<SubMesh> submeshes;

    int AddMaterial(const PbrMaterial& mat)
    {
        materials.push_back(mat);
        return static_cast<int>(materials.size()) - 1;
    }

    SubMesh& GetOrCreateSubMesh(int matIdx)
    {
        for (auto& sm : submeshes)
        {
            if (sm.materialIndex == matIdx) return sm;
        }
        SubMesh sm;
        sm.materialIndex = matIdx;
        submeshes.push_back(std::move(sm));
        return submeshes.back();
    }

    size_t TotalTriangles() const noexcept
    {
        size_t t = 0;
        for (const auto& sm : submeshes) t += sm.indices.size() / 3;
        return t;
    }

    size_t TotalVertices() const noexcept
    {
        size_t v = 0;
        for (const auto& sm : submeshes) v += sm.vertices.size();
        return v;
    }
};

// Convert sRGB [0..1] color to linear light for strict glTF 2.0 PBR baseColorFactor accuracy
inline float SrgbToLinear(float c) noexcept
{
    c = Core::Clamp(c, 0.0f, 1.0f);
    return (c <= 0.04045f) ? (c / 12.92f) : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

inline std::string EscapeJson(const std::string& s)
{
    std::string out;
    out.reserve(s.size() + 4);
    for (char ch : s)
    {
        if (ch == '"') out += "\\\"";
        else if (ch == '\\') out += "\\\\";
        else out += ch;
    }
    return out;
}

inline bool WriteGlb(const SceneModel& model, const std::string& filePath)
{
    // Build single tightly-packed BIN buffer with 4-byte aligned views
    std::vector<uint8_t> bin;
    struct BufferViewDesc { size_t offset; size_t length; int target; };
    struct AccessorDesc
    {
        int bufferView;
        int componentType; // 5126=FLOAT, 5125=UNSIGNED_INT
        size_t count;
        std::string type;  // VEC3, VEC2, SCALAR
        bool hasMinMax = false;
        Core::Vec3 minV;
        Core::Vec3 maxV;
    };
    struct PrimDesc { int posAcc; int normAcc; int uvAcc; int idxAcc; int matIdx; };

    std::vector<BufferViewDesc> views;
    std::vector<AccessorDesc> accessors;
    std::vector<PrimDesc> prims;

    auto pad4 = [&](std::vector<uint8_t>& buf, uint8_t padByte = 0)
    {
        while (buf.size() % 4 != 0) buf.push_back(padByte);
    };

    auto appendBytes = [&](const void* ptr, size_t nbytes, int target) -> int
    {
        pad4(bin, 0);
        const size_t off = bin.size();
        bin.resize(off + nbytes);
        std::memcpy(bin.data() + off, ptr, nbytes);
        views.push_back({off, nbytes, target});
        return static_cast<int>(views.size()) - 1;
    };

    for (const auto& sm : model.submeshes)
    {
        if (sm.vertices.empty() || sm.indices.empty()) continue;

        std::vector<float> posData;  posData.reserve(sm.vertices.size() * 3);
        std::vector<float> normData; normData.reserve(sm.vertices.size() * 3);
        std::vector<float> uvData;   uvData.reserve(sm.vertices.size() * 2);

        Core::Vec3 mn{ std::numeric_limits<float>::max(),  std::numeric_limits<float>::max(),  std::numeric_limits<float>::max()};
        Core::Vec3 mx{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};

        for (const auto& v : sm.vertices)
        {
            posData.push_back(v.pos.x); posData.push_back(v.pos.y); posData.push_back(v.pos.z);
            mn.x = std::min(mn.x, v.pos.x); mn.y = std::min(mn.y, v.pos.y); mn.z = std::min(mn.z, v.pos.z);
            mx.x = std::max(mx.x, v.pos.x); mx.y = std::max(mx.y, v.pos.y); mx.z = std::max(mx.z, v.pos.z);

            const Core::Vec3 n = v.normal.Normalized();
            normData.push_back(n.x); normData.push_back(n.y); normData.push_back(n.z);
            uvData.push_back(v.uv.x); uvData.push_back(v.uv.y);
        }

        const int vPos  = appendBytes(posData.data(),  posData.size()  * sizeof(float),    34962);
        const int vNorm = appendBytes(normData.data(), normData.size() * sizeof(float),    34962);
        const int vUv   = appendBytes(uvData.data(),   uvData.size()   * sizeof(float),    34962);
        const int vIdx  = appendBytes(sm.indices.data(), sm.indices.size() * sizeof(uint32_t), 34963);

        const int aPos = static_cast<int>(accessors.size());
        accessors.push_back({vPos, 5126, sm.vertices.size(), "VEC3", true, mn, mx});
        const int aNorm = static_cast<int>(accessors.size());
        accessors.push_back({vNorm, 5126, sm.vertices.size(), "VEC3", false, {}, {}});
        const int aUv = static_cast<int>(accessors.size());
        accessors.push_back({vUv, 5126, sm.vertices.size(), "VEC2", false, {}, {}});
        const int aIdx = static_cast<int>(accessors.size());
        accessors.push_back({vIdx, 5125, sm.indices.size(), "SCALAR", false, {}, {}});

        prims.push_back({aPos, aNorm, aUv, aIdx, sm.materialIndex});
    }

    pad4(bin, 0);

    std::ostringstream js;
    js.precision(6);
    js << std::fixed;
    js << "{\"asset\":{\"version\":\"2.0\",\"generator\":\"ElBahdja AssetForge C++20\"},";
    js << "\"scene\":0,\"scenes\":[{\"name\":\"" << EscapeJson(model.name) << "\",\"nodes\":[0]}],";
    js << "\"nodes\":[{\"name\":\"" << EscapeJson(model.name) << "\",\"mesh\":0}],";

    // Materials
    js << "\"materials\":[";
    for (size_t i = 0; i < model.materials.size(); ++i)
    {
        const auto& m = model.materials[i];
        if (i > 0) js << ",";
        js << "{\"name\":\"" << EscapeJson(m.name) << "\",\"pbrMetallicRoughness\":{"
           << "\"baseColorFactor\":["
           << SrgbToLinear(m.baseColor.r) << ","
           << SrgbToLinear(m.baseColor.g) << ","
           << SrgbToLinear(m.baseColor.b) << ","
           << Core::Clamp(m.baseColor.a, 0.0f, 1.0f) << "],"
           << "\"metallicFactor\":" << Core::Clamp(m.metallic, 0.0f, 1.0f) << ","
           << "\"roughnessFactor\":" << Core::Clamp(m.roughness, 0.02f, 1.0f) << "}";
        if (m.emissive.LengthSq() > 1e-5f)
        {
            js << ",\"emissiveFactor\":["
               << Core::Clamp(m.emissive.x, 0.0f, 1.0f) << ","
               << Core::Clamp(m.emissive.y, 0.0f, 1.0f) << ","
               << Core::Clamp(m.emissive.z, 0.0f, 1.0f) << "]";
        }
        if (m.doubleSided) js << ",\"doubleSided\":true";
        if (m.alphaBlend)  js << ",\"alphaMode\":\"BLEND\"";
        js << "}";
    }
    js << "],";

    // Mesh primitives
    js << "\"meshes\":[{\"name\":\"" << EscapeJson(model.name) << "\",\"primitives\":[";
    for (size_t i = 0; i < prims.size(); ++i)
    {
        const auto& p = prims[i];
        if (i > 0) js << ",";
        js << "{\"attributes\":{\"POSITION\":" << p.posAcc
           << ",\"NORMAL\":" << p.normAcc
           << ",\"TEXCOORD_0\":" << p.uvAcc << "},"
           << "\"indices\":" << p.idxAcc
           << ",\"material\":" << p.matIdx << "}";
    }
    js << "]}],";

    // Accessors
    js << "\"accessors\":[";
    for (size_t i = 0; i < accessors.size(); ++i)
    {
        const auto& a = accessors[i];
        if (i > 0) js << ",";
        js << "{\"bufferView\":" << a.bufferView
           << ",\"componentType\":" << a.componentType
           << ",\"count\":" << a.count
           << ",\"type\":\"" << a.type << "\"";
        if (a.hasMinMax)
        {
            js << ",\"min\":[" << a.minV.x << "," << a.minV.y << "," << a.minV.z << "]"
               << ",\"max\":[" << a.maxV.x << "," << a.maxV.y << "," << a.maxV.z << "]";
        }
        js << "}";
    }
    js << "],";

    // BufferViews
    js << "\"bufferViews\":[";
    for (size_t i = 0; i < views.size(); ++i)
    {
        const auto& v = views[i];
        if (i > 0) js << ",";
        js << "{\"buffer\":0,\"byteOffset\":" << v.offset
           << ",\"byteLength\":" << v.length
           << ",\"target\":" << v.target << "}";
    }
    js << "],";

    // Buffer
    js << "\"buffers\":[{\"byteLength\":" << bin.size() << "}]}";

    std::string jsonStr = js.str();
    while (jsonStr.size() % 4 != 0) jsonStr.push_back(' '); // GLB JSON chunk padded with 0x20 spaces

    const uint32_t magic = 0x46546C67u; // "glTF"
    const uint32_t version = 2u;
    const uint32_t jsonLen = static_cast<uint32_t>(jsonStr.size());
    const uint32_t jsonType = 0x4E4F534Au; // "JSON"
    const uint32_t binLen = static_cast<uint32_t>(bin.size());
    const uint32_t binType = 0x004E4942u;  // "BIN\0"
    const uint32_t totalLen = 12u + 8u + jsonLen + 8u + binLen;

    std::ofstream ofs(filePath, std::ios::binary);
    if (!ofs) return false;
    auto w32 = [&](uint32_t val) { ofs.write(reinterpret_cast<const char*>(&val), 4); };
    w32(magic);
    w32(version);
    w32(totalLen);
    w32(jsonLen);
    w32(jsonType);
    ofs.write(jsonStr.data(), static_cast<std::streamsize>(jsonLen));
    w32(binLen);
    w32(binType);
    ofs.write(reinterpret_cast<const char*>(bin.data()), static_cast<std::streamsize>(binLen));
    return ofs.good();
}

} // namespace ElBahdja::AssetForge
