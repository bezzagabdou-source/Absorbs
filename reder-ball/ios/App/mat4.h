#pragma once
// REDER BALL — مصفوفات 4x4 بترتيب عمودي (مطابق لسلوك android.opengl.Matrix)
#include <cmath>
#include <cstring>

namespace rb {

inline void m4Identity(float* m) {
    std::memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.f;
}

// o = a * b  (column-major)
inline void m4Mul(float* o, const float* a, const float* b) {
    float r[16];
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row) {
            float s = 0.f;
            for (int k = 0; k < 4; ++k) s += a[k * 4 + row] * b[c * 4 + k];
            r[c * 4 + row] = s;
        }
    std::memcpy(o, r, 16 * sizeof(float));
}

// m = m * T
inline void m4Translate(float* m, float x, float y, float z) {
    float t[16]; m4Identity(t);
    t[12] = x; t[13] = y; t[14] = z;
    m4Mul(m, m, t);
}

// m = m * S
inline void m4Scale(float* m, float x, float y, float z) {
    float s[16]; m4Identity(s);
    s[0] = x; s[5] = y; s[10] = z;
    m4Mul(m, m, s);
}

// m = m * R (deg around axis)
inline void m4Rotate(float* m, float deg, float ax, float ay, float az) {
    float len = std::sqrt(ax * ax + ay * ay + az * az);
    if (len < 1e-6f) return;
    ax /= len; ay /= len; az /= len;
    float a = deg * 3.14159265358979f / 180.f;
    float c = std::cos(a), s = std::sin(a), ic = 1.f - c;
    float r[16];
    m4Identity(r);
    r[0] = ax * ax * ic + c;
    r[1] = ax * ay * ic + az * s;
    r[2] = ax * az * ic - ay * s;
    r[4] = ay * ax * ic - az * s;
    r[5] = ay * ay * ic + c;
    r[6] = ay * az * ic + ax * s;
    r[8] = az * ax * ic + ay * s;
    r[9] = az * ay * ic - ax * s;
    r[10] = az * az * ic + c;
    m4Mul(m, m, r);
}

inline void m4Perspective(float* m, float fovyDeg, float aspect, float zn, float zf) {
    std::memset(m, 0, 16 * sizeof(float));
    float f = 1.f / std::tan(fovyDeg * 3.14159265f / 360.f);
    m[0] = f / aspect;
    m[5] = f;
    m[10] = (zf + zn) / (zn - zf);
    m[11] = -1.f;
    m[14] = 2.f * zf * zn / (zn - zf);
}

inline void m4LookAt(float* m, float ex, float ey, float ez,
                     float cx, float cy, float cz) {
    float zx = ex - cx, zy = ey - cy, zz = ez - cz;
    float zl = std::sqrt(zx * zx + zy * zy + zz * zz);
    if (zl < 1e-6f) { zl = 1.f; }
    zx /= zl; zy /= zl; zz /= zl;
    // up = (0,1,0)
    float xx = 1.f * zz - 0.f * zy, xy = 0.f * zx - 0.f * zz, xz = 0.f * zy - 1.f * zx;
    // cross(up, z) = (1*zz - 0*zy, 0*zx - 0*zz, 0*zy - 1*zx)
    xx = zz; xy = 0.f; xz = -zx;
    float xl = std::sqrt(xx * xx + xy * xy + xz * xz);
    if (xl < 1e-6f) { xx = 1.f; xy = 0.f; xz = 0.f; xl = 1.f; }
    xx /= xl; xy /= xl; xz /= xl;
    float yx = zy * xz - zz * xy, yy = zz * xx - zx * xz, yz = zx * xy - zy * xx;
    m[0] = xx; m[1] = yx; m[2] = zx; m[3] = 0.f;
    m[4] = xy; m[5] = yy; m[6] = zy; m[7] = 0.f;
    m[8] = xz; m[9] = yz; m[10] = zz; m[11] = 0.f;
    m[12] = -(xx * ex + xy * ey + xz * ez);
    m[13] = -(yx * ex + yy * ey + yz * ez);
    m[14] = -(zx * ex + zy * ey + zz * ez);
    m[15] = 1.f;
}

} // namespace rb
