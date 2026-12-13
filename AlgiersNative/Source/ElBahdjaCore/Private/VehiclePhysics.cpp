#include "VehiclePhysics.h"

namespace ElBahdja::Core
{

// v21.0.0 FORZA-GRADE: tire grip multiplier from carcass temperature (parabolic window peaking ~70-85 C)
inline float TireGripCurve(float tempC) noexcept
{
    if (tempC < 55.0f) return Lerp(0.84f, 1.02f, Clamp((tempC - 5.0f) / 50.0f, 0.0f, 1.0f));
    if (tempC <= 88.0f) return Lerp(1.02f, 1.07f, Clamp((tempC - 55.0f) / 33.0f, 0.0f, 1.0f));
    return Lerp(1.07f, 0.86f, Clamp((tempC - 88.0f) / 62.0f, 0.0f, 1.0f));
}

// v21.0.0 FORZA-GRADE: tread wear subtracts up to 14% peak grip at full history (track-day fatigue!)
inline float TireWearFactor(float wear01) noexcept
{
    return 1.0f - 0.14f * Clamp(wear01, 0.0f, 1.0f);
}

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
    const Vec3 collisionStart = state_.position;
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

    // Continuous wall sweep catches thin building edges between fixed physics substeps.
    const Vec3 requestedDelta{state_.position.x - collisionStart.x, 0.0f,
                              state_.position.z - collisionStart.z};
    Vec3 sweepNormal{};
    bool sweptCollision = false;
    const Vec3 sweepStart{collisionStart.x, state_.position.y, collisionStart.z};
    const Vec3 swept = world.SweepAndSlideStaticCollisionsXZ(sweepStart, requestedDelta, 0.68f,
                                                              sweepNormal, sweptCollision);
    state_.position.x = swept.x;
    state_.position.z = swept.z;

    bool depenetrated = false;
    const Vec3 pushed = world.ResolveStaticCollisionsXZ(state_.position, 0.68f, depenetrated);
    const bool collided = sweptCollision || depenetrated;
    if (collided)
    {
        Vec3 normal = sweepNormal;
        if (!sweptCollision)
        {
            const Vec3 deltaP{pushed.x - state_.position.x, 0.0f, pushed.z - state_.position.z};
            const float pLen = deltaP.Length();
            if (pLen > 1e-4f) normal = deltaP * (1.0f / pLen);
        }
        const float vn = state_.velocity.x * normal.x + state_.velocity.z * normal.z;
        if (vn < 0.0f)
        {
            state_.impactSpeedMs = std::max(state_.impactSpeedMs, -vn);
            const float bounce = std::min(-vn * 0.14f, 2.2f);
            state_.velocity.x += normal.x * (-vn + bounce);
            state_.velocity.z += normal.z * (-vn + bounce);
            state_.velocity.x *= 0.84f;
            state_.velocity.z *= 0.84f;
        }
        state_.position.x = pushed.x;
        state_.position.z = pushed.z;
        state_.collidedThisStep = true;
    }
    // Hard floor clamp guarantees TMAX NEVER falls through terrain, slopes, or seawall!
    {
        const float safeGY = std::max(world.SampleTerrainHeight(state_.position.x, state_.position.z), -0.20f);
        if (!std::isfinite(state_.position.y) || state_.position.y < safeGY)
        {
            state_.position.y = safeGY;
            if (state_.velocity.y < 0.0f) state_.velocity.y = 0.0f;
            state_.grounded = true;
        }
        state_.velocity.y = Clamp(state_.velocity.y, -24.0f, 10.0f);
    }
    state_.tireSqueal01 = Clamp(state_.wheelspin01 * 0.7f + (input.handbrake && speedAbs > 5.0f ? 0.5f : 0.0f) + Clamp(std::abs(vLat) * 0.05f, 0.0f, 0.5f), 0.0f, 1.0f);


    // Wheel spin angles
    state_.frontWheelSpinRad += (vFwd / spec_.frontTireRadiusM) * h;
    state_.rearWheelSpinRad  += ((vFwd * (1.0f + state_.slipRatio)) / spec_.rearTireRadiusM) * h;
    state_.speedMs  = std::hypot(state_.velocity.x, state_.velocity.z);
    state_.speedKmh = state_.speedMs * 3.6f;
}

// ============================================================================
// Yamaha YZF-R1 / Kawasaki ZX-10R / Yamaha MT-09 — Geared Hyper Sport Physics
// ============================================================================

SportBikeSimulator::SportBikeSimulator(const SportBikeSpec& spec)
    : spec_(spec)
{
    // Deterministic but distinct plate per bike (hash of the catalog id — Wilaya 16 series)
    uint64_t seed = 0x1BABE5ULL;
    for (const char c : spec_.id) seed = seed * 1315423911u + static_cast<uint8_t>(c);
    DeterministicRng rng(seed, 9ULL);
    state_.plate = AlgiersWorldData::GenerateWilayaPlate(rng, 9, 16);
}

void SportBikeSimulator::Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world)
{
    state_ = SportBikeState{};
    uint64_t seed = 0x1AB515E5ULL;
    for (const char c : spec_.id) seed = seed * 1315423911u + static_cast<uint8_t>(c);
    DeterministicRng rng(seed, 9ULL);
    state_.plate = AlgiersWorldData::GenerateWilayaPlate(rng, 9, 16);
    state_.position = {pos.x, world.SampleTerrainHeight(pos.x, pos.z), pos.z};
    state_.yawRad = yawRad;
    state_.engineRPM = spec_.idleRPM;
    state_.gear = 1;
    state_.grounded = true;
}

float SportBikeSimulator::GetGearRatio(int gear) const noexcept
{
    const int g = std::clamp(gear, 1, 6);
    return spec_.gearRatios[static_cast<size_t>(g - 1)];
}

float SportBikeSimulator::EvaluateEngineTorqueNm(float rpm) const noexcept
{
    const float r = Clamp(rpm, spec_.idleRPM, spec_.redlineRPM);
    // Crossplane inline-4 (CP4) / CP3 — fat midrange hump, hard top-end run.
    if (r <= spec_.maxTorqueRPM)
    {
        const float t = (r - spec_.idleRPM) / std::max(spec_.maxTorqueRPM - spec_.idleRPM, 200.0f);
        return spec_.maxTorqueNm * (0.60f + 0.40f * std::sin(t * kHalfPi));
    }
    const float t = (r - spec_.maxTorqueRPM) / std::max(spec_.redlineRPM - spec_.maxTorqueRPM, 200.0f);
    return spec_.maxTorqueNm * Clamp(1.0f - 0.26f * t * t, 0.42f, 1.0f);
}

void SportBikeSimulator::Step(const VehicleControlInput& input, const AlgiersWorldData& world, float dt)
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

void SportBikeSimulator::Substep(const VehicleControlInput& input, const AlgiersWorldData& world, float h)
{
    const Vec3 collisionStart = state_.position;
    const float throttle = Clamp(input.throttle, 0.0f, 1.0f);
    const float brake    = Clamp(input.brake, 0.0f, 1.0f);
    const float steerIn  = Clamp(input.steer, -1.0f, 1.0f);
    state_.headlightsOn  = input.headlights;
    state_.brakeLightOn  = (brake > 0.05f || input.handbrake);
    state_.throttlePosition01 = ExpDecay(state_.throttlePosition01, throttle, 11.0f, h);

    const Vec3 forward{std::sin(state_.yawRad), 0.0f, -std::cos(state_.yawRad)};
    const Vec3 right{std::cos(state_.yawRad), 0.0f, std::sin(state_.yawRad)};

    const float groundY = world.SampleTerrainHeight(state_.position.x, state_.position.z);
    const Vec3  groundN = world.SampleTerrainNormal(state_.position.x, state_.position.z);
    const SurfaceType surf = world.SampleSurfaceType(state_.position.x, state_.position.z);

    // v21.0.0: per-axle mu from hypersport tire temperatures (sticky soft rubber)
    const float surfMu = world.GetSurfaceFriction(surf);
    const float muF = surfMu * 1.22f * TireGripCurve(state_.frontTireTempC) * TireWearFactor(state_.tireWear01);
    const float muR = surfMu * 1.24f * TireGripCurve(state_.rearTireTempC)  * TireWearFactor(state_.tireWear01);
    const float mu  = 0.5f * (muF + muR);

    const float totalMass = spec_.wetMassKg + spec_.riderMassKg;
    float vFwd = state_.velocity.Dot(forward);
    float vLat = state_.velocity.Dot(right);
    const float speedAbs = std::abs(vFwd);

    // Aero downforce (v^2) — R1/ZX-10R winglets add genuine corner speed
    const float aeroDownforceN = (state_.grounded ? 1.0f : 0.0f) * 0.5f * 1.225f * spec_.downforceCdA * speedAbs * speedAbs;
    state_.downforceN = aeroDownforceN;

    const float altitude = state_.position.y - groundY;
    state_.grounded = (altitude <= 0.14f && state_.velocity.y <= 3.5f);

    const float slopeSin = Clamp(-forward.Dot(groundN), -0.45f, 0.45f);
    const float slopePitchRad = std::asin(slopeSin);

    // 6-speed close-ratio gearbox with chain final drive — auto-clutch, quickshift cuts
    if (state_.shiftCooldownS > 0.0f) state_.shiftCooldownS -= h;
    if (state_.engineRPM > spec_.redlineRPM * 0.905f && state_.gear < 6 && state_.shiftCooldownS <= 0.0f)
    {
        ++state_.gear;
        state_.shiftCooldownS = 0.32f;   // quickshifter cut ~120 ms of ignition
        state_.engineRPM *= 0.78f;
    }
    else if (state_.engineRPM < 2650.0f && state_.gear > 1 && state_.shiftCooldownS <= 0.0f)
    {
        --state_.gear;
        state_.shiftCooldownS = 0.30f;
        state_.engineRPM *= 1.22f;
    }
    const float gearRatio = GetGearRatio(state_.gear);
    const float gearTractionRatio = gearRatio * spec_.primaryRatio * spec_.finalRatio * spec_.chainEfficiency;

    const float wheelRPM = (speedAbs / (kTwoPi * spec_.rearTireRadiusM)) * 60.0f;
    const float coupledRPM = wheelRPM * gearTractionRatio;
    const float targetRPM = std::max(
        spec_.idleRPM + throttle * 5600.0f,
        coupledRPM + throttle * 780.0f
    );
    state_.engineRPM = Clamp(ExpDecay(state_.engineRPM, targetRPM, 10.5f, h), spec_.idleRPM, spec_.redlineRPM);
    state_.exhaustHeat01 = ExpDecay(state_.exhaustHeat01, Clamp(throttle * 0.72f + speedAbs * 0.003f, 0.08f, 1.0f), 0.6f, h);

    // Longitudinal drive & braking forces
    float fLong = 0.0f;
    const float shiftCut = (state_.shiftCooldownS > 0.14f) ? 0.0f : 1.0f;   // quickshifter ignition cut
    const float clutchSlip = Smoothstep(spec_.idleRPM - 150.0f, spec_.idleRPM + 1200.0f, state_.engineRPM);
    if (state_.grounded)
    {
        if (throttle > 0.01f && vFwd * 3.6f < spec_.topSpeedKmh)
        {
            const float engTorque = EvaluateEngineTorqueNm(state_.engineRPM) * throttle * clutchSlip * shiftCut;
            const float wheelTorque = engTorque * gearTractionRatio;
            const float maxTraction = (totalMass * kGravity + aeroDownforceN) * muR * 0.72f;
            const float wheelF = wheelTorque / spec_.rearTireRadiusM;
            if (wheelF > maxTraction)
            {
                const float excess = wheelF - maxTraction;
                fLong += maxTraction + excess * 0.20f;   // chain TC steps in (S-KTRC / TCS)
                state_.wheelspin01 = ExpDecay(state_.wheelspin01, Clamp(excess / (maxTraction * 0.8f + 1.0f), 0.0f, 1.0f), 6.5f, h);
                state_.slipRatio = Clamp(excess / std::max(maxTraction, 1.0f), 0.0f, 0.42f);
            }
            else
            {
                fLong += wheelF;
                state_.wheelspin01 = ExpDecay(state_.wheelspin01, 0.0f, 9.0f, h);
                state_.slipRatio = ExpDecay(state_.slipRatio, 0.0f, 10.0f, h);
            }
        }
        else
        {
            state_.slipRatio = ExpDecay(state_.slipRatio, 0.0f, 10.0f, h);
            state_.wheelspin01 = ExpDecay(state_.wheelspin01, 0.0f, 9.0f, h);
        }

        // Engine braking when off throttle (closed butterflies + chain drag)
        if (throttle < 0.02f && speedAbs > 0.4f)
        {
            fLong -= (vFwd > 0.0f ? 1.0f : -1.0f) * (150.0f + 9.5f * speedAbs);
        }

        // Radial monobloc ABS brakes front + rear (reverse crawl from standstill)
        const float maxBrakeForce = (spec_.maxFrontBrakeTorqueNm / spec_.frontTireRadiusM) +
                                    (spec_.maxRearBrakeTorqueNm / spec_.rearTireRadiusM);
        const float gripLimit = (totalMass * kGravity + aeroDownforceN) * mu * 0.96f;
        if (brake > 0.01f)
        {
            if (vFwd > 0.35f)
            {
                const float req = brake * maxBrakeForce;
                state_.absActive = (req > gripLimit * 0.92f);
                state_.brakeLockup01 = ExpDecay(state_.brakeLockup01,
                    Clamp((req - gripLimit) / (gripLimit * 0.55f + 1.0f), 0.0f, 1.0f), 8.0f, h);
                const float absMod = state_.absActive ? 0.94f : 1.0f;
                fLong -= std::min(req, gripLimit) * absMod;
            }
            else if (vFwd > -2.6f)
            {
                fLong -= brake * 460.0f;
                state_.absActive = false;
                state_.brakeLockup01 = ExpDecay(state_.brakeLockup01, 0.0f, 9.0f, h);
            }
        }
        else
        {
            state_.absActive = false;
            state_.brakeLockup01 = ExpDecay(state_.brakeLockup01, 0.0f, 9.0f, h);
        }

        // Rear handbrake drift kick (Algiers hairpins)
        if (input.handbrake && speedAbs > 2.5f)
        {
            fLong -= (vFwd > 0.0f ? 1.0f : -1.0f) * gripLimit * 0.42f;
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

    if (brake > 0.25f && std::abs(vFwd) < 0.25f && throttle < 0.05f)
    {
        vFwd = 0.0f;
    }

    // Dynamic lean & counter-steering kinematics (hypersport geometry)
    const float speedForLean = Clamp(speedAbs / 19.0f, 0.0f, 1.0f);
    const float maxLeanRad = DegToRad(spec_.maxLeanAngleDeg);
    const float targetLean = steerIn * maxLeanRad * Smoothstep(0.6f, 17.0f, speedAbs);
    const float leanStiff = Lerp(30.0f, 56.0f, speedForLean);
    const float leanDamp  = Lerp(9.8f, 13.4f, speedForLean);
    const float leanAccel = (targetLean - state_.leanRad) * leanStiff - state_.leanRate * leanDamp;
    state_.leanRate += leanAccel * h;
    state_.leanRad = Clamp(state_.leanRad + state_.leanRate * h, -maxLeanRad, maxLeanRad);

    const float targetCounter = (speedAbs > 6.0f) ? -Clamp(leanAccel * 0.015f, -0.14f, 0.14f) : 0.0f;
    state_.counterSteerOffset = ExpDecay(state_.counterSteerOffset, targetCounter, 14.0f, h);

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
            const float sign = (vFwd >= 0.0f) ? 1.0f : -1.0f;
            const float driftBoost = (input.handbrake ? 1.38f : 1.0f);
            yawRateTarget = sign * (kGravity * std::tan(state_.leanRad) / std::max(speedAbs, 4.5f)) * 1.18f * driftBoost;
        }
    }
    state_.yawRate = ExpDecay(state_.yawRate, Clamp(yawRateTarget, -2.45f, 2.45f), 9.0f, h);
    state_.yawRad += state_.yawRate * h;

    const float latDamp = state_.grounded ? (input.handbrake ? 2.4f : 11.5f) : 0.25f;
    if (input.handbrake && state_.grounded && speedAbs > 6.5f)
    {
        vLat += -steerIn * 4.1f * h;
        state_.drifting = std::abs(vLat) > 1.2f;
    }
    else
    {
        state_.drifting = false;
    }
    vLat = ExpDecay(vLat, 0.0f, latDamp, h);

    const float lowVisual = steerIn * DegToRad(spec_.maxSteerAngleDeg) * (1.0f - Smoothstep(2.0f, 15.0f, speedAbs));
    state_.steerVisualRad = ExpDecay(state_.steerVisualRad, lowVisual + state_.leanRad * 0.24f + state_.counterSteerOffset, 15.0f, h);

    // Suspension pitch transfer (fork dive / squat / launch wheelie)
    const float diveComp = Clamp(-accelLong * 0.0088f, -0.026f, 0.070f);
    const float squatComp = Clamp(accelLong * 0.0082f, -0.021f, 0.064f);
    const float bumpPulse = world.SampleSpeedBumpOffset(state_.position.x, state_.position.z) * 0.55f;
    state_.frontForkCompM = ExpDecay(state_.frontForkCompM, Clamp(0.030f + diveComp + bumpPulse, 0.0f, spec_.frontForkTravelM), 16.5f, h);
    state_.rearShockCompM = ExpDecay(state_.rearShockCompM, Clamp(0.034f + squatComp + bumpPulse, 0.0f, spec_.rearSwingarmTravelM), 14.5f, h);

    float targetWheelie = 0.0f;
    if (input.wheelieLean && throttle > 0.65f && speedAbs > 3.5f && speedAbs < 30.0f && state_.grounded)
    {
        targetWheelie = DegToRad(28.0f) * throttle * (1.0f - speedAbs / 42.0f);
    }
    state_.wheelieAngleRad = ExpDecay(state_.wheelieAngleRad, targetWheelie, 5.4f, h);
    const float dynamicPitch = (state_.rearShockCompM - state_.frontForkCompM) / spec_.wheelbaseM;
    state_.pitchRad = ExpDecay(state_.pitchRad, slopePitchRad + dynamicPitch + state_.wheelieAngleRad, 11.0f, h);

    // Reconstruct world velocity & vertical motion (crest launches)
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
            state_.frontForkCompM = Clamp(state_.frontForkCompM + std::abs(vy) * 0.015f, 0.0f, spec_.frontForkTravelM);
            state_.rearShockCompM = Clamp(state_.rearShockCompM + std::abs(vy) * 0.017f, 0.0f, spec_.rearSwingarmTravelM);
            vy = 0.0f;
            state_.grounded = true;
        }
    }

    state_.velocity = newFwd * vFwd + newRight * vLat + Vec3{0.0f, vy, 0.0f};

    // Continuous wall sweep catches thin building edges between fixed physics substeps.
    const Vec3 requestedDelta{state_.position.x - collisionStart.x, 0.0f,
                              state_.position.z - collisionStart.z};
    Vec3 sweepNormal{};
    bool sweptCollision = false;
    const Vec3 sweepStart{collisionStart.x, state_.position.y, collisionStart.z};
    const Vec3 swept = world.SweepAndSlideStaticCollisionsXZ(sweepStart, requestedDelta, 0.66f,
                                                              sweepNormal, sweptCollision);
    state_.position.x = swept.x;
    state_.position.z = swept.z;

    bool depenetrated = false;
    const Vec3 pushed = world.ResolveStaticCollisionsXZ(state_.position, 0.66f, depenetrated);
    const bool collided = sweptCollision || depenetrated;
    if (collided)
    {
        Vec3 normal = sweepNormal;
        if (!sweptCollision)
        {
            const Vec3 deltaP{pushed.x - state_.position.x, 0.0f, pushed.z - state_.position.z};
            const float pLen = deltaP.Length();
            if (pLen > 1e-4f) normal = deltaP * (1.0f / pLen);
        }
        const float vn = state_.velocity.x * normal.x + state_.velocity.z * normal.z;
        if (vn < 0.0f)
        {
            state_.impactSpeedMs = std::max(state_.impactSpeedMs, -vn);
            const float bounce = std::min(-vn * 0.15f, 2.3f);
            state_.velocity.x += normal.x * (-vn + bounce);
            state_.velocity.z += normal.z * (-vn + bounce);
            state_.velocity.x *= 0.83f;
            state_.velocity.z *= 0.83f;
        }
        state_.position.x = pushed.x;
        state_.position.z = pushed.z;
        state_.collidedThisStep = true;
    }
    {
        const float safeGY = std::max(world.SampleTerrainHeight(state_.position.x, state_.position.z), -0.20f);
        if (!std::isfinite(state_.position.y) || state_.position.y < safeGY)
        {
            state_.position.y = safeGY;
            if (state_.velocity.y < 0.0f) state_.velocity.y = 0.0f;
            state_.grounded = true;
        }
        state_.velocity.y = Clamp(state_.velocity.y, -24.0f, 10.0f);
    }

    // v21.0.0: tire thermal & wear — wheelspin & lockup cook the rear/front rubber
    {
        const float spinHeat = state_.wheelspin01 * 30.0f;
        const float slideHeat = std::abs(vLat) * 3.4f + state_.brakeLockup01 * 14.0f;
        const float cooling = 3.4f + speedAbs * 0.095f;
        state_.frontTireTempC += (slideHeat * 0.75f - (state_.frontTireTempC - 22.0f) * 0.018f * cooling) * h;
        state_.rearTireTempC  += (spinHeat + slideHeat * 0.55f - (state_.rearTireTempC  - 22.0f) * 0.018f * cooling) * h;
        state_.frontTireTempC = Clamp(state_.frontTireTempC, 5.0f, 175.0f);
        state_.rearTireTempC  = Clamp(state_.rearTireTempC,  5.0f, 175.0f);
        const float wearRate = (state_.wheelspin01 * 0.00060f + state_.brakeLockup01 * 0.00034f
                              + std::abs(vLat) * 0.00010f + throttle * 0.00004f) * (0.6f + speedAbs * 0.02f);
        state_.tireWear01 = Clamp(state_.tireWear01 + wearRate * h, 0.0f, 1.0f);
    }

    state_.tireSqueal01 = Clamp(state_.wheelspin01 * 0.75f + state_.brakeLockup01 * 0.7f
                              + (input.handbrake && speedAbs > 5.0f ? 0.5f : 0.0f)
                              + Clamp(std::abs(vLat) * 0.055f, 0.0f, 0.55f), 0.0f, 1.0f);

    // Wheel spin angles
    state_.frontWheelSpinRad += (vFwd / spec_.frontTireRadiusM) * h;
    state_.rearWheelSpinRad  += ((vFwd * (1.0f + state_.slipRatio)) / spec_.rearTireRadiusM) * h;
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
    const Vec3 collisionStart = state_.position;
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
    const float speedSteerScale = Lerp(1.08f, 0.30f, Smoothstep(7.0f, 44.0f, speedAbs));
    const float returnRate = (std::abs(rawSteer) < 0.04f) ? 14.5f : 11.8f;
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

    // v17.0.0: Rock-solid parked handbrake lock — parked cars NEVER creep, roll backward on slopes, or shift to reverse!
    if (input.handbrake && throttle < 0.02f && brake < 0.02f && speedAbs < 0.35f && state_.grounded)
    {
        state_.gear = 1;
        state_.velocity.x = 0.0f;
        state_.velocity.z = 0.0f;
        state_.yawRate = 0.0f;
        state_.speedMs = 0.0f;
        state_.speedKmh = 0.0f;
        state_.absActive = false;
        state_.reverseLightsOn = false;
        state_.brakeLightsOn = false;
        state_.engineRPM = Clamp(ExpDecay(state_.engineRPM, spec_.idleRPM, 10.0f, h), spec_.idleRPM, spec_.redlineRPM);
        state_.bodyPitchRad = ExpDecay(state_.bodyPitchRad, 0.0f, 10.0f, h);
        state_.bodyRollRad  = ExpDecay(state_.bodyRollRad,  0.0f, 10.0f, h);
        const float safeGY = std::max(world.SampleTerrainHeight(state_.position.x, state_.position.z), -0.20f);
        state_.position.y = safeGY;
        state_.velocity.y = 0.0f;
        return;
    }

    // Automatic transmission shifting & crisp responsive reverse gear transition (NEVER enter reverse while handbrake held!)
    state_.shiftCooldownS = std::max(0.0f, state_.shiftCooldownS - h);
    if (!input.handbrake && state_.gear >= 1 && vFwd < 0.65f && brake > 0.32f && throttle < 0.05f)
    {
        state_.gear = -1;
        state_.shiftCooldownS = 0.20f;
    }
    else if (state_.gear == -1 && (input.handbrake || (throttle > 0.08f && vFwd > -0.95f)))
    {
        state_.gear = 1;
        state_.shiftCooldownS = 0.20f;
    }

    const float activeRatio = (state_.gear == -1)
        ? spec_.reverseRatio
        : spec_.gearRatios[static_cast<size_t>(Clamp(state_.gear, 1, spec_.forwardGears) - 1)];

    const float wheelRPM = (std::abs(vFwd) / (kTwoPi * spec_.wheelRadiusM)) * 60.0f;
    const float driveRPM = wheelRPM * std::abs(activeRatio) * spec_.finalDrive;
    const float freeRPM  = spec_.idleRPM + (state_.gear == -1 ? brake : throttle) * 2600.0f;
    state_.engineRPM = Clamp(ExpDecay(state_.engineRPM, std::max(driveRPM, freeRPM), 11.0f, h),
                             spec_.idleRPM, spec_.redlineRPM);

    if (state_.gear >= 1 && state_.shiftCooldownS <= 0.0f)
    {
        if (state_.engineRPM > spec_.redlineRPM * 0.90f && state_.gear < spec_.forwardGears && throttle > 0.2f)
        {
            state_.gear++;
            state_.shiftCooldownS = 0.28f;
        }
        else if (state_.engineRPM < spec_.peakTorqueRPM * 0.56f && state_.gear > 1)
        {
            state_.gear--;
            state_.shiftCooldownS = 0.28f;
        }
    }

    state_.reverseLightsOn = (state_.gear == -1);
    state_.brakeLightsOn   = (state_.gear >= 1 && brake > 0.05f) || input.handbrake;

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
    std::array<float, 4> wheelNormalLoads{{
        spec_.massKg * kGravity * 0.25f,
        spec_.massKg * kGravity * 0.25f,
        spec_.massKg * kGravity * 0.25f,
        spec_.massKg * kGravity * 0.25f
    }};
    const float frontY = 0.5f * (wheelGroundY[0] + wheelGroundY[1]);
    const float rearY  = 0.5f * (wheelGroundY[2] + wheelGroundY[3]);
    const float leftY  = 0.5f * (wheelGroundY[0] + wheelGroundY[2]);
    const float rightY = 0.5f * (wheelGroundY[1] + wheelGroundY[3]);

    // v13.0.0: Plush damped terrain pitch/roll absorption over Algerian hillside slopes & dodane speedbumps!
    const float rawTPitch = std::atan2(frontY - rearY, spec_.wheelbaseM);
    const float rawTRoll  = std::atan2(leftY - rightY, spec_.trackWidthM);
    state_.terrainPitchRad = ExpDecay(state_.terrainPitchRad, rawTPitch, 12.5f, h);
    state_.terrainRollRad  = ExpDecay(state_.terrainRollRad,  rawTRoll,  12.5f, h);

    const SurfaceType surf = world.SampleSurfaceType(state_.position.x, state_.position.z);
    const float surfaceMuBase  = world.GetSurfaceFriction(surf);

    // v21.0.0 FORZA-GRADE: aerodynamic downforce (v^2, ClA per spec, zero in the air)
    const float speedSq = vFwd * vFwd + vLat * vLat;
    const float aeroDownforceN = (state_.grounded ? 1.0f : 0.0f) * 0.5f * 1.225f * spec_.downforceCdA * speedSq;
    const float aeroFrontN = aeroDownforceN * spec_.aeroBalanceFront01;
    const float aeroRearN  = aeroDownforceN * (1.0f - spec_.aeroBalanceFront01);
    state_.downforceN = aeroDownforceN;

    // v21.0.0: per-axle grip from tire temperature & tread wear (cold = greasy, worn = greasy)
    const float tempF = 0.5f * (state_.tireTempC[0] + state_.tireTempC[1]);
    const float tempR = 0.5f * (state_.tireTempC[2] + state_.tireTempC[3]);
    const float wearF = 0.5f * (state_.tireWear01[0] + state_.tireWear01[1]);
    const float wearR = 0.5f * (state_.tireWear01[2] + state_.tireWear01[3]);
    const float muFront = surfaceMuBase * TireGripCurve(tempF) * TireWearFactor(wearF);
    const float muRear  = surfaceMuBase * TireGripCurve(tempR) * TireWearFactor(wearR);
    const float surfaceMu = 0.5f * (muFront + muRear);

    // Longitudinal drive force + brake + slope + aero drag
    float fLong = 0.0f;
    const float staticNormal = spec_.massKg * kGravity;
    if (state_.grounded)
    {
        if (state_.gear >= 1 && throttle > 0.01f)
        {
            const float engT = EvaluateEngineTorqueNm(state_.engineRPM) * throttle;
            const float wheelT = engT * activeRatio * spec_.finalDrive * 0.87f;
            const float wheelF = wheelT / spec_.wheelRadiusM;
            // FWD driven axle: static share + aero downforce pressing the nose down
            const float maxTraction = (staticNormal * 0.58f + aeroFrontN) * muFront * spec_.pacejkaD;
            if (wheelF > maxTraction)
            {
                // v21.0.0: breaking loose — wheels spin, excess torque is lost, tail stability assisted
                const float excess = wheelF - maxTraction;
                fLong += maxTraction + excess * 0.22f;
                state_.wheelspin01 = ExpDecay(state_.wheelspin01, Clamp(excess / (maxTraction * 0.85f + 1.0f), 0.0f, 1.0f), 7.0f, h);
            }
            else
            {
                fLong += wheelF;
                state_.wheelspin01 = ExpDecay(state_.wheelspin01, 0.0f, 9.0f, h);
            }
        }
        else if (!input.handbrake && state_.gear == -1 && brake > 0.01f && vFwd > -12.0f)
        {
            const float engT = EvaluateEngineTorqueNm(state_.engineRPM) * brake;
            const float wheelT = engT * std::abs(spec_.reverseRatio) * spec_.finalDrive * 0.82f;
            fLong -= std::min(wheelT / spec_.wheelRadiusM, (staticNormal * 0.45f + aeroFrontN * 0.5f) * muFront);
        }

        // Braking when moving forward
        if (state_.gear >= 1 && brake > 0.01f && std::abs(vFwd) > 0.1f)
        {
            const float reqBrake = brake * spec_.maxBrakeForceN;
            const float gripMax = (staticNormal + aeroDownforceN) * surfaceMu * spec_.pacejkaD;
            state_.absActive = (reqBrake > gripMax * 0.92f);
            // v21.0.0: fade & lockup tracking (locked wheels plough & lose steering authority!)
            state_.brakeLockup01 = ExpDecay(state_.brakeLockup01,
                                            Clamp((reqBrake - gripMax) / (gripMax * 0.55f + 1.0f), 0.0f, 1.0f), 8.0f, h);
            fLong -= (vFwd > 0.0f ? 1.0f : -1.0f) * std::min(reqBrake, gripMax) * (state_.absActive ? 0.95f : 1.0f);
        }
        else
        {
            state_.absActive = false;
            state_.brakeLockup01 = ExpDecay(state_.brakeLockup01, 0.0f, 9.0f, h);
        }

        if (input.handbrake)
        {
            if (std::abs(vFwd) > 0.06f)
            {
                fLong -= (vFwd > 0.0f ? 1.0f : -1.0f) * staticNormal * 0.68f * surfaceMu;
            }
            else if (throttle < 0.02f)
            {
                vFwd = 0.0f;
            }
        }

        // Rolling resistance + engine braking + hill slope (handbrake cancels slope rollback!)
        if (std::abs(vFwd) > 0.05f)
        {
            fLong -= (vFwd > 0.0f ? 1.0f : -1.0f) * (staticNormal * 0.015f + (throttle < 0.02f ? 280.0f : 0.0f));
        }
        if (!input.handbrake || std::abs(vFwd) > 0.25f)
        {
            fLong -= staticNormal * std::sin(state_.terrainPitchRad);
        }
    }

    // Aerodynamic drag
    fLong -= 0.5f * 1.20f * spec_.dragAreaCdA * vFwd * std::abs(vFwd);

    // Pacejka lateral bicycle-extended tire forces (front & rear axle)
    float fLat = 0.0f;
    float yawTorque = 0.0f;
    float maxSkid = 0.0f;
    const float lf = spec_.wheelbaseM * 0.46f; // Slightly front-heavy FWD Algerian sedans/hatches
    const float lr = spec_.wheelbaseM * 0.54f;
    const float izz = spec_.massKg * (spec_.lengthM * spec_.lengthM + spec_.widthM * spec_.widthM) / 11.5f;

    if (state_.grounded && speedAbs > 0.35f)
    {
        const float vxSafe = (vFwd >= 0.0f ? 1.0f : -1.0f) * std::max(std::abs(vFwd), 1.8f);
        const float alphaF = std::atan2(vLat + lf * state_.yawRate, std::abs(vxSafe)) - (vFwd >= 0.0f ? centerSteer : -centerSteer);
        const float alphaR = std::atan2(vLat - lr * state_.yawRate, std::abs(vxSafe));

        const float rearGripScale = input.handbrake ? 0.34f : 1.0f;
        // v21.0.0 FORZA-GRADE: lateral load transfer from real lateral acceleration (not a constant)
        // In body coordinates, steady cornering acceleration is forward speed * yaw rate.
        // vLat is near zero in a clean turn, so using it here silently disabled load transfer.
        const float latAccelEst = vFwd * state_.yawRate;
        const float latTransfer = (spec_.massKg * latAccelEst * spec_.cgHeightM) / spec_.trackWidthM;
        const float latF = 0.5f * latTransfer;
        const float latR = 0.5f * latTransfer;
        // v20.0.0+v21.0.0: longitudinal + aero downforce combined with true cg height transfer
        const float longAccelEst = fLong / spec_.massKg;
        const float axleTransfer = (spec_.massKg * longAccelEst * spec_.cgHeightM) / spec_.wheelbaseM;
        const float fzF = Clamp((staticNormal + aeroDownforceN) * (lr / spec_.wheelbaseM) + aeroFrontN - axleTransfer, 0.06f * staticNormal, 1.9f * staticNormal);
        const float fzR = Clamp((staticNormal + aeroDownforceN) * (lf / spec_.wheelbaseM) + aeroRearN  + axleTransfer, 0.06f * staticNormal, 1.9f * staticNormal);

        // v20.0.0: combined-slip friction ellipse — hard braking/throttle consumes lateral grip
        const float longSaturation = Clamp(std::abs(fLong) / std::max(staticNormal * surfaceMu * spec_.pacejkaD, 1.0f), 0.0f, 1.0f);
        const float combinedGripScale = 0.35f + 0.65f * std::sqrt(std::max(0.0f, 1.0f - longSaturation * longSaturation));

        // v21.0.0: per-axle mu from tire temperature & wear (cold/worn tires greasy)
        const float fyF = -fzF * muFront * combinedGripScale * PacejkaMagicFormula(alphaF, spec_.pacejkaB, spec_.pacejkaC, spec_.pacejkaD, spec_.pacejkaE);
        const float fyR = -fzR * muRear  * rearGripScale * combinedGripScale * PacejkaMagicFormula(alphaR, spec_.pacejkaB * 1.05f, spec_.pacejkaC, spec_.pacejkaD, spec_.pacejkaE);

        fLat = fyF * std::cos(centerSteer) + fyR;
        yawTorque = lf * fyF * std::cos(centerSteer) - lr * fyR;

        state_.wheels[0].slipAngleRad = state_.wheels[1].slipAngleRad = alphaF;
        state_.wheels[2].slipAngleRad = state_.wheels[3].slipAngleRad = alphaR;
        maxSkid = std::max(std::abs(alphaF), std::abs(alphaR));

        // Per-wheel vertical loads (skid-mark density, suspension force)
        wheelNormalLoads[0] = Clamp(fzF - latF, 0.04f * staticNormal, 1.7f * staticNormal);
        wheelNormalLoads[1] = Clamp(fzF + latF, 0.04f * staticNormal, 1.7f * staticNormal);
        wheelNormalLoads[2] = Clamp(fzR - latR, 0.04f * staticNormal, 1.7f * staticNormal);
        wheelNormalLoads[3] = Clamp(fzR + latR, 0.04f * staticNormal, 1.7f * staticNormal);
    }
    else if (state_.grounded)
    {
        vLat = ExpDecay(vLat, 0.0f, 14.0f, h);
        state_.yawRate = ExpDecay(state_.yawRate, 0.0f, 14.0f, h);
    }

    const float accelLong = fLong / spec_.massKg;
    const float accelLat  = fLat / spec_.massKg;

    // Integrate local velocities (including centripetal rotation coupling)
    const float newVFwd = vFwd + (accelLong + state_.yawRate * vLat) * h;
    const float newVLat = vLat + (accelLat - state_.yawRate * vFwd) * h;
    vFwd = newVFwd;
    vLat = Clamp(newVLat, -25.0f, 25.0f);

    if (brake > 0.25f && throttle < 0.05f && std::abs(vFwd) < 0.2f && state_.gear >= 1)
    {
        vFwd = 0.0f;
        vLat = 0.0f;
    }

    state_.yawRate = Clamp(state_.yawRate + (yawTorque / izz) * h, -2.85f, 2.85f);
    // v13.0.0: Intelligent progressive ESP yaw damping + subtle lateral grip assist -> buttery silky driving!
    if (!input.handbrake)
    {
        const float espRate = Lerp(1.85f, 3.10f, Smoothstep(8.0f, 38.0f, speedAbs));
        state_.yawRate *= std::exp(-espRate * h);
        // Smoothly damp unwanted sideways slide jitter when steering straight
        if (std::abs(rawSteer) < 0.10f && speedAbs > 3.0f)
        {
            vLat = ExpDecay(vLat, 0.0f, 5.2f, h);
        }
    }
    state_.steerAngleRad = centerSteer;
    state_.yawRad += state_.yawRate * h;

    // Weight transfer visual body pitch & roll + plush 4-wheel suspension compression
    const float targetPitch = Clamp(-accelLong * 0.0038f, -0.055f, 0.055f);
    const float targetRoll  = Clamp(accelLat * 0.0048f, -0.068f, 0.068f);
    state_.bodyPitchRad = ExpDecay(state_.bodyPitchRad, targetPitch, 7.8f, h);
    state_.bodyRollRad  = ExpDecay(state_.bodyRollRad,  targetRoll,  7.2f, h);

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
        state_.wheels[i].normalLoadN = wheelNormalLoads[static_cast<size_t>(i)];
        state_.wheels[i].grounded = state_.grounded;
        state_.wheels[i].spinRad += (vFwd / spec_.wheelRadiusM) * h;
        state_.wheels[i].skidding = (std::abs(state_.wheels[i].slipAngleRad) > 0.24f || (input.handbrake && i >= 2 && speedAbs > 4.0f) || state_.wheelspin01 > 0.55f || state_.brakeLockup01 > 0.6f);
    }

    // v21.0.0 FORZA-GRADE: tire thermal & wear model — sliding/spin/lockup build heat; airflow cools
    for (int i = 0; i < 4; ++i)
    {
        const float slipWork = std::abs(state_.wheels[i].slipAngleRad);
        float heatSrc = slipWork * 26.0f + state_.wheelspin01 * (i >= 2 ? 34.0f : 8.0f) + state_.brakeLockup01 * 18.0f;
        if (i < 2 && input.brake > 0.05f) heatSrc += input.brake * 6.0f;         // brakes soak the fronts
        const float cooling = 3.2f + speedAbs * 0.085f;
        state_.tireTempC[i] += (heatSrc - (state_.tireTempC[i] - 22.0f) * 0.018f * cooling) * h;
        state_.tireTempC[i] = Clamp(state_.tireTempC[i], 5.0f, 165.0f);
        const float wearRate = (slipWork * 0.00042f + state_.wheelspin01 * (i >= 2 ? 0.00065f : 0.00012f)
                              + state_.brakeLockup01 * 0.00038f + std::abs(input.throttle) * 0.00005f) * (0.6f + speedAbs * 0.02f);
        state_.tireWear01[i] = Clamp(state_.tireWear01[i] + wearRate * h, 0.0f, 1.0f);
    }

    state_.tireSqueal01 = Clamp((maxSkid - 0.18f) * 2.8f + (input.handbrake && speedAbs > 5.0f ? 0.5f : 0.0f), 0.0f, 1.0f);
    state_.drifting = (std::abs(vLat) > 2.2f && speedAbs > 7.5f);

    // Move car in world coordinates & follow Algiers hillside terrain cleanly (v15.0.0: zero sink / zero flip launch!)
    const Vec3 nFwd{std::sin(state_.yawRad), 0.0f, -std::cos(state_.yawRad)};
    const Vec3 nRight{std::cos(state_.yawRad), 0.0f, std::sin(state_.yawRad)};
    const float stepX = (nFwd.x * vFwd + nRight.x * vLat) * h;
    const float stepZ = (nFwd.z * vFwd + nRight.z * vLat) * h;
    if (std::isfinite(stepX) && std::isfinite(stepZ))
    {
        state_.position.x += Clamp(stepX, -2.5f, 2.5f);
        state_.position.z += Clamp(stepZ, -2.5f, 2.5f);
    }
    const float newGroundY = std::max(world.SampleTerrainHeight(state_.position.x, state_.position.z), -0.20f);

    float vy = Clamp(state_.velocity.y, -24.0f, 9.0f);
    if (state_.position.y - newGroundY > 0.24f)
    {
        vy = std::max(vy - kGravity * h, -24.0f);
        state_.position.y += vy * h;
        state_.grounded = false;
        if (state_.position.y <= newGroundY)
        {
            state_.position.y = newGroundY;
            vy = 0.0f;
            state_.grounded = true;
        }
    }
    else
    {
        // v15.0.0: Plush hydraulic suspension smoothing NEVER dipping below asphalt surface!
        state_.position.y = std::max(newGroundY, ExpDecay(state_.position.y, newGroundY, 26.0f, h));
        vy = 0.0f;
        state_.grounded = true;
    }

    state_.velocity = nFwd * vFwd + nRight * vLat + Vec3{0.0f, vy, 0.0f};

    // Continuous wall sweep catches thin building edges between fixed physics substeps.
    const float colRadius = spec_.widthM * 0.56f;
    const Vec3 requestedDelta{state_.position.x - collisionStart.x, 0.0f,
                              state_.position.z - collisionStart.z};
    Vec3 sweepNormal{};
    bool sweptCollision = false;
    const Vec3 sweepStart{collisionStart.x, state_.position.y, collisionStart.z};
    const Vec3 swept = world.SweepAndSlideStaticCollisionsXZ(sweepStart, requestedDelta, colRadius,
                                                              sweepNormal, sweptCollision);
    state_.position.x = swept.x;
    state_.position.z = swept.z;

    bool depenetrated = false;
    const Vec3 pushed = world.ResolveStaticCollisionsXZ(state_.position, colRadius, depenetrated);
    const bool collided = sweptCollision || depenetrated;
    if (collided)
    {
        Vec3 normal = sweepNormal;
        if (!sweptCollision)
        {
            const Vec3 deltaP{pushed.x - state_.position.x, 0.0f, pushed.z - state_.position.z};
            const float pLen = deltaP.Length();
            if (pLen > 1e-4f) normal = deltaP * (1.0f / pLen);
        }
        const float vn = state_.velocity.x * normal.x + state_.velocity.z * normal.z;
        if (vn < 0.0f)
        {
            state_.impactSpeedMs = std::max(state_.impactSpeedMs, -vn);
            const float bounce = std::min(-vn * 0.10f, 1.8f);
            state_.velocity.x += normal.x * (-vn + bounce);
            state_.velocity.z += normal.z * (-vn + bounce);
            state_.velocity.x *= 0.80f;
            state_.velocity.z *= 0.80f;
            state_.yawRate *= 0.55f;
        }
        state_.position.x = pushed.x;
        state_.position.z = pushed.z;
        state_.collidedThisStep = true;
    }
    // Final hard anti-fall-through safety clamp after push-out
    const float finalGY = std::max(world.SampleTerrainHeight(state_.position.x, state_.position.z), -0.20f);
    if (!std::isfinite(state_.position.y) || state_.position.y < finalGY)
    {
        state_.position.y = finalGY;
        state_.velocity.y = std::max(0.0f, state_.velocity.y);
        state_.grounded = true;
    }

    state_.lateralSpeedMs = vLat;
    state_.speedMs = std::hypot(state_.velocity.x, state_.velocity.z);
    state_.speedKmh = state_.speedMs * 3.6f;
}

} // namespace ElBahdja::Core
