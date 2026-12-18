// Camera Strike — game engine: owns every gameplay system and the Filament
// renderer, runs on the dedicated game thread pumped by GameLoop.
//
// Threading contract:
//   * tick() / shutdown()            → game thread only.
//   * surface*, setSensor, triggers, → any thread (UI); they only write
//     selectWeapon, setAmbient         atomics / a small mutex-guarded
//                                     slot that the game thread consumes.
//   * consumeHud / consumeFx         → game thread composes, UI reads.
//
// M2 gameplay: gyroscope look, 12-weapon hitscan/launcher system with a
// visible view-model, training dummies with headshots/streaks, screen-space
// laser beam + muzzle flash + hit markers, camera-image-driven lighting.

#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <random>
#include <string>
#include <vector>

#include "game/training_range.h"
#include "game/weapon_system.h"
#include "render/renderer.h"

struct ANativeWindow;

namespace cs {

// Shared with the JNI layer: keep in sync with NativeBridge arrays.
constexpr int kHudFloats = 12;
constexpr int kFxFloats = 12;

class Engine {
public:
    Engine(int width, int height);
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // --- UI-thread entry points (thread-safe forwards) --------------------
    void resize(int width, int height);
    void surfaceCreated(ANativeWindow* window);
    void surfaceChanged(ANativeWindow* window, int width, int height);
    void surfaceDestroyed();
    void setSensor(float azimuthRad, float pitchRad);
    void setTrigger(bool down);
    void setAds(bool down);
    void requestReload();
    void selectWeapon(int index);
    void setAmbientLuma(float luma01);

    // GLB ingestion from Java assets (any thread): bytes are copied into
    // a pending queue and consumed by the renderer on the next game tick
    // (Filament is only touched from the game thread).
    bool loadWeapon(int index, const std::uint8_t* data, std::uint32_t size);
    bool loadTarget(const std::uint8_t* data, std::uint32_t size);

    // --- game thread ------------------------------------------------------
    // Advances one frame; returns smoothed FPS for the stats line.
    float tick(float realDtSeconds);
    void shutdown();

    // Copies the latest HUD/FX snapshots into the caller's arrays
    // (kHudFloats / kFxFloats entries). HUD event bits are cleared after
    // a read so one-shot events are never dropped.
    void consumeHud(int* out);
    void consumeFx(float* out);

    std::string stateString() const;
    int width() const { return width_; }
    int height() const { return height_; }

private:
    void applyInputs();
    void drainAssetQueue();
    void updateAim(float dt);
    void fireShots(float dt);
    void drawShot(const WeaponDef& w);
    void updateFx(float dt);
    void composeBuffers();

    // Projects a world point (camera at origin) to viewport pixels.
    bool projectToScreen(float wx, float wy, float wz, float* sx, float* sy) const;

    Renderer renderer_;

    // Consumed on the game thread each tick.
    std::atomic<bool> triggerDown_{false};
    std::atomic<bool> adsDown_{false};
    std::atomic<int> reloadRequest_{0};
    std::atomic<int> pendingWeapon_{-1};

    // GLB bytes queued from Java (any thread), drained on the game thread.
    struct PendingAsset {
        int index = -1;          // weapon index; -1 = target dummy
        bool isTarget = false;
        std::vector<std::uint8_t> bytes;
    };
    std::mutex assetMutex_;
    std::vector<PendingAsset> pendingAssets_;

    struct AimSample {
        float azimuth = 0.f;
        float pitch = 0.f;
        std::uint32_t seq = 0;   // bumped by the writer so the game thread
                                 // never applies the same sample twice
        bool valid = false;
    };
    mutable std::mutex aimMutex_;
    AimSample aim_;          // latest sensor reading (UI thread writes)
    std::uint32_t aimSeqSeen_ = 0;

    // --- aim state (game thread) ------------------------------------------
    float yawRaw_ = 0.f;        // accumulated absolute yaw (wrap-safe)
    float lastAzimuth_ = 0.f;
    float pitchTarget_ = 0.f;   // latest clamped sensor pitch
    bool haveFirstAim_ = false; // first sample only seeds lastAzimuth_
    float smoothYaw_ = 0.f;
    float smoothPitch_ = 0.f;
    float velYaw_ = 0.f;        // smoothed angular velocity (rad/s)
    float velPitch_ = 0.f;
    float recoilPos_ = 0.f;     // aim-recoil spring (radians of pitch)
    float recoilVel_ = 0.f;
    float shakeAmp_ = 0.f;      // camera-shake energy, decays
    float time_ = 0.f;
    float fovSmooth_ = 58.f;

    // --- gameplay ---------------------------------------------------------
    WeaponSystem weapons_;
    TrainingRange range_;

    // --- view-model / FX transient state ----------------------------------
    WeaponPose pose_;           // latest view-model placement (for the beam)
    bool beamActive_ = false;
    float beamStart_[3] = {0, 0, 0};
    float beamEnd_[3] = {0, 0, 0};
    float beamAlpha_ = 0.f;
    float muzzleAlpha_ = 0.f;
    float hitAlpha_ = 0.f;
    float hitGold_ = 0.f;
    float killAlpha_ = 0.f;
    float streakAlpha_ = 0.f;
    int eventBits_ = 0;         // HUD_EVENT_* for the next HUD read

    // --- output snapshots --------------------------------------------------
    std::mutex outMutex_;
    int hud_[kHudFloats] = {0};
    float fx_[kFxFloats] = {0.f};

    // --- misc -------------------------------------------------------------
    int width_;
    int height_;
    double fpsEma_ = 0.0;
    bool created_ = false;
    bool shutdown_ = false;
    std::mt19937 rng_{0xC0FFEEu};

    static float wrapPi(float angle);
    static float lerp(float a, float b, float t);
};

}  // namespace cs
