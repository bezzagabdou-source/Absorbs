// Shared gameplay value types (defined once, used by the weapon system,
// training range and renderer).

#pragma once

namespace cs {

// Animated view-model placement in camera space (meters / radians).
struct WeaponPose {
    float pos[3] = {0.13f, -0.14f, -0.34f};
    float rotX = 0.f;   // pitch (recoil + reload dip)
    float rotY = 0.f;   // yaw (sway)
    float rotZ = 0.f;   // roll (sway)
    float scale = 1.0f;
};

// One training dummy's transform for this frame.
struct TargetState {
    bool active = false;
    float x = 0.f;
    float y = 0.f;
    float z = -8.f;
    float scale = 1.f;
};

}  // namespace cs
