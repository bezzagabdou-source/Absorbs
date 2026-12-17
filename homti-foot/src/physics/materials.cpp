#include "physics/materials.hpp"

#include "core/math.hpp"

#include <cstring>

namespace homti::physics {

const char* surfaceName(Surface s) {
    switch (s) {
        case Surface::Asphalt:
            return "asphalt";
        case Surface::Dirt:
            return "dirt";
        case Surface::Concrete:
            return "concrete";
        case Surface::Grass:
            return "grass";
        case Surface::Puddle:
            return "puddle";
        case Surface::MetalCar:
            return "metal_car";
        case Surface::Glass:
            return "glass";
        case Surface::Stone:
            return "stone";
        case Surface::Wood:
            return "wood";
        case Surface::Count:
            break;
    }
    return "asphalt";
}

Surface surfaceFromName(const char* name) {
    if (name == nullptr)
        return Surface::Asphalt;
    for (int i = 0; i < static_cast<int>(Surface::Count); ++i) {
        const auto s = static_cast<Surface>(i);
        if (std::strcmp(surfaceName(s), name) == 0)
            return s;
    }
    return Surface::Asphalt;
}

SurfaceProps propsFor(Surface s) {
    switch (s) {
        case Surface::Dirt:
            return {0.45f, 0.85f, 0.060f, false, false};
        case Surface::Grass:
            return {0.55f, 0.80f, 0.045f, false, false};
        case Surface::Puddle:
            return {0.35f, 0.55f, 0.090f, true, false};
        case Surface::MetalCar:
            return {0.55f, 0.90f, 0.015f, false, true};
        case Surface::Glass:
            return {0.50f, 0.95f, 0.015f, false, false};
        case Surface::Stone:
            return {0.60f, 0.92f, 0.020f, false, true};
        case Surface::Wood:
            return {0.50f, 0.85f, 0.030f, false, false};
        case Surface::Concrete:
            return {0.70f, 0.94f, 0.020f, false, false};
        case Surface::Asphalt:
        case Surface::Count:
            break;
    }
    // asphalt (default): restitution 0.78, rolling resistance 0.015
    return {0.78f, 0.96f, 0.015f, false, false};
}

float restitutionBetween(Surface ballSide, Surface other) {
    return math::minf(propsFor(ballSide).restitution, propsFor(other).restitution);
}

} // namespace homti::physics
