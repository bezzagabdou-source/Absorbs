// Homti Engine — core math.
// Units: metres, radians, right-handed, +Y up, X = goal-to-goal, Z = street
// width (docs/DECISIONS.md D-013). float for simulation, double only for the
// frame clock. All functions are pure and allocation-free.
#pragma once

#include <cmath>
#include <cstdint>

namespace homti::math {

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 6.28318530717958647692f;

// ---------------------------------------------------------------------------
// scalar helpers
// ---------------------------------------------------------------------------
constexpr float minf(float a, float b) {
    return a < b ? a : b;
}
constexpr float maxf(float a, float b) {
    return a > b ? a : b;
}

constexpr float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

constexpr float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

constexpr float absv(float v) {
    return v < 0.0f ? -v : v;
}

constexpr float signf(float v) {
    return v < 0.0f ? -1.0f : (v > 0.0f ? 1.0f : 0.0f);
}

inline float sqrtf_(float v) {
    return std::sqrt(v);
}
inline float rsqrtf_(float v) {
    return 1.0f / std::sqrt(v);
}
inline float sinf_(float v) {
    return std::sin(v);
}
inline float cosf_(float v) {
    return std::cos(v);
}
inline float atan2f_(float y, float x) {
    return std::atan2(y, x);
}
inline float acosf_(float v) {
    return std::acos(clampf(v, -1.0f, 1.0f));
}

constexpr float smoothstepf(float e0, float e1, float x) {
    const float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

constexpr float squaref(float v) {
    return v * v;
}

inline bool isFinite(float v) {
    return std::isfinite(v);
}

/// Guard against NaN/Inf sneaking into the simulation. Returns 0 for non-finite.
inline float sanitize(float v) {
    return isFinite(v) ? v : 0.0f;
}

constexpr float degToRad(float d) {
    return d * (kPi / 180.0f);
}
constexpr float radToDeg(float r) {
    return r * (180.0f / kPi);
}

/// Shortest signed angular difference b - a, wrapped to [-pi, pi].
inline float angleDelta(float a, float b) {
    float d = std::fmod(b - a + kPi, kTwoPi);
    if (d < 0.0f)
        d += kTwoPi;
    return d - kPi;
}

/// Move `current` toward `target` by at most `maxDelta`.
inline float moveToward(float current, float target, float maxDelta) {
    const float d = target - current;
    if (absv(d) <= maxDelta)
        return target;
    return current + signf(d) * maxDelta;
}

// ---------------------------------------------------------------------------
// Vec2
// ---------------------------------------------------------------------------
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}

    constexpr Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator*(float s) const { return {x * s, y * s}; }
    constexpr Vec2 operator/(float s) const { return {x / s, y / s}; }
    constexpr Vec2 operator-() const { return {-x, -y}; }
    Vec2& operator+=(Vec2 o) {
        x += o.x;
        y += o.y;
        return *this;
    }
    Vec2& operator-=(Vec2 o) {
        x -= o.x;
        y -= o.y;
        return *this;
    }
    Vec2& operator*=(float s) {
        x *= s;
        y *= s;
        return *this;
    }
    constexpr bool operator==(const Vec2&) const = default;

    constexpr float dot(Vec2 o) const { return x * o.x + y * o.y; }
    constexpr float cross(Vec2 o) const { return x * o.y - y * o.x; }
    float length() const { return std::sqrt(x * x + y * y); }
    constexpr float lengthSq() const { return x * x + y * y; }

    Vec2 normalized() const {
        const float l2 = x * x + y * y;
        if (l2 < 1e-12f)
            return {0.0f, 0.0f};
        const float inv = 1.0f / std::sqrt(l2);
        return {x * inv, y * inv};
    }

    /// Rotate by `rad` radians.
    Vec2 rotated(float rad) const {
        const float c = cosf_(rad), s = sinf_(rad);
        return {x * c - y * s, x * s + y * c};
    }

    bool finite() const { return isFinite(x) && isFinite(y); }
};

inline constexpr Vec2 operator*(float s, Vec2 v) {
    return v * s;
}

inline constexpr Vec2 lerp(Vec2 a, Vec2 b, float t) {
    return {lerpf(a.x, b.x, t), lerpf(a.y, b.y, t)};
}

/// 2D perp (90° counter-clockwise).
inline constexpr Vec2 perp(Vec2 v) {
    return {-v.y, v.x};
}

// ---------------------------------------------------------------------------
// Vec3
// ---------------------------------------------------------------------------
struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr Vec3() = default;
    constexpr Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    constexpr Vec3(Vec2 flat, float y_) : x(flat.x), y(y_), z(flat.y) {}

    constexpr Vec3 operator+(Vec3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr Vec3 operator-(Vec3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    constexpr Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
    constexpr Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(Vec3 o) {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
    Vec3& operator-=(Vec3 o) {
        x -= o.x;
        y -= o.y;
        z -= o.z;
        return *this;
    }
    Vec3& operator*=(float s) {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }
    constexpr bool operator==(const Vec3&) const = default;

    constexpr float dot(Vec3 o) const { return x * o.x + y * o.y + z * o.z; }
    constexpr Vec3 cross(Vec3 o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }
    float length() const { return std::sqrt(x * x + y * y + z * z); }
    constexpr float lengthSq() const { return x * x + y * y + z * z; }

    Vec3 normalized() const {
        const float l2 = x * x + y * y + z * z;
        if (l2 < 1e-12f)
            return {0.0f, 0.0f, 0.0f};
        const float inv = 1.0f / std::sqrt(l2);
        return {x * inv, y * inv, z * inv};
    }

    constexpr Vec2 xz() const { return {x, z}; }
    bool finite() const { return isFinite(x) && isFinite(y) && isFinite(z); }
};

inline constexpr Vec3 operator*(float s, Vec3 v) {
    return v * s;
}

inline constexpr Vec3 lerp(Vec3 a, Vec3 b, float t) {
    return {lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t)};
}

inline Vec3 sanitize(Vec3 v) {
    return {sanitize(v.x), sanitize(v.y), sanitize(v.z)};
}

// ---------------------------------------------------------------------------
// geometry helpers
// ---------------------------------------------------------------------------
/// Closest point on segment ab to point p (2D).
inline Vec2 closestPointOnSegment(Vec2 a, Vec2 b, Vec2 p) {
    const Vec2 ab = b - a;
    const float denom = ab.lengthSq();
    if (denom < 1e-12f)
        return a;
    const float t = clampf((p - a).dot(ab) / denom, 0.0f, 1.0f);
    return a + ab * t;
}

/// Squared distance from point p to segment ab.
inline float distSqPointSegment(Vec2 a, Vec2 b, Vec2 p) {
    const Vec2 c = closestPointOnSegment(a, b, p);
    return (p - c).lengthSq();
}

/// Ray vs axis-aligned box (slab method). Returns true and sets t in [0, maxT].
inline bool rayAabb(Vec2 origin, Vec2 dir, Vec2 mn, Vec2 mx, float maxT, float& tOut) {
    float tmin = 0.0f;
    float tmax = maxT;
    const float o[2] = {origin.x, origin.y};
    const float d[2] = {dir.x, dir.y};
    const float lo[2] = {mn.x, mn.y};
    const float hi[2] = {mx.x, mx.y};
    for (int i = 0; i < 2; ++i) {
        if (absv(d[i]) < 1e-9f) {
            if (o[i] < lo[i] || o[i] > hi[i])
                return false;
            continue;
        }
        float inv = 1.0f / d[i];
        float t1 = (lo[i] - o[i]) * inv;
        float t2 = (hi[i] - o[i]) * inv;
        if (t1 > t2) {
            const float tmp = t1;
            t1 = t2;
            t2 = tmp;
        }
        tmin = maxf(tmin, t1);
        tmax = minf(tmax, t2);
        if (tmin > tmax)
            return false;
    }
    tOut = tmin;
    return true;
}

// ---------------------------------------------------------------------------
// Mat4 (column-major, render side only)
// ---------------------------------------------------------------------------
struct Mat4 {
    float m[16] = {
        1,
        0,
        0,
        0,
        0,
        1,
        0,
        0,
        0,
        0,
        1,
        0,
        0,
        0,
        0,
        1,
    };

    static Mat4 identity() { return {}; }

    static Mat4 translation(Vec3 t) {
        Mat4 r;
        r.m[12] = t.x;
        r.m[13] = t.y;
        r.m[14] = t.z;
        return r;
    }

    static Mat4 scale(Vec3 s) {
        Mat4 r;
        r.m[0] = s.x;
        r.m[5] = s.y;
        r.m[10] = s.z;
        return r;
    }

    static Mat4 rotationY(float rad) {
        Mat4 r;
        const float c = cosf_(rad), s = sinf_(rad);
        r.m[0] = c;
        r.m[2] = -s;
        r.m[8] = s;
        r.m[10] = c;
        return r;
    }

    static Mat4 perspective(float fovYRad, float aspect, float zNear, float zFar) {
        Mat4 r;
        const float f = 1.0f / std::tan(fovYRad * 0.5f);
        r.m[0] = f / aspect;
        r.m[5] = f;
        r.m[10] = (zFar + zNear) / (zNear - zFar);
        r.m[11] = -1.0f;
        r.m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
        r.m[15] = 0.0f;
        return r;
    }

    static Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up) {
        const Vec3 f = (target - eye).normalized();
        const Vec3 s = f.cross(up).normalized();
        const Vec3 u = s.cross(f);
        Mat4 r;
        r.m[0] = s.x;
        r.m[4] = s.y;
        r.m[8] = s.z;
        r.m[1] = u.x;
        r.m[5] = u.y;
        r.m[9] = u.z;
        r.m[2] = -f.x;
        r.m[6] = -f.y;
        r.m[10] = -f.z;
        r.m[12] = -s.dot(eye);
        r.m[13] = -u.dot(eye);
        r.m[14] = f.dot(eye);
        return r;
    }

    Mat4 operator*(const Mat4& o) const {
        Mat4 r;
        for (int c = 0; c < 4; ++c) {
            for (int row = 0; row < 4; ++row) {
                float acc = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    acc += m[k * 4 + row] * o.m[c * 4 + k];
                }
                r.m[c * 4 + row] = acc;
            }
        }
        return r;
    }

    Vec3 transformPoint(Vec3 p) const {
        return {
            m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
            m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14],
        };
    }

    Vec3 transformDir(Vec3 p) const {
        return {
            m[0] * p.x + m[4] * p.y + m[8] * p.z,
            m[1] * p.x + m[5] * p.y + m[9] * p.z,
            m[2] * p.x + m[6] * p.y + m[10] * p.z,
        };
    }
};

// ---------------------------------------------------------------------------
// color (linear-ish RGB, 0..1)
// ---------------------------------------------------------------------------
struct Color {
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 1.0f;
    constexpr Color() = default;
    constexpr Color(float r_, float g_, float b_, float a_ = 1.0f) : r(r_), g(g_), b(b_), a(a_) {}
};

inline Color lerp(Color a, Color b, float t) {
    return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)};
}

inline Color operator*(Color c, float s) {
    return {c.r * s, c.g * s, c.b * s, c.a};
}

inline Color operator+(Color a, Color b) {
    return {a.r + b.r, a.g + b.g, a.b + b.b, a.a};
}

} // namespace homti::math
