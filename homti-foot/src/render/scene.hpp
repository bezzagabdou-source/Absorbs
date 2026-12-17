// Homti Engine — scene description (backend agnostic).
// Static geometry, instances, lights and sky parameters. The CPU rasteriser and
// the future Vulkan/Metal/DX12 backends all consume this structure, so a scene
// built today renders identically on every backend.
#pragma once

#include <cstdint>
#include <vector>

#include "core/math.hpp"
#include "render/mesh.hpp"

namespace homti::render {

struct Instance {
    int meshId = -1;
    math::Mat4 xform = math::Mat4::identity();
    Material material{};
    bool visible = true;
    /// 0 = opaque, sorted after opaque, drawn back-to-front
    bool transparent = false;
    /// Blob shadow radius in metres (0 = none). Low tier uses these.
    float blobShadowRadius = 0.0f;
};

struct DirectionalLight {
    math::Vec3 direction{-0.4f, -0.8f, -0.4f}; // points FROM the light
    math::Color color{1.0f, 0.95f, 0.85f, 1.0f};
    float intensity = 1.0f;
    bool enabled = true;
};

struct PointLight {
    math::Vec3 position{0.0f, 0.0f, 0.0f};
    math::Color color{1.0f, 0.6f, 0.25f, 1.0f}; // sodium lamp orange
    float intensity = 1.0f;
    float radius = 8.0f;
    bool enabled = false;
    /// 0 = real light, 1 = cheap fake (emissive + billboard only)
    bool fake = false;
};

inline constexpr int kMaxPointLights = 4;

struct SkyParams {
    math::Color top{0.05f, 0.09f, 0.22f, 1.0f};     // deep dusk blue
    math::Color horizon{0.85f, 0.35f, 0.18f, 1.0f}; // red-orange glow
    math::Color ground{0.10f, 0.09f, 0.09f, 1.0f};
    float starAmount = 0.6f; // 0..1, dusk stars
    float sunGlow = 0.35f;   // bloom-ish glow at the horizon
    math::Vec3 sunDirection{-0.6f, 0.08f, -0.5f};
    math::Color sunColor{1.0f, 0.55f, 0.25f, 1.0f};
    float fogDensity = 0.012f; // exponential height/distance haze
    math::Color fogColor{0.55f, 0.33f, 0.26f, 1.0f};
};

/// The whole renderable world for one frame.
class Scene {
public:
    int addMesh(Mesh mesh);
    const Mesh* mesh(int id) const;
    int meshCount() const { return static_cast<int>(meshes_.size()); }

    /// Textures outlive every instance that references them (Scene owns them).
    int addTexture(Texture tex);
    const Texture* texture(int id) const;
    int textureCount() const { return static_cast<int>(textures_.size()); }

    Instance& addInstance(const Instance& inst);
    std::vector<Instance>& instances() { return instances_; }
    const std::vector<Instance>& instances() const { return instances_; }

    DirectionalLight& keyLight() { return key_; }
    const DirectionalLight& keyLight() const { return key_; }
    PointLight& pointLight(int i) { return points_[i]; }
    const PointLight& pointLight(int i) const { return points_[i]; }

    SkyParams& sky() { return sky_; }
    const SkyParams& sky() const { return sky_; }

    void clear();

private:
    std::vector<Mesh> meshes_;
    std::vector<Texture> textures_;
    std::vector<Instance> instances_;
    DirectionalLight key_{};
    PointLight points_[kMaxPointLights] = {};
    SkyParams sky_{};
};

} // namespace homti::render
