#pragma once

#include "CoreMath.h"
#include <algorithm>

namespace ElBahdja::Android::GfxConfig
{

// ============================================================================
// Centralized Graphics Configuration — ALGER HOMTI v11.0.0 (Phase 0 + Phase 1)
// Single source of truth for quality tiers, CSM shadows, IBL cubemap baking,
// Dzair-style warm North African time-of-day lighting palettes, and ACES grade.
// ============================================================================

struct QualityProfile
{
    const char* name;
    float drawDistanceM;
    int   shadowCascadeSize;       // Width/height of ONE cascade tile (atlas is W*cascades x W)
    int   cascadeCount;            // 1 (Low) or 2 (Medium/High/Ultra4K)
    int   farShadowUpdateInterval; // Refresh Cascade 1 every N frames (saves ~50% shadow pass cost)
    float csmNearHalfM;            // Cascade 0 ortho half-extent around player (meters)
    float csmFarHalfM;             // Cascade 1 ortho half-extent around player (meters)
    float nearCullRadiusM;         // Shadow caster cull radius for Cascade 0
    float farCullRadiusM;          // Macro shadow caster cull radius for Cascade 1
    bool  trilinearMipmaps;        // false = GL_LINEAR_MIPMAP_NEAREST (2x faster on ARM Mali!)
    float anisoCap;                // Anisotropic filtering cap clamped by device support
    int   maxGlbTexDim;            // Reference GLB texture cap (matches GlbStreamLoader.java)
    bool  enableSunShafts;         // Directional crepuscular golden haze scattering
    bool  enableFilmPolish;        // Subtle optical vignette + anti-banding micro film grain
};

// Index: 0 = Low, 1 = Medium, 2 = High, 3 = Ultra4K
// v16.0.0 TITAN ENGINE: Always-crisp 2048 HD Fast-Z hardware shadows (8 MB DEPTH16 single-cascade on 4GB,
//                       16 MB dual-cascade 4096x2048 on 6GB/8GB+) with staggered far refresh & tight cull!
inline constexpr QualityProfile kQualityProfiles[4] = {
    // 0: Low — battery / 2-3GB phones (crisp 1024 Fast-Z shadow, bilinear mipmaps, ultra-light draw radius)
    {
        "Low",
        135.0f,
        1024, 1, 1,
        36.0f, 0.0f,
        48.0f, 0.0f,
        false, 1.0f, 256,
        false, false
    },
    // 1: Medium — v17.0.0 SILKY 60FPS preset! Wide 210m skyline (shows distant Algiers buildings & MCA murals clearly!),
    //             fast 1024x1024 DEPTH16 shadow (4x lighter GPU bandwidth = locked silky framerate on all Android phones!),
    //             4x Aniso, bilinear mipmaps, crisp sun shafts & film grade!
    {
        "Medium",
        210.0f,
        1024, 1, 1,
        44.0f, 0.0f,
        58.0f, 0.0f,
        false, 4.0f, 384,
        true, true
    },
    // 2: High — 6GB phones: TRUE 2048x2048 Fast-Z HD shadow (1 tight cascade = HALF shadow draw calls, crisp shadows!), 260m skyline!
    {
        "High",
        260.0f,
        2048, 1, 1,
        52.0f, 0.0f,
        68.0f, 0.0f,
        false, 4.0f, 512,
        true, true
    },
    // 3: Ultra4K — 8GB+ flagship phones: 2048x2048 x 2 Fast-Z CSM, 8x Aniso, trilinear mipmaps, 350m skyline!
    {
        "Ultra4K",
        350.0f,
        2048, 2, 3,
        34.0f, 152.0f,
        50.0f, 174.0f,
        true, 8.0f, 768,
        true, true
    }
};

inline constexpr const QualityProfile& GetQualityProfile(int level)
{
    const int idx = (level < 0) ? 0 : (level > 3 ? 3 : level);
    return kQualityProfiles[idx];
}

// Procedural HDR-encoded Sky Reflection Cubemap (RGBA8 scaled by 1/kEnvHdrScale for ES 3.0 universal filtering)
inline constexpr int   kEnvCubeBaseSize = 32;
inline constexpr int   kEnvCubeMipCount = 5;    // 32 -> 16 -> 8 -> 4 -> 2 (roughness pre-convolution)
inline constexpr float kEnvHdrScale     = 3.0f; // Must match `uEnvMap` decode multiplier in ShadersGLES.h!

// Shadow depth polygon offset (prevents acne on thin facades & curved car roofs while keeping tight contact)
inline constexpr float kShadowPolySlopeFactor = 2.0f;
inline constexpr float kShadowPolyUnits       = 3.5f;

// Smart Dzair The Game (UE5) Algiers Lighting Palettes
// Warm low-angle North African sunlight, dusty ochre-limestone bounce, cool-slate shade, zero neon colors!
struct TimeOfDayPalette
{
    Core::Vec3 sunDirRaw;    // Normalized at apply time
    Core::Vec3 sunColor;     // Linear HDR direct sunlight
    Core::Vec3 skyColor;     // Linear hemisphere zenith fill
    Core::Vec3 bounceColor;  // Linear warm limestone/asphalt ground bounce
    Core::Vec3 fogColor;     // Linear atmospheric dust/marine haze
    Core::Vec3 skyZenith;    // Sky dome zenith color
    Core::Vec3 skyHorizon;   // Sky dome horizon color
    Core::Vec3 sunDiscCol;   // Solar disc & Mie corona tint
    float      fogStart;
    float      fogEnd;
    float      exposure;
    float      vibrance;
    float      nightFactor;
};

// Index matches TimeOfDayPreset: 0=Midday, 1=GoldenSunset, 2=AlgiersNight, 3=FajrDawn
inline constexpr TimeOfDayPalette kTimeOfDayPalettes[4] = {
    // 0: Midday (v16.0.0 DEFAULT: Crisp sunlit Mediterranean Algiers afternoon — true sapphire blue sky,
    //            pure clean sunlight so grey reinforced-concrete Maqam Echahid, white Casbah & cars pop realistically!)
    {
        {0.62f, 0.56f, 0.54f},
        {3.10f, 2.94f, 2.66f},
        {0.34f, 0.52f, 0.80f},
        {0.30f, 0.29f, 0.27f},
        {0.64f, 0.76f, 0.88f},
        {0.065f, 0.24f, 0.62f},
        {0.68f, 0.82f, 0.94f},
        {1.00f, 0.96f, 0.86f},
        165.0f, 920.0f,
        0.96f, 1.04f, 0.0f
    },
    // 1: GoldenSunset (Warm Mediterranean late-afternoon Algiers sunset — rich golden sun + crisp blue-slate shade, zero muddy wash!)
    {
        {-0.74f, 0.36f, -0.56f},
        {3.05f, 2.22f, 1.48f},
        {0.26f, 0.39f, 0.64f},
        {0.32f, 0.26f, 0.21f},
        {0.76f, 0.66f, 0.54f},
        {0.08f, 0.21f, 0.50f},
        {0.92f, 0.72f, 0.50f},
        {1.00f, 0.86f, 0.58f},
        142.0f, 840.0f,
        0.98f, 1.02f, 0.08f
    },
    // 2: AlgiersNight (Crisp blue-silver Mediterranean moonlight + rich warm streetlamp/window contrast!)
    {
        {-0.35f, 0.58f, -0.73f},
        {0.44f, 0.59f, 0.92f},
        {0.058f, 0.118f, 0.26f},
        {0.048f, 0.068f, 0.11f},
        {0.038f, 0.068f, 0.14f},
        {0.007f, 0.015f, 0.046f},
        {0.040f, 0.072f, 0.155f},
        {0.80f, 0.88f, 1.00f},
        165.0f, 940.0f,
        1.14f, 0.96f, 1.0f
    },
    // 3: FajrDawn (Serene misty-gold Mediterranean sunrise over Bay of Algiers!)
    {
        {0.83f, 0.19f, -0.52f},
        {2.46f, 1.76f, 1.16f},
        {0.29f, 0.34f, 0.50f},
        {0.29f, 0.23f, 0.18f},
        {0.73f, 0.62f, 0.49f},
        {0.11f, 0.18f, 0.37f},
        {0.90f, 0.72f, 0.51f},
        {1.00f, 0.85f, 0.59f},
        110.0f, 610.0f,
        0.99f, 0.87f, 0.18f
    }
};

inline constexpr const TimeOfDayPalette& GetTimeOfDayPalette(int preset)
{
    const int idx = ((preset % 4) + 4) % 4;
    return kTimeOfDayPalettes[idx];
}

// Helper to estimate GPU texture VRAM bytes including mipmap chain (+33%)
inline constexpr float EstimateRgbaMipBytesMB(int w, int h)
{
    return (static_cast<float>(w) * static_cast<float>(h) * 4.0f * 1.333333f) / (1024.0f * 1024.0f);
}

} // namespace ElBahdja::Android::GfxConfig
