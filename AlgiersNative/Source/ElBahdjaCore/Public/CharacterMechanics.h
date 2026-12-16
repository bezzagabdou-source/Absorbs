#pragma once

#include "AlgiersWorldData.h"
#include "CoreMath.h"
#include <cstdint>
#include <vector>

namespace ElBahdja::Core
{

// === Lacoste Tracksuit Customization ===
struct LacosteOutfitPreset
{
    ColorRGBA jacketPrimary   = ColorRGBA::FromSRGB8(0, 118, 68);   // Signature Lacoste emerald green
    ColorRGBA jacketSecondary = ColorRGBA::FromSRGB8(246, 248, 250);// Crisp white chest panel
    ColorRGBA stripeAccent    = ColorRGBA::FromSRGB8(12, 34, 72);   // Deep navy piping
    ColorRGBA pantsColor      = ColorRGBA::FromSRGB8(0, 98, 56);    // Matching emerald joggers
    ColorRGBA sneakerColor    = ColorRGBA::FromSRGB8(248, 250, 252);// Crisp white street sneakers
    ColorRGBA capColor        = ColorRGBA::FromSRGB8(18, 22, 28);   // Optional black/emerald cap
    bool wearingCap           = true;
    float fabricMicroRoughness = 0.78f; // Cotton petit-pique
};

// === Locomotion & Vehicle Transition ===
enum class LocomotionMode : uint8_t
{
    Idle = 0,
    Walking,
    Jogging,
    Sprinting,
    Crouching,
    Jumping,
    Falling,
    ClimbingStairs,
    MountingVehicle,
    RidingTMAX,
    DrivingCar,
    DismountingVehicle
};

// === Smoking & 3D Volumetric Smoke Particle System ===
enum class SmokingState : uint8_t
{
    None = 0,
    DrawingCigarette,
    FlickingLighter,
    LightingTip,
    IdleHolding,
    Inhaling,
    Exhaling,
    FlickingButt
};

struct SmokeParticle3D
{
    Vec3  position;
    Vec3  velocity;
    float ageS       = 0.0f;
    float lifetimeS  = 3.4f;
    float radiusM    = 0.015f;
    float opacity    = 0.85f;
    float rotation   = 0.0f;
    float spinRate   = 0.0f;
    float density    = 1.0f; // Higher for thick mouth exhale plume vs thin tip wisp
    bool  fromMouth  = false;
};

struct SmokingEvents
{
    bool lighterSparkTriggered = false;
    bool lighterFlameIgnited   = false;
    bool inhaleStarted         = false;
    bool exhaleStarted         = false;
    bool buttFlicked           = false;
};

struct SmokingStatus
{
    SmokingState state        = SmokingState::None;
    float stateTimerS         = 0.0f;
    float cigaretteRemaining  = 0.0f;  // 1.0 = full new cigarette, 0.0 = filter stub
    float emberGlow01         = 0.0f;  // Modulates emissive tip shader
    float lighterFlame01      = 0.0f;  // Modulates dynamic point light near hand/face
    float calmFocusBuff01     = 0.0f;  // Subtle aim sway reduction
    int   cigarettesInPack    = 20;
    float exhalePlumeTimerS   = 0.0f;
    Vec3  tipWorldPos;
    Vec3  mouthWorldPos;
    bool  buttActive          = false;
    Vec3  buttPos;
    Vec3  buttVel;
};

// === Weapons: Unarmed, Krondari (Okapi KO9070 ratchet folder), 9mm Sidearm ===
enum class WeaponSlot : uint8_t
{
    Unarmed = 0,
    KrondariKnife,
    Pistol9mm,
    // NOTE: value 3 is reserved by SET_EQUIP_WEAPON for the cigarette action — uzi lives at 4.
    UziAuto = 4 // v15.13.0: full-auto "تاتي-تاتي" SMG — the strongest close-range system
};

enum class WeaponActionState : uint8_t
{
    Ready = 0,
    Equipping,
    Holstering,
    MeleeSlashLight1,
    MeleeSlashLight2,
    MeleeThrustHeavy,
    InspectFlourish,
    Firing,
    Reloading
};

struct ShellCasing3D
{
    Vec3  pos;
    Vec3  vel;
    float ageS = 0.0f;
    bool  bounced = false;
};

struct BallisticShot
{
    Vec3  origin;
    Vec3  direction;
    float muzzleSpeedMs = 375.0f; // 9x19mm Parabellum
    float damage        = 34.0f;
    float rangeM        = 120.0f;
};

struct MeleeSwingArc
{
    Vec3  origin;
    Vec3  forward;
    float reachM        = 1.65f;
    float halfAngleRad  = 0.65f;
    float damage        = 28.0f;
    bool  isHeavyThrust = false;
};

struct CombatEvents
{
    bool krondariRatchetClick = false; // Signature 3-click Okapi deployment sound!
    int  krondariClickIndex   = 0;     // 1, 2, or 3
    bool krondariFoldClick    = false;
    bool meleeWhoosh          = false;
    bool pistolFired          = false;
    bool pistolDryFire        = false;
    bool pistolReloadStart    = false;
    bool pistolReloadComplete = false;
    bool casingBounced        = false;
    bool hasShotThisStep      = false;
    BallisticShot lastShot{};
    bool hasMeleeHitFrame     = false;
    MeleeSwingArc lastMelee{};
};

struct ArsenalStatus
{
    WeaponSlot activeSlot         = WeaponSlot::Unarmed;
    WeaponSlot pendingSlot        = WeaponSlot::Unarmed;
    WeaponActionState actionState = WeaponActionState::Ready;
    float actionTimerS            = 0.0f;
    float krondariBladeOpen01     = 0.0f; // 0 = folded inside cherry-wood handle, 1 = ring-locked open
    int   krondariComboIndex      = 0;
    int   krondariClicksEmitted   = 0;

    int   pistolMagAmmo           = 15;
    int   pistolMagCapacity       = 15;
    int   pistolReserveAmmo       = 90;
    bool  isAimingADS             = false;
    float adsBlend01              = 0.0f;
    float recoilPitchRad          = 0.0f;
    float recoilYawRad            = 0.0f;
    float recoilVelPitch          = 0.0f;
    float muzzleFlashTimerS       = 0.0f;
    float fireCooldownS           = 0.0f;
    // ---- v15.13.0 UZI AUTO + adaptive aim bloom ----
    int   uziMagAmmo              = 40;
    int   uziReserveAmmo          = 160;
    int   uziMagCapacity          = 40;
    float aimBloom01              = 0.0f; // [0..1] shot cone growth — resets on aim/ADS
};

struct HeroInput
{
    float moveForward       = 0.0f; // [-1..1]
    float moveRight         = 0.0f; // [-1..1]
    float cameraYawRad      = 0.0f;
    float cameraPitchRad    = 0.0f;
    bool  sprint            = false;
    bool  crouch            = false;
    bool  jumpPressed       = false;
    bool  toggleSmoke       = false;
    bool  takePuffPressed   = false;
    bool  primaryAttack     = false;
    bool  aimOrHeavy        = false;
    bool  reloadPressed     = false;
    bool  inspectPressed    = false;
    int   requestWeaponSlot = -1; // -1 none, 0 unarmed, 1 krondari, 2 pistol
};

struct HeroState
{
    Vec3  position{0.0f, 0.0f, 0.0f};
    Vec3  velocity{0.0f, 0.0f, 0.0f};
    float yawRad            = 0.0f;
    float speedMs           = 0.0f;
    float capsuleRadiusM    = 0.36f;
    float capsuleHeightM    = 1.78f;
    float health            = 100.0f;
    float stamina           = 100.0f;
    float stairPitchRad     = 0.0f;
    float walkCyclePhase    = 0.0f;
    float mountBlend01      = 0.0f;
    bool  grounded          = true;
    bool  onStairs          = false;
    bool  collidedWall      = false;
    int   activeVehicleId   = -1;
    LocomotionMode mode     = LocomotionMode::Idle;
    LacosteOutfitPreset outfit{};
    SmokingStatus smoking{};
    ArsenalStatus arsenal{};
};

class ELBAHDJA_API HeroControllerCore
{
public:
    HeroControllerCore();

    void Reset(const Vec3& pos, float yawRad, const AlgiersWorldData& world);
    void Step(const HeroInput& input, const AlgiersWorldData& world, float dt,
              SmokingEvents& outSmokeEvents, CombatEvents& outCombatEvents);

    void BeginMountVehicle(int vehicleId, bool isTMAX);
    void BeginDismountVehicle(const Vec3& exitPos, const AlgiersWorldData& world);

    // Wind vector representing Algiers Mediterranean coastal breeze
    void SetAmbientWind(const Vec3& windMs) noexcept { ambientWind_ = windMs; }

    const HeroState& GetState() const noexcept { return state_; }
    HeroState& MutableState() noexcept { return state_; }
    const std::vector<SmokeParticle3D>& GetSmokeParticles() const noexcept { return smokeParticles_; }
    const std::vector<ShellCasing3D>& GetShellCasings() const noexcept { return shellCasings_; }

private:
    void UpdateLocomotion(const HeroInput& input, const AlgiersWorldData& world, float dt);
    void UpdateSmoking(const HeroInput& input, const AlgiersWorldData& world, float dt, SmokingEvents& ev);
    void UpdateSmokeParticles(float dt);
    void SpawnSmokeParticle(const Vec3& origin, const Vec3& initVel, bool fromMouth);
    void UpdateArsenal(const HeroInput& input, const AlgiersWorldData& world, float dt, CombatEvents& ev);
    void UpdateShellCasings(const AlgiersWorldData& world, float dt, CombatEvents& ev);

    HeroState state_;
    DeterministicRng rng_{0x16D2A14ULL, 7ULL};
    Vec3 ambientWind_{0.42f, 0.0f, -0.25f}; // Gentle warm Mediterranean breeze
    float passiveSmokeAccum_ = 0.0f;
    float exhaleSmokeAccum_  = 0.0f;
    float simTimeS_          = 0.0f;
    std::vector<SmokeParticle3D> smokeParticles_;
    std::vector<ShellCasing3D> shellCasings_;
    static constexpr size_t kMaxSmokeParticles = 240;
    static constexpr size_t kMaxShellCasings   = 48;
};

} // namespace ElBahdja::Core
