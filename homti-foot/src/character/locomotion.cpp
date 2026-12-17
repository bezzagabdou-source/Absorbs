#include "character/locomotion.hpp"

#include "core/math.hpp"

namespace homti::character {
namespace {

using math::Vec2;
using math::Vec3;

} // namespace

void stepLocomotion(ecs::World& world,
                    float dt,
                    const LocomotionParams& params,
                    const MoveIntent& intent,
                    int controlledEntity) {
    auto& t = world.transform();
    auto& v = world.velocity();
    auto& st = world.stamina();
    auto& anim = world.anim();
    auto& body = world.body();

    // human input only for the controlled entity; AI overwrites `intent` later
    for (int e = 0; e < world.capacity(); ++e) {
        if (!world.alive(e))
            continue;
        if (body.kind[static_cast<ecs::Entity>(e)] != ecs::BodyKind::Capsule)
            continue;

        // Only the human-controlled entity receives the stick/keys for now.
        // Phase 4 gives every entity an AI decision that writes `intent` here.
        if (e != controlledEntity) {
            v.vx[e] = 0.0f;
            v.vz[e] = 0.0f;
            anim.state[e] = ecs::AnimState::Idle;
            anim.stateTime[e] += dt;
            continue;
        }

        const MoveIntent& move = intent;
        const Vec2 want = move.move;
        const float wantLen = math::minf(want.length(), 1.0f);

        // stamina gates the sprint (brief §C: sprint decay), with hysteresis
        if (st.exhausted[e] != 0) {
            if (st.value[e] >= params.staminaRecoveredAt)
                st.exhausted[e] = 0;
        } else if (st.value[e] <= params.staminaExhaustedAt) {
            st.exhausted[e] = 1;
        }
        const bool exhausted = st.exhausted[e] != 0;
        bool sprinting = move.sprint && wantLen > 0.15f && !exhausted;
        if (sprinting) {
            st.value[e] = math::maxf(0.0f, st.value[e] - params.staminaDrain * dt);
        } else {
            st.value[e] = math::minf(st.max[e], st.value[e] + params.staminaRegen * dt);
        }

        float targetSpeed = 0.0f;
        if (wantLen > 0.05f) {
            const float base = sprinting ? params.sprintSpeed
                                         : math::lerpf(params.walkSpeed,
                                                       params.jogSpeed,
                                                       math::clampf(wantLen, 0.0f, 1.0f));
            targetSpeed = base * math::clampf(wantLen / 0.85f, 0.0f, 1.0f);
        }

        const Vec2 desired = want.normalized() * targetSpeed;
        const Vec2 current{v.vx[e], v.vz[e]};
        const float speedNow = current.length();

        // acceleration with inertia: never snap to the desired velocity
        Vec2 delta = desired - current;
        const float deltaLen = delta.length();
        const float rate =
            (targetSpeed > speedNow ? params.acceleration : params.deceleration) * dt;
        Vec2 next;
        if (deltaLen <= rate || deltaLen < 1e-6f) {
            next = desired;
        } else {
            next = current + delta.normalized() * rate;
        }

        // hard clamp so a bad intent can never teleport the player
        const float maxSpeed = params.sprintSpeed * 1.05f;
        if (next.length() > maxSpeed)
            next = next.normalized() * maxSpeed;
        if (!next.finite())
            next = {0.0f, 0.0f};

        v.vx[e] = next.x;
        v.vz[e] = next.y;

        t.px[e] += v.vx[e] * dt;
        t.pz[e] += v.vz[e] * dt;
        t.py[e] = 0.0f; // street ground plane; Phase 3 adds kerbs/heightfield

        // facing inertia: turn toward the movement direction, faster when slow
        if (next.lengthSq() > 0.04f) {
            const float targetYaw = math::atan2f_(next.y, next.x);
            const float turnRate =
                math::lerpf(params.turnRateIdle,
                            params.turnRateRad,
                            math::clampf(speedNow / params.sprintSpeed, 0.0f, 1.0f));
            const float deltaAngle = math::angleDelta(t.yaw[e], targetYaw);
            const float maxStep = turnRate * dt;
            t.yaw[e] += math::clampf(deltaAngle, -maxStep, maxStep);
        }

        anim.state[e] = chooseAnimState(world, e, sprinting);
        anim.stateTime[e] += dt;
        // stride phase drives foot-down animation events and foot IK
        const float stride = speedNow > 0.2f ? speedNow * 0.45f : 0.0f;
        anim.footPhase[e] = std::fmod(anim.footPhase[e] + stride * dt, 1.0f);
    }

    separateCapsules(world, params, dt);
}

void separateCapsules(ecs::World& world, const LocomotionParams& params, float dt) {
    auto& t = world.transform();
    auto& body = world.body();

    for (int i = 0; i < world.capacity(); ++i) {
        if (!world.alive(i))
            continue;
        if (body.kind[static_cast<ecs::Entity>(i)] != ecs::BodyKind::Capsule)
            continue;
        for (int j = i + 1; j < world.capacity(); ++j) {
            if (!world.alive(j))
                continue;
            if (body.kind[static_cast<ecs::Entity>(j)] != ecs::BodyKind::Capsule)
                continue;

            const float rr = params.capsuleRadius * 2.0f;
            const float dx = t.px[j] - t.px[i];
            const float dz = t.pz[j] - t.pz[i];
            const float d2 = dx * dx + dz * dz;
            if (d2 >= rr * rr || d2 < 1e-9f)
                continue;

            const float d = std::sqrt(d2);
            const float overlap = rr - d;
            const Vec2 n{dx / d, dz / d};
            // equal-mass soft push, capped so it never launches anyone
            const float push = math::minf(overlap * 0.5f, params.separationForce * dt);
            t.px[i] -= n.x * push;
            t.pz[i] -= n.y * push;
            t.px[j] += n.x * push;
            t.pz[j] += n.y * push;
        }
    }
}

ecs::AnimState chooseAnimState(const ecs::World& world, ecs::Entity e, bool sprinting) {
    const auto& v = world.velocity();
    const float speed = std::sqrt(v.vx[e] * v.vx[e] + v.vz[e] * v.vz[e]);
    if (speed < 0.15f)
        return ecs::AnimState::Idle;
    if (speed < 1.2f)
        return ecs::AnimState::Walk;
    if (sprinting)
        return ecs::AnimState::Sprint;
    if (speed < 3.4f)
        return ecs::AnimState::Jog;
    return ecs::AnimState::Sprint;
}

} // namespace homti::character
