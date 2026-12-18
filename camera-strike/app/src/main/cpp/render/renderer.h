// Camera Strike — Filament renderer (C++ core, per project architecture).
//
// The renderer draws a transparent overlay above the live camera feed:
// the weapon view-model parented to the camera entity, plus the training
// dummies in world space. Filament objects live behind a pimpl so the
// rest of the codebase never includes engine headers.

#pragma once

#include <cstdint>
#include <vector>

#include "core/game_types.h"

struct ANativeWindow;

namespace cs {

class Renderer {
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Creates the Filament engine, scene, camera and lights. No window
    // is needed yet. Returns false when the engine cannot start (the
    // game keeps running headless and logs the reason).
    bool init();

    // Asset ingestion (game thread). GLB bytes are consumed immediately;
    // the caller may free them afterwards.
    bool loadWeapon(int index, const uint8_t* data, uint32_t size);
    bool loadTarget(const uint8_t* data, uint32_t size);

    // Window plumbing — callable from the UI thread (TextureView
    // callbacks). Actual swapchain work happens on the game thread.
    void submitWindow(ANativeWindow* window);
    void releaseWindow();
    void requestResize(int width, int height);

    // Ambient light follows the camera image brightness (M2 requirement:
    // lighting estimated from the camera frame).
    void setAmbientLuma(float luma01);

    // Game thread only: applies camera/weapon/target transforms and
    // draws one frame when a swapchain exists.
    void renderFrame(float camYaw, float camPitch, float fovDeg,
                     const WeaponPose& pose,
                     const std::vector<TargetState>& targets);

    // Shows exactly one weapon asset (hides the others). Game thread.
    void setWeaponVisible(int index);

    bool ready() const;      // engine up
    bool hasWindow() const;  // swapchain exists (frame can be drawn)

    // Destroys everything; safe to call twice. Game thread only.
    void shutdown();

private:
    struct Impl;
    Impl* impl_;
};

}  // namespace cs
