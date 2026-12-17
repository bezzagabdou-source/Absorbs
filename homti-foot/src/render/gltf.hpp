// Homti Engine — minimal binary glTF (.glb) import for static street props.
//
// Only what a static prop needs is imported: node transforms, POSITION,
// NORMAL and TEXCOORD_0, merged into one render::Mesh. Textures are ignored
// on purpose — the engine ships no image decoder (D-002: no new third-party
// code), so the caller tints the mesh with Material::albedo instead.
#pragma once

#include <string>

#include "render/mesh.hpp"

namespace homti::render {

/// A prop imported from a glTF 2.0 binary file, already in world scale and
/// with its bounding box measured after the node transforms.
struct GlbModel {
    Mesh mesh;
    math::Vec3 boundsMin{0.0f, 0.0f, 0.0f};
    math::Vec3 boundsMax{0.0f, 0.0f, 0.0f};

    math::Vec3 size() const {
        return {boundsMax.x - boundsMin.x, boundsMax.y - boundsMin.y, boundsMax.z - boundsMin.z};
    }

    /// Geometric centre in the model's own space (use x/z only when the prop
    /// should sit on the ground: boundsMin.y is the floor of the model).
    math::Vec3 center() const {
        return {(boundsMin.x + boundsMax.x) * 0.5f,
                (boundsMin.y + boundsMax.y) * 0.5f,
                (boundsMin.z + boundsMax.z) * 0.5f};
    }
};

/// Load a `.glb` through the asset loader (so CI counts the bytes and a
/// stripped build fails soft instead of crashing). Returns false and fills
/// `error` when the file is missing or is not a glTF 2.0 binary.
bool loadGlb(const std::string& path, GlbModel& out, std::string* error = nullptr);

/// The same parser over a base64 copy of the file — used where the
/// filesystem is unreachable (the Android APK has no mounted assets).
bool loadGlbBase64(const std::string& base64, GlbModel& out, std::string* error = nullptr);

} // namespace homti::render
