// Homti Engine — camera.
// Default "Street Broadcast": low angle behind and beside the action, smooth
// damping, look-ahead along the ball direction, occlusion push-in so the camera
// never clips through walls or parked cars (brief §R).
#pragma once

#include "core/math.hpp"
#include "physics/ball.hpp"

namespace homti::render {

struct CameraParams {
    float fovYDeg = 60.0f;
    float zNear = 0.08f;
    float zFar = 220.0f;

    float followDistance = 9.5f; // metres behind the focus
    float followHeight = 3.6f;   // metres above the ground
    float lateralOffset = 2.4f;  // metres to the side (behind-and-beside)
    float minDistance = 2.5f;    // never closer than this to the focus

    float lookAhead = 1.4f;       // lead the focus by its velocity
    float positionDamping = 6.0f; // 1/s exponential smoothing
    float targetDamping = 9.0f;

    /// Narrow streets pull the camera in and widen slightly (brief §R).
    float narrowFovDeg = 66.0f;
};

class Camera {
public:
    Camera() = default;

    void setParams(const CameraParams& p) { params_ = p; }
    const CameraParams& params() const { return params_; }

    /// Hard-set (match start, replay cut) — no smoothing.
    void snap(const math::Vec3& focus, const math::Vec3& forward);

    /// Smoothly follow `focus` with look-ahead; `occluders` is the static
    /// collision world used to push the camera out of geometry.
    void update(const math::Vec3& focus,
                const math::Vec3& velocity,
                float dt,
                const physics::CollisionWorld* occluders,
                bool narrowStreet);

    const math::Vec3& position() const { return position_; }
    const math::Vec3& target() const { return target_; }
    float fovYDeg() const { return currentFov_; }

    math::Mat4 view() const;
    math::Mat4 projection(float aspect) const;

    /// Debug: how far the camera was pushed in by occlusion this frame.
    float lastOcclusionPush() const { return lastPush_; }

private:
    void resolveOcclusion(const physics::CollisionWorld* occluders);

    CameraParams params_{};
    math::Vec3 position_{0.0f, 4.0f, -10.0f};
    math::Vec3 target_{0.0f, 1.0f, 0.0f};
    math::Vec3 desiredPos_{0.0f, 4.0f, -10.0f};
    math::Vec3 desiredTarget_{0.0f, 1.0f, 0.0f};
    float currentFov_ = 60.0f;
    float lastPush_ = 0.0f;
};

} // namespace homti::render
