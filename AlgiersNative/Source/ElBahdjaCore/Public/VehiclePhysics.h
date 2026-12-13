#pragma once

#include "AlgiersWorldData.h"
#include "CoreMath.h"
#include "VehicleSpecs.h"
#include <array>
#include <cmath>

namespace ElBahdja::Core
{

struct VehicleControlInput
{
    float throttle       = 0.0f; // [0..1]
    float brake          = 0.0f; // [0..1]
    float steer          = 0.0f; // [-1 left .. +1 right]
    bool  handbrake      = false;
    bool  wheelieLean    = false; // TMAX rider weight-back
    bool  windscreenUp   = false;
    bool  windscreenDown = false;
    bool  horn           = false;
    bool  headlights     = true;
};

// v21.0.0 FORZA-GRADE: common read/write interface for all two-wheelers so the
// native engine can drive camera, HUD, collisions, audio & rendering generically.
class ELBAHDJA_API TwoWheelerSim
{
public:
    virtual ~TwoWheelerSim() = default;
    virtual void Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world) = 0;
    virtual void Step(const VehicleControlInput& input, const AlgiersWorldData& world, float dt) = 0;

    virtual const Vec3& GetPosition() const noexcept = 0;
    virtual const Vec3& GetVelocity() const noexcept = 0;
    virtual Vec3& GetPosition() noexcept = 0;
    virtual Vec3& GetVelocity() noexcept = 0;

    virtual float GetYaw() const noexcept = 0;
    virtual float GetSpeedMs() const noexcept = 0;
    virtual float GetSpeedKmh() const noexcept = 0;
    virtual float GetEngineRPM() const noexcept = 0;
    virtual float GetLeanRad() const noexcept = 0;
    virtual float GetPitchRad() const noexcept = 0;
    virtual float GetWheelieAngleRad() const noexcept = 0;
    virtual float GetFrontWheelSpinRad() const noexcept = 0;
    virtual float GetRearWheelSpinRad() const noexcept = 0;
    virtual float GetFrontForkCompM() const noexcept = 0;
    virtual float GetRearShockCompM() const noexcept = 0;
    virtual float GetSteerVisualRad() const noexcept = 0;
    virtual float GetSlipRatio() const noexcept = 0;
    virtual float GetTireSqueal01() const noexcept = 0;
    virtual float GetWindscreenLift01() const noexcept = 0;
    virtual bool GetGrounded() const noexcept = 0;
    virtual bool GetAbsActive() const noexcept = 0;
    virtual bool GetBrakeLightOn() const noexcept = 0;
    virtual bool GetHeadlightsOn() const noexcept = 0;
    virtual bool GetCollidedThisStep() const noexcept = 0;
    virtual float GetImpactSpeedMs() const noexcept = 0;
    virtual int GetGear() const noexcept = 0;   // sport bikes: 1..6; TMAX (CVT): 1
    virtual const AlgerianLicensePlate& GetPlate() const noexcept = 0;

    virtual void SetGrounded(bool grounded) noexcept = 0;
    virtual void RecomputeSpeed() noexcept = 0; // speedMs/Kmh from velocity (nitro etc.)
};

struct TMAXState
{
    Vec3  position{0.0f, 0.0f, 0.0f};
    Vec3  velocity{0.0f, 0.0f, 0.0f};
    float yawRad             = 0.0f;  // 0 = facing -Z (North toward Bay of Algiers)
    float yawRate            = 0.0f;
    float leanRad            = 0.0f;  // Positive = lean right
    float leanRate           = 0.0f;
    float pitchRad           = 0.0f;  // Positive = nose up (wheelie / uphill)
    float pitchRate          = 0.0f;
    float wheelieAngleRad    = 0.0f;
    float steerVisualRad     = 0.0f;
    float counterSteerOffset = 0.0f;

    float frontWheelSpinRad  = 0.0f;
    float rearWheelSpinRad   = 0.0f;
    float frontForkCompM     = 0.025f;
    float rearShockCompM     = 0.028f;
    float windscreenLift01   = 0.35f; // 0..1 maps to 0..110 mm
    // v21.0.0 FORZA-GRADE: tire thermal model (parallel-twin perf street tire)
    float frontTireTempC     = 25.0f;
    float rearTireTempC      = 25.0f;
    float tireWear01         = 0.0f;
    float wheelspin01        = 0.0f;
    float tireSqueal01       = 0.0f;

    float engineRPM          = 1250.0f;
    float cvtRatio           = 2.42f;
    float speedMs            = 0.0f;
    float speedKmh           = 0.0f;
    float slipRatio          = 0.0f;
    float exhaustHeat01      = 0.1f;
    bool  grounded           = true;
    bool  absActive          = false;
    bool  drifting           = false;
    bool  brakeLightOn       = false;
    bool  headlightsOn       = true;
    bool  collidedThisStep   = false;
    float impactSpeedMs      = 0.0f;
    AlgerianLicensePlate plate;
};

class ELBAHDJA_API TMAXSimulator : public TwoWheelerSim
{
public:
    explicit TMAXSimulator(const TMAXSpec& spec = TMAXSpec{});

    void Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world);
    void Step(const VehicleControlInput& input, const AlgiersWorldData& world, float dt);

    // Evaluates realistic 562cc parallel-twin torque curve (Nm) at given RPM
    float EvaluateEngineTorqueNm(float rpm) const noexcept;

    const TMAXSpec& GetSpec() const noexcept { return spec_; }
    const TMAXState& GetState() const noexcept { return state_; }
    TMAXState& MutableState() noexcept { return state_; }

    // TwoWheelerSim interface (forwards straight into state_)
    const Vec3& GetPosition() const noexcept override { return state_.position; }
    const Vec3& GetVelocity() const noexcept override { return state_.velocity; }
    Vec3& GetPosition() noexcept override { return state_.position; }
    Vec3& GetVelocity() noexcept override { return state_.velocity; }
    float GetYaw() const noexcept override { return state_.yawRad; }
    float GetSpeedMs() const noexcept override { return state_.speedMs; }
    float GetSpeedKmh() const noexcept override { return state_.speedKmh; }
    float GetEngineRPM() const noexcept override { return state_.engineRPM; }
    float GetLeanRad() const noexcept override { return state_.leanRad; }
    float GetPitchRad() const noexcept override { return state_.pitchRad; }
    float GetWheelieAngleRad() const noexcept override { return state_.wheelieAngleRad; }
    float GetFrontWheelSpinRad() const noexcept override { return state_.frontWheelSpinRad; }
    float GetRearWheelSpinRad() const noexcept override { return state_.rearWheelSpinRad; }
    float GetFrontForkCompM() const noexcept override { return state_.frontForkCompM; }
    float GetRearShockCompM() const noexcept override { return state_.rearShockCompM; }
    float GetSteerVisualRad() const noexcept override { return state_.steerVisualRad; }
    float GetSlipRatio() const noexcept override { return state_.slipRatio; }
    float GetTireSqueal01() const noexcept override { return state_.tireSqueal01; }
    float GetWindscreenLift01() const noexcept override { return state_.windscreenLift01; }
    bool GetGrounded() const noexcept override { return state_.grounded; }
    bool GetAbsActive() const noexcept override { return state_.absActive; }
    bool GetBrakeLightOn() const noexcept override { return state_.brakeLightOn; }
    bool GetHeadlightsOn() const noexcept override { return state_.headlightsOn; }
    bool GetCollidedThisStep() const noexcept override { return state_.collidedThisStep; }
    float GetImpactSpeedMs() const noexcept override { return state_.impactSpeedMs; }
    int GetGear() const noexcept override { return 1; }
    const AlgerianLicensePlate& GetPlate() const noexcept override { return state_.plate; }
    void SetGrounded(bool grounded) noexcept override { state_.grounded = grounded; }
    void RecomputeSpeed() noexcept override { state_.speedMs = std::hypot(state_.velocity.x, state_.velocity.z); state_.speedKmh = state_.speedMs * 3.6f; }

private:
    void Substep(const VehicleControlInput& input, const AlgiersWorldData& world, float h);
    TMAXSpec spec_;
    TMAXState state_;
};

// ============================================================================
// v21.0.0 FORZA-GRADE: Geared sport & hyper motorcycles (R1 / ZX-10R / MT-09)
// Chain-driven 6-speed gearbox (vs the TMAX's CVT), high-lean Pacejka geometry,
// winglet downforce, tire thermal & wear model, 120 Hz substepping.
// ============================================================================
struct SportBikeState
{
    Vec3  position{0.0f, 0.0f, 0.0f};
    Vec3  velocity{0.0f, 0.0f, 0.0f};
    float yawRad             = 0.0f;
    float yawRate            = 0.0f;
    float leanRad            = 0.0f;  // Positive = lean right
    float leanRate           = 0.0f;
    float pitchRad           = 0.0f;  // Positive = nose up
    float pitchRate          = 0.0f;
    float wheelieAngleRad    = 0.0f;
    float steerVisualRad     = 0.0f;
    float counterSteerOffset = 0.0f;

    float frontWheelSpinRad  = 0.0f;
    float rearWheelSpinRad   = 0.0f;
    float frontForkCompM     = 0.030f;
    float rearShockCompM     = 0.034f;

    int   gear               = 1;      // 1..6
    float shiftCooldownS     = 0.0f;
    float engineRPM          = 1250.0f;
    float speedMs            = 0.0f;
    float speedKmh           = 0.0f;
    float slipRatio          = 0.0f;
    float throttlePosition01 = 0.0f;   // smoothed throttle for exhaust synth
    float exhaustHeat01      = 0.1f;

    bool  grounded           = true;
    bool  absActive          = false;
    bool  drifting           = false;
    bool  brakeLightOn       = false;
    bool  headlightsOn       = true;
    bool  collidedThisStep   = false;
    float impactSpeedMs      = 0.0f;
    float tireSqueal01       = 0.0f;

    // v21.0.0: hypersport tire thermal model + wheelspin/lockup telemetry
    float frontTireTempC     = 25.0f;
    float rearTireTempC      = 25.0f;
    float tireWear01         = 0.0f;
    float wheelspin01        = 0.0f;
    float brakeLockup01      = 0.0f;
    float downforceN         = 0.0f;   // winglet/aero downforce (N), ~v^2

    AlgerianLicensePlate plate;
};

class ELBAHDJA_API SportBikeSimulator : public TwoWheelerSim
{
public:
    explicit SportBikeSimulator(const SportBikeSpec& spec);

    void Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world);
    void Step(const VehicleControlInput& input, const AlgiersWorldData& world, float dt);

    float EvaluateEngineTorqueNm(float rpm) const noexcept;
    float GetGearRatio(int gear) const noexcept;

    const SportBikeSpec& GetSpec() const noexcept { return spec_; }
    const SportBikeState& GetState() const noexcept { return state_; }
    SportBikeState& MutableState() noexcept { return state_; }

    // TwoWheelerSim interface (forwards straight into state_)
    const Vec3& GetPosition() const noexcept override { return state_.position; }
    const Vec3& GetVelocity() const noexcept override { return state_.velocity; }
    Vec3& GetPosition() noexcept override { return state_.position; }
    Vec3& GetVelocity() noexcept override { return state_.velocity; }
    float GetYaw() const noexcept override { return state_.yawRad; }
    float GetSpeedMs() const noexcept override { return state_.speedMs; }
    float GetSpeedKmh() const noexcept override { return state_.speedKmh; }
    float GetEngineRPM() const noexcept override { return state_.engineRPM; }
    float GetLeanRad() const noexcept override { return state_.leanRad; }
    float GetPitchRad() const noexcept override { return state_.pitchRad; }
    float GetWheelieAngleRad() const noexcept override { return state_.wheelieAngleRad; }
    float GetFrontWheelSpinRad() const noexcept override { return state_.frontWheelSpinRad; }
    float GetRearWheelSpinRad() const noexcept override { return state_.rearWheelSpinRad; }
    float GetFrontForkCompM() const noexcept override { return state_.frontForkCompM; }
    float GetRearShockCompM() const noexcept override { return state_.rearShockCompM; }
    float GetSteerVisualRad() const noexcept override { return state_.steerVisualRad; }
    float GetSlipRatio() const noexcept override { return state_.slipRatio; }
    float GetTireSqueal01() const noexcept override { return state_.tireSqueal01; }
    float GetWindscreenLift01() const noexcept override { return 0.0f; } // aero screen is fixed
    bool GetGrounded() const noexcept override { return state_.grounded; }
    bool GetAbsActive() const noexcept override { return state_.absActive; }
    bool GetBrakeLightOn() const noexcept override { return state_.brakeLightOn; }
    bool GetHeadlightsOn() const noexcept override { return state_.headlightsOn; }
    bool GetCollidedThisStep() const noexcept override { return state_.collidedThisStep; }
    float GetImpactSpeedMs() const noexcept override { return state_.impactSpeedMs; }
    int GetGear() const noexcept override { return state_.gear; }
    const AlgerianLicensePlate& GetPlate() const noexcept override { return state_.plate; }
    void SetGrounded(bool grounded) noexcept override { state_.grounded = grounded; }
    void RecomputeSpeed() noexcept override { state_.speedMs = std::hypot(state_.velocity.x, state_.velocity.z); state_.speedKmh = state_.speedMs * 3.6f; }

private:
    void Substep(const VehicleControlInput& input, const AlgiersWorldData& world, float h);
    SportBikeSpec spec_;
    SportBikeState state_;
};

struct CarWheelState
{
    Vec3  localAnchor;
    float compression01 = 0.25f;
    float compressionVel = 0.0f;
    float steerRad = 0.0f;
    float spinRad = 0.0f;
    float angularVel = 0.0f;
    float slipAngleRad = 0.0f;
    float slipRatio = 0.0f;
    float normalLoadN = 2800.0f;
    bool  grounded = true;
    bool  skidding = false;
};

struct CarState
{
    Vec3  position{0.0f, 0.0f, 0.0f};
    Vec3  velocity{0.0f, 0.0f, 0.0f};
    float yawRad           = 0.0f;
    float yawRate          = 0.0f;
    float bodyPitchRad     = 0.0f;
    float bodyRollRad      = 0.0f;
    float terrainPitchRad  = 0.0f;
    float terrainRollRad   = 0.0f;

    int   gear             = 1;      // -1=R, 0=N, 1..6=Forward
    float shiftCooldownS   = 0.0f;
    float engineRPM        = 820.0f;
    float speedMs          = 0.0f;
    float speedKmh         = 0.0f;
    float lateralSpeedMs   = 0.0f;
    float steerInputSmoothed = 0.0f;

    bool  grounded         = true;
    bool  absActive        = false;
    bool  drifting         = false;
    bool  brakeLightsOn    = false;
    bool  reverseLightsOn  = false;
    bool  headlightsOn     = true;
    bool  collidedThisStep = false;
    float impactSpeedMs    = 0.0f;
    float tireSqueal01     = 0.0f;

    // v21.0.0 FORZA-GRADE: per-corner tire thermal + wear model (FL, FR, RL, RR)
    std::array<float, 4> tireTempC{{25.0f, 25.0f, 25.0f, 25.0f}};
    std::array<float, 4> tireWear01{{0.0f, 0.0f, 0.0f, 0.0f}};
    float wheelspin01 = 0.0f;   // 0..1: driven-axle slip beyond grip (burnouts/launches)
    float brakeLockup01 = 0.0f; // 0..1: braking beyond the friction ellipse
    float steerAngleRad = 0.0f; // actual front steer angle (for HUD & future force feedback)
    float downforceN = 0.0f;    // current aero downforce load (N), linear in v^2

    // 0: FL, 1: FR, 2: RL, 3: RR
    std::array<CarWheelState, 4> wheels{};
    AlgerianLicensePlate plate;
};

class ELBAHDJA_API CarSimulator
{
public:
    explicit CarSimulator(const CarSpec& spec);

    void Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world);
    void Step(const VehicleControlInput& input, const AlgiersWorldData& world, float dt);

    static float PacejkaMagicFormula(float slip, float B, float C, float D, float E) noexcept;
    float EvaluateEngineTorqueNm(float rpm) const noexcept;

    const CarSpec& GetSpec() const noexcept { return spec_; }
    const CarState& GetState() const noexcept { return state_; }
    CarState& MutableState() noexcept { return state_; }

private:
    void Substep(const VehicleControlInput& input, const AlgiersWorldData& world, float h);
    CarSpec spec_;
    CarState state_;
};

} // namespace ElBahdja::Core
