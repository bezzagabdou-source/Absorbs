#pragma once

#include "CoreMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ElBahdja::Core
{

// ============================================================================
// HumanSkin.h — Hierarchical 13-Bone Humanoid Auto-Rig, Animation State Blender,
// Foot-Speed Stride Sync, Slope Foot IK, Head Look-At, optional glTF Skin hooks,
// CPU Reference Vertex Skinner, AND matching GPU Uniform Packer (ShadersGLES.h).
//
// Canonical upright human coordinate frame (RH Y-up, meters):
//   +X = Character Right,  +Y = Up from ground sole (0 .. heightM),  -Z = Forward
// ============================================================================

enum class HumanBoneId : uint8_t
{
    Pelvis = 0,
    Spine,
    Chest,
    Neck,
    Head,
    HipL,
    KneeL,
    HipR,
    KneeR,
    ShoulderL,
    ElbowL,
    ShoulderR,
    ElbowR,
    Count
};

constexpr int kHumanBoneCount = static_cast<int>(HumanBoneId::Count);

enum class HumanAnimMode : uint8_t
{
    Rigid = 0,
    Locomotion = 1,
    Seated = 2,
    Prayer = 3
};

enum class RightArmAction : uint8_t
{
    NaturalSwing = 0,
    PhoneEar = 1,
    CheckPhone = 2,
    PistolAim = 3,
    KnifeSlash = 4,
    WaveGreet = 5,
    DirectTraffic = 6,
    SmokePuff = 7,
    SipTea = 8
};

struct HumanBoneDef
{
    HumanBoneId id;
    int parent; // -1 for root
    Vec3 restPosNorm; // Normalized by character heightM
};

inline constexpr std::array<HumanBoneDef, kHumanBoneCount> kCanonicalSkeleton = {{
    { HumanBoneId::Pelvis,    -1, { 0.000f, 0.510f,  0.000f } },
    { HumanBoneId::Spine,      0, { 0.000f, 0.615f,  0.000f } },
    { HumanBoneId::Chest,      1, { 0.000f, 0.745f,  0.000f } },
    { HumanBoneId::Neck,       2, { 0.000f, 0.835f,  0.000f } },
    { HumanBoneId::Head,       3, { 0.000f, 0.885f,  0.000f } },
    { HumanBoneId::HipL,       0, {-0.088f, 0.495f,  0.000f } },
    { HumanBoneId::KneeL,      5, {-0.088f, 0.268f, -0.008f } },
    { HumanBoneId::HipR,       0, { 0.088f, 0.495f,  0.000f } },
    { HumanBoneId::KneeR,      7, { 0.088f, 0.268f, -0.008f } },
    { HumanBoneId::ShoulderL,  2, {-0.175f, 0.798f,  0.000f } },
    { HumanBoneId::ElbowL,     9, {-0.212f, 0.638f,  0.006f } },
    { HumanBoneId::ShoulderR,  2, { 0.175f, 0.798f,  0.000f } },
    { HumanBoneId::ElbowR,    11, { 0.212f, 0.638f,  0.006f } },
}};

// Optional true glTF skeletal skin attachment if an imported GLB includes JOINTS_0/WEIGHTS_0
struct GltfSkinData
{
    bool hasExplicitSkin = false;
    std::vector<int> jointParents;
    std::vector<std::array<uint8_t, 4>> vertexJoints;
    std::vector<std::array<float, 4>> vertexWeights;
};

struct HumanPoseParams
{
    float heightM = 1.78f;
    float gaitPhase = 0.0f;       // Continuous stride phase (rad), synced directly to ground travel!
    float move01 = 0.0f;          // Blended locomotion weight [0..1]
    float sprint01 = 0.0f;        // Blended sprint weight [0..1]
    float crouch01 = 0.0f;        // Blended crouch weight [0..1]
    float jumpTuck01 = 0.0f;      // Airborne knee/arm tuck [0..1]
    float turnBankRad = 0.0f;     // Body lean/twist during turning
    float headYawRad = 0.0f;      // Look-at yaw [-0.65..+0.65]
    float headPitchRad = 0.0f;    // Look-at pitch [-0.35..+0.35]
    float actionPhase = 0.0f;     // Continuous clock for breathing, wave, phone nod, slash, smoke
    float slopeRad = 0.0f;        // Ground forward slope pitch for foot IK compensation
    float leftFootIkY = 0.0f;     // Vertical IK lift offset (m)
    float rightFootIkY = 0.0f;    // Vertical IK lift offset (m)
    float bodyScaleXZ = 1.0f;     // Subtle build variety (slim..broad)
    HumanAnimMode mode = HumanAnimMode::Locomotion;
    RightArmAction rightArm = RightArmAction::NaturalSwing;
    float armActionBlend = 0.0f;  // Smooth [0..1] blend into rightArm pose
};

// Packed 3x vec4 shader uniforms consumed verbatim by ShadersGLES.h (kPbrVert & kShadowVert)
struct GpuHumanRigUniforms
{
    float rigA[4] = {1.78f, 0.0f, 0.0f, 0.0f}; // heightM, gaitPhase, move01, mode (0=off,1=walk,2=sit,3=pray)
    float rigB[4] = {0.0f, 0.0f, 0.0f, 0.0f};  // sprint01, rightArmCode, actionPhase, headYawRad
    float rigC[4] = {0.0f, 0.0f, 0.0f, 0.0f};  // armActionBlend, jumpTuck01, crouch01+slope, footIkDiff
};

struct HumanAnimBlender
{
    HumanPoseParams current{};
    float prevGroundSpeed = 0.0f;
    float landingPulse = 0.0f;
    bool wasAirborne = false;

    // Smoothly advance & blend pose; foot gait phase advances proportionally to actual ground speed (zero foot slip!)
    void Step(float dt,
              float groundSpeedMs,
              float maxWalkSpeedMs,
              float maxSprintSpeedMs,
              bool grounded,
              bool crouching,
              bool seated,
              float yawRateRadS,
              float terrainSlopeRad,
              RightArmAction targetArm,
              float headLookYawRad,
              float worldTimeS,
              float heightM = 1.78f) noexcept
    {
        const float h = Clamp(dt, 0.0f, 0.08f);
        current.heightM = Clamp(heightM, 1.45f, 2.08f);
        current.actionPhase = worldTimeS;

        if (seated)
        {
            current.mode = HumanAnimMode::Seated;
            current.move01 = ExpDecay(current.move01, 0.0f, 10.0f, h);
            current.sprint01 = ExpDecay(current.sprint01, 0.0f, 10.0f, h);
            current.jumpTuck01 = ExpDecay(current.jumpTuck01, 0.0f, 12.0f, h);
            current.crouch01 = ExpDecay(current.crouch01, 0.0f, 10.0f, h);
            current.turnBankRad = ExpDecay(current.turnBankRad, 0.0f, 8.0f, h);
            current.slopeRad = 0.0f;
            current.leftFootIkY = 0.0f;
            current.rightFootIkY = 0.0f;
        }
        else
        {
            current.mode = HumanAnimMode::Locomotion;
            const float targetMove = grounded ? Clamp(groundSpeedMs / std::max(0.5f, maxWalkSpeedMs * 0.72f), 0.0f, 1.0f) : 0.15f;
            const float sprintDenom = std::max(0.5f, maxSprintSpeedMs - maxWalkSpeedMs);
            const float targetSprint = grounded ? Clamp((groundSpeedMs - maxWalkSpeedMs * 0.92f) / sprintDenom, 0.0f, 1.0f) : 0.0f;

            current.move01 = ExpDecay(current.move01, targetMove, (targetMove > current.move01) ? 11.0f : 8.5f, h);
            current.sprint01 = ExpDecay(current.sprint01, targetSprint, 8.0f, h);

            // Detect touchdown impulse for soft knee-compression landing
            if (wasAirborne && grounded)
            {
                landingPulse = 0.42f;
            }
            wasAirborne = !grounded;
            landingPulse = ExpDecay(landingPulse, 0.0f, 11.0f, h);

            const float targetCrouch = Clamp((crouching ? 0.85f : 0.0f) + landingPulse, 0.0f, 1.0f);
            current.crouch01 = ExpDecay(current.crouch01, targetCrouch, 10.0f, h);
            current.jumpTuck01 = ExpDecay(current.jumpTuck01, grounded ? 0.0f : 1.0f, 10.0f, h);
            current.turnBankRad = ExpDecay(current.turnBankRad, Clamp(yawRateRadS * 0.09f, -0.22f, 0.22f), 9.0f, h);

            // Synchronize stride phase directly to actual horizontal distance traveled!
            // Typical anatomical full 2-step stride cycle = ~0.82 * heightM walking, ~1.22 * heightM sprinting
            const float strideLengthM = Lerp(0.84f, 1.24f, current.sprint01) * current.heightM;
            if (grounded && groundSpeedMs > 0.08f)
            {
                const float dPhase = (groundSpeedMs * h / std::max(0.45f, strideLengthM)) * kTwoPi;
                current.gaitPhase = std::fmod(current.gaitPhase + dPhase, kTwoPi * 16.0f);
            }
            else if (current.move01 < 0.06f)
            {
                // Gently relax legs back toward neutral stance (nearest multiple of PI)
                const float nearest = std::round(current.gaitPhase / kPi) * kPi;
                current.gaitPhase = ExpDecay(current.gaitPhase, nearest, 5.5f, h);
            }

            // Simple analytical two-foot slope IK compensation
            current.slopeRad = ExpDecay(current.slopeRad, Clamp(terrainSlopeRad, -0.45f, 0.45f), 10.0f, h);
            const float halfStanceZ = 0.19f * current.heightM * std::sin(current.gaitPhase) * current.move01;
            const float sinSlope = std::sin(current.slopeRad);
            current.leftFootIkY  = Clamp( halfStanceZ * sinSlope, -0.14f, 0.16f);
            current.rightFootIkY = Clamp(-halfStanceZ * sinSlope, -0.14f, 0.16f);
        }

        const float targetArmBlend = (targetArm == RightArmAction::NaturalSwing) ? 0.0f : 1.0f;
        if (targetArm != RightArmAction::NaturalSwing)
        {
            current.rightArm = targetArm;
        }
        current.armActionBlend = ExpDecay(current.armActionBlend, targetArmBlend, 10.0f, h);
        if (current.armActionBlend < 0.02f && targetArm == RightArmAction::NaturalSwing)
        {
            current.rightArm = RightArmAction::NaturalSwing;
        }
        current.headYawRad = ExpDecay(current.headYawRad, Clamp(headLookYawRad, -0.68f, 0.68f), 7.5f, h);
        prevGroundSpeed = groundSpeedMs;
    }
};

inline GpuHumanRigUniforms PackGpuRig(const HumanPoseParams& p) noexcept
{
    GpuHumanRigUniforms u{};
    u.rigA[0] = Clamp(p.heightM, 1.35f, 2.20f);
    u.rigA[1] = p.gaitPhase;
    u.rigA[2] = Clamp(p.move01, 0.0f, 1.0f);
    u.rigA[3] = static_cast<float>(p.mode);

    u.rigB[0] = Clamp(p.sprint01, 0.0f, 1.0f);
    u.rigB[1] = static_cast<float>(p.rightArm);
    u.rigB[2] = p.actionPhase;
    u.rigB[3] = Clamp(p.headYawRad, -0.75f, 0.75f);

    u.rigC[0] = Clamp(p.armActionBlend, 0.0f, 1.0f);
    u.rigC[1] = Clamp(p.jumpTuck01, 0.0f, 1.0f);
    u.rigC[2] = Clamp(p.crouch01, 0.0f, 1.0f);
    u.rigC[3] = Clamp(p.slopeRad, -0.50f, 0.50f);
    return u;
}

// ============================================================================
// Smoothstep & RH Rotation helpers matching GLSL shader verbatim
// ============================================================================
inline float SmoothStepF(float edge0, float edge1, float x) noexcept
{
    const float denom = edge1 - edge0;
    if (std::abs(denom) < 1e-6f) return (x >= edge1) ? 1.0f : 0.0f;
    const float t = Clamp((x - edge0) / denom, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline Vec3 RotX(const Vec3& v, float a) noexcept
{
    const float c = std::cos(a), s = std::sin(a);
    return { v.x, v.y * c - v.z * s, v.y * s + v.z * c };
}

inline Vec3 RotY(const Vec3& v, float a) noexcept
{
    const float c = std::cos(a), s = std::sin(a);
    return { v.x * c + v.z * s, v.y, -v.x * s + v.z * c };
}

inline Vec3 RotZ(const Vec3& v, float a) noexcept
{
    const float c = std::cos(a), s = std::sin(a);
    return { v.x * c - v.y * s, v.x * s + v.y * c, v.z };
}

// Deform a single canonical upright humanoid vertex (+X right, +Y up 0..H, -Z forward).
// Identical mathematical skeleton to the GLSL vertex shader in ShadersGLES.h!
inline void SkinVertexCanonical(Vec3& pos, Vec3& nrm, const HumanPoseParams& p) noexcept
{
    if (p.mode == HumanAnimMode::Rigid) return;

    const float H = std::max(0.5f, p.heightM);
    const float nx = pos.x / H;
    const float ny = pos.y / H;

    if (p.mode == HumanAnimMode::Seated)
    {
        // Seated pose: lower pelvis onto chair cushion, swing thighs forward (+84 deg -> -Z),
        // drop shins straight down (-84 deg -> -Y) so feet rest squarely on the floor!
        const float breath = std::sin(p.actionPhase * 2.1f);
        const float wLeg = SmoothStepF(0.54f, 0.45f, ny);
        const float wShin = SmoothStepF(0.30f, 0.22f, ny);
        const float wUpper = SmoothStepF(0.50f, 0.60f, ny);
        const float wHead = SmoothStepF(0.83f, 0.89f, ny) * SmoothStepF(0.16f, 0.08f, std::abs(nx));
        const float wArmL = SmoothStepF(-0.105f, -0.165f, nx) * SmoothStepF(0.42f, 0.50f, ny) * SmoothStepF(0.86f, 0.78f, ny);
        const float wArmR = SmoothStepF( 0.105f,  0.165f, nx) * SmoothStepF(0.42f, 0.50f, ny) * SmoothStepF(0.86f, 0.78f, ny);
        const float wFore = SmoothStepF(0.66f, 0.58f, ny);

        Vec3 q = pos;
        Vec3 n = nrm;

        // Drop torso & hips so hip sits cleanly on cafe chair seat (~0.48m above floor)
        q.y -= 0.21f * H;

        // Legs -> forward thigh (+1.44 rad around +X turns -Y to -Z!), then downward shin (-1.42 rad)
        if (wLeg > 1e-4f)
        {
            const Vec3 hipPivot{ (nx < 0.0f ? -0.088f : 0.088f) * H, (0.495f - 0.21f) * H, 0.0f };
            const float thighA = 1.42f * wLeg;
            Vec3 lp = hipPivot + RotX(q - hipPivot, thighA);
            Vec3 ln = RotX(n, thighA);
            if (wShin > 1e-4f)
            {
                const Vec3 kneeRest{ hipPivot.x, (0.268f - 0.21f) * H, 0.0f };
                const Vec3 kneePos = hipPivot + RotX(kneeRest - hipPivot, thighA);
                const float shinA = -1.40f * wShin;
                lp = kneePos + RotX(lp - kneePos, shinA);
                ln = RotX(ln, shinA);
            }
            // Keep feet cleanly above zellige floor (y >= 0)
            lp.y = std::max(lp.y, 0.0f);
            q = lp;
            n = ln;
        }

        // Upper body subtle relaxed breathing & occasional mint-tea sip with right arm
        if (wUpper > 1e-4f)
        {
            const Vec3 spPivot{0.0f, (0.52f - 0.21f) * H, 0.0f};
            const float lean = (0.06f + 0.015f * breath) * wUpper;
            q = spPivot + RotX(q - spPivot, -lean); // Subtle relaxed forward lean toward table (-Z)
            n = RotX(n, -lean);
        }
        if (wArmL > 1e-4f)
        {
            const Vec3 shL{-0.175f * H, (0.798f - 0.21f) * H, 0.0f};
            q = shL + RotX(q - shL, 0.62f * wArmL);
            n = RotX(n, 0.62f * wArmL);
            if (wFore > 1e-4f)
            {
                const Vec3 elL = shL + RotX(Vec3{-0.03f * H, -0.16f * H, 0.0f}, 0.62f);
                q = elL + RotX(q - elL, 0.65f * wArmL * wFore);
                n = RotX(n, 0.65f * wArmL * wFore);
            }
        }
        if (wArmR > 1e-4f)
        {
            const float sip = (p.rightArm == RightArmAction::SipTea)
                ? (0.5f + 0.5f * std::sin(p.actionPhase * 1.15f)) * 0.45f : 0.0f;
            const Vec3 shR{ 0.175f * H, (0.798f - 0.21f) * H, 0.0f};
            const float sa = (0.65f + sip) * wArmR;
            q = shR + RotX(q - shR, sa);
            n = RotX(n, sa);
            if (wFore > 1e-4f)
            {
                const Vec3 elR = shR + RotX(Vec3{0.03f * H, -0.16f * H, 0.0f}, sa);
                const float fa = (0.68f + sip * 0.9f) * wArmR * wFore;
                q = elR + RotX(q - elR, fa);
                n = RotX(n, fa);
            }
        }
        if (wHead > 1e-4f)
        {
            const Vec3 nk{0.0f, (0.835f - 0.21f) * H, 0.0f};
            const float hy = (p.headYawRad + 0.14f * std::sin(p.actionPhase * 0.75f)) * wHead;
            q = nk + RotY(q - nk, hy);
            n = RotY(n, hy);
        }
        pos = q;
        nrm = n.Normalized();
        return;
    }

    // ---- LOCOMOTION / IDLE / ACTIONS (13-Bone Hierarchical FK) ----
    const float ph = p.gaitPhase;
    const float mv = Clamp(p.move01, 0.0f, 1.0f);
    const float sp = Clamp(p.sprint01, 0.0f, 1.0f);
    const float cr = Clamp(p.crouch01, 0.0f, 1.0f);
    const float jt = Clamp(p.jumpTuck01, 0.0f, 1.0f);
    const float sL = std::sin(ph);
    const float sR = -sL;
    const float cL = std::cos(ph);
    const float breath = std::sin(p.actionPhase * 2.35f);

    const float wLeg  = SmoothStepF(0.535f, 0.445f, ny);
    const float wL    = wLeg * SmoothStepF( 0.015f, -0.030f, nx);
    const float wR    = wLeg * SmoothStepF(-0.015f,  0.030f, nx);
    const float wShin = SmoothStepF(0.305f, 0.215f, ny);
    const float wUpper = SmoothStepF(0.495f, 0.595f, ny);
    const float wArmL = SmoothStepF(-0.112f, -0.172f, nx) * SmoothStepF(0.40f, 0.48f, ny) * SmoothStepF(0.865f, 0.785f, ny);
    const float wArmR = SmoothStepF( 0.112f,  0.172f, nx) * SmoothStepF(0.40f, 0.48f, ny) * SmoothStepF(0.865f, 0.785f, ny);
    const float wFore = SmoothStepF(0.665f, 0.575f, ny);
    const float wHead = SmoothStepF(0.825f, 0.885f, ny) * SmoothStepF(0.165f, 0.085f, std::abs(nx));

    const float strideAmp = Lerp(0.46f, 0.86f, sp) * mv;
    const float bobY = (0.024f * std::abs(sL) * mv + 0.004f * breath - 0.11f * cr + 0.06f * jt) * H;
    const float swayX = 0.010f * cL * mv * H;
    const float pelvisYaw = 0.075f * sL * mv;

    Vec3 q = pos;
    Vec3 n = nrm;

    // 1. Left & Right Leg FK chains (+X rot swings -Y limb forward toward -Z; negative knee rot bends shin back toward +Z!)
    if (wL > 1e-4f)
    {
        const Vec3 hip{-0.088f * H, 0.495f * H, 0.0f};
        const float thighA = (sL * strideAmp + 0.48f * cr + 0.62f * jt) * wL;
        const float swingLift = std::max(0.0f, cL) * Lerp(0.54f, 1.08f, sp) * mv;
        const float kneeA = -(swingLift + 0.86f * cr + 1.05f * jt) * wL * wShin;
        q = hip + RotX(q - hip, thighA);
        n = RotX(n, thighA);
        if (wShin > 1e-4f)
        {
            const Vec3 kneePos = hip + RotX(Vec3{0.0f, -0.227f * H, 0.0f}, thighA);
            q = kneePos + RotX(q - kneePos, kneeA);
            n = RotX(n, kneeA);
        }
        q.y += p.leftFootIkY * wL;
    }
    if (wR > 1e-4f)
    {
        const Vec3 hip{ 0.088f * H, 0.495f * H, 0.0f};
        const float thighA = (sR * strideAmp + 0.48f * cr + 0.45f * jt) * wR;
        const float swingLift = std::max(0.0f, -cL) * Lerp(0.54f, 1.08f, sp) * mv;
        const float kneeA = -(swingLift + 0.86f * cr + 0.78f * jt) * wR * wShin;
        q = hip + RotX(q - hip, thighA);
        n = RotX(n, thighA);
        if (wShin > 1e-4f)
        {
            const Vec3 kneePos = hip + RotX(Vec3{0.0f, -0.227f * H, 0.0f}, thighA);
            q = kneePos + RotX(q - kneePos, kneeA);
            n = RotX(n, kneeA);
        }
        q.y += p.rightFootIkY * wR;
    }

    // 2. Pelvis bob & yaw twist
    q.y += bobY * SmoothStepF(0.06f, 0.42f, ny);
    q.x += swayX * SmoothStepF(0.15f, 0.52f, ny);
    q = RotY(q, pelvisYaw * SmoothStepF(0.25f, 0.55f, ny));
    n = RotY(n, pelvisYaw * SmoothStepF(0.25f, 0.55f, ny));

    // 3. Spine & Chest counter-twist + athletic forward lean (-X rot pitches +Y torso toward -Z forward!)
    if (wUpper > 1e-4f)
    {
        const Vec3 spP{0.0f, 0.52f * H, 0.0f};
        const float chestYaw = -0.115f * sL * mv * wUpper;
        const float leanFwd  = -(Lerp(0.04f, 0.19f, sp) * mv + 0.22f * cr - 0.012f * breath) * wUpper;
        Vec3 rel = q - spP;
        // Subtle idle chest breathing expansion
        rel.z *= 1.0f + 0.014f * breath * wUpper;
        rel = RotY(RotX(rel, leanFwd), chestYaw);
        q = spP + rel;
        n = RotY(RotX(n, leanFwd), chestYaw);
    }

    // 4. Left Arm FK chain (opposite swing to left leg!)
    if (wArmL > 1e-4f)
    {
        const Vec3 sh{-0.175f * H, 0.798f * H + bobY, 0.0f};
        const float shPitch = (sR * Lerp(0.42f, 0.82f, sp) * mv + 0.55f * jt) * wArmL;
        const float elBend  = (Lerp(0.16f, 0.74f, sp) * mv + 0.35f * jt + 0.08f) * wArmL * wFore;
        q = sh + RotX(q - sh, shPitch);
        n = RotX(n, shPitch);
        if (wFore > 1e-4f)
        {
            const Vec3 elPos = sh + RotX(Vec3{-0.03f * H, -0.16f * H, 0.0f}, shPitch);
            q = elPos + RotX(q - elPos, elBend);
            n = RotX(n, elBend);
        }
    }

    // 5. Right Arm FK chain (natural swing blended smoothly with Phone / Pistol / Knife / Wave / Traffic / Smoke!)
    if (wArmR > 1e-4f)
    {
        const Vec3 sh{ 0.175f * H, 0.798f * H + bobY, 0.0f};
        const float basePitch = sL * Lerp(0.42f, 0.82f, sp) * mv + 0.55f * jt;
        const float baseElbow = Lerp(0.16f, 0.74f, sp) * mv + 0.35f * jt + 0.08f;
        float actPitch = basePitch;
        float actElbow = baseElbow;
        float actRoll  = 0.0f;
        switch (p.rightArm)
        {
            case RightArmAction::PhoneEar:
                actPitch = 1.08f + 0.04f * std::sin(p.actionPhase * 2.2f);
                actElbow = 1.48f;
                actRoll  = -0.24f; // Brings hand right to ear like Dzair Image #3!
                break;
            case RightArmAction::CheckPhone:
                actPitch = 0.62f;
                actElbow = 1.08f;
                actRoll  = -0.18f;
                break;
            case RightArmAction::PistolAim:
                actPitch = 1.48f;
                actElbow = 0.08f;
                actRoll  = -0.10f;
                break;
            case RightArmAction::KnifeSlash:
                actPitch = 1.15f + 0.82f * std::sin(p.actionPhase * 11.0f);
                actElbow = 0.45f;
                actRoll  = -0.35f * std::cos(p.actionPhase * 11.0f);
                break;
            case RightArmAction::WaveGreet:
                actPitch = 1.92f;
                actElbow = 0.82f + 0.28f * std::sin(p.actionPhase * 8.5f);
                actRoll  = 0.28f + 0.18f * std::sin(p.actionPhase * 8.5f);
                break;
            case RightArmAction::DirectTraffic:
                actPitch = 1.38f + 0.36f * std::sin(p.actionPhase * 3.1f);
                actElbow = 0.32f + 0.22f * std::cos(p.actionPhase * 3.1f);
                actRoll  = 0.22f;
                break;
            case RightArmAction::SmokePuff:
            {
                const float puff = 0.5f + 0.5f * std::sin(p.actionPhase * 1.4f);
                actPitch = Lerp(0.35f, 1.12f, puff);
                actElbow = Lerp(0.45f, 1.38f, puff);
                actRoll  = Lerp(0.0f, -0.26f, puff);
                break;
            }
            default:
                break;
        }
        const float ab = Clamp(p.armActionBlend, 0.0f, 1.0f);
        const float shPitch = Lerp(basePitch, actPitch, ab) * wArmR;
        const float shRoll  = (actRoll * ab) * wArmR;
        const float elBend  = Lerp(baseElbow, actElbow, ab) * wArmR * wFore;
        q = sh + RotZ(RotX(q - sh, shPitch), shRoll);
        n = RotZ(RotX(n, shPitch), shRoll);
        if (wFore > 1e-4f)
        {
            const Vec3 elPos = sh + RotZ(RotX(Vec3{0.03f * H, -0.16f * H, 0.0f}, shPitch), shRoll);
            q = elPos + RotX(q - elPos, elBend);
            n = RotX(n, elBend);
        }
    }

    // 6. Neck & Head look-at + natural micro-nod
    if (wHead > 1e-4f)
    {
        const Vec3 nk{0.0f, 0.835f * H + bobY, 0.0f};
        const float hy = p.headYawRad * wHead;
        const float hp = (p.headPitchRad + 0.025f * std::sin(p.actionPhase * 1.7f)) * wHead;
        q = nk + RotY(RotX(q - nk, hp), hy);
        n = RotY(RotX(n, hp), hy);
    }

    // Ground foot sole clamp so heels never sink beneath pavement
    if (q.y < 0.0f && ny < 0.14f) q.y = 0.0f;

    pos = q;
    nrm = n.Normalized();
}

// Compute forward-kinematics world joint positions (in canonical character space) for testing/debug/IK
inline std::array<Vec3, kHumanBoneCount> EvaluateBonePositions(const HumanPoseParams& p) noexcept
{
    std::array<Vec3, kHumanBoneCount> out{};
    for (int i = 0; i < kHumanBoneCount; ++i)
    {
        Vec3 pos = kCanonicalSkeleton[static_cast<size_t>(i)].restPosNorm * p.heightM;
        Vec3 nrm{0.0f, 1.0f, 0.0f};
        SkinVertexCanonical(pos, nrm, p);
        out[static_cast<size_t>(i)] = pos;
    }
    return out;
}

// CPU batch vertex skinning fallback / offline verification utility
inline void SkinVerticesCpu(const std::vector<Vec3>& srcPos,
                            const std::vector<Vec3>& srcNrm,
                            std::vector<Vec3>& dstPos,
                            std::vector<Vec3>& dstNrm,
                            const HumanPoseParams& p)
{
    const size_t n = srcPos.size();
    dstPos.resize(n);
    dstNrm.resize(n);
    for (size_t i = 0; i < n; ++i)
    {
        Vec3 vp = srcPos[i];
        Vec3 vn = (i < srcNrm.size()) ? srcNrm[i] : Vec3{0.0f, 1.0f, 0.0f};
        SkinVertexCanonical(vp, vn, p);
        dstPos[i] = vp;
        dstNrm[i] = vn;
    }
}

// ============================================================================
// v7.0.0 ULTRA — 14-BONE PER-MESH AUTO-FITTED NORMALIZED LBS SKELETON
// Guarantees:
//   - sum(weights[0..3]) == 1.0000 for EVERY vertex
//   - 100% RIGID BONE_HEAD above the auto-detected neck pinch (0.000 mm face/jaw warp!)
//   - Strict lateral arm separation (arms NEVER grab thighs/pelvis!)
//   - Exact auto-detected crotch & dual-leg centroid clustering (zero fused legs!)
//   - Automatic stride damping for pre-posed CC0 GLBs with large rest dimZ/H!
// ============================================================================

inline constexpr int kLbsBoneCount = 14;

enum LbsBoneId : int
{
    LBS_PELVIS    = 0,
    LBS_SPINE     = 1,
    LBS_CHEST     = 2,
    LBS_HEAD      = 3,
    LBS_THIGH_L   = 4,
    LBS_SHIN_L    = 5,
    LBS_FOOT_L    = 6,
    LBS_THIGH_R   = 7,
    LBS_SHIN_R    = 8,
    LBS_FOOT_R    = 9,
    LBS_UPARM_L   = 10,
    LBS_FOREARM_L = 11,
    LBS_UPARM_R   = 12,
    LBS_FOREARM_R = 13
};

struct FittedHumanSkeleton
{
    float heightM        = 1.78f;
    float widthM         = 0.58f;
    float depthM         = 0.35f;
    float minY           = 0.0f;
    float centerX        = 0.0f;
    float centerZ        = 0.0f;
    float pelvisY        = 0.89f;
    float crotchY        = 0.82f;
    float waistY         = 1.02f;
    float chestY         = 1.28f;
    float shoulderY      = 1.44f;
    float neckY          = 1.50f;  // Strict neck pinch: above neckY -> 100% rigid LBS_HEAD!
    float kneeY          = 0.48f;
    float ankleY         = 0.11f;
    float hipHalfX       = 0.095f;
    float torsoHalfX     = 0.155f; // Auto-measured torso half-width at chest/waist
    float shoulderHalfX  = 0.195f;
    float elbowY         = 1.15f;
    float legSplitX      = 0.0f;   // Auto-centered X boundary between left & right legs
    float strideDamp     = 1.0f;   // 1.0 for clean neutral standing GLB, damped for pre-posed GLBs
    Vec3  jointRest[kLbsBoneCount]{};
};

// Column-major 4x4 matrix (matches OpenGL ES 3.0 mat4 layout)
struct LbsMat4
{
    float m[16] = {
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1
    };

    static LbsMat4 Identity() noexcept { return LbsMat4{}; }

    static LbsMat4 Translate(const Vec3& t) noexcept
    {
        LbsMat4 r;
        r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
        return r;
    }

    static LbsMat4 RotX(float a) noexcept
    {
        LbsMat4 r;
        const float c = std::cos(a), s = std::sin(a);
        r.m[5] = c;  r.m[6] = s;
        r.m[9] = -s; r.m[10] = c;
        return r;
    }

    static LbsMat4 RotY(float a) noexcept
    {
        LbsMat4 r;
        const float c = std::cos(a), s = std::sin(a);
        r.m[0] = c;  r.m[2] = -s;
        r.m[8] = s;  r.m[10] = c;
        return r;
    }

    static LbsMat4 RotZ(float a) noexcept
    {
        LbsMat4 r;
        const float c = std::cos(a), s = std::sin(a);
        r.m[0] = c;  r.m[1] = s;
        r.m[4] = -s; r.m[5] = c;
        return r;
    }

    LbsMat4 operator*(const LbsMat4& b) const noexcept
    {
        LbsMat4 r;
        for (int col = 0; col < 4; ++col)
        {
            for (int row = 0; row < 4; ++row)
            {
                r.m[col * 4 + row] =
                    m[0 * 4 + row] * b.m[col * 4 + 0] +
                    m[1 * 4 + row] * b.m[col * 4 + 1] +
                    m[2 * 4 + row] * b.m[col * 4 + 2] +
                    m[3 * 4 + row] * b.m[col * 4 + 3];
            }
        }
        return r;
    }

    Vec3 TransformPoint(const Vec3& p) const noexcept
    {
        return {
            m[0]*p.x + m[4]*p.y + m[8]*p.z  + m[12],
            m[1]*p.x + m[5]*p.y + m[9]*p.z  + m[13],
            m[2]*p.x + m[6]*p.y + m[10]*p.z + m[14]
        };
    }

    Vec3 TransformDir(const Vec3& d) const noexcept
    {
        return {
            m[0]*d.x + m[4]*d.y + m[8]*d.z,
            m[1]*d.x + m[5]*d.y + m[9]*d.z,
            m[2]*d.x + m[6]*d.y + m[10]*d.z
        };
    }
};

struct VertexLbsWeight
{
    float j[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    float w[4] = {1.0f, 0.0f, 0.0f, 0.0f};
};

// Analyze normalized mesh vertices (feet at y=0, facing -Z, head at y=+heightM) and slice exact anatomical landmarks
inline FittedHumanSkeleton AutoFitHumanSkeleton(const Vec3* positions, size_t count, float fallbackHeightM = 1.78f) noexcept
{
    FittedHumanSkeleton sk{};
    if (!positions || count < 16)
    {
        sk.heightM = fallbackHeightM;
        sk.pelvisY = 0.50f * fallbackHeightM;
        sk.crotchY = 0.455f * fallbackHeightM;
        sk.waistY  = 0.575f * fallbackHeightM;
        sk.chestY  = 0.72f * fallbackHeightM;
        sk.shoulderY = 0.805f * fallbackHeightM;
        sk.neckY   = 0.842f * fallbackHeightM;
        sk.kneeY   = 0.270f * fallbackHeightM;
        sk.ankleY  = 0.062f * fallbackHeightM;
        sk.elbowY  = 0.640f * fallbackHeightM;
        sk.hipHalfX = 0.056f * fallbackHeightM;
        sk.torsoHalfX = 0.095f * fallbackHeightM;
        sk.shoulderHalfX = 0.115f * fallbackHeightM;
        sk.strideDamp = 1.0f;
    }
    else
    {
        Vec3 bMin = positions[0], bMax = positions[0];
        for (size_t i = 1; i < count; ++i)
        {
            bMin.x = std::min(bMin.x, positions[i].x);
            bMin.y = std::min(bMin.y, positions[i].y);
            bMin.z = std::min(bMin.z, positions[i].z);
            bMax.x = std::max(bMax.x, positions[i].x);
            bMax.y = std::max(bMax.y, positions[i].y);
            bMax.z = std::max(bMax.z, positions[i].z);
        }
        const float H = std::max(0.5f, bMax.y - bMin.y);
        sk.minY    = bMin.y;
        sk.heightM = H;
        sk.widthM  = std::max(0.18f, bMax.x - bMin.x);
        sk.depthM  = std::max(0.12f, bMax.z - bMin.z);
        sk.centerX = 0.5f * (bMin.x + bMax.x);
        sk.centerZ = 0.5f * (bMin.z + bMax.z);

        // Slice into 40 horizontal bands to detect neck pinch, waist pinch, crotch gap & leg centroids
        constexpr int kBands = 40;
        float bandMinX[kBands], bandMaxX[kBands], bandMinAbsX[kBands];
        int   bandCnt[kBands]{};
        for (int b = 0; b < kBands; ++b)
        {
            bandMinX[b] =  1e9f;
            bandMaxX[b] = -1e9f;
            bandMinAbsX[b] = 1e9f;
        }

        double legSumL = 0.0, legSumR = 0.0;
        int    legCntL = 0,   legCntR = 0;
        double waistAbsSum = 0.0;
        int    waistCnt = 0;

        for (size_t i = 0; i < count; ++i)
        {
            const float rx = positions[i].x - sk.centerX;
            const float ny = Clamp((positions[i].y - bMin.y) / H, 0.0f, 0.9999f);
            const int b = Clamp(static_cast<int>(ny * kBands), 0, kBands - 1);
            bandMinX[b] = std::min(bandMinX[b], rx);
            bandMaxX[b] = std::max(bandMaxX[b], rx);
            bandMinAbsX[b] = std::min(bandMinAbsX[b], std::abs(rx));
            bandCnt[b]++;

            if (ny >= 0.14f && ny <= 0.40f)
            {
                if (rx < 0.0f) { legSumL += rx; legCntL++; }
                else           { legSumR += rx; legCntR++; }
            }
            if (ny >= 0.56f && ny <= 0.66f && std::abs(rx) < 0.155f * H)
            {
                waistAbsSum += std::abs(rx);
                waistCnt++;
            }
        }

        // 1. Detect narrowest neck band in [0.80 .. 0.89] H -> clamp conservatively so jaw/chin stay 100% rigid!
        float bestNeckSpan = 1e9f;
        float bestNeckNy   = 0.840f;
        for (int b = 32; b <= 35; ++b)
        {
            if (bandCnt[b] < 3) continue;
            const float span = bandMaxX[b] - bandMinX[b];
            if (span < bestNeckSpan)
            {
                bestNeckSpan = span;
                bestNeckNy = (static_cast<float>(b) + 0.5f) / static_cast<float>(kBands);
            }
        }
        sk.neckY     = bMin.y + Clamp(bestNeckNy, 0.818f, 0.855f) * H;
        sk.shoulderY = bMin.y + Clamp(bestNeckNy - 0.042f, 0.770f, 0.812f) * H;
        sk.chestY    = bMin.y + 0.715f * H;
        sk.waistY    = bMin.y + 0.578f * H;
        sk.elbowY    = bMin.y + 0.635f * H;

        // 2. Detect crotch split in [0.38 .. 0.50] H (highest band with a central X gap)
        float crotchNy = 0.458f;
        for (int b = 19; b >= 15; --b)
        {
            if (bandCnt[b] >= 4 && bandMinAbsX[b] > 0.008f * H)
            {
                crotchNy = (static_cast<float>(b) + 1.0f) / static_cast<float>(kBands);
                break;
            }
        }
        sk.crotchY = bMin.y + Clamp(crotchNy, 0.42f, 0.485f) * H;
        sk.pelvisY = bMin.y + Clamp(crotchNy + 0.048f, 0.475f, 0.530f) * H;
        sk.kneeY   = bMin.y + 0.268f * H;
        sk.ankleY  = bMin.y + 0.058f * H;

        // 3. Exact left/right leg centroids & torso/shoulder lateral boundary
        const float meanL = (legCntL > 4) ? static_cast<float>(legSumL / legCntL) : -0.056f * H;
        const float meanR = (legCntR > 4) ? static_cast<float>(legSumR / legCntR) :  0.056f * H;
        sk.legSplitX = sk.centerX + Clamp(0.5f * (meanL + meanR), -0.025f * H, 0.025f * H);
        sk.hipHalfX  = Clamp(0.5f * (meanR - meanL), 0.042f * H, 0.082f * H);

        // Measure inner torso half-width to separate hanging arms cleanly from waist/hips
        const float meanWaist = (waistCnt > 8) ? static_cast<float>(waistAbsSum / waistCnt) * 1.48f : 0.095f * H;
        sk.torsoHalfX    = Clamp(meanWaist, 0.078f * H, 0.122f * H);
        sk.shoulderHalfX = Clamp(sk.torsoHalfX * 1.24f, 0.098f * H, 0.148f * H);

        // 4. Pre-posed GLB protection: neutral standing humans have depthM/H <= 0.24 (~0.35m/1.89m = 0.185)
        //    Mid-stride/runner GLBs (e.g. slot 88 depth/H = 0.70, slot 89 = 0.45) get smooth damped swing so legs NEVER twist!
        const float depthRatio = sk.depthM / H;
        if (depthRatio <= 0.24f)      sk.strideDamp = 1.0f;
        else if (depthRatio >= 0.55f) sk.strideDamp = 0.22f;
        else                          sk.strideDamp = Lerp(1.0f, 0.22f, (depthRatio - 0.24f) / 0.31f);
    }

    const float cx = sk.centerX;
    const float cz = sk.centerZ;
    sk.jointRest[LBS_PELVIS]    = {cx, sk.pelvisY, cz};
    sk.jointRest[LBS_SPINE]     = {cx, sk.waistY,  cz};
    sk.jointRest[LBS_CHEST]     = {cx, sk.chestY,  cz};
    sk.jointRest[LBS_HEAD]      = {cx, sk.neckY,   cz};
    sk.jointRest[LBS_THIGH_L]   = {sk.legSplitX - sk.hipHalfX, sk.pelvisY - 0.015f * sk.heightM, cz};
    sk.jointRest[LBS_SHIN_L]    = {sk.legSplitX - sk.hipHalfX, sk.kneeY,  cz};
    sk.jointRest[LBS_FOOT_L]    = {sk.legSplitX - sk.hipHalfX, sk.ankleY, cz};
    sk.jointRest[LBS_THIGH_R]   = {sk.legSplitX + sk.hipHalfX, sk.pelvisY - 0.015f * sk.heightM, cz};
    sk.jointRest[LBS_SHIN_R]    = {sk.legSplitX + sk.hipHalfX, sk.kneeY,  cz};
    sk.jointRest[LBS_FOOT_R]    = {sk.legSplitX + sk.hipHalfX, sk.ankleY, cz};
    sk.jointRest[LBS_UPARM_L]   = {cx - sk.shoulderHalfX, sk.shoulderY, cz};
    sk.jointRest[LBS_FOREARM_L] = {cx - sk.shoulderHalfX * 1.12f, sk.elbowY, cz};
    sk.jointRest[LBS_UPARM_R]   = {cx + sk.shoulderHalfX, sk.shoulderY, cz};
    sk.jointRest[LBS_FOREARM_R] = {cx + sk.shoulderHalfX * 1.12f, sk.elbowY, cz};
    return sk;
}

// Compute strictly normalized (sum == 1.0) 4-bone LBS weights for one vertex
inline VertexLbsWeight ComputeVertexLbsWeight(const Vec3& p, const FittedHumanSkeleton& sk) noexcept
{
    const float H  = std::max(0.5f, sk.heightM);
    const float y  = p.y;
    const float rx = p.x - sk.centerX;
    const float ax = std::abs(rx);

    float accum[kLbsBoneCount]{};

    // 1. STRICT HEAD/FACE RIGIDITY: above neckY + 0.014*H -> 100.0% LBS_HEAD (0.000mm face/jaw/ear distortion!)
    const float neckBlendLo = sk.neckY - 0.012f * H;
    const float neckBlendHi = sk.neckY + 0.014f * H;
    if (y >= neckBlendHi)
    {
        VertexLbsWeight out;
        out.j[0] = static_cast<float>(LBS_HEAD);
        out.w[0] = 1.0f;
        return out;
    }

    // 2. STRICT ARM DETECTION (only laterally outside torsoHalfX AND above mid-thigh crotchY - 0.04*H)
    //    Guaranteed disjoint from legs & pelvis center!
    const float armLowY  = sk.crotchY - 0.055f * H;
    const float armHighY = sk.neckY + 0.006f * H;
    const float armInnerX = Lerp(sk.torsoHalfX * 1.14f, sk.torsoHalfX * 0.94f,
                                 Smoothstep(sk.waistY, sk.shoulderY, y));
    const float armOuterX = armInnerX + 0.036f * H;
    float wArm = 0.0f;
    if (y > armLowY && y < armHighY && ax > armInnerX)
    {
        wArm = Smoothstep(armInnerX, armOuterX, ax) *
               Smoothstep(armLowY, armLowY + 0.04f * H, y) *
               Smoothstep(armHighY, sk.shoulderY - 0.01f * H, y);
    }

    if (wArm > 0.0001f)
    {
        const bool isLeft = (rx < 0.0f);
        const int bUp   = isLeft ? LBS_UPARM_L   : LBS_UPARM_R;
        const int bFore = isLeft ? LBS_FOREARM_L : LBS_FOREARM_R;
        const float tFore = Smoothstep(sk.elbowY + 0.035f * H, sk.elbowY - 0.035f * H, y);
        accum[bUp]   += wArm * (1.0f - tFore);
        accum[bFore] += wArm * tFore;
    }

    const float rem = 1.0f - wArm;
    if (rem > 0.0001f)
    {
        // 3. LOWER BODY (legs below pelvisY, strictly never overlaps wArm since legs stay inside torsoHalfX)
        const float legTop = sk.pelvisY + 0.025f * H;
        const float legBot = sk.crotchY - 0.015f * H;
        const float wLeg = Smoothstep(legTop, legBot, y);
        const float wBody = 1.0f - wLeg;

        if (wLeg > 0.0001f)
        {
            const float lx = p.x - sk.legSplitX;
            // Tight crisp split between L and R thighs so trousers never fuse together
            const float splitBand = (y < sk.crotchY) ? 0.006f * H : 0.020f * H;
            const float fracR = Smoothstep(-splitBand, splitBand, lx);
            const float fracL = 1.0f - fracR;

            const float tShin = Smoothstep(sk.kneeY + 0.032f * H, sk.kneeY - 0.032f * H, y);
            const float tFoot = Smoothstep(sk.ankleY + 0.020f * H, sk.ankleY - 0.018f * H, y);
            const float wThigh = 1.0f - tShin;
            const float wShin  = tShin * (1.0f - tFoot);
            const float wFoot  = tShin * tFoot;

            accum[LBS_THIGH_L] += rem * wLeg * fracL * wThigh;
            accum[LBS_SHIN_L]  += rem * wLeg * fracL * wShin;
            accum[LBS_FOOT_L]  += rem * wLeg * fracL * wFoot;
            accum[LBS_THIGH_R] += rem * wLeg * fracR * wThigh;
            accum[LBS_SHIN_R]  += rem * wLeg * fracR * wShin;
            accum[LBS_FOOT_R]  += rem * wLeg * fracR * wFoot;
        }

        if (wBody > 0.0001f)
        {
            // Pelvis -> Spine -> Chest -> Neck blend into Head
            const float wHead  = Smoothstep(neckBlendLo, neckBlendHi, y);
            const float wTorso = 1.0f - wHead;
            const float tSpine = Smoothstep(sk.pelvisY, sk.waistY + 0.03f * H, y);
            const float tChest = Smoothstep(sk.waistY + 0.02f * H, sk.chestY + 0.02f * H, y);
            const float wPelv  = (1.0f - tSpine);
            const float wSpn   = tSpine * (1.0f - tChest);
            const float wChst  = tChest;

            accum[LBS_PELVIS] += rem * wBody * wTorso * wPelv;
            accum[LBS_SPINE]  += rem * wBody * wTorso * wSpn;
            accum[LBS_CHEST]  += rem * wBody * wTorso * wChst;
            accum[LBS_HEAD]   += rem * wBody * wHead;
        }
    }

    // Keep top 4 weights & normalize strictly to sum == 1.0
    int   bestIdx[4] = {0, 0, 0, 0};
    float bestVal[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    for (int b = 0; b < kLbsBoneCount; ++b)
    {
        const float v = accum[b];
        if (v <= bestVal[3]) continue;
        int ins = 3;
        while (ins > 0 && v > bestVal[ins - 1])
        {
            bestVal[ins] = bestVal[ins - 1];
            bestIdx[ins] = bestIdx[ins - 1];
            --ins;
        }
        bestVal[ins] = v;
        bestIdx[ins] = b;
    }

    VertexLbsWeight out;
    const float sum = bestVal[0] + bestVal[1] + bestVal[2] + bestVal[3];
    if (sum > 1e-6f)
    {
        const float inv = 1.0f / sum;
        for (int k = 0; k < 4; ++k)
        {
            out.j[k] = static_cast<float>(bestIdx[k]);
            out.w[k] = bestVal[k] * inv;
        }
    }
    return out;
}

inline void ComputePerVertexLbsWeights(const Vec3* positions, size_t count,
                                       const FittedHumanSkeleton& sk,
                                       std::vector<VertexLbsWeight>& outWeights)
{
    outWeights.resize(count);
    for (size_t i = 0; i < count; ++i)
    {
        outWeights[i] = ComputeVertexLbsWeight(positions[i], sk);
    }
}

// Hierarchical forward kinematics -> returns final skinning matrices: globalPose[i] * invBind[i]
inline std::array<LbsMat4, kLbsBoneCount> SolveHumanBoneMatrices(
    const FittedHumanSkeleton& sk, const HumanPoseParams& p) noexcept
{
    static constexpr int kParent[kLbsBoneCount] = {
        -1,           // 0 PELVIS
        LBS_PELVIS,   // 1 SPINE
        LBS_SPINE,    // 2 CHEST
        LBS_CHEST,    // 3 HEAD
        LBS_PELVIS,   // 4 THIGH_L
        LBS_THIGH_L,  // 5 SHIN_L
        LBS_SHIN_L,   // 6 FOOT_L
        LBS_PELVIS,   // 7 THIGH_R
        LBS_THIGH_R,  // 8 SHIN_R
        LBS_SHIN_R,   // 9 FOOT_R
        LBS_CHEST,    // 10 UPARM_L
        LBS_UPARM_L,  // 11 FOREARM_L
        LBS_CHEST,    // 12 UPARM_R
        LBS_UPARM_R   // 13 FOREARM_R
    };

    const float H = std::max(0.5f, sk.heightM);
    const float d = Clamp(sk.strideDamp, 0.18f, 1.0f);
    const float ph = p.gaitPhase;
    const float mv = Clamp(p.move01, 0.0f, 1.0f);
    const float sp = Clamp(p.sprint01, 0.0f, 1.0f);
    const float cr = Clamp(p.crouch01, 0.0f, 1.0f);
    const float jt = Clamp(p.jumpTuck01, 0.0f, 1.0f);
    const float ab = Clamp(p.armActionBlend, 0.0f, 1.0f);
    const float t  = p.actionPhase;

    const float sL = std::sin(ph);
    const float cL = std::cos(ph);
    const float breath = std::sin(t * 2.25f);

    Vec3  rootOffset{0.0f, 0.0f, 0.0f};
    LbsMat4 localRot[kLbsBoneCount];

    if (p.mode == HumanAnimMode::Seated)
    {
        // Clean cafe chair / TMAX seated kinematics with feet flat near ground
        rootOffset.y = -0.22f * H;
        localRot[LBS_SPINE]   = LbsMat4::RotX(-0.04f + 0.012f * breath);
        localRot[LBS_CHEST]   = LbsMat4::RotX(-0.02f);
        localRot[LBS_HEAD]    = LbsMat4::RotY(Clamp(p.headYawRad, -0.55f, 0.55f) + 0.07f * std::sin(t * 0.65f));
        localRot[LBS_THIGH_L] = LbsMat4::RotZ(-0.07f) * LbsMat4::RotX(1.42f);
        localRot[LBS_SHIN_L]  = LbsMat4::RotX(-1.38f);
        localRot[LBS_FOOT_L]  = LbsMat4::RotX(-0.04f);
        localRot[LBS_THIGH_R] = LbsMat4::RotZ( 0.07f) * LbsMat4::RotX(1.42f);
        localRot[LBS_SHIN_R]  = LbsMat4::RotX(-1.38f);
        localRot[LBS_FOOT_R]  = LbsMat4::RotX(-0.04f);
        localRot[LBS_UPARM_L]   = LbsMat4::RotZ( 0.12f) * LbsMat4::RotX(0.42f);
        localRot[LBS_FOREARM_L] = LbsMat4::RotX(0.68f);
        if (p.rightArm == RightArmAction::SipTea)
        {
            const float sip = std::max(0.0f, std::sin(t * 1.1f));
            localRot[LBS_UPARM_R]   = LbsMat4::RotZ(-0.14f) * LbsMat4::RotX(0.48f + sip * 0.45f);
            localRot[LBS_FOREARM_R] = LbsMat4::RotX(0.75f + sip * 0.72f);
        }
        else
        {
            localRot[LBS_UPARM_R]   = LbsMat4::RotZ(-0.12f) * LbsMat4::RotX(0.42f);
            localRot[LBS_FOREARM_R] = LbsMat4::RotX(0.68f);
        }
    }
    else
    {
        const float hipAmp  = Lerp(0.44f, 0.78f, sp) * mv * d;
        const float kneeAmp = Lerp(0.56f, 1.02f, sp) * mv * d;
        const float armAmp  = Lerp(0.38f, 0.76f, sp) * mv * (0.45f + 0.55f * d);
        const float idleSway = (1.0f - mv) * 0.012f * std::sin(t * 1.15f);

        // Pelvis bob, subtle drop on crouch, lift on jump
        rootOffset.y = (std::abs(sL) * Lerp(0.018f, 0.032f, sp) * mv * d
                        - 0.014f * sp * mv
                        + 0.003f * breath
                        - 0.115f * cr
                        + 0.055f * jt) * H;

        localRot[LBS_PELVIS] = LbsMat4::RotY(0.065f * sL * mv * d) * LbsMat4::RotZ(idleSway + 0.025f * cL * mv * d);

        const float leanX = -(Lerp(0.03f, 0.17f, sp) * mv + 0.22f * cr);
        const float twistY = -0.095f * sL * mv * d;
        localRot[LBS_SPINE] = LbsMat4::RotY(twistY * 0.45f) * LbsMat4::RotX(leanX * 0.55f + 0.008f * breath);
        localRot[LBS_CHEST] = LbsMat4::RotY(twistY * 0.55f) * LbsMat4::RotX(leanX * 0.45f + 0.012f * breath);

        // Counter-stabilize head so gaze stays natural and steady while moving
        const float headYaw = Clamp(p.headYawRad, -0.75f, 0.75f) - twistY * 0.55f;
        const float headPitch = -leanX * 0.42f + 0.015f * std::sin(t * 0.9f);
        localRot[LBS_HEAD] = LbsMat4::RotY(headYaw) * LbsMat4::RotX(headPitch);

        // Left & Right Legs (anatomical forward hip swing + backward knee flexion during recovery!)
        const float hipL  =  sL * hipAmp + 0.46f * cr + 0.58f * jt;
        const float kneeL = -(std::max(0.0f,  cL) * kneeAmp + 0.08f * mv * d + 0.84f * cr + 0.98f * jt);
        const float footL = Clamp(-(hipL + kneeL) * 0.45f + std::max(0.0f, -sL) * 0.16f * mv * d, -0.45f, 0.45f);

        const float hipR  = -sL * hipAmp + 0.46f * cr + 0.42f * jt;
        const float kneeR = -(std::max(0.0f, -cL) * kneeAmp + 0.08f * mv * d + 0.84f * cr + 0.72f * jt);
        const float footR = Clamp(-(hipR + kneeR) * 0.45f + std::max(0.0f,  sL) * 0.16f * mv * d, -0.45f, 0.45f);

        localRot[LBS_THIGH_L] = LbsMat4::RotX(hipL);
        localRot[LBS_SHIN_L]  = LbsMat4::RotX(kneeL);
        localRot[LBS_FOOT_L]  = LbsMat4::RotX(footL);

        localRot[LBS_THIGH_R] = LbsMat4::RotX(hipR);
        localRot[LBS_SHIN_R]  = LbsMat4::RotX(kneeR);
        localRot[LBS_FOOT_R]  = LbsMat4::RotX(footR);

        // Left Arm natural counter-swing
        const float shLP = -sL * armAmp + 0.45f * jt + 0.03f * breath;
        const float elLP = Lerp(0.14f, 0.78f, sp) * mv + 0.06f + 0.25f * jt;
        localRot[LBS_UPARM_L]   = LbsMat4::RotZ(0.04f + 0.06f * sp * mv) * LbsMat4::RotX(shLP);
        localRot[LBS_FOREARM_L] = LbsMat4::RotX(elLP);

        // Right Arm counter-swing blended cleanly with context actions (Phone / Aim / Knife / Wave / Smoke)
        float shRP = sL * armAmp + 0.45f * jt + 0.03f * breath;
        float shRR = -(0.04f + 0.06f * sp * mv);
        float elRP = Lerp(0.14f, 0.78f, sp) * mv + 0.06f + 0.25f * jt;

        if (ab > 0.001f && p.rightArm != RightArmAction::NaturalSwing)
        {
            float tShP = shRP, tShR = shRR, tElP = elRP;
            switch (p.rightArm)
            {
                case RightArmAction::PhoneEar:
                    tShP = 0.86f; tShR = -0.28f; tElP = 1.62f; break;
                case RightArmAction::CheckPhone:
                    tShP = 0.56f; tShR = -0.14f; tElP = 0.92f; break;
                case RightArmAction::PistolAim:
                    tShP = 1.48f; tShR = -0.05f; tElP = 0.14f; break;
                case RightArmAction::KnifeSlash:
                    tShP = 1.05f + std::sin(t * 20.0f) * 0.52f; tShR = -0.32f; tElP = 0.48f; break;
                case RightArmAction::WaveGreet:
                    tShP = 1.72f; tShR = -0.45f + std::sin(t * 8.5f) * 0.22f; tElP = 0.78f; break;
                case RightArmAction::DirectTraffic:
                    tShP = 1.42f + std::sin(t * 2.8f) * 0.28f; tShR = -0.22f; tElP = 0.46f; break;
                case RightArmAction::SmokePuff:
                    tShP = 0.65f + 0.24f * std::max(0.0f, std::sin(t * 1.4f)); tShR = -0.18f; tElP = 1.18f; break;
                case RightArmAction::SipTea:
                    tShP = 0.74f + 0.28f * std::max(0.0f, std::sin(t * 1.1f)); tShR = -0.16f; tElP = 1.24f; break;
                default: break;
            }
            shRP = Lerp(shRP, tShP, ab);
            shRR = Lerp(shRR, tShR, ab);
            elRP = Lerp(elRP, tElP, ab);
        }
        localRot[LBS_UPARM_R]   = LbsMat4::RotZ(shRR) * LbsMat4::RotX(shRP);
        localRot[LBS_FOREARM_R] = LbsMat4::RotX(elRP);
    }

    // Forward kinematics world matrices
    std::array<LbsMat4, kLbsBoneCount> globalPose{};
    std::array<LbsMat4, kLbsBoneCount> skinMats{};
    for (int i = 0; i < kLbsBoneCount; ++i)
    {
        const int par = kParent[i];
        if (par < 0)
        {
            globalPose[i] = LbsMat4::Translate(sk.jointRest[i] + rootOffset) * localRot[i];
        }
        else
        {
            const Vec3 rel = sk.jointRest[i] - sk.jointRest[par];
            globalPose[i] = globalPose[par] * LbsMat4::Translate(rel) * localRot[i];
        }
        skinMats[i] = globalPose[i] * LbsMat4::Translate(sk.jointRest[i] * -1.0f);
    }
    return skinMats;
}

inline Vec3 SkinPointLbsCpu(const Vec3& p, const VertexLbsWeight& vw,
                            const std::array<LbsMat4, kLbsBoneCount>& bones) noexcept
{
    Vec3 acc{0.0f, 0.0f, 0.0f};
    for (int k = 0; k < 4; ++k)
    {
        if (vw.w[k] <= 0.0f) continue;
        const int bi = Clamp(static_cast<int>(vw.j[k] + 0.5f), 0, kLbsBoneCount - 1);
        acc += bones[static_cast<size_t>(bi)].TransformPoint(p) * vw.w[k];
    }
    return acc;
}

} // namespace ElBahdja::Core
