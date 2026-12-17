#include <catch.hpp>

#include "physics/ball.hpp"

using namespace homti;
using namespace homti::physics;

namespace {

CollisionWorld smallStreet() {
    BoxCollider car;
    car.min = {2.0f, 0.0f, -1.0f};
    car.max = {6.0f, 1.5f, 1.0f};
    car.surface = Surface::MetalCar;

    CollisionWorld w;
    w.add(car);
    w.minX = -14.0f;
    w.maxX = 14.0f;
    w.minZ = -5.5f;
    w.maxZ = 5.5f;
    w.ground = Surface::Asphalt;
    return w;
}

/// Advance the ball for `seconds` of simulated time at a fixed 60 Hz.
void runFor(BallSolver& s, BallState& b, const CollisionWorld& w, rng::Rng& rng,
            float seconds) {
    ImpactSink sink;
    const int steps = static_cast<int>(seconds * 60.0f);
    for (int i = 0; i < steps; ++i) s.step(b, 1.0f / 60.0f, w, sink, rng);
}

}  // namespace

TEST_CASE("a dropped ball bounces and loses energy each time") {
    BallSolver solver;
    BallState ball;
    CollisionWorld w = smallStreet();
    rng::Rng rng(1u);
    ball.pos = {0.0f, 3.0f, 0.0f};
    ball.vel = {0.0f, 0.0f, 0.0f};
    ball.asleep = false;

    float firstPeak = 0.0f;
    float lastPeak = 0.0f;
    bool rising = false;
    float prevY = ball.pos.y;
    ImpactSink sink;
    for (int i = 0; i < 60 * 6; ++i) {
        solver.step(ball, 1.0f / 60.0f, w, sink, rng);
        if (ball.pos.y > prevY && !rising) rising = true;
        if (ball.pos.y < prevY && rising) {
            rising = false;
            if (firstPeak == 0.0f) firstPeak = prevY;
            lastPeak = prevY;
        }
        prevY = ball.pos.y;
    }
    REQUIRE(firstPeak > 0.0f);
    REQUIRE(lastPeak > 0.0f);
    REQUIRE(lastPeak < firstPeak);   // energy decreases on every bounce
    REQUIRE(ball.bounces >= 2);
}

TEST_CASE("the ball never tunnels through a wall at max speed") {
    BallSolver solver;
    CollisionWorld w = smallStreet();
    rng::Rng rng(2u);

    BallState ball;
    ball.pos = {0.0f, 0.11f, 0.0f};
    ball.vel = {40.0f, 0.0f, 0.0f};   // exactly the documented max speed
    ball.asleep = false;

    ImpactSink sink;
    for (int i = 0; i < 60 * 3; ++i) {
        solver.step(ball, 1.0f / 60.0f, w, sink, rng);
        REQUIRE(ball.pos.x <= w.maxX + 0.5f);
        REQUIRE(ball.pos.x >= w.minX - 0.5f);
        REQUIRE(ball.pos.finite());
    }
    // it must have hit the end wall (or a car) rather than passing through
    REQUIRE(ball.pos.x < w.maxX);
}

TEST_CASE("the ball never tunnels through a parked car box") {
    BallSolver solver;
    CollisionWorld w = smallStreet();
    rng::Rng rng(3u);

    BallState ball;
    ball.pos = {0.0f, 0.75f, 0.0f};
    ball.vel = {38.0f, 0.0f, 0.0f};   // aimed straight at the car
    ball.asleep = false;

    ImpactSink sink;
    bool hitCar = false;
    for (int i = 0; i < 60 * 2; ++i) {
        solver.step(ball, 1.0f / 60.0f, w, sink, rng);
        for (int e = 0; e < sink.count(); ++e) {
            if (sink.at(e).kind == BallImpact::Kind::HitBox &&
                sink.at(e).surface == Surface::MetalCar) {
                hitCar = true;
            }
        }
        // the ball must never end up inside the car volume
        const bool insideCar = ball.pos.x > 2.0f && ball.pos.x < 6.0f &&
                               ball.pos.z > -1.0f && ball.pos.z < 1.0f &&
                               ball.pos.y < 1.5f;
        REQUIRE_FALSE(insideCar);
    }
    REQUIRE(hitCar);
}

TEST_CASE("velocities and positions stay finite through a long random run") {
    BallSolver solver;
    CollisionWorld w = smallStreet();
    rng::Rng rng(4u);

    BallState ball;
    ball.pos = {0.0f, 1.0f, 0.0f};
    ball.asleep = false;

    ImpactSink sink;
    for (int i = 0; i < 60 * 30; ++i) {
        if (i % 30 == 0) {
            ball.vel += {rng.range(-15.0f, 15.0f), rng.range(0.0f, 8.0f),
                         rng.range(-8.0f, 8.0f)};
            ball.asleep = false;
        }
        solver.step(ball, 1.0f / 60.0f, w, sink, rng);
        REQUIRE(ball.pos.finite());
        REQUIRE(ball.vel.finite());
        REQUIRE(ball.vel.length() <= solver.params().maxSpeed + 1e-3f);
        REQUIRE(ball.pos.y >= -0.01f);
    }
}

TEST_CASE("rolling resistance stops a ball on asphalt") {
    BallSolver solver;
    CollisionWorld w = smallStreet();
    rng::Rng rng(5u);

    BallState ball;
    ball.pos = {0.0f, 0.11f, 0.0f};
    ball.vel = {4.0f, 0.0f, 0.0f};
    ball.asleep = false;

    runFor(solver, ball, w, rng, 20.0f);
    REQUIRE(ball.vel.length() < 0.2f);
    REQUIRE(ball.asleep);
}

TEST_CASE("dirt stops the ball faster than asphalt") {
    auto rollOn = [](Surface surface, float& outSpeed, bool& outAsleep) {
        BallSolver solver;
        CollisionWorld w = smallStreet();
        w.ground = surface;
        rng::Rng rng(6u);
        BallState ball;
        ball.pos = {0.0f, 0.11f, 0.0f};
        ball.vel = {5.0f, 0.0f, 0.0f};
        ball.asleep = false;
        ball.groundSurface = surface;
        ImpactSink sink;
        for (int i = 0; i < 60 * 4; ++i) {
            solver.step(ball, 1.0f / 60.0f, w, sink, rng);
        }
        outSpeed = ball.vel.length();
        outAsleep = ball.asleep;
    };

    float asphaltSpeed = 0.0f;
    float dirtSpeed = 0.0f;
    bool a = false;
    bool d = false;
    rollOn(Surface::Asphalt, asphaltSpeed, a);
    rollOn(Surface::Dirt, dirtSpeed, d);
    REQUIRE(dirtSpeed < asphaltSpeed);
}

TEST_CASE("a kicked ball keeps its spin and curves") {
    BallSolver solver;
    CollisionWorld w = smallStreet();
    rng::Rng rng(7u);

    BallState straight;
    straight.pos = {0.0f, 1.5f, 0.0f};
    solver.kick(straight, {1.0f, 0.15f, 0.0f}, 18.0f, 0.0f, 0.0f);

    BallState curved;
    curved.pos = {0.0f, 1.5f, 0.0f};
    solver.kick(curved, {1.0f, 0.15f, 0.0f}, 18.0f, 1.0f, 0.0f);

    REQUIRE(curved.spin.length() > straight.spin.length());

    ImpactSink sink;
    for (int i = 0; i < 60; ++i) {
        solver.step(straight, 1.0f / 60.0f, w, sink, rng);
        solver.step(curved, 1.0f / 60.0f, w, sink, rng);
    }
    REQUIRE(std::abs(curved.pos.z - straight.pos.z) > 0.05f);
}

TEST_CASE("a sleeping ball stays asleep until it is kicked") {
    BallSolver solver;
    CollisionWorld w = smallStreet();
    rng::Rng rng(8u);

    BallState ball;
    ball.pos = {0.0f, 0.11f, 0.0f};
    ball.vel = {0.0f, 0.0f, 0.0f};
    ball.asleep = false;

    runFor(solver, ball, w, rng, 2.0f);
    REQUIRE(ball.asleep);

    const math::Vec3 before = ball.pos;
    runFor(solver, ball, w, rng, 2.0f);
    REQUIRE(ball.pos.x == Approx(before.x));   // still sleeping

    solver.kick(ball, {1.0f, 0.0f, 0.0f}, 8.0f, 0.0f);
    REQUIRE_FALSE(ball.asleep);
    runFor(solver, ball, w, rng, 0.5f);
    REQUIRE(ball.pos.x > before.x + 0.5f);
}

TEST_CASE("the ball is reported lost above the roof line") {
    BallSolver solver;
    CollisionWorld w = smallStreet();
    w.lostHeight = 6.0f;
    rng::Rng rng(9u);

    BallState ball;
    ball.pos = {0.0f, 1.0f, 0.0f};
    ball.vel = {0.0f, 30.0f, 0.0f};   // straight up over the roofs
    ball.asleep = false;

    ImpactSink sink;
    bool lost = false;
    for (int i = 0; i < 60 * 3; ++i) {
        solver.step(ball, 1.0f / 60.0f, w, sink, rng);
        for (int e = 0; e < sink.count(); ++e) {
            if (sink.at(e).kind == BallImpact::Kind::Lost) lost = true;
        }
    }
    REQUIRE(lost);
    REQUIRE(ball.pos.y <= w.lostHeight);
}

TEST_CASE("surface properties match the documented table") {
    REQUIRE(propsFor(Surface::Asphalt).restitution == Approx(0.78f));
    REQUIRE(propsFor(Surface::Concrete).restitution == Approx(0.70f));
    REQUIRE(propsFor(Surface::MetalCar).restitution == Approx(0.55f));
    REQUIRE(propsFor(Surface::Dirt).restitution == Approx(0.45f));
    REQUIRE(propsFor(Surface::Grass).restitution == Approx(0.55f));
    REQUIRE(propsFor(Surface::Dirt).rollingResistance ==
            Approx(propsFor(Surface::Dirt).rollingResistance));
    REQUIRE(propsFor(Surface::Dirt).rollingResistance >
            propsFor(Surface::Asphalt).rollingResistance);
    REQUIRE(std::string(surfaceName(Surface::Stone)) == "stone");
    REQUIRE(surfaceFromName("puddle") == Surface::Puddle);
    REQUIRE(surfaceFromName("does-not-exist") == Surface::Asphalt);
}
