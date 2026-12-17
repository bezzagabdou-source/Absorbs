#include "data/balance.hpp"

#include "assets/loader.hpp"
#include "core/log.hpp"
#include "third_party/nlohmann/json.hpp"

namespace homti::data {
namespace {

using nlohmann::json;

void warn(Balance& b, const std::string& msg) {
    if (!b.warnings.empty())
        b.warnings += "; ";
    b.warnings += msg;
}

float getf(const json& j, const char* key, float fallback, Balance& b) {
    if (!j.contains(key)) {
        warn(b, std::string("missing key ") + key);
        return fallback;
    }
    const auto& v = j.at(key);
    if (!v.is_number()) {
        warn(b, std::string("non-numeric key ") + key);
        return fallback;
    }
    return v.get<float>();
}

} // namespace

Balance defaultBalance() {
    Balance b;
    using physics::Surface;
    for (int i = 0; i < static_cast<int>(Surface::Count); ++i) {
        b.surfaces[i] = physics::propsFor(static_cast<Surface>(i));
    }
    return b;
}

Balance loadBalance(const std::string& path) {
    Balance b = defaultBalance();

    bool ok = false;
    const std::string text = assets::globalLoader().loadText(path, &ok);
    if (!ok) {
        warn(b, "balance file not readable, using built-in defaults");
        log::warn("data", "balance.json unavailable (%s)", path.c_str());
        return b;
    }

    json root;
    try {
        root = json::parse(text);
    } catch (const std::exception& e) {
        warn(b, std::string("json parse error: ") + e.what());
        log::error("data", "balance.json parse error: %s", e.what());
        return b;
    }

    try {
        if (root.contains("physics") && root["physics"].contains("ball")) {
            const json& j = root["physics"]["ball"];
            b.ball.massKg = getf(j, "mass_kg", b.ball.massKg, b);
            b.ball.radius = getf(j, "radius_m", b.ball.radius, b);
            b.ball.dragCoefficient = getf(j, "drag_coefficient", b.ball.dragCoefficient, b);
            b.ball.magnusCoefficient = getf(j, "magnus_coefficient", b.ball.magnusCoefficient, b);
            b.ball.gravity = getf(j, "gravity_mps2", b.ball.gravity, b);
            b.ball.maxSpeed = getf(j, "max_speed_mps", b.ball.maxSpeed, b);
            b.ball.maxStepMeters = getf(j, "max_step_m", b.ball.maxStepMeters, b);
            b.ball.airDamping = getf(j, "air_damping", b.ball.airDamping, b);
            b.ball.spinDecay = getf(j, "spin_decay", b.ball.spinDecay, b);
            b.ball.sleepSpeed = getf(j, "sleep_speed", b.ball.sleepSpeed, b);
        } else {
            warn(b, "physics.ball missing");
        }

        if (root.contains("physics") && root["physics"].contains("surfaces")) {
            const json& js = root["physics"]["surfaces"];
            for (int i = 0; i < static_cast<int>(physics::Surface::Count); ++i) {
                const auto s = static_cast<physics::Surface>(i);
                const char* name = physics::surfaceName(s);
                if (!js.contains(name)) {
                    warn(b, std::string("surface missing: ") + name);
                    continue;
                }
                const json& e = js[name];
                b.surfaces[i].restitution = getf(e, "restitution", b.surfaces[i].restitution, b);
                b.surfaces[i].friction = getf(e, "friction", b.surfaces[i].friction, b);
                b.surfaces[i].rollingResistance =
                    getf(e, "rolling_resistance", b.surfaces[i].rollingResistance, b);
            }
        }

        if (root.contains("player")) {
            const json& j = root["player"];
            b.locomotion.walkSpeed = getf(j, "walk_speed", b.locomotion.walkSpeed, b);
            b.locomotion.jogSpeed = getf(j, "jog_speed", b.locomotion.jogSpeed, b);
            b.locomotion.sprintSpeed = getf(j, "sprint_speed", b.locomotion.sprintSpeed, b);
            b.locomotion.acceleration = getf(j, "acceleration", b.locomotion.acceleration, b);
            b.locomotion.deceleration = getf(j, "deceleration", b.locomotion.deceleration, b);
            b.locomotion.turnRateRad = getf(j, "turn_rate_rad", b.locomotion.turnRateRad, b);
            b.locomotion.staminaMax = getf(j, "stamina_max", b.locomotion.staminaMax, b);
            b.locomotion.staminaDrain = getf(j, "stamina_drain", b.locomotion.staminaDrain, b);
            b.locomotion.staminaRegen = getf(j, "stamina_regen", b.locomotion.staminaRegen, b);
            b.locomotion.staminaExhaustedAt =
                getf(j, "stamina_exhausted_at", b.locomotion.staminaExhaustedAt, b);
            b.locomotion.staminaRecoveredAt =
                getf(j, "stamina_recovered_at", b.locomotion.staminaRecoveredAt, b);
            b.locomotion.capsuleRadius = getf(j, "capsule_radius", b.locomotion.capsuleRadius, b);
        }

        if (root.contains("controls")) {
            const json& j = root["controls"];
            b.chargeFullSeconds = getf(j, "charge_full_s", b.chargeFullSeconds, b);
            b.inputBufferSeconds = getf(j, "input_buffer_s", b.inputBufferSeconds, b);
            b.deadZone = getf(j, "dead_zone", b.deadZone, b);
            b.holdThresholdSeconds = getf(j, "hold_threshold_s", b.holdThresholdSeconds, b);
            b.doubleTapWindowSeconds = getf(j, "double_tap_window_s", b.doubleTapWindowSeconds, b);
        }

        if (root.contains("camera")) {
            const json& j = root["camera"];
            b.camera.fovYDeg = getf(j, "fov_deg", b.camera.fovYDeg, b);
            b.camera.followDistance = getf(j, "follow_distance", b.camera.followDistance, b);
            b.camera.followHeight = getf(j, "follow_height", b.camera.followHeight, b);
            b.camera.lateralOffset = getf(j, "lateral_offset", b.camera.lateralOffset, b);
            b.camera.lookAhead = getf(j, "look_ahead", b.camera.lookAhead, b);
        }

        if (root.contains("match")) {
            const json& j = root["match"];
            b.goalWidthM = getf(j, "goal_width_m", b.goalWidthM, b);
            b.goalHeightM = getf(j, "goal_height_m", b.goalHeightM, b);
            b.mapLengthM = getf(j, "map_length_m", b.mapLengthM, b);
            b.mapWidthM = getf(j, "map_width_m", b.mapWidthM, b);
            b.carPassMinSeconds = getf(j, "car_pass_min_s", b.carPassMinSeconds, b);
            b.carPassMaxSeconds = getf(j, "car_pass_max_s", b.carPassMaxSeconds, b);
            const float hz = getf(j, "tick_hz", static_cast<float>(b.fixedStep.tickHz), b);
            if (hz >= 30.0f && hz <= 240.0f)
                b.fixedStep.tickHz = static_cast<double>(hz);
        }

        b.loadedFromFile = true;
    } catch (const std::exception& e) {
        warn(b, std::string("schema error: ") + e.what());
        log::error("data", "balance.json schema error: %s", e.what());
    }

    if (!b.warnings.empty()) {
        log::warn("data", "balance warnings: %s", b.warnings.c_str());
    }
    return b;
}

} // namespace homti::data
