#pragma once
// REDER BALL — math core (C++17)
#include <cmath>
#include <algorithm>

namespace reder {

struct Vec3 {
    float x = 0.f, y = 0.f, z = 0.f;
    Vec3() = default;
    Vec3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }

    float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }
    float lenSq() const { return x * x + y * y + z * z; }
    float len() const { return std::sqrt(lenSq()); }
    Vec3 normalized() const {
        float l = len();
        return l > 1e-6f ? *this / l : Vec3{0, 0, 0};
    }
    Vec3 flat() const { return {x, 0.f, z}; }
    float flatLen() const { return std::sqrt(x * x + z * z); }
    float flatLenSq() const { return x * x + z * z; }
    static Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
        return a + (b - a) * t;
    }
};

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float moveToward(float cur, float target, float maxDelta) {
    float d = target - cur;
    if (std::fabs(d) <= maxDelta) return target;
    return cur + (d > 0.f ? maxDelta : -maxDelta);
}
// shortest-path angle interpolation (radians)
inline float turnToward(float cur, float target, float maxDelta) {
    float d = std::atan2(std::sin(target - cur), std::cos(target - cur));
    if (std::fabs(d) <= maxDelta) return target;
    return cur + (d > 0.f ? maxDelta : -maxDelta);
}
inline float rand01() { return (float)std::rand() / (float)RAND_MAX; }

} // namespace reder
