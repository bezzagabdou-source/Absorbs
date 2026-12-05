#pragma once

#include "CoreMath.h"
#include <cmath>
#include <cstring>

namespace ElBahdja::Android
{

using Core::Vec3;

// Column-major 4x4 matrix (OpenGL ES convention: m[col*4 + row])
struct Mat4
{
    float m[16]{};

    static Mat4 Identity() noexcept
    {
        Mat4 r;
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }

    static Mat4 Translate(const Vec3& t) noexcept
    {
        Mat4 r = Identity();
        r.m[12] = t.x;
        r.m[13] = t.y;
        r.m[14] = t.z;
        return r;
    }

    static Mat4 Scale(const Vec3& s) noexcept
    {
        Mat4 r;
        r.m[0] = s.x;
        r.m[5] = s.y;
        r.m[10] = s.z;
        r.m[15] = 1.0f;
        return r;
    }

    static Mat4 RotateX(float rad) noexcept
    {
        Mat4 r = Identity();
        const float c = std::cos(rad), s = std::sin(rad);
        r.m[5] = c;  r.m[9]  = -s;
        r.m[6] = s;  r.m[10] =  c;
        return r;
    }

    static Mat4 RotateY(float rad) noexcept
    {
        Mat4 r = Identity();
        const float c = std::cos(rad), s = std::sin(rad);
        r.m[0] =  c; r.m[8]  = s;
        r.m[2] = -s; r.m[10] = c;
        return r;
    }

    static Mat4 RotateZ(float rad) noexcept
    {
        Mat4 r = Identity();
        const float c = std::cos(rad), s = std::sin(rad);
        r.m[0] = c; r.m[4] = -s;
        r.m[1] = s; r.m[5] =  c;
        return r;
    }

    // Matches ElBahdjaCore convention: yaw=0 faces -Z, +yaw turns clockwise right (+X),
    // +pitch pitches nose (-Z) up toward +Y, +leanRight tilts +Y right toward +X.
    static Mat4 TransformWorld(const Vec3& pos, float yawRad, float pitchRad = 0.0f, float leanRightRad = 0.0f,
                               const Vec3& scale = {1.0f, 1.0f, 1.0f}) noexcept
    {
        return Translate(pos) * RotateY(-yawRad) * RotateX(pitchRad) * RotateZ(-leanRightRad) * Scale(scale);
    }

    // Matches AssetForge builder local placement convention: RotateY(+yaw)
    static Mat4 TransformModel(const Vec3& pos, float rotYRad, const Vec3& scale = {1.0f, 1.0f, 1.0f}) noexcept
    {
        return Translate(pos) * RotateY(rotYRad) * Scale(scale);
    }

    static Mat4 Perspective(float fovYDeg, float aspect, float nearZ, float farZ) noexcept
    {
        Mat4 r;
        const float f = 1.0f / std::tan(Core::DegToRad(fovYDeg) * 0.5f);
        r.m[0] = f / std::max(aspect, 0.1f);
        r.m[5] = f;
        r.m[10] = (farZ + nearZ) / (nearZ - farZ);
        r.m[11] = -1.0f;
        r.m[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
        return r;
    }

    static Mat4 Ortho(float left, float right, float bottom, float top, float nearZ, float farZ) noexcept
    {
        Mat4 r = Identity();
        r.m[0] = 2.0f / (right - left);
        r.m[5] = 2.0f / (top - bottom);
        r.m[10] = -2.0f / (farZ - nearZ);
        r.m[12] = -(right + left) / (right - left);
        r.m[13] = -(top + bottom) / (top - bottom);
        r.m[14] = -(farZ + nearZ) / (farZ - nearZ);
        return r;
    }

    static Mat4 LookAt(const Vec3& eye, const Vec3& target, const Vec3& upHint = {0.0f, 1.0f, 0.0f}) noexcept
    {
        const Vec3 f = (target - eye).Normalized();
        const Vec3 s = f.Cross(upHint).Normalized();
        const Vec3 u = s.Cross(f);

        Mat4 r = Identity();
        r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;  r.m[12] = -s.Dot(eye);
        r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;  r.m[13] = -u.Dot(eye);
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] =  f.Dot(eye);
        return r;
    }

    Mat4 operator*(const Mat4& b) const noexcept
    {
        Mat4 r;
        for (int col = 0; col < 4; ++col)
        {
            for (int row = 0; row < 4; ++row)
            {
                r.m[col * 4 + row] =
                    m[0 * 4 + row] * b.m[col * 4 + 0] +
                    m[1 * 4 + row] * b.m[col * 4 + 1] +
                    m[2 * 4 + row] * b.m[col * 4 + 2] +
                    m[3 * 4 + row] * b.m[col * 4 + 3];
            }
        }
        return r;
    }

    Vec3 TransformPoint(const Vec3& p) const noexcept
    {
        return {
            m[0] * p.x + m[4] * p.y + m[8]  * p.z + m[12],
            m[1] * p.x + m[5] * p.y + m[9]  * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]
        };
    }

    Vec3 TransformDir(const Vec3& d) const noexcept
    {
        return {
            m[0] * d.x + m[4] * d.y + m[8]  * d.z,
            m[1] * d.x + m[5] * d.y + m[9]  * d.z,
            m[2] * d.x + m[6] * d.y + m[10] * d.z
        };
    }
};

} // namespace ElBahdja::Android
