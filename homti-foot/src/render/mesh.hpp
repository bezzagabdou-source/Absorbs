// Homti Engine — meshes and primitive builders.
// Meshes are plain vertex/index arrays owned by the asset layer; the CPU
// rasteriser and the future GPU backends consume the same layout.
#pragma once

#include <cstdint>
#include <vector>

#include "core/math.hpp"

namespace homti::render {

struct Vertex {
    math::Vec3 pos{0.0f, 0.0f, 0.0f};
    math::Vec3 normal{0.0f, 1.0f, 0.0f};
    math::Color color{1.0f, 1.0f, 1.0f, 1.0f};
    float u = 0.0f;
    float v = 0.0f;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    int triangleCount() const { return static_cast<int>(indices.size() / 3); }
    bool empty() const { return indices.empty(); }
};

struct Material {
    math::Color albedo{0.7f, 0.7f, 0.7f, 1.0f};
    float roughness = 0.8f;
    float metalness = 0.0f;
    math::Color emissive{0.0f, 0.0f, 0.0f, 1.0f};
    float emissiveIntensity = 0.0f;
    /// 0 = opaque, 1 = fully additive glow (lamps, light cones)
    float additive = 0.0f;

    /// Index into Scene::textures(); -1 keeps the flat albedo above.
    int albedoMap = -1;
    /// Texture repeats across one UV unit (asphalt tiles every few metres,
    /// a facade repeats once per window bay). Non-uniform on purpose: a
    /// building face is 44 m wide but only 8 m tall.
    math::Vec2 uvTiling{1.0f, 1.0f};
};

/// RGBA8 texture, row-major, top-down. Procedural at boot today; the asset
/// layer drops PNG-decoded bytes into the same struct later, and GPU
/// backends upload exactly these bytes.
struct Texture {
    /// One downsampled level of the mip chain (level 1 = size/2, ...).
    /// Sizes are powers of two so a sample is a mask, not a divide.
    struct Mip {
        int size = 0;
        std::vector<std::uint8_t> rgba;
    };

    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba; // level 0
    std::vector<Mip> mips;          // level 1 .. mips.size()

    bool empty() const { return width <= 0 || height <= 0 || rgba.empty(); }
};

/// Axis-aligned box centred at origin with half extents (hx, hy, hz).
Mesh makeBox(float hx, float hy, float hz, math::Color color = {0.7f, 0.7f, 0.7f, 1.0f});

/// Horizontal plane centred at origin, normal +Y, size (w, d) in metres.
Mesh makePlane(float w, float d, math::Color color = {0.4f, 0.4f, 0.4f, 1.0f});

/// UV sphere (used for the ball, lamp globes, tree canopies).
Mesh makeSphere(float radius,
                int segments = 16,
                int rings = 12,
                math::Color color = {1.0f, 1.0f, 1.0f, 1.0f});

/// Vertical cylinder centred at origin (lamp posts, tree trunks, bollards).
Mesh makeCylinder(float radius,
                  float halfHeight,
                  int segments = 12,
                  math::Color color = {0.5f, 0.5f, 0.5f, 1.0f});

/// A capsule approximated as a cylinder with hemispherical caps (players).
Mesh makeCapsule(float radius,
                 float halfBodyHeight,
                 int segments = 12,
                 math::Color color = {0.9f, 0.75f, 0.6f, 1.0f});

/// Append `src` transformed by `xform` into `dst` (used for merged statics).
void appendMesh(Mesh& dst, const Mesh& src, const math::Mat4& xform);

} // namespace homti::render
