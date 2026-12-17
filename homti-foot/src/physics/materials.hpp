// Homti Engine — physics material table.
// Restitution / friction / rolling resistance per surface pair, exactly the
// numbers the brief specifies (appendix D) and every one of them lives in
// data/balance.json so a playtest never needs a recompile.
#pragma once

#include <cstdint>

namespace homti::physics {

enum class Surface : std::uint8_t {
    Asphalt = 0,
    Dirt,
    Concrete,     // walls / plaster
    Grass,
    Puddle,
    MetalCar,
    Glass,
    Stone,        // the goal stones
    Wood,
    Count,
};

const char* surfaceName(Surface s);
Surface surfaceFromName(const char* name);

struct SurfaceProps {
    float restitution;        // bounce coefficient vs the ball
    float friction;           // tangential damping on contact
    float rollingResistance;  // m/s^2 lost while rolling
    bool wet;                 // extra slip + splash particles
    bool sparks;              // metal/stone impacts throw sparks
};

/// Defaults straight from the brief (appendix D); data/balance.json overrides.
SurfaceProps propsFor(Surface s);

/// Effective restitution for a ball (treated as its own surface `ballSide`)
/// hitting `other`. We take the softer of the two: a bounce never gains energy
/// relative to either partner (docs/TESTPLAN.md energy-decay test).
float restitutionBetween(Surface ballSide, Surface other);

}  // namespace homti::physics
