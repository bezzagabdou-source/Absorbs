#pragma once

namespace ElBahdja::Android::Shaders
{

// ============================================================================
// 1. SHADOW MAP PASS (v11.0 Fast-Z Hardware Depth-Only + 14-Bone LBS + Wheel!)
// ============================================================================
inline constexpr const char* kShadowVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aUV;
layout(location = 4) in vec4 aJoints;
layout(location = 5) in vec4 aWeights;
uniform mat4 uLightMVP;
uniform mat4 uLocalNorm;
uniform mat4 uBones[14];
uniform vec4 uRigA; // heightM, gaitOrSpin, moveOrSteer, mode (0=rigid, 1=LBS14, 3=wheelRig, -1=wind)
uniform vec4 uRigB; // wheelRig: (frontZ, rearZ, wheelY, trackHalfX); wind: (.z=time)
uniform vec4 uRigC;

vec3 rotX(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x, v.y*c - v.z*s, v.y*s + v.z*c); }
vec3 rotY(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x*c + v.z*s, v.y, -v.x*s + v.z*c); }

void main() {
    vec3 lp = aPos;
    float mode = uRigA.w;
    if (mode > 0.5 && mode < 2.5) {
        vec4 np = uLocalNorm * vec4(aPos, 1.0);
        int j0 = clamp(int(aJoints.x + 0.5), 0, 13);
        int j1 = clamp(int(aJoints.y + 0.5), 0, 13);
        int j2 = clamp(int(aJoints.z + 0.5), 0, 13);
        int j3 = clamp(int(aJoints.w + 0.5), 0, 13);
        float wSum = aWeights.x + aWeights.y + aWeights.z + aWeights.w;
        vec4 w = (wSum > 0.001) ? (aWeights / wSum) : vec4(1.0, 0.0, 0.0, 0.0);
        lp = (uBones[j0] * np).xyz * w.x
           + (uBones[j1] * np).xyz * w.y
           + (uBones[j2] * np).xyz * w.z
           + (uBones[j3] * np).xyz * w.w;
    } else if (mode > 2.5 && mode < 3.5) {
        vec3 np = (uLocalNorm * vec4(aPos, 1.0)).xyz;
        int wid = int(aJoints.x + 0.5);
        if (wid >= 1 && wid <= 4 && aWeights.x > 0.01) {
            bool isFront = (wid == 1 || wid == 2);
            float sx = (wid == 1 || wid == 3) ? -uRigB.w : uRigB.w;
            if (uRigB.w < 0.05) sx = 0.0;
            vec3 ctr = vec3(sx, uRigB.z, isFront ? uRigB.x : uRigB.y);
            vec3 rel = rotX(np - ctr, uRigA.y);
            if (isFront) rel = rotY(rel, uRigA.z);
            np = mix(np, ctr + rel, aWeights.x);
        }
        lp = np;
    } else if (mode < -1.5) {
        // v9.0.0: Live GPU waving 3D Algerian flag cloth (also casts a live waving shadow!)
        float u = clamp(aUV.x, 0.0, 1.0);
        float v = aUV.y;
        float t = uRigB.z * 3.35 + uRigA.y;
        float amp = u * (0.42 + 0.58 * u);
        float w1 = sin(u * 6.8 - t + v * 1.15) * 0.24;
        float w2 = sin(u * 13.5 - t * 1.62 - v * 2.4) * 0.085;
        float w3 = cos(u * 21.0 - t * 2.35 + v * 4.2) * 0.028;
        lp.z += (w1 + w2 + w3) * amp;
        lp.y -= u * u * 0.14 + sin(u * 5.2 - t * 0.85) * 0.042 * u;
    } else if (mode < -0.5) {
        float hF = clamp(aPos.y * 0.18, 0.0, 1.5);
        lp.x += sin(uRigB.z * 1.45 + uRigA.y + aPos.y * 0.7) * 0.065 * hF * hF;
    }
    gl_Position = uLightMVP * vec4(lp, 1.0);
}
)";

inline constexpr const char* kShadowFrag = R"(#version 300 es
precision mediump float;
void main() {
    // Hardware depth-only Fast-Z pass: GPU writes depth buffer at up to 2x rate with zero color bandwidth!
}
)";

// ============================================================================
// 2. MAIN AAA ALGIERS PBR + 14-BONE NORMALIZED GPU LBS + WHEEL SPIN/STEER RIG
//    + EXACT LAMA LACOSTE TRACKSUIT + 5-TAP VOGEL PCF + DZAIR ACES FILMIC
// ============================================================================
inline constexpr const char* kPbrVert = R"(#version 300 es
precision highp float;

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;
layout(location = 4) in vec4 aJoints;
layout(location = 5) in vec4 aWeights;

uniform mat4 uModel;
uniform mat4 uLocalNorm;
uniform mat4 uViewProj;
uniform mat4 uLightVP;
uniform mat4 uLightVP1;
uniform mat4 uBones[14];
uniform vec2 uUVScale;
uniform vec4 uRigA; // heightM, gaitOrSpin, moveOrSteer, mode (0=rigid, 1=LBS14, 3=wheelRig, -1=wind)
uniform vec4 uRigB; // wheelRig: (frontZ, rearZ, wheelY, trackHalfX); wind: (.z=time)
uniform vec4 uRigC; // reserved

out vec3 vWorldPos;
out vec3 vLocalPos;
out vec3 vRestPos;
out vec3 vWorldNormal;
out vec2 vUV;
out vec4 vColor;
out vec4 vLightSpace;
out vec4 vLightSpace1;

vec3 rotX(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x, v.y*c - v.z*s, v.y*s + v.z*c); }
vec3 rotY(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x*c + v.z*s, v.y, -v.x*s + v.z*c); }

void applyHumanRig(inout vec3 p, inout vec3 n) {
    int j0 = clamp(int(aJoints.x + 0.5), 0, 13);
    int j1 = clamp(int(aJoints.y + 0.5), 0, 13);
    int j2 = clamp(int(aJoints.z + 0.5), 0, 13);
    int j3 = clamp(int(aJoints.w + 0.5), 0, 13);
    float wSum = aWeights.x + aWeights.y + aWeights.z + aWeights.w;
    vec4 w = (wSum > 0.001) ? (aWeights / wSum) : vec4(1.0, 0.0, 0.0, 0.0);
    mat4 skinM = uBones[j0] * w.x + uBones[j1] * w.y + uBones[j2] * w.z + uBones[j3] * w.w;
    p = (skinM * vec4(p, 1.0)).xyz;
    n = normalize(mat3(skinM) * n);
}

void main() {
    vec3 lp = aPos;
    vec3 ln = aNormal;
    vec3 rp = aPos;
    float mode = uRigA.w;
    if (mode > 0.5 && mode < 2.5) {
        lp = (uLocalNorm * vec4(aPos, 1.0)).xyz;
        ln = normalize(mat3(uLocalNorm) * aNormal);
        rp = lp / max(uRigA.x, 0.5); // Normalized rest pose for seam-locked Lacoste tracksuit!
        applyHumanRig(lp, ln);
    } else if (mode > 2.5 && mode < 3.5) {
        // v7.0.0: True physical GPU wheel spin & front wheel steering on ALL CC0 GLB cars & TMAX!
        vec3 np = (uLocalNorm * vec4(aPos, 1.0)).xyz;
        vec3 nn = normalize(mat3(uLocalNorm) * aNormal);
        int wid = int(aJoints.x + 0.5);
        if (wid >= 1 && wid <= 4 && aWeights.x > 0.01) {
            bool isFront = (wid == 1 || wid == 2);
            float sx = (wid == 1 || wid == 3) ? -uRigB.w : uRigB.w;
            if (uRigB.w < 0.05) sx = 0.0; // Motorcycle/TMAX inline wheels!
            vec3 ctr = vec3(sx, uRigB.z, isFront ? uRigB.x : uRigB.y);
            vec3 rel = rotX(np - ctr, uRigA.y);
            vec3 rn  = rotX(nn, uRigA.y);
            if (isFront) {
                rel = rotY(rel, uRigA.z);
                rn  = rotY(rn, uRigA.z);
            }
            np = mix(np, ctr + rel, aWeights.x);
            nn = normalize(mix(nn, rn, aWeights.x));
        }
        lp = np;
        ln = nn;
        rp = np;
    } else if (mode < -1.5) {
        // v9.0.0: Hyper-realistic multi-octave GPU waving Algerian flag cloth + analytic fold normals!
        // Flag mesh lies in XY plane: hoist fixed along x=0 (aUV.x=0), fly toward +X (aUV.x=1).
        float u = clamp(aUV.x, 0.0, 1.0);
        float v = aUV.y;
        float t = uRigB.z * 3.35 + uRigA.y;
        float gust = 0.84 + 0.28 * sin(uRigB.z * 0.62 + uRigA.y * 1.9);
        float amp = u * (0.42 + 0.58 * u) * gust;
        float p1 = u * 6.8 - t + v * 1.15;
        float p2 = u * 13.5 - t * 1.62 - v * 2.40;
        float p3 = u * 21.0 - t * 2.35 + v * 4.20;
        float dispZ = (sin(p1) * 0.24 + sin(p2) * 0.085 + cos(p3) * 0.028) * amp;
        float dAmpDu = (0.42 + 1.16 * u) * gust;
        float waveRaw = sin(p1) * 0.24 + sin(p2) * 0.085 + cos(p3) * 0.028;
        float dzDu = dAmpDu * waveRaw + amp * (cos(p1) * 1.632 + cos(p2) * 1.147 - sin(p3) * 0.588);
        float dzDv = amp * (cos(p1) * 0.276 - cos(p2) * 0.204 - sin(p3) * 0.118);
        lp.z += dispZ;
        // Subtle lateral foreshortening + realistic gravity drape along outer fly edge
        lp.x -= (dispZ * dispZ) * 0.26;
        lp.y -= u * u * (0.14 / max(gust, 0.6)) + sin(u * 5.2 - t * 0.85) * 0.042 * u;
        ln = normalize(vec3(-dzDu * 0.72, -dzDv * 0.55, (ln.z >= 0.0 ? 1.0 : -1.0)));
    } else if (mode < -0.5) {
        // Gentle Mediterranean breeze wind sway on street trees & palm fronds!
        float hF = clamp(aPos.y * 0.18, 0.0, 1.5);
        float sw = sin(uRigB.z * 1.45 + uRigA.y + aPos.y * 0.65) * 0.065 * hF * hF;
        lp.x += sw;
        lp.z += cos(uRigB.z * 1.12 + uRigA.y * 1.7 + aPos.x * 0.5) * 0.038 * hF * hF;
    }
    vec4 wp = uModel * vec4(lp, 1.0);
    vWorldPos = wp.xyz;
    vLocalPos = lp;
    vRestPos  = rp;
    mat3 nmat = mat3(uModel);
    vWorldNormal = normalize(nmat * ln);
    vUV = aUV * uUVScale;
    vColor = aColor;
    vLightSpace  = uLightVP  * vec4(wp.xyz + vWorldNormal * 0.06, 1.0);
    vLightSpace1 = uLightVP1 * vec4(wp.xyz + vWorldNormal * 0.24, 1.0);
    gl_Position = uViewProj * wp;
}
)";

inline constexpr const char* kPbrFrag = R"(#version 300 es
precision highp float;
precision highp sampler2DShadow;
precision mediump samplerCube;

in vec3 vWorldPos;
in vec3 vLocalPos;
in vec3 vRestPos;
in vec3 vWorldNormal;
in vec2 vUV;
in vec4 vColor;
in vec4 vLightSpace;
in vec4 vLightSpace1;

uniform vec4 uBaseColor;     // linear RGB + alpha
uniform vec3 uEmissive;      // linear HDR RGB
uniform float uMetallic;
uniform float uRoughness;
uniform float uClearcoat;    // 0..1 car enamel shine
uniform float uHasTex;       // 0 or 1
uniform float uTriplanar;    // 0 = mesh UV, >0 = world-space triplanar tile frequency (1/meters)
uniform float uMatKind;      // 0=std, 1=trav, 2=plaster, 3=asph, 4=glass, 5=car, 6=foliage, 7=sign, 8=human, 9=cloth, 11=LamaLacoste
uniform float uBumpStrength; // derivative relief strength
uniform float uUseShadow;    // 0 or 1
uniform float uShadowTexel;  // 1.0 / shadowCascadeSize
uniform float uHasCascade1;  // 0 = single cascade, 1 = 2-cascade horizontal atlas (near|far)
uniform float uNightFactor;  // 0=day, 1=night
uniform float uTime;
uniform vec4 uScreenParams;  // (1/viewW, 1/viewH, polishOn, shaftsOn)

uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uBounceColor;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uExposure;
uniform float uVibrance;
uniform float uRain;       // 0..1: shared wet-weather response for roads, terrain, and coast

// Dynamic point lights: (xyz = worldPos, w = radius)
uniform vec4 uPointLight0PosR;
uniform vec3 uPointLight0Col;
uniform vec4 uPointLight1PosR;
uniform vec3 uPointLight1Col;
uniform vec4 uPointLight2PosR;
uniform vec3 uPointLight2Col;

uniform sampler2D uAlbedoTex;
uniform highp sampler2DShadow uShadowMap;
uniform sampler2D uLacosteTex;
uniform mediump samplerCube uEnvMap;

out vec4 fragColor;

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

// v16.0.0: Tight 2048 HD Hardware 2x2 bilinear PCF x 4-tap rotated Vogel disk = 16 effective shadow samples!
float sampleCsmTile(vec3 proj, float ndl, float uOff, float uScale, float biasMul, float radMul, mat2 rot) {
    float slope = sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.25);
    float bias = clamp((0.00042 + 0.00088 * slope) * biasMul, 0.00032, 0.0042);
    float refZ = clamp(proj.z - bias, 0.0, 0.9999);
    vec2 r = vec2(uShadowTexel * uScale, uShadowTexel) * radMul;
    float uMin = uOff + uShadowTexel * uScale * 1.5;
    float uMax = uOff + uScale - uShadowTexel * uScale * 1.5;
    float vMin = uShadowTexel * 1.5;
    float vMax = 1.0 - uShadowTexel * 1.5;
    vec2 baseUv = vec2(uOff + proj.x * uScale, proj.y);
    vec2 o0 = rot * vec2( 0.86,  0.34) * r;
    vec2 o1 = rot * vec2(-0.36,  0.88) * r;
    vec2 o2 = rot * vec2(-0.84, -0.44) * r;
    vec2 o3 = rot * vec2( 0.44, -0.82) * r;
    float s = texture(uShadowMap, vec3(clamp(baseUv + o0, vec2(uMin, vMin), vec2(uMax, vMax)), refZ));
    s += texture(uShadowMap, vec3(clamp(baseUv + o1, vec2(uMin, vMin), vec2(uMax, vMax)), refZ));
    s += texture(uShadowMap, vec3(clamp(baseUv + o2, vec2(uMin, vMin), vec2(uMax, vMax)), refZ));
    s += texture(uShadowMap, vec3(clamp(baseUv + o3, vec2(uMin, vMin), vec2(uMax, vMax)), refZ));
    return s * 0.25;
}

float calcShadow(vec4 ls0, vec4 ls1, float ndl) {
    if (uUseShadow < 0.5) return 1.0;
    float ang = hash12(gl_FragCoord.xy) * 6.2831853;
    float cs = cos(ang), sn = sin(ang);
    mat2 rot = mat2(cs, -sn, sn, cs);

    float c0Scale = (uHasCascade1 > 0.5) ? 0.5 : 1.0;
    vec3 p0 = (ls0.xyz / ls0.w) * 0.5 + 0.5;
    bool in0 = (p0.x > 0.01 && p0.x < 0.99 && p0.y > 0.01 && p0.y < 0.99 && p0.z > 0.0 && p0.z < 0.996);
    float w0 = 0.0;
    float s0 = 1.0;
    if (in0) {
        float e0 = min(min(p0.x, 1.0 - p0.x), min(p0.y, 1.0 - p0.y));
        w0 = smoothstep(0.01, 0.14, e0);
        s0 = sampleCsmTile(p0, ndl, 0.0, c0Scale, 1.0, 1.25, rot);
        if (w0 >= 0.999) return s0;
    }
    if (uHasCascade1 > 0.5) {
        vec3 p1 = (ls1.xyz / ls1.w) * 0.5 + 0.5;
        bool in1 = (p1.x > 0.015 && p1.x < 0.985 && p1.y > 0.015 && p1.y < 0.985 && p1.z > 0.0 && p1.z < 0.996);
        float s1 = 1.0;
        if (in1) {
            float e1 = min(min(p1.x, 1.0 - p1.x), min(p1.y, 1.0 - p1.y));
            float fade1 = smoothstep(0.015, 0.14, e1);
            s1 = mix(1.0, sampleCsmTile(p1, ndl, 0.5, 0.5, 1.65, 1.45, rot), fade1);
        }
        return mix(s1, s0, w0);
    }
    return mix(1.0, s0, w0);
}

// Seamless world-space triplanar texture sample (zero stretched UVs on curved lofts & buildings!)
vec4 sampleTriplanar(vec3 wp, vec3 wn, float freq) {
    vec3 w = pow(abs(wn), vec3(4.0));
    w /= max(w.x + w.y + w.z, 1e-4);
    vec4 sx = texture(uAlbedoTex, wp.zy * freq);
    vec4 sy = texture(uAlbedoTex, wp.xz * freq);
    vec4 sz = texture(uAlbedoTex, wp.xy * freq);
    return sx * w.x + sy * w.y + sz * w.z;
}

// ============================================================================
// Open-Source AAA PBR Helpers (adapted from verified GitHub repositories):
//  1) KhronosGroup/ToneMapping (Apache-2.0): PBRNeutralToneMapping — prevents
//     washed-out over-bright highlights, preserves true emerald/red/stone hues!
//  2) google/filament (Apache-2.0) / Tokuyoshi & Kaplanyan (I3D 2019):
//     specularAntiAliasing() — widens microfacet roughness from dFdx/dFdy(N)
//     to COMPLETELY ELIMINATE shimmering pixel sparkles ("fireflies")!
//  3) google/filament (Apache-2.0): Lagrange-identity D_GGX & SpecularAO_Lagarde!
// ============================================================================
vec3 PBRNeutralToneMapping(vec3 color) {
    const float startCompression = 0.80 - 0.04;
    const float desaturation = 0.15;
    float x = min(color.r, min(color.g, color.b));
    float offset = (x < 0.08) ? (x - 6.25 * x * x) : 0.04;
    color -= offset;
    float peak = max(color.r, max(color.g, color.b));
    if (peak < startCompression) return max(color, vec3(0.0));
    const float d = 1.0 - startCompression;
    float newPeak = 1.0 - (d * d) / (peak + d - startCompression);
    color *= newPeak / max(peak, 1e-5);
    float g = 1.0 - 1.0 / (desaturation * (peak - newPeak) + 1.0);
    return mix(color, newPeak * vec3(1.0), g);
}

// Tokuyoshi-Kaplanyan / Google Filament Geometric Specular Anti-Aliasing
float filamentSpecularAA(vec3 worldN, float perceptualRoughness) {
    const float sigma2 = 0.22;  // kernel variance (kills thin edge & curved hood shimmer!)
    const float kappa  = 0.18;  // roughness clamp threshold
    vec3 du = dFdx(worldN);
    vec3 dv = dFdy(worldN);
    float variance = sigma2 * (dot(du, du) + dot(dv, dv));
    float roughness = clamp(perceptualRoughness * perceptualRoughness, 0.015, 1.0);
    float kernelRoughness2 = min(2.0 * variance, kappa);
    float filteredRoughness2 = clamp(roughness * roughness + kernelRoughness2, 0.002, 1.0);
    return sqrt(sqrt(filteredRoughness2));
}

// Google Filament Lagrange-identity GGX NDF (immune to fp cancellation fireflies!)
float filamentD_GGX(float rough, float ndh, vec3 N, vec3 H) {
    float a = rough * rough;
    vec3 NxH = cross(N, H);
    float oneMinusNoHSquared = dot(NxH, NxH);
    float k = ndh * a;
    float d = a / max(oneMinusNoHSquared + k * k, 1e-4);
    return min(d * d * (1.0 / 3.14159265), 64.0);
}

// Google Filament / Lagarde Specular Ambient Occlusion (stops glowing crevices!)
float filamentSpecularAO(float ndv, float ao, float rough) {
    return clamp(pow(ndv + ao, exp2(-16.0 * rough - 1.0)) - 1.0 + ao, 0.0, 1.0);
}

// Photographic Filmic Grade: Khronos PBR Neutral + soft ACES shoulder (ZERO harsh blowouts or plastic shine!)
vec3 filmicGrade(vec3 hdr, float exposure, float vibrance) {
    vec3 x = max(hdr * exposure * 0.94, vec3(0.0));
    vec3 neu = PBRNeutralToneMapping(x);
    vec3 aces = clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
    vec3 mapped = clamp(mix(neu, aces, 0.24), 0.0, 0.985);

    // Natural Mediterranean color vibrance (protects saturated greens/reds/blues from clipping!)
    float luma = dot(mapped, vec3(0.2126, 0.7152, 0.0722));
    float maxC = max(mapped.r, max(mapped.g, mapped.b));
    float minC = min(mapped.r, min(mapped.g, mapped.b));
    float sat = maxC - minC;
    float boost = mix(vibrance, 1.0 + (vibrance - 1.0) * 0.42, clamp(sat * 1.35, 0.0, 1.0));
    mapped = clamp(mix(vec3(luma), mapped, boost), 0.0, 0.985);

    // Accurate sRGB encoding + ultra-gentle photographic shoulder (NO harsh artificial contrast crunch!)
    mapped = pow(max(mapped, vec3(0.0)), vec3(1.0 / 2.2));
    mapped = clamp(mapped * mapped * (3.0 - 2.0 * mapped) * 0.07 + mapped * 0.93, 0.0, 0.98);
    return mapped;
}

void main() {
    // v13.0.0: True soft feathered radial ellipse underbody contact AO shadow (ZERO sharp rectangular square!)
    if (uMatKind > 12.5) {
        vec2 ell = (vUV - vec2(0.5)) * 2.0;
        float r2 = dot(ell, ell);
        float soft = smoothstep(1.0, 0.08, r2);
        float aOut = uBaseColor.a * soft * soft;
        if (aOut < 0.008) discard;
        fragColor = vec4(0.012, 0.015, 0.024, aOut);
        return;
    }

    vec3 geomN = normalize(gl_FrontFacing ? vWorldNormal : -vWorldNormal);

    vec4 tex = vec4(1.0);
    if (uHasTex > 0.5) {
        tex = (uTriplanar > 0.001)
            ? sampleTriplanar(vWorldPos, geomN, uTriplanar)
            : texture(uAlbedoTex, vUV);
    }
    // sRGB -> linear
    vec3 texLin = pow(max(tex.rgb, vec3(0.0)), vec3(2.2));
    vec3 albedo = uBaseColor.rgb * vColor.rgb * texLin;
    bool isVehicleMat = (uMatKind > 4.5 && uMatKind < 5.5);
    // v17.0.0: STRICTLY FORBID transparent car colors! Blend any low-alpha atlas pixel onto solid dark tinted glass & force alpha=1.0!
    if (isVehicleMat) {
        vec3 darkGlassLin = vec3(0.014, 0.022, 0.036);
        albedo = mix(darkGlassLin, albedo, clamp(tex.a, 0.0, 1.0));
    }
    float alpha = isVehicleMat ? 1.0 : (uBaseColor.a * vColor.a * tex.a);
    if (!isVehicleMat && alpha < 0.02) discard;

    // Subtle procedural world-space variation breaks up uniformity on EVERY surface
    float macroN = sin(vWorldPos.x * 0.11 + cos(vWorldPos.z * 0.09)) *
                   cos(vWorldPos.y * 0.14 - sin(vWorldPos.x * 0.07));
    float microH = dot(tex.rgb, vec3(0.299, 0.587, 0.114));

    float rough = clamp(uRoughness, 0.05, 1.0);
    float metal = uMetallic;
    float coatScale = 1.0; // v21.0.0 FORZA-GRADE: paint finish scales the clearcoat layer
    float rainWetRoad = 0.0;
    vec3 emissive = uEmissive;

    // Material-class micro-detail & clean photoreal Algiers surfaces (v18.0.0: zero grainy high-freq noise!)
    if (uMatKind > 0.5 && uMatKind < 1.5) {
        // 1: Maqam Echahid Architectural Reinforced Concrete — crisp subtle panel seams (no grit sparkle!)
        float hJoint = smoothstep(0.05, 0.0, abs(fract(vWorldPos.y * 0.28) - 0.5) * 2.0);
        float vJoint = smoothstep(0.035, 0.0, abs(fract((vWorldPos.x + vWorldPos.z) * 0.16) - 0.5) * 2.0);
        float seamAO = max(hJoint * 0.16, vJoint * 0.08);
        albedo *= (0.95 + 0.05 * macroN) * (1.0 - seamAO);
        rough = clamp(rough + (1.0 - microH) * 0.12, 0.64, 0.96);
    } else if (uMatKind > 1.5 && uMatKind < 2.5) {
        // 2: Algiers Architectural Limestone / Plaster — clean realistic sidewalk-base AO + warm Haussmann tone
        float baseAO = smoothstep(0.0, 2.6, max(vLocalPos.y, 0.0));
        float upperLift = 0.97 + 0.04 * smoothstep(3.0, 14.0, max(vLocalPos.y, 0.0));
        albedo *= (0.82 + 0.18 * baseAO) * upperLift * (0.95 + 0.05 * macroN);
        rough = clamp(rough + (0.5 - microH) * 0.12, 0.66, 0.96);
    } else if (uMatKind > 2.5 && uMatKind < 3.5) {
        // 3: Realistic Weathered Algiers Asphalt (matte-satin, ZERO sparkling wet-mirror fireflies!)
        float tireTrack = 0.91 + 0.09 * cos(vUV.x * 6.28318);
        float dampPatch = smoothstep(0.32, 0.84,
            sin(vWorldPos.x * 0.075 + sin(vWorldPos.z * 0.055) * 1.2) *
            cos(vWorldPos.z * 0.068 - cos(vWorldPos.x * 0.048) * 1.1) * 0.5 + 0.5);
        albedo *= mix(vec3(0.96, 0.94, 0.91), vec3(0.82, 0.81, 0.80), dampPatch * 0.32) * tireTrack * (0.96 + 0.04 * macroN);
        float puddleField = sin(vWorldPos.x * 0.11 + sin(vWorldPos.z * 0.07) * 1.4)
                          * cos(vWorldPos.z * 0.095 - sin(vWorldPos.x * 0.06) * 1.2);
        rainWetRoad = clamp(uRain, 0.0, 1.0) * smoothstep(0.48, 0.82, puddleField);
        // Rain darkens low spots and lowers roughness; keep dry asphalt's existing matte-satin response.
        albedo *= mix(1.0, 0.73, rainWetRoad * 0.42);
        rough = clamp(mix(0.86, 0.52, dampPatch * 0.50), 0.48, 0.94);
        rough = mix(rough, 0.20, rainWetRoad * 0.82);
    } else if (uMatKind > 3.5 && uMatKind < 4.5) {
        // 4: Architectural Glass Windows — authentic Algiers apartment night lighting (warm 2700K, cool TV blue, soft curtain!)
        vec2 winCell = floor(vWorldPos.xz * 0.36 + vec2(0.0, vWorldPos.y * 0.29));
        float litSeed = hash12(winCell + floor(vWorldPos.y * 0.31));
        float tempSeed = hash12(winCell * 2.37 + 1.7);
        float litMask = step(0.46, litSeed) * smoothstep(0.08, 0.82, uNightFactor);
        vec3 warmLamp = vec3(1.12, 0.74, 0.32);
        vec3 softAmber = vec3(0.98, 0.86, 0.66);
        vec3 tvBlue = vec3(0.54, 0.76, 1.18); // Realistic cool LED/TV room like real Algiers apartments!
        vec3 roomCol = (tempSeed < 0.24) ? tvBlue : mix(warmLamp, softAmber, tempSeed);
        emissive += roomCol * litMask * (0.58 + 0.46 * litSeed);
        rough = 0.14;
        metal = 0.20;
    } else if (uMatKind > 4.5 && uMatKind < 5.5) {
        // 5.x: v21.0.0 FORZA-GRADE Paint Finish Classes — fractional band selects finish
        //   5.0 Metallic (liquid-metal basecoat), 5.1 Pearlescent (mica hue flip),
        //   5.2 Candy tri-coat (deep candied saturation), 5.3 Matte (satin-dead), 5.4 Frozen Pearl (ceramic satin)
        float paintFinish = clamp(floor((uMatKind - 5.0) * 10.0 + 0.5), 0.0, 4.0);
        float dustH = 1.0 - smoothstep(0.05, 0.34, max(vLocalPos.y, 0.0));
        albedo = mix(albedo, vec3(0.20, 0.18, 0.16), dustH * 0.07);
        float ndvF = max(dot(geomN, normalize(uCamPos - vWorldPos)), 0.0);
        if (paintFinish < 0.5) {
            // Metallic — deep liquid-metal basecoat under a thick high-gloss clear
            metal = clamp(max(metal, 0.62), 0.55, 0.78);
            rough = clamp(rough * 0.82, 0.14, 0.50);
            rough *= (0.90 + 0.20 * microH);           // orange-peel depth variation under clear
        } else if (paintFinish < 1.5) {
            // Pearlescent — pearlescent mica flips hue cyan->magenta with viewing angle
            metal = clamp(max(metal, 0.30), 0.22, 0.45);
            rough = clamp(rough * 0.70, 0.16, 0.45);
            float hue = pow(1.0 - ndvF, 1.7);
            vec3 irid = 0.5 + 0.5 * cos(6.28318 * (vec3(0.0, 0.33, 0.67) + hue * 1.28 + 0.12));
            albedo = mix(albedo, albedo * (0.72 + 0.55 * irid) + irid * 0.055, 0.62);
        } else if (paintFinish < 2.5) {
            // Candy tri-coat — deep candied saturation + heavy clear film
            metal = clamp(max(metal, 0.34), 0.25, 0.50);
            rough = clamp(rough * 0.62, 0.12, 0.40);
            float lum = dot(albedo, vec3(0.3333));
            albedo = clamp(vec3(lum) + (albedo - vec3(lum)) * 1.42, 0.0, 1.0) * 0.82;
            coatScale = 1.35;
        } else if (paintFinish < 3.5) {
            // Matte / satin-matte — dead-flat enamel, ZERO gloss (show cars)
            metal = clamp(metal, 0.0, 0.12);
            rough = clamp(rough * 2.50 + 0.18, 0.48, 0.68);
            coatScale = 0.0;
        } else {
            // Frozen — satin ceramic look with a whisper of pearl
            metal = clamp(max(metal, 0.22), 0.15, 0.34);
            rough = clamp(rough * 1.55 + 0.08, 0.36, 0.55);
            coatScale = 0.35;
            float hue = pow(1.0 - ndvF, 2.1);
            vec3 irid = 0.5 + 0.5 * cos(6.28318 * (vec3(0.15, 0.48, 0.81) + hue * 0.90));
            albedo = mix(albedo, albedo * (0.82 + 0.30 * irid), 0.50);
        }
        rough = clamp(mix(rough, 0.62, dustH * 0.18), 0.10, 0.72);
        metal = clamp(metal, 0.0, 0.78);
    } else if (uMatKind > 6.5 && uMatKind < 7.5) {
        // 7: Crisp Printed Algerian Billboards, Road Signs, MCA 1921 Murals, Mosque Calligraphy & TFT Dash!
        emissive += albedo * mix(0.04, 0.46, uNightFactor);
        rough = 0.56;
    } else if (uMatKind > 7.5 && uMatKind < 8.5) {
        // 8: v18.0.0 Clean Natural Human Face & Skin (smooth organic subsurface shading — ZERO pixelated dot noise!)
        float skinM = clamp((albedo.r - albedo.b) * 2.6, 0.0, 1.0);
        rough = clamp(mix(max(rough, 0.58), 0.48, skinM * 0.55), 0.44, 0.80);
        metal = min(metal, 0.01);
    } else if (uMatKind > 10.5 && uMatKind < 11.5) {
        // 11.xx: v10.0.0 UPGRADED LAMA LACOSTE TRACKSUIT ON 14-BONE SKELETAL RIG!
        //   Preserves real ~20k-tri GLB head, fade haircut, ears, neck & hands 100% untouched (zero tint bleed!).
        //   Fractional part selects live colorway preset (0..5 via HUD/Settings button):
        //     0 = Iconic Royal Cobalt / White / Black (matches lobby & story film!)
        //     1 = Algeria Emerald Green, 2 = Pearl White, 3 = Midnight Black, 4 = Royal Burgundy, 5 = Med Sky.
        float pIdx = clamp(floor((uMatKind - 11.0) * 12.5 + 0.5), 0.0, 5.0);
        float nx = vRestPos.x;
        float ny = vRestPos.y;
        float nz = vRestPos.z;
        // Micro cotton-pique Lacoste waffle knit texture + real GLB clothing crease shading
        float knit = 0.945 + 0.055 * sin(nx * 520.0) * cos(ny * 520.0);
        float foldShade = mix(0.82, 1.12, clamp(microH, 0.14, 0.96));
        vec3 cWhite = vec3(0.79, 0.80, 0.81) * knit * foldShade;
        vec3 cBlack = vec3(0.014, 0.016, 0.022) * knit * foldShade;
        vec3 cLime  = vec3(0.30, 0.58, 0.06) * knit;
        vec3 cGold  = vec3(0.68, 0.50, 0.10) * knit;
        vec3 cAccent = vec3(0.008, 0.098, 0.48); // Preset 0: Iconic Royal Cobalt (#0B4FA8)
        if (pIdx > 0.5 && pIdx < 1.5)      cAccent = vec3(0.006, 0.185, 0.068); // 1: Algeria Emerald Lacoste
        else if (pIdx > 1.5 && pIdx < 2.5) cAccent = vec3(0.62, 0.64, 0.66);    // 2: Pearl White / Silver
        else if (pIdx > 2.5 && pIdx < 3.5) cAccent = vec3(0.032, 0.036, 0.045); // 3: Midnight Obsidian
        else if (pIdx > 3.5 && pIdx < 4.5) cAccent = vec3(0.24, 0.018, 0.042);  // 4: Royal Burgundy
        else if (pIdx > 4.5)               cAccent = vec3(0.024, 0.24, 0.48);   // 5: Mediterranean Sky
        vec3 cBlue = cAccent * knit * foldShade;

        bool isLowHand = (ny > 0.432 && ny < 0.548 && abs(nx) > 0.145);

        if (ny > 0.818) {
            // Head, face, fade haircut & neck — 100% authentic photorealistic human GLB skin!
            rough = clamp(max(rough, 0.48), 0.45, 0.72);
            metal = 0.0;
        } else if (ny < 0.068) {
            // Crisp athletic TN-style trainers (white sculpted midsole + dark mesh upper + colorway heel tab)
            if (ny < 0.024)      albedo = vec3(0.72, 0.72, 0.71);
            else if (nz > 0.04 && ny < 0.050) albedo = cAccent * 1.15;
            else                 albedo = vec3(0.025, 0.028, 0.036);
            rough = 0.58; metal = 0.02;
        } else if (ny >= 0.068 && ny < 0.495 && abs(nx) < 0.26 && !isLowHand) {
            // Full-wrap jet-black Lacoste track pants (covers wide stances seamlessly — ZERO old pants bleed!)
            vec3 pants = cBlack;
            bool onOuterR = (nx > 0.066 && abs(nz) < 0.062);
            bool onOuterL = (nx < -0.066 && abs(nz) < 0.048);
            if (onOuterR) {
                if (ny > 0.315 && ny < 0.486)      pants = (ny < 0.346) ? ((pIdx > 3.5 && pIdx < 4.5) ? cGold : cLime) : cWhite;
                else if (ny <= 0.315 && ny > 0.078) pants = cBlue;
            } else if (onOuterL && abs(nz) < 0.024 && ny > 0.085 && ny < 0.482) {
                // Sleek twin outer side-piping on left track pant leg
                pants = (ny > 0.315) ? cWhite : cBlue;
            }
            // Subtle white thigh crocodile dot badge on right front hip
            if (nz < -0.015 && nx > 0.032 && nx < 0.062 && ny > 0.415 && ny < 0.436) {
                float cu = clamp(0.38 + (nx - 0.032) / 0.030 * 0.24, 0.0, 1.0);
                float cv = clamp(0.11 + (0.436 - ny) / 0.021 * 0.26, 0.0, 1.0);
                vec3 ct = pow(max(texture(uLacosteTex, vec2(cu, cv)).rgb, vec3(0.0)), vec3(2.2));
                if (ct.g > ct.r + 0.02 && ct.g < 0.42) pants = ct * 1.25;
            }
            // Elasticated ankle cuff rib
            if (ny < 0.088) pants *= 0.85;
            albedo = pants;
            rough = 0.78; metal = 0.0;
        } else if (ny >= 0.495 && ny <= 0.818) {
            bool isHand = (ny < 0.548 && abs(nx) > 0.128);
            bool isZipMetal = false;
            if (!isHand) {
                if (nx < -0.098) {
                    // LEFT SLEEVE: Crisp white cotton pique + sleek dark outer athletic stripe + dark ribbed cuff
                    if (ny < 0.568) albedo = vec3(0.022, 0.024, 0.030);
                    else if (abs(nz) < 0.018 && ny > 0.59 && ny < 0.78) albedo = cBlack;
                    else albedo = cWhite;
                } else if (nx > 0.098) {
                    // RIGHT SLEEVE: Jet-black Lacoste jacket sleeve + crisp white shoulder stripe & cuff rim
                    if (ny < 0.568 && ny > 0.558) albedo = cWhite * 0.85;
                    else if (ny > 0.755 && abs(nz) < 0.024) albedo = cWhite;
                    else albedo = cBlack;
                } else {
                    // TORSO: Back samples T_Lama_Lacoste_Back.jpg (embroidered green croc + LACOSTE + color block!)
                    if (nz > 0.008) {
                        float bu = clamp(0.50 + nx / 0.212, 0.02, 0.98);
                        float bv = clamp(1.0 - (ny - 0.500) / 0.312, 0.02, 0.98);
                        vec3 lac = pow(max(texture(uLacosteTex, vec2(bu, bv)).rgb, vec3(0.0)), vec3(2.2));
                        // Re-tint ONLY the royal cobalt lower block when player switches colorway presets (1..5)
                        if (pIdx > 0.5 && bv > 0.57 && lac.b > lac.r * 1.8 && lac.b > lac.g * 1.2) {
                            float lumaB = clamp(lac.b / 0.46, 0.45, 1.25);
                            lac = cAccent * lumaB;
                        }
                        if (ny > 0.790) lac = cWhite / max(foldShade, 0.1);
                        if (ny < 0.518) lac = mix(lac, cBlack / max(foldShade, 0.1), 0.78); // ribbed waist hem
                        albedo = lac * foldShade;
                    } else {
                        // FRONT JACKET: Crisp white upper yoke & stand-up collar + colorway body + zip + CHEST CROC!
                        vec3 front = (ny > 0.688) ? cWhite : cBlue;
                        // Thin horizontal contrast stitch piping between white yoke and lower body
                        if (abs(ny - 0.688) < 0.0045) front = cBlack * 1.4;
                        // Stand-up collar inner dark rim
                        if (ny > 0.802) front = cBlack;
                        // Ribbed elastic waist hem at bottom of jacket
                        if (ny < 0.518) front = mix(front, cBlack, 0.72);
                        // Diagonal zip hand-pocket trim on lower front panels
                        float pLine = abs((ny - 0.565) - (abs(nx) - 0.048) * 1.35);
                        if (abs(nx) > 0.046 && abs(nx) < 0.082 && pLine < 0.0032) front = mix(front, cWhite, 0.55);
                        // Real embroidered GREEN LACOSTE CROCODILE sampled onto left front chest!
                        if (nx > 0.022 && nx < 0.072 && ny > 0.712 && ny < 0.752) {
                            float cu = clamp(0.375 + (nx - 0.022) / 0.050 * 0.250, 0.0, 1.0);
                            float cv = clamp(0.115 + (0.752 - ny) / 0.040 * 0.265, 0.0, 1.0);
                            vec3 croc = pow(max(texture(uLacosteTex, vec2(cu, cv)).rgb, vec3(0.0)), vec3(2.2));
                            // Blend green crocodile embroidery crisply onto white cotton chest yoke
                            float isCroc = smoothstep(0.55, 0.28, (croc.r + croc.b) * 0.5);
                            front = mix(front, croc * foldShade * 1.15, isCroc);
                        }
                        // Central metallic silver Lacoste zipper + slider pull
                        if (abs(nx) < 0.0042) {
                            front = (ny > 0.772 && ny < 0.790) ? vec3(0.75, 0.77, 0.80) : vec3(0.55, 0.57, 0.60);
                            isZipMetal = true; metal = 0.78; rough = 0.24;
                        } else if (abs(nx) < 0.0075) {
                            front *= 0.26;
                        }
                        albedo = front;
                    }
                }
                if (!isZipMetal) { rough = 0.76; metal = 0.0; }
            } else {
                rough = 0.52; metal = 0.0;
            }
        } else {
            // v12.0.0: LAMA HEAD & FACE (ny > 0.818) — Realistic Algerian Black Moustache ('شارب جزائري')
            //          + light groomed stubble + defined eyebrows + warm Mediterranean skin micro-shading!
            // Locked tightly to normalized canonical rest-pose mesh coords (vRestPos, -Z = front of face),
            // so it moves rigidly with the head bone on ALL 4 hero GLB styles (60, 61, 62, 71) with ZERO floating!
            rough = 0.50; metal = 0.0;
            if (nz < -0.018 && abs(nx) < 0.068 && ny > 0.838 && ny < 0.968) {
                // Fine directional hair-strand micro-pattern (real dark hair texture, never a flat black sticker)
                float strand = 0.78 + 0.22 * sin(nx * 1450.0 + ny * 260.0 + sin(ny * 820.0) * 1.4);
                float pore   = 0.97 + 0.03 * sin(nx * 920.0) * cos(ny * 980.0);
                vec3  hairCol = vec3(0.014, 0.011, 0.009) * strand;

                // 1) Classic Tapered Algerian Moustache (arched gracefully under nose across upper lip)
                float archY = 0.892 - 0.145 * (nx * nx) * 32.0; // slight natural chevron curve downward at corners
                float mHalfH = mix(0.0072, 0.0038, clamp(abs(nx) / 0.029, 0.0, 1.0));
                float mDx = abs(nx) / 0.0295;
                float mDy = abs(ny - archY) / max(mHalfH, 0.001);
                // Tiny subtle philtrum notch at very top-center under septum for lifelike realism
                float notch = exp(-((nx * nx) / 0.000018 + pow(ny - (archY + mHalfH * 0.85), 2.0) / 0.000012)) * 0.42;
                float mMask = (1.0 - smoothstep(0.68, 1.06, sqrt(mDx * mDx * 0.92 + mDy * mDy)))
                            * smoothstep(-0.018, -0.040, nz)
                            * clamp(1.0 - notch, 0.0, 1.0);
                // Keep subtle tapered wing connectors hugging mouth corners
                float cornerL = exp(-(pow((abs(nx) - 0.0255) / 0.0055, 2.0) + pow((ny - 0.879) / 0.0095, 2.0)))
                              * smoothstep(-0.022, -0.042, nz) * 0.58;
                float stache = clamp(max(mMask * 0.94, cornerL), 0.0, 0.95);

                // 2) Groomed light Algerian shadow-beard / chin goatee contour (clean-lined barbershop fade!)
                float jawY = 0.862 + abs(nx) * 0.34;
                float chinDist = length(vec2(nx / 0.038, (ny - 0.864) / 0.018));
                float soulPatch = exp(-(pow(nx / 0.0085, 2.0) + pow((ny - 0.871) / 0.0048, 2.0))) * 0.52;
                float stubbleNoise = 0.65 + 0.35 * fract(sin(dot(floor(vec2(nx, ny) * 1900.0), vec2(12.9898, 78.233))) * 43758.5453);
                float beard = clamp((1.0 - smoothstep(0.55, 1.08, chinDist)) * smoothstep(jawY + 0.016, jawY - 0.004, ny) * 0.36
                                  + soulPatch, 0.0, 0.62) * smoothstep(-0.016, -0.034, nz) * stubbleNoise;
                // Exclude lip opening so lips remain natural!
                float lipHole = 1.0 - smoothstep(0.65, 1.0, length(vec2(nx / 0.019, (ny - 0.879) / 0.0046)));
                beard *= (1.0 - lipHole * 0.85);

                // 3) Crisp natural dark Algerian eyebrows framing the gaze
                float browX = abs(nx) - 0.0215;
                float browY = ny - (0.9315 - pow(browX * 14.0, 2.0) * 0.0032);
                float brow = (1.0 - smoothstep(0.62, 1.05, length(vec2(browX / 0.0145, browY / 0.0032))))
                           * smoothstep(-0.024, -0.045, nz) * 0.68 * strand;

                float totalHair = clamp(max(stache, max(beard, brow)), 0.0, 0.95);
                albedo = mix(albedo * pore, hairCol, totalHair);
                // Slightly glossy warm lip & skin pore response vs crisp silky moustache specular
                rough = mix(rough, 0.38, stache * 0.75 + brow * 0.4);
                rough = mix(rough, 0.34, lipHole * 0.55);
            }
        }
    } else if (uMatKind > 11.5) {
        // 12: v9.0.0 Embroidered Ripstop Algerian Flag Cloth (crisp fabric micro-grid weave!)
        float rip = 0.94 + 0.06 * sin(vUV.x * 240.0) * sin(vUV.y * 160.0);
        albedo *= rip;
        rough = 0.82;
        metal = 0.0;
    } else if (uMatKind > 8.5) {
        // 9: Real Woven Cotton Pique Cloth / Lacoste Tracksuit (crisp matte knit weave + zero sheen washout!)
        float knit = 0.96 + 0.04 * sin(vUV.x * 160.0) * cos(vUV.y * 160.0);
        albedo *= knit;
        rough = clamp(max(rough, 0.72), 0.68, 0.92);
        metal = 0.0;
    } else {
        // 0 & 6: Subtle non-flat micro-grain so ZERO surface ever looks like flat untextured plastic
        albedo *= (0.96 + 0.04 * macroN);
    }

    // Strictly warm-saturated anti-whiteout clamp on walls/columns/cars (NEVER blows out to flat white or neon!)
    if (uMatKind < 4.5) {
        albedo = min(albedo, vec3(0.56, 0.53, 0.48));
        // Subtle warm sandstone patina on overly bright/chalky surfaces
        float lumW = dot(albedo, vec3(0.3, 0.59, 0.11));
        albedo = mix(albedo, albedo * vec3(0.96, 0.92, 0.85), smoothstep(0.38, 0.56, lumW));
    } else if (uMatKind < 6.5) {
        // Cars & paint: rich deep enamel saturation, prevents white cars turning bright radioactive blue!
        albedo = min(albedo, vec3(0.64, 0.63, 0.61));
    }

    vec3 V = normalize(uCamPos - vWorldPos);
    float geomNdv = max(dot(geomN, V), 0.0);

    // Anti-shimmer smooth derivative bump mapping (tamed & rapidly faded with distance so walls stay clean & sharp!)
    vec3 N = geomN;
    if (uHasTex > 0.5 && uBumpStrength > 0.001 && uMatKind < 4.5) {
        vec3 dPdx = dFdx(vWorldPos);
        vec3 dPdy = dFdy(vWorldPos);
        float dHdx = dFdx(microH);
        float dHdy = dFdy(microH);
        vec3 r1 = cross(dPdy, geomN);
        vec3 r2 = cross(geomN, dPdx);
        float det = dot(dPdx, r1);
        float absDet = abs(det);
        if (absDet > 1e-5) {
            vec3 surfGrad = sign(det) * (dHdx * r1 + dHdy * r2);
            float gradLen = length(surfGrad);
            float maxGrad = absDet * 0.48;
            if (gradLen > maxGrad) surfGrad *= (maxGrad / max(gradLen, 1e-6));
            float distFade = (1.0 - smoothstep(14.0, 56.0, length(uCamPos - vWorldPos)))
                           * smoothstep(0.20, 0.56, geomNdv);
            N = normalize(absDet * geomN - uBumpStrength * 0.40 * distFade * surfGrad);
        }
    }

    // Apply Google Filament / Tokuyoshi-Kaplanyan Geometric Specular AA BEFORE BRDF (eliminates pixel sparkles!)
    float aaRough = filamentSpecularAA(N, rough);
    float aaCoatRough = filamentSpecularAA(geomN, 0.14);

    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);

    float ndl = max(dot(N, L), 0.0);
    float ndv = max(dot(N, V), 0.001);
    float ndh = max(dot(N, H), 0.0);
    float hdv = max(dot(H, V), 0.0);

    // Google Filament Lagrange-identity Cook-Torrance GGX specular BRDF (zero highlight cancellation fireflies!)
    float D = filamentD_GGX(aaRough, ndh, N, H);

    vec3 F0 = mix(vec3(0.04), albedo, metal);
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - hdv, 5.0);
    float k = (aaRough + 1.0) * (aaRough + 1.0) * 0.125;
    float G = (ndv / (ndv * (1.0 - k) + k)) * (ndl / (ndl * (1.0 - k) + k));
    vec3 spec = (D * F * G) / (4.0 * ndv * ndl + 0.004);

    // Dynamic Sky Cubemap IBL (roughness pre-convolved 5-mip HDR-encoded samplerCube + Specular AO!)
    vec3 R = reflect(-V, N);
    float baseCavity = clamp(smoothstep(0.0, 0.45, max(vLocalPos.y, 0.0)) * 0.35 + 0.65, 0.45, 1.0);
    float specAO = filamentSpecularAO(ndv, baseCavity, aaRough);
    vec3 envSpecRaw = textureLod(uEnvMap, R, clamp(aaRough * 4.0, 0.0, 4.0)).rgb * 2.4 * specAO;
    vec3 envIrradRaw = textureLod(uEnvMap, N, 4.0).rgb * 2.85;

    // Single energy-conserving Google Filament GGX clearcoat (replaces double-stacked noisy Phong spikes!)
    vec3 clearcoatEnv = vec3(0.0);
    float ccAmount = uClearcoat * coatScale;
    if (ccAmount > 0.01) {
        float ccD = filamentD_GGX(aaCoatRough, max(dot(geomN, H), 0.0), geomN, H);
        float ccF = 0.04 + 0.96 * pow(1.0 - hdv, 5.0);
        spec += vec3(min(ccD * ccF * 0.24 * ccAmount, 0.85));
        float fresRim = (0.04 + 0.56 * pow(1.0 - ndv, 4.5)) * ccAmount * specAO;
        vec3 ccCube = textureLod(uEnvMap, R, clamp(aaCoatRough * 3.2, 0.25, 3.0)).rgb * 2.3;
        float ccLuma = dot(ccCube, vec3(0.299, 0.587, 0.114));
        vec3 ccBalanced = mix(vec3(ccLuma), ccCube, 0.38);
        clearcoatEnv = ccBalanced * fresRim * mix(isVehicleMat ? 0.22 : 0.30, 0.14, uNightFactor);
    }
    spec = min(spec, vec3(1.15));

    vec3 kD = (vec3(1.0) - F) * (1.0 - metal);
    float shadow = (ndl > 0.001) ? calcShadow(vLightSpace, vLightSpace1, max(dot(geomN, L), 0.0)) : 0.0;
    vec3 direct = (kD * albedo / 3.14159265 + spec) * uSunColor * ndl * mix(0.04, 1.0, shadow);

    // Clean, anti-aliased architectural glass & grounded solid automotive clearcoat sheen
    if (uMatKind > 3.5 && uMatKind < 4.5) {
        float fresWin = 0.12 + 0.62 * pow(1.0 - ndv, 3.6);
        vec3 winRefl = mix(uSkyColor * 1.05, uFogColor * 0.88, clamp(1.0 - max(R.y, 0.0) * 1.8, 0.0, 1.0));
        direct += winRefl * fresWin * (1.0 - uNightFactor * 0.72) * 0.36;
        direct += uSunColor * min(filamentD_GGX(aaCoatRough, ndh, N, H) * 0.09, 0.45) * mix(0.1, 1.0, shadow);
    } else if (uMatKind > 4.5 && uMatKind < 5.5) {
        // Grounded two-tone horizon reflection band (gives metallic M4 paint authentic curves without ghosting!)
        float fresCar = 0.03 + 0.36 * pow(1.0 - ndv, 4.0) * specAO;
        float horizBand = smoothstep(-0.12, 0.18, R.y);
        vec3 groundDark = mix(vec3(0.08, 0.085, 0.095), vec3(0.14, 0.13, 0.12), 1.0 - uNightFactor);
        vec3 skyBand = mix(uFogColor * 0.58, uSkyColor * 0.68, clamp(R.y * 1.4, 0.0, 1.0));
        vec3 groundedRefl = mix(groundDark, skyBand, horizBand);
        direct += groundedRefl * fresCar * mix(0.28, 0.18, uNightFactor);
    }
    // Natural foliage subsurface sunlight transmission (leaves & palms glow gently without neon!)
    if (uMatKind > 5.5 && uMatKind < 6.5) {
        float wrapLeaf = clamp((dot(N, L) + 0.45) / 1.45, 0.0, 1.0);
        float backLit = pow(max(dot(-L, V), 0.0), 3.2) * 0.38;
        direct += albedo * vec3(1.08, 1.24, 0.62) * uSunColor * (backLit * 0.34 + max(wrapLeaf - ndl, 0.0) * 0.22) * mix(0.35, 1.0, shadow);
    } else if (uMatKind > 7.5 && uMatKind < 8.5) {
        // v13.0.0: Photographic dual-lobe subsurface facial skin scattering + nose/cheek oil sheen + golden sunset rim!
        float wrap = clamp((dot(N, L) + 0.54) / 1.54, 0.0, 1.0);
        float sssBand = clamp(wrap - ndl, 0.0, 1.0);
        float skinMask = clamp((albedo.r - albedo.b) * 2.8, 0.0, 1.0);
        vec3 sssTint = mix(vec3(0.92, 0.90, 0.88), vec3(1.30, 0.56, 0.36), skinMask);
        direct += albedo * sssTint * uSunColor * sssBand * mix(0.14, 0.32, skinMask) * mix(0.28, 1.0, shadow);
        float skinOil = pow(ndh, 28.0) * skinMask * 0.11 * mix(0.15, 1.0, shadow);
        direct += uSunColor * vec3(1.0, 0.92, 0.84) * skinOil;
        float rimLit = pow(1.0 - ndv, 3.0) * (0.38 + 0.62 * max(dot(V, -L), 0.0));
        direct += mix(uSkyColor * 0.55, uSunColor * vec3(1.08, 0.80, 0.58), max(dot(V, -L), 0.0)) * rimLit * 0.22 * mix(0.35, 1.0, shadow);
    } else if (uMatKind > 11.5) {
        // 12: v9.0.0 Backlit Mediterranean sunlight subsurface translucency through waving Algerian flag!
        float backGlow = pow(max(dot(-L, V), 0.0), 2.4) * 0.72 + 0.22 * max(dot(-N, L), 0.0);
        direct += albedo * vec3(1.06, 1.03, 0.96) * uSunColor * backGlow * mix(0.45, 1.0, shadow);
        float fabricRim = pow(1.0 - ndv, 2.8) * 0.18;
        direct += mix(albedo, vec3(0.95), 0.35) * uSkyColor * fabricRim;
    } else if (uMatKind > 8.5) {
        // v8.0.0: LAMA Lacoste cotton pique micro-sheen on clothes + warm skin SSS on face/hands!
        float isHeadSkin = smoothstep(0.80, 0.84, vRestPos.y);
        float sheen = pow(1.0 - ndv, 3.1) * mix(0.20, 0.08, isHeadSkin);
        direct += mix(albedo, vec3(0.96), 0.28) * uSkyColor * sheen;
        if (isHeadSkin > 0.05) {
            float wrapH = clamp((dot(N, L) + 0.48) / 1.48, 0.0, 1.0);
            float sssH = clamp(wrapH - ndl, 0.0, 1.0);
            direct += albedo * vec3(1.22, 0.56, 0.38) * uSunColor * sssH * 0.26 * isHeadSkin * mix(0.25, 1.0, shadow);
        }
        float heroRim = pow(1.0 - ndv, 3.4) * (0.28 + 0.72 * max(dot(V, -L), 0.0));
        direct += uSunColor * vec3(1.0, 0.88, 0.72) * heroRim * 0.16 * mix(0.30, 1.0, shadow);
    }
    // Crisp brushed-steel glint for 9mm Pistol slide & 1055 steel Krondari ratchet blade
    if (metal > 0.72 && rough < 0.34) {
        float steelStreak = pow(max(dot(normalize(N + vec3(0.0, 0.14 * sin(vLocalPos.z * 90.0), 0.0)), H), 0.0), 96.0);
        direct += uSunColor * mix(vec3(0.88, 0.92, 0.98), albedo, 0.4) * steelStreak * 0.38 * mix(0.25, 1.0, shadow);
    }

    // Energy-conserving hemisphere + pre-convolved cubemap IBL GI with richer Mediterranean shadow fill & mortar AO!
    float hemi = N.y * 0.5 + 0.5;
    float cavityAO = mix(0.52, 1.0, clamp(microH * 0.62 + 0.38, 0.0, 1.0));
    vec3 shadowCol = mix(vec3(0.34, 0.40, 0.52), vec3(1.0), shadow);
    vec3 baseHemi = mix(uBounceColor, uSkyColor, hemi);
    vec3 envDiff = mix(baseHemi, envIrradRaw * 0.48, 0.36) * cavityAO * shadowCol;
    vec3 ambient = albedo * envDiff * (1.0 - metal * 0.62);

    // Split-sum roughness-Schlick Fresnel IBL specular reflection (real sky + horizon + sun on glass/chrome/paint!)
    vec3 F_ibl = F0 + (max(vec3(1.0 - rough), F0) - F0) * pow(1.0 - ndv, 5.0);
    float specLuma = dot(envSpecRaw, vec3(0.299, 0.587, 0.114));
    vec3 envSpecCol = mix(vec3(specLuma), envSpecRaw, mix(0.54, 0.78, metal));
    float iblGain = mix(0.52, 0.92, metal) * mix(1.0, 0.42, rough * rough);
    ambient += envSpecCol * F_ibl * iblGain * mix(0.58, 1.0, shadow) + clearcoatEnv;
    if (rainWetRoad > 0.01) {
        float wetFresnel = 0.025 + 0.72 * pow(1.0 - ndv, 5.0);
        vec3 wetSky = textureLod(uEnvMap, reflect(-V, N), mix(2.6, 0.65, rainWetRoad)).rgb * 2.0;
        ambient += wetSky * wetFresnel * rainWetRoad * 0.22;
    }

    // Dynamic point lights: 0 = flame/muzzle, 1 = vehicle LEDs, 2 = flashing police barrage beacon!
    vec3 ptLight = vec3(0.0);
    if (uPointLight0PosR.w > 0.01) {
        vec3 d0 = uPointLight0PosR.xyz - vWorldPos;
        float dist0 = length(d0);
        float att0 = clamp(1.0 - dist0 / uPointLight0PosR.w, 0.0, 1.0);
        att0 = att0 * att0;
        ptLight += albedo * uPointLight0Col * max(dot(N, d0 / max(dist0, 0.001)), 0.16) * att0;
    }
    if (uPointLight1PosR.w > 0.01) {
        vec3 d1 = uPointLight1PosR.xyz - vWorldPos;
        float dist1 = length(d1);
        float att1 = clamp(1.0 - dist1 / uPointLight1PosR.w, 0.0, 1.0);
        att1 = att1 * att1;
        ptLight += albedo * uPointLight1Col * max(dot(N, d1 / max(dist1, 0.001)), 0.22) * att1;
    }
    if (uPointLight2PosR.w > 0.01) {
        vec3 d2 = uPointLight2PosR.xyz - vWorldPos;
        float dist2 = length(d2);
        float att2 = clamp(1.0 - dist2 / uPointLight2PosR.w, 0.0, 1.0);
        att2 = att2 * att2;
        ptLight += albedo * uPointLight2Col * max(dot(N, d2 / max(dist2, 0.001)), 0.25) * att2;
    }

    vec3 color = direct + ambient + ptLight + emissive;

    // v18.0.0: REMOVED artificial high-frequency sin(x*47.3) micro-grit & wobbling dap wave that caused grainy sparkles!
    // Crisp ground-contact AO anchoring buildings, feet, curbs, signs & wheels cleanly to pavement
    float contactAO = mix(0.70, 1.0, smoothstep(0.0, 0.52, max(vLocalPos.y, 0.0)));
    if (uMatKind < 2.5 || uMatKind > 7.5) {
        color *= mix(1.0, contactAO, 0.52);
    }

    // Ultra-gentle HDR highlight rolloff (only soft halo on true bright emissive LEDs/sun — ZERO sparkling glare!)
    float hiLum = max(dot(color, vec3(0.2126, 0.7152, 0.0722)) - 1.35, 0.0);
    color += vec3(1.04, 0.92, 0.76) * min(hiLum * 0.045, 0.11) * mix(1.0, 0.55, uNightFactor);

    // v18.0.0: Clean Mediterranean aerial perspective — crisp realistic Algiers skyline & MCA 1921 murals!
    float camDist = length(uCamPos - vWorldPos);
    float fogLinear = clamp((camDist - uFogStart * 0.60) / max(uFogEnd - uFogStart * 0.60, 1.0), 0.0, 1.0);
    float heightMist = exp(-max(vWorldPos.y - 2.0, 0.0) * 0.030) * (1.0 - exp(-camDist * 0.0018)) * 0.14;
    float fogT = clamp(smoothstep(0.0, 1.0, fogLinear) * 0.54 + heightMist, 0.0, 0.58);
    if (isVehicleMat) fogT *= 0.62;
    float sunAlign = pow(max(dot(-V, L), 0.0), 4.0);
    float dayAmt = 1.0 - uNightFactor;
    float shaftGlow = 0.0;
    if (uScreenParams.w > 0.5 && dayAmt > 0.08) {
        float lowSun = clamp(1.22 - L.y * 1.65, 0.10, 1.0);
        float distMask = clamp((camDist - 18.0) / 160.0, 0.0, 1.0);
        shaftGlow = pow(max(dot(-V, L), 0.0), 7.5) * lowSun * distMask * dayAmt * mix(0.45, 1.0, shadow);
    }
    vec3 coolDist = mix(uFogColor, uSkyColor * 0.92, 0.22 * dayAmt);
    vec3 dustyHazeCol = mix(coolDist, vec3(0.96, 0.85, 0.68), (0.18 + 0.36 * sunAlign) * dayAmt)
                      + uSunColor * sunAlign * (0.28 * dayAmt);
    color = mix(color, dustyHazeCol, fogT) + uSunColor * vec3(1.02, 0.89, 0.70) * shaftGlow * 0.08;

    // Clean photographic Khronos PBR Neutral + soft ACES grade + gentle optical vignette (ZERO animated TV-static grain!)
    vec3 warmBalance = mix(vec3(1.015, 0.995, 0.955), vec3(0.95, 0.97, 1.04), uNightFactor);
    vec3 outCol = filmicGrade(color * warmBalance, uExposure, mix(1.05, 1.13, uNightFactor) * clamp(uVibrance, 0.90, 1.12));
    if (uScreenParams.z > 0.5) {
        vec2 sc = gl_FragCoord.xy * uScreenParams.xy * 2.0 - 1.0;
        float vig = clamp(dot(sc, sc) * 0.095, 0.0, 0.15);
        outCol *= (1.0 - vig);
        float dither = (hash12(gl_FragCoord.xy) - 0.5) * (0.35 / 255.0);
        outCol = clamp(outCol + vec3(dither), 0.0, 0.985);
    }
    fragColor = vec4(outCol, isVehicleMat ? 1.0 : alpha);
}
)";

// ============================================================================
// 2B. DEDICATED 4-TEXTURE HD TERRAIN SPLATTING SHADER (Zero flat untextured ground!)
//     aColor = vec4(wPlazaGranite, wMedGrass, wLimestoneCliff, wAsphaltBed)
// ============================================================================
inline constexpr const char* kTerrainVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aSplat;

uniform mat4 uViewProj;
uniform mat4 uLightVP;
uniform mat4 uLightVP1;

out vec3 vWorldPos;
out vec3 vWorldNormal;
out vec4 vSplat;
out vec4 vLightSpace;
out vec4 vLightSpace1;

void main() {
    vWorldPos = aPos;
    vWorldNormal = normalize(aNormal);
    vSplat = aSplat;
    vLightSpace  = uLightVP  * vec4(aPos + vWorldNormal * 0.08, 1.0);
    vLightSpace1 = uLightVP1 * vec4(aPos + vWorldNormal * 0.26, 1.0);
    gl_Position = uViewProj * vec4(aPos, 1.0);
}
)";

inline constexpr const char* kTerrainFrag = R"(#version 300 es
precision highp float;
precision highp sampler2DShadow;
precision mediump samplerCube;
in vec3 vWorldPos;
in vec3 vWorldNormal;
in vec4 vSplat;
in vec4 vLightSpace;
in vec4 vLightSpace1;

uniform sampler2D uTexPlaza;      // TEX_PLAZA_GRANITE
uniform sampler2D uTexGrass;      // TEX_MED_GRASS
uniform sampler2D uTexRock;       // TEX_LIMESTONE
uniform sampler2D uTexAsphalt;    // TEX_ASPHALT
uniform highp sampler2DShadow uShadowMap;
uniform mediump samplerCube uEnvMap;

uniform float uUseShadow;
uniform float uShadowTexel;
uniform float uHasCascade1;
uniform vec4 uScreenParams;       // (1/viewW, 1/viewH, polishOn, shaftsOn)
uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uBounceColor;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uExposure;
uniform float uVibrance;
uniform float uRain;

uniform vec4 uPointLight0PosR;
uniform vec3 uPointLight0Col;
uniform vec4 uPointLight1PosR;
uniform vec3 uPointLight1Col;
uniform vec4 uPointLight2PosR;
uniform vec3 uPointLight2Col;

out vec4 fragColor;

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

// v11.0: 2-Cascade Hardware PCF soft shadows (4 taps x 2x2 HW bilinear = 16 effective samples!)
float sampleCsmTileT(vec3 proj, float ndl, float uOff, float uScale, float biasMul, float radMul, mat2 rot) {
    float slope = sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.26);
    float bias = clamp((0.00075 + 0.00135 * slope) * biasMul, 0.0006, 0.0058);
    float refZ = clamp(proj.z - bias, 0.0, 0.9999);
    vec2 r = vec2(uShadowTexel * uScale, uShadowTexel) * radMul;
    float uMin = uOff + uShadowTexel * uScale * 1.5;
    float uMax = uOff + uScale - uShadowTexel * uScale * 1.5;
    float vMin = uShadowTexel * 1.5;
    float vMax = 1.0 - uShadowTexel * 1.5;
    vec2 baseUv = vec2(uOff + proj.x * uScale, proj.y);
    float s = texture(uShadowMap, vec3(clamp(baseUv + rot * vec2( 0.86,  0.34) * r, vec2(uMin, vMin), vec2(uMax, vMax)), refZ));
    s += texture(uShadowMap, vec3(clamp(baseUv + rot * vec2(-0.36,  0.88) * r, vec2(uMin, vMin), vec2(uMax, vMax)), refZ));
    s += texture(uShadowMap, vec3(clamp(baseUv + rot * vec2(-0.84, -0.44) * r, vec2(uMin, vMin), vec2(uMax, vMax)), refZ));
    s += texture(uShadowMap, vec3(clamp(baseUv + rot * vec2( 0.44, -0.82) * r, vec2(uMin, vMin), vec2(uMax, vMax)), refZ));
    return s * 0.25;
}

float calcShadow(vec4 ls0, vec4 ls1, float ndl) {
    if (uUseShadow < 0.5) return 1.0;
    float ang = hash12(gl_FragCoord.xy) * 6.2831853;
    float cs = cos(ang), sn = sin(ang);
    mat2 rot = mat2(cs, -sn, sn, cs);

    float c0Scale = (uHasCascade1 > 0.5) ? 0.5 : 1.0;
    vec3 p0 = (ls0.xyz / ls0.w) * 0.5 + 0.5;
    bool in0 = (p0.x > 0.01 && p0.x < 0.99 && p0.y > 0.01 && p0.y < 0.99 && p0.z > 0.0 && p0.z < 0.996);
    float w0 = 0.0;
    float s0 = 1.0;
    if (in0) {
        float e0 = min(min(p0.x, 1.0 - p0.x), min(p0.y, 1.0 - p0.y));
        w0 = smoothstep(0.01, 0.14, e0);
        s0 = sampleCsmTileT(p0, ndl, 0.0, c0Scale, 1.0, 1.25, rot);
        if (w0 >= 0.999) return s0;
    }
    if (uHasCascade1 > 0.5) {
        vec3 p1 = (ls1.xyz / ls1.w) * 0.5 + 0.5;
        bool in1 = (p1.x > 0.015 && p1.x < 0.985 && p1.y > 0.015 && p1.y < 0.985 && p1.z > 0.0 && p1.z < 0.996);
        float s1 = 1.0;
        if (in1) {
            float e1 = min(min(p1.x, 1.0 - p1.x), min(p1.y, 1.0 - p1.y));
            float fade1 = smoothstep(0.015, 0.14, e1);
            s1 = mix(1.0, sampleCsmTileT(p1, ndl, 0.5, 0.5, 1.65, 1.45, rot), fade1);
        }
        return mix(s1, s0, w0);
    }
    return mix(1.0, s0, w0);
}

vec3 PBRNeutralToneMappingT(vec3 color) {
    const float startCompression = 0.80 - 0.04;
    const float desaturation = 0.15;
    float x = min(color.r, min(color.g, color.b));
    float offset = (x < 0.08) ? (x - 6.25 * x * x) : 0.04;
    color -= offset;
    float peak = max(color.r, max(color.g, color.b));
    if (peak < startCompression) return max(color, vec3(0.0));
    const float d = 1.0 - startCompression;
    float newPeak = 1.0 - (d * d) / (peak + d - startCompression);
    color *= newPeak / max(peak, 1e-5);
    float g = 1.0 - 1.0 / (desaturation * (peak - newPeak) + 1.0);
    return mix(color, newPeak * vec3(1.0), g);
}

vec3 filmicGrade(vec3 hdr, float exposure, float vibrance) {
    vec3 x = max(hdr * exposure * 0.94, vec3(0.0));
    vec3 neu = PBRNeutralToneMappingT(x);
    vec3 aces = clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
    vec3 m = clamp(mix(neu, aces, 0.24), 0.0, 0.985);
    float luma = dot(m, vec3(0.2126, 0.7152, 0.0722));
    float sat = max(m.r, max(m.g, m.b)) - min(m.r, min(m.g, m.b));
    float boost = mix(vibrance, 1.0 + (vibrance - 1.0) * 0.42, clamp(sat * 1.35, 0.0, 1.0));
    m = clamp(mix(vec3(luma), m, boost), 0.0, 0.985);
    m = pow(max(m, vec3(0.0)), vec3(1.0 / 2.2));
    return clamp(m * m * (3.0 - 2.0 * m) * 0.07 + m * 0.93, 0.0, 0.98);
}

void main() {
    vec3 geomN = normalize(vWorldNormal);
    vec2 wp = vWorldPos.xz;

    // v12.0.0: Authentic Algerian 'Dzair The Game' ground splatting (dual-scale anti-tiling, zero flat repetition!)
    mat2 rotA = mat2(0.80, -0.60, 0.60, 0.80);
    mat2 rotB = mat2(0.52,  0.85, -0.85, 0.52);
    // Worn Algiers concrete / travertine plaza slabs packed with fine Sahara sand & hairline cracks
    vec3 tPlaza = mix(texture(uTexPlaza, wp * 0.24).rgb, texture(uTexPlaza, rotA * wp * 0.062 + 0.17).rgb, 0.24);
    // Authentic pale dusty Algerian 'tuf' ochre-beige urban dirt & crushed white limestone gravel (ZERO pine needles!)
    vec3 tGrass = mix(texture(uTexGrass, wp * 0.26).rgb, texture(uTexGrass, rotB * wp * 0.054 + 0.37).rgb, 0.36);
    vec3 tRock  = mix(texture(uTexRock,  wp * 0.16).rgb, texture(uTexRock,  rotA * wp * 0.036 + 0.19).rgb, 0.36);
    // Sun-bleached cracked Algerian street asphalt with tar-sealed cracks & repaired patch streaks
    vec3 tAsph  = mix(texture(uTexAsphalt, wp * 0.28).rgb, texture(uTexAsphalt, rotA * wp * 0.068 + 0.11).rgb, 0.26);

    // Rich authentic Algiers photographic earth grading + Maqam Echahid honed travertine esplanade!
    float rMaqam = length(wp);
    float maqamRing = 1.0 - smoothstep(42.0, 82.0, rMaqam);
    float borderBand = smoothstep(0.055, 0.0, abs(fract(rMaqam * 0.125) - 0.5)) * maqamRing;
    tPlaza *= mix(vec3(0.88, 0.84, 0.78), vec3(0.96, 0.92, 0.85), maqamRing);
    tPlaza = mix(tPlaza, vec3(0.34, 0.35, 0.36), borderBand * 0.42);
    // Preserve warm dusty North African ochre limestone tones cleanly without neon green or mud-brown shift
    tGrass *= vec3(0.92, 0.89, 0.83);
    tRock  *= vec3(0.80, 0.72, 0.58);
    tAsph  *= vec3(0.76, 0.76, 0.77);
    // v18.0.0: REMOVED un-filtered hash12(floor(wp * 20.0)) 5cm pixel-block grain & fineCrack moire!
    // Smooth low-frequency wind-swept Algiers dust tonal variation only (zero sparkling noise on HD screens!)
    float dustPatch = smoothstep(0.28, 0.82, sin(wp.x * 0.048 + cos(wp.y * 0.042) * 1.2) * 0.5 + 0.5);
    tPlaza = mix(tPlaza, tPlaza * vec3(0.93, 0.89, 0.82), dustPatch * 0.26);
    tGrass = mix(tGrass, tGrass * vec3(0.90, 0.86, 0.78), dustPatch * 0.20);
    tAsph  = mix(tAsph, mix(tAsph, vec3(0.58, 0.54, 0.48), 0.16), dustPatch * 0.22);

    // Steep Algiers hillside cliffs automatically reveal warm Mediterranean limestone rock!
    float slope = clamp((0.86 - geomN.y) * 4.5, 0.0, 1.0);
    vec4 w = max(vSplat, vec4(0.0));
    w.g *= (1.0 - slope * 0.82);
    w.b += slope * 0.88;
    float wSum = max(w.r + w.g + w.b + w.a, 1e-4);
    w /= wSum;

    vec3 srgbCol = tPlaza * w.r + tGrass * w.g + tRock * w.b + tAsph * w.a;

    // Warm golden coastal sand strip only near Algiers Bay waterline (-355 .. -395)
    float sandMask = smoothstep(-340.0, -372.0, vWorldPos.z) * (1.0 - w.a) * step(vWorldPos.y, 4.5);
    srgbCol = mix(srgbCol, vec3(0.66, 0.56, 0.39) * (0.88 + 0.20 * tRock.r), clamp(sandMask * 0.72, 0.0, 0.72));

    // Distant lush Bouzareah/Sahel macro tonal variation
    float macro = 0.90 + 0.10 * sin(wp.x * 0.017 + cos(wp.y * 0.013)) * cos(wp.y * 0.019);
    srgbCol *= macro;

    vec3 albedo = min(pow(max(srgbCol, vec3(0.0)), vec3(2.2)), vec3(0.56, 0.55, 0.52));
    float microH = dot(srgbCol, vec3(0.299, 0.587, 0.114));

    vec3 V = normalize(uCamPos - vWorldPos);
    float geomNdv = max(dot(geomN, V), 0.0);

    // v18.0.0: Clean anti-shimmer soft terrain micro-relief (rapid distance fade, zero pixel sparkle!)
    vec3 N = geomN;
    vec3 dPdx = dFdx(vWorldPos);
    vec3 dPdy = dFdy(vWorldPos);
    vec3 r1 = cross(dPdy, geomN);
    vec3 r2 = cross(geomN, dPdx);
    float det = dot(dPdx, r1);
    float absDet = abs(det);
    if (absDet > 1e-5) {
        vec3 surfGrad = sign(det) * (dFdx(microH) * r1 + dFdy(microH) * r2);
        float gradLen = length(surfGrad);
        float maxGrad = absDet * 0.36;
        if (gradLen > maxGrad) surfGrad *= (maxGrad / max(gradLen, 1e-6));
        float distFade = (1.0 - smoothstep(10.0, 44.0, length(uCamPos - vWorldPos)))
                       * smoothstep(0.22, 0.58, geomNdv);
        N = normalize(absDet * geomN - 0.28 * distFade * surfGrad);
    }

    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);
    float ndl = max(dot(N, L), 0.0);
    // Natural satin-matte street patina + Google Filament normal-variance specular AA (ZERO sparkling fireflies!)
    vec3 dNdx = dFdx(N);
    vec3 dNdy = dFdy(N);
    float tRoughVar = min(0.45 * (dot(dNdx, dNdx) + dot(dNdy, dNdy)), 0.35);
    float damp = smoothstep(0.78, 0.95, sin(wp.x * 0.09 + cos(wp.y * 0.08) * 1.6) * cos(wp.y * 0.07 - sin(wp.x * 0.06))) * (w.a * 0.55 + w.r * 0.14);
    // Rain settles into broken asphalt and shallow depressions; keep the effect road-local.
    float rainPuddle = smoothstep(0.48, 0.82, sin(wp.x * 0.11 + sin(wp.y * 0.07) * 1.4)
                                               * cos(wp.y * 0.095 - sin(wp.x * 0.06) * 1.2));
    float rainWet = clamp(uRain, 0.0, 1.0) * rainPuddle * clamp(w.a * 1.35, 0.0, 1.0);
    damp = max(damp, rainWet * 0.92);
    albedo *= mix(1.0, 0.70, rainWet * 0.62);
    albedo *= mix(1.0, 0.84, damp * 0.45);
    N = normalize(mix(N, geomN, damp * 0.78));
    float specExp = mix(18.0, 46.0, damp) / (1.0 + tRoughVar * 8.0);
    float spec = pow(max(dot(N, H), 0.0), specExp) * mix(mix(0.008, 0.018, w.r), 0.075, damp);

    float shadow = (ndl > 0.001) ? calcShadow(vLightSpace, vLightSpace1, max(dot(geomN, L), 0.0)) : 0.0;
    vec3 direct = (albedo / 3.14159265 + vec3(spec)) * uSunColor * ndl * mix(0.04, 1.0, shadow);

    float hemi = N.y * 0.5 + 0.5;
    float cavity = mix(0.72, 1.0, clamp(microH * 0.55 + 0.45, 0.0, 1.0));
    vec3 shadowCol = mix(vec3(0.40, 0.46, 0.57), vec3(1.0), shadow);
    vec3 envIrrT = textureLod(uEnvMap, N, 4.0).rgb * 2.8;
    vec3 envDiffT = mix(mix(uBounceColor, uSkyColor, hemi), envIrrT * 0.42, 0.32);
    vec3 ambient = albedo * envDiffT * cavity * shadowCol;
    if (damp > 0.06) {
        vec3 Rt = reflect(-V, N);
        float ndvT = max(dot(N, V), 0.001);
        float fresT = 0.02 + 0.65 * pow(1.0 - ndvT, 4.6);
        vec3 pudRefl = textureLod(uEnvMap, Rt, mix(2.8, 1.1, damp)).rgb * 2.2;
        ambient += pudRefl * fresT * damp * 0.18 * mix(0.45, 1.0, shadow);
    }

    // Dynamic vehicle headlights, eternal flame & flashing police barrage beacon on ground!
    vec3 pt = vec3(0.0);
    if (uPointLight0PosR.w > 0.01) {
        vec3 d0 = uPointLight0PosR.xyz - vWorldPos;
        float a0 = clamp(1.0 - length(d0) / uPointLight0PosR.w, 0.0, 1.0);
        pt += albedo * uPointLight0Col * (a0 * a0);
    }
    if (uPointLight1PosR.w > 0.01) {
        vec3 d1 = uPointLight1PosR.xyz - vWorldPos;
        float a1 = clamp(1.0 - length(d1) / uPointLight1PosR.w, 0.0, 1.0);
        pt += albedo * uPointLight1Col * (a1 * a1);
    }
    if (uPointLight2PosR.w > 0.01) {
        vec3 d2 = uPointLight2PosR.xyz - vWorldPos;
        float a2 = clamp(1.0 - length(d2) / uPointLight2PosR.w, 0.0, 1.0);
        pt += albedo * uPointLight2Col * (a2 * a2);
    }

    vec3 color = direct + ambient + pt;
    // v18.0.0: REMOVED high-frequency sin(x*23.1)*cos(z*29.3) asphalt grit pattern that caused HD moire grain!
    float camDist = length(uCamPos - vWorldPos);
    float fogT = clamp((camDist - uFogStart * 0.56) / max(uFogEnd - uFogStart * 0.56, 1.0), 0.0, 1.0);
    float valleyMist = exp(-max(vWorldPos.y - 2.0, 0.0) * 0.028) * (1.0 - exp(-camDist * 0.0020)) * 0.16;
    float fMix = clamp(fogT * fogT * 0.56 + valleyMist, 0.0, 0.62);
    float sunIn = pow(max(dot(-V, L), 0.0), 4.0);
    float isDay = clamp(uSunDir.y * 4.0 + 0.2, 0.0, 1.0);
    vec3 tFogCol = mix(uFogColor, vec3(0.96, 0.85, 0.68), (0.18 + 0.34 * sunIn) * isDay)
                 + uSunColor * sunIn * (0.26 * isDay);
    color = mix(color, tFogCol, fMix);

    vec3 outCol = filmicGrade(color, uExposure, uVibrance);
    if (uScreenParams.z > 0.5) {
        vec2 sc = gl_FragCoord.xy * uScreenParams.xy * 2.0 - 1.0;
        float vig = clamp(dot(sc, sc) * 0.095, 0.0, 0.15);
        outCol *= (1.0 - vig);
        float dither = (hash12(gl_FragCoord.xy) - 0.5) * (0.35 / 255.0);
        outCol = clamp(outCol + vec3(dither), 0.0, 0.985);
    }
    fragColor = vec4(outCol, 1.0);
}
)";

// ============================================================================
// 3. DEEP VIVID MEDITERRANEAN SKY DOME (Rich cobalt & cerulean — ZERO milky white horizon!)
// ============================================================================
inline constexpr const char* kSkyVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec2 aPos;
out vec2 vNDC;
void main() {
    vNDC = aPos;
    gl_Position = vec4(aPos, 0.9999, 1.0);
}
)";

inline constexpr const char* kSkyFrag = R"(#version 300 es
precision highp float;
in vec2 vNDC;
uniform vec3 uCamFwd;
uniform vec3 uCamRight;
uniform vec3 uCamUp;
uniform float uTanHalfFov;
uniform float uAspect;
uniform vec3 uSunDir;
uniform vec3 uZenithCol;
uniform vec3 uHorizonCol;
uniform vec3 uSunDiscCol;
uniform float uTime;
uniform float uNightFactor;
uniform vec4 uScreenParams; // (1/viewW, 1/viewH, polishOn, shaftsOn)
out vec4 fragColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float noise2(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash21(i), hash21(i + vec2(1.0, 0.0)), f.x),
               mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), f.x), f.y);
}

// v18.0.0: Smooth 4-octave rotated domain-warped fbm for soft photographic cumulus clouds!
const mat2 kSkyRot = mat2(0.80, -0.60, 0.60, 0.80);
float fbm(vec2 p) {
    float v = 0.500 * noise2(p); p = kSkyRot * p * 2.03 + vec2(1.7, 9.2);
    v += 0.265 * noise2(p);      p = kSkyRot * p * 2.05 + vec2(8.3, 2.8);
    v += 0.145 * noise2(p);      p = kSkyRot * p * 2.02 + vec2(3.1, 6.4);
    v += 0.090 * noise2(p);
    return v;
}

// Physical Rayleigh + Cornette-Shanks Mie scattering (adapted from github.com/wwwtyro/glsl-atmosphere, Unlicense)
vec2 raySphereAtmo(vec3 r0, vec3 rd, float sr) {
    float b = 2.0 * dot(rd, r0);
    float c = dot(r0, r0) - sr * sr;
    float d = b * b - 4.0 * c;
    if (d < 0.0) return vec2(1e5, -1e5);
    float s = sqrt(d);
    return vec2((-b - s) * 0.5, (-b + s) * 0.5);
}

vec3 physicalAtmosphere(vec3 rd, vec3 sunDir) {
    const float rPlanet = 6371e3;
    const float rAtmos  = 6471e3;
    const vec3  kRlh    = vec3(5.5e-6, 13.0e-6, 22.4e-6);
    const float kMie    = 18.0e-6;
    const float shRlh   = 8.0e3;
    const float shMie   = 1.2e3;
    const float g       = 0.78;
    const float iSun    = 21.0;

    vec3 r0 = vec3(0.0, rPlanet + 140.0, 0.0);
    vec2 p = raySphereAtmo(r0, rd, rAtmos);
    if (p.x > p.y) return vec3(0.0);
    float stepSz = (p.y - max(p.x, 0.0)) / 6.0;
    float tCur = max(p.x, 0.0);
    vec3 totRlh = vec3(0.0);
    vec3 totMie = vec3(0.0);
    float iOdR = 0.0, iOdM = 0.0;

    float mu = dot(rd, sunDir);
    float mumu = mu * mu;
    float gg = g * g;
    float pRlh = 3.0 / (16.0 * 3.14159265) * (1.0 + mumu);
    float pMie = 3.0 / (8.0 * 3.14159265) * ((1.0 - gg) * (mumu + 1.0)) / (pow(max(1.0 + gg - 2.0 * mu * g, 0.02), 1.5) * (2.0 + gg));

    for (int i = 0; i < 6; ++i) {
        vec3 ip = r0 + rd * (tCur + stepSz * 0.5);
        float ih = max(length(ip) - rPlanet, 0.0);
        float odR = exp(-ih / shRlh) * stepSz;
        float odM = exp(-ih / shMie) * stepSz;
        iOdR += odR; iOdM += odM;

        float jStep = raySphereAtmo(ip, sunDir, rAtmos).y * 0.5;
        float jOdR = 0.0, jOdM = 0.0;
        for (int j = 0; j < 2; ++j) {
            vec3 jp = ip + sunDir * ((float(j) + 0.5) * jStep);
            float jh = max(length(jp) - rPlanet, 0.0);
            jOdR += exp(-jh / shRlh) * jStep;
            jOdM += exp(-jh / shMie) * jStep;
        }
        vec3 attn = exp(-(kMie * (iOdM + jOdM) * 1.11 + kRlh * (iOdR + jOdR)));
        totRlh += odR * attn;
        totMie += odM * attn;
        tCur += stepSz;
    }
    return iSun * (pRlh * kRlh * totRlh + pMie * kMie * totMie);
}

void main() {
    vec3 dir = normalize(uCamFwd + vNDC.x * uAspect * uTanHalfFov * uCamRight + vNDC.y * uTanHalfFov * uCamUp);
    float elev = clamp(dir.y, 0.0, 1.0);
    vec3 L = normalize(uSunDir);
    float sunCos = max(dot(dir, L), 0.0);
    float antiSunCos = max(dot(dir, -L), 0.0);
    float dayAmt = 1.0 - uNightFactor;
    float sunsetBand = clamp(1.0 - abs(L.y - 0.17) * 3.0, 0.0, 1.0) * (1.0 - uNightFactor * 0.72);

    // v18.0.0: True physical Rayleigh + Mie sky blended seamlessly with Algiers artistic time-of-day palette!
    vec3 physDir = normalize(vec3(dir.x, max(dir.y, 0.008), dir.z));
    vec3 physSky = physicalAtmosphere(physDir, normalize(vec3(L.x, max(L.y, 0.025), L.z)));
    vec3 artMid = mix(uHorizonCol, uZenithCol, 0.52);
    vec3 artSky = mix(uHorizonCol, artMid, smoothstep(0.0, 0.22, elev));
    artSky = mix(artSky, uZenithCol, pow(elev, 0.56));
    vec3 sky = mix(artSky, mix(artSky, physSky * 0.86, 0.68), dayAmt);

    // Subtle warm humid Mediterranean marine horizon + realistic Algiers sodium/LED night city glow!
    float marineBand = exp(-elev * 13.0);
    vec3 marineTint = mix(vec3(0.84, 0.89, 0.94), vec3(0.085, 0.078, 0.095), uNightFactor);
    marineTint = mix(marineTint, vec3(0.98, 0.74, 0.48), sunsetBand * 0.74);
    sky = mix(sky, marineTint * (0.82 + 0.18 * sunCos), marineBand * mix(0.32, 0.55, uNightFactor));

    // Delicate golden-rose sunset arc + anti-solar Belt of Venus
    vec3 sunsetGlow = mix(vec3(1.02, 0.46, 0.18), vec3(0.46, 0.24, 0.50), smoothstep(0.02, 0.30, elev));
    sky += sunsetGlow * (0.20 + 0.48 * pow(sunCos, 2.2)) * sunsetBand * (1.0 - smoothstep(0.0, 0.44, elev));
    float venusBand = smoothstep(0.01, 0.09, elev) * (1.0 - smoothstep(0.09, 0.26, elev)) * pow(antiSunCos, 1.6);
    sky += vec3(0.38, 0.20, 0.32) * venusBand * sunsetBand * 0.34;

    // Clean photospheric solar disc & natural soft corona (no harsh synthetic starburst rays!)
    float sunHalo = pow(sunCos, 160.0) * 0.52 + pow(sunCos, 18.0) * 0.11;
    sky += uSunDiscCol * sunHalo * dayAmt;
    float discMask = smoothstep(0.9990, 0.99968, sunCos);
    sky += uSunDiscCol * vec3(1.10, 1.03, 0.92) * discMask * 2.60 * dayAmt;

    // Layer 1: High-altitude silky Mediterranean cirrus streaks
    if (dir.y > 0.025) {
        vec2 cuv = dir.xz / (dir.y + 0.18) * 0.72 + vec2(uTime * 0.0014, uTime * 0.0007);
        float warpC = noise2(cuv * 1.4);
        float ci = fbm(cuv * vec2(0.84, 2.55) + vec2(warpC * 0.35, -warpC * 0.20));
        float ciMask = smoothstep(0.55, 0.84, ci) * smoothstep(0.025, 0.22, dir.y) * (1.0 - smoothstep(0.66, 0.99, dir.y));
        vec3 ciCol = mix(vec3(0.94, 0.96, 1.00), vec3(0.11, 0.13, 0.20), uNightFactor);
        ciCol = mix(ciCol, uSunDiscCol * 1.04, clamp(sunsetBand * 0.74 + pow(sunCos, 3.0) * 0.26, 0.0, 0.88));
        sky = mix(sky, ciCol, ciMask * 0.30);
    }

    // Layer 2: Soft volumetric 2-tap sun-marched Mediterranean cumulus clouds (real depth & warm city-lit undersides at night!)
    if (dir.y > 0.03) {
        vec2 baseUv = dir.xz / (dir.y + 0.22) * 1.18 + vec2(uTime * 0.0032, -uTime * 0.0014);
        vec2 qWarp = vec2(noise2(baseUv * 1.15 + 3.1), noise2(baseUv * 1.15 - 2.4)) - 0.5;
        float c0 = fbm(baseUv + qWarp * 0.42);
        float dens = smoothstep(0.49, 0.80, c0);
        float horizFade = smoothstep(0.03, 0.24, dir.y);
        float cloudAlpha = dens * horizFade;
        if (cloudAlpha > 0.005) {
            vec2 sunStep = L.xz * (0.12 / max(L.y + 0.38, 0.38));
            float cS1 = fbm(baseUv + qWarp * 0.42 + sunStep * 0.65);
            float cS2 = fbm(baseUv + qWarp * 0.42 + sunStep * 1.55);
            float optDepth = max(0.0, (cS1 - 0.45) * 1.85) + max(0.0, (cS2 - 0.45) * 1.45);
            float beer = exp(-optDepth * 1.18);
            float powder = 1.0 - exp(-dens * 3.0);
            float hgCloud = 0.28 + 0.72 * pow(sunCos, 3.5);
            float litFactor = clamp(mix(beer, beer * powder * 1.65, 0.50) * 0.88 + 0.22, 0.0, 1.0);
            float silverRim = smoothstep(0.47, 0.59, c0) * (1.0 - smoothstep(0.59, 0.75, c0)) * pow(sunCos, 4.5);

            vec3 litCol  = mix(vec3(0.99, 0.99, 0.98), vec3(0.10, 0.12, 0.19), uNightFactor);
            vec3 nightBelly = vec3(0.055, 0.052, 0.072);
            vec3 ambBase = mix(mix(uZenithCol * 0.68, vec3(0.52, 0.62, 0.76), 0.66), nightBelly, uNightFactor);
            litCol  = mix(litCol,  uSunDiscCol * 1.08, clamp(pow(sunCos, 2.2) * 0.38 + sunsetBand * 0.68, 0.0, 0.88));
            ambBase = mix(ambBase, vec3(0.48, 0.34, 0.40), sunsetBand * 0.46);

            vec3 cloudCol = mix(ambBase, litCol, litFactor)
                          + uSunDiscCol * (silverRim * 0.95 + dens * (1.0 - dens) * hgCloud * 0.20) * dayAmt;
            cloudCol = mix(uHorizonCol, cloudCol, smoothstep(0.03, 0.30, dir.y));
            sky = mix(sky, cloudCol, cloudAlpha * 0.80);
        }
    }

    // Layer 3: Soft textured lunar mare moon + anti-aliased multi-temperature stars (zero blocky pixel twinkle!)
    if (uNightFactor > 0.12 && dir.y > 0.03) {
        vec3 moonDir = normalize(vec3(-0.42, 0.52, -0.74));
        float moonCos = max(dot(dir, moonDir), 0.0);
        float moonDisc = smoothstep(0.9988, 0.99945, moonCos);
        if (moonDisc > 0.001) {
            vec2 mUv = (dir.xz - moonDir.xz) * 42.0;
            float mare = 0.74 + 0.26 * noise2(mUv * 2.4 + 4.2) * noise2(mUv * 5.2 - 1.3);
            sky += vec3(0.92, 0.95, 1.0) * mare * moonDisc * 1.65 * uNightFactor;
        }
        float moonHalo = pow(moonCos, 72.0) * 0.24 + pow(moonCos, 12.0) * 0.045;
        sky += vec3(0.76, 0.84, 0.98) * moonHalo * uNightFactor;

        vec2 starP = dir.xz / (dir.y + 0.32) * 155.0;
        vec2 sg = floor(starP);
        vec2 sf = fract(starP) - 0.5;
        float st = hash21(sg);
        if (st > 0.987) {
            float rStar = length(sf - (vec2(fract(st * 19.3), fract(st * 43.7)) - 0.5) * 0.45);
            float dotSoft = smoothstep(0.24, 0.04, rStar);
            float tw = 0.76 + 0.24 * sin(uTime * 1.9 + st * 140.0);
            float mag = mix(0.32, 1.05, fract(st * 137.5));
            vec3 starCol = mix(vec3(0.78, 0.87, 1.0), vec3(1.0, 0.90, 0.76), fract(st * 519.3));
            sky += starCol * dotSoft * tw * mag * uNightFactor * smoothstep(0.05, 0.30, dir.y);
        }
    }

    // Below horizon: deep Mediterranean sea backdrop
    if (dir.y < 0.0) {
        vec3 seaDeep = mix(vec3(0.016, 0.12, 0.30), vec3(0.009, 0.020, 0.058), uNightFactor);
        sky = mix(uHorizonCol * 0.78, seaDeep, clamp(-dir.y * 5.6, 0.0, 1.0));
    }

    // Clean photographic filmic rolloff + subtle static debanding (ZERO sky grain!)
    vec3 x = max(sky, vec3(0.0)) * 0.94;
    vec3 mapped = clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 0.99);
    float dither = (hash21(gl_FragCoord.xy) - 0.5) * (0.40 / 255.0);
    vec3 outSky = clamp(pow(mapped, vec3(1.0 / 2.2)) + vec3(dither), 0.0, 0.985);
    if (uScreenParams.z > 0.5) {
        float vig = clamp(dot(vNDC, vNDC) * 0.095, 0.0, 0.15);
        outSky *= (1.0 - vig);
    }
    fragColor = vec4(outSky, 1.0);
}
)";

// ============================================================================
// 4. ULTRA 4-OCTAVE GERSTNER MEDITERRANEAN SEA (BAY OF ALGIERS) + CAUSTICS + FOAM
// ============================================================================
inline constexpr const char* kWaterVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
uniform mat4 uViewProj;
uniform float uTime;
out vec3 vWorldPos;
out float vCrest;
void main() {
    vec3 p = aPos;
    float t = uTime;
    // 4 directional Gerstner swells rolling toward the Algiers corniche (-Z -> +Z)
    float ph1 = dot(p.xz, vec2(0.055,  0.072)) - t * 1.45;
    float ph2 = dot(p.xz, vec2(-0.088, 0.064)) - t * 1.18;
    float ph3 = dot(p.xz, vec2(0.145, -0.095)) - t * 1.92;
    float ph4 = dot(p.xz, vec2(-0.210, 0.175)) - t * 2.35;
    float dy = sin(ph1) * 0.24 + sin(ph2) * 0.17 + sin(ph3) * 0.09 + sin(ph4) * 0.05;
    p.x += cos(ph1) * 0.14 - cos(ph2) * 0.11;
    p.z += cos(ph1) * 0.18 + cos(ph2) * 0.08;
    p.y += dy;
    vWorldPos = p;
    vCrest = clamp((dy + 0.12) * 1.65, 0.0, 1.0);
    gl_Position = uViewProj * vec4(p, 1.0);
}
)";

inline constexpr const char* kWaterFrag = R"(#version 300 es
precision highp float;
in vec3 vWorldPos;
in float vCrest;
uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uFogColor;
uniform float uTime;
uniform float uRain;
uniform mediump samplerCube uEnvMap;
out vec4 fragColor;

float waveHeight(vec2 p, float t, float rain) {
    float h = 0.0;
    // Cross-swell field + progressively finer capillary ripples; rain adds short, wind-skewed rings.
    h += sin(p.x * 0.16 + p.y * 0.12 - t * 1.75) * 0.34;
    h += cos(p.y * 0.24 - p.x * 0.18 - t * 1.42) * 0.26;
    h += sin((p.x + p.y * 1.25) * 0.48 + t * 2.45) * 0.14;
    h += cos((p.x * 1.35 - p.y) * 0.86 - t * 3.10) * 0.08;
    h += sin((p.x * 2.1 + p.y * 1.9) * 0.92 + t * 3.85) * 0.04;
    h += sin(p.x * 1.75 + p.y * 1.31 - t * 5.4) * (0.018 + 0.018 * clamp(rain, 0.0, 1.0));
    h += cos(p.x * 3.1 - p.y * 2.4 + t * 6.2) * (0.010 + 0.010 * clamp(rain, 0.0, 1.0));
    return h;
}

void main() {
    vec2 p = vWorldPos.xz;
    float dist = length(uCamPos - vWorldPos);
    // Analytic multi-octave normal attenuated gracefully with distance (ZERO horizon shimmer!)
    float eps = 0.35;
    float hC = waveHeight(p, uTime, uRain);
    float hX = waveHeight(p + vec2(eps, 0.0), uTime, uRain);
    float hZ = waveHeight(p + vec2(0.0, eps), uTime, uRain);
    float normFade = mix(0.24, 0.06, clamp((dist - 120.0) / 700.0, 0.0, 1.0));
    vec3 N = normalize(vec3((hC - hX) / eps * normFade, 1.0, (hC - hZ) / eps * normFade));
    vec3 V = normalize(uCamPos - vWorldPos);
    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);

    float ndv = max(dot(N, V), 0.001);
    float fres = 0.02 + 0.98 * pow(1.0 - ndv, 4.2);

    // Rich jewel-toned Bay of Algiers depth gradient: abyssal cobalt -> azure -> shallow emerald-turquoise!
    vec3 abyssSea   = vec3(0.004, 0.052, 0.21);
    vec3 midAzure   = vec3(0.008, 0.145, 0.36);
    vec3 shallowTur = vec3(0.014, 0.34,  0.47);
    float midT   = smoothstep(-820.0, -470.0, vWorldPos.z);
    float shoreT = smoothstep(-490.0, -360.0, vWorldPos.z);
    vec3 waterCol = mix(mix(abyssSea, midAzure, midT), shallowTur, shoreT);

    // Dual-layer sunlit shallow-water caustics near the corniche & harbor seawall!
    if (shoreT > 0.01) {
        float c1 = abs(sin(p.x * 0.62 + sin(p.y * 0.45 + uTime * 1.4)) * cos(p.y * 0.58 - uTime * 1.1));
        float c2 = abs(sin(p.x * 0.94 - uTime * 1.6) * cos((p.x + p.y) * 0.72 + uTime * 1.3));
        float caust = pow(clamp(1.0 - min(c1, c2), 0.0, 1.0), 4.0);
        waterCol += vec3(0.09, 0.28, 0.30) * caust * shoreT * (1.0 - clamp(dist / 450.0, 0.0, 1.0));
    }

    // Translucent emerald subsurface wave-crest scatter when looking toward the sun!
    float sss = pow(max(dot(V, -L + N * 0.4), 0.0), 3.0) * vCrest;
    waterCol += vec3(0.02, 0.32, 0.38) * uSunColor * sss * 0.24;

    // v11.0: Real sky cubemap reflection + warm horizon mirror + sharp dual-lobe Mediterranean sun glitter!
    vec3 R = reflect(-V, N);
    vec3 cubeSky = textureLod(uEnvMap, vec3(R.x, max(R.y, 0.015), R.z), 0.35).rgb * 3.0;
    vec3 skyRefl = mix(mix(uFogColor * 0.92, uSkyColor * 1.18, smoothstep(0.0, 0.55, max(R.y, 0.0))), cubeSky * 0.72, 0.68);
    vec3 col = mix(waterCol, skyRefl, clamp(fres * 0.86 + 0.06, 0.0, 0.92));
    col += uSunColor * (pow(max(dot(N, H), 0.0), 320.0) * 2.15 + pow(max(dot(N, H), 0.0), 48.0) * 0.14);

    // Subtle wind whitecaps on open sea swells + lacy layered shoreline breaking foam!
    float cap = smoothstep(0.76, 0.98, vCrest) * smoothstep(0.32, 0.68, hC + 0.3) * (1.0 - clamp(dist / 650.0, 0.0, 1.0));
    float surfWave = 0.5 + 0.5 * sin(vWorldPos.z * 0.62 - uTime * 3.1 + sin(p.x * 0.19) * 1.8);
    float foamDetail = 0.5 + 0.5 * sin(p.x * 1.10 + sin(p.y * 0.62 + uTime * 1.35) * 1.8)
                                  * cos(p.y * 1.34 - uTime * 1.16);
    float shoreBand = smoothstep(-405.0, -388.0, vWorldPos.z) * (1.0 - smoothstep(-372.0, -359.0, vWorldPos.z));
    float shoreFoam = shoreBand * smoothstep(0.26, 0.78, surfWave) * smoothstep(0.22, 0.76, foamDetail);
    float rainFoam = clamp(uRain, 0.0, 1.0) * smoothstep(0.72, 0.96, vCrest) * 0.12;
    float foamAmt = clamp(shoreFoam * 0.70 + cap * 0.24 + rainFoam, 0.0, 0.78);
    vec3 foamColor = mix(vec3(0.78, 0.89, 0.94), vec3(0.62, 0.73, 0.82), clamp(uRain, 0.0, 1.0) * 0.32);
    col = mix(col, foamColor, foamAmt);

    float fogT = clamp((dist - 460.0) / 1780.0, 0.0, 0.82);
    col = mix(col, uFogColor, fogT);
    fragColor = vec4(pow(clamp(col, 0.0, 0.96), vec3(1.0 / 2.2)), 0.97);
}
)";

// ============================================================================
// 5. VOLUMETRIC SOFT 3D SMOKE / FLAME / SPARK / HALO BILLBOARD SHADER
// ============================================================================
inline constexpr const char* kParticleVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec2 aQuad;
uniform mat4 uViewProj;
uniform vec3 uCamRight;
uniform vec3 uCamUp;
uniform vec3 uWorldPos;
uniform float uSize;
uniform float uRot;
out vec2 vUV;
void main() {
    float c = cos(uRot), s = sin(uRot);
    vec2 r = vec2(aQuad.x * c - aQuad.y * s, aQuad.x * s + aQuad.y * c);
    vec3 wp = uWorldPos + (uCamRight * r.x + uCamUp * r.y) * uSize;
    vUV = aQuad;
    gl_Position = uViewProj * vec4(wp, 1.0);
}
)";

inline constexpr const char* kParticleFrag = R"(#version 300 es
precision highp float;
in vec2 vUV;
uniform vec4 uColor;
uniform float uSoftness;
out vec4 fragColor;
void main() {
    float r = length(vUV);
    if (r >= 1.0) discard;
    float falloff = pow(1.0 - r * r, max(uSoftness, 0.5));
    // Subtle swirling noise inside 3D cigarette smoke wisps
    float wisp = 0.80 + 0.20 * sin(vUV.x * 4.5 + vUV.y * 3.8);
    fragColor = vec4(uColor.rgb, uColor.a * falloff * wisp);
}
)";

} // namespace ElBahdja::Android::Shaders
