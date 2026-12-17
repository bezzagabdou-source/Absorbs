#include <catch.hpp>

#include "character/locomotion.hpp"

using namespace homti;
using namespace homti::character;

namespace {

struct Fixture {
    ecs::World world;
    LocomotionParams params;
    ecs::Entity e = ecs::kInvalidEntity;

    explicit Fixture() {
        e = world.create();
        auto& b = world.body();
        b.kind[e] = ecs::BodyKind::Capsule;
        b.radius[e] = params.capsuleRadius;
        world.stamina().value[e] = params.staminaMax;
        world.stamina().max[e] = params.staminaMax;
    }
};

} // namespace

TEST_CASE("the capsule accelerates instead of teleporting to full speed") {
    Fixture f;
    MoveIntent intent;
    intent.move = {1.0f, 0.0f};

    const float dt = 1.0f / 60.0f;
    character::stepLocomotion(f.world, dt, f.params, intent, static_cast<int>(f.e));

    const auto& v = f.world.velocity();
    REQUIRE(v.vx[f.e] > 0.0f);
    REQUIRE(v.vx[f.e] <= f.params.acceleration * dt + 1e-4f); // capped by accel
    REQUIRE(v.vx[f.e] < f.params.jogSpeed);                   // far from top speed
}

TEST_CASE("the capsule reaches and never exceeds its jog speed") {
    Fixture f;
    MoveIntent intent;
    intent.move = {1.0f, 0.0f};
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 600; ++i) {
        character::stepLocomotion(f.world, dt, f.params, intent, static_cast<int>(f.e));
    }
    const auto& v = f.world.velocity();
    const float speed = std::sqrt(v.vx[f.e] * v.vx[f.e] + v.vz[f.e] * v.vz[f.e]);
    REQUIRE(speed <= f.params.jogSpeed + 1e-3f);
    REQUIRE(speed > f.params.jogSpeed * 0.9f);
}

TEST_CASE("sprinting is faster than jogging and drains stamina") {
    Fixture f;
    MoveIntent jog;
    jog.move = {1.0f, 0.0f};
    MoveIntent sprint = jog;
    sprint.sprint = true;

    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 300; ++i) {
        character::stepLocomotion(f.world, dt, f.params, jog, static_cast<int>(f.e));
    }
    const float jogSpeed = std::sqrt(f.world.velocity().vx[f.e] * f.world.velocity().vx[f.e] +
                                     f.world.velocity().vz[f.e] * f.world.velocity().vz[f.e]);

    f.world.stamina().value[f.e] = f.params.staminaMax;
    for (int i = 0; i < 300; ++i) {
        character::stepLocomotion(f.world, dt, f.params, sprint, static_cast<int>(f.e));
    }
    const float sprintSpeed = std::sqrt(f.world.velocity().vx[f.e] * f.world.velocity().vx[f.e] +
                                        f.world.velocity().vz[f.e] * f.world.velocity().vz[f.e]);

    REQUIRE(sprintSpeed > jogSpeed);
    REQUIRE(f.world.stamina().value[f.e] < f.params.staminaMax);
}

TEST_CASE("an exhausted player cannot sprint") {
    Fixture f;
    f.world.stamina().value[f.e] = 1.0f; // below staminaExhaustedAt
    f.params.staminaRegen = 0.0f;        // hold the bar low for the whole test
    MoveIntent intent;
    intent.move = {1.0f, 0.0f};
    intent.sprint = true;

    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 120; ++i) {
        character::stepLocomotion(f.world, dt, f.params, intent, static_cast<int>(f.e));
    }
    const float speed = std::sqrt(f.world.velocity().vx[f.e] * f.world.velocity().vx[f.e] +
                                  f.world.velocity().vz[f.e] * f.world.velocity().vz[f.e]);
    REQUIRE(speed <= f.params.jogSpeed + 1e-3f);
}

TEST_CASE("stamina regenerates when the sprint stops") {
    Fixture f;
    f.world.stamina().value[f.e] = 30.0f;
    MoveIntent intent; // no movement → regeneration only
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 120; ++i) {
        character::stepLocomotion(f.world, dt, f.params, intent, static_cast<int>(f.e));
    }
    REQUIRE(f.world.stamina().value[f.e] > 30.0f);
    REQUIRE(f.world.stamina().value[f.e] <= f.params.staminaMax);
}

TEST_CASE("facing follows movement with limited turn rate (inertia)") {
    Fixture f;
    auto& t = f.world.transform();
    t.yaw[f.e] = 0.0f; // facing +X

    MoveIntent intent;
    intent.move = {0.0f, 1.0f}; // want to face +Z (90 degrees away)
    const float dt = 1.0f / 60.0f;

    character::stepLocomotion(f.world, dt, f.params, intent, static_cast<int>(f.e));
    const float firstStep = std::abs(math::angleDelta(0.0f, t.yaw[f.e]));
    REQUIRE(firstStep > 0.0f);
    REQUIRE(firstStep <= f.params.turnRateIdle * dt + 1e-5f); // never snaps

    for (int i = 0; i < 300; ++i) {
        character::stepLocomotion(f.world, dt, f.params, intent, static_cast<int>(f.e));
    }
    REQUIRE(std::abs(math::angleDelta(t.yaw[f.e], math::kPi * 0.5f)) < 0.15f);
}

TEST_CASE("the animation state matches the current speed") {
    Fixture f;
    REQUIRE(chooseAnimState(f.world, f.e, false) == ecs::AnimState::Idle);

    auto& v = f.world.velocity();
    v.vx[f.e] = 0.8f;
    REQUIRE(chooseAnimState(f.world, f.e, false) == ecs::AnimState::Walk);

    v.vx[f.e] = 2.5f;
    REQUIRE(chooseAnimState(f.world, f.e, false) == ecs::AnimState::Jog);

    v.vx[f.e] = 6.5f;
    REQUIRE(chooseAnimState(f.world, f.e, true) == ecs::AnimState::Sprint);

    v.vx[f.e] = 5.0f;
    REQUIRE(chooseAnimState(f.world, f.e, false) == ecs::AnimState::Sprint);
}

TEST_CASE("overlapping capsules are pushed apart without launching") {
    Fixture a;
    Fixture b;
    auto& ta = a.world.transform();
    auto& tb = b.world.transform();
    // the fixture worlds are separate; merge b's entity into a's world instead
    const ecs::Entity e2 = a.world.create();
    a.world.body().kind[e2] = ecs::BodyKind::Capsule;
    a.world.body().radius[e2] = a.params.capsuleRadius;
    ta.px[a.e] = 0.0f;
    ta.pz[a.e] = 0.0f;
    ta.px[e2] = 0.1f; // heavily overlapping
    ta.pz[e2] = 0.0f;

    MoveIntent idle;
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 120; ++i) {
        character::stepLocomotion(a.world, dt, a.params, idle, static_cast<int>(a.e));
    }

    const float dx = ta.px[e2] - ta.px[a.e];
    const float dz = ta.pz[e2] - ta.pz[a.e];
    const float dist = std::sqrt(dx * dx + dz * dz);
    REQUIRE(dist > 0.1f); // they separated
    // and nobody was flung across the street
    REQUIRE(std::abs(ta.px[a.e]) < 1.0f);
    REQUIRE(std::abs(ta.px[e2]) < 2.0f);
    (void)tb;
    (void)b;
}

TEST_CASE("a controlled player's position integrates over time") {
    Fixture f;
    MoveIntent intent;
    intent.move = {1.0f, 0.0f};
    const float dt = 1.0f / 60.0f;
    const float x0 = f.world.transform().px[f.e];
    for (int i = 0; i < 120; ++i) {
        character::stepLocomotion(f.world, dt, f.params, intent, static_cast<int>(f.e));
    }
    REQUIRE(f.world.transform().px[f.e] > x0 + 1.0f);
    REQUIRE(f.world.transform().py[f.e] == Approx(0.0f));
}
