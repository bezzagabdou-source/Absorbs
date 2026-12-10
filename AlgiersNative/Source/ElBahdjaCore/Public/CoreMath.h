#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

#ifndef ELBAHDJA_API
#  if defined(ELBAHDJA_WITH_UNREAL) && defined(ELBAHDJACORE_API)
#    define ELBAHDJA_API ELBAHDJACORE_API
#  else
#    define ELBAHDJA_API
#  endif
#endif

namespace ElBahdja::Core
{

constexpr float kPi      = 3.14159265358979323846f;
constexpr float kTwoPi   = 6.28318530717958647692f;
constexpr float kHalfPi  = 1.57079632679489661923f;
constexpr float kGravity = 9.80665f; // m/s^2

inline constexpr float DegToRad(float deg) noexcept { return deg * (kPi / 180.0f); }
inline constexpr float RadToDeg(float rad) noexcept { return rad * (180.0f / kPi); }

template <typename T>
inline constexpr T Clamp(T v, T lo, T hi) noexcept
{
    return v < lo ? lo : (v > hi ? hi : v);
}

inline constexpr float Lerp(float a, float b, float t) noexcept
{
    return a + (b - a) * t;
}

inline constexpr float Smoothstep(float edge0, float edge1, float x) noexcept
{
    const float denom = (edge1 - edge0);
    if (denom <= 1e-6f && denom >= -1e-6f) return x >= edge1 ? 1.0f : 0.0f;
    const float t = Clamp((x - edge0) / denom, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline float ExpDecay(float current, float target, float lambda, float dt) noexcept
{
    return target + (current - target) * std::exp(-lambda * std::max(dt, 0.0f));
}

struct Vec2
{
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}

    constexpr Vec2 operator+(const Vec2& o) const noexcept { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(const Vec2& o) const noexcept { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator*(float s) const noexcept { return {x * s, y * s}; }
    constexpr Vec2 operator/(float s) const noexcept { return {x / s, y / s}; }
    constexpr float Dot(const Vec2& o) const noexcept { return x * o.x + y * o.y; }
    float LengthSq() const noexcept { return x * x + y * y; }
    float Length() const noexcept { return std::sqrt(LengthSq()); }
    Vec2 Normalized() const noexcept
    {
        const float len = Length();
        return len > 1e-6f ? Vec2{x / len, y / len} : Vec2{0.0f, 0.0f};
    }
};

struct Vec3
{
    float x = 0.0f; // East (+X) in meters
    float y = 0.0f; // Up (+Y) in glTF/Core metric space (UE5 adapter maps Z=y*100)
    float z = 0.0f; // South (+Z) / North (-Z) right-handed Y-up

    constexpr Vec3() = default;
    constexpr Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

    constexpr Vec3 operator+(const Vec3& o) const noexcept { return {x + o.x, y + o.y, z + o.z}; }
    constexpr Vec3 operator-(const Vec3& o) const noexcept { return {x - o.x, y - o.y, z - o.z}; }
    constexpr Vec3 operator-() const noexcept { return {-x, -y, -z}; }
    constexpr Vec3 operator*(float s) const noexcept { return {x * s, y * s, z * s}; }
    constexpr Vec3 operator/(float s) const noexcept { return {x / s, y / s, z / s}; }
    Vec3& operator+=(const Vec3& o) noexcept { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) noexcept { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(float s) noexcept { x *= s; y *= s; z *= s; return *this; }

    constexpr float Dot(const Vec3& o) const noexcept { return x * o.x + y * o.y + z * o.z; }
    constexpr Vec3 Cross(const Vec3& o) const noexcept
    {
        return {
            y * o.z - z * o.y,
            z * o.x - x * o.z,
            x * o.y - y * o.x
        };
    }
    float LengthSq() const noexcept { return x * x + y * y + z * z; }
    float Length() const noexcept { return std::sqrt(LengthSq()); }
    Vec3 Normalized() const noexcept
    {
        const float len = Length();
        return len > 1e-6f ? Vec3{x / len, y / len, z / len} : Vec3{0.0f, 1.0f, 0.0f};
    }
    static Vec3 Lerp(const Vec3& a, const Vec3& b, float t) noexcept
    {
        return {Core::Lerp(a.x, b.x, t), Core::Lerp(a.y, b.y, t), Core::Lerp(a.z, b.z, t)};
    }
};

inline constexpr Vec3 operator*(float s, const Vec3& v) noexcept { return v * s; }

struct ColorRGBA
{
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;

    static constexpr ColorRGBA FromSRGB8(uint8_t r8, uint8_t g8, uint8_t b8, uint8_t a8 = 255) noexcept
    {
        return {r8 / 255.0f, g8 / 255.0f, b8 / 255.0f, a8 / 255.0f};
    }
};

struct AABB
{
    Vec3 min;
    Vec3 max;

    bool ContainsXZ(float x, float z, float radius = 0.0f) const noexcept
    {
        return x >= (min.x - radius) && x <= (max.x + radius) &&
               z >= (min.z - radius) && z <= (max.z + radius);
    }

    bool IntersectsSphere(const Vec3& center, float radius) const noexcept
    {
        const float cx = Clamp(center.x, min.x, max.x);
        const float cy = Clamp(center.y, min.y, max.y);
        const float cz = Clamp(center.z, min.z, max.z);
        const float dx = center.x - cx;
        const float dy = center.y - cy;
        const float dz = center.z - cz;
        return (dx * dx + dy * dy + dz * dz) <= radius * radius;
    }

    // Returns minimum horizontal push-out vector (X, 0, Z) to separate circle from AABB
    Vec3 ResolveCircleXZ(const Vec3& center, float radius, bool& hit) const noexcept
    {
        const float cx = Clamp(center.x, min.x, max.x);
        const float cz = Clamp(center.z, min.z, max.z);
        const float dx = center.x - cx;
        const float dz = center.z - cz;
        const float d2 = dx * dx + dz * dz;
        if (d2 >= radius * radius)
        {
            hit = false;
            return {0.0f, 0.0f, 0.0f};
        }
        hit = true;
        if (d2 > 1e-8f)
        {
            const float d = std::sqrt(d2);
            const float push = radius - d;
            return {(dx / d) * push, 0.0f, (dz / d) * push};
        }
        // Center is inside box: push out along shallowest axis
        const float penLeft  = std::abs(center.x - min.x) + radius;
        const float penRight = std::abs(max.x - center.x) + radius;
        const float penBack  = std::abs(center.z - min.z) + radius;
        const float penFront = std::abs(max.z - center.z) + radius;
        const float best = std::min({penLeft, penRight, penBack, penFront});
        if (best == penLeft)  return {-penLeft, 0.0f, 0.0f};
        if (best == penRight) return { penRight, 0.0f, 0.0f};
        if (best == penBack)  return {0.0f, 0.0f, -penBack};
        return {0.0f, 0.0f, penFront};
    }
};

// Time of impact for a moving circle against an XZ-plane AABB.
struct SweepHitXZ
{
    float fraction = 1.0f;
    Vec3 normal{};
    bool hit = false;
};

inline SweepHitXZ SweepCircleAabbXZ(const Vec3& start, const Vec3& displacement,
                                    float radius, const AABB& box) noexcept
{
    SweepHitXZ result{};
    if (!std::isfinite(start.x) || !std::isfinite(start.z) ||
        !std::isfinite(displacement.x) || !std::isfinite(displacement.z) ||
        !std::isfinite(radius) || radius <= 0.0f ||
        box.min.x > box.max.x || box.min.z > box.max.z)
        return result;

    const float dx = displacement.x;
    const float dz = displacement.z;
    const float moveSq = dx * dx + dz * dz;
    if (moveSq <= 1.0e-12f) return result;

    bool overlapsAtStart = false;
    const Vec3 push = box.ResolveCircleXZ(start, radius, overlapsAtStart);
    if (overlapsAtStart)
    {
        const float pushSq = push.x * push.x + push.z * push.z;
        if (pushSq > 1.0e-12f)
        {
            const Vec3 normal{push.x / std::sqrt(pushSq), 0.0f, push.z / std::sqrt(pushSq)};
            if (dx * normal.x + dz * normal.z < -1.0e-6f)
                return {0.0f, normal, true};
        }
    }

    float best = 2.0f;
    Vec3 bestNormal{};
    auto consider = [&](float t, float nx, float nz) noexcept
    {
        if (t < 0.0f || t > 1.0f || t >= best) return;
        if (dx * nx + dz * nz >= -1.0e-6f) return;
        best = t;
        bestNormal = {nx, 0.0f, nz};
    };

    // Face contacts of the rounded rectangle.
    if (dx > 1.0e-8f)
    {
        const float t = (box.min.x - radius - start.x) / dx;
        const float z = start.z + dz * t;
        if (z >= box.min.z && z <= box.max.z) consider(t, -1.0f, 0.0f);
    }
    if (dx < -1.0e-8f)
    {
        const float t = (box.max.x + radius - start.x) / dx;
        const float z = start.z + dz * t;
        if (z >= box.min.z && z <= box.max.z) consider(t, 1.0f, 0.0f);
    }
    if (dz > 1.0e-8f)
    {
        const float t = (box.min.z - radius - start.z) / dz;
        const float x = start.x + dx * t;
        if (x >= box.min.x && x <= box.max.x) consider(t, 0.0f, -1.0f);
    }
    if (dz < -1.0e-8f)
    {
        const float t = (box.max.z + radius - start.z) / dz;
        const float x = start.x + dx * t;
        if (x >= box.min.x && x <= box.max.x) consider(t, 0.0f, 1.0f);
    }

    // Rounded corners: solve the ray/circle quadratic and keep only the correct quadrant.
    for (int sx = -1; sx <= 1; sx += 2)
    {
        const float cx = sx < 0 ? box.min.x : box.max.x;
        for (int sz = -1; sz <= 1; sz += 2)
        {
            const float cz = sz < 0 ? box.min.z : box.max.z;
            const float mx = start.x - cx;
            const float mz = start.z - cz;
            const float b = 2.0f * (mx * dx + mz * dz);
            const float c = mx * mx + mz * mz - radius * radius;
            const float disc = b * b - 4.0f * moveSq * c;
            if (disc < 0.0f) continue;
            const float t = (-b - std::sqrt(disc)) / (2.0f * moveSq);
            if (t < 0.0f || t > 1.0f || t >= best) continue;
            const float hx = start.x + dx * t;
            const float hz = start.z + dz * t;
            if ((sx < 0 && hx > box.min.x + 1.0e-5f) || (sx > 0 && hx < box.max.x - 1.0e-5f) ||
                (sz < 0 && hz > box.min.z + 1.0e-5f) || (sz > 0 && hz < box.max.z - 1.0e-5f))
                continue;
            const float nx = hx - cx;
            const float nz = hz - cz;
            const float nLen = std::hypot(nx, nz);
            if (nLen > 1.0e-6f) consider(t, nx / nLen, nz / nLen);
        }
    }

    if (best <= 1.0f)
        return {best, bestNormal, true};
    return result;
}

// Deterministic PCG32 PRNG for reproducible procedural city layout & particles
class DeterministicRng
{
public:
    explicit constexpr DeterministicRng(uint64_t seed = 0x1619820705ULL, uint64_t seq = 16ULL) noexcept
        : state_(seed), inc_((seq << 1u) | 1u)
    {
        NextU32();
    }

    constexpr uint32_t NextU32() noexcept
    {
        const uint64_t oldstate = state_;
        state_ = oldstate * 6364136223846793005ULL + inc_;
        const uint32_t xorshifted = static_cast<uint32_t>(((oldstate >> 18u) ^ oldstate) >> 27u);
        const uint32_t rot = static_cast<uint32_t>(oldstate >> 59u);
        return (xorshifted >> rot) | (xorshifted << ((~rot + 1u) & 31u));
    }

    float NextFloat01() noexcept
    {
        return static_cast<float>(NextU32() >> 8) * (1.0f / 16777216.0f);
    }

    float Range(float lo, float hi) noexcept
    {
        return lo + (hi - lo) * NextFloat01();
    }

    int RangeInt(int lo, int hiInclusive) noexcept
    {
        if (hiInclusive <= lo) return lo;
        const uint32_t span = static_cast<uint32_t>(hiInclusive - lo + 1);
        return lo + static_cast<int>(NextU32() % span);
    }

private:
    uint64_t state_;
    uint64_t inc_;
};

// Smooth 3D value noise & finite-difference curl noise for realistic 3D cigarette smoke
inline float Hash3(int ix, int iy, int iz) noexcept
{
    uint32_t h = static_cast<uint32_t>(ix) * 374761393u +
                 static_cast<uint32_t>(iy) * 668265263u +
                 static_cast<uint32_t>(iz) * 2147483647u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    h ^= (h >> 16u);
    return static_cast<float>(h & 0x00FFFFFFu) * (1.0f / 16777216.0f);
}

inline float ValueNoise3D(const Vec3& p) noexcept
{
    const int ix = static_cast<int>(std::floor(p.x));
    const int iy = static_cast<int>(std::floor(p.y));
    const int iz = static_cast<int>(std::floor(p.z));
    const float fx = p.x - static_cast<float>(ix);
    const float fy = p.y - static_cast<float>(iy);
    const float fz = p.z - static_cast<float>(iz);
    const float ux = fx * fx * (3.0f - 2.0f * fx);
    const float uy = fy * fy * (3.0f - 2.0f * fy);
    const float uz = fz * fz * (3.0f - 2.0f * fz);

    const float n000 = Hash3(ix, iy, iz);
    const float n100 = Hash3(ix + 1, iy, iz);
    const float n010 = Hash3(ix, iy + 1, iz);
    const float n110 = Hash3(ix + 1, iy + 1, iz);
    const float n001 = Hash3(ix, iy, iz + 1);
    const float n101 = Hash3(ix + 1, iy, iz + 1);
    const float n011 = Hash3(ix, iy + 1, iz + 1);
    const float n111 = Hash3(ix + 1, iy + 1, iz + 1);

    const float nx00 = Lerp(n000, n100, ux);
    const float nx10 = Lerp(n010, n110, ux);
    const float nx01 = Lerp(n001, n101, ux);
    const float nx11 = Lerp(n011, n111, ux);
    const float nxy0 = Lerp(nx00, nx10, uy);
    const float nxy1 = Lerp(nx01, nx11, uy);
    return Lerp(nxy0, nxy1, uz) * 2.0f - 1.0f;
}

inline Vec3 CurlNoise3D(const Vec3& p) noexcept
{
    constexpr float e = 0.05f;
    const Vec3 o2{31.41f, 17.32f, 47.19f};
    const Vec3 o3{71.07f, 53.89f, 11.23f};

    auto psiX = [&](const Vec3& q) { return ValueNoise3D(q); };
    auto psiY = [&](const Vec3& q) { return ValueNoise3D(q + o2); };
    auto psiZ = [&](const Vec3& q) { return ValueNoise3D(q + o3); };

    const float dPz_dy = (psiZ({p.x, p.y + e, p.z}) - psiZ({p.x, p.y - e, p.z})) / (2.0f * e);
    const float dPy_dz = (psiY({p.x, p.y, p.z + e}) - psiY({p.x, p.y, p.z - e})) / (2.0f * e);
    const float dPx_dz = (psiX({p.x, p.y, p.z + e}) - psiX({p.x, p.y, p.z - e})) / (2.0f * e);
    const float dPz_dx = (psiZ({p.x + e, p.y, p.z}) - psiZ({p.x - e, p.y, p.z})) / (2.0f * e);
    const float dPy_dx = (psiY({p.x + e, p.y, p.z}) - psiY({p.x - e, p.y, p.z})) / (2.0f * e);
    const float dPx_dy = (psiX({p.x, p.y + e, p.z}) - psiX({p.x, p.y - e, p.z})) / (2.0f * e);

    return {dPz_dy - dPy_dz, dPx_dz - dPz_dx, dPy_dx - dPx_dy};
}

// Local tangent-plane projection (WGS84 -> meters centered on Maqam Echahid 36.74583N, 3.06972E)
struct GeoCoord
{
    double latDeg = 36.74583;
    double lonDeg = 3.06972;
    double altM   = 118.0;
};

inline Vec3 ProjectAlgiersWGS84ToLocal(const GeoCoord& pt) noexcept
{
    constexpr double kOriginLat = 36.74583;
    constexpr double kOriginLon = 3.06972;
    constexpr double kOriginAlt = 118.0;
    constexpr double kMetersPerDegLat = 110970.0;
    constexpr double kMetersPerDegLon = 89225.0; // cos(36.74583 deg) * 111320
    const float east  = static_cast<float>((pt.lonDeg - kOriginLon) * kMetersPerDegLon);
    const float north = static_cast<float>((pt.latDeg - kOriginLat) * kMetersPerDegLat);
    const float up    = static_cast<float>(pt.altM - kOriginAlt);
    return {east, up, -north}; // -Z is North
}

} // namespace ElBahdja::Core
