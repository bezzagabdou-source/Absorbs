#include "game/weapon_system.h"

#include <algorithm>
#include <cmath>

namespace cs {

namespace {
constexpr float kAdsLerpSpeed = 9.f;      // 1/s
constexpr float kBloomDecay = 6.f;        // degrees/s toward base spread
constexpr float kBloomPerShot = 1.1f;
constexpr float kRecoilSpring = 140.f;    // stiffness
constexpr float kRecoilDamping = 12.f;
constexpr float kBreathHz = 0.35f;
constexpr float kBreathAmp = 0.006f;      // radians
}  // namespace

void WeaponSystem::init(int weaponCount) {
    table_ = weaponTable(&count_);
    if (weaponCount >= 0 && weaponCount < count_) {
        count_ = weaponCount;
    }
    index_ = 0;
    equip(0);
}

bool WeaponSystem::equip(int index) {
    if (index < 0 || index >= count_) {
        return false;
    }
    index_ = index;
    const WeaponDef& w = table_[index_];
    ammo_ = w.magSize < 0 ? 0 : w.magSize;
    reserve_ = w.reserveAmmo < 0 ? 0 : w.reserveAmmo;
    reloading_ = false;
    reloadLeft_ = 0.f;
    burstLeft_ = 0;
    charge_ = 0.f;
    spin_ = 0.f;
    cooldown_ = 0.25f;  // brief swap delay
    bloom_ = 0.f;
    ads_ = 0.f;
    return true;
}

const WeaponDef& WeaponSystem::current() const {
    return table_[index_];
}

void WeaponSystem::setTrigger(bool down) {
    triggerDown_ = down;
}

void WeaponSystem::setAds(bool down) {
    adsDown_ = down;
}

void WeaponSystem::requestReload() {
    if (!reloading_) {
        startReload();
    }
}

void WeaponSystem::startReload() {
    const WeaponDef& w = table_[index_];
    if (reloading_ || w.magSize < 0) {
        return;  // melee or already reloading
    }
    if (ammo_ >= w.magSize) {
        return;
    }
    if (reserve_ <= 0) {
        return;
    }
    reloading_ = true;
    reloadTotal_ = w.reloadTimeSec;
    reloadLeft_ = w.reloadTimeSec;
    charge_ = 0.f;
    spin_ = 0.f;
}

void WeaponSystem::consumeAmmo() {
    const WeaponDef& w = table_[index_];
    if (w.magSize < 0) {
        return;  // melee
    }
    if (ammo_ > 0) {
        --ammo_;
    }
}

bool WeaponSystem::canFire() const {
    return !reloading_ && cooldown_ <= 0.f && burstGap_ <= 0.f;
}

int WeaponSystem::update(float dt) {
    const WeaponDef& w = table_[index_];

    // --- timers -----------------------------------------------------------
    if (cooldown_ > 0.f) {
        cooldown_ -= dt;
    }
    if (burstGap_ > 0.f) {
        burstGap_ -= dt;
    }
    if (reloading_) {
        reloadLeft_ -= dt;
        if (reloadLeft_ <= 0.f) {
            const int need = w.magSize - ammo_;
            const int take = std::min(need, reserve_);
            ammo_ += take;
            reserve_ -= take;
            reloading_ = false;
        }
    }

    // --- ADS smoothing ----------------------------------------------------
    const float adsTarget = adsDown_ ? 1.f : 0.f;
    const float adsStep = kAdsLerpSpeed * dt;
    ads_ += std::clamp(adsTarget - ads_, -adsStep, adsStep);

    // --- spread bloom decay ----------------------------------------------
    bloom_ = std::max(0.f, bloom_ - kBloomDecay * dt);

    // --- view-model recoil spring ----------------------------------------
    recoilVel_ += (-kRecoilSpring * recoilPitch_ - kRecoilDamping * recoilVel_) * dt;
    recoilPitch_ += recoilVel_ * dt;

    // --- minigun spin-up --------------------------------------------------
    if (w.spinUpSec > 0.f) {
        if (triggerDown_ && !reloading_) {
            spin_ = std::min(1.f, spin_ + dt / w.spinUpSec);
        } else {
            spin_ = std::max(0.f, spin_ - dt / (w.spinUpSec * 0.7f));
        }
    }

    // --- trigger edge -----------------------------------------------------
    const bool pressed = triggerDown_ && !prevTrigger_;
    const bool released = !triggerDown_ && prevTrigger_;
    prevTrigger_ = triggerDown_;

    int shots = 0;

    // --- railgun charge ---------------------------------------------------
    if (w.chargeSec > 0.f) {
        if (triggerDown_ && !reloading_ && ammo_ > 0) {
            charge_ = std::min(w.chargeSec, charge_ + dt);
        }
        if (released) {
            if (charge_ >= w.chargeSec && canFire()) {
                shots = 1;
                consumeAmmo();
                cooldown_ = 60.f / static_cast<float>(w.rpm);
                charge_ = 0.f;
                bloom_ += kBloomPerShot * 0.5f;
                recoilVel_ += 9.f;  // heavy kick
                shotParity_ ^= 1;
            } else {
                charge_ = 0.f;  // aborted charge — wasted
            }
        }
        if (ammo_ <= 0 && !reloading_) {
            startReload();
        }
        return shots;
    }

    // --- melee / edge-triggered modes -------------------------------------
    if (w.mode == FireMode::kMelee) {
        if (pressed && canFire()) {
            shots = 1;
            cooldown_ = 60.f / static_cast<float>(w.rpm);
            recoilVel_ += 4.f;
            bloom_ += kBloomPerShot * 0.5f;
        }
        return shots;
    }

    if (w.mode == FireMode::kBurst) {
        // Pull starts a 3-round burst; rounds tick out on the RPM interval.
        if (pressed && burstLeft_ == 0 && canFire()) {
            burstLeft_ = 3;
        }
        if (burstLeft_ > 0 && cooldown_ <= 0.f && burstGap_ <= 0.f) {
            shots = 1;
            consumeAmmo();
            cooldown_ = 60.f / static_cast<float>(w.rpm);
            burstGap_ = 0.015f;  // tiny pause so engine sees distinct rounds
            --burstLeft_;
            if (burstLeft_ == 0) {
                cooldown_ = std::max(cooldown_, 0.16f);  // burst delay
            }
            bloom_ += kBloomPerShot;
            recoilVel_ += 5.5f;
            shotParity_ ^= 1;
        }
        if (ammo_ <= 0 && !reloading_) {
            startReload();
        }
        return shots;
    }

    if (w.mode == FireMode::kShotgun) {
        if (pressed && canFire()) {
            shots = w.pellets > 1 ? w.pellets : 1;
            consumeAmmo();
            cooldown_ = 60.f / static_cast<float>(w.rpm);
            bloom_ += kBloomPerShot * 2.f;
            recoilVel_ += 11.f;
            shotParity_ ^= 1;
        }
        if (ammo_ <= 0 && !reloading_) {
            startReload();
        }
        return shots;
    }

    // --- semi & auto ------------------------------------------------------
    bool wantShot = false;
    if (w.mode == FireMode::kAuto) {
        wantShot = triggerDown_;
        if (w.spinUpSec > 0.f) {
            wantShot = wantShot && spin_ >= 1.f;
        }
    } else {  // kSemi
        wantShot = pressed;
    }

    if (wantShot && canFire() && ammo_ > 0) {
        shots = 1;
        consumeAmmo();
        cooldown_ = 60.f / static_cast<float>(w.rpm);
        bloom_ += kBloomPerShot;
        recoilVel_ += 6.f;
        shotParity_ ^= 1;
    } else if (wantShot && ammo_ <= 0 && !reloading_) {
        startReload();
    }
    if (ammo_ <= 0 && !reloading_ && reserve_ > 0 && !triggerDown_) {
        startReload();  // auto-reload when empty
    }
    return shots;
}

WeaponSystem::Status WeaponSystem::status() const {
    Status s;
    s.ammo = ammo_;
    s.magSize = table_[index_].magSize;
    s.reserve = reserve_;
    s.weaponIndex = index_;
    s.reloading = reloading_;
    s.adsProgress = ads_;
    const WeaponDef& w = table_[index_];
    s.charge01 = w.chargeSec > 0.f ? charge_ / w.chargeSec : 0.f;
    s.spin01 = spin_;
    return s;
}

float WeaponSystem::spreadDeg() const {
    const WeaponDef& w = table_[index_];
    const float base = w.spreadDeg + (w.adsSpreadDeg - w.spreadDeg) * ads_;
    return base + bloom_;
}

WeaponPose WeaponSystem::pose(float timeSeconds, float swayYaw, float swayPitch) const {
    const WeaponDef& w = table_[index_];
    WeaponPose p;

    // Hip ↔ ADS lerp.
    for (int i = 0; i < 3; ++i) {
        p.pos[i] = w.hipPos[i] + (w.adsPos[i] - w.hipPos[i]) * ads_;
    }
    p.scale = w.scale;

    // Gyroscope sway: lag behind angular motion (clamped).
    const float swayYawC = std::clamp(-swayYaw * 0.06f, -0.09f, 0.09f);
    const float swayPitchC = std::clamp(-swayPitch * 0.06f, -0.07f, 0.07f);

    // Breathing idle (subtle figure motion).
    const float breath = std::sin(timeSeconds * kBreathHz * 6.2831853f);
    const float breath2 = std::cos(timeSeconds * kBreathHz * 4.1f);

    p.rotX = recoilPitch_ + swayPitchC + breath * kBreathAmp;
    p.rotY = swayYawC + breath2 * kBreathAmp * 0.7f;
    p.rotZ = swayYawC * 0.5f + breath * kBreathAmp * 0.5f;

    // Recoil also pushes the weapon backwards along Z.
    p.pos[2] += recoilPitch_ * 0.12f;

    // Reload dip: swing the weapon down and back over the reload window.
    if (reloading_ && reloadTotal_ > 0.f) {
        const float progress = 1.f - (reloadLeft_ / reloadTotal_);
        const float dip = std::sin(progress * 3.14159265f);
        p.rotX += dip * 0.7f;
        p.pos[1] -= dip * 0.05f;
        p.rotZ += dip * 0.35f;
    }
    return p;
}

}  // namespace cs
