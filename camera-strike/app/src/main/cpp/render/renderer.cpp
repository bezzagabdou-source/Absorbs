// Camera Strike — Filament overlay renderer.
//
// Threading contract:
//   * init / loadWeapon / loadTarget / renderFrame / shutdown → game thread.
//   * submitWindow / releaseWindow / requestResize (TextureView callbacks)
//     → any thread; they only stash state under a mutex and the game thread
//     applies it before the next frame.

#include "render/renderer.h"

#include <android/native_window.h>

#include <filament/Camera.h>
#include <filament/Engine.h>
#include <filament/LightManager.h>
#include <filament/Renderer.h>
#include <filament/Scene.h>
#include <filament/SwapChain.h>
#include <filament/TransformManager.h>
#include <filament/View.h>
#include <filament/Viewport.h>

#include <gltfio/AssetLoader.h>
#include <gltfio/FilamentAsset.h>
#include <gltfio/MaterialProvider.h>
#include <gltfio/ResourceLoader.h>
#include <gltfio/materials/uberarchive.h>

#include <math/mat4.h>

#include <utils/Entity.h>
#include <utils/EntityManager.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <vector>

// Filament v1.82 nests both math and gltfio inside namespace filament.
namespace gltfio = filament::gltfio;
namespace fmath = filament::math;

namespace cs {

namespace {

using fmath::double3;
using fmath::mat4;

constexpr int kMaxWeapons = 16;
constexpr float kMinScale = 0.0001f;

}  // namespace

struct Renderer::Impl {
    filament::Engine* engine = nullptr;
    filament::Renderer* renderer = nullptr;
    filament::Scene* scene = nullptr;
    filament::View* view = nullptr;
    filament::Camera* camera = nullptr;

    utils::Entity cameraEntity;
    utils::Entity weaponRoot;

    filament::SwapChain* swapChain = nullptr;
    ANativeWindow* window = nullptr;

    // Handoff from the UI thread (TextureView callbacks).
    std::mutex windowMutex;
    ANativeWindow* pendingWindow = nullptr;
    bool pendingRelease = false;
    int pendingW = 0;
    int pendingH = 0;
    bool pendingResize = false;

    gltfio::MaterialProvider* materials = nullptr;
    gltfio::AssetLoader* assetLoader = nullptr;
    gltfio::ResourceLoader* resourceLoader = nullptr;

    std::vector<gltfio::FilamentAsset*> weapons;
    std::vector<uint8_t> weaponShown;   // 1 = entities currently in scene
    std::vector<gltfio::FilamentAsset*> targets;
    std::vector<utils::Entity> targetRoots;

    utils::Entity keyLight;
    utils::Entity fillLight;

    std::atomic<float> luma{0.5f};
    int width = 1;
    int height = 1;
    bool inited = false;
};

Renderer::Renderer() : impl_(new Impl()) {}

Renderer::~Renderer() {
    shutdown();
    delete impl_;
    impl_ = nullptr;
}

bool Renderer::init() {
    Impl* im = impl_;
    if (im->inited) {
        return true;
    }
    im->engine = filament::Engine::create();
    if (!im->engine) {
        return false;
    }
    im->renderer = im->engine->createRenderer();
    im->cameraEntity = utils::EntityManager::get().create();
    im->camera = im->engine->createCamera(im->cameraEntity);
    im->scene = im->engine->createScene();
    im->view = im->engine->createView();

    im->view->setScene(im->scene);
    im->view->setCamera(im->camera);
    im->view->setViewport({0, 0, static_cast<uint32_t>(im->width),
                           static_cast<uint32_t>(im->height)});

    // Transparent clear so the camera preview shows through.
    filament::Renderer::ClearOptions clear;
    clear.clearColor = fmath::double4{0.0, 0.0, 0.0, 0.0};
    clear.discard = true;
    im->renderer->setClearOptions(clear);

    // Two directional lights shaped by the camera image brightness
    // (setAmbientLuma → intensities refreshed every frame).
    im->keyLight = utils::EntityManager::get().create();
    filament::LightManager::Builder(filament::LightManager::Type::DIRECTIONAL)
            .direction({-0.35f, -0.75f, -0.55f})
            .color({1.0f, 0.97f, 0.92f})
            .intensity(90000.0f)
            .castShadows(false)
            .build(*im->engine, im->keyLight);
    im->scene->addEntity(im->keyLight);

    im->fillLight = utils::EntityManager::get().create();
    filament::LightManager::Builder(filament::LightManager::Type::DIRECTIONAL)
            .direction({0.55f, 0.25f, -0.8f})
            .color({0.55f, 0.65f, 1.0f})
            .intensity(35000.0f)
            .castShadows(false)
            .build(*im->engine, im->fillLight);
    im->scene->addEntity(im->fillLight);

    // View-model root rides the camera entity: children inherit yaw/pitch.
    im->weaponRoot = utils::EntityManager::get().create();
    im->engine->getTransformManager().create(im->weaponRoot);
    im->engine->getTransformManager().setParent(
            im->engine->getTransformManager().getInstance(im->weaponRoot),
            im->engine->getTransformManager().getInstance(im->cameraEntity));

    // Ubershader provider with the prebuilt archive embedded in
    // libuberarchive.a. The JIT provider (createJitShaderProvider) lives in
    // the "full" gltfio target which Filament only builds when
    // NOT ANDROID (libs/gltfio/CMakeLists.txt) — referencing it from an
    // android-native link is an undefined symbol. This is also the path
    // Filament's own gltfio-android AAR uses.
    im->materials = gltfio::createUbershaderProvider(im->engine,
            UBERARCHIVE_DEFAULT_DATA, UBERARCHIVE_DEFAULT_SIZE);
    gltfio::AssetConfiguration cfg;
    cfg.engine = im->engine;
    cfg.materials = im->materials;
    im->assetLoader = gltfio::AssetLoader::create(cfg);
    im->resourceLoader = new gltfio::ResourceLoader({im->engine, ".", true});

    im->weapons.assign(kMaxWeapons, nullptr);
    im->weaponShown.assign(kMaxWeapons, 0);

    im->inited = true;
    return true;
}

bool Renderer::loadWeapon(int index, const uint8_t* data, uint32_t size) {
    Impl* im = impl_;
    if (!im->inited || index < 0 || index >= kMaxWeapons || !data || size == 0) {
        return false;
    }
    if (im->weapons[static_cast<size_t>(index)]) {
        // Reload replaces the previous asset.
        gltfio::FilamentAsset* old = im->weapons[static_cast<size_t>(index)];
        if (im->weaponShown[static_cast<size_t>(index)]) {
            im->scene->removeEntities(old->getEntities(), old->getEntityCount());
            im->weaponShown[static_cast<size_t>(index)] = 0;
        }
        im->assetLoader->destroyAsset(old);
        im->weapons[static_cast<size_t>(index)] = nullptr;
    }

    gltfio::FilamentAsset* asset = im->assetLoader->createAsset(data, size);
    if (!asset) {
        return false;
    }
    im->resourceLoader->loadResources(asset);
    asset->releaseSourceData();

    im->scene->addEntities(asset->getEntities(), asset->getEntityCount());
    auto& tm = im->engine->getTransformManager();
    tm.setParent(tm.getInstance(asset->getRoot()), tm.getInstance(im->weaponRoot));
    im->weapons[static_cast<size_t>(index)] = asset;

    // Hidden until selected (engine calls setWeaponVisible).
    im->scene->removeEntities(asset->getEntities(), asset->getEntityCount());
    im->weaponShown[static_cast<size_t>(index)] = 0;
    return true;
}

void Renderer::setWeaponVisible(int index) {
    Impl* im = impl_;
    if (!im->inited || index < 0 || index >= kMaxWeapons) {
        return;
    }
    for (int i = 0; i < kMaxWeapons; ++i) {
        gltfio::FilamentAsset* asset = im->weapons[static_cast<size_t>(i)];
        if (!asset) {
            continue;
        }
        const bool want = (i == index);
        const bool shown = im->weaponShown[static_cast<size_t>(i)] != 0;
        if (want && !shown) {
            im->scene->addEntities(asset->getEntities(), asset->getEntityCount());
            im->weaponShown[static_cast<size_t>(i)] = 1;
        } else if (!want && shown) {
            im->scene->removeEntities(asset->getEntities(), asset->getEntityCount());
            im->weaponShown[static_cast<size_t>(i)] = 0;
        }
    }
}

bool Renderer::loadTarget(const uint8_t* data, uint32_t size) {
    Impl* im = impl_;
    if (!im->inited || !data || size == 0) {
        return false;
    }
    gltfio::FilamentAsset* asset = im->assetLoader->createAsset(data, size);
    if (!asset) {
        return false;
    }
    im->resourceLoader->loadResources(asset);
    asset->releaseSourceData();
    im->scene->addEntities(asset->getEntities(), asset->getEntityCount());

    utils::Entity root = utils::EntityManager::get().create();
    auto& tm = im->engine->getTransformManager();
    tm.create(root);
    tm.setParent(tm.getInstance(asset->getRoot()), tm.getInstance(root));
    im->targetRoots.push_back(root);
    im->targets.push_back(asset);
    return true;
}

void Renderer::submitWindow(ANativeWindow* window) {
    if (!window) {
        return;
    }
    Impl* im = impl_;
    std::lock_guard<std::mutex> lock(im->windowMutex);
    if (im->pendingWindow && im->pendingWindow != window) {
        ANativeWindow_release(im->pendingWindow);
    }
    im->pendingWindow = window;
    ANativeWindow_acquire(window);
    im->pendingRelease = false;
}

void Renderer::releaseWindow() {
    Impl* im = impl_;
    std::lock_guard<std::mutex> lock(im->windowMutex);
    if (im->pendingWindow) {
        ANativeWindow_release(im->pendingWindow);
        im->pendingWindow = nullptr;
    }
    im->pendingRelease = true;
}

void Renderer::requestResize(int width, int height) {
    if (width <= 0 || height <= 0) {
        return;
    }
    Impl* im = impl_;
    std::lock_guard<std::mutex> lock(im->windowMutex);
    im->pendingW = width;
    im->pendingH = height;
    im->pendingResize = true;
}

void Renderer::setAmbientLuma(float luma01) {
    if (luma01 < 0.f) {
        luma01 = 0.f;
    }
    if (luma01 > 1.f) {
        luma01 = 1.f;
    }
    impl_->luma.store(luma01, std::memory_order_relaxed);
}

bool Renderer::ready() const {
    return impl_ && impl_->inited;
}

bool Renderer::hasWindow() const {
    return impl_ && impl_->swapChain != nullptr;
}

void Renderer::renderFrame(float camYaw, float camPitch, float fovDeg,
                           const WeaponPose& pose,
                           const std::vector<TargetState>& targets) {
    Impl* im = impl_;
    if (!im->inited) {
        return;
    }

    // 1) Apply window / viewport changes requested by the UI thread.
    ANativeWindow* newWindow = nullptr;
    bool doRelease = false;
    int rw = 0, rh = 0;
    bool doResize = false;
    {
        std::lock_guard<std::mutex> lock(im->windowMutex);
        newWindow = im->pendingWindow;
        im->pendingWindow = nullptr;
        doRelease = im->pendingRelease;
        im->pendingRelease = false;
        rw = im->pendingW;
        rh = im->pendingH;
        doResize = im->pendingResize;
        im->pendingResize = false;
        im->pendingW = im->pendingH = 0;
    }
    if (doRelease && im->swapChain) {
        im->engine->destroy(im->swapChain);
        im->swapChain = nullptr;
        if (im->window) {
            ANativeWindow_release(im->window);
            im->window = nullptr;
        }
    }
    if (newWindow) {
        if (im->swapChain) {
            im->engine->destroy(im->swapChain);
            im->swapChain = nullptr;
            if (im->window) {
                ANativeWindow_release(im->window);
                im->window = nullptr;
            }
        }
        im->swapChain = im->engine->createSwapChain(newWindow,
                filament::SwapChain::CONFIG_TRANSPARENT);
        im->window = newWindow;
    }
    if (doResize && rw > 0 && rh > 0) {
        im->width = rw;
        im->height = rh;
        im->view->setViewport({0, 0, static_cast<uint32_t>(rw),
                           static_cast<uint32_t>(rh)});
    }
    if (!im->swapChain) {
        return;  // surface not ready yet — skip frame
    }

    auto& tm = im->engine->getTransformManager();

    // 2) Camera pose (children — the view-model — follow automatically).
    const mat4 camRotation = mat4::rotation(camYaw, double3{0.0, 1.0, 0.0}) *
                             mat4::rotation(camPitch, double3{1.0, 0.0, 0.0});
    tm.setTransform(tm.getInstance(im->cameraEntity), camRotation);

    // 3) View-model placement.
    const mat4 weaponLocal =
            mat4::translation(double3{pose.pos[0], pose.pos[1], pose.pos[2]}) *
            mat4::rotation(pose.rotZ, double3{0.0, 0.0, 1.0}) *
            mat4::rotation(pose.rotY, double3{0.0, 1.0, 0.0}) *
            mat4::rotation(pose.rotX, double3{1.0, 0.0, 0.0}) *
            mat4::scaling(double3{pose.scale, pose.scale, pose.scale});
    tm.setTransform(tm.getInstance(im->weaponRoot), weaponLocal);

    // 4) Training dummies.
    for (size_t i = 0; i < im->targetRoots.size() && i < targets.size(); ++i) {
        const TargetState& t = targets[i];
        const float s = t.scale > kMinScale ? t.scale : kMinScale;
        const mat4 local = mat4::translation(double3{t.x, t.y, t.z}) *
                           mat4::scaling(double3{s, s, s});
        tm.setTransform(tm.getInstance(im->targetRoots[i]), local);
    }

    // 5) Lighting follows the camera image brightness.
    const float luma = im->luma.load(std::memory_order_relaxed);
    auto& lm = im->engine->getLightManager();
    lm.setIntensity(lm.getInstance(im->keyLight), 45000.0f + 75000.0f * luma);
    lm.setIntensity(lm.getInstance(im->fillLight), 15000.0f + 30000.0f * luma);

    // 6) Camera projection.
    const float aspect = static_cast<float>(im->width) / static_cast<float>(im->height);
    im->camera->setProjection(fovDeg, aspect, 0.02f, 300.0f,
            filament::Camera::Fov::VERTICAL);
    im->camera->setExposure(1.0f, 1.0f / 60.0f, 100.0f);

    // 7) Draw.
    if (im->renderer->beginFrame(im->swapChain)) {
        im->renderer->render(im->view);
        im->renderer->endFrame();
    }
}

void Renderer::shutdown() {
    Impl* im = impl_;
    if (!im || !im->inited) {
        return;
    }
    im->inited = false;

    // Assets first (they reference scene + loaders).
    for (gltfio::FilamentAsset* asset : im->weapons) {
        if (asset) {
            im->scene->removeEntities(asset->getEntities(), asset->getEntityCount());
            im->assetLoader->destroyAsset(asset);
        }
    }
    im->weapons.clear();
    for (gltfio::FilamentAsset* asset : im->targets) {
        if (asset) {
            im->scene->removeEntities(asset->getEntities(), asset->getEntityCount());
            im->assetLoader->destroyAsset(asset);
        }
    }
    im->targets.clear();
    for (utils::Entity root : im->targetRoots) {
        im->engine->destroy(root);
        utils::EntityManager::get().destroy(root);
    }
    im->targetRoots.clear();

    delete im->resourceLoader;
    im->resourceLoader = nullptr;
    gltfio::AssetLoader::destroy(&im->assetLoader);
    if (im->materials) {
        im->materials->destroyMaterials();
        delete im->materials;
        im->materials = nullptr;
    }

    // Lights.
    im->scene->removeEntities(&im->keyLight, 1);
    im->scene->removeEntities(&im->fillLight, 1);
    im->engine->getLightManager().destroy(im->keyLight);
    im->engine->getLightManager().destroy(im->fillLight);
    utils::EntityManager::get().destroy(im->keyLight);
    utils::EntityManager::get().destroy(im->fillLight);

    // View-model root + camera.
    im->engine->destroy(im->weaponRoot);
    utils::EntityManager::get().destroy(im->weaponRoot);
    im->engine->destroyCameraComponent(im->cameraEntity);
    utils::EntityManager::get().destroy(im->cameraEntity);

    // Window.
    if (im->swapChain) {
        im->engine->destroy(im->swapChain);
        im->swapChain = nullptr;
    }
    if (im->window) {
        ANativeWindow_release(im->window);
        im->window = nullptr;
    }
    {
        std::lock_guard<std::mutex> lock(im->windowMutex);
        if (im->pendingWindow) {
            ANativeWindow_release(im->pendingWindow);
            im->pendingWindow = nullptr;
        }
    }

    im->engine->destroy(im->view);
    im->engine->destroy(im->scene);
    im->engine->destroy(im->renderer);
    filament::Engine::destroy(im->engine);
    im->engine = nullptr;
    im->renderer = nullptr;
    im->scene = nullptr;
    im->view = nullptr;
    im->camera = nullptr;
}

}  // namespace cs
