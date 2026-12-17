#include <catch.hpp>

#include "core/math.hpp"

using namespace homti::math;

TEST_CASE("scalar helpers clamp and lerp correctly") {
    REQUIRE(clampf(5.0f, 0.0f, 1.0f) == 1.0f);
    REQUIRE(clampf(-5.0f, 0.0f, 1.0f) == 0.0f);
    REQUIRE(clampf(0.5f, 0.0f, 1.0f) == 0.5f);
    REQUIRE(lerpf(0.0f, 10.0f, 0.25f) == Approx(2.5f));
    REQUIRE(signf(-3.0f) == -1.0f);
    REQUIRE(signf(0.0f) == 0.0f);
    REQUIRE(moveToward(0.0f, 10.0f, 3.0f) == Approx(3.0f));
    REQUIRE(moveToward(9.0f, 10.0f, 3.0f) == Approx(10.0f));
}

TEST_CASE("angleDelta wraps to [-pi, pi]") {
    REQUIRE(angleDelta(0.1f, -0.1f) == Approx(-0.2f));
    const float d = angleDelta(3.0f, -3.0f);  // crosses the wrap point
    REQUIRE(d > 0.0f);
    REQUIRE(d <= kPi);
    REQUIRE(angleDelta(0.0f, kPi * 0.5f) == Approx(kPi * 0.5f));
}

TEST_CASE("Vec2 normalised is unit length and safe at zero") {
    const Vec2 v{3.0f, 4.0f};
    REQUIRE(v.length() == Approx(5.0f));
    REQUIRE(v.normalized().length() == Approx(1.0f));
    const Vec2 zero = Vec2{0.0f, 0.0f}.normalized();
    REQUIRE(zero.x == 0.0f);
    REQUIRE(zero.y == 0.0f);
}

TEST_CASE("Vec3 cross follows the right-hand rule") {
    const Vec3 x{1, 0, 0};
    const Vec3 y{0, 1, 0};
    const Vec3 z = x.cross(y);
    REQUIRE(z.x == Approx(0.0f));
    REQUIRE(z.y == Approx(0.0f));
    REQUIRE(z.z == Approx(1.0f));
}

TEST_CASE("closest point on segment and distance") {
    const Vec2 a{0, 0};
    const Vec2 b{10, 0};
    const Vec2 p{4, 3};
    const Vec2 c = closestPointOnSegment(a, b, p);
    REQUIRE(c.x == Approx(4.0f));
    REQUIRE(c.y == Approx(0.0f));
    REQUIRE(distSqPointSegment(a, b, p) == Approx(9.0f));
    // beyond the segment end clamps to the endpoint
    const Vec2 q{20, 0};
    REQUIRE(closestPointOnSegment(a, b, q).x == Approx(10.0f));
}

TEST_CASE("rayAabb hits and misses predictably") {
    float t = 0.0f;
    REQUIRE(rayAabb({0, 0}, {1, 0}, {5, -1}, {6, 1}, 100.0f, t));
    REQUIRE(t == Approx(5.0f));
    REQUIRE_FALSE(rayAabb({0, 5}, {1, 0}, {5, -1}, {6, 1}, 100.0f, t));
    // pointing away
    REQUIRE_FALSE(rayAabb({0, 0}, {-1, 0}, {5, -1}, {6, 1}, 100.0f, t));
}

TEST_CASE("sanitize rejects NaN and Inf") {
    const float nan = std::nanf("");
    const float inf = std::numeric_limits<float>::infinity();
    REQUIRE_FALSE(isFinite(nan));
    REQUIRE_FALSE(isFinite(inf));
    REQUIRE(sanitize(nan) == 0.0f);
    REQUIRE(sanitize(inf) == 0.0f);
    REQUIRE(sanitize(1.5f) == 1.5f);
}

TEST_CASE("Mat4 lookAt places the target in front of the camera") {
    const Mat4 view = Mat4::lookAt({0, 0, -10}, {0, 0, 0}, {0, 1, 0});
    const Vec3 targetInView = view.transformPoint({0, 0, 0});
    // looking down +Z: the target sits on the -Z axis of view space
    REQUIRE(targetInView.z == Approx(-10.0f).margin(1e-4f));
    REQUIRE(targetInView.x == Approx(0.0f).margin(1e-4f));
    REQUIRE(targetInView.y == Approx(0.0f).margin(1e-4f));
}

TEST_CASE("Mat4 perspective maps the near plane to -1 and far to +1") {
    const Mat4 p = Mat4::perspective(degToRad(60.0f), 16.0f / 9.0f, 0.1f, 100.0f);
    auto project = [&](float z) {
        const float clipZ = p.m[10] * z + p.m[14];
        const float clipW = p.m[11] * z + p.m[15];
        return clipZ / clipW;
    };
    REQUIRE(project(-0.1f) == Approx(-1.0f).margin(1e-4f));
    REQUIRE(project(-100.0f) == Approx(1.0f).margin(1e-3f));
}
