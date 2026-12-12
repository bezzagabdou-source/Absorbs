#pragma once
// ============================================================================
// El Bahdja — FatakaMetalUniforms.h
// Packed uniform blocks for the FATAKA Metal pipeline. These layouts MUST match
// `struct FatakaFrame` / `struct FatakaDraw` in FatakaShaders.metal EXACTLY:
//   - MSL float4        = 16 bytes (4 x float)
//   - MSL float4x4      = 64 bytes (4 x float4 columns, column-major)
//   - trailing floats   = 4 bytes each (MSL float), packed tail-to-tail
//
// Column-major matrix storage (MSL default). Endianness: little (arm64).
// ============================================================================
#include <cstddef>
#include <cstdint>

namespace ElBahdja::Render::Metal
{

struct alignas(16) FatakaFrameUniforms
{
    float viewProj[16];       // MSL float4x4, column-major
    float lightVP0[16];
    float lightVP1[16];
    float camPosExposure[4];    // xyz = camera world pos, w = exposure
    float sunDirNight[4];       // xyz = sun direction,   w = nightFactor 0..1
    float sunColor[4];          // rgb (w unused)
    float skyColor[4];          // rgb
    float bounceColor[4];       // rgb
    float fogColorFogStart[4];  // rgb fog, w = fogStart (meters)
    float screenParams[4];      // 1/viewW, 1/viewH, polishOn, shaftsOn
    float pointLightPosR0[4];   // xyz, w = radius (0 disables)
    float pointLightPosR1[4];
    float pointLightPosR2[4];
    float pointLightCol0[4];    // rgb
    float pointLightCol1[4];
    float pointLightCol2[4];
    float fogEnd     = 0.0f;    // meters
    float vibrance   = 1.0f;
    float time       = 0.0f;    // seconds (wind/cloth/halo phase)
    float shadowTexel = 0.0f;   // 1.0 / cascadeShadowSize
    float hasCascade1 = 0.0f;   // 0 = single cascade, 1 = 2-cascade horizontal atlas
    float useShadow   = 1.0f;   // 0 or 1
    float pad0 = 0.0f;    // rainAmount (0..1), used for wet asphalt and rain-kissed water
    float pad1 = 0.0f;
};
static_assert(sizeof(FatakaFrameUniforms) == 432, "FatakaFrameUniforms must match MSL FatakaFrame (432 bytes)");

struct alignas(16) FatakaDrawUniforms
{
    float model[16];            // MSL float4x4
    float localNorm[16];        // normal matrix (inverse-transpose of model, upper 3x3 + junk)
    float bones[14][16];        // MSL float4x4 bones[14] — 896 bytes
    float rigA[4];              // heightM, gaitOrSpin, moveOrSteer, mode
    float rigB[4];              // wheels: frontZ, rearZ, wheelY, trackHalfX ; wind: z=time
    float rigC[4];              // reserved
    float baseColor[4];         // linear rgb + alpha
    float emissive[4];          // rgb (w unused)
    float uvScalePad[4];        // xy = uvScale
    float metallic   = 0.0f;
    float roughness  = 0.8f;
    float clearcoat  = 0.0f;
    float triplanar  = 0.0f;    // 0 = mesh UVs, >0 = triplanar frequency (1/meters)
    float matKind    = 0.0f;    // fragment material-kind table (0..13)
    float bumpStrength = 0.0f;  // derivative relief strength
    float hasTex     = 0.0f;    // 0 or 1
    float texMode    = 0.0f;    // 0 = albedo slot, 1 = albedo + Lacoste decal slot
};
static_assert(sizeof(FatakaDrawUniforms) == 1152, "FatakaDrawUniforms must match MSL FatakaDraw (1152 bytes)");

// Sky-dome uniforms (fullscreen procedural sky: Rayleigh + Mie + FBM cumulus).
// Own block at fragment buffer index 4 so the frozen FatakaFrame/FatakaDraw
// layouts stay untouched.
struct FatakaSkyUniforms
{
    float camFwd[4];      // xyz = forward vector (w unused)
    float camRight[4];    // xyz
    float camUp[4];       // xyz
    float zenithCol[4];   // rgb (linear-ish sRGB authored palette, shader grades)
    float horizonCol[4];
    float sunDiscCol[4];
    float misc[4];        // x = tanHalfFov, y = aspect, z = time (seconds), w = nightFactor 0..1
    float sunDir[4];      // xyz = sun direction (w unused)
    float screenParams[4]; // x = 1/viewW, y = 1/viewH, z = polishOn, w = shaftsOn
};
static_assert(sizeof(FatakaSkyUniforms) == 144, "FatakaSkyUniforms must match MSL FatakaSky (144 bytes)");

// Per-particle billboard uniforms (smoke/flame/spark/halo). Fragment buffer(5).
// Vertex also reads it (buffer(5)) to expand the camera-facing quad.
struct FatakaParticleUniforms
{
    float worldPosSize[4]; // xyz = world pos, w = half-extent size (meters)
    float color[4];        // rgba
    float camRight[4];     // xyz
    float camUp[4];        // xyz
    float misc[4];         // x = rotation (radians), y = softness
};
static_assert(sizeof(FatakaParticleUniforms) == 80, "FatakaParticleUniforms must match MSL FatakaParticle (80 bytes)");

// Mirrors ElBahdja::Render / HumanSkin.h: j[4] then w[4] — 32 bytes.
struct FatakaLbsWeight
{
    float joints[4];
    float weights[4];
};
static_assert(sizeof(FatakaLbsWeight) == 32, "FatakaLbsWeight must match MSL VertexLbsWeight (32 bytes)");

// GPU vertex layout (interleaved, 48 bytes total) — packed_float3.xyzxyzxyz + uv + color.
// The MSL vertex shader fetches via [[vertex_id]]; no vertex descriptor is used.
struct FatakaGpuVertex
{
    float position[3];   // 12 bytes
    float normal[3];     // 12 bytes
    float uv[2];         //  8 bytes
    float color[4];      // 16 bytes  (RGBA8 unpacked on CPU side or authored float)
};
static_assert(sizeof(FatakaGpuVertex) == 48, "FatakaGpuVertex must match MSL GpuVertex (48 bytes)");

} // namespace ElBahdja::Render::Metal
