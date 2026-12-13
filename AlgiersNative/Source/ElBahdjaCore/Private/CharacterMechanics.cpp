#include "CharacterMechanics.h"

namespace ElBahdja::Core
{

HeroControllerCore::HeroControllerCore()
{
    smokeParticles_.reserve(kMaxSmokeParticles);
    shellCasings_.reserve(kMaxShellCasings);
}

void HeroControllerCore::Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world)
{
    state_ = HeroState{};
    state_.position = {pos.x, world.SampleTerrainHeight(pos.x, pos.z), pos.z};
    state_.yawRad = yawRad;
    state_.grounded = true;
    state_.jumpBufferTimerS = 0.0f;
    state_.coyoteTimerS = 0.10f;
    state_.landingImpactMs = 0.0f;
    jumpButtonWasDown_ = false;
    smokeParticles_.clear();
    shellCasings_.clear();
    passiveSmokeAccum_ = 0.0f;
    exhaleSmokeAccum_ = 0.0f;
    simTimeS_ = 0.0f;
}

void HeroControllerCore::BeginMountVehicle(int vehicleId, bool isTMAX)
{
    state_.activeVehicleId = vehicleId;
    state_.mode = isTMAX ? LocomotionMode::RidingTMAX : LocomotionMode::DrivingCar;
    state_.mountBlend01 = 0.0f;
    state_.velocity = {0.0f, 0.0f, 0.0f};
    // Holster pistol while steering TMAX/car, keep cigarette allowed while cruising!
    if (state_.arsenal.activeSlot != WeaponSlot::Unarmed)
    {
        state_.arsenal.activeSlot = WeaponSlot::Unarmed;
        state_.arsenal.krondariBladeOpen01 = 0.0f;
        state_.arsenal.isAimingADS = false;
    }
}

void HeroControllerCore::BeginDismountVehicle(const Vec3& exitPos, const AlgiersWorldData& world)
{
    bool collided = false;
    Vec3 safe = world.ResolveStaticCollisionsXZ(exitPos, state_.capsuleRadiusM, collided);
    safe.y = world.SampleTerrainHeight(safe.x, safe.z);
    state_.position = safe;
    state_.velocity = {0.0f, 0.0f, 0.0f};
    state_.activeVehicleId = -1;
    state_.mode = LocomotionMode::Idle;
    state_.grounded = true;
    state_.mountBlend01 = 0.0f;
}

void HeroControllerCore::Step(const HeroInput& input, const AlgiersWorldData& world, float dt,
                              SmokingEvents& outSmokeEvents, CombatEvents& outCombatEvents)
{
    outSmokeEvents = SmokingEvents{};
    outCombatEvents = CombatEvents{};
    // v15.0.0: allow up to 0.12s real dt, substepped <= 0.016s (60+ Hz swept collision -> ZERO wall/ground tunneling!)
    const float totalDt = Clamp(dt, 0.0f, 0.12f);
    if (totalDt <= 1e-6f) return;
    const bool jumpEdge = input.jumpPressed && !jumpButtonWasDown_;
    jumpButtonWasDown_ = input.jumpPressed;
    state_.landingImpactMs = 0.0f;
    const int substeps = std::max(1, std::min(8, static_cast<int>(std::ceil(totalDt / 0.0167f))));
    const float h = totalDt / static_cast<float>(substeps);

    for (int s = 0; s < substeps; ++s)
    {
        simTimeS_ += h;
        HeroInput stepIn = input;
        stepIn.jumpPressed = (s == 0) && jumpEdge;

        if (state_.mode == LocomotionMode::RidingTMAX || state_.mode == LocomotionMode::DrivingCar)
        {
            state_.mountBlend01 = Clamp(state_.mountBlend01 + h * 3.8f, 0.0f, 1.0f);
        }
        else
        {
            UpdateLocomotion(stepIn, world, h);
            if (state_.swimming)
            {
                // Keep firearms and melee stowed while in the water; combat resumes on land.
                state_.arsenal.activeSlot = WeaponSlot::Unarmed;
                state_.arsenal.pendingSlot = WeaponSlot::Unarmed;
                state_.arsenal.actionState = WeaponActionState::Ready;
                state_.arsenal.isAimingADS = false;
                state_.arsenal.adsBlend01 = 0.0f;
                state_.arsenal.krondariBladeOpen01 = 0.0f;
            }
            else
            {
                UpdateArsenal(stepIn, world, h, outCombatEvents);
            }
        }

        // Player can smoke both on foot and smoothly while chilling beside/cruising
        UpdateSmoking(stepIn, world, h, outSmokeEvents);
        UpdateSmokeParticles(h);
        UpdateShellCasings(world, h, outCombatEvents);
    }
}

void HeroControllerCore::UpdateLocomotion(const HeroInput& input, const AlgiersWorldData& world, float dt)
{
    // The central Corniche gate opens onto a shallow, bounded swimming channel.
    state_.swimming = std::abs(state_.position.x) <= 8.0f && state_.position.z < -380.0f;
    const Vec3 camFwd{std::sin(input.cameraYawRad), 0.0f, -std::cos(input.cameraYawRad)};
    const Vec3 camRight{std::cos(input.cameraYawRad), 0.0f, std::sin(input.cameraYawRad)};
    Vec3 wishDir = camFwd * input.moveForward + camRight * input.moveRight;
    const float wishMag = std::min(wishDir.Length(), 1.0f);
    if (wishMag > 1e-4f) wishDir = wishDir.Normalized();

    // v18.0.0: Silky AAA GTA/RDR2-fluid locomotion speeds & responsive analog turn curve!
    const bool canSprint = !state_.swimming && input.sprint && !input.crouch && !state_.arsenal.isAimingADS && state_.stamina > 5.0f && wishMag > 0.20f;
    float maxSpeed = state_.swimming ? 2.35f : 4.55f; // Controlled strokes in water; agile street jog on land
    if (state_.swimming && input.sprint) maxSpeed = 3.35f;
    else if (!state_.swimming && input.crouch)                    maxSpeed = 2.38f;
    else if (!state_.swimming && state_.arsenal.isAimingADS)      maxSpeed = 2.65f;
    else if (canSprint)                                            maxSpeed = 7.95f; // Crisp athletic sprint
    else if (!state_.swimming && wishMag < 0.52f)                 maxSpeed = 2.15f; // Realistic unhurried street walk

    // Stamina drain / generous recovery
    if (canSprint)
    {
        state_.stamina = std::max(0.0f, state_.stamina - 11.5f * dt);
    }
    else
    {
        const float regen = 26.0f * (1.0f - 0.10f * state_.smoking.calmFocusBuff01);
        state_.stamina = std::min(100.0f, state_.stamina + regen * dt);
    }

    const Vec3 targetVelXZ = wishDir * (maxSpeed * wishMag);
    // v22.1: Keep airborne momentum; steering remains possible but cannot instantly redirect a jump.
    // Grounded starts/pivots still use a responsive acceleration curve without robotic snapping.
    const float curSpdXZ = std::hypot(state_.velocity.x, state_.velocity.z);
    float accelRate = state_.grounded ? 4.8f : 1.65f;
    if (state_.grounded)
    {
        if (wishMag > 0.08f)
        {
            const float align = (curSpdXZ > 0.4f)
                ? ((state_.velocity.x * wishDir.x + state_.velocity.z * wishDir.z) / curSpdXZ)
                : 1.0f;
            accelRate = (align < 0.15f) ? 9.8f : (canSprint ? 11.4f : 12.6f);
        }
        else
        {
            accelRate = 13.8f; // Natural 2-step deceleration settle
        }
    }
    state_.velocity.x = ExpDecay(state_.velocity.x, targetVelXZ.x, accelRate, dt);
    state_.velocity.z = ExpDecay(state_.velocity.z, targetVelXZ.z, accelRate, dt);

    // Frame-rate-independent exponential heading rotation toward travel direction (or camera forward while ADS / attacking)
    if (state_.arsenal.isAimingADS || state_.arsenal.actionState == WeaponActionState::Firing)
    {
        float diff = input.cameraYawRad - state_.yawRad;
        while (diff >  kPi) diff -= kTwoPi;
        while (diff < -kPi) diff += kTwoPi;
        const float kRot = 1.0f - std::exp(-18.0f * dt);
        state_.yawRad += diff * kRot;
    }
    else if (wishMag > 0.06f)
    {
        const float targetYaw = std::atan2(wishDir.x, -wishDir.z);
        float diff = targetYaw - state_.yawRad;
        while (diff >  kPi) diff -= kTwoPi;
        while (diff < -kPi) diff += kTwoPi;
        const float turnRate = canSprint ? 10.8f : ((wishMag > 0.65f) ? 12.2f : 9.4f);
        const float kRot = 1.0f - std::exp(-turnRate * dt);
        state_.yawRad += diff * kRot;
    }

    // Small input buffer + coyote window make a deliberate tap reliable without sticky auto-hop.
    // The press is edge-triggered in Step(), so holding the button through landing cannot chain jumps.
    state_.coyoteTimerS = state_.grounded
        ? 0.105f
        : std::max(0.0f, state_.coyoteTimerS - dt);
    state_.jumpBufferTimerS = input.jumpPressed
        ? 0.12f
        : std::max(0.0f, state_.jumpBufferTimerS - dt);
    if (!state_.swimming && state_.jumpBufferTimerS > 0.0f && state_.coyoteTimerS > 0.0f && !input.crouch)
    {
        // 4.65 m/s with the gravity below gives a controlled ~0.75 m hop and a soft, believable arc.
        state_.velocity.y = 4.65f;
        state_.grounded = false;
        state_.jumpBufferTimerS = 0.0f;
        state_.coyoteTimerS = 0.0f;
        state_.mode = LocomotionMode::Jumping;
    }

    // Gravity & position update
    if (state_.swimming)
    {
        // Buoyancy settles the capsule at the surface instead of applying gravity through the water.
        state_.grounded = true;
        state_.velocity.y = ExpDecay(state_.velocity.y, 0.0f, 10.0f, dt);
    }
    else if (!state_.grounded)
    {
        state_.velocity.y -= kGravity * 1.45f * dt; // Responsive action-game gravity arc
    }

    // v15.0.0: Recover safely if any coordinate/velocity ever became non-finite
    if (!std::isfinite(state_.position.x) || !std::isfinite(state_.position.y) || !std::isfinite(state_.position.z))
    {
        state_.position = {0.0f, world.SampleTerrainHeight(0.0f, 46.5f), 46.5f};
        state_.velocity = {0.0f, 0.0f, 0.0f};
        state_.grounded = true;
    }

    // Clamp extreme terminal fall speed so player never tunnels past terrain or stairs
    state_.velocity.y = Clamp(state_.velocity.y, -28.0f, 12.0f);

    const Vec3 prevPos = state_.position;
    state_.position.x += state_.velocity.x * dt;
    state_.position.z += state_.velocity.z * dt;
    state_.position.y += state_.velocity.y * dt;

    // Resolve static collisions against buildings, mosques & Maqam Echahid plinths with smooth wall-slide!
    bool hitWall = false;
    const Vec3 pushed = world.ResolveStaticCollisionsXZ(state_.position, state_.capsuleRadiusM, hitWall, true);
    state_.collidedWall = hitWall;
    if (hitWall)
    {
        const Vec3 deltaPush{pushed.x - state_.position.x, 0.0f, pushed.z - state_.position.z};
        const float pushLen = deltaPush.Length();
        if (pushLen > 1e-4f)
        {
            const Vec3 wn = deltaPush * (1.0f / pushLen);
            const float vn = state_.velocity.x * wn.x + state_.velocity.z * wn.z;
            if (vn < 0.0f)
            {
                // Project velocity onto wall tangent -> silky smooth slide with zero corner snag/jitter!
                state_.velocity.x -= wn.x * vn;
                state_.velocity.z -= wn.z * vn;
            }
        }
        state_.position.x = pushed.x;
        state_.position.z = pushed.z;
    }

    // Sample staircase IK height vs terrain heightfield (with finite floor guard!)
    float stairH = 0.0f;
    float stairPitch = 0.0f;
    float terrainY = world.SampleTerrainHeight(state_.position.x, state_.position.z);
    if (!std::isfinite(terrainY))
    {
        state_.position.x = prevPos.x;
        state_.position.z = prevPos.z;
        terrainY = world.SampleTerrainHeight(state_.position.x, state_.position.z);
    }
    float supportY = state_.swimming ? -0.85f : std::max(terrainY, -0.25f);
    state_.onStairs = false;
    if (world.SampleStaircase(state_.position.x, state_.position.z, stairH, stairPitch) &&
        std::isfinite(stairH) && stairH >= terrainY - 0.4f)
    {
        supportY = std::max(supportY, stairH);
        state_.onStairs = true;
        state_.stairPitchRad = ExpDecay(state_.stairPitchRad, stairPitch, 12.0f, dt);
    }
    else
    {
        state_.stairPitchRad = ExpDecay(state_.stairPitchRad, 0.0f, 12.0f, dt);
    }

    // v15.0.0: HARD zero-fall-through floor clamp (works even when jumping uphill or climbing steep Casbah stairs!)
    if (state_.swimming)
    {
        state_.position.y = ExpDecay(state_.position.y, supportY, 4.0f, dt);
        state_.velocity.y = 0.0f;
    }
    if (state_.position.y < supportY)
    {
        if (!state_.grounded && state_.velocity.y < -0.20f)
            state_.landingImpactMs = std::max(state_.landingImpactMs, -state_.velocity.y);
        state_.position.y = supportY;
        if (state_.velocity.y < 0.0f) state_.velocity.y = 0.0f;
        state_.grounded = true;
    }
    else if (state_.swimming)
    {
        state_.grounded = true;
        state_.velocity.y = 0.0f;
    }
    else if (state_.position.y <= supportY + (state_.grounded ? 0.28f : 0.02f) && state_.velocity.y <= 0.12f)
    {
        if (!state_.grounded && state_.velocity.y < -0.20f)
            state_.landingImpactMs = std::max(state_.landingImpactMs, -state_.velocity.y);
        state_.position.y = supportY;
        state_.velocity.y = 0.0f;
        state_.grounded = true;
    }
    else if (state_.position.y > supportY + 0.34f)
    {
        state_.grounded = false;
    }

    state_.speedMs = std::hypot(state_.velocity.x, state_.velocity.z);
    if (state_.grounded && state_.speedMs > 0.15f)
    {
        state_.walkCyclePhase += state_.speedMs * 2.15f * dt;
        if (state_.walkCyclePhase > kTwoPi) state_.walkCyclePhase -= kTwoPi;
    }

    // Mode classification for animation blueprint state machine
    if (state_.swimming)
        state_.mode = LocomotionMode::Swimming;
    else if (!state_.grounded)
        state_.mode = (state_.velocity.y > 0.2f) ? LocomotionMode::Jumping : LocomotionMode::Falling;
    else if (input.crouch)
        state_.mode = LocomotionMode::Crouching;
    else if (state_.speedMs < 0.18f)
        state_.mode = LocomotionMode::Idle;
    else if (state_.onStairs)
        state_.mode = LocomotionMode::ClimbingStairs;
    else if (state_.speedMs > 5.0f)
        state_.mode = LocomotionMode::Sprinting;
    else if (state_.speedMs > 2.4f)
        state_.mode = LocomotionMode::Jogging;
    else
        state_.mode = LocomotionMode::Walking;
}

void HeroControllerCore::UpdateSmoking(const HeroInput& input, const AlgiersWorldData& world, float dt, SmokingEvents& ev)
{
    auto& sm = state_.smoking;
    const Vec3 fwd{std::sin(state_.yawRad), 0.0f, -std::cos(state_.yawRad)};
    const Vec3 right{std::cos(state_.yawRad), 0.0f, std::sin(state_.yawRad)};
    const float eyeOffset = (state_.mode == LocomotionMode::Crouching) ? 1.16f : 1.56f;

    sm.mouthWorldPos = state_.position + Vec3{0.0f, eyeOffset, 0.0f} + fwd * 0.16f;
    // Tip tracks hand beside waist when idle holding, or near mouth during lighting/inhale
    const bool nearMouth = (sm.state == SmokingState::LightingTip || sm.state == SmokingState::Inhaling);
    sm.tipWorldPos = nearMouth
        ? (sm.mouthWorldPos + fwd * (0.045f + 0.045f * sm.cigaretteRemaining) + right * 0.015f)
        : (state_.position + Vec3{0.0f, eyeOffset - 0.34f, 0.0f} + fwd * 0.28f + right * 0.24f);

    if (input.toggleSmoke)
    {
        if (sm.state == SmokingState::None && sm.cigarettesInPack > 0)
        {
            sm.cigarettesInPack--;
            sm.cigaretteRemaining = 1.0f;
            sm.state = SmokingState::DrawingCigarette;
            sm.stateTimerS = 0.0f;
        }
        else if (sm.state == SmokingState::IdleHolding || sm.state == SmokingState::Exhaling)
        {
            sm.state = SmokingState::FlickingButt;
            sm.stateTimerS = 0.0f;
        }
    }

    sm.stateTimerS += dt;
    sm.lighterFlame01 = ExpDecay(sm.lighterFlame01, 0.0f, 16.0f, dt);

    switch (sm.state)
    {
    case SmokingState::None:
        sm.emberGlow01 = 0.0f;
        sm.calmFocusBuff01 = ExpDecay(sm.calmFocusBuff01, 0.0f, 0.04f, dt);
        break;

    case SmokingState::DrawingCigarette:
        if (sm.stateTimerS >= 0.55f)
        {
            sm.state = SmokingState::FlickingLighter;
            sm.stateTimerS = 0.0f;
            ev.lighterSparkTriggered = true;
        }
        break;

    case SmokingState::FlickingLighter:
        sm.lighterFlame01 = Smoothstep(0.10f, 0.22f, sm.stateTimerS);
        if (sm.stateTimerS >= 0.38f)
        {
            sm.state = SmokingState::LightingTip;
            sm.stateTimerS = 0.0f;
            ev.lighterFlameIgnited = true;
            ev.inhaleStarted = true;
        }
        break;

    case SmokingState::LightingTip:
        sm.lighterFlame01 = 0.85f + 0.15f * std::sin(simTimeS_ * 42.0f);
        sm.emberGlow01 = Smoothstep(0.0f, 0.9f, sm.stateTimerS);
        sm.cigaretteRemaining = std::max(0.0f, sm.cigaretteRemaining - 0.025f * dt);
        if (sm.stateTimerS >= 1.05f)
        {
            sm.state = SmokingState::Exhaling;
            sm.stateTimerS = 0.0f;
            sm.exhalePlumeTimerS = 1.45f;
            sm.calmFocusBuff01 = std::min(1.0f, sm.calmFocusBuff01 + 0.25f);
            ev.exhaleStarted = true;
        }
        break;

    case SmokingState::IdleHolding:
        sm.emberGlow01 = ExpDecay(sm.emberGlow01, 0.28f + 0.04f * std::sin(simTimeS_ * 5.0f), 4.0f, dt);
        sm.cigaretteRemaining -= 0.0085f * dt; // Slow natural burn (~2 min full cigarette)
        if (input.takePuffPressed)
        {
            sm.state = SmokingState::Inhaling;
            sm.stateTimerS = 0.0f;
            ev.inhaleStarted = true;
        }
        else if (sm.cigaretteRemaining <= 0.05f)
        {
            sm.state = SmokingState::FlickingButt;
            sm.stateTimerS = 0.0f;
        }
        break;

    case SmokingState::Inhaling:
        // Bright orange-red glowing ember peak while taking a drag!
        sm.emberGlow01 = ExpDecay(sm.emberGlow01, 1.0f, 8.0f, dt);
        sm.cigaretteRemaining = std::max(0.0f, sm.cigaretteRemaining - 0.055f * dt);
        if (sm.stateTimerS >= 1.15f)
        {
            sm.state = SmokingState::Exhaling;
            sm.stateTimerS = 0.0f;
            sm.exhalePlumeTimerS = 1.65f;
            sm.calmFocusBuff01 = std::min(1.0f, sm.calmFocusBuff01 + 0.20f);
            ev.exhaleStarted = true;
        }
        break;

    case SmokingState::Exhaling:
        sm.emberGlow01 = ExpDecay(sm.emberGlow01, 0.35f, 3.0f, dt);
        sm.exhalePlumeTimerS = std::max(0.0f, sm.exhalePlumeTimerS - dt);
        exhaleSmokeAccum_ += dt * 36.0f; // Rich dense 3D mouth cloud
        while (exhaleSmokeAccum_ >= 1.0f)
        {
            exhaleSmokeAccum_ -= 1.0f;
            const Vec3 spread{rng_.Range(-0.18f, 0.18f), rng_.Range(0.05f, 0.24f), rng_.Range(-0.18f, 0.18f)};
            const Vec3 plumeVel = state_.velocity * 0.25f + fwd * rng_.Range(0.75f, 1.35f) + spread;
            SpawnSmokeParticle(sm.mouthWorldPos, plumeVel, true);
        }
        if (sm.exhalePlumeTimerS <= 0.0f)
        {
            sm.state = (sm.cigaretteRemaining <= 0.05f) ? SmokingState::FlickingButt : SmokingState::IdleHolding;
            sm.stateTimerS = 0.0f;
        }
        break;

    case SmokingState::FlickingButt:
        if (sm.stateTimerS >= 0.25f && !sm.buttActive)
        {
            sm.buttActive = true;
            sm.buttPos = sm.tipWorldPos;
            sm.buttVel = state_.velocity + fwd * 3.8f + right * 1.1f + Vec3{0.0f, 1.4f, 0.0f};
            sm.cigaretteRemaining = 0.0f;
            sm.emberGlow01 = 0.0f;
            ev.buttFlicked = true;
        }
        if (sm.stateTimerS >= 0.45f)
        {
            sm.state = SmokingState::None;
            sm.stateTimerS = 0.0f;
        }
        break;
    }

    // Continuous thin rising blue-white smoke ribbon off lit cigarette tip
    const bool lit = (sm.state == SmokingState::LightingTip ||
                      sm.state == SmokingState::IdleHolding ||
                      sm.state == SmokingState::Inhaling ||
                      sm.state == SmokingState::Exhaling);
    if (lit)
    {
        const float rate = (sm.state == SmokingState::Inhaling) ? 24.0f : 14.0f;
        passiveSmokeAccum_ += dt * rate;
        while (passiveSmokeAccum_ >= 1.0f)
        {
            passiveSmokeAccum_ -= 1.0f;
            const Vec3 jitter{rng_.Range(-0.02f, 0.02f), rng_.Range(0.18f, 0.34f), rng_.Range(-0.02f, 0.02f)};
            SpawnSmokeParticle(sm.tipWorldPos, jitter, false);
        }
    }

    // Simulate tossed cigarette butt physics
    if (sm.buttActive)
    {
        sm.buttVel.y -= kGravity * dt;
        sm.buttPos += sm.buttVel * dt;
        const float gy = world.SampleTerrainHeight(sm.buttPos.x, sm.buttPos.z);
        if (sm.buttPos.y <= gy + 0.01f)
        {
            sm.buttPos.y = gy + 0.01f;
            sm.buttVel.y = -sm.buttVel.y * 0.25f;
            sm.buttVel.x *= 0.65f;
            sm.buttVel.z *= 0.65f;
            if (sm.buttVel.LengthSq() < 0.02f)
            {
                sm.buttActive = false;
            }
        }
    }
}

void HeroControllerCore::SpawnSmokeParticle(const Vec3& origin, const Vec3& initVel, bool fromMouth)
{
    SmokeParticle3D p;
    p.position  = origin;
    p.velocity  = initVel;
    p.ageS      = 0.0f;
    p.lifetimeS = fromMouth ? rng_.Range(2.6f, 4.4f) : rng_.Range(1.8f, 3.1f);
    p.radiusM   = fromMouth ? rng_.Range(0.032f, 0.055f) : rng_.Range(0.008f, 0.016f);
    p.opacity   = fromMouth ? 0.72f : 0.42f;
    p.rotation  = rng_.Range(0.0f, kTwoPi);
    p.spinRate  = rng_.Range(-1.4f, 1.4f);
    p.density   = fromMouth ? 1.0f : 0.48f;
    p.fromMouth = fromMouth;

    if (smokeParticles_.size() < kMaxSmokeParticles)
    {
        smokeParticles_.push_back(p);
    }
    else
    {
        // Replace oldest particle without reallocating
        size_t oldestIdx = 0;
        float bestAge = -1.0f;
        for (size_t i = 0; i < smokeParticles_.size(); ++i)
        {
            if (smokeParticles_[i].ageS > bestAge)
            {
                bestAge = smokeParticles_[i].ageS;
                oldestIdx = i;
            }
        }
        smokeParticles_[oldestIdx] = p;
    }
}

void HeroControllerCore::UpdateSmokeParticles(float dt)
{
    for (size_t i = 0; i < smokeParticles_.size(); )
    {
        auto& p = smokeParticles_[i];
        p.ageS += dt;
        if (p.ageS >= p.lifetimeS)
        {
            smokeParticles_[i] = smokeParticles_.back();
            smokeParticles_.pop_back();
            continue;
        }
        const float u = p.ageS / p.lifetimeS;
        // Divergence-free 3D curl noise + warm air buoyancy + Algiers coastal wind
        const Vec3 curl = CurlNoise3D(p.position * 1.85f + Vec3{0.0f, -simTimeS_ * 0.35f, 0.0f});
        const float buoyancy = p.fromMouth ? Lerp(0.38f, 0.22f, u) : Lerp(0.46f, 0.28f, u);
        const Vec3 targetFlow = ambientWind_ * Smoothstep(0.0f, 0.45f, u) +
                                Vec3{0.0f, buoyancy, 0.0f} +
                                curl * (p.fromMouth ? 0.42f : 0.26f);

        // Strong viscous air drag quickly slows mouth exhale jet into drifting volumetric curls
        p.velocity.x = ExpDecay(p.velocity.x, targetFlow.x, 2.3f, dt);
        p.velocity.y = ExpDecay(p.velocity.y, targetFlow.y, 1.9f, dt);
        p.velocity.z = ExpDecay(p.velocity.z, targetFlow.z, 2.3f, dt);
        p.position += p.velocity * dt;

        // Turbulent diffusion growth & smooth fade-in / fade-out
        p.radiusM += (p.fromMouth ? 0.145f : 0.068f) * dt;
        p.rotation += p.spinRate * dt;
        const float fadeIn  = Smoothstep(0.0f, 0.12f, u);
        const float fadeOut = 1.0f - Smoothstep(0.28f, 1.0f, u);
        p.opacity = (p.fromMouth ? 0.72f : 0.44f) * fadeIn * fadeOut;
        ++i;
    }
}

void HeroControllerCore::UpdateArsenal(const HeroInput& input, const AlgiersWorldData& /*world*/, float dt, CombatEvents& ev)
{
    auto& ar = state_.arsenal;
    ar.fireCooldownS = std::max(0.0f, ar.fireCooldownS - dt);
    ar.muzzleFlashTimerS = std::max(0.0f, ar.muzzleFlashTimerS - dt);

    // Critically damped recoil recovery spring
    const float calmBoost = 1.0f + 0.25f * state_.smoking.calmFocusBuff01;
    const float recAccel = -ar.recoilPitchRad * 95.0f * calmBoost - ar.recoilVelPitch * 16.0f;
    ar.recoilVelPitch += recAccel * dt;
    ar.recoilPitchRad = Clamp(ar.recoilPitchRad + ar.recoilVelPitch * dt, -0.05f, 0.28f);
    ar.recoilYawRad = ExpDecay(ar.recoilYawRad, 0.0f, 14.0f, dt);

    // Handle weapon slot switching
    if (input.requestWeaponSlot >= 0 && input.requestWeaponSlot <= 2)
    {
        const auto req = static_cast<WeaponSlot>(input.requestWeaponSlot);
        if (req != ar.activeSlot && ar.actionState != WeaponActionState::Holstering)
        {
            ar.pendingSlot = req;
            if (ar.activeSlot == WeaponSlot::Unarmed)
            {
                ar.activeSlot = req;
                ar.actionState = WeaponActionState::Equipping;
                ar.actionTimerS = 0.0f;
                ar.krondariClicksEmitted = 0;
            }
            else
            {
                ar.actionState = WeaponActionState::Holstering;
                ar.actionTimerS = 0.0f;
                if (ar.activeSlot == WeaponSlot::KrondariKnife) ev.krondariFoldClick = true;
            }
        }
    }

    ar.actionTimerS += dt;
    ar.isAimingADS = (ar.activeSlot == WeaponSlot::Pistol9mm && input.aimOrHeavy &&
                      ar.actionState != WeaponActionState::Reloading &&
                      ar.actionState != WeaponActionState::Holstering);
    ar.adsBlend01 = ExpDecay(ar.adsBlend01, ar.isAimingADS ? 1.0f : 0.0f, 14.0f, dt);

    const Vec3 fwd{std::sin(state_.yawRad), 0.0f, -std::cos(state_.yawRad)};
    const Vec3 right{std::cos(state_.yawRad), 0.0f, std::sin(state_.yawRad)};

    switch (ar.actionState)
    {
    case WeaponActionState::Holstering:
        if (ar.activeSlot == WeaponSlot::KrondariKnife)
        {
            ar.krondariBladeOpen01 = Clamp(1.0f - ar.actionTimerS / 0.28f, 0.0f, 1.0f);
        }
        if (ar.actionTimerS >= 0.28f)
        {
            ar.activeSlot = ar.pendingSlot;
            ar.actionState = (ar.activeSlot == WeaponSlot::Unarmed) ? WeaponActionState::Ready : WeaponActionState::Equipping;
            ar.actionTimerS = 0.0f;
            ar.krondariClicksEmitted = 0;
        }
        break;

    case WeaponActionState::Equipping:
        if (ar.activeSlot == WeaponSlot::KrondariKnife)
        {
            // Authentic Okapi / Krondari 3-notch scalloped tang ratchet deployment!
            ar.krondariBladeOpen01 = Clamp(ar.actionTimerS / 0.34f, 0.0f, 1.0f);
            constexpr float clickTimes[3] = {0.09f, 0.19f, 0.30f};
            if (ar.krondariClicksEmitted < 3 && ar.actionTimerS >= clickTimes[ar.krondariClicksEmitted])
            {
                ar.krondariClicksEmitted++;
                ev.krondariRatchetClick = true;
                ev.krondariClickIndex = ar.krondariClicksEmitted;
            }
            if (ar.actionTimerS >= 0.38f)
            {
                ar.krondariBladeOpen01 = 1.0f;
                ar.actionState = WeaponActionState::Ready;
                ar.actionTimerS = 0.0f;
            }
        }
        else if (ar.activeSlot == WeaponSlot::Pistol9mm)
        {
            if (ar.actionTimerS >= 0.32f)
            {
                ar.actionState = WeaponActionState::Ready;
                ar.actionTimerS = 0.0f;
            }
        }
        else
        {
            ar.actionState = WeaponActionState::Ready;
        }
        break;

    case WeaponActionState::Ready:
        if (ar.activeSlot == WeaponSlot::KrondariKnife)
        {
            ar.krondariBladeOpen01 = 1.0f;
            if (input.primaryAttack)
            {
                ar.actionState = (ar.krondariComboIndex % 2 == 0)
                    ? WeaponActionState::MeleeSlashLight1
                    : WeaponActionState::MeleeSlashLight2;
                ar.krondariComboIndex++;
                ar.actionTimerS = 0.0f;
                ev.meleeWhoosh = true;
            }
            else if (input.aimOrHeavy)
            {
                ar.actionState = WeaponActionState::MeleeThrustHeavy;
                ar.actionTimerS = 0.0f;
                ev.meleeWhoosh = true;
            }
            else if (input.inspectPressed)
            {
                ar.actionState = WeaponActionState::InspectFlourish;
                ar.actionTimerS = 0.0f;
            }
        }
        else if (ar.activeSlot == WeaponSlot::Pistol9mm)
        {
            if (input.reloadPressed && ar.pistolMagAmmo < ar.pistolMagCapacity && ar.pistolReserveAmmo > 0)
            {
                ar.actionState = WeaponActionState::Reloading;
                ar.actionTimerS = 0.0f;
                ev.pistolReloadStart = true;
            }
            else if (input.primaryAttack && ar.fireCooldownS <= 0.0f)
            {
                if (ar.pistolMagAmmo > 0)
                {
                    ar.pistolMagAmmo--;
                    ar.fireCooldownS = 0.165f; // Crisp semi-auto 9mm cadence
                    ar.muzzleFlashTimerS = 0.045f;
                    ar.actionState = WeaponActionState::Firing;
                    ar.actionTimerS = 0.0f;

                    const float recoilScale = (ar.isAimingADS ? 0.65f : 1.0f) * (1.0f - 0.18f * state_.smoking.calmFocusBuff01);
                    ar.recoilVelPitch += 1.65f * recoilScale;
                    ar.recoilYawRad += rng_.Range(-0.018f, 0.018f) * recoilScale;

                    const float cosP = std::cos(input.cameraPitchRad + ar.recoilPitchRad);
                    const float sinP = std::sin(input.cameraPitchRad + ar.recoilPitchRad);
                    const Vec3 aimDir{
                        std::sin(input.cameraYawRad + ar.recoilYawRad) * cosP,
                        sinP,
                        -std::cos(input.cameraYawRad + ar.recoilYawRad) * cosP
                    };
                    const Vec3 muzzle = state_.position + Vec3{0.0f, 1.46f, 0.0f} + fwd * 0.58f + right * 0.14f;

                    ev.pistolFired = true;
                    ev.hasShotThisStep = true;
                    ev.lastShot = {muzzle, aimDir.Normalized(), 375.0f, 34.0f, 120.0f};

                    // Eject 9mm brass shell casing to the right-rear
                    ShellCasing3D sh;
                    sh.pos = muzzle - fwd * 0.14f;
                    sh.vel = state_.velocity + right * rng_.Range(2.1f, 3.2f) +
                             Vec3{0.0f, rng_.Range(1.6f, 2.4f), 0.0f} - fwd * rng_.Range(0.4f, 0.9f);
                    if (shellCasings_.size() >= kMaxShellCasings) shellCasings_.erase(shellCasings_.begin());
                    shellCasings_.push_back(sh);
                }
                else
                {
                    ar.fireCooldownS = 0.25f;
                    ev.pistolDryFire = true;
                }
            }
        }
        else if (ar.activeSlot == WeaponSlot::Unarmed && input.primaryAttack)
        {
            ar.actionState = WeaponActionState::MeleeSlashLight1;
            ar.actionTimerS = 0.0f;
            ev.meleeWhoosh = true;
        }
        break;

    case WeaponActionState::MeleeSlashLight1:
    case WeaponActionState::MeleeSlashLight2:
        if (ar.actionTimerS >= 0.14f && ar.actionTimerS - dt < 0.14f)
        {
            const bool hasBlade = (ar.activeSlot == WeaponSlot::KrondariKnife);
            ev.hasMeleeHitFrame = true;
            ev.lastMelee = {
                state_.position + Vec3{0.0f, 1.25f, 0.0f},
                fwd, hasBlade ? 1.65f : 1.25f, 0.72f, hasBlade ? 28.0f : 14.0f, false
            };
        }
        if (ar.actionTimerS >= 0.34f)
        {
            ar.actionState = WeaponActionState::Ready;
            ar.actionTimerS = 0.0f;
        }
        break;

    case WeaponActionState::MeleeThrustHeavy:
        if (ar.actionTimerS >= 0.22f && ar.actionTimerS - dt < 0.22f)
        {
            ev.hasMeleeHitFrame = true;
            ev.lastMelee = {
                state_.position + Vec3{0.0f, 1.22f, 0.0f},
                fwd, 2.05f, 0.42f, 48.0f, true
            };
        }
        if (ar.actionTimerS >= 0.54f)
        {
            ar.actionState = WeaponActionState::Ready;
            ar.actionTimerS = 0.0f;
        }
        break;

    case WeaponActionState::InspectFlourish:
        if (ar.actionTimerS >= 1.15f)
        {
            ar.actionState = WeaponActionState::Ready;
            ar.actionTimerS = 0.0f;
        }
        break;

    case WeaponActionState::Firing:
        if (ar.actionTimerS >= 0.12f)
        {
            ar.actionState = WeaponActionState::Ready;
            ar.actionTimerS = 0.0f;
        }
        break;

    case WeaponActionState::Reloading:
        if (ar.actionTimerS >= 1.48f)
        {
            const int need = ar.pistolMagCapacity - ar.pistolMagAmmo;
            const int take = std::min(need, ar.pistolReserveAmmo);
            ar.pistolMagAmmo += take;
            ar.pistolReserveAmmo -= take;
            ar.actionState = WeaponActionState::Ready;
            ar.actionTimerS = 0.0f;
            ev.pistolReloadComplete = true;
        }
        break;
    }
}

void HeroControllerCore::UpdateShellCasings(const AlgiersWorldData& world, float dt, CombatEvents& ev)
{
    for (size_t i = 0; i < shellCasings_.size(); )
    {
        auto& c = shellCasings_[i];
        c.ageS += dt;
        if (c.ageS > 5.0f)
        {
            shellCasings_[i] = shellCasings_.back();
            shellCasings_.pop_back();
            continue;
        }
        c.vel.y -= kGravity * dt;
        c.pos += c.vel * dt;
        const float gy = world.SampleTerrainHeight(c.pos.x, c.pos.z);
        if (c.pos.y <= gy + 0.01f)
        {
            c.pos.y = gy + 0.01f;
            if (!c.bounced && std::abs(c.vel.y) > 0.6f)
            {
                c.bounced = true;
                ev.casingBounced = true;
            }
            c.vel.y = -c.vel.y * 0.36f;
            c.vel.x *= 0.62f;
            c.vel.z *= 0.62f;
        }
        ++i;
    }
}

} // namespace ElBahdja::Core
