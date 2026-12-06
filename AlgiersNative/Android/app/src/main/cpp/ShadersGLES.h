#pragma once

namespace ElBahdja::Android::Shaders
{

// ============================================================================
// 1. SHADOW MAP PASS (Universal RGBA8 24-bit depth packing + 13-Bone GPU Skin!)
// ============================================================================
inline constexpr const char* kShadowVert = R"(#version 300 es
precision highp float;
layout(location = 0) in vec3 aPos;
uniform mat4 uLightMVP;
uniform mat4 uLocalNorm;
uniform vec4 uRigA; // heightM, gaitPhase, move01, mode (0=rigid, 1=locomotion, 2=seated, -1=wind)
uniform vec4 uRigB; // sprint01, rightArmCode, actionPhase, headYawRad
uniform vec4 uRigC; // armActionBlend, jumpTuck01, crouch01, slopeRad
out float vDepth;

vec3 rotX(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x, v.y*c - v.z*s, v.y*s + v.z*c); }
vec3 rotY(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x*c + v.z*s, v.y, -v.x*s + v.z*c); }
vec3 rotZ(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x*c - v.y*s, v.x*s + v.y*c, v.z); }

vec3 skinHumanPos(vec3 p) {
    float H = max(0.5, uRigA.x);
    float nx = p.x / H;
    float ny = p.y / H;
    float mode = uRigA.w;
    if (mode > 1.5 && mode < 2.5) {
        vec3 q = p;
        q.y -= 0.21 * H;
        float wLeg = smoothstep(0.54, 0.45, ny);
        float wShin = smoothstep(0.30, 0.22, ny);
        if (wLeg > 0.001) {
            vec3 hip = vec3((nx < 0.0 ? -0.088 : 0.088) * H, 0.285 * H, 0.0);
            float ta = 1.42 * wLeg;
            q = hip + rotX(q - hip, ta);
            if (wShin > 0.001) {
                vec3 kp = hip + rotX(vec3(0.0, -0.227 * H, 0.0), ta);
                q = kp + rotX(q - kp, -1.40 * wShin);
            }
            q.y = max(q.y, 0.0);
        }
        return q;
    }
    float ph = uRigA.y;
    float mv = clamp(uRigA.z, 0.0, 1.0);
    float sp = clamp(uRigB.x, 0.0, 1.0);
    float cr = clamp(uRigC.z, 0.0, 1.0);
    float jt = clamp(uRigC.y, 0.0, 1.0);
    float sL = sin(ph), cL = cos(ph);
    float breath = sin(uRigB.z * 2.35);
    float wLeg = smoothstep(0.535, 0.445, ny);
    float wL = wLeg * smoothstep(0.015, -0.030, nx);
    float wR = wLeg * smoothstep(-0.015, 0.030, nx);
    float wShin = smoothstep(0.305, 0.215, ny);
    float wUpper = smoothstep(0.495, 0.595, ny);
    float wArmL = smoothstep(-0.112, -0.172, nx) * smoothstep(0.40, 0.48, ny) * smoothstep(0.865, 0.785, ny);
    float wArmR = smoothstep( 0.112,  0.172, nx) * smoothstep(0.40, 0.48, ny) * smoothstep(0.865, 0.785, ny);
    float wFore = smoothstep(0.665, 0.575, ny);
    float amp = mix(0.46, 0.86, sp) * mv;
    float bobY = (0.024 * abs(sL) * mv + 0.004 * breath - 0.11 * cr + 0.06 * jt) * H;
    vec3 q = p;
    if (wL > 0.001) {
        vec3 hip = vec3(-0.088 * H, 0.495 * H, 0.0);
        float ta = (sL * amp + 0.48 * cr + 0.62 * jt) * wL;
        float ka = -(max(0.0, cL) * mix(0.54, 1.08, sp) * mv + 0.86 * cr + 1.05 * jt) * wL * wShin;
        q = hip + rotX(q - hip, ta);
        if (wShin > 0.001) q = (hip + rotX(vec3(0.0, -0.227 * H, 0.0), ta)) + rotX(q - (hip + rotX(vec3(0.0, -0.227 * H, 0.0), ta)), ka);
    }
    if (wR > 0.001) {
        vec3 hip = vec3(0.088 * H, 0.495 * H, 0.0);
        float ta = (-sL * amp + 0.48 * cr + 0.45 * jt) * wR;
        float ka = -(max(0.0, -cL) * mix(0.54, 1.08, sp) * mv + 0.86 * cr + 0.78 * jt) * wR * wShin;
        q = hip + rotX(q - hip, ta);
        if (wShin > 0.001) q = (hip + rotX(vec3(0.0, -0.227 * H, 0.0), ta)) + rotX(q - (hip + rotX(vec3(0.0, -0.227 * H, 0.0), ta)), ka);
    }
    q.y += bobY * smoothstep(0.06, 0.42, ny);
    if (wUpper > 0.001) {
        vec3 spP = vec3(0.0, 0.52 * H, 0.0);
        q = spP + rotY(rotX(q - spP, -(mix(0.04, 0.19, sp) * mv + 0.22 * cr) * wUpper), -0.115 * sL * mv * wUpper);
    }
    if (wArmL > 0.001) {
        vec3 sh = vec3(-0.175 * H, 0.798 * H + bobY, 0.0);
        float spA = (-sL * mix(0.42, 0.82, sp) * mv + 0.55 * jt) * wArmL;
        q = sh + rotX(q - sh, spA);
        if (wFore > 0.001) { vec3 el = sh + rotX(vec3(-0.03*H, -0.16*H, 0.0), spA); q = el + rotX(q - el, (mix(0.16, 0.74, sp)*mv + 0.08)*wArmL*wFore); }
    }
    if (wArmR > 0.001) {
        vec3 sh = vec3(0.175 * H, 0.798 * H + bobY, 0.0);
        float spA = (sL * mix(0.42, 0.82, sp) * mv + 0.55 * jt) * wArmR;
        q = sh + rotX(q - sh, spA);
        if (wFore > 0.001) { vec3 el = sh + rotX(vec3(0.03*H, -0.16*H, 0.0), spA); q = el + rotX(q - el, (mix(0.16, 0.74, sp)*mv + 0.08)*wArmR*wFore); }
    }
    if (q.y < 0.0 && ny < 0.14) q.y = 0.0;
    return q;
}

void main() {
    vec3 lp = aPos;
    if (uRigA.w > 0.5) {
        lp = skinHumanPos((uLocalNorm * vec4(aPos, 1.0)).xyz);
    } else if (uRigA.w < -0.5) {
        float hF = clamp(aPos.y * 0.18, 0.0, 1.5);
        lp.x += sin(uRigB.z * 1.45 + uRigA.y + aPos.y * 0.7) * 0.065 * hF * hF;
    }
    vec4 clip = uLightMVP * vec4(lp, 1.0);
    gl_Position = clip;
    vDepth = clip.z * 0.5 + 0.5;
}
)";

inline constexpr const char* kShadowFrag = R"(#version 300 es
precision highp float;
in float vDepth;
out vec4 fragColor;
void main() {
    // True 24-bit RGB depth packing (16,777,216 discrete levels -> ZERO shadow zebra/black banding!)
    float d = clamp(vDepth, 0.0, 0.999999);
    float s = d * 255.0;
    float r = floor(s);
    float s2 = (s - r) * 255.0;
    float g = floor(s2);
    float b = floor((s2 - g) * 255.0);
    fragColor = vec4(r, g, b, 255.0) / 255.0;
}
)";

// ============================================================================
// 2. MAIN AAA ALGIERS PBR + 13-BONE GPU HUMANOID SKINNING + WIND SWAY
//    + DZAIR-STYLE WARM DESATURATED FILMIC ACES + GOLDEN DUST HAZE SHADER
// ============================================================================
inline constexpr const char* kPbrVert = R"(#version 300 es
precision highp float;

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;

uniform mat4 uModel;
uniform mat4 uLocalNorm;
uniform mat4 uViewProj;
uniform mat4 uLightVP;
uniform vec2 uUVScale;
uniform vec4 uRigA; // heightM, gaitPhase, move01, mode (0=rigid, 1=locomotion, 2=seated, -1=wind)
uniform vec4 uRigB; // sprint01, rightArmCode, actionPhase, headYawRad
uniform vec4 uRigC; // armActionBlend, jumpTuck01, crouch01, slopeRad

out vec3 vWorldPos;
out vec3 vLocalPos;
out vec3 vWorldNormal;
out vec2 vUV;
out vec4 vColor;
out vec4 vLightSpace;

vec3 rotX(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x, v.y*c - v.z*s, v.y*s + v.z*c); }
vec3 rotY(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x*c + v.z*s, v.y, -v.x*s + v.z*c); }
vec3 rotZ(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x*c - v.y*s, v.x*s + v.y*c, v.z); }

void applyHumanRig(inout vec3 p, inout vec3 n) {
    float H = max(0.5, uRigA.x);
    float nx = p.x / H;
    float ny = p.y / H;
    float mode = uRigA.w;
    float actT = uRigB.z;

    if (mode > 1.5 && mode < 2.5) {
        // Seated pose: hips on velvet chair cushion, thighs forward (-Z), shins vertical, feet flat!
        float breath = sin(actT * 2.1);
        float wLeg = smoothstep(0.54, 0.45, ny);
        float wShin = smoothstep(0.30, 0.22, ny);
        float wUpper = smoothstep(0.50, 0.60, ny);
        float wHead = smoothstep(0.83, 0.89, ny) * smoothstep(0.16, 0.08, abs(nx));
        float wArmL = smoothstep(-0.105, -0.165, nx) * smoothstep(0.42, 0.50, ny) * smoothstep(0.86, 0.78, ny);
        float wArmR = smoothstep( 0.105,  0.165, nx) * smoothstep(0.42, 0.50, ny) * smoothstep(0.86, 0.78, ny);
        float wFore = smoothstep(0.66, 0.58, ny);
        vec3 q = p; q.y -= 0.21 * H;
        vec3 rn = n;
        if (wLeg > 0.001) {
            vec3 hip = vec3((nx < 0.0 ? -0.088 : 0.088) * H, 0.285 * H, 0.0);
            float ta = 1.42 * wLeg;
            q = hip + rotX(q - hip, ta); rn = rotX(rn, ta);
            if (wShin > 0.001) {
                vec3 kp = hip + rotX(vec3(0.0, -0.227 * H, 0.0), ta);
                float sa = -1.40 * wShin;
                q = kp + rotX(q - kp, sa); rn = rotX(rn, sa);
            }
            q.y = max(q.y, 0.0);
        }
        if (wUpper > 0.001) {
            vec3 spP = vec3(0.0, 0.31 * H, 0.0);
            float ln = -(0.06 + 0.015 * breath) * wUpper;
            q = spP + rotX(q - spP, ln); rn = rotX(rn, ln);
        }
        if (wArmL > 0.001) {
            vec3 sh = vec3(-0.175 * H, 0.588 * H, 0.0);
            q = sh + rotX(q - sh, 0.62 * wArmL); rn = rotX(rn, 0.62 * wArmL);
            if (wFore > 0.001) { vec3 el = sh + rotX(vec3(-0.03*H, -0.16*H, 0.0), 0.62); q = el + rotX(q - el, 0.65*wArmL*wFore); rn = rotX(rn, 0.65*wArmL*wFore); }
        }
        if (wArmR > 0.001) {
            float sip = (uRigB.y > 7.5) ? (0.5 + 0.5 * sin(actT * 1.15)) * 0.45 : 0.0;
            vec3 sh = vec3(0.175 * H, 0.588 * H, 0.0);
            float sa = (0.65 + sip) * wArmR;
            q = sh + rotX(q - sh, sa); rn = rotX(rn, sa);
            if (wFore > 0.001) { vec3 el = sh + rotX(vec3(0.03*H, -0.16*H, 0.0), sa); float fa = (0.68 + sip*0.9)*wArmR*wFore; q = el + rotX(q - el, fa); rn = rotX(rn, fa); }
        }
        if (wHead > 0.001) {
            vec3 nk = vec3(0.0, 0.625 * H, 0.0);
            float hy = (uRigB.w + 0.14 * sin(actT * 0.75)) * wHead;
            q = nk + rotY(q - nk, hy); rn = rotY(rn, hy);
        }
        p = q; n = normalize(rn);
        return;
    }

    float ph = uRigA.y;
    float mv = clamp(uRigA.z, 0.0, 1.0);
    float sp = clamp(uRigB.x, 0.0, 1.0);
    float armCode = uRigB.y;
    float headYaw = uRigB.w;
    float armBlend = clamp(uRigC.x, 0.0, 1.0);
    float jt = clamp(uRigC.y, 0.0, 1.0);
    float cr = clamp(uRigC.z, 0.0, 1.0);
    float slopeR = uRigC.w;

    float sL = sin(ph), cL = cos(ph);
    float breath = sin(actT * 2.35);

    float wLeg   = smoothstep(0.535, 0.445, ny);
    float wL     = wLeg * smoothstep( 0.015, -0.030, nx);
    float wR     = wLeg * smoothstep(-0.015,  0.030, nx);
    float wShin  = smoothstep(0.305, 0.215, ny);
    float wUpper = smoothstep(0.495, 0.595, ny);
    float wArmL  = smoothstep(-0.112, -0.172, nx) * smoothstep(0.40, 0.48, ny) * smoothstep(0.865, 0.785, ny);
    float wArmR  = smoothstep( 0.112,  0.172, nx) * smoothstep(0.40, 0.48, ny) * smoothstep(0.865, 0.785, ny);
    float wFore  = smoothstep(0.665, 0.575, ny);
    float wHead  = smoothstep(0.825, 0.885, ny) * smoothstep(0.165, 0.085, abs(nx));

    float amp = mix(0.46, 0.86, sp) * mv;
    float bobY = (0.024 * abs(sL) * mv + 0.004 * breath - 0.11 * cr + 0.06 * jt) * H;
    float swayX = 0.010 * cL * mv * H;
    float pelYaw = 0.075 * sL * mv;
    float halfStance = 0.19 * H * sL * mv * sin(slopeR);

    vec3 q = p;
    vec3 rn = n;

    // 1. Left & Right Leg Hierarchical FK (Hip -> Knee/Shin + Slope Foot IK)
    if (wL > 0.001) {
        vec3 hip = vec3(-0.088 * H, 0.495 * H, 0.0);
        float ta = (sL * amp + 0.48 * cr + 0.62 * jt) * wL;
        float ka = -(max(0.0, cL) * mix(0.54, 1.08, sp) * mv + 0.86 * cr + 1.05 * jt) * wL * wShin;
        q = hip + rotX(q - hip, ta); rn = rotX(rn, ta);
        if (wShin > 0.001) {
            vec3 kp = hip + rotX(vec3(0.0, -0.227 * H, 0.0), ta);
            q = kp + rotX(q - kp, ka); rn = rotX(rn, ka);
        }
        q.y += clamp(halfStance, -0.14, 0.16) * wL;
    }
    if (wR > 0.001) {
        vec3 hip = vec3(0.088 * H, 0.495 * H, 0.0);
        float ta = (-sL * amp + 0.48 * cr + 0.45 * jt) * wR;
        float ka = -(max(0.0, -cL) * mix(0.54, 1.08, sp) * mv + 0.86 * cr + 0.78 * jt) * wR * wShin;
        q = hip + rotX(q - hip, ta); rn = rotX(rn, ta);
        if (wShin > 0.001) {
            vec3 kp = hip + rotX(vec3(0.0, -0.227 * H, 0.0), ta);
            q = kp + rotX(q - kp, ka); rn = rotX(rn, ka);
        }
        q.y += clamp(-halfStance, -0.14, 0.16) * wR;
    }

    // 2. Pelvis bob, sway & yaw twist
    q.y += bobY * smoothstep(0.06, 0.42, ny);
    q.x += swayX * smoothstep(0.15, 0.52, ny);
    float pyW = pelYaw * smoothstep(0.25, 0.55, ny);
    q = rotY(q, pyW); rn = rotY(rn, pyW);

    // 3. Spine / Chest counter-twist + breathing + sprint lean
    if (wUpper > 0.001) {
        vec3 spP = vec3(0.0, 0.52 * H, 0.0);
        float chY = -0.115 * sL * mv * wUpper;
        float lnF = -(mix(0.04, 0.19, sp) * mv + 0.22 * cr - 0.012 * breath) * wUpper;
        vec3 rel = q - spP;
        rel.z *= 1.0 + 0.014 * breath * wUpper;
        q = spP + rotY(rotX(rel, lnF), chY);
        rn = rotY(rotX(rn, lnF), chY);
    }

    // 4. Left Arm Hierarchical FK (Shoulder -> Elbow)
    if (wArmL > 0.001) {
        vec3 sh = vec3(-0.175 * H, 0.798 * H + bobY, 0.0);
        float spA = (-sL * mix(0.42, 0.82, sp) * mv + 0.55 * jt) * wArmL;
        float elA = (mix(0.16, 0.74, sp) * mv + 0.35 * jt + 0.08) * wArmL * wFore;
        q = sh + rotX(q - sh, spA); rn = rotX(rn, spA);
        if (wFore > 0.001) {
            vec3 el = sh + rotX(vec3(-0.03 * H, -0.16 * H, 0.0), spA);
            q = el + rotX(q - el, elA); rn = rotX(rn, elA);
        }
    }

    // 5. Right Arm Hierarchical FK (blends swing with Phone / Pistol / Knife / Wave / Police / Smoke!)
    if (wArmR > 0.001) {
        vec3 sh = vec3(0.175 * H, 0.798 * H + bobY, 0.0);
        float baseP = sL * mix(0.42, 0.82, sp) * mv + 0.55 * jt;
        float baseE = mix(0.16, 0.74, sp) * mv + 0.35 * jt + 0.08;
        float actP = baseP, actE = baseE, actR = 0.0;
        if (armCode > 0.5 && armCode < 1.5) {
            actP = 1.08 + 0.04 * sin(actT * 2.2); actE = 1.48; actR = -0.24; // PhoneEar (Dzair Img #3!)
        } else if (armCode > 1.5 && armCode < 2.5) {
            actP = 0.62; actE = 1.08; actR = -0.18; // CheckPhone
        } else if (armCode > 2.5 && armCode < 3.5) {
            actP = 1.48; actE = 0.08; actR = -0.10; // PistolAim
        } else if (armCode > 3.5 && armCode < 4.5) {
            actP = 1.15 + 0.82 * sin(actT * 11.0); actE = 0.45; actR = -0.35 * cos(actT * 11.0); // KnifeSlash
        } else if (armCode > 4.5 && armCode < 5.5) {
            actP = 1.92; actE = 0.82 + 0.28 * sin(actT * 8.5); actR = 0.28 + 0.18 * sin(actT * 8.5); // WaveGreet
        } else if (armCode > 5.5 && armCode < 6.5) {
            actP = 1.38 + 0.36 * sin(actT * 3.1); actE = 0.32 + 0.22 * cos(actT * 3.1); actR = 0.22; // DirectTraffic
        } else if (armCode > 6.5 && armCode < 7.5) {
            float pf = 0.5 + 0.5 * sin(actT * 1.4);
            actP = mix(0.35, 1.12, pf); actE = mix(0.45, 1.38, pf); actR = mix(0.0, -0.26, pf); // SmokePuff
        }
        float spA = mix(baseP, actP, armBlend) * wArmR;
        float srA = (actR * armBlend) * wArmR;
        float elA = mix(baseE, actE, armBlend) * wArmR * wFore;
        q = sh + rotZ(rotX(q - sh, spA), srA);
        rn = rotZ(rotX(rn, spA), srA);
        if (wFore > 0.001) {
            vec3 el = sh + rotZ(rotX(vec3(0.03 * H, -0.16 * H, 0.0), spA), srA);
            q = el + rotX(q - el, elA); rn = rotX(rn, elA);
        }
    }

    // 6. Neck & Head look-at + natural micro-nod
    if (wHead > 0.001) {
        vec3 nk = vec3(0.0, 0.835 * H + bobY, 0.0);
        float hy = headYaw * wHead;
        float hp = (0.025 * sin(actT * 1.7)) * wHead;
        q = nk + rotY(rotX(q - nk, hp), hy);
        rn = rotY(rotX(rn, hp), hy);
    }

    if (q.y < 0.0 && ny < 0.14) q.y = 0.0;
    p = q;
    n = normalize(rn);
}

void main() {
    vec3 lp = aPos;
    vec3 ln = aNormal;
    if (uRigA.w > 0.5) {
        lp = (uLocalNorm * vec4(aPos, 1.0)).xyz;
        ln = normalize(mat3(uLocalNorm) * aNormal);
        applyHumanRig(lp, ln);
    } else if (uRigA.w < -0.5) {
        // Gentle Mediterranean breeze wind sway on street trees & palm fronds!
        float hF = clamp(aPos.y * 0.18, 0.0, 1.5);
        float sw = sin(uRigB.z * 1.45 + uRigA.y + aPos.y * 0.65) * 0.065 * hF * hF;
        lp.x += sw;
        lp.z += cos(uRigB.z * 1.12 + uRigA.y * 1.7 + aPos.x * 0.5) * 0.038 * hF * hF;
    }
    vec4 wp = uModel * vec4(lp, 1.0);
    vWorldPos = wp.xyz;
    vLocalPos = lp;
    mat3 nmat = mat3(uModel);
    vWorldNormal = normalize(nmat * ln);
    vUV = aUV * uUVScale;
    vColor = aColor;
    vLightSpace = uLightVP * vec4(wp.xyz + vWorldNormal * 0.14, 1.0);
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

float unpackDepth(vec3 rgb) {
    return rgb.r + rgb.g * (1.0 / 255.0) + rgb.b * (1.0 / 65025.0);
}

// Deterministic 9-tap Gaussian PCF with 24-bit depth + receiver normal-offset bias (ZERO black ground streaks!)
float calcShadow(vec4 ls, float ndl) {
    if (uUseShadow < 0.5) return 1.0;
    vec3 proj = ls.xyz / ls.w;
    proj = proj * 0.5 + 0.5;
    if (proj.x <= 0.015 || proj.x >= 0.985 || proj.y <= 0.015 || proj.y >= 0.985 || proj.z <= 0.0 || proj.z >= 0.992) {
        return 1.0;
    }
    float edgeDist = min(min(proj.x, 1.0 - proj.x), min(proj.y, 1.0 - proj.y));
    float edgeFade = smoothstep(0.015, 0.14, edgeDist);

    // Generous slope-scaled bias prevents ANY self-shadow acne on Adreno/Mali mobile GPUs!
    float slope = sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.25);
    float bias = clamp(0.0022 + 0.0026 * slope, 0.0022, 0.0085);

    float occ = 0.0;
    float r = uShadowTexel * 1.25;
    for (int oy = -1; oy <= 1; ++oy) {
        float wy = (oy == 0) ? 2.0 : 1.0;
        for (int ox = -1; ox <= 1; ++ox) {
            float wx = (ox == 0) ? 2.0 : 1.0;
            vec2 uv = proj.xy + vec2(float(ox), float(oy)) * r;
            float d = unpackDepth(texture(uShadowMap, uv).rgb);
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
        // 3: Dzair-style Weathered Sun-Bleached Algiers Asphalt + subtle damp/polished specular sheen!
        float tireTrack = 0.87 + 0.13 * cos(vUV.x * 6.28318);
        float dampPatch = smoothstep(0.18, 0.78,
            sin(vWorldPos.x * 0.085 + sin(vWorldPos.z * 0.065) * 1.4) *
            cos(vWorldPos.z * 0.075 - cos(vWorldPos.x * 0.055) * 1.2) * 0.5 + 0.5);
        albedo *= mix(vec3(0.95, 0.92, 0.87), vec3(0.76, 0.75, 0.73), dampPatch * 0.45) * tireTrack * (0.93 + 0.07 * macroN);
        rough = clamp(mix(0.84, 0.24, dampPatch * 0.72) - microH * 0.10, 0.20, 0.92);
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
        // 5: Automotive Metallic Clearcoat + subtle lower-body Mediterranean street dust!
        float dustH = 1.0 - smoothstep(0.12, 0.62, max(vLocalPos.y, 0.0));
        albedo = mix(albedo, vec3(0.32, 0.28, 0.23), dustH * 0.16);
        rough = clamp(mix(rough * 0.82, 0.78, dustH * 0.35), 0.08, 0.68);
    } else if (uMatKind > 6.5 && uMatKind < 7.5) {
        // 7: Crisp Printed Algerian Billboards, Road Signs, Graffiti Murals, Mosque Calligraphy & TFT Dash!
        emissive += albedo * mix(0.08, 0.58, uNightFactor);
        rough = 0.34;
    } else if (uMatKind > 7.5 && uMatKind < 8.5) {
        // 8: Natural Human Skin / Realistic Downloaded Human Character (soft warm poreless shading, ZERO plastic!)
        rough = clamp(max(rough, 0.46), 0.44, 0.72);
        metal = min(metal, 0.04);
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

    // Balanced automotive clearcoat reflection (neutral pale sunlit sky — ZERO neon electric-blue blowout on white cars!)
    vec3 R = reflect(-V, N);
    vec3 clearcoatEnv = vec3(0.0);
    if (uClearcoat > 0.01) {
        float ccSpec = pow(ndh, 196.0) * uClearcoat * 0.62;
        spec += vec3(ccSpec);
        float fresRim = pow(1.0 - ndv, 4.2) * uClearcoat;
        float skyBand = smoothstep(0.0, 0.55, R.y);
        vec3 reflNeutral = mix(vec3(0.24, 0.22, 0.20), vec3(0.68, 0.78, 0.90), skyBand);
        float horGlint = smoothstep(-0.04, 0.03, R.y) * (1.0 - smoothstep(0.03, 0.20, R.y));
        clearcoatEnv = (reflNeutral * 0.24 + vec3(0.95, 0.90, 0.80) * horGlint * 0.22) * fresRim * mix(1.0, 0.28, uNightFactor);
    }
    spec = min(spec, vec3(1.65));

    vec3 kD = (vec3(1.0) - F) * (1.0 - metal);
    float shadow = (ndl > 0.001) ? calcShadow(vLightSpace, max(dot(geomN, L), 0.0)) : 0.0;
    // Rich deep photographic Brigida/Mediterranean shadow contrast!
    vec3 direct = (kD * albedo / 3.14159265 + spec) * uSunColor * ndl * mix(0.16, 1.0, shadow);

    // Backlit palm foliage translucency / Human skin SSS wrap / Woven cloth velvet grazing sheen!
    if (uMatKind > 5.5 && uMatKind < 6.5) {
        float backLit = pow(max(dot(-L, V), 0.0), 3.0) * 0.42;
        direct += albedo * vec3(1.1, 1.38, 0.48) * uSunColor * backLit * 0.34;
    } else if (uMatKind > 7.5 && uMatKind < 8.5) {
        // Subsurface skin scattering (warm rose-amber wrap-diffuse eliminates harsh robot terminator lines!)
        float wrap = clamp((dot(N, L) + 0.42) / 1.42, 0.0, 1.0);
        float sssBand = clamp(wrap - ndl, 0.0, 1.0);
        direct += albedo * vec3(1.18, 0.56, 0.38) * uSunColor * sssBand * 0.24 * mix(0.25, 1.0, shadow);
        float rimSkin = pow(1.0 - ndv, 3.0) * max(dot(V, -L) * 0.5 + 0.5, 0.0);
        direct += albedo * vec3(1.05, 0.68, 0.52) * uSunColor * rimSkin * 0.14;
    } else if (uMatKind > 8.5) {
        // Cotton pique velvet grazing-angle sheen (authentic Lacoste tracksuit textile feel!)
        float sheen = pow(1.0 - ndv, 3.2) * 0.22;
        direct += mix(albedo, vec3(0.95), 0.35) * uSkyColor * sheen;
    }

    // Energy-conserving hemisphere GI with subtle crevice AO (prevents flat white shadows!)
    float hemi = N.y * 0.5 + 0.5;
    float cavityAO = mix(0.68, 1.0, clamp(microH * 0.55 + 0.45, 0.0, 1.0));
    float shadowTint = mix(0.76, 1.0, shadow);
    vec3 envDiff = mix(uBounceColor, uSkyColor, hemi) * cavityAO * shadowTint;
    vec3 ambient = albedo * envDiff * (1.0 - metal * 0.58);

    // Neutral-balanced metallic/glass reflection + clearcoat rim (never floods white cars blue!)
    float skyRef = smoothstep(-0.12, 0.65, R.y);
    vec3 neutralSky = mix(vec3(dot(uSkyColor, vec3(0.3,0.59,0.11))), uSkyColor, 0.42);
    vec3 envSpecCol = mix(uBounceColor * 0.70, neutralSky * 1.15, skyRef);
    ambient += envSpecCol * F0 * (1.0 - rough * 0.82) * 0.55 + clearcoatEnv;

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

    // Subtle ground-contact SSAO darkening anchoring buildings, feet & wheels firmly to pavement
    float contactAO = mix(0.76, 1.0, smoothstep(0.0, 0.48, max(vLocalPos.y, 0.0)));
    if (uMatKind < 2.5 || uMatKind > 7.5) {
        color *= mix(1.0, contactAO, 0.42);
    }

    // Soft golden warm highlight bloom tint (matches Dzair The Game backlit sunlit mood!)
    float hiLum = max(dot(color, vec3(0.2126, 0.7152, 0.0722)) - 1.05, 0.0);
    color += vec3(1.05, 0.86, 0.60) * min(hiLum * 0.16, 0.38) * mix(1.0, 0.45, uNightFactor);

    // Dzair-style warm dusty Mediterranean aerial haze + volumetric Mie sun-shaft forward glow!
    float camDist = length(uCamPos - vWorldPos);
    float fogT = clamp((camDist - uFogStart * 0.42) / max(uFogEnd - uFogStart * 0.42, 1.0), 0.0, 1.0);
    fogT = smoothstep(0.0, 1.0, fogT) * 0.82;
    float sunAlign = pow(max(dot(-V, L), 0.0), 5.0);
    vec3 dustyHazeCol = mix(uFogColor, vec3(0.96, 0.83, 0.64), 0.28 * (1.0 - uNightFactor))
                      + uSunColor * sunAlign * (0.48 * (1.0 - uNightFactor));
    color = mix(color, dustyHazeCol, fogT);

    // Warm desaturated photorealistic Algiers Filmic ACES grade (zero cartoony neon!)
    vec3 warmBalance = mix(vec3(1.03, 0.99, 0.92), vec3(0.92, 0.95, 1.04), uNightFactor);
    vec3 outCol = filmicGrade(color * warmBalance, uExposure, mix(0.84, 0.94, uNightFactor) * clamp(uVibrance, 0.82, 1.06));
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
    vLightSpace = uLightVP * vec4(aPos + vWorldNormal * 0.16, 1.0);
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

float unpackDepth(vec3 rgb) {
    return rgb.r + rgb.g * (1.0 / 255.0) + rgb.b * (1.0 / 65025.0);
}

float calcShadow(vec4 ls, float ndl) {
    if (uUseShadow < 0.5) return 1.0;
    vec3 proj = ls.xyz / ls.w;
    proj = proj * 0.5 + 0.5;
    if (proj.x <= 0.015 || proj.x >= 0.985 || proj.y <= 0.015 || proj.y >= 0.985 || proj.z <= 0.0 || proj.z >= 0.992) {
        return 1.0;
    }
    float edgeDist = min(min(proj.x, 1.0 - proj.x), min(proj.y, 1.0 - proj.y));
    float edgeFade = smoothstep(0.015, 0.14, edgeDist);
    float slope = sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.25);
    float bias = clamp(0.0024 + 0.0028 * slope, 0.0024, 0.0092);
    float occ = 0.0;
    float r = uShadowTexel * 1.25;
    for (int oy = -1; oy <= 1; ++oy) {
        float wy = (oy == 0) ? 2.0 : 1.0;
        for (int ox = -1; ox <= 1; ++ox) {
            float wx = (ox == 0) ? 2.0 : 1.0;
            float d = unpackDepth(texture(uShadowMap, proj.xy + vec2(float(ox), float(oy)) * r).rgb);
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

    // Rich natural photographic tint balance (ZERO flat neon green, ZERO bright glowing stone floor!)
    tPlaza *= vec3(0.84, 0.81, 0.77);
    tGrass *= vec3(0.96, 0.97, 0.90);
    tRock  *= vec3(0.78, 0.68, 0.52);
    tAsph  *= vec3(0.68, 0.70, 0.74);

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
    // Matte grounded stone/grass — strictly ZERO unexplained floor glow or shiny plastic tiles!
    float spec = pow(max(dot(N, H), 0.0), 34.0) * mix(0.012, 0.036, w.r);

    float shadow = (ndl > 0.001) ? calcShadow(vLightSpace, max(dot(geomN, L), 0.0)) : 0.0;
    vec3 direct = (albedo / 3.14159265 + vec3(spec)) * uSunColor * ndl * mix(0.18, 1.0, shadow);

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
out vec4 fragColor;

float waveHeight(vec2 p, float t) {
    float h = 0.0;
    h += sin(p.x * 0.16 + p.y * 0.12 - t * 1.75) * 0.34;
    h += cos(p.y * 0.24 - p.x * 0.18 - t * 1.42) * 0.26;
    h += sin((p.x + p.y * 1.25) * 0.48 + t * 2.45) * 0.14;
    h += cos((p.x * 1.35 - p.y) * 0.86 - t * 3.10) * 0.08;
    h += sin((p.x * 2.1 + p.y * 1.9) * 0.92 + t * 3.85) * 0.04;
    return h;
}

void main() {
    vec2 p = vWorldPos.xz;
    float dist = length(uCamPos - vWorldPos);
    // Analytic multi-octave normal attenuated gracefully with distance (ZERO horizon shimmer!)
    float eps = 0.35;
    float hC = waveHeight(p, uTime);
    float hX = waveHeight(p + vec2(eps, 0.0), uTime);
    float hZ = waveHeight(p + vec2(0.0, eps), uTime);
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

    // Sky reflection + subtle warm horizon mirror + sharp dual-lobe Mediterranean sun glitter!
    vec3 R = reflect(-V, N);
    vec3 skyRefl = mix(uFogColor * 0.92, uSkyColor * 1.18, smoothstep(0.0, 0.55, max(R.y, 0.0)));
    vec3 col = mix(waterCol, skyRefl, clamp(fres * 0.84 + 0.06, 0.0, 0.90));
    col += uSunColor * (pow(max(dot(N, H), 0.0), 320.0) * 2.15 + pow(max(dot(N, H), 0.0), 48.0) * 0.14);

    // Subtle wind whitecaps on open sea swells + lacy layered shoreline breaking foam!
    float cap = smoothstep(0.76, 0.98, vCrest) * smoothstep(0.32, 0.68, hC + 0.3) * (1.0 - clamp(dist / 650.0, 0.0, 1.0));
    float surfWave = 0.5 + 0.5 * sin(vWorldPos.z * 0.62 - uTime * 3.1 + sin(p.x * 0.19) * 1.8);
    float shoreFoam = smoothstep(-400.0, -366.0, vWorldPos.z) * smoothstep(0.30, 0.85, surfWave);
    float foamAmt = clamp(shoreFoam * 0.62 + cap * 0.24, 0.0, 0.72);
    col = mix(col, vec3(0.74, 0.86, 0.92), foamAmt);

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
