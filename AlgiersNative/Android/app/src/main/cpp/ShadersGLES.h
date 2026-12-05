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
// 2. MAIN VIVID MEDITERRANEAN PBR + PCF SHADOWS + ACES FILMIC SHADER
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
out vec3 vWorldNormal;
out vec2 vUV;
out vec4 vColor;
out vec4 vLightSpace;

void main() {
    vec4 wp = uModel * vec4(aPos, 1.0);
    vWorldPos = wp.xyz;
    // Uniform/mildly-scaled model matrix normal transform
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
uniform float uUseShadow;    // 0 or 1
uniform float uShadowTexel;  // 1.0 / shadowSize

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

uniform sampler2D uAlbedoTex;
uniform sampler2D uShadowMap;

out vec4 fragColor;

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
    // Smooth fade out near shadow frustum edges
    float edgeDist = min(min(proj.x, 1.0 - proj.x), min(proj.y, 1.0 - proj.y));
    float edgeFade = smoothstep(0.01, 0.12, edgeDist);

    float bias = max(0.0022 * (1.0 - ndl), 0.0009);
    float occ = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float d = unpackDepth(texture(uShadowMap, proj.xy + vec2(float(x), float(y)) * uShadowTexel).rg);
            occ += (proj.z - bias > d) ? 0.0 : 1.0;
        }
    }
    return mix(1.0, occ / 9.0, edgeFade);
}

vec3 acesTone(vec3 x) {
    x = max(x, vec3(0.0));
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec4 tex = (uHasTex > 0.5) ? texture(uAlbedoTex, vUV) : vec4(1.0);
    // sRGB -> linear on sampled texture
    vec3 texLin = pow(max(tex.rgb, vec3(0.0)), vec3(2.2));
    vec3 albedo = uBaseColor.rgb * vColor.rgb * texLin;
    float alpha = uBaseColor.a * vColor.a * tex.a;
    if (alpha < 0.02) discard;

    vec3 N = normalize(gl_FrontFacing ? vWorldNormal : -vWorldNormal);
    vec3 V = normalize(uCamPos - vWorldPos);
    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);

    float ndl = max(dot(N, L), 0.0);
    float ndv = max(dot(N, V), 0.001);
    float ndh = max(dot(N, H), 0.0);
    float hdv = max(dot(H, V), 0.0);

    // Cook-Torrance GGX approximation
    float rough = clamp(uRoughness, 0.05, 1.0);
    float a2 = rough * rough;
    a2 = a2 * a2;
    float denom = ndh * ndh * (a2 - 1.0) + 1.0;
    float D = a2 / (3.14159265 * denom * denom + 1e-4);

    vec3 F0 = mix(vec3(0.04), albedo, uMetallic);
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - hdv, 5.0);
    float k = (rough + 1.0) * (rough + 1.0) * 0.125;
    float G = (ndv / (ndv * (1.0 - k) + k)) * (ndl / (ndl * (1.0 - k) + k));
    vec3 spec = (D * F * G) / (4.0 * ndv * ndl + 0.001);

    // Optional second clearcoat glossy lobe (authentic vivid Algiers cars & TMAX fairings!)
    if (uClearcoat > 0.01) {
        float ccSpec = pow(ndh, 96.0) * uClearcoat * 0.65;
        float fresnelRim = pow(1.0 - ndv, 4.0) * uClearcoat * 0.25;
        spec += vec3(ccSpec) + uSkyColor * fresnelRim * 0.22;
    }

    vec3 kD = (vec3(1.0) - F) * (1.0 - uMetallic);
    float shadow = (ndl > 0.001) ? calcShadow(vLightSpace, ndl) : 1.0;
    vec3 direct = (kD * albedo / 3.14159265 + spec) * uSunColor * ndl * mix(0.28, 1.0, shadow);

    // Crisp Mediterranean hemisphere GI + fake sky reflection for metals/glass
    float hemi = N.y * 0.5 + 0.5;
    vec3 ambient = albedo * mix(uBounceColor, uSkyColor, hemi) * (1.0 - uMetallic * 0.45);
    vec3 R = reflect(-V, N);
    float skyRef = smoothstep(-0.2, 0.7, R.y);
    ambient += mix(uBounceColor, uSkyColor * 1.35, skyRef) * F0 * (1.0 - rough * 0.78) * 0.55;

    // Dynamic point lights (lighter flame / muzzle flash / vehicle LED headlights)
    vec3 ptLight = vec3(0.0);
    if (uPointLight0PosR.w > 0.01) {
        vec3 d0 = uPointLight0PosR.xyz - vWorldPos;
        float dist0 = length(d0);
        float att0 = clamp(1.0 - dist0 / uPointLight0PosR.w, 0.0, 1.0);
        att0 = att0 * att0;
        float nl0 = max(dot(N, d0 / max(dist0, 0.001)), 0.15);
        ptLight += albedo * uPointLight0Col * nl0 * att0;
    }
    if (uPointLight1PosR.w > 0.01) {
        vec3 d1 = uPointLight1PosR.xyz - vWorldPos;
        float dist1 = length(d1);
        float att1 = clamp(1.0 - dist1 / uPointLight1PosR.w, 0.0, 1.0);
        att1 = att1 * att1;
        float nl1 = max(dot(N, d1 / max(dist1, 0.001)), 0.2);
        ptLight += albedo * uPointLight1Col * nl1 * att1;
    }

    vec3 color = direct + ambient + ptLight + uEmissive;

    // Subtle aerial perspective Mediterranean haze
    float camDist = length(uCamPos - vWorldPos);
    float fogT = clamp((camDist - uFogStart) / max(uFogEnd - uFogStart, 1.0), 0.0, 1.0);
    fogT = fogT * fogT * 0.85;
    color = mix(color, uFogColor, fogT);

    // Vivid Algiers color vibrance + safe non-negative ACES Filmic tonemapping
    float luma = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = mix(vec3(luma), color, uVibrance);
    color = acesTone(color * uExposure);
    color = pow(color, vec3(1.0 / 2.2));

    fragColor = vec4(color, alpha);
}
)";

// ============================================================================
// 3. MEDITERRANEAN SKY DOME SHADER (Day / Golden Sunset / Starry Night + Clouds)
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
uniform float uNightFactor; // 0 = day, 1 = night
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
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
    float v = 0.0;
    v += 0.52 * noise2(p); p *= 2.03;
    v += 0.28 * noise2(p); p *= 2.01;
    v += 0.14 * noise2(p);
    return v;
}

void main() {
    vec3 dir = normalize(uCamFwd + vNDC.x * uAspect * uTanHalfFov * uCamRight + vNDC.y * uTanHalfFov * uCamUp);
    float elev = clamp(dir.y, 0.0, 1.0);
    vec3 sky = mix(uHorizonCol, uZenithCol, pow(elev, 0.55));

    // Mie sun halo & crisp solar disk
    vec3 L = normalize(uSunDir);
    float sunCos = max(dot(dir, L), 0.0);
    sky += uSunDiscCol * (pow(sunCos, 10.0) * 0.28 + pow(sunCos, 90.0) * 0.55);
    sky += uSunDiscCol * smoothstep(0.9985, 0.9996, sunCos) * 2.6;

    // Soft bright Mediterranean cumulus wisps
    if (dir.y > 0.04) {
        vec2 uv = dir.xz / (dir.y + 0.18) * 1.45 + vec2(uTime * 0.008, -uTime * 0.004);
        float c = fbm(uv);
        float cloudMask = smoothstep(0.54, 0.78, c) * smoothstep(0.04, 0.24, dir.y);
        vec3 cloudCol = mix(vec3(1.0, 0.98, 0.95), vec3(0.18, 0.24, 0.36), uNightFactor);
        cloudCol = mix(cloudCol, uSunDiscCol * 1.05, pow(sunCos, 3.0) * 0.35);
        sky = mix(sky, cloudCol, cloudMask * 0.52);
    }

    // Crisp twinkling stars over Algiers Bay at night
    if (uNightFactor > 0.2 && dir.y > 0.08) {
        vec2 sg = floor(dir.xz / (dir.y + 0.35) * 140.0);
        float st = hash21(sg);
        if (st > 0.994) {
            float tw = 0.55 + 0.45 * sin(uTime * 3.0 + st * 90.0);
            sky += vec3(0.9, 0.95, 1.0) * tw * uNightFactor * smoothstep(0.08, 0.35, dir.y);
        }
    }

    // Below horizon warm coastal sea tint
    if (dir.y < 0.0) {
        sky = mix(uHorizonCol, uHorizonCol * 0.52, clamp(-dir.y * 5.0, 0.0, 1.0));
    }

    fragColor = vec4(pow(clamp(sky, 0.0, 1.0), vec3(1.0 / 2.2)), 1.0);
}
)";

// ============================================================================
// 4. SHIMMERING BAY OF ALGIERS MEDITERRANEAN WATER SHADER
// ============================================================================
inline constexpr const char* kWaterVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
uniform mat4 uViewProj;
uniform float uTime;
out vec3 vWorldPos;
void main() {
    vec3 p = aPos;
    p.y += sin(p.x * 0.09 + uTime * 1.4) * 0.12 + cos(p.z * 0.11 - uTime * 1.1) * 0.10;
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
    float w1 = sin(p.x * 0.16 + uTime * 1.8 + cos(p.y * 0.12));
    float w2 = cos(p.y * 0.21 - uTime * 1.4 + sin(p.x * 0.15));
    float w3 = sin((p.x + p.y) * 0.38 + uTime * 2.5);
    vec3 N = normalize(vec3((w1 + w3 * 0.4) * 0.09, 1.0, (w2 - w3 * 0.4) * 0.09));
    vec3 V = normalize(uCamPos - vWorldPos);
    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);

    float fres = pow(1.0 - max(dot(N, V), 0.0), 3.2);
    vec3 deepSea = vec3(0.015, 0.14, 0.38);
    vec3 turqSea = vec3(0.02, 0.36, 0.56);
    float shoreT = smoothstep(-520.0, -370.0, vWorldPos.z);
    vec3 base = mix(deepSea, turqSea, shoreT);
    vec3 col = mix(base, uSkyColor * 0.85, clamp(fres * 0.72 + 0.15, 0.0, 0.88));
    col += uSunColor * pow(max(dot(N, H), 0.0), 140.0) * 1.65;

    // Gentle white Mediterranean coastal foam near waterfront
    float foam = smoothstep(-396.0, -380.0, vWorldPos.z) * (0.45 + 0.55 * sin(p.x * 0.25 + uTime * 2.2));
    col = mix(col, vec3(0.88, 0.94, 0.98), clamp(foam * 0.55, 0.0, 0.65));

    float dist = length(uCamPos - vWorldPos);
    float fogT = clamp((dist - 240.0) / 950.0, 0.0, 0.85);
    col = mix(col, uFogColor, fogT);
    fragColor = vec4(pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2)), 0.94);
}
)";

// ============================================================================
// 5. VOLUMETRIC SOFT 3D SMOKE / FLAME / SPARK / HALO BILLBOARD SHADER
// ============================================================================
inline constexpr const char* kParticleVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec2 aQuad; // [-1..1]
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
uniform float uSoftness; // 1.0 = puffy cigarette smoke, 2.2 = bright spark/halo
out vec4 fragColor;
void main() {
    float r = length(vUV);
    if (r >= 1.0) discard;
    // Soft wispy organic curl edge for 3D cigarette smoke!
    float wisp = 1.0 + 0.16 * sin(atan(vUV.y, vUV.x) * 3.0 + r * 5.0);
    float a = pow(clamp(1.0 - r * wisp, 0.0, 1.0), uSoftness) * uColor.a;
    // Subtle top-lit volumetric rim shading inside each smoke puff
    float shade = 0.84 + 0.16 * clamp(vUV.y * 0.5 + 0.5, 0.0, 1.0);
    fragColor = vec4(uColor.rgb * shade, a);
}
)";

} // namespace ElBahdja::Android::Shaders
