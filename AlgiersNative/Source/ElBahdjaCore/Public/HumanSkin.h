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

} // namespace ElBahdja::Core
