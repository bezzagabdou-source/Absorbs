// Homti Engine — character locomotion solver.
// Acceleration curves, turn inertia, sprint stamina, soft capsule separation and
// animation-state selection. Phase 1 ships the movement core; Phase 3 layers
// possession, dribble and kicks on top of the same solver.
#pragma once

#include "ecs/world.hpp"
#include "physics/ball.hpp"

namespace homti::character {

struct LocomotionParams {
    float walkSpeed = 2.2f; // m/s
    float jogSpeed = 4.4f;
    float sprintSpeed = 7.0f;   // street kids are quick
    float acceleration = 14.0f; // m/s² toward the desired velocity
    float deceleration = 18.0f;
    float turnRateRad = 9.0f;   // facing inertia: rad/s at full speed
    float turnRateIdle = 14.0f; // snappier when nearly standing
    float staminaMax = 100.0f;
    float staminaDrain = 14.0f;       // per second while sprinting
    float staminaRegen = 9.0f;        // per second while not sprinting
    float staminaExhaustedAt = 5.0f;  // sprint latches OFF at or below this
    float staminaRecoveredAt = 15.0f; // and only latches back ON at or above this
    float capsuleRadius = 0.32f;
    float separationForce = 3.0f;
};

struct MoveIntent {
    math::Vec2 move{0.0f, 0.0f}; // normalised stick/keys, length <= 1
    bool sprint = false;
};

/// Advance one fixed tick for every alive capsule entity.
/// `ballWorld` is used only for the ground height (single ground plane at y=0).
void stepLocomotion(ecs::World& world,
                    float dt,
                    const LocomotionParams& params,
                    const MoveIntent& intent,
                    int controlledEntity);

/// Push overlapping capsules apart (no pinning, no jitter — brief §AC).
void separateCapsules(ecs::World& world, const LocomotionParams& params, float dt);

/// Pick the animation state from speed + stamina (drives the anim system).
ecs::AnimState chooseAnimState(const ecs::World& world, ecs::Entity e, bool sprinting);

} // namespace homti::character
