#include "render/camera.hpp"

namespace homti::render {
namespace {

using math::Vec3;

Vec3 damp(const Vec3& current, const Vec3& target, float lambda, float dt) {
    const float t = 1.0f - std::exp(-lambda * dt);
    return current + (target - current) * t;
}

} // namespace

void Camera::snap(const Vec3& focus, const Vec3& forward) {
    const Vec3 f = forward.xz().lengthSq() > 1e-6f ? Vec3{forward.x, 0.0f, forward.z}.normalized()
                                                   : Vec3{0.0f, 0.0f, 1.0f};
    const Vec3 right = f.cross({0.0f, 1.0f, 0.0f}).normalized();
    target_ = focus + Vec3{0.0f, 1.1f, 0.0f};
    position_ = target_ - f * params_.followDistance + right * params_.lateralOffset;
    position_.y = params_.followHeight;
    desiredPos_ = position_;
    desiredTarget_ = target_;
    currentFov_ = params_.fovYDeg;
}

void Camera::update(const Vec3& focus,
                    const Vec3& velocity,
                    float dt,
                    const physics::CollisionWorld* occluders,
                    bool narrowStreet) {
    if (dt <= 0.0f)
        dt = 1.0f / 60.0f;

    // travel direction: fall back to the current camera facing when idle
    Vec3 forward{velocity.x, 0.0f, velocity.z};
    if (forward.lengthSq() < 0.04f) {
        const Vec3 toTarget = target_ - position_;
        forward = Vec3{toTarget.x, 0.0f, toTarget.z};
    }
    forward = forward.lengthSq() > 1e-6f ? Vec3{forward.x, 0.0f, forward.z}.normalized()
                                         : Vec3{0.0f, 0.0f, 1.0f};
    const Vec3 right = forward.cross({0.0f, 1.0f, 0.0f}).normalized();

    const Vec3 lookAhead = Vec3{velocity.x, 0.0f, velocity.z} * params_.lookAhead * 0.25f;
    desiredTarget_ = focus + Vec3{0.0f, 1.15f, 0.0f} + lookAhead;
    desiredPos_ = desiredTarget_ - forward * params_.followDistance + right * params_.lateralOffset;
    desiredPos_.y = params_.followHeight;

    position_ = damp(position_, desiredPos_, params_.positionDamping, dt);
    target_ = damp(target_, desiredTarget_, params_.targetDamping, dt);

    // narrow alley: tighter FOV and a closer camera (brief §R)
    const float wantFov = narrowStreet ? params_.narrowFovDeg : params_.fovYDeg;
    currentFov_ = currentFov_ + (wantFov - currentFov_) * (1.0f - std::exp(-4.0f * dt));
    if (narrowStreet) {
        position_ = damp(position_, target_ + (position_ - target_) * 0.82f, 4.0f, dt);
    }

    lastPush_ = 0.0f;
    resolveOcclusion(occluders);

    // never lose the ball: keep a minimum distance from the focus
    const Vec3 toFocus = target_ - position_;
    const float dist = toFocus.length();
    if (dist < params_.minDistance && dist > 1e-4f) {
        position_ = target_ - toFocus.normalized() * params_.minDistance;
    }
    if (position_.y < 0.6f)
        position_.y = 0.6f; // never sink into the asphalt
}

void Camera::resolveOcclusion(const physics::CollisionWorld* occluders) {
    if (occluders == nullptr)
        return;

    // Ray from the focus to the desired camera position; if scenery blocks it,
    // pull the camera in front of the hit.
    const Vec3 dir = position_ - target_;
    const float len = dir.length();
    if (len < 1e-4f)
        return;
    const Vec3 ndir = dir / len;

    float bestT = len;
    for (int i = 0; i < occluders->boxCount; ++i) {
        const physics::BoxCollider& b = occluders->boxes[i];
        if (!b.solid)
            continue;
        // slab test in 3D
        float tmin = 0.0f;
        float tmax = bestT;
        bool hit = true;
        const float o[3] = {target_.x, target_.y, target_.z};
        const float d[3] = {ndir.x, ndir.y, ndir.z};
        const float lo[3] = {b.min.x, b.min.y, b.min.z};
        const float hi[3] = {b.max.x, b.max.y, b.max.z};
        for (int a = 0; a < 3 && hit; ++a) {
            if (math::absv(d[a]) < 1e-8f) {
                if (o[a] < lo[a] || o[a] > hi[a])
                    hit = false;
                continue;
            }
            const float inv = 1.0f / d[a];
            float t1 = (lo[a] - o[a]) * inv;
            float t2 = (hi[a] - o[a]) * inv;
            if (t1 > t2) {
                const float tmp = t1;
                t1 = t2;
                t2 = tmp;
            }
            tmin = math::maxf(tmin, t1);
            tmax = math::minf(tmax, t2);
            if (tmin > tmax)
                hit = false;
        }
        if (hit && tmin > 0.35f && tmin < bestT)
            bestT = tmin;
    }

    if (bestT < len - 1e-3f) {
        lastPush_ = len - bestT;
        position_ = target_ + ndir * math::maxf(bestT, params_.minDistance);
    }
}

math::Mat4 Camera::view() const {
    return math::Mat4::lookAt(position_, target_, {0.0f, 1.0f, 0.0f});
}

math::Mat4 Camera::projection(float aspect) const {
    return math::Mat4::perspective(
        math::degToRad(currentFov_), aspect, params_.zNear, params_.zFar);
}

} // namespace homti::render
