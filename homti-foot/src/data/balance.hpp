// Homti Engine — data tables loaded from data/*.json (no recompile needed).
#pragma once

#include <string>

#include "character/locomotion.hpp"
#include "core/fixed_step.hpp"
#include "physics/ball.hpp"
#include "render/camera.hpp"

namespace homti::data {

/// Everything tunable that the simulation reads, flattened into POD tables at
/// load time. JSON is parsed once; the hot path never touches it.
struct Balance {
    physics::BallParams ball{};
    physics::SurfaceProps surfaces[static_cast<int>(physics::Surface::Count)] = {};
    character::LocomotionParams locomotion{};
    render::CameraParams camera{};
    core::FixedStepConfig fixedStep{};

    float chargeFullSeconds = 0.5f;
    float inputBufferSeconds = 0.15f;
    float deadZone = 0.08f;
    float holdThresholdSeconds = 0.18f;
    float doubleTapWindowSeconds = 0.25f;

    float goalWidthM = 4.5f;
    float goalHeightM = 2.0f;
    float mapLengthM = 28.0f;
    float mapWidthM = 11.0f;
    float carPassMinSeconds = 40.0f;
    float carPassMaxSeconds = 90.0f;

    /// True when every value came from a parsed file (false = built-in defaults).
    bool loadedFromFile = false;
    /// Human-readable list of problems found while loading.
    std::string warnings;
};

/// Load `path` (JSON) over the built-in defaults. Missing file → defaults with
/// a warning, never a crash. Returns the table.
Balance loadBalance(const std::string& path);

/// Built-in defaults (identical to data/balance.json so the game runs before
/// the data pack is present).
Balance defaultBalance();

}  // namespace homti::data
