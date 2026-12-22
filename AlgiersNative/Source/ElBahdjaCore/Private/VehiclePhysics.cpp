#include "VehiclePhysics.h"

namespace ElBahdja::Core
{

// ============================================================================
// Yamaha TMAX 560 Tech MAX — Native High-Precision Two-Wheeler Physics
// ============================================================================

TMAXSimulator::TMAXSimulator(const TMAXSpec& spec)
    : spec_(spec)
{
    DeterministicRng rng(0x56070016ULL, 9ULL);
    // Official Algerian motorcycle class = 9, Wilaya 16 (Algiers)
    state_.plate = AlgiersWorldData::GenerateWilayaPlate(rng, 9, 16);
}

void TMAXSimulator::Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world)
{
    state_ = TMAXState{};
    DeterministicRng rng(0x56070016ULL, 9ULL);
    state_.plate = AlgiersWorldData::GenerateWilayaPlate(rng, 9, 16);
    state_.position = {pos.x, world.SampleTerrainHeight(pos.x, pos.z), pos.z};
    state_.yawRad = yawRad;
    state_.engineRPM = spec_.idleRPM;
    state_.cvtRatio = spec_.cvtRatioLow;
    state_.grounded = true;
}

float TMAXSimulator::EvaluateEngineTorqueNm(float rpm) const noexcept
{
    const float r = Clamp(rpm, spec_.idleRPM, spec_.redlineRPM);
    // Realistic 562cc parallel twin: fat mid-range peaking at 55.7 Nm @ 5250 rpm,
    // holding strong to 7000 rpm (35 kW / 47.6 ch), soft rev-cut toward 8200 rpm.
    if (r < spec_.maxTorqueRPM)
    {
        const float t = (r - spec_.idleRPM) / (spec_.maxTorqueRPM - spec_.idleRPM);
        return spec_.maxTorqueNm * (0.58f + 0.42f * std::sin(t * kHalfPi));
    }
    const float t = (r - spec_.maxTorqueRPM) / (spec_.redlineRPM - spec_.maxTorqueRPM);
    return spec_.maxTorqueNm * Clamp(1.0f - 0.34f * t * t, 0.25f, 1.0f);
}

void TMAXSimulator::Step(const VehicleControlInput& input, const AlgiersWorldData& world, float dt)
{
    const float clampedDt = Clamp(dt, 0.0f, 0.12f);
    if (clampedDt <= 1e-6f) return;

    state_.collidedThisStep = false;
    state_.impactSpeedMs = 0.0f;

    // 120 Hz internal substepping prevents ground penetration & slope jitter even under low FPS
    constexpr float kMaxStep = 1.0f / 120.0f;
    const int steps = std::max(1, std::min(16, static_cast<int>(std::ceil(clampedDt / kMaxStep))));
    const float h = clampedDt / static_cast<float>(steps);
    for (int i = 0; i < steps; ++i)
    {
        Substep(input, world, h);
    }
}

void TMAXSimulator::Substep(const VehicleControlInput& input, const AlgiersWorldData& world, float h)
{
    const float throttle = Clamp(input.throttle, 0.0f, 1.0f);
    const float brake    = Clamp(input.brake, 0.0f, 1.0f);
    const float steerIn  = Clamp(input.steer, -1.0f, 1.0f);
    state_.headlightsOn  = input.headlights;
    state_.brakeLightOn  = (brake > 0.05f || input.handbrake);

    // Electric windscreen (110 mm Tech MAX travel)
    if (input.windscreenUp)   state_.windscreenLift01 = Clamp(state_.windscreenLift01 + 0.55f * h, 0.0f, 1.0f);
    if (input.windscreenDown) state_.windscreenLift01 = Clamp(state_.windscreenLift01 - 0.55f * h, 0.0f, 1.0f);

    const Vec3 forward{std::sin(state_.yawRad), 0.0f, -std::cos(state_.yawRad)};
    const Vec3 right{std::cos(state_.yawRad), 0.0f, std::sin(state_.yawRad)};

    const float groundY = world.SampleTerrainHeight(state_.position.x, state_.position.z);
    const Vec3  groundN = world.SampleTerrainNormal(state_.position.x, state_.position.z);
    const SurfaceType surf = world.SampleSurfaceType(state_.position.x, state_.position.z);
    const float mu = world.GetSurfaceFriction(surf) * 1.18f; // Sticky sport-scooter radial tires

    const float totalMass = spec_.wetMassKg + spec_.riderMassKg;
    float vFwd = state_.velocity.Dot(forward);
    float vLat = state_.velocity.Dot(right);

    // Ground contact check & suspension spring-damper height tracking
    const float altitude = state_.position.y - groundY;
    state_.grounded = (altitude <= 0.14f && state_.velocity.y <= 3.5f);

    // Slope gravity projection along forward axis
    const float slopeSin = Clamp(-forward.Dot(groundN), -0.45f, 0.45f);
    const float slopePitchRad = std::asin(slopeSin);

    // V-belt CVT automatic transmission & centrifugal clutch
    const float speedAbs = std::abs(vFwd);
    const float speedFrac = Clamp((speedAbs * 3.6f) / spec_.topSpeedKmh, 0.0f, 1.0f);
    const float targetCVT = Lerp(spec_.cvtRatioLow, spec_.cvtRatioHigh, std::pow(speedFrac, 0.78f));
    state_.cvtRatio = ExpDecay(state_.cvtRatio, targetCVT, 4.5f, h);

    const float wheelRPM = (speedAbs / (kTwoPi * spec_.rearTireRadiusM)) * 60.0f;
    const float coupledRPM = wheelRPM * state_.cvtRatio * spec_.finalDriveRatio;
    const float targetRPM = std::max(
        spec_.idleRPM + throttle * 4100.0f,
        coupledRPM + throttle * 650.0f
    );
    state_.engineRPM = Clamp(ExpDecay(state_.engineRPM, targetRPM, 9.5f, h), spec_.idleRPM, spec_.redlineRPM);
    state_.exhaustHeat01 = ExpDecay(state_.exhaustHeat01, Clamp(throttle * 0.7f + speedFrac * 0.45f, 0.08f, 1.0f), 0.6f, h);

    // Longitudinal drive & braking forces
    float fLong = 0.0f;
    const float clutchSlip = Smoothstep(spec_.clutchEngageRPM - 600.0f, spec_.clutchEngageRPM + 900.0f, state_.engineRPM);
    if (state_.grounded)
    {
        if (throttle > 0.01f && vFwd * 3.6f < spec_.topSpeedKmh)
        {
            const float engTorque = EvaluateEngineTorqueNm(state_.engineRPM) * throttle * clutchSlip;
            const float wheelTorque = engTorque * state_.cvtRatio * spec_.finalDriveRatio * 0.89f; // V-belt efficiency
            const float maxTraction = totalMass * kGravity * mu * 0.72f;
            fLong += std::min(wheelTorque / spec_.rearTireRadiusM, maxTraction);
            state_.slipRatio = Clamp((wheelTorque / spec_.rearTireRadiusM) / std::max(maxTraction, 1.0f) - 0.85f, 0.0f, 0.4f);
        }
        else
        {
            state_.slipRatio = ExpDecay(state_.slipRatio, 0.0f, 10.0f, h);
        }

        // Engine braking when off throttle
        if (throttle < 0.02f && speedAbs > 0.4f)
        {
            fLong -= (vFwd > 0.0f ? 1.0f : -1.0f) * (160.0f + 9.0f * speedAbs);
        }

        // Dual 267mm front + 282mm rear ABS brakes (reverse crawl when holding brake from standstill)
        const float maxBrakeForce = (spec_.maxFrontBrakeTorqueNm / spec_.frontTireRadiusM) +
                                    (spec_.maxRearBrakeTorqueNm / spec_.rearTireRadiusM);
        const float gripLimit = totalMass * kGravity * mu * 0.96f;
        if (brake > 0.01f)
        {
            if (vFwd > 0.35f)
            {
                const float req = brake * maxBrakeForce;
                state_.absActive = (req > gripLimit * 0.92f);
                const float absMod = state_.absActive ? 0.94f : 1.0f;
                fLong -= std::min(req, gripLimit) * absMod;
            }
            else if (vFwd > -2.6f)
            {
                // Rider backing up with feet on Algiers slope
                fLong -= brake * 480.0f;
                state_.absActive = false;
            }
        }
        else
        {
            state_.absActive = false;
        }

        // Rear handbrake drift kick
        if (input.handbrake && speedAbs > 2.5f)
        {
            fLong -= (vFwd > 0.0f ? 1.0f : -1.0f) * gripLimit * 0.45f;
        }

        // Rolling resistance + hill gravity
        if (speedAbs > 0.08f)
        {
            fLong -= (vFwd > 0.0f ? 1.0f : -1.0f) * totalMass * kGravity * spec_.rollingResistance;
        }
        fLong += totalMass * kGravity * slopeSin;
    }

    // Aerodynamic drag: 0.5 * rho * CdA * v^2 (rho Algiers coastal = 1.20 kg/m^3)
    const float aeroDrag = 0.5f * 1.20f * spec_.dragAreaCdA * vFwd * std::abs(vFwd);
    fLong -= aeroDrag;

    const float accelLong = fLong / totalMass;
    vFwd += accelLong * h;

    // Gentle deadband stop when parked on slight slope with brake held
    if (brake > 0.25f && std::abs(vFwd) < 0.25f && throttle < 0.05f)
    {
        vFwd = 0.0f;
    }

    // Dynamic lean angle & counter-steering motorcycle kinematics
    const float speedForLean = Clamp(speedAbs / 18.0f, 0.0f, 1.0f);
    const float maxLeanRad = DegToRad(spec_.maxLeanAngleDeg);
    const float targetLean = steerIn * maxLeanRad * Smoothstep(0.6f, 16.0f, speedAbs);

    // Critically damped lean spring-damper with gyroscopic stability at speed
    const float leanStiff = Lerp(28.0f, 52.0f, speedForLean);
    const float leanDamp  = Lerp(9.5f, 13.0f, speedForLean);
    const float leanAccel = (targetLean - state_.leanRad) * leanStiff - state_.leanRate * leanDamp;
    state_.leanRate += leanAccel * h;
    state_.leanRad = Clamp(state_.leanRad + state_.leanRate * h, -maxLeanRad, maxLeanRad);

    // Subtle counter-steering transient when initiating lean at speed > 22 km/h
    const float targetCounter = (speedAbs > 6.0f) ? -Clamp(leanAccel * 0.015f, -0.14f, 0.14f) : 0.0f;
    state_.counterSteerOffset = ExpDecay(state_.counterSteerOffset, targetCounter, 14.0f, h);

    // Blend low-speed handlebar steering with high-speed camber-thrust lean turning
    float yawRateTarget = 0.0f;
    if (state_.grounded)
    {
        if (speedAbs < 7.0f)
        {
            const float lowSteer = steerIn * DegToRad(spec_.maxSteerAngleDeg) * (1.0f - 0.35f * (speedAbs / 7.0f));
            yawRateTarget = (vFwd / spec_.wheelbaseM) * std::tan(lowSteer);
        }
        else
        {
            // Physics of balanced motorcycle turn: a_lat = g * tan(lean) => omega = g * tan(lean) / v
            const float sign = (vFwd >= 0.0f) ? 1.0f : -1.0f;
            const float driftBoost = (input.handbrake ? 1.38f : 1.0f);
            yawRateTarget = sign * (kGravity * std::tan(state_.leanRad) / std::max(speedAbs, 4.5f)) * 1.18f * driftBoost;
        }
    }
    state_.yawRate = ExpDecay(state_.yawRate, Clamp(yawRateTarget, -2.4f, 2.4f), 9.0f, h);
    state_.yawRad += state_.yawRate * h;

    // Lateral grip (allow snappy rear-wheel slide with handbrake on Algiers hairpins!)
    const float latDamp = state_.grounded ? (input.handbrake ? 2.4f : 11.5f) : 0.25f;
    if (input.handbrake && state_.grounded && speedAbs > 6.5f)
    {
        vLat += -steerIn * 3.8f * h;
        state_.drifting = std::abs(vLat) > 1.2f;
    }
    else
    {
        state_.drifting = false;
    }
    vLat = ExpDecay(vLat, 0.0f, latDamp, h);

    // Visual handlebar angle
    const float lowVisual = steerIn * DegToRad(spec_.maxSteerAngleDeg) * (1.0f - Smoothstep(2.0f, 14.0f, speedAbs));
    state_.steerVisualRad = ExpDecay(state_.steerVisualRad, lowVisual + state_.leanRad * 0.22f + state_.counterSteerOffset, 15.0f, h);

    // Suspension pitch transfer (fork dive under braking, rear squat + wheelie on launch!)
    const float diveComp = Clamp(-accelLong * 0.0085f, -0.025f, 0.068f);
    const float squatComp = Clamp(accelLong * 0.0080f, -0.020f, 0.062f);
    const float bumpPulse = world.SampleSpeedBumpOffset(state_.position.x, state_.position.z) * 0.55f;
    state_.frontForkCompM = ExpDecay(state_.frontForkCompM, Clamp(0.026f + diveComp + bumpPulse, 0.0f, spec_.frontForkTravelM), 16.0f, h);
    state_.rearShockCompM = ExpDecay(state_.rearShockCompM, Clamp(0.030f + squatComp + bumpPulse, 0.0f, spec_.rearSwingarmTravelM), 14.0f, h);

    float targetWheelie = 0.0f;
    if (input.wheelieLean && throttle > 0.65f && speedAbs > 3.5f && speedAbs < 29.0f && state_.grounded)
    {
        targetWheelie = DegToRad(26.0f) * throttle * (1.0f - speedAbs / 38.0f);
    }
    state_.wheelieAngleRad = ExpDecay(state_.wheelieAngleRad, targetWheelie, 5.2f, h);
    const float dynamicPitch = (state_.rearShockCompM - state_.frontForkCompM) / spec_.wheelbaseM;
    state_.pitchRad = ExpDecay(state_.pitchRad, slopePitchRad + dynamicPitch + state_.wheelieAngleRad, 11.0f, h);

    // Reconstruct world velocity & vertical motion
    const Vec3 newFwd{std::sin(state_.yawRad), 0.0f, -std::cos(state_.yawRad)};
    const Vec3 newRight{std::cos(state_.yawRad), 0.0f, std::sin(state_.yawRad)};
    float vy = state_.velocity.y;
    if (state_.grounded)
    {
        const float nextX = state_.position.x + (newFwd.x * vFwd + newRight.x * vLat) * h;
        const float nextZ = state_.position.z + (newFwd.z * vFwd + newRight.z * vLat) * h;
        const float nextGroundY = world.SampleTerrainHeight(nextX, nextZ);
        state_.position.x = nextX;
        state_.position.z = nextZ;
        // Launch off sudden crest if descending faster than gravity allows
        const float followVy = (nextGroundY - state_.position.y) / h;
        if (followVy < vy - kGravity * h * 6.0f && speedAbs > 18.0f)
        {
            vy -= kGravity * h;
            state_.position.y += vy * h;
            state_.grounded = false;
        }
        else
        {
            state_.position.y = nextGroundY;
            vy = Clamp(followVy, -12.0f, 8.0f);
        }
    }
    else
    {
        vy -= kGravity * h;
        state_.position.x += (newFwd.x * vFwd + newRight.x * vLat) * h;
        state_.position.z += (newFwd.z * vFwd + newRight.z * vLat) * h;
        state_.position.y += vy * h;
        const float gY = world.SampleTerrainHeight(state_.position.x, state_.position.z);
        if (state_.position.y <= gY)
        {
            state_.position.y = gY;
            state_.frontForkCompM = Clamp(state_.frontForkCompM + std::abs(vy) * 0.014f, 0.0f, spec_.frontForkTravelM);
            state_.rearShockCompM = Clamp(state_.rearShockCompM + std::abs(vy) * 0.016f, 0.0f, spec_.rearSwingarmTravelM);
            vy = 0.0f;
            state_.grounded = true;
        }
    }

    state_.velocity = newFwd * vFwd + newRight * vLat + Vec3{0.0f, vy, 0.0f};

    // Smooth non-jitter building/monument collision resolution with safe zero-normal guard
    bool collided = false;
    const Vec3 pushed = world.ResolveStaticCollisionsXZ(state_.position, 0.68f, collided);
    if (collided)
    {
        const Vec3 delta{pushed.x - state_.position.x, 0.0f, pushed.z - state_.position.z};
        const float dLen = delta.Length();
        if (dLen > 1e-4f)
        {
            const Vec3 normal = delta * (1.0f / dLen);
            const float vn = state_.velocity.Dot(normal);
            if (vn < 0.0f)
            {
                state_.impactSpeedMs = std::max(state_.impactSpeedMs, -vn);
                state_.velocity -= normal * (vn * 1.18f); // Gentle elastic bounce + smooth wall slide
                state_.velocity.x *= 0.88f;
                state_.velocity.z *= 0.88f;
            }
        }
        state_.position.x = pushed.x;
        state_.position.z = pushed.z;
        const float wallG = world.SampleTerrainHeight(pushed.x, pushed.z);
        state_.position.y = std::max(wallG, ExpDecay(state_.position.y, wallG, 24.0f, h));
        state_.collidedThisStep = true;
    }

    // Hard NaN/Inf safety guard (ZERO physics explosion / void teleport glitches)
    if (!std::isfinite(state_.position.x) || !std::isfinite(state_.position.y) || !std::isfinite(state_.position.z) ||
        !std::isfinite(state_.velocity.x) || !std::isfinite(state_.velocity.y) || !std::isfinite(state_.velocity.z) ||
        !std::isfinite(state_.yawRad) || !std::isfinite(state_.leanRad))
    {
        state_.velocity = {0.0f, 0.0f, 0.0f};
        state_.yawRate = 0.0f;
        state_.leanRad = 0.0f;
        state_.leanRate = 0.0f;
        state_.pitchRad = 0.0f;
        state_.pitchRate = 0.0f;
        if (!std::isfinite(state_.yawRad)) state_.yawRad = 0.0f;
        if (!std::isfinite(state_.position.x)) state_.position.x = 0.0f;
        if (!std::isfinite(state_.position.z)) state_.position.z = 42.0f;
        state_.position.y = world.SampleTerrainHeight(state_.position.x, state_.position.z);
    }

    // Keep yaw wrapped cleanly in [-PI, PI] for floating-point precision
    while (state_.yawRad >  kPi) state_.yawRad -= kTwoPi;
    while (state_.yawRad < -kPi) state_.yawRad += kTwoPi;

    // Wheel spin angles wrapped safely
    state_.frontWheelSpinRad = std::fmod(state_.frontWheelSpinRad + (vFwd / spec_.frontTireRadiusM) * h, kTwoPi * 32.0f);
    state_.rearWheelSpinRad  = std::fmod(state_.rearWheelSpinRad  + ((vFwd * (1.0f + state_.slipRatio)) / spec_.rearTireRadiusM) * h, kTwoPi * 32.0f);
    state_.speedMs  = std::hypot(state_.velocity.x, state_.velocity.z);
    state_.speedKmh = state_.speedMs * 3.6f;
}

// ============================================================================
// Algerian Street Cars — Pacejka Magic Formula + Ackermann + 4-Wheel Suspension
// ============================================================================

CarSimulator::CarSimulator(const CarSpec& spec)
    : spec_(spec)
{
    DeterministicRng rng(0x16CA4000ULL + static_cast<uint64_t>(spec.model) * 131ULL, 16ULL);
    state_.plate = AlgiersWorldData::GenerateWilayaPlate(rng, 1, 16);

    const float halfTrack = spec_.trackWidthM * 0.5f;
    const float halfWb    = spec_.wheelbaseM * 0.5f;
    state_.wheels[0].localAnchor = {-halfTrack, 0.0f, -halfWb}; // FL
    state_.wheels[1].localAnchor = { halfTrack, 0.0f, -halfWb}; // FR
    state_.wheels[2].localAnchor = {-halfTrack, 0.0f,  halfWb}; // RL
    state_.wheels[3].localAnchor = { halfTrack, 0.0f,  halfWb}; // RR
}

void CarSimulator::Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world)
{
    const auto savedPlate = state_.plate;
    state_ = CarState{};
    state_.plate = savedPlate;
    state_.position = {pos.x, world.SampleTerrainHeight(pos.x, pos.z), pos.z};
    state_.yawRad = yawRad;
    state_.engineRPM = spec_.idleRPM;
    state_.gear = 1;
    state_.grounded = true;

    const float halfTrack = spec_.trackWidthM * 0.5f;
    const float halfWb    = spec_.wheelbaseM * 0.5f;
    state_.wheels[0].localAnchor = {-halfTrack, 0.0f, -halfWb};
    state_.wheels[1].localAnchor = { halfTrack, 0.0f, -halfWb};
    state_.wheels[2].localAnchor = {-halfTrack, 0.0f,  halfWb};
    state_.wheels[3].localAnchor = { halfTrack, 0.0f,  halfWb};
}

float CarSimulator::PacejkaMagicFormula(float slip, float B, float C, float D, float E) noexcept
{
    const float bx = B * slip;
    const float inner = bx - E * (bx - std::atan(bx));
    return D * std::sin(C * std::atan(inner));
}

float CarSimulator::EvaluateEngineTorqueNm(float rpm) const noexcept
{
    const float r = Clamp(rpm, spec_.idleRPM, spec_.redlineRPM);
    if (r <= spec_.peakTorqueRPM)
    {
        const float t = (r - spec_.idleRPM) / std::max(spec_.peakTorqueRPM - spec_.idleRPM, 100.0f);
        return spec_.maxTorqueNm * (0.62f + 0.38f * std::sin(t * kHalfPi));
    }
    const float t = (r - spec_.peakTorqueRPM) / std::max(spec_.redlineRPM - spec_.peakTorqueRPM, 100.0f);
    return spec_.maxTorqueNm * Clamp(1.0f - 0.30f * t * t, 0.35f, 1.0f);
}

void CarSimulator::Step(const VehicleControlInput& input, const AlgiersWorldData& world, float dt)
{
    const float clampedDt = Clamp(dt, 0.0f, 0.12f);
    if (clampedDt <= 1e-6f) return;

    state_.collidedThisStep = false;
    state_.impactSpeedMs = 0.0f;

    constexpr float kMaxStep = 1.0f / 120.0f;
    const int steps = std::max(1, std::min(16, static_cast<int>(std::ceil(clampedDt / kMaxStep))));
    const float h = clampedDt / static_cast<float>(steps);
    for (int i = 0; i < steps; ++i)
    {
        Substep(input, world, h);
    }
}

void CarSimulator::Substep(const VehicleControlInput& input, const AlgiersWorldData& world, float h)
{
    const float throttle = Clamp(input.throttle, 0.0f, 1.0f);
    const float brake    = Clamp(input.brake, 0.0f, 1.0f);
    const float rawSteer = Clamp(input.steer, -1.0f, 1.0f);
    state_.headlightsOn  = input.headlights;

    const Vec3 forward{std::sin(state_.yawRad), 0.0f, -std::cos(state_.yawRad)};
    const Vec3 right{std::cos(state_.yawRad), 0.0f, std::sin(state_.yawRad)};

    float vFwd = state_.velocity.Dot(forward);
    float vLat = state_.velocity.Dot(right);
    const float speedAbs = std::hypot(vFwd, vLat);

    // v13.0.0: Silky Forza/GTA V speed-sensitive nonlinear steering (precise gentle center, agile city turns, rock-solid highway grip!)
    const float shapedSteer = (rawSteer >= 0.0f ? 1.0f : -1.0f)
                            * (0.62f * std::abs(rawSteer) + 0.38f * rawSteer * rawSteer);
    const float speedSteerScale = Lerp(1.06f, 0.34f, Smoothstep(6.0f, 48.0f, speedAbs));
    // Faster self-centering return so exiting corners feels silky & planted like Forza/GTA V
    const bool returning = (std::abs(rawSteer) < 0.04f) || (rawSteer * state_.steerInputSmoothed < 0.0f);
    const float returnRate = returning ? 16.5f : 12.2f;
    state_.steerInputSmoothed = Clamp(
        ExpDecay(state_.steerInputSmoothed, shapedSteer * speedSteerScale, returnRate, h), -1.0f, 1.0f);

    // Ackermann inner/outer front wheel steering angles
    const float centerSteer = state_.steerInputSmoothed * DegToRad(spec_.maxSteerDeg);
    if (std::abs(centerSteer) > 1e-4f)
    {
        const float turnR = spec_.wheelbaseM / std::tan(std::abs(centerSteer));
        const float halfT = spec_.trackWidthM * 0.5f;
        const float inner = std::atan(spec_.wheelbaseM / std::max(turnR - halfT, 0.5f));
        const float outer = std::atan(spec_.wheelbaseM / (turnR + halfT));
        if (centerSteer > 0.0f) { state_.wheels[0].steerRad = outer; state_.wheels[1].steerRad = inner; }
        else                    { state_.wheels[0].steerRad = -inner; state_.wheels[1].steerRad = -outer; }
    }
    else
    {
        state_.wheels[0].steerRad = 0.0f;
        state_.wheels[1].steerRad = 0.0f;
    }

    // Automatic transmission shifting with ZERO reverse/drive deadlock!
    // Pressing brake while nearly stopped -> smoothly enters Reverse.
    // Pressing gas while reversing -> smoothly brakes to 0 then immediately shifts to D1 (NEVER locks!).
    state_.shiftCooldownS = std::max(0.0f, state_.shiftCooldownS - h);
    const bool wantBrakeWhileFwd = (state_.gear >= 1 && brake > 0.06f && vFwd > 0.45f);
    const bool wantBrakeWhileRev = (state_.gear == -1 && throttle > 0.06f && vFwd < -0.45f);

    if (state_.gear >= 1 && vFwd <= 0.45f && brake > 0.25f && throttle < 0.08f && state_.shiftCooldownS <= 0.0f)
    {
        state_.gear = -1;
        state_.shiftCooldownS = 0.14f;
    }
    else if (state_.gear == -1 && vFwd >= -0.45f && throttle > 0.10f && state_.shiftCooldownS <= 0.0f)
    {
        state_.gear = 1;
        state_.shiftCooldownS = 0.14f;
    }

    const float activeRatio = (state_.gear == -1)
        ? spec_.reverseRatio
        : spec_.gearRatios[static_cast<size_t>(Clamp(state_.gear, 1, spec_.forwardGears) - 1)];

    const float wheelRPM = (std::abs(vFwd) / (kTwoPi * spec_.wheelRadiusM)) * 60.0f;
    const float driveRPM = wheelRPM * std::abs(activeRatio) * spec_.finalDrive;
    const float pedalRPM = (state_.gear == -1) ? (wantBrakeWhileRev ? 0.0f : brake) : throttle;
    const float freeRPM  = spec_.idleRPM + pedalRPM * 2800.0f;
    state_.engineRPM = Clamp(ExpDecay(state_.engineRPM, std::max(driveRPM, freeRPM), 12.5f, h),
                             spec_.idleRPM, spec_.redlineRPM);

    if (state_.gear >= 1 && state_.shiftCooldownS <= 0.0f)
    {
        if (state_.engineRPM > spec_.redlineRPM * 0.90f && state_.gear < spec_.forwardGears && throttle > 0.22f)
        {
            state_.gear++;
            state_.shiftCooldownS = 0.24f;
        }
        else if (state_.engineRPM < spec_.peakTorqueRPM * 0.56f && state_.gear > 1)
        {
            state_.gear--;
            state_.shiftCooldownS = 0.22f;
        }
    }

    state_.reverseLightsOn = (state_.gear == -1);
    state_.brakeLightsOn   = wantBrakeWhileFwd || wantBrakeWhileRev || input.handbrake ||
                             (state_.gear == -1 && throttle > 0.08f) ||
                             (state_.gear >= 1 && brake > 0.05f && vFwd >= 0.0f);

    // Sample 4-wheel terrain contact for realistic slope pitch/roll & dodane speedbump response
    float sumGroundY = 0.0f;
    std::array<float, 4> wheelGroundY{};
    for (int i = 0; i < 4; ++i)
    {
        const auto& a = state_.wheels[i].localAnchor;
        const float wx = state_.position.x + right.x * a.x - forward.x * a.z;
        const float wz = state_.position.z + right.z * a.x - forward.z * a.z;
        wheelGroundY[i] = world.SampleTerrainHeight(wx, wz);
        sumGroundY += wheelGroundY[i];
    }
    const float avgGroundY = sumGroundY * 0.25f;
    const float frontY = 0.5f * (wheelGroundY[0] + wheelGroundY[1]);
    const float rearY  = 0.5f * (wheelGroundY[2] + wheelGroundY[3]);
    const float leftY  = 0.5f * (wheelGroundY[0] + wheelGroundY[2]);
    const float rightY = 0.5f * (wheelGroundY[1] + wheelGroundY[3]);

    // Plush hydraulic damped terrain pitch/roll absorption over slopes & speedbumps (zero snap!)
    const float rawTPitch = Clamp(std::atan2(frontY - rearY, spec_.wheelbaseM), -0.38f, 0.38f);
    const float rawTRoll  = Clamp(std::atan2(leftY - rightY, spec_.trackWidthM), -0.32f, 0.32f);
    state_.terrainPitchRad = ExpDecay(state_.terrainPitchRad, rawTPitch, 11.5f, h);
    state_.terrainRollRad  = ExpDecay(state_.terrainRollRad,  rawTRoll,  11.5f, h);

    const SurfaceType surf = world.SampleSurfaceType(state_.position.x, state_.position.z);
    const float surfaceMu  = std::max(0.55f, world.GetSurfaceFriction(surf));

    // Longitudinal drive force + ABS braking + seamless reverse brake + slope + aero drag
    float fLong = 0.0f;
    float fResist = 0.0f;
    const float staticNormal = spec_.massKg * kGravity;
    if (state_.grounded)
    {
        // Brief crisp torque dip on upshift (real automatic transmission feel!)
        const float shiftDip = (state_.shiftCooldownS > 0.14f && state_.gear >= 2) ? 0.58f : 1.0f;

        if (state_.gear >= 1 && throttle > 0.01f && !wantBrakeWhileFwd)
        {
            const float engT = EvaluateEngineTorqueNm(state_.engineRPM) * throttle * shiftDip;
            const float wheelT = engT * activeRatio * spec_.finalDrive * 0.89f;
            const float maxTraction = staticNormal * 0.62f * surfaceMu * spec_.pacejkaD;
            // Subtle launch torque punch below 8 m/s for snappy Forza-style takeoffs
            const float launchBoost = Lerp(1.18f, 1.0f, Smoothstep(0.0f, 10.0f, speedAbs));
            fLong += std::min((wheelT / spec_.wheelRadiusM) * launchBoost, maxTraction);
        }
        else if (state_.gear == -1 && brake > 0.01f && !wantBrakeWhileRev && vFwd > -15.0f)
        {
            const float engT = EvaluateEngineTorqueNm(state_.engineRPM) * brake;
            const float wheelT = engT * std::abs(spec_.reverseRatio) * spec_.finalDrive * 0.85f;
            fLong -= std::min(wheelT / spec_.wheelRadiusM, staticNormal * 0.48f * surfaceMu);
        }

        // ABS Braking when moving forward (brake pedal) OR when reversing (gas pedal)
        const float brakeReq = wantBrakeWhileFwd ? brake : (wantBrakeWhileRev ? throttle : 0.0f);
        if (brakeReq > 0.01f && std::abs(vFwd) > 0.08f)
        {
            const float reqBrake = brakeReq * spec_.maxBrakeForceN;
            const float gripMax = staticNormal * surfaceMu * spec_.pacejkaD;
            state_.absActive = (reqBrake > gripMax * 0.90f);
            fResist += std::min(reqBrake, gripMax) * (state_.absActive ? 0.95f : 1.0f);
        }
        else
        {
            state_.absActive = false;
        }

        if (input.handbrake && std::abs(vFwd) > 0.15f)
        {
            fResist += staticNormal * 0.34f * surfaceMu;
        }

        // Rolling resistance + gentle engine braking
        fResist += staticNormal * 0.015f + ((throttle < 0.02f && brake < 0.02f) ? 310.0f : 0.0f);
        // Realistic hill gravity (suppressed softly when parked flat at standstill!)
        const float hillSin = std::sin(state_.terrainPitchRad);
        fLong -= staticNormal * hillSin;
    }

    // Aerodynamic drag
    fLong -= 0.5f * 1.20f * spec_.dragAreaCdA * vFwd * std::abs(vFwd);

    // Hybrid Kinematic-to-Pacejka Lateral Physics (ZERO low-speed understeer jump, buttery high-speed carving!)
    float fLat = 0.0f;
    float yawTorque = 0.0f;
    float maxSkid = 0.0f;
    const float lf = spec_.wheelbaseM * 0.46f;
    const float lr = spec_.wheelbaseM * 0.54f;
    const float izz = spec_.massKg * (spec_.lengthM * spec_.lengthM + spec_.widthM * spec_.widthM) / 11.2f;

    // Estimate longitudinal load transfer (front dives under brake -> razor turn-in; rear squats under gas -> stability!)
    const float approxAccelLong = Clamp(fLong / spec_.massKg, -12.0f, 10.0f);
    const float loadShift = Clamp((approxAccelLong / kGravity) * (0.48f / spec_.wheelbaseM), -0.18f, 0.18f);
    const float fzF = staticNormal * Clamp((lr / spec_.wheelbaseM) - loadShift, 0.28f, 0.72f);
    const float fzR = staticNormal * Clamp((lf / spec_.wheelbaseM) + loadShift, 0.28f, 0.72f);

    if (state_.grounded && speedAbs > 0.18f)
    {
        // Dynamic Pacejka model blended smoothly above 2.0 m/s for seamless low-speed parking -> racing grip!
        const float dynBlend = Smoothstep(0.8f, 4.2f, speedAbs);
        const float vxSafe = (vFwd >= 0.0f ? 1.0f : -1.0f) * std::max(std::abs(vFwd), 2.4f);
        const float steerSign = (vFwd >= 0.0f) ? 1.0f : -1.0f;
        const float alphaF = std::atan2(vLat + lf * state_.yawRate, std::abs(vxSafe)) - steerSign * centerSteer;
        const float alphaR = std::atan2(vLat - lr * state_.yawRate, std::abs(vxSafe));

        // Progressive handbrake rear grip loss for silky controllable Forza drifts!
        const float rearGripScale = input.handbrake ? 0.36f : (state_.drifting ? 0.86f : 1.04f);
        const float fyF = -fzF * surfaceMu * PacejkaMagicFormula(alphaF, spec_.pacejkaB * 1.08f, spec_.pacejkaC, spec_.pacejkaD, spec_.pacejkaE);
        const float fyR = -fzR * surfaceMu * rearGripScale * PacejkaMagicFormula(alphaR, spec_.pacejkaB * 1.06f, spec_.pacejkaC, spec_.pacejkaD, spec_.pacejkaE);

        fLat = (fyF * std::cos(centerSteer) + fyR) * dynBlend;
        yawTorque = (lf * fyF * std::cos(centerSteer) - lr * fyR) * dynBlend;

        // Smooth bicycle kinematic yaw target at parking/crawling speeds (100% accurate reverse & U-turns!)
        if (dynBlend < 0.99f)
        {
            const float kinYawRate = (vFwd / spec_.wheelbaseM) * std::tan(centerSteer);
            state_.yawRate = Lerp(kinYawRate, state_.yawRate, dynBlend);
            vLat *= (0.85f + 0.15f * dynBlend);
        }

        state_.wheels[0].slipAngleRad = state_.wheels[1].slipAngleRad = alphaF;
        state_.wheels[2].slipAngleRad = state_.wheels[3].slipAngleRad = alphaR;
        maxSkid = std::max(std::abs(alphaF), std::abs(alphaR));
    }
    else if (state_.grounded)
    {
        vLat = ExpDecay(vLat, 0.0f, 18.0f, h);
        state_.yawRate = ExpDecay(state_.yawRate, 0.0f, 18.0f, h);
    }

    const float accelLongDrive = fLong / spec_.massKg;
    const float accelLat       = fLat / spec_.massKg;

    // Integrate local longitudinal velocity with EXACT zero-crossing friction clamp (ZERO standstill jitter!)
    float newVFwd = vFwd + (accelLongDrive + state_.yawRate * vLat) * h;
    const float decelDV = (fResist / spec_.massKg) * h;
    if (std::abs(newVFwd) <= decelDV)
    {
        newVFwd = 0.0f;
    }
    else
    {
        newVFwd -= (newVFwd > 0.0f ? 1.0f : -1.0f) * decelDV;
    }

    const float newVLat = vLat + (accelLat - state_.yawRate * vFwd) * h;
    vFwd = Clamp(newVFwd, -18.0f, 75.0f);
    vLat = Clamp(newVLat, -22.0f, 22.0f);

    // Rock-solid standstill lock (prevents rolling oscillation on mild curb slopes!)
    if (throttle < 0.03f && brake < 0.03f && std::abs(vFwd) < 0.08f && std::abs(vLat) < 0.08f)
    {
        vFwd = 0.0f;
        vLat = 0.0f;
        state_.yawRate = 0.0f;
    }

    state_.yawRate = Clamp(state_.yawRate + (yawTorque / izz) * h, -2.75f, 2.75f);

    // Smart Drift-Aware Progressive ESP (lets you hold silky cinema drifts while preventing ugly spinouts!)
    const bool counterSteering = (vLat * rawSteer > 0.2f);
    if (!input.handbrake)
    {
        const float espRate = counterSteering
            ? Lerp(0.95f, 1.65f, Smoothstep(8.0f, 38.0f, speedAbs))
            : Lerp(2.15f, 3.45f, Smoothstep(6.0f, 40.0f, speedAbs));
        state_.yawRate *= std::exp(-espRate * h);
        // Gentle straight-line lateral tracking assist (never snaps, just pure silk!)
        if (std::abs(rawSteer) < 0.08f && speedAbs > 2.5f)
        {
            vLat = ExpDecay(vLat, 0.0f, 5.8f, h);
        }
    }
    else
    {
        // Mild rotational cap during handbrake drift so the car glides around corners smoothly instead of beyblading!
        state_.yawRate = Clamp(state_.yawRate, -2.25f, 2.25f);
    }
    state_.yawRad += state_.yawRate * h;
    while (state_.yawRad >  kPi) state_.yawRad -= kTwoPi;
    while (state_.yawRad < -kPi) state_.yawRad += kTwoPi;

    // Weight transfer visual body pitch (squat/dive) & roll (corner lean) + plush 4-wheel suspension
    const float visualAccelLong = Clamp((fLong - (vFwd > 0.0f ? fResist : -fResist)) / spec_.massKg, -14.0f, 12.0f);
    const float targetPitch = Clamp(-visualAccelLong * 0.0042f, -0.058f, 0.058f);
    const float targetRoll  = Clamp(accelLat * 0.0052f, -0.072f, 0.072f);
    state_.bodyPitchRad = ExpDecay(state_.bodyPitchRad, targetPitch, 8.2f, h);
    state_.bodyRollRad  = ExpDecay(state_.bodyRollRad,  targetRoll,  7.6f, h);

    for (int i = 0; i < 4; ++i)
    {
        const float bumpOffset = wheelGroundY[i] - avgGroundY;
        const float pitchSign = (i < 2) ? -1.0f : 1.0f;
        const float rollSign  = (i % 2 == 0) ? -1.0f : 1.0f;
        const float targetComp = Clamp(
            0.32f + bumpOffset * 2.2f + pitchSign * state_.bodyPitchRad * 2.5f + rollSign * state_.bodyRollRad * 2.2f,
            0.0f, 1.0f);
        state_.wheels[i].compressionVel = (targetComp - state_.wheels[i].compression01) / h;
        state_.wheels[i].compression01 = ExpDecay(state_.wheels[i].compression01, targetComp, 18.0f, h);
        state_.wheels[i].normalLoadN = (staticNormal * 0.25f) * (0.5f + state_.wheels[i].compression01);
        state_.wheels[i].grounded = state_.grounded;
        state_.wheels[i].spinRad = std::fmod(state_.wheels[i].spinRad + (vFwd / spec_.wheelRadiusM) * h, kTwoPi * 32.0f);
        state_.wheels[i].skidding = (std::abs(state_.wheels[i].slipAngleRad) > 0.22f || (input.handbrake && i >= 2 && speedAbs > 3.5f));
    }

    state_.tireSqueal01 = Clamp((maxSkid - 0.17f) * 2.9f + (input.handbrake && speedAbs > 4.5f ? 0.52f : 0.0f), 0.0f, 1.0f);
    state_.drifting = (std::abs(vLat) > 2.0f && speedAbs > 6.5f);

    // Move car in world coordinates & follow Algiers hillside terrain cleanly
    const Vec3 nFwd{std::sin(state_.yawRad), 0.0f, -std::cos(state_.yawRad)};
    const Vec3 nRight{std::cos(state_.yawRad), 0.0f, std::sin(state_.yawRad)};
    state_.position.x += (nFwd.x * vFwd + nRight.x * vLat) * h;
    state_.position.z += (nFwd.z * vFwd + nRight.z * vLat) * h;
    const float newGroundY = world.SampleTerrainHeight(state_.position.x, state_.position.z);

    float vy = state_.velocity.y;
    if (state_.position.y - newGroundY > 0.26f)
    {
        vy -= kGravity * h;
        state_.position.y += vy * h;
        state_.grounded = false;
        if (state_.position.y <= newGroundY)
        {
            state_.position.y = newGroundY;
            // Soft landing chassis dip impulse!
            state_.bodyPitchRad = Clamp(state_.bodyPitchRad + std::min(0.025f, std::abs(vy) * 0.004f), -0.06f, 0.06f);
            vy = 0.0f;
            state_.grounded = true;
        }
    }
    else
    {
        // Plush hydraulic suspension smoothing over road cracks & speedbumps (ZERO wheel snap!)
        state_.position.y = std::max(newGroundY - 0.020f, ExpDecay(state_.position.y, newGroundY, 26.0f, h));
        vy = 0.0f;
        state_.grounded = true;
    }

    state_.velocity = nFwd * vFwd + nRight * vLat + Vec3{0.0f, vy, 0.0f};

    // Static building/monument collision sliding with safe zero-normal guard (ZERO snap/jitter!)
    bool collided = false;
    const float colRadius = spec_.widthM * 0.56f;
    const Vec3 pushed = world.ResolveStaticCollisionsXZ(state_.position, colRadius, collided);
    if (collided)
    {
        const Vec3 delta{pushed.x - state_.position.x, 0.0f, pushed.z - state_.position.z};
        const float dLen = delta.Length();
        if (dLen > 1e-4f)
        {
            const Vec3 normal = delta * (1.0f / dLen);
            const float vn = state_.velocity.Dot(normal);
            if (vn < 0.0f)
            {
                state_.impactSpeedMs = std::max(state_.impactSpeedMs, -vn);
                state_.velocity -= normal * (vn * 1.14f);
                state_.velocity.x *= 0.84f;
                state_.velocity.z *= 0.84f;
            }
        }
        state_.position.x = pushed.x;
        state_.position.z = pushed.z;
        const float wallG = world.SampleTerrainHeight(pushed.x, pushed.z);
        state_.position.y = std::max(wallG - 0.02f, ExpDecay(state_.position.y, wallG, 24.0f, h));
        state_.collidedThisStep = true;
    }

    // Hard NaN/Inf safety guard (ZERO physics explosion / void teleport glitches!)
    if (!std::isfinite(state_.position.x) || !std::isfinite(state_.position.y) || !std::isfinite(state_.position.z) ||
        !std::isfinite(state_.velocity.x) || !std::isfinite(state_.velocity.y) || !std::isfinite(state_.velocity.z) ||
        !std::isfinite(state_.yawRad) || !std::isfinite(state_.yawRate))
    {
        state_.velocity = {0.0f, 0.0f, 0.0f};
        state_.yawRate = 0.0f;
        state_.bodyPitchRad = 0.0f;
        state_.bodyRollRad = 0.0f;
        if (!std::isfinite(state_.yawRad)) state_.yawRad = 0.0f;
        if (!std::isfinite(state_.position.x)) state_.position.x = 0.0f;
        if (!std::isfinite(state_.position.z)) state_.position.z = 42.0f;
        state_.position.y = world.SampleTerrainHeight(state_.position.x, state_.position.z);
        vLat = 0.0f;
    }

    state_.lateralSpeedMs = vLat;
    state_.speedMs = std::hypot(state_.velocity.x, state_.velocity.z);
    state_.speedKmh = state_.speedMs * 3.6f;
}

} // namespace ElBahdja::Core
