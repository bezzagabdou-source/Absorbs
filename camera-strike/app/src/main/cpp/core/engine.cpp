#include "core/engine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/log.h"

namespace cs {

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 2.f * kPi;

// Aim smoothing: how fast the view chases the sensor (1/s).
constexpr float kYawFollowRate = 16.f;
constexpr float kPitchFollowRate = 16.f;
// Angular-velocity EMA for view-model sway.
constexpr float kVelFollowRate = 10.f;

// Aim-recoil spring (pitch kick that settles back to zero).
constexpr float kRecoilStiffness = 90.f;
constexpr float kRecoilDamping = 9.f;
constexpr float kRecoilVelPerShot = 0.35f;   // impulse per normal shot
constexpr float kRecoilVelShotgun = 0.65f;
constexpr float kRecoilVelCap = 1.2f;
constexpr float kShakeKickPerShot = 0.8f;
constexpr float kShakeKickShotgun = 1.6f;
constexpr float kShakeKickCap = 2.5f;
constexpr float kShakeDecayRate = 6.f;

constexpr float kHipFovDeg = 58.f;
constexpr float kDefaultAdsFovDeg = 45.f;

// Screen-space FX decay (alpha units per second).
constexpr float kBeamDecay = 12.f;    // ~80 ms laser line
constexpr float kMuzzleDecay = 10.f;
constexpr float kHitDecay = 7.f;
constexpr float kKillDecay = 1.6f;
constexpr float kStreakDecay = 1.2f;

// Approximate muzzle offset in camera space (front of the view-model),
// used as the beam's visual origin.
constexpr float kMuzzleLocal[3] = {0.03f, 0.03f, -0.30f};

// HUD event bits (consumeHud[5]) — cleared after each read.
constexpr int kEventHit = 1;
constexpr int kEventKill = 4;

// HUD flags (consumeHud[9]).
constexpr int kFlagHasWeapon = 1;
constexpr int kFlagAds = 2;
constexpr int kFlagReloading = 4;
constexpr int kFlagScope = 8;

float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

}  // namespace

Engine::Engine(int width, int height)
    : width_(width > 0 ? width : 1), height_(height > 0 ? height : 1) {
    created_ = renderer_.init();
    if (created_) {
        weapons_.init(-1);
        range_.init(4);
        CS_LOGI("Engine created (%dx%d) renderer=OK weapons=12 targets=4",
                width_, height_);
    } else {
        // Headless fallback: gameplay still runs so the HUD stays alive.
        weapons_.init(-1);
        range_.init(4);
        CS_LOGE("Engine created WITHOUT renderer (Filament init failed)");
    }
}

Engine::~Engine() = default;

float Engine::wrapPi(float angle) {
    while (angle > kPi) angle -= kTwoPi;
    while (angle < -kPi) angle += kTwoPi;
    return angle;
}

float Engine::lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

// ---------------------------------------------------------------- inputs

void Engine::resize(int width, int height) {
    if (width <= 0 || height <= 0) {
        return;
    }
    width_ = width;
    height_ = height;
    renderer_.requestResize(width, height);
}

void Engine::surfaceCreated(ANativeWindow* window) {
    renderer_.submitWindow(window);
}

void Engine::surfaceChanged(ANativeWindow* window, int width, int height) {
    if (window) {
        renderer_.submitWindow(window);
    }
    resize(width, height);
}

void Engine::surfaceDestroyed() {
    renderer_.releaseWindow();
}

void Engine::setSensor(float azimuthRad, float pitchRad) {
    std::lock_guard<std::mutex> lock(aimMutex_);
    aim_.azimuth = azimuthRad;
    aim_.pitch = clampf(pitchRad, -1.4f, 1.4f);
    aim_.seq++;
    aim_.valid = true;
}

void Engine::setTrigger(bool down) {
    triggerDown_.store(down, std::memory_order_relaxed);
}

void Engine::setAds(bool down) {
    adsDown_.store(down, std::memory_order_relaxed);
}

void Engine::requestReload() {
    reloadRequest_.store(1, std::memory_order_relaxed);
}

void Engine::selectWeapon(int index) {
    pendingWeapon_.store(index, std::memory_order_relaxed);
}

void Engine::setAmbientLuma(float luma01) {
    renderer_.setAmbientLuma(luma01);
}

bool Engine::loadWeapon(int index, const std::uint8_t* data, std::uint32_t size) {
    if (!data || size == 0 || index < 0) {
        return false;
    }
    PendingAsset item;
    item.index = index;
    item.isTarget = false;
    item.bytes.assign(data, data + size);
    std::lock_guard<std::mutex> lock(assetMutex_);
    pendingAssets_.push_back(std::move(item));
    return true;
}

bool Engine::loadTarget(const std::uint8_t* data, std::uint32_t size) {
    if (!data || size == 0) {
        return false;
    }
    PendingAsset item;
    item.index = -1;
    item.isTarget = true;
    item.bytes.assign(data, data + size);
    std::lock_guard<std::mutex> lock(assetMutex_);
    pendingAssets_.push_back(std::move(item));
    return true;
}

void Engine::drainAssetQueue() {
    std::vector<PendingAsset> batch;
    {
        std::lock_guard<std::mutex> lock(assetMutex_);
        if (pendingAssets_.empty()) {
            return;
        }
        batch.swap(pendingAssets_);
    }
    for (PendingAsset& item : batch) {
        if (item.isTarget) {
            renderer_.loadTarget(item.bytes.data(),
                                 static_cast<std::uint32_t>(item.bytes.size()));
        } else {
            renderer_.loadWeapon(item.index, item.bytes.data(),
                                 static_cast<std::uint32_t>(item.bytes.size()));
        }
    }
}

void Engine::applyInputs() {
    weapons_.setTrigger(triggerDown_.load(std::memory_order_relaxed));
    weapons_.setAds(adsDown_.load(std::memory_order_relaxed));
    if (reloadRequest_.exchange(0, std::memory_order_relaxed) != 0) {
        weapons_.requestReload();
    }
    const int wantWeapon = pendingWeapon_.exchange(-1, std::memory_order_relaxed);
    if (wantWeapon >= 0 && weapons_.equip(wantWeapon)) {
        renderer_.setWeaponVisible(wantWeapon);
    }
}

// ------------------------------------------------------------------- aim

void Engine::updateAim(float dt) {
    bool fresh = false;
    float azimuth = 0.f;
    float pitch = 0.f;
    {
        std::lock_guard<std::mutex> lock(aimMutex_);
        if (aim_.valid && aim_.seq != aimSeqSeen_) {
            aimSeqSeen_ = aim_.seq;
            azimuth = aim_.azimuth;
            pitch = aim_.pitch;
            fresh = true;
        }
    }
    if (fresh) {
        if (!haveFirstAim_) {
            haveFirstAim_ = true;
            lastAzimuth_ = azimuth;
        }
        // Fold the wrap-safe delta into an unbounded absolute yaw so the
        // smoothed pose can follow it with a plain exponential.
        yawRaw_ += wrapPi(azimuth - lastAzimuth_);
        lastAzimuth_ = azimuth;
        pitchTarget_ = pitch;
    }

    const float kYaw = 1.f - std::exp(-dt * kYawFollowRate);
    const float kPitch = 1.f - std::exp(-dt * kPitchFollowRate);
    smoothYaw_ += wrapPi(yawRaw_ - smoothYaw_) * kYaw;
    smoothPitch_ += (pitchTarget_ - smoothPitch_) * kPitch;

    // Angular velocity for view-model sway: EMA of the follow error
    // divided by dt (tracks real motion without per-sample timestamps).
    if (dt > 1e-3f) {
        const float kVel = 1.f - std::exp(-dt * kVelFollowRate);
        const float velYawTarget = clampf(wrapPi(yawRaw_ - smoothYaw_) / dt, -6.f, 6.f);
        const float velPitchTarget = clampf((pitchTarget_ - smoothPitch_) / dt, -6.f, 6.f);
        velYaw_ += (velYawTarget - velYaw_) * kVel;
        velPitch_ += (velPitchTarget - velPitch_) * kVel;
    }
}

// ----------------------------------------------------------------- shots

void Engine::drawShot(const WeaponDef& w) {
    // Muzzle world position (camera space → world via the aim pose).
    const float cy = std::cos(smoothYaw_);
    const float sy = std::sin(smoothYaw_);
    const float cp = std::cos(smoothPitch_);
    const float sp = std::sin(smoothPitch_);
    const float mc[3] = {kMuzzleLocal[0] + pose_.pos[0] * 0.2f,
                         kMuzzleLocal[1] + pose_.pos[1] * 0.2f,
                         kMuzzleLocal[2] + pose_.pos[2]};
    // Rx(pitch) then Ry(yaw) — camera-to-world rotation.
    const float x1 = mc[0];
    const float y1 = mc[1] * cp - mc[2] * sp;
    const float z1 = mc[1] * sp + mc[2] * cp;
    beamStart_[0] = x1 * cy + z1 * sy;
    beamStart_[1] = y1;
    beamStart_[2] = -x1 * sy + z1 * cy;

    beamActive_ = true;
    beamAlpha_ = 1.f;
    muzzleAlpha_ = 1.f;

    const bool heavy = (w.mode == FireMode::kShotgun) || w.splashRadiusMeters > 0.f;
    shakeAmp_ = std::min(shakeAmp_ + (heavy ? kShakeKickShotgun : kShakeKickPerShot),
                         kShakeKickCap);
    recoilVel_ = std::min(recoilVel_ + (heavy ? kRecoilVelShotgun : kRecoilVelPerShot),
                          kRecoilVelCap);
}

void Engine::fireShots(float dt) {
    const int shots = weapons_.update(dt);
    if (shots <= 0) {
        return;
    }

    const WeaponDef& w = weapons_.current();

    // Base aim direction from the smoothed pose (+ aim-recoil pitch).
    const float yaw = smoothYaw_;
    const float pitch = smoothPitch_ + recoilPos_;
    const float cy = std::cos(yaw), sy = std::sin(yaw);
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    const float fwd[3] = {-sy * cp, sp, -cy * cp};
    const float right[3] = {cy, 0.f, -sy};
    const float up[3] = {sp * sy, cp, sp * cy};

    // Crosshair cone for this volley.
    const float spreadRad = weapons_.spreadDeg() * kPi / 180.f;
    const float tanSpread = std::tan(spreadRad);
    std::uniform_real_distribution<float> unit(0.f, 1.f);
    std::uniform_real_distribution<float> angle(0.f, kTwoPi);

    float hitPoint[3] = {0, 0, 0};
    bool anyHit = false;
    const float farT = w.rangeMeters > 0.f ? w.rangeMeters : 50.f;
    const float farPoint[3] = {fwd[0] * farT, fwd[1] * farT, fwd[2] * farT};

    const int pellets = (w.mode == FireMode::kShotgun && w.pellets > 1) ? w.pellets : 1;
    for (int p = 0; p < pellets; ++p) {
        const float r = std::sqrt(unit(rng_)) * tanSpread;
        const float a = angle(rng_);
        const float ox = r * std::cos(a);
        const float oy = r * std::sin(a);
        float dir[3] = {fwd[0] + right[0] * ox + up[0] * oy,
                        fwd[1] + right[1] * ox + up[1] * oy,
                        fwd[2] + right[2] * ox + up[2] * oy};
        const float len = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
        dir[0] /= len;
        dir[1] /= len;
        dir[2] /= len;

        const float origin[3] = {0.f, 0.f, 0.f};
        TrainingRange::RayHit hit = range_.raycast(origin, dir, farT);

        if (w.splashRadiusMeters > 0.f) {
            // Launchers: detonate at the impact point (fizzle at max range
            // with no damage — the beam still draws).
            if (hit.hit) {
                range_.splash(hit.point, w.splashRadiusMeters, w.damage);
                hitPoint[0] = hit.point[0];
                hitPoint[1] = hit.point[1];
                hitPoint[2] = hit.point[2];
                anyHit = true;
            }
        } else if (w.mode == FireMode::kMelee) {
            if (hit.hit && hit.t <= farT) {
                range_.damage(hit.index, w.damage, hit.headshot);
                hitPoint[0] = hit.point[0];
                hitPoint[1] = hit.point[1];
                hitPoint[2] = hit.point[2];
                anyHit = true;
            }
        } else if (hit.hit) {
            const float dmg = w.damage * (hit.headshot ? w.headshotMult : 1.f);
            range_.damage(hit.index, dmg, hit.headshot);
            hitPoint[0] = hit.point[0];
            hitPoint[1] = hit.point[1];
            hitPoint[2] = hit.point[2];
            anyHit = true;

            // Railgun pierces: continue through the first dummy.
            if (w.piercing) {
                float o2[3] = {hit.point[0] + dir[0] * 0.05f,
                               hit.point[1] + dir[1] * 0.05f,
                               hit.point[2] + dir[2] * 0.05f};
                TrainingRange::RayHit hit2 = range_.raycast(
                        o2, dir, farT - hit.t - 0.05f);
                if (hit2.hit) {
                    range_.damage(hit2.index, dmg, hit2.headshot);
                    hitPoint[0] = hit2.point[0];
                    hitPoint[1] = hit2.point[1];
                    hitPoint[2] = hit2.point[2];
                }
            }
        }
    }

    // Beam endpoint: impact of this volley, else the far point.
    if (anyHit) {
        beamEnd_[0] = hitPoint[0];
        beamEnd_[1] = hitPoint[1];
        beamEnd_[2] = hitPoint[2];
    } else {
        beamEnd_[0] = farPoint[0];
        beamEnd_[1] = farPoint[1];
        beamEnd_[2] = farPoint[2];
    }
    drawShot(w);
}

void Engine::updateFx(float dt) {
    if (beamAlpha_ > 0.f) {
        beamAlpha_ = std::max(0.f, beamAlpha_ - kBeamDecay * dt);
        if (beamAlpha_ <= 0.f) {
            beamActive_ = false;
        }
    }
    muzzleAlpha_ = std::max(0.f, muzzleAlpha_ - kMuzzleDecay * dt);
    hitAlpha_ = std::max(0.f, hitAlpha_ - kHitDecay * dt);
    if (hitAlpha_ <= 0.f) {
        hitGold_ = 0.f;
    }
    killAlpha_ = std::max(0.f, killAlpha_ - kKillDecay * dt);
    streakAlpha_ = std::max(0.f, streakAlpha_ - kStreakDecay * dt);

    // Aim-recoil spring (return-to-zero kick).
    const float accel = -kRecoilStiffness * recoilPos_ - kRecoilDamping * recoilVel_;
    recoilVel_ += accel * dt;
    recoilPos_ += recoilVel_ * dt;

    // Camera-shake energy.
    shakeAmp_ = std::max(0.f, shakeAmp_ - shakeAmp_ * kShakeDecayRate * dt);

    // One-shot events → HUD bits + marker flashes.
    TrainingRange::Events events = range_.drainEvents();
    if (events.hits > 0) {
        eventBits_ |= kEventHit;
        hitAlpha_ = 1.f;
        hitGold_ = events.headshots > 0 ? 1.f : 0.f;
    }
    if (events.kills > 0) {
        eventBits_ |= kEventKill;
        killAlpha_ = 1.f;
    }
    if (events.bestStreakJump >= 3) {
        streakAlpha_ = 1.f;
    }
}

bool Engine::projectToScreen(float wx, float wy, float wz,
                             float* sx, float* sy) const {
    // View transform: v = Rx(-pitch) * Ry(-yaw) * p  (camera at origin).
    const float cy = std::cos(-smoothYaw_);
    const float sy_ = std::sin(-smoothYaw_);
    const float x1 = wx * cy + wz * sy_;
    const float y1 = wy;
    const float z1 = -wx * sy_ + wz * cy;
    const float cp = std::cos(-smoothPitch_);
    const float sp = std::sin(-smoothPitch_);
    const float x2 = x1;
    const float y2 = y1 * cp - z1 * sp;
    const float z2 = y1 * sp + z1 * cp;
    if (z2 >= -1e-4f) {
        return false;  // behind the camera
    }
    const float depth = -z2;
    const float tanHalf = std::tan(fovSmooth_ * kPi / 360.f);
    const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    const float ndcX = (x2 / depth) / (tanHalf * aspect);
    const float ndcY = (y2 / depth) / tanHalf;
    *sx = (ndcX * 0.5f + 0.5f) * static_cast<float>(width_);
    *sy = (0.5f - ndcY * 0.5f) * static_cast<float>(height_);
    return true;
}

void Engine::composeBuffers() {
    const WeaponSystem::Status st = weapons_.status();
    const WeaponDef& w = weapons_.current();

    int hud[kHudFloats] = {0};
    hud[0] = st.ammo;
    hud[1] = st.magSize;
    hud[2] = st.reserve;
    hud[3] = range_.score();
    hud[4] = st.weaponIndex;
    hud[5] = eventBits_;                 // cleared after consumption
    hud[6] = range_.streak();
    hud[7] = range_.kills();
    hud[8] = range_.health();
    int flags = kFlagHasWeapon;
    if (st.adsProgress > 0.5f) flags |= kFlagAds;
    if (st.reloading) flags |= kFlagReloading;
    if (st.adsProgress > 0.7f && w.scope) {
        flags |= kFlagScope;
    }
    hud[9] = flags;
    hud[10] = static_cast<int>(st.charge01 * 100.f + 0.5f);
    hud[11] = static_cast<int>(st.spin01 * 100.f + 0.5f);

    float fx[kFxFloats] = {0.f};
    // Laser beam (world → screen).
    if (beamActive_ && beamAlpha_ > 0.f) {
        float x1, y1, x2, y2;
        if (projectToScreen(beamStart_[0], beamStart_[1], beamStart_[2], &x1, &y1) &&
            projectToScreen(beamEnd_[0], beamEnd_[1], beamEnd_[2], &x2, &y2)) {
            fx[0] = x1;
            fx[1] = y1;
            fx[2] = x2;
            fx[3] = y2;
            fx[4] = beamAlpha_;
        }
    }
    fx[5] = muzzleAlpha_;
    fx[6] = hitAlpha_;
    fx[7] = hitGold_;
    fx[8] = st.adsProgress;
    // Crosshair gap in pixels for the current cone + FOV.
    {
        const float tanHalf = std::tan(fovSmooth_ * kPi / 360.f);
        const float tanSpread = std::tan(weapons_.spreadDeg() * kPi / 180.f);
        fx[9] = (tanSpread / std::max(tanHalf, 1e-4f)) *
                (static_cast<float>(height_) * 0.5f);
    }
    fx[10] = killAlpha_;
    fx[11] = streakAlpha_;

    std::lock_guard<std::mutex> lock(outMutex_);
    std::copy(hud, hud + kHudFloats, hud_);
    std::copy(fx, fx + kFxFloats, fx_);
    eventBits_ = 0;  // one-shot events consumed by this composition
}

// ------------------------------------------------------------------- tick

float Engine::tick(float realDtSeconds) {
    if (shutdown_) {
        return 0.f;
    }
    float dt = realDtSeconds;
    if (!(dt > 0.f)) {
        dt = 1.f / 60.f;
    }
    if (dt > 0.05f) {
        dt = 0.05f;  // never let a hitch teleport the simulation
    }
    time_ += dt;

    applyInputs();
    drainAssetQueue();
    updateAim(dt);

    fireShots(dt);
    range_.update(dt, time_);
    updateFx(dt);

    // FOV: hip ↔ ADS per weapon.
    const WeaponSystem::Status st = weapons_.status();
    const WeaponDef& w = weapons_.current();
    const float adsFov = w.adsFovDeg > 0.f ? w.adsFovDeg : kDefaultAdsFovDeg;
    const float hipFov = w.hipFovDeg > 0.f ? w.hipFovDeg : kHipFovDeg;
    const float fovTarget = lerp(hipFov, adsFov, st.adsProgress);
    fovSmooth_ += (fovTarget - fovSmooth_) * (1.f - std::exp(-dt * 12.f));

    // View-model pose (sway follows smoothed angular velocity).
    pose_ = weapons_.pose(time_, velYaw_, velPitch_);

    // Render (no-ops cleanly while the surface is not ready).
    float shakeYaw = 0.f, shakePitch = 0.f;
    if (shakeAmp_ > 0.0005f) {
        shakeYaw = std::sin(time_ * 61.f) * shakeAmp_ * 0.012f;
        shakePitch = std::cos(time_ * 47.f) * shakeAmp_ * 0.010f;
    }
    renderer_.renderFrame(smoothYaw_ + shakeYaw,
                          smoothPitch_ + recoilPos_ + shakePitch,
                          fovSmooth_, pose_, range_.targets());

    composeBuffers();

    const double instantaneous = 1.0 / dt;
    fpsEma_ = (fpsEma_ <= 0.0) ? instantaneous
                               : fpsEma_ * 0.90 + instantaneous * 0.10;
    return static_cast<float>(fpsEma_);
}

void Engine::shutdown() {
    if (shutdown_) {
        return;
    }
    shutdown_ = true;
    renderer_.shutdown();
    CS_LOGI("Engine shutdown after %.1fs", static_cast<double>(time_));
}

void Engine::consumeHud(int* out) {
    std::lock_guard<std::mutex> lock(outMutex_);
    std::copy(hud_, hud_ + kHudFloats, out);
}

void Engine::consumeFx(float* out) {
    std::lock_guard<std::mutex> lock(outMutex_);
    std::copy(fx_, fx_ + kFxFloats, out);
}

std::string Engine::stateString() const {
    const WeaponSystem::Status st = weapons_.status();
    char buffer[192];
    std::snprintf(buffer, sizeof(buffer),
                  "%s | wpn %d | %d/%d | score %d | %dx%d | %.0f fps",
                  shutdown_ ? "STOPPED" : (created_ ? "RUNNING" : "NO_RENDERER"),
                  st.weaponIndex, st.ammo, st.reserve < 0 ? 0 : st.reserve,
                  range_.score(), width_, height_, fpsEma_);
    return std::string(buffer);
}

}  // namespace cs
