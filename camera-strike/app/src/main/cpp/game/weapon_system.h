// Camera Strike — weapon system: ammo, fire modes, RPM gating, spread
// bloom, recoil springs, ADS lerp and the animated view-model pose.

#pragma once

#include "core/game_types.h"
#include "game/weapons.h"

namespace cs {

class WeaponSystem {
public:
    struct Status {
        int ammo = 0;
        int magSize = 0;
        int reserve = 0;
        int weaponIndex = 0;
        bool reloading = false;
        float adsProgress = 0.f;
        float charge01 = 0.f;   // railgun charge
        float spin01 = 0.f;     // minigun spin-up
    };

    void init(int weaponCount);
    // Returns false when the index is out of range.
    bool equip(int index);

    void setTrigger(bool down);
    void setAds(bool down);
    void requestReload();

    // Advances timers and returns how many hitscan shots to simulate
    // this frame (0 = nothing; >1 = shotgun pellets).
    int update(float dt);

    const WeaponDef& current() const;
    Status status() const;

    // Dynamic crosshair cone (degrees): hip/ads blend + firing bloom.
    float spreadDeg() const;

    // Animated view-model pose. `swayYaw`/`swayPitch` are smoothed
    // angular velocities from the gyroscope (rad/s).
    WeaponPose pose(float timeSeconds, float swayYaw, float swayPitch) const;

private:
    bool canFire() const;
    void startReload();
    void consumeAmmo();

    const WeaponDef* table_ = nullptr;
    int count_ = 0;
    int index_ = 0;

    int ammo_ = 0;
    int reserve_ = 0;

    bool triggerDown_ = false;
    bool prevTrigger_ = false;
    bool adsDown_ = false;

    float cooldown_ = 0.f;          // seconds until the next shot
    float reloadLeft_ = 0.f;
    float reloadTotal_ = 0.f;
    bool reloading_ = false;

    int burstLeft_ = 0;             // rounds remaining in current burst
    float burstGap_ = 0.f;

    float charge_ = 0.f;            // seconds held (railgun)
    float spin_ = 0.f;              // 0..1 (minigun)

    float ads_ = 0.f;               // smoothed 0..1
    float bloom_ = 0.f;             // extra spread while firing (degrees)
    float recoilPitch_ = 0.f;       // view-model kick spring (radians)
    float recoilVel_ = 0.f;
    int shotParity_ = 0;            // alternates yaw kick left/right
};

}  // namespace cs
