#pragma once

namespace ElBahdja::Android::Shaders
{

// ============================================================================
// 1. SHADOW MAP PASS (Universal RGBA8 16-bit depth packing — zero GPU quirks!)
// ============================================================================
inline constexpr const char* kShadowVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
uniform mat4 uLightMVP;
out float vDepth;
void main() {
    vec4 clip = uLightMVP * vec4(aPos, 1.0);
    gl_Position = clip;
    vDepth = clip.z * 0.5 + 0.5;
}
)";

inline constexpr const char* kShadowFrag = R"(#version 300 es
precision highp float;
in float vDepth;
out vec4 fragColor;
void main() {
    float d = clamp(vDepth, 0.0, 1.0);
    float hi = floor(d * 255.0) / 255.0;
    float lo = fract(d * 255.0);
    fragColor = vec4(hi, lo, 0.0, 1.0);
}
)";

// ============================================================================
// 2. MAIN AAA MEDITERRANEAN PBR + TRIPLANAR + MICRO-BUMP + 13-TAP SOFT SHADOWS
//    + STRICT ANTI-WHITEOUT FILMIC ACES COLOR GRADING SHADER
// ============================================================================
inline constexpr const char* kPbrVert = R"(#version 300 es
precision highp float;

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;

uniform mat4 uModel;
uniform mat4 uViewProj;
uniform mat4 uLightVP;
uniform vec2 uUVScale;

out vec3 vWorldPos;
out vec3 vLocalPos;
out vec3 vWorldNormal;
out vec2 vUV;
out vec4 vColor;
out vec4 vLightSpace;

void main() {
    vec4 wp = uModel * vec4(aPos, 1.0);
    vWorldPos = wp.xyz;
    vLocalPos = aPos;
    mat3 nmat = mat3(uModel);
    vWorldNormal = normalize(nmat * aNormal);
    vUV = aUV * uUVScale;
    vColor = aColor;
    vLightSpace = uLightVP * wp;
    gl_Position = uViewProj * wp;
}
)";

inline constexpr const char* kPbrFrag = R"(#version 300 es
precision highp float;

in vec3 vWorldPos;
in vec3 vLocalPos;
in vec3 vWorldNormal;
in vec2 vUV;
in vec4 vColor;
in vec4 vLightSpace;

uniform vec4 uBaseColor;     // linear RGB + alpha
uniform vec3 uEmissive;      // linear HDR RGB
uniform float uMetallic;
uniform float uRoughness;
uniform float uClearcoat;    // 0..1 car enamel shine
uniform float uHasTex;       // 0 or 1
uniform float uTriplanar;    // 0 = mesh UV, >0 = world-space triplanar tile frequency (1/meters)
uniform float uMatKind;      // 0=std, 1=travertine, 2=plaster, 3=asphalt, 4=glass, 5=carPaint, 6=foliage
uniform float uBumpStrength; // derivative relief strength
uniform float uUseShadow;    // 0 or 1
uniform float uShadowTexel;  // 1.0 / shadowSize
uniform float uNightFactor;  // 0=day, 1=night
uniform float uTime;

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

// Dynamic point lights: (xyz = worldPos, w = radius)
uniform vec4 uPointLight0PosR;
uniform vec3 uPointLight0Col;
uniform vec4 uPointLight1PosR;
uniform vec3 uPointLight1Col;
uniform vec4 uPointLight2PosR;
uniform vec3 uPointLight2Col;

uniform sampler2D uAlbedoTex;
uniform sampler2D uShadowMap;

out vec4 fragColor;

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float unpackDepth(vec2 rg) {
    return rg.x + rg.y / 255.0;
}

// Deterministic 9-tap Gaussian-weighted bilinear PCF shadow filter (ZERO shimmering grain noise!)
float calcShadow(vec4 ls, float ndl) {
    if (uUseShadow < 0.5) return 1.0;
    vec3 proj = ls.xyz / ls.w;
    proj = proj * 0.5 + 0.5;
    if (proj.x <= 0.01 || proj.x >= 0.99 || proj.y <= 0.01 || proj.y >= 0.99 || proj.z >= 0.995) {
        return 1.0;
    }
    float edgeDist = min(min(proj.x, 1.0 - proj.x), min(proj.y, 1.0 - proj.y));
    float edgeFade = smoothstep(0.01, 0.12, edgeDist);

    // Smooth slope-scaled bias kills shadow acne without peter-panning
    float bias = clamp(0.0014 * sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.22), 0.00055, 0.0028);

    float occ = 0.0;
    float r = uShadowTexel * 1.15;
    // Fixed 3x3 tent kernel [1 2 1; 2 4 2; 1 2 1] / 16 — 100% temporally stable during movement!
    for (int oy = -1; oy <= 1; ++oy) {
        float wy = (oy == 0) ? 2.0 : 1.0;
        for (int ox = -1; ox <= 1; ++ox) {
            float wx = (ox == 0) ? 2.0 : 1.0;
            vec2 uv = proj.xy + vec2(float(ox), float(oy)) * r;
            float d = unpackDepth(texture(uShadowMap, uv).rg);
            occ += ((proj.z - bias > d) ? 0.0 : 1.0) * (wx * wy);
        }
    }
    return mix(1.0, occ * 0.0625, edgeFade);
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

// Anti-whiteout Filmic ACES with warm shoulder compression & crisp contrast
vec3 filmicGrade(vec3 hdr, float exposure, float vibrance) {
    vec3 x = max(hdr * exposure, vec3(0.0));
    // Soft highlight rolloff prevents any bright sunlit stone from blowing out to flat #FFFFFF!
    float peak = max(x.r, max(x.g, x.b));
    if (peak > 1.35) {
        float comp = 1.35 + (peak - 1.35) / (1.0 + (peak - 1.35) * 0.85);
        x *= comp / peak;
    }
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    vec3 mapped = clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 0.975);

    // Rich Mediterranean vibrance (protects already-saturated colors from clipping!)
    float luma = dot(mapped, vec3(0.2126, 0.7152, 0.0722));
    float maxC = max(mapped.r, max(mapped.g, mapped.b));
    float minC = min(mapped.r, min(mapped.g, mapped.b));
    float sat = maxC - minC;
    float boost = mix(vibrance, 1.0 + (vibrance - 1.0) * 0.45, clamp(sat * 1.4, 0.0, 1.0));
    mapped = clamp(mix(vec3(luma), mapped, boost), 0.0, 0.975);

    // Subtle S-curve punchy midtone contrast
    mapped = pow(mapped, vec3(1.0 / 2.2));
    mapped = clamp(mapped * mapped * (3.0 - 2.0 * mapped) * 0.16 + mapped * 0.84, 0.0, 0.965);
    return mapped;
}

void main() {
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
    float alpha = uBaseColor.a * vColor.a * tex.a;
    if (alpha < 0.02) discard;

    // Subtle procedural world-space variation breaks up uniformity on EVERY surface
    float macroN = sin(vWorldPos.x * 0.11 + cos(vWorldPos.z * 0.09)) *
                   cos(vWorldPos.y * 0.14 - sin(vWorldPos.x * 0.07));
    float microH = dot(tex.rgb, vec3(0.299, 0.587, 0.114));

    float rough = clamp(uRoughness, 0.05, 1.0);
    float metal = uMetallic;
    vec3 emissive = uEmissive;

    // Material-class micro-detail & anti-whiteout richness
    if (uMatKind > 0.5 && uMatKind < 1.5) {
        // 1: Maqam Travertine / Architectural Concrete — crisp weathered panel variance + height AO
        float joint = smoothstep(0.08, 0.0, abs(fract(vWorldPos.y * 0.23) - 0.5) * 2.0);
        albedo *= (0.90 + 0.10 * macroN) * (1.0 - joint * 0.24);
        rough = clamp(rough + (1.0 - microH) * 0.18, 0.45, 0.96);
    } else if (uMatKind > 1.5 && uMatKind < 2.5) {
        // 2: Algiers Warm Limestone / Plaster — coastal ochre patina + ground base AO darkening
        float baseAO = smoothstep(0.0, 2.2, max(vLocalPos.y, 0.0));
        albedo *= (0.86 + 0.14 * baseAO) * (0.92 + 0.08 * macroN);
        rough = clamp(rough + (0.5 - microH) * 0.22, 0.55, 0.96);
    } else if (uMatKind > 2.5 && uMatKind < 3.5) {
        // 3: Algiers Dark Charcoal Asphalt — realistic gravel micro-sheen & tire path contrast
        float tireTrack = 0.88 + 0.12 * cos(vUV.x * 6.28318);
        albedo *= tireTrack * (0.92 + 0.08 * macroN);
        rough = clamp(mix(0.62, 0.92, 1.0 - microH * 0.65), 0.48, 0.95);
    } else if (uMatKind > 3.5 && uMatKind < 4.5) {
        // 4: Architectural Glass Windows — deep interior depth + warm lit Algiers homes at dusk/night!
        vec2 winCell = floor(vWorldPos.xz * 0.35 + vec2(0.0, vWorldPos.y * 0.28));
        float litSeed = hash12(winCell + floor(vWorldPos.y * 0.31));
        float litMask = step(0.42, litSeed) * smoothstep(0.08, 0.85, uNightFactor);
        vec3 warmLamp = mix(vec3(1.15, 0.72, 0.26), vec3(0.95, 0.86, 0.64), hash12(winCell * 2.1));
        emissive += warmLamp * litMask * (0.65 + 0.55 * litSeed);
        rough = 0.08;
        metal = 0.22;
    } else if (uMatKind > 4.5 && uMatKind < 5.5) {
        // 5: Automotive Metallic Clearcoat (TMAX 560 & Algerian Cars) — silky smooth ceramic metallic, ZERO pixel sparkle!
        rough = clamp(rough * 0.90, 0.08, 0.42);
    } else if (uMatKind > 6.5) {
        // 7: Crisp Printed Algerian Billboards, Road Signs, License Plates & Lacoste Logo Patch!
        // Preserves full sharp photographic clarity & gentle floodlight glow at night
        emissive += albedo * mix(0.08, 0.62, uNightFactor);
        rough = 0.34;
    } else {
        // 0 & 6: Subtle non-flat micro-grain so ZERO surface ever looks like flat untextured plastic
        albedo *= (0.96 + 0.04 * macroN);
    }

    // Clamp max non-emissive stone/wall reflectance to prevent glaring white washout (keep signs/logos vibrant!)
    if (uMatKind < 6.5) {
        albedo = min(albedo, vec3(0.70, 0.68, 0.64));
    }

    vec3 V = normalize(uCamPos - vWorldPos);
    float geomNdv = max(dot(geomN, V), 0.0);

    // Anti-shimmer screen-space derivative bump mapping (clamped & faded at grazing angles / distance!)
    vec3 N = geomN;
    if (uHasTex > 0.5 && uBumpStrength > 0.001 && uMatKind < 6.5) {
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
            float maxGrad = absDet * 0.85;
            if (gradLen > maxGrad) surfGrad *= (maxGrad / max(gradLen, 1e-6));
            float distFade = (1.0 - smoothstep(26.0, 130.0, length(uCamPos - vWorldPos)))
                           * smoothstep(0.14, 0.48, geomNdv);
            N = normalize(absDet * geomN - uBumpStrength * distFade * surfGrad);
        }
    }

    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);

    float ndl = max(dot(N, L), 0.0);
    float ndv = max(dot(N, V), 0.001);
    float ndh = max(dot(N, H), 0.0);
    float hdv = max(dot(H, V), 0.0);

    // Cook-Torrance GGX specular BRDF
    float a2 = rough * rough;
    a2 = a2 * a2;
    float denom = ndh * ndh * (a2 - 1.0) + 1.0;
    float D = a2 / (3.14159265 * denom * denom + 1e-4);

    vec3 F0 = mix(vec3(0.04), albedo, metal);
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - hdv, 5.0);
    float k = (rough + 1.0) * (rough + 1.0) * 0.125;
    float G = (ndv / (ndv * (1.0 - k) + k)) * (ndl / (ndl * (1.0 - k) + k));
    vec3 spec = (D * F * G) / (4.0 * ndv * ndl + 0.001);

    // Dual-lobe crisp clearcoat & Mediterranean horizon reflection band on cars/TMAX/glass!
    vec3 R = reflect(-V, N);
    if (uClearcoat > 0.01) {
        float ccSpec = pow(ndh, 148.0) * uClearcoat * 0.92;
        float fresRim = pow(1.0 - ndv, 3.4) * uClearcoat;
        float horBand = smoothstep(-0.08, 0.04, R.y) * (1.0 - smoothstep(0.04, 0.34, R.y));
        spec += vec3(ccSpec) + uSkyColor * fresRim * 0.48 + vec3(0.98, 0.91, 0.76) * horBand * fresRim * 0.46;
    }

    vec3 kD = (vec3(1.0) - F) * (1.0 - metal);
    float shadow = (ndl > 0.001) ? calcShadow(vLightSpace, max(dot(geomN, L), 0.0)) : 0.0;
    // Deep crisp Mediterranean shadow contrast (cool ambient fills shadow, never washes out!)
    vec3 direct = (kD * albedo / 3.14159265 + spec) * uSunColor * ndl * mix(0.08, 1.0, shadow);

    // Backlit palm foliage translucency
    if (uMatKind > 5.5) {
        float backLit = pow(max(dot(-L, V), 0.0), 3.0) * 0.38;
        direct += albedo * vec3(1.1, 1.35, 0.45) * uSunColor * backLit * 0.32;
    }

    // Energy-conserving hemisphere GI with subtle crevice AO (prevents flat white shadows!)
    float hemi = N.y * 0.5 + 0.5;
    float cavityAO = mix(0.68, 1.0, clamp(microH * 0.55 + 0.45, 0.0, 1.0));
    float shadowTint = mix(0.76, 1.0, shadow);
    vec3 envDiff = mix(uBounceColor, uSkyColor, hemi) * cavityAO * shadowTint;
    vec3 ambient = albedo * envDiff * (1.0 - metal * 0.58);

    // Metallic / glass sharp environment reflection
    float skyRef = smoothstep(-0.15, 0.65, R.y);
    vec3 envSpecCol = mix(uBounceColor * 0.75, uSkyColor * 1.65, skyRef);
    ambient += envSpecCol * F0 * (1.0 - rough * 0.80) * (0.68 + uClearcoat * 0.35);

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

    // Distant rich Mediterranean aerial haze (starts FAR away at 360m+, NEVER milky white!)
    float camDist = length(uCamPos - vWorldPos);
    float fogT = clamp((camDist - uFogStart) / max(uFogEnd - uFogStart, 1.0), 0.0, 1.0);
    fogT = fogT * fogT * 0.78;
    color = mix(color, uFogColor, fogT);

    // Anti-whiteout Filmic ACES + deep vibrant Algiers saturation + contrast
    vec3 outCol = filmicGrade(color, uExposure, uVibrance);
    fragColor = vec4(outCol, alpha);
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

out vec3 vWorldPos;
out vec3 vWorldNormal;
out vec4 vSplat;
out vec4 vLightSpace;

void main() {
    vWorldPos = aPos;
    vWorldNormal = normalize(aNormal);
    vSplat = aSplat;
    vLightSpace = uLightVP * vec4(aPos, 1.0);
    gl_Position = uViewProj * vec4(aPos, 1.0);
}
)";

inline constexpr const char* kTerrainFrag = R"(#version 300 es
precision highp float;
in vec3 vWorldPos;
in vec3 vWorldNormal;
in vec4 vSplat;
in vec4 vLightSpace;

uniform sampler2D uTexPlaza;      // TEX_PLAZA_GRANITE
uniform sampler2D uTexGrass;      // TEX_MED_GRASS
uniform sampler2D uTexRock;       // TEX_LIMESTONE
uniform sampler2D uTexAsphalt;    // TEX_ASPHALT
uniform sampler2D uShadowMap;

uniform float uUseShadow;
uniform float uShadowTexel;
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

float unpackDepth(vec2 rg) {
    return rg.x + rg.y / 255.0;
}

float calcShadow(vec4 ls, float ndl) {
    if (uUseShadow < 0.5) return 1.0;
    vec3 proj = ls.xyz / ls.w;
    proj = proj * 0.5 + 0.5;
    if (proj.x <= 0.01 || proj.x >= 0.99 || proj.y <= 0.01 || proj.y >= 0.99 || proj.z >= 0.995) {
        return 1.0;
    }
    float edgeDist = min(min(proj.x, 1.0 - proj.x), min(proj.y, 1.0 - proj.y));
    float edgeFade = smoothstep(0.01, 0.12, edgeDist);
    float bias = clamp(0.0014 * sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.22), 0.00055, 0.0028);
    float occ = 0.0;
    float r = uShadowTexel * 1.15;
    for (int oy = -1; oy <= 1; ++oy) {
        float wy = (oy == 0) ? 2.0 : 1.0;
        for (int ox = -1; ox <= 1; ++ox) {
            float wx = (ox == 0) ? 2.0 : 1.0;
            float d = unpackDepth(texture(uShadowMap, proj.xy + vec2(float(ox), float(oy)) * r).rg);
            occ += ((proj.z - bias > d) ? 0.0 : 1.0) * (wx * wy);
        }
    }
    return mix(1.0, occ * 0.0625, edgeFade);
}

vec3 filmicGrade(vec3 hdr, float exposure, float vibrance) {
    vec3 x = max(hdr * exposure, vec3(0.0));
    float peak = max(x.r, max(x.g, x.b));
    if (peak > 1.35) {
        float comp = 1.35 + (peak - 1.35) / (1.0 + (peak - 1.35) * 0.85);
        x *= comp / peak;
    }
    const float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    vec3 m = clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 0.975);
    float luma = dot(m, vec3(0.2126, 0.7152, 0.0722));
    float sat = max(m.r, max(m.g, m.b)) - min(m.r, min(m.g, m.b));
    float boost = mix(vibrance, 1.0 + (vibrance - 1.0) * 0.45, clamp(sat * 1.4, 0.0, 1.0));
    m = clamp(mix(vec3(luma), m, boost), 0.0, 0.975);
    m = pow(m, vec3(1.0 / 2.2));
    return clamp(m * m * (3.0 - 2.0 * m) * 0.16 + m * 0.84, 0.0, 0.96);
}

void main() {
    vec3 geomN = normalize(vWorldNormal);
    vec2 wp = vWorldPos.xz;

    // Dual-scale sampling eliminates tiling repetition from close-up AND high altitude!
    vec3 tPlaza = mix(texture(uTexPlaza, wp * 0.16).rgb, texture(uTexPlaza, wp * 0.042).rgb, 0.25);
    vec3 tGrass = mix(texture(uTexGrass, wp * 0.18).rgb, texture(uTexGrass, wp * 0.035 + 0.37).rgb, 0.38);
    vec3 tRock  = mix(texture(uTexRock,  wp * 0.11).rgb, texture(uTexRock,  wp * 0.028 + 0.19).rgb, 0.35);
    vec3 tAsph  = texture(uTexAsphalt, wp * 0.20).rgb;

    // Rich tint balance (deep dark-emerald grass, warm slate-granite plaza, warm sandstone coastal cliffs!)
    tPlaza *= vec3(0.86, 0.85, 0.83);
    tGrass *= vec3(0.76, 1.08, 0.68);
    tRock  *= vec3(0.76, 0.68, 0.54);
    tAsph  *= vec3(0.74, 0.76, 0.80);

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
    srgbCol = mix(srgbCol, vec3(0.66, 0.56, 0.39) * (0.85 + 0.3 * tRock.r), clamp(sandMask * 0.72, 0.0, 0.72));

    // Distant lush Bouzareah/Sahel macro tonal variation
    float macro = 0.86 + 0.14 * sin(wp.x * 0.017 + cos(wp.y * 0.013)) * cos(wp.y * 0.019);
    srgbCol *= macro;

    vec3 albedo = min(pow(max(srgbCol, vec3(0.0)), vec3(2.2)), vec3(0.56, 0.55, 0.52));
    float microH = dot(srgbCol, vec3(0.299, 0.587, 0.114));

    vec3 V = normalize(uCamPos - vWorldPos);
    float geomNdv = max(dot(geomN, V), 0.0);

    // Anti-shimmer derivative micro-bump (clamped & faded at grazing angles / distance!)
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
        float maxGrad = absDet * 0.72;
        if (gradLen > maxGrad) surfGrad *= (maxGrad / max(gradLen, 1e-6));
        float distFade = (1.0 - smoothstep(22.0, 115.0, length(uCamPos - vWorldPos)))
                       * smoothstep(0.16, 0.50, geomNdv);
        N = normalize(absDet * geomN - 0.36 * distFade * surfGrad);
    }

    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);
    float ndl = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), mix(14.0, 44.0, w.r)) * mix(0.03, 0.14, w.r);

    float shadow = (ndl > 0.001) ? calcShadow(vLightSpace, max(dot(geomN, L), 0.0)) : 0.0;
    vec3 direct = (albedo / 3.14159265 + vec3(spec)) * uSunColor * ndl * mix(0.08, 1.0, shadow);

    float hemi = N.y * 0.5 + 0.5;
    float cavity = mix(0.70, 1.0, clamp(microH * 0.65 + 0.35, 0.0, 1.0));
    vec3 ambient = albedo * mix(uBounceColor, uSkyColor, hemi) * cavity * mix(0.78, 1.0, shadow);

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
    float camDist = length(uCamPos - vWorldPos);
    float fogT = clamp((camDist - uFogStart) / max(uFogEnd - uFogStart, 1.0), 0.0, 1.0);
    color = mix(color, uFogColor, fogT * fogT * 0.78);

    fragColor = vec4(filmicGrade(color, uExposure, uVibrance), 1.0);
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

float fbm(vec2 p) {
    float v = 0.0;
    v += 0.50 * noise2(p); p *= 2.04;
    v += 0.27 * noise2(p); p *= 2.02;
    v += 0.14 * noise2(p); p *= 2.01;
    v += 0.07 * noise2(p);
    return v;
}

void main() {
    vec3 dir = normalize(uCamFwd + vNDC.x * uAspect * uTanHalfFov * uCamRight + vNDC.y * uTanHalfFov * uCamUp);
    float elev = clamp(dir.y, 0.0, 1.0);
    vec3 L = normalize(uSunDir);
    float sunCos = max(dot(dir, L), 0.0);
    float sunsetBand = clamp(1.0 - abs(L.y - 0.16) * 3.2, 0.0, 1.0) * (1.0 - uNightFactor * 0.7);

    // Physical Rayleigh-inspired deep sapphire zenith -> vivid cerulean mid -> warm coastal horizon
    vec3 midSky = mix(uHorizonCol, uZenithCol, 0.48);
    vec3 sky = mix(uHorizonCol, midSky, smoothstep(0.0, 0.24, elev));
    sky = mix(sky, uZenithCol, pow(elev, 0.56));
    // Golden-violet Mediterranean sunset horizon ribbon
    vec3 sunsetGlow = mix(vec3(0.95, 0.42, 0.16), vec3(0.46, 0.22, 0.48), smoothstep(0.02, 0.26, elev));
    sky = mix(sky, sky + sunsetGlow * (0.28 + 0.52 * pow(sunCos, 2.2)), sunsetBand * (1.0 - smoothstep(0.0, 0.42, elev)));

    // Henyey-Greenstein Mie forward sun scattering + razor-sharp golden solar disc
    float mieG = 0.78;
    float miePhase = (1.0 - mieG * mieG) / (4.0 * 3.14159 * pow(max(1.0 + mieG * mieG - 2.0 * mieG * sunCos, 0.02), 1.5));
    sky += uSunDiscCol * (min(miePhase, 3.2) * 0.11 + pow(sunCos, 160.0) * 0.55) * (1.0 - uNightFactor * 0.85);
    sky += uSunDiscCol * smoothstep(0.9989, 0.9997, sunCos) * 2.10 * (1.0 - uNightFactor);

    // High-altitude silky Mediterranean cirrus wisps (sharp & delicate!)
    if (dir.y > 0.04) {
        vec2 cuv = dir.xz / (dir.y + 0.16) * 0.85 + vec2(uTime * 0.0022, uTime * 0.0011);
        float ci = fbm(cuv * vec2(1.0, 2.4) + vec2(fbm(cuv * 1.4) * 0.8, 0.0));
        float ciMask = smoothstep(0.60, 0.84, ci) * smoothstep(0.04, 0.22, dir.y) * (1.0 - smoothstep(0.55, 0.96, dir.y));
        vec3 ciCol = mix(vec3(0.84, 0.89, 0.96), vec3(0.16, 0.22, 0.36), uNightFactor);
        ciCol = mix(ciCol, uSunDiscCol, sunsetBand * 0.65);
        sky = mix(sky, ciCol, ciMask * 0.28);
    }

    // Dual-lit volumetric Mediterranean cumulus clouds with crisp silver sun-lining!
    if (dir.y > 0.05) {
        vec2 uv = dir.xz / (dir.y + 0.21) * 1.45 + vec2(uTime * 0.0052, -uTime * 0.0024);
        float warp = fbm(uv * 0.65 + 3.1);
        float c = fbm(uv + vec2(warp * 0.32, -warp * 0.22));
        float cShade = fbm(uv + vec2(warp * 0.32, -warp * 0.22) - L.xz * 0.14);
        float cloudMask = smoothstep(0.55, 0.77, c) * smoothstep(0.05, 0.24, dir.y);
        float rim = smoothstep(0.54, 0.64, c) * (1.0 - smoothstep(0.64, 0.78, c)) * pow(sunCos, 4.0);
        vec3 litCloud  = mix(vec3(0.86, 0.89, 0.94), vec3(0.13, 0.19, 0.32), uNightFactor);
        vec3 darkCloud = mix(vec3(0.28, 0.41, 0.60), vec3(0.04, 0.07, 0.15), uNightFactor);
        litCloud = mix(litCloud, uSunDiscCol * 0.95, clamp(pow(sunCos, 2.5) * 0.45 + sunsetBand * 0.48, 0.0, 0.85));
        float lightAmt = clamp((c - cShade) * 2.8 + 0.56, 0.0, 1.0);
        vec3 cloudCol = mix(darkCloud, litCloud, lightAmt) + uSunDiscCol * rim * 0.75 * (1.0 - uNightFactor);
        sky = mix(sky, cloudCol, cloudMask * 0.58);
    }

    // Crisp luminous moon + multi-magnitude twinkling stars over Algiers Bay at night!
    if (uNightFactor > 0.15 && dir.y > 0.03) {
        vec3 moonDir = normalize(vec3(-0.42, 0.52, -0.74));
        float moonCos = max(dot(dir, moonDir), 0.0);
        float moonDisc = smoothstep(0.9990, 0.9995, moonCos);
        float moonHalo = pow(moonCos, 48.0) * 0.22 + pow(moonCos, 8.0) * 0.04;
        sky += vec3(0.84, 0.90, 1.0) * (moonDisc * 1.45 + moonHalo) * uNightFactor;

        vec2 sg = floor(dir.xz / (dir.y + 0.28) * 190.0);
        float st = hash21(sg);
        if (st > 0.992) {
            float tw = 0.60 + 0.40 * sin(uTime * 2.8 + st * 120.0);
            float mag = mix(0.45, 1.25, fract(st * 137.5));
            sky += vec3(0.88, 0.94, 1.0) * tw * mag * uNightFactor * smoothstep(0.04, 0.28, dir.y);
        }
    }

    // Below horizon: deep sapphire Mediterranean sea backdrop (NEVER blank white void!)
    if (dir.y < 0.0) {
        vec3 seaDeep = mix(vec3(0.012, 0.11, 0.30), vec3(0.008, 0.022, 0.075), uNightFactor);
        sky = mix(uHorizonCol * 0.74, seaDeep, clamp(-dir.y * 5.8, 0.0, 1.0));
    }

    // Subtle 8-bit dither eliminates concentric sky gradient banding on mobile OLED screens
    float dither = (hash21(gl_FragCoord.xy) - 0.5) / 255.0;
    vec3 outSky = clamp(pow(clamp(sky, 0.0, 0.96), vec3(1.0 / 2.2)) + vec3(dither), 0.0, 0.96);
    fragColor = vec4(outSky, 1.0);
}
)";

// ============================================================================
// 4. JEWEL SAPPHIRE & TURQUOISE BAY OF ALGIERS WATER SHADER
// ============================================================================
inline constexpr const char* kWaterVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
uniform mat4 uViewProj;
uniform float uTime;
out vec3 vWorldPos;
void main() {
    vec3 p = aPos;
    p.y += sin(p.x * 0.08 + uTime * 1.45) * 0.16 + cos(p.z * 0.10 - uTime * 1.15) * 0.13;
    vWorldPos = p;
    gl_Position = uViewProj * vec4(p, 1.0);
}
)";

inline constexpr const char* kWaterFrag = R"(#version 300 es
precision highp float;
in vec3 vWorldPos;
uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uFogColor;
uniform float uTime;
out vec4 fragColor;

void main() {
    vec2 p = vWorldPos.xz;
    float w1 = sin(p.x * 0.17 + uTime * 1.85 + cos(p.y * 0.13));
    float w2 = cos(p.y * 0.22 - uTime * 1.45 + sin(p.x * 0.16));
    float w3 = sin((p.x + p.y) * 0.42 + uTime * 2.6);
    float w4 = cos((p.x - p.y * 1.3) * 0.78 - uTime * 3.1);
    vec3 N = normalize(vec3((w1 + w3 * 0.45 + w4 * 0.22) * 0.10, 1.0, (w2 - w3 * 0.45 + w4 * 0.18) * 0.10));
    vec3 V = normalize(uCamPos - vWorldPos);
    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);

    float fres = pow(1.0 - max(dot(N, V), 0.0), 3.4);
    vec3 deepSea = vec3(0.008, 0.085, 0.28);
    vec3 turqSea = vec3(0.012, 0.26, 0.44);
    float shoreT = smoothstep(-560.0, -365.0, vWorldPos.z);
    vec3 base = mix(deepSea, turqSea, shoreT);
    vec3 col = mix(base, uSkyColor * 0.92, clamp(fres * 0.68 + 0.10, 0.0, 0.84));
    // Crisp golden Mediterranean sun sparkle ribbon
    col += uSunColor * (pow(max(dot(N, H), 0.0), 220.0) * 1.45 + pow(max(dot(N, H), 0.0), 36.0) * 0.08);

    // Subtle sea foam along shoreline seawall
    float foam = smoothstep(-392.0, -374.0, vWorldPos.z) * (0.45 + 0.55 * sin(p.x * 0.26 + uTime * 2.3));
    col = mix(col, vec3(0.56, 0.74, 0.84), clamp(foam * 0.45, 0.0, 0.48));

    float dist = length(uCamPos - vWorldPos);
    float fogT = clamp((dist - 420.0) / 1700.0, 0.0, 0.82);
    col = mix(col, uFogColor, fogT);
    fragColor = vec4(pow(clamp(col, 0.0, 0.94), vec3(1.0 / 2.2)), 0.96);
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
