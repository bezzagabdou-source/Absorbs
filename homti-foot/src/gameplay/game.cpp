#include "gameplay/game.hpp"

#include <cmath>
#include <cstdio>

#include "assets/loader.hpp"
#include "core/log.hpp"
#include "core/memory.hpp"
#include "core/profiler.hpp"
#include "core/version.hpp"
#include "render/gltf.hpp"
#include "render/models_data.hpp"
#include "render/textures.hpp"

namespace homti::game {
namespace {

using math::Mat4;
using math::Vec2;
using math::Vec3;

constexpr const char* kVersionBanner = "HOMTI FOOT";

render::Material matSolid(math::Color albedo, float roughness = 0.85f) {
    render::Material m;
    m.albedo = albedo;
    m.roughness = roughness;
    return m;
}

/// Textured surface: the texture IS the albedo, tint stays white.
render::Material matTex(int textureId, math::Vec2 tiling, float roughness = 0.9f) {
    render::Material m;
    m.albedo = {1.0f, 1.0f, 1.0f, 1.0f};
    m.albedoMap = textureId;
    m.uvTiling = tiling;
    m.roughness = roughness;
    return m;
}

render::Material matEmissive(math::Color emissive, float intensity) {
    render::Material m;
    m.albedo = {0.05f, 0.05f, 0.05f, 1.0f};
    m.emissive = emissive;
    m.emissiveIntensity = intensity;
    m.additive = 1.0f;
    return m;
}

} // namespace

bool Game::init(const GameConfig& cfg) {
    cfg_ = cfg;
    assets::globalLoader().setRoot(std::string()); // paths are relative to CWD

    balance_ = data::loadBalance(cfg.dataRoot + "/balance.json");
    fixedStep_ = core::FixedStep(balance_.fixedStep);
    locoParams_ = balance_.locomotion;

    tier_ = cfg.tier;
    governor_.reset(tier_);

    backend_.resize(cfg.width, cfg.height);
    input_.setViewport(static_cast<float>(cfg.width), static_cast<float>(cfg.height));
    camera_.setParams(balance_.camera);
    ballSolver_.setParams(balance_.ball);

    resetScene();

    log::info("game",
              "%s %s initialised (%dx%d, tier=%s)",
              kVersionBanner,
              core::version(),
              cfg.width,
              cfg.height,
              render::tierName(tier_));
    return true;
}

void Game::shutdown() {
    log::info("game",
              "shutting down after %llu ticks",
              static_cast<unsigned long long>(fixedStep_.stats().totalTicks));
    world_.clear();
    scene_.clear();
}

void Game::setTier(render::Tier tier) {
    tier_ = tier;
    governor_.reset(tier);
    report_.tier = tier;
}

void Game::resize(int width, int height) {
    cfg_.width = width;
    cfg_.height = height;
    backend_.resize(width, height);
    input_.setViewport(static_cast<float>(width), static_cast<float>(height));
}

void Game::resetScene() {
    world_.clear();
    scene_.clear();
    collision_.clear();
    ball_ = physics::BallState{};
    ball_.pos = {0.0f, balance_.ball.radius, 0.0f};
    simTime_ = 0.0;
    fixedStep_.reset();

    buildScene();
}

void Game::buildScene() {
    // --- meshes ------------------------------------------------------------
    meshGround_ = scene_.addMesh(
        render::makePlane(balance_.mapLengthM + 6.0f, balance_.mapWidthM, math::Color{1, 1, 1, 1}));
    meshBox_ = scene_.addMesh(render::makeBox(1.0f, 1.0f, 1.0f, math::Color{1, 1, 1, 1}));
    meshSphere_ = scene_.addMesh(render::makeSphere(1.0f, 16, 12, math::Color{1, 1, 1, 1}));
    meshCapsule_ = scene_.addMesh(render::makeCapsule(0.32f, 0.55f, 12, math::Color{1, 1, 1, 1}));
    meshCylinder_ = scene_.addMesh(render::makeCylinder(1.0f, 1.0f, 12, math::Color{1, 1, 1, 1}));

    // --- lighting: sunset key + two real lamps, rest fake -------------------
    auto& key = scene_.keyLight();
    key.direction = Vec3{-0.55f, -0.42f, -0.72f};
    key.color = {1.0f, 0.62f, 0.34f, 1.0f}; // deep golden hour
    key.intensity = 1.45f;

    auto& sky = scene_.sky();
    sky.top = {0.05f, 0.10f, 0.28f, 1.0f};
    sky.horizon = {0.92f, 0.40f, 0.20f, 1.0f};
    sky.ground = {0.09f, 0.08f, 0.09f, 1.0f};
    sky.starAmount = 0.55f;
    sky.sunGlow = 0.55f;
    sky.sunDirection = Vec3{-0.62f, 0.06f, -0.78f};
    sky.sunColor = {1.0f, 0.52f, 0.22f, 1.0f};
    sky.fogDensity = 0.014f;
    sky.fogColor = {0.50f, 0.30f, 0.24f, 1.0f};

    const float halfLen = balance_.mapLengthM * 0.5f;
    const float halfWid = balance_.mapWidthM * 0.5f;
    // Kerb + raised sidewalk: the wall now stands 1.5 m behind the street
    // edge, so lamps, trees and the facade are visible instead of buried
    // inside the block (docs/GDD.md: street width, kerb, sidewalk).
    const float walkOuter = halfWid + 1.5f;

    // --- procedural surface textures (generated once per scene reset) ------
    const int texAsphalt = scene_.addTexture(render::makeAsphaltTexture());
    const int texFacade = scene_.addTexture(render::makeFacadeTexture(256, false));
    const int texFacadeLit = scene_.addTexture(render::makeFacadeTexture(256, true));
    const int texConcrete = scene_.addTexture(render::makeConcreteTexture());

    // --- ground ------------------------------------------------------------
    {
        render::Instance inst;
        inst.meshId = meshGround_;
        inst.xform = Mat4::translation({0.0f, 0.0f, 0.0f});
        inst.material = matTex(texAsphalt, {8.0f, 4.0f}, 0.92f);
        scene_.addInstance(inst);
    }

    // --- side walls (the residential blocks) -------------------------------
    for (int side = 0; side < 2; ++side) {
        const float z = (side == 0 ? -1.0f : 1.0f) * (walkOuter + 1.6f);
        render::Instance inst;
        inst.meshId = meshBox_;
        inst.xform = Mat4::translation({0.0f, 4.0f, z}) * Mat4::scale({halfLen + 2.0f, 4.0f, 1.6f});
        // the lamp side carries warm lit windows, the far side stays dusk-blue
        inst.material = matTex(side == 0 ? texFacadeLit : texFacade, {13.0f, 3.0f}, 0.9f);
        scene_.addInstance(inst);

        // roof + end caps: the window tile must not show on the top and on
        // the short ends of the block (they face down the street)
        render::Instance roof;
        roof.meshId = meshBox_;
        roof.xform =
            Mat4::translation({0.0f, 8.2f, z}) * Mat4::scale({halfLen + 2.1f, 0.22f, 1.7f});
        roof.material = matTex(texConcrete, {13.0f, 1.0f}, 0.95f);
        scene_.addInstance(roof);

        for (int end = 0; end < 2; ++end) {
            const float ex = (end == 0 ? -1.0f : 1.0f) * (halfLen + 2.0f);
            render::Instance cap;
            cap.meshId = meshBox_;
            cap.xform = Mat4::translation({ex, 4.1f, z}) * Mat4::scale({0.18f, 4.1f, 1.72f});
            cap.material = matTex(texConcrete, {1.0f, 3.0f}, 0.95f);
            scene_.addInstance(cap);
        }

        physics::BoxCollider box;
        box.min = {-halfLen - 2.0f, 0.0f, z - 1.6f};
        box.max = {halfLen + 2.0f, 8.0f, z + 1.6f};
        box.surface = physics::Surface::Concrete;
        collision_.add(box);
    }

    // --- kerb + raised sidewalk --------------------------------------------
    for (int side = 0; side < 2; ++side) {
        const float z = (side == 0 ? -1.0f : 1.0f) * (halfWid + 0.75f);
        render::Instance inst;
        inst.meshId = meshBox_;
        inst.xform = Mat4::translation({0.0f, 0.06f, z}) * Mat4::scale({halfLen, 0.06f, 0.75f});
        inst.material = matTex(texConcrete, {16.0f, 1.0f}, 0.95f);
        scene_.addInstance(inst);
    }

    // --- parked cars (obstacles) ------------------------------------------
    // Real CC0 meshes (Kenney's car kit, docs/ASSETS.md §1): read from the
    // vendored .glb when a filesystem exists, from the embedded base64 copy
    // otherwise (the APK has no asset root). The block-out boxes below stay
    // as the fallback so a stripped build still renders a street.
    struct CarProp {
        int meshId = -1;
        float lengthZ = 1.0f; // model extent along its own length axis
        math::Vec3 centre{};
    };
    CarProp props[2];
    {
        const char* modelPath[2] = {"assets/models/sedan.glb", "assets/models/suv.glb"};
        const std::string* embedded[2] = {&render::sedanGlbBase64(), &render::suvGlbBase64()};
        for (int p = 0; p < 2; ++p) {
            render::GlbModel model;
            std::string err;
            if (!render::loadGlb(modelPath[p], model, &err) &&
                !render::loadGlbBase64(*embedded[p], model, &err)) {
                log::warn("scene", "car model unavailable (%s): %s", modelPath[p], err.c_str());
                continue;
            }
            log::info("scene",
                      "car prop %d: %d tris, size (%.2f %.2f %.2f) from %s",
                      p,
                      model.mesh.triangleCount(),
                      static_cast<double>(model.size().x),
                      static_cast<double>(model.size().y),
                      static_cast<double>(model.size().z),
                      modelPath[p]);
            props[p].lengthZ = math::maxf(model.size().z, 0.1f);
            props[p].centre = model.center();
            props[p].meshId = scene_.addMesh(std::move(model.mesh));
        }
    }

    const float carX[3] = {-8.0f, -1.5f, 7.5f};
    const float carZ[3] = {halfWid - 1.3f, halfWid - 1.25f, halfWid - 1.35f};
    const math::Color carColor[3] = {
        {0.10f, 0.11f, 0.13f, 1.0f},
        {0.55f, 0.56f, 0.58f, 1.0f},
        {0.86f, 0.86f, 0.84f, 1.0f},
    };
    for (int i = 0; i < 3; ++i) {
        const CarProp& prop = props[i == 1 ? 1 : 0];
        const bool useMesh = prop.meshId >= 0;

        render::Instance inst;
        if (useMesh) {
            // Fit the model's length (local +Z) into a 3.2 m parking box and
            // turn it so the length lies along the street (local +Z -> +X).
            const float s = 3.2f / prop.lengthZ;
            inst.meshId = prop.meshId;
            inst.xform = Mat4::translation({carX[i], 0.0f, carZ[i]}) *
                         Mat4::rotationY(math::kPi * 0.5f) * Mat4::scale({s, s, s}) *
                         Mat4::translation({-prop.centre.x, 0.0f, -prop.centre.z});
        } else {
            inst.meshId = meshBox_;
            inst.xform =
                Mat4::translation({carX[i], 0.68f, carZ[i]}) * Mat4::scale({2.1f, 0.68f, 0.85f});
        }
        inst.material = matSolid(carColor[i], 0.35f);
        inst.blobShadowRadius = 2.2f;
        scene_.addInstance(inst);

        if (!useMesh) {
            // cabin, block-out fallback only
            render::Instance cab;
            cab.meshId = meshBox_;
            cab.xform = Mat4::translation({carX[i] - 0.2f, 1.55f, carZ[i]}) *
                        Mat4::scale({1.1f, 0.32f, 0.78f});
            cab.material = matSolid(math::Color{0.12f, 0.14f, 0.16f, 1.0f}, 0.15f);
            scene_.addInstance(cab);
        }

        physics::BoxCollider box;
        if (useMesh) {
            // matches the imported mesh: 3.2 x 1.9 x 1.7 m
            box.min = {carX[i] - 1.6f, 0.0f, carZ[i] - 0.95f};
            box.max = {carX[i] + 1.6f, 1.7f, carZ[i] + 0.95f};
        } else {
            box.min = {carX[i] - 2.1f, 0.0f, carZ[i] - 0.9f};
            box.max = {carX[i] + 2.1f, 1.9f, carZ[i] + 0.9f};
        }
        box.surface = physics::Surface::MetalCar;
        collision_.add(box);
    }

    // --- street lamps ------------------------------------------------------
    const float lampX[3] = {-10.0f, 0.5f, 10.5f};
    for (int i = 0; i < 3; ++i) {
        const float z = -(halfWid + 0.75f); // centre of the sidewalk
        render::Instance pole;
        pole.meshId = meshCylinder_;
        pole.xform = Mat4::translation({lampX[i], 2.6f, z}) * Mat4::scale({0.09f, 2.6f, 0.09f});
        pole.material = matSolid(math::Color{0.16f, 0.16f, 0.17f, 1.0f}, 0.6f);
        scene_.addInstance(pole);

        render::Instance globe;
        globe.meshId = meshSphere_;
        globe.xform = Mat4::translation({lampX[i], 5.3f, z}) * Mat4::scale({0.34f, 0.34f, 0.34f});
        globe.material = matEmissive(math::Color{1.0f, 0.62f, 0.22f, 1.0f}, 3.4f);
        scene_.addInstance(globe);

        physics::BoxCollider box;
        box.min = {lampX[i] - 0.15f, 0.0f, z - 0.15f};
        box.max = {lampX[i] + 0.15f, 5.4f, z + 0.15f};
        box.surface = physics::Surface::MetalCar;
        collision_.add(box);

        // two real point lights, the third is a cheap fake (budget rule)
        auto& pl = scene_.pointLight(i);
        pl.position = {lampX[i], 5.1f, z};
        pl.color = {1.0f, 0.58f, 0.20f, 1.0f};
        pl.intensity = 2.6f;
        pl.radius = 9.5f;
        pl.enabled = true;
        pl.fake = (i == 2);
    }

    // --- trees at the far end (opposite sidewalk, clear of the lamps) ------
    for (int i = 0; i < 2; ++i) {
        const float x = halfLen - 1.0f - static_cast<float>(i) * 3.0f;
        const float z = halfWid + 0.75f;
        render::Instance trunk;
        trunk.meshId = meshCylinder_;
        trunk.xform = Mat4::translation({x, 1.4f, z}) * Mat4::scale({0.18f, 1.4f, 0.18f});
        trunk.material = matSolid(math::Color{0.28f, 0.22f, 0.16f, 1.0f}, 0.95f);
        scene_.addInstance(trunk);

        render::Instance canopy;
        canopy.meshId = meshSphere_;
        canopy.xform = Mat4::translation({x, 3.3f, z}) * Mat4::scale({1.7f, 1.5f, 1.7f});
        canopy.material = matSolid(math::Color{0.36f, 0.44f, 0.18f, 1.0f}, 0.95f);
        scene_.addInstance(canopy);
    }

    // --- player capsule ----------------------------------------------------
    playerEntity_ = static_cast<int>(world_.create());
    {
        const auto e = static_cast<ecs::Entity>(playerEntity_);
        auto& t = world_.transform();
        t.px[e] = -4.0f;
        t.py[e] = 0.0f;
        t.pz[e] = 0.0f;
        t.yaw[e] = 0.0f;
        auto& b = world_.body();
        b.kind[e] = ecs::BodyKind::Capsule;
        b.radius[e] = locoParams_.capsuleRadius;
        b.height[e] = 1.7f;
        b.invMass[e] = 1.0f;
        auto& st = world_.stamina();
        st.max[e] = locoParams_.staminaMax;
        st.value[e] = locoParams_.staminaMax;
        auto& stats = world_.stats();
        stats.pace[e] = 78;
        stats.dribbling[e] = 71;
        world_.team().team[e] = ecs::Team::Home;
    }
    {
        render::Instance inst;
        inst.meshId = meshCapsule_;
        inst.material = matSolid(math::Color{0.85f, 0.78f, 0.66f, 1.0f}, 0.75f);
        inst.blobShadowRadius = 0.6f;
        scene_.addInstance(inst);
    }

    // --- ball --------------------------------------------------------------
    // The ball lives in the physics solver as the authority; it also gets an
    // ECS row so the world hash, debug overlay and event stream see it.
    ballEntity_ = static_cast<int>(world_.create());
    {
        const auto e = static_cast<ecs::Entity>(ballEntity_);
        auto& t = world_.transform();
        t.px[e] = ball_.pos.x;
        t.py[e] = ball_.pos.y;
        t.pz[e] = ball_.pos.z;
        auto& b = world_.body();
        b.kind[e] = ecs::BodyKind::Sphere;
        b.radius[e] = balance_.ball.radius;
        b.invMass[e] = 1.0f;
        world_.team().team[e] = ecs::Team::None;
    }
    {
        render::Instance inst;
        inst.meshId = meshSphere_;
        inst.material = matSolid(math::Color{0.92f, 0.92f, 0.90f, 1.0f}, 0.55f);
        inst.blobShadowRadius = 0.25f;
        scene_.addInstance(inst);
    }

    // --- goal stones: two per end, the GDD's goalposts ---------------------
    for (int end = 0; end < 2; ++end) {
        const float x = (end == 0 ? -1.0f : 1.0f) * (halfLen - 0.4f);
        for (int side = 0; side < 2; ++side) {
            const float z = (side == 0 ? -1.0f : 1.0f) * (balance_.goalWidthM * 0.5f);
            render::Instance inst;
            inst.meshId = meshBox_;
            inst.xform = Mat4::translation({x, 0.22f, z}) * Mat4::scale({0.26f, 0.22f, 0.34f});
            inst.material = matTex(texConcrete, {1.0f, 1.0f}, 0.95f);
            inst.blobShadowRadius = 0.5f;
            scene_.addInstance(inst);

            physics::BoxCollider box;
            box.min = {x - 0.26f, 0.0f, z - 0.34f};
            box.max = {x + 0.26f, 0.44f, z + 0.34f};
            box.surface = physics::Surface::Concrete;
            collision_.add(box);
        }
    }

    // collision bounds of the street itself
    collision_.minX = -halfLen;
    collision_.maxX = halfLen;
    collision_.minZ = -halfWid;
    collision_.maxZ = halfWid;
    collision_.ground = physics::Surface::Asphalt;
    collision_.lostHeight = 14.0f;
}

void Game::touchDown(int fingerId, float x, float y) {
    input_.touchDown(fingerId, x, y, static_cast<float>(simTime_));
}
void Game::touchMove(int fingerId, float x, float y) {
    input_.touchMove(fingerId, x, y, static_cast<float>(simTime_));
}
void Game::touchUp(int fingerId, float x, float y) {
    input_.touchUp(fingerId, x, y, static_cast<float>(simTime_));
}
void Game::keyDown(int keycode) {
    input_.keyDown(keycode, static_cast<float>(simTime_));
}
void Game::keyUp(int keycode) {
    input_.keyUp(keycode, static_cast<float>(simTime_));
}
void Game::setGamepadMove(float x, float y) {
    input_.gamepadMove(x, y);
}

void Game::simulate(double dt) {
    HOMTI_SCOPE(profiler::Timer::Sim);

    world_.beginInterpolation();
    ballPrev_ = ball_;

    // contextual buttons: ball near head / near feet of the controlled player
    const auto e = static_cast<ecs::Entity>(playerEntity_);
    const auto& t = world_.transform();
    const Vec3 playerPos{t.px[e], t.py[e], t.pz[e]};
    const float ballDist = (ball_.pos - playerPos).length();
    const bool nearFeet = ballDist < 1.2f && ball_.pos.y < 1.0f;
    const bool nearHead = ballDist < 1.6f && ball_.pos.y >= 1.0f && ball_.pos.y < 2.4f;

    const input::PlayerCommand cmd =
        input_.buildCommand(static_cast<float>(simTime_), nearHead, nearFeet);

    character::MoveIntent intent;
    intent.move = cmd.move;
    intent.sprint = cmd.sprint;
    character::stepLocomotion(world_, static_cast<float>(dt), locoParams_, intent, playerEntity_);

    // Phase 1 ball interaction: physical contact pushes the ball (Phase 3
    // replaces this with the full possession / first-touch model).
    {
        auto& tv = world_.transform();
        auto& vel = world_.velocity();
        const Vec3 pp{tv.px[playerEntity_], tv.py[playerEntity_], tv.pz[playerEntity_]};
        Vec3 delta = ball_.pos - pp;
        delta.y = 0.0f;
        const float d = delta.length();
        const float reach = locoParams_.capsuleRadius + balance_.ball.radius + 0.05f;
        if (d < reach && d > 1e-4f && !ball_.asleep) {
            const Vec2 mv{vel.vx[playerEntity_], vel.vz[playerEntity_]};
            const float playerSpeed = mv.length();
            if (playerSpeed > 0.4f) {
                const Vec3 pushDir =
                    (delta.normalized() * 0.55f + Vec3{mv.x, 0.0f, mv.y}.normalized() * 0.45f)
                        .normalized();
                ballSolver_.kick(
                    ball_, pushDir, math::clampf(playerSpeed * 0.9f, 1.0f, 12.0f), 0.0f, 0.0f);
                ecs::Event ev;
                ev.type = ecs::EventType::BallKick;
                ev.a = playerEntity_;
                ev.pos[0] = ball_.pos.x;
                ev.pos[1] = ball_.pos.y;
                ev.pos[2] = ball_.pos.z;
                ev.power = playerSpeed;
                ev.time = static_cast<float>(simTime_);
                world_.emit(ev);
            } else {
                // walk into a resting ball: nudge it along
                ball_.asleep = false;
                ball_.vel += delta.normalized() * 0.6f;
            }
        }
    }

    {
        HOMTI_SCOPE(profiler::Timer::Physics);
        physics::ImpactSink impacts;
        ballSolver_.step(ball_, static_cast<float>(dt), collision_, impacts, ballRng_);
        for (int i = 0; i < impacts.count(); ++i) {
            const physics::BallImpact& imp = impacts.at(i);
            if (imp.kind == physics::BallImpact::Kind::Lost)
                continue;
            ecs::Event ev;
            ev.type = imp.kind == physics::BallImpact::Kind::HitBox ? ecs::EventType::BallHitObject
                                                                    : ecs::EventType::BallBounce;
            ev.surface = static_cast<std::uint8_t>(imp.surface);
            ev.power = imp.speed;
            ev.pos[0] = imp.point.x;
            ev.pos[1] = imp.point.y;
            ev.pos[2] = imp.point.z;
            ev.time = static_cast<float>(simTime_);
            world_.emit(ev);
        }
    }

    // mirror the solver state into the ECS row (transform + velocity)
    if (ballEntity_ >= 0) {
        const auto be = static_cast<ecs::Entity>(ballEntity_);
        auto& bt = world_.transform();
        bt.prevPx[be] = bt.px[be];
        bt.prevPy[be] = bt.py[be];
        bt.prevPz[be] = bt.pz[be];
        bt.px[be] = ball_.pos.x;
        bt.py[be] = ball_.pos.y;
        bt.pz[be] = ball_.pos.z;
        auto& bv = world_.velocity();
        bv.vx[be] = ball_.vel.x;
        bv.vy[be] = ball_.vel.y;
        bv.vz[be] = ball_.vel.z;
    }

    // camera: broadcast follow of the ball with look-ahead
    {
        const Vec3 focus{ball_.pos.x, math::maxf(ball_.pos.y, 0.11f), ball_.pos.z};
        camera_.update(focus, ball_.vel, static_cast<float>(dt), &collision_, false);
    }

    simTime_ += dt;
}

void Game::update(double frameDt) {
    HOMTI_SCOPE(profiler::Timer::Frame);
    const auto frameStart = profiler::nowNs();

    {
        HOMTI_SCOPE(profiler::Timer::Input);
        input_.beginFrame(static_cast<float>(simTime_));
    }

    const int steps = fixedStep_.advance(frameDt, [this](double dt) { simulate(dt); });

    renderFrame(static_cast<float>(fixedStep_.alpha()));

    const auto frameEnd = profiler::nowNs();
    const float frameMs = static_cast<float>(frameEnd - frameStart) / 1.0e6f;
    report_.frameMs = frameMs;
    if (frameMs > 0.0001f) {
        const float inst = 1000.0f / frameMs;
        fpsEma_ = fpsEma_ * 0.9f + inst * 0.1f;
    }
    report_.fps = fpsEma_;
    report_.simSteps = steps;
    report_.droppedTicks = fixedStep_.stats().droppedTicks;

    // quality governor
    const float targetMs = governor_.state().tier == render::Tier::Low ? 33.333f : 16.666f;
    if (governor_.update(frameMs, targetMs)) {
        tier_ = governor_.state().tier;
    }

    renderClock_ += frameDt;
}

void Game::stepOnly(int ticks) {
    for (int i = 0; i < ticks; ++i) {
        fixedStep_.advance(fixedStep_.tickDt(), [this](double dt) { simulate(dt); });
    }
    refreshReport();
}

void Game::renderFrame(float /*alpha*/) {
    HOMTI_SCOPE(profiler::Timer::Render);

    backend_.beginFrame(camera_, scene_);

    // dynamic instances follow the interpolated simulation state
    const auto e = static_cast<ecs::Entity>(playerEntity_);
    const auto& t = world_.transform();
    const float px = t.prevPx[e] + (t.px[e] - t.prevPx[e]);
    const float py = t.prevPy[e] + (t.py[e] - t.prevPy[e]);
    const float pz = t.prevPz[e] + (t.pz[e] - t.prevPz[e]);
    const float yaw = t.prevYaw[e] + math::angleDelta(t.prevYaw[e], t.yaw[e]);

    const float bpx = ballPrev_.pos.x + (ball_.pos.x - ballPrev_.pos.x);
    const float bpy = ballPrev_.pos.y + (ball_.pos.y - ballPrev_.pos.y);
    const float bpz = ballPrev_.pos.z + (ball_.pos.z - ballPrev_.pos.z);

    auto& instances = scene_.instances();
    if (!instances.empty()) {
        // last two instances are the player capsule and the ball
        render::Instance& playerInst = instances[instances.size() - 2];
        playerInst.xform = Mat4::translation({px, py + 0.95f, pz}) * Mat4::rotationY(-yaw);
        playerInst.visible = true;

        render::Instance& ballInst = instances[instances.size() - 1];
        ballInst.xform =
            Mat4::translation({bpx, bpy, bpz}) *
            Mat4::scale({balance_.ball.radius, balance_.ball.radius, balance_.ball.radius});
        ballInst.visible = true;
    }

    for (const render::Instance& inst : scene_.instances()) {
        if (!inst.visible || inst.meshId < 0)
            continue;
        const render::Mesh* mesh = scene_.mesh(inst.meshId);
        if (mesh == nullptr)
            continue;
        backend_.draw(*mesh, inst.xform, inst.material);
    }

    // blob shadows (Low tier has no real shadows; they also read better here)
    for (const render::Instance& inst : scene_.instances()) {
        if (inst.blobShadowRadius <= 0.0f)
            continue;
        // only draw under dynamic objects and cars: approximate by their origin
        const math::Vec3 origin = inst.xform.transformPoint({0.0f, 0.0f, 0.0f});
        backend_.drawBlobShadow(origin.x, origin.z, inst.blobShadowRadius, 1.0f);
    }

    backend_.endFrame();

    if (cfg_.enableOverlay)
        drawOverlay();

    const render::RenderStats& rs = backend_.stats();
    report_.drawCalls = rs.drawCalls;
    report_.triangles = rs.triangles;
    report_.pixelsShaded = rs.pixelsShaded;
    report_.renderMs = rs.gpuLikeMs;
    refreshReport();
}

/// Simulation-side half of the frame report: refreshed every tick as well as
/// every rendered frame so `stepOnly()` reports honest numbers.
void Game::refreshReport() {
    report_.simMs = static_cast<float>(profiler::snapshot(profiler::Timer::Sim).meanMs);
    report_.tier = governor_.state().tier;
    report_.resolutionScale = governor_.state().resolutionScale;
    report_.aliveEntities = world_.count();
    report_.ballSpeed = ball_.vel.length();
    report_.playerSpeed = 0.0f;
    if (playerEntity_ >= 0) {
        const auto& vel = world_.velocity();
        report_.playerSpeed = std::sqrt(vel.vx[playerEntity_] * vel.vx[playerEntity_] +
                                        vel.vz[playerEntity_] * vel.vz[playerEntity_]);
    }
    report_.stateHash = world_.stateHash();
    report_.memoryBytes = memory::currentRSSBytes();
    report_.peakMemoryBytes = memory::peakRSSBytes();
}

void Game::drawOverlay() {
    char line[192];
    const math::Color fg{1.0f, 0.95f, 0.85f, 0.95f};
    const math::Color dim{0.85f, 0.85f, 0.85f, 0.7f};
    const math::Color panel{0.0f, 0.0f, 0.0f, 0.45f};

    // panel wide enough for the longest line (fps/timing row at scale 2),
    // but never wider than the framebuffer itself
    const int panelW = cfg_.width > 0 ? (cfg_.width - 16 < 910 ? cfg_.width - 16 : 910) : 910;
    backend_.drawRect(8, 8, panelW, 120, panel);

    std::snprintf(line,
                  sizeof(line),
                  "%s %s  tier=%s  scale=%.2f",
                  kVersionBanner,
                  core::version(),
                  render::tierName(report_.tier),
                  static_cast<double>(report_.resolutionScale));
    backend_.drawText(16, 14, 2, fg, line);

    std::snprintf(line,
                  sizeof(line),
                  "fps %5.1f   frame %5.2f ms   sim %4.2f ms   render %5.2f ms",
                  static_cast<double>(report_.fps),
                  static_cast<double>(report_.frameMs),
                  static_cast<double>(report_.simMs),
                  static_cast<double>(report_.renderMs));
    backend_.drawText(16, 36, 2, dim, line);

    std::snprintf(line,
                  sizeof(line),
                  "draws %3d   tris %6d   ents %2d   dropped %llu   steps %d",
                  report_.drawCalls,
                  report_.triangles,
                  report_.aliveEntities,
                  static_cast<unsigned long long>(report_.droppedTicks),
                  report_.simSteps);
    backend_.drawText(16, 58, 2, dim, line);

    std::snprintf(line,
                  sizeof(line),
                  "ball %5.2f m/s   player %5.2f m/s   hash 0x%016llx",
                  static_cast<double>(report_.ballSpeed),
                  static_cast<double>(report_.playerSpeed),
                  static_cast<unsigned long long>(report_.stateHash));
    backend_.drawText(16, 80, 2, dim, line);

    char memNow[32];
    char memPeak[32];
    memory::formatBytes(report_.memoryBytes, memNow, sizeof(memNow));
    memory::formatBytes(report_.peakMemoryBytes, memPeak, sizeof(memPeak));
    std::snprintf(line, sizeof(line), "mem %s   peak %s", memNow, memPeak);
    backend_.drawText(16, 102, 2, dim, line);

    // joystick visualisation (bottom-left), mirrors what the thumb feels
    const math::Vec2 origin = input_.stickOrigin();
    const math::Vec2 value = input_.stickValue();
    if (input_.stickActive()) {
        const int cx = static_cast<int>(origin.x);
        const int cy = static_cast<int>(origin.y);
        backend_.drawCircle(cx, cy, 46, math::Color{1.0f, 1.0f, 1.0f, 0.25f}, false);
        backend_.drawCircle(cx + static_cast<int>(value.x * 34.0f),
                            cy + static_cast<int>(value.y * 34.0f),
                            16,
                            math::Color{1.0f, 0.85f, 0.3f, 0.7f},
                            true);
    }
}

bool Game::screenshot(const std::string& path) {
    return backend_.savePng(path);
}

} // namespace homti::game
