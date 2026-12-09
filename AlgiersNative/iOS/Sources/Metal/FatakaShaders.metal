// ============================================================================
// El Bahdja — FatakaShaders.metal
// Metal Shading Language port of the GLES3 FATAKA PBR pipeline (v20.0.0).
// Faithful 1:1 port: same math, same material model, same filmic grade,
// with MSL-safe constructs (no vector ternaries, no reversed smoothsteps,
// sample_compare for shadow PCF, dfdx/dfdy specular AA).
//
// Phase S2a: compile-gate + reference port. The GLKit/GLES path remains the
// shipping renderer until S2b/S2c wire MetalRenderer per frame. Keeping both
// in sync is deliberate; MSL becomes the only renderer when S2c lands.
// ============================================================================
#include <metal_stdlib>
using namespace metal;

// ---------------------------------------------------------------------------
// Vertex input layouts (must match GpuVertex / VertexLbsWeight bit-for-bit)
// ---------------------------------------------------------------------------
struct GpuVertex
{
    packed_float3 position;
    packed_float3 normal;
    packed_float2 uv;
    packed_float4 color;    // 48 bytes total
};

struct VertexLbsWeight
{
    packed_float4 joints;
    packed_float4 weights;  // 32 bytes total
};

// ---------------------------------------------------------------------------
// Uniforms — keep field-for-field identical with the ObjC++ side (simd types)
// ---------------------------------------------------------------------------
struct FatakaFrame
{
    float4x4 viewProj;
    float4x4 lightVP0;
    float4x4 lightVP1;
    float4   camPosExposure;   // xyz = camera world pos, w = exposure
    float4   sunDirNight;      // xyz = sun direction,   w = nightFactor 0..1
    float4   sunColor;         // rgb
    float4   skyColor;         // rgb
    float4   bounceColor;      // rgb
    float4   fogColorFogStart; // rgb fog, w = fogStart (meters)
    float4   screenParams;     // 1/viewW, 1/viewH, polishOn, shaftsOn
    float4   pointLightPosR0;  // xyz, w = radius (0 disables)
    float4   pointLightPosR1;
    float4   pointLightPosR2;
    float4   pointLightCol0;   // rgb
    float4   pointLightCol1;
    float4   pointLightCol2;
    float    fogEnd;           // meters
    float    vibrance;
    float    time;             // seconds (wind/cloth/halo phase)
    float    shadowTexel;      // 1.0 / cascadeShadowSize
    float    hasCascade1;      // 0 = single cascade, 1 = 2-cascade horizontal atlas
    float    useShadow;        // 0 or 1
    float    pad0;
    float    pad1;
};

struct FatakaDraw
{
    float4x4 model;
    float4x4 localNorm;
    float4x4 bones[14];
    float4   rigA;             // heightM, gaitOrSpin, moveOrSteer, mode
    float4   rigB;             // wheels: frontZ, rearZ, wheelY, trackHalfX ; wind: z=time
    float4   rigC;             // reserved
    float4   baseColor;        // linear rgb + alpha
    float4   emissive;         // rgb (w unused)
    float4   uvScalePad;       // xy = uvScale
    float    metallic;
    float    roughness;
    float    clearcoat;
    float    triplanar;        // 0 = mesh UVs, >0 = triplanar frequency (1/meters)
    float    matKind;          // see fragment shader material-kind table
    float    bumpStrength;     // derivative relief strength
    float    hasTex;           // 0 or 1
    float    texMode;          // 0 = albedo slot, 1 = albedo + Lacoste decal slot
};

struct VertexOut
{
    float4 position  [[position]];
    float3 worldPos;
    float3 localPos;
    float3 restPos;
    float3 worldNormal;
    float2 uv;
    float4 color;
    float4 lightSpace;
    float4 lightSpace1;
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static float3x3 upperLeft3x3(float4x4 m)
{
    return float3x3(m.columns[0].xyz, m.columns[1].xyz, m.columns[2].xyz);
}

static float hash12(float2 p)
{
    float3 p3 = fract(float3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

static float3 rotX(float3 v, float a)
{
    float c = cos(a), s = sin(a);
    return float3(v.x, v.y * c - v.z * s, v.y * s + v.z * c);
}

static float3 rotY(float3 v, float a)
{
    float c = cos(a), s = sin(a);
    return float3(v.x * c + v.z * s, v.y, -v.x * s + v.z * c);
}

static void applyHumanRig(thread const VertexLbsWeight& lbs, constant float4x4* bones,
                          thread float3& p, thread float3& n)
{
    int j0 = clamp(int(lbs.joints.x + 0.5), 0, 13);
    int j1 = clamp(int(lbs.joints.y + 0.5), 0, 13);
    int j2 = clamp(int(lbs.joints.z + 0.5), 0, 13);
    int j3 = clamp(int(lbs.joints.w + 0.5), 0, 13);
    float wSum = lbs.weights.x + lbs.weights.y + lbs.weights.z + lbs.weights.w;
    float4 w = lbs.weights;
    if (wSum > 0.001) { w = lbs.weights / wSum; } else { w = float4(1.0, 0.0, 0.0, 0.0); }
    float4x4 skinM = bones[j0] * w.x + bones[j1] * w.y + bones[j2] * w.z + bones[j3] * w.w;
    p = (skinM * float4(p, 1.0)).xyz;
    n = normalize(upperLeft3x3(skinM) * n);
}

// ============================================================================
// Vertex stage — all four FATAKA rig modes (rigid / LBS-14 / wheel / flag+wind)
// ============================================================================
vertex VertexOut fataka_pbr_vertex(
    uint vertexID                      [[vertex_id]],
    device const GpuVertex* vertices   [[buffer(0)]],
    device const VertexLbsWeight* lbs  [[buffer(1)]],   // may be nullptr (rigid meshes)
    constant FatakaFrame& frame        [[buffer(2)]],
    constant FatakaDraw& draw          [[buffer(3)]])
{
    VertexOut out;
    const GpuVertex v = vertices[vertexID];
    float3 lp = float3(v.position);
    float3 ln = float3(v.normal);
    float3 rp = lp;
    const float mode = draw.rigA.w;

    if (mode > 0.5 && mode < 2.5)
    {
        // LBS-14 skinned human rig (clothes, jebba, hijab, Lacoste, police uniforms)
        lp = (draw.localNorm * float4(lp, 1.0)).xyz;
        ln = normalize(upperLeft3x3(draw.localNorm) * ln);
        rp = lp / max(draw.rigA.x, 0.5);
        if (lbs != nullptr)
        {
            VertexLbsWeight lw = lbs[vertexID];
            applyHumanRig(lw, draw.bones, lp, ln);
        }
    }
    else if (mode > 2.5 && mode < 3.5)
    {
        // Wheel rig: spin + front steering, per-wheel weights in lbs stream
        float3 np = (draw.localNorm * float4(lp, 1.0)).xyz;
        float3 nn = normalize(upperLeft3x3(draw.localNorm) * ln);
        if (lbs != nullptr)
        {
            VertexLbsWeight lw = lbs[vertexID];
            int wid = int(lw.joints.x + 0.5);
            if (wid >= 1 && wid <= 4 && lw.weights.x > 0.01)
            {
                bool isFront = (wid == 1 || wid == 2);
                float sx = (wid == 1 || wid == 3) ? -draw.rigB.w : draw.rigB.w;
                if (draw.rigB.w < 0.05) { sx = 0.0; }
                float3 ctr = float3(sx, draw.rigB.z, isFront ? draw.rigB.x : draw.rigB.y);
                float3 rel = rotX(np - ctr, draw.rigA.y);
                float3 rn  = rotX(nn, draw.rigA.y);
                if (isFront) { rel = rotY(rel, draw.rigA.z); rn = rotY(rn, draw.rigA.z); }
                np = mix(np, ctr + rel, lw.weights.x);
                nn = normalize(mix(nn, rn, lw.weights.x));
            }
        }
        lp = np;
        ln = nn;
        rp = np;
    }
    else if (mode < -1.5)
    {
        // Waving Algerian flag — multi-octave travelling wave, hoist locked at u=0
        float u = clamp(v.uv.x, 0.0, 1.0);
        float vCoord = v.uv.y;
        float t = draw.rigB.z * 3.35 + draw.rigA.y;
        float gust = 0.84 + 0.28 * sin(draw.rigB.z * 0.62 + draw.rigA.y * 1.9);
        float amp = u * (0.42 + 0.58 * u) * gust;
        float p1 = u * 6.8 - t + vCoord * 1.15;
        float p2 = u * 13.5 - t * 1.62 - vCoord * 2.40;
        float p3 = u * 21.0 - t * 2.35 + vCoord * 4.20;
        float dispZ = (sin(p1) * 0.24 + sin(p2) * 0.085 + cos(p3) * 0.028) * amp;
        float dAmpDu = (0.42 + 1.16 * u) * gust;
        float waveRaw = sin(p1) * 0.24 + sin(p2) * 0.085 + cos(p3) * 0.028;
        float dzDu = dAmpDu * waveRaw + amp * (cos(p1) * 1.632 + cos(p2) * 1.147 - sin(p3) * 0.588);
        float dzDv = amp * (cos(p1) * 0.276 - cos(p2) * 0.204 - sin(p3) * 0.118);
        lp.z += dispZ;
        lp.x -= (dispZ * dispZ) * 0.26;
        lp.y -= u * u * (0.14 / max(gust, 0.6)) + sin(u * 5.2 - t * 0.85) * 0.042 * u;
        ln = normalize(float3(-dzDu * 0.72, -dzDv * 0.55, (ln.z >= 0.0 ? 1.0 : -1.0)));
    }
    else if (mode < -0.5)
    {
        // Mediterranean breeze sway — palms, street trees
        float hF = clamp(v.position.y * 0.18, 0.0, 1.5);
        float sw = sin(draw.rigB.z * 1.45 + draw.rigA.y + v.position.y * 0.65) * 0.065 * hF * hF;
        lp.x += sw;
        lp.z += cos(draw.rigB.z * 1.12 + draw.rigA.y * 1.7 + v.position.x * 0.5) * 0.038 * hF * hF;
    }

    float4 wp = draw.model * float4(lp, 1.0);
    out.worldPos = wp.xyz;
    out.localPos = lp;
    out.restPos  = rp;
    out.worldNormal = normalize(upperLeft3x3(draw.model) * ln);
    out.uv = float2(v.uv) * draw.uvScalePad.xy;
    out.color = float4(v.color);
    out.lightSpace  = frame.lightVP0 * float4(wp.xyz + out.worldNormal * 0.06, 1.0);
    out.lightSpace1 = frame.lightVP1 * float4(wp.xyz + out.worldNormal * 0.24, 1.0);
    out.position = frame.viewProj * wp;
    return out;
}

// ============================================================================
// Fragment stage — full FATAKA PBR (Filament GGX + IBL + CSM Vogel PCF + grade)
// ============================================================================
static float filamentSpecularAA(float3 worldN, float perceptualRoughness)
{
    const float sigma2 = 0.22;
    const float kappa  = 0.18;
    float3 du = dfdx(worldN);
    float3 dv = dfdy(worldN);
    float variance = sigma2 * (dot(du, du) + dot(dv, dv));
    float roughness = clamp(perceptualRoughness * perceptualRoughness, 0.015, 1.0);
    float kernelRoughness2 = min(2.0 * variance, kappa);
    float filteredRoughness2 = clamp(roughness * roughness + kernelRoughness2, 0.002, 1.0);
    return sqrt(sqrt(filteredRoughness2));
}

static float filamentD_GGX(float rough, float ndh, float3 N, float3 H)
{
    float a = rough * rough;
    float3 NxH = cross(N, H);
    float oneMinusNoHSquared = dot(NxH, NxH);
    float k = ndh * a;
    float d = a / max(oneMinusNoHSquared + k * k, 1e-4);
    return min(d * d * (1.0 / 3.14159265), 64.0);
}

static float filamentSpecularAO(float ndv, float ao, float rough)
{
    return clamp(pow(ndv + ao, exp2(-16.0 * rough - 1.0)) - 1.0 + ao, 0.0, 1.0);
}

static float3 PBRNeutralToneMapping(float3 color)
{
    const float startCompression = 0.80 - 0.04;
    const float desaturation = 0.15;
    float x = min(color.r, min(color.g, color.b));
    float offset = (x < 0.08) ? (x - 6.25 * x * x) : 0.04;
    color -= offset;
    float peak = max(color.r, max(color.g, color.b));
    if (peak < startCompression) { return max(color, float3(0.0)); }
    const float d = 1.0 - startCompression;
    float newPeak = 1.0 - (d * d) / (peak + d - startCompression);
    color *= newPeak / max(peak, 1e-5);
    float g = 1.0 - 1.0 / (desaturation * (peak - newPeak) + 1.0);
    return mix(color, newPeak * float3(1.0), g);
}

static float3 filmicGrade(float3 hdr, float exposure, float vibrance)
{
    float3 x = max(hdr * exposure * 0.94, float3(0.0));
    float3 neu = PBRNeutralToneMapping(x);
    float3 aces = clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
    float3 mapped = clamp(mix(neu, aces, 0.24), 0.0, 0.985);

    float luma = dot(mapped, float3(0.2126, 0.7152, 0.0722));
    float maxC = max(mapped.r, max(mapped.g, mapped.b));
    float minC = min(mapped.r, min(mapped.g, mapped.b));
    float sat = maxC - minC;
    float boost = mix(vibrance, 1.0 + (vibrance - 1.0) * 0.42, clamp(sat * 1.35, 0.0, 1.0));
    mapped = clamp(mix(float3(luma), mapped, boost), 0.0, 0.985);

    mapped = pow(max(mapped, float3(0.0)), float3(1.0 / 2.2));
    mapped = clamp(mapped * mapped * (3.0 - 2.0 * mapped) * 0.07 + mapped * 0.93, 0.0, 0.98);
    return mapped;
}

// Vogel-disk rotated PCF on a depth2d atlas cascade tile (2x2 bilinear taps)
static float sampleCsmTile(depth2d<float> shadowMap, sampler shadowSampler,
                           float3 proj, float ndl, float uOff, float uScale,
                           float biasMul, float radMul, float2x2 rot, float shadowTexel)
{
    float slope = sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.25);
    float bias = clamp((0.00042 + 0.00088 * slope) * biasMul, 0.00032, 0.0042);
    float refZ = clamp(proj.z - bias, 0.0, 0.9999);
    float2 r = float2(shadowTexel * uScale, shadowTexel) * radMul;
    float uMin = uOff + shadowTexel * uScale * 1.5;
    float uMax = uOff + uScale - shadowTexel * uScale * 1.5;
    float vMin = shadowTexel * 1.5;
    float vMax = 1.0 - shadowTexel * 1.5;
    float2 baseUv = float2(uOff + proj.x * uScale, proj.y);
    float2 o0 = rot * float2( 0.86,  0.34) * r;
    float2 o1 = rot * float2(-0.36,  0.88) * r;
    float2 o2 = rot * float2(-0.84, -0.44) * r;
    float2 o3 = rot * float2( 0.44, -0.82) * r;
    float s = 0.0;
    s += shadowMap.sample_compare(shadowSampler, clamp(baseUv + o0, float2(uMin, vMin), float2(uMax, vMax)), refZ);
    s += shadowMap.sample_compare(shadowSampler, clamp(baseUv + o1, float2(uMin, vMin), float2(uMax, vMax)), refZ);
    s += shadowMap.sample_compare(shadowSampler, clamp(baseUv + o2, float2(uMin, vMin), float2(uMax, vMax)), refZ);
    s += shadowMap.sample_compare(shadowSampler, clamp(baseUv + o3, float2(uMin, vMin), float2(uMax, vMax)), refZ);
    return s * 0.25;
}

static float calcShadow(depth2d<float> shadowMap, sampler shadowSampler,
                        float4 ls0, float4 ls1, float ndl, float shadowTexel,
                        float hasCascade1, float useShadow, float2 fragPix)
{
    if (useShadow < 0.5) { return 1.0; }
    float ang = hash12(fragPix) * 6.2831853;
    float cs = cos(ang), sn = sin(ang);
    float2x2 rot = float2x2(float2(cs, -sn), float2(sn, cs));

    float c0Scale = (hasCascade1 > 0.5) ? 0.5 : 1.0;
    float3 p0 = (ls0.xyz / ls0.w) * 0.5 + 0.5;
    bool in0 = (p0.x > 0.01 && p0.x < 0.99 && p0.y > 0.01 && p0.y < 0.99 && p0.z > 0.0 && p0.z < 0.996);
    float w0 = 0.0;
    float s0 = 1.0;
    if (in0)
    {
        float e0 = min(min(p0.x, 1.0 - p0.x), min(p0.y, 1.0 - p0.y));
        w0 = smoothstep(0.01, 0.14, e0);
        s0 = sampleCsmTile(shadowMap, shadowSampler, p0, ndl, 0.0, c0Scale, 1.0, 1.25, rot, shadowTexel);
        if (w0 >= 0.999) { return s0; }
    }
    if (hasCascade1 > 0.5)
    {
        float3 p1 = (ls1.xyz / ls1.w) * 0.5 + 0.5;
        bool in1 = (p1.x > 0.015 && p1.x < 0.985 && p1.y > 0.015 && p1.y < 0.985 && p1.z > 0.0 && p1.z < 0.996);
        float s1 = 1.0;
        if (in1)
        {
            float e1 = min(min(p1.x, 1.0 - p1.x), min(p1.y, 1.0 - p1.y));
            float fade1 = smoothstep(0.015, 0.14, e1);
            s1 = mix(1.0, sampleCsmTile(shadowMap, shadowSampler, p1, ndl, 0.5, 0.5, 1.65, 1.45, rot, shadowTexel), fade1);
        }
        return mix(s1, s0, w0);
    }
    return mix(1.0, s0, w0);
}

static float4 sampleTriplanar(texture2d<float> albedo, sampler samp, float3 wp, float3 wn, float freq)
{
    float3 w = pow(abs(wn), float3(4.0));
    w /= max(w.x + w.y + w.z, 1e-4);
    float4 sx = albedo.sample(samp, wp.zy * freq);
    float4 sy = albedo.sample(samp, wp.xz * freq);
    float4 sz = albedo.sample(samp, wp.xy * freq);
    return sx * w.x + sy * w.y + sz * w.z;
}

fragment float4 fataka_pbr_fragment(
    VertexOut in                       [[stage_in]],
    texture2d<float> albedoTex         [[texture(0)]],
    depth2d<float> shadowMap           [[texture(1)]],
    texturecube<float> envMap          [[texture(2)]],
    texture2d<float> lacosteTex        [[texture(3)]],
    sampler linearSampler              [[sampler(0)]],
    sampler shadowSampler              [[sampler(1)]],
    constant FatakaFrame& frame        [[buffer(2)]],
    constant FatakaDraw& draw          [[buffer(3)]],
    bool frontFacing                   [[front_facing]])
{
    const float camDist = length(frame.camPosExposure.xyz - in.worldPos);
    const float nightFactor = frame.sunDirNight.w;
    const float3 L = normalize(frame.sunDirNight.xyz);

    // v13.0.0 contact-ellipse underbody blob (MatKind == 13)
    if (draw.matKind > 12.5)
    {
        float2 ell = (in.uv - float2(0.5)) * 2.0;
        float r2 = dot(ell, ell);
        float soft = 1.0 - smoothstep(0.08, 1.0, r2);
        float aOut = draw.baseColor.a * soft * soft;
        if (aOut < 0.008) { discard_fragment(); }
        return float4(0.012, 0.015, 0.024, aOut);
    }

    float3 geomN = normalize(frontFacing ? in.worldNormal : -in.worldNormal);

    float4 tex = float4(1.0);
    if (draw.hasTex > 0.5)
    {
        tex = (draw.triplanar > 0.001)
            ? sampleTriplanar(albedoTex, linearSampler, in.worldPos, geomN, draw.triplanar)
            : albedoTex.sample(linearSampler, in.uv);
    }
    // sRGB -> linear
    float3 texLin = pow(max(tex.rgb, float3(0.0)), float3(2.2));
    float3 albedo = draw.baseColor.rgb * in.color.rgb * texLin;
    bool isVehicleMat = (draw.matKind > 4.5 && draw.matKind < 5.5);
    if (isVehicleMat)
    {
        float3 darkGlassLin = float3(0.014, 0.022, 0.036);
        albedo = mix(darkGlassLin, albedo, clamp(tex.a, 0.0, 1.0));
    }
    float alpha = isVehicleMat ? 1.0 : (draw.baseColor.a * in.color.a * tex.a);
    if (!isVehicleMat && alpha < 0.02) { discard_fragment(); }

    float macroN = sin(in.worldPos.x * 0.11 + cos(in.worldPos.z * 0.09)) *
                   cos(in.worldPos.y * 0.14 - sin(in.worldPos.x * 0.07));
    float microH = dot(tex.rgb, float3(0.299, 0.587, 0.114));

    float rough = clamp(draw.roughness, 0.05, 1.0);
    float metal = draw.metallic;
    float3 emissive = draw.emissive.rgb;

    // Material-class finish (matches GLES3 material table 1..12)
    if (draw.matKind > 0.5 && draw.matKind < 1.5)
    {
        // 1: Maqam reinforced concrete — crisp panel seams
        float hJoint = 1.0 - smoothstep(0.0, 0.05, abs(fract(in.worldPos.y * 0.28) - 0.5) * 2.0);
        float vJoint = 1.0 - smoothstep(0.0, 0.035, abs(fract((in.worldPos.x + in.worldPos.z) * 0.16) - 0.5) * 2.0);
        float seamAO = max(hJoint * 0.16, vJoint * 0.08);
        albedo *= (0.95 + 0.05 * macroN) * (1.0 - seamAO);
        rough = clamp(rough + (1.0 - microH) * 0.12, 0.64, 0.96);
    }
    else if (draw.matKind > 1.5 && draw.matKind < 2.5)
    {
        // 2: Algiers limestone / plaster facade
        float baseAO = smoothstep(0.0, 2.6, max(in.localPos.y, 0.0));
        float upperLift = 0.97 + 0.04 * smoothstep(3.0, 14.0, max(in.localPos.y, 0.0));
        albedo *= (0.82 + 0.18 * baseAO) * upperLift * (0.95 + 0.05 * macroN);
        rough = clamp(rough + (0.5 - microH) * 0.12, 0.66, 0.96);
    }
    else if (draw.matKind > 2.5 && draw.matKind < 3.5)
    {
        // 3: Weathered Algiers asphalt (matte-satin)
        float tireTrack = 0.91 + 0.09 * cos(in.uv.x * 6.28318);
        float dampPatch = smoothstep(0.32, 0.84,
            sin(in.worldPos.x * 0.075 + sin(in.worldPos.z * 0.055) * 1.2) *
            cos(in.worldPos.z * 0.068 - cos(in.worldPos.x * 0.048) * 1.1) * 0.5 + 0.5);
        albedo *= mix(float3(0.96, 0.94, 0.91), float3(0.82, 0.81, 0.80), dampPatch * 0.32) * tireTrack * (0.96 + 0.04 * macroN);
        rough = clamp(mix(0.86, 0.52, dampPatch * 0.50), 0.48, 0.94);
    }
    else if (draw.matKind > 3.5 && draw.matKind < 4.5)
    {
        // 4: Architectural glass — Algiers apartment night rooms (2700K / TV blue)
        float2 winCell = floor(in.worldPos.xz * 0.36 + float2(0.0, in.worldPos.y * 0.29));
        float litSeed = hash12(winCell + floor(in.worldPos.y * 0.31));
        float tempSeed = hash12(winCell * 2.37 + 1.7);
        float litMask = step(0.46, litSeed) * smoothstep(0.08, 0.82, nightFactor);
        float3 warmLamp = float3(1.12, 0.74, 0.32);
        float3 softAmber = float3(0.98, 0.86, 0.66);
        float3 tvBlue = float3(0.54, 0.76, 1.18);
        float3 roomCol = float3(0.0);
        if (tempSeed < 0.24) { roomCol = tvBlue; } else { roomCol = mix(warmLamp, softAmber, tempSeed); }
        emissive += roomCol * litMask * (0.58 + 0.46 * litSeed);
        rough = 0.14;
        metal = 0.20;
    }
    else if (draw.matKind > 4.5 && draw.matKind < 5.5)
    {
        // 5: Showroom-opaque metallic automotive paint
        float dustH = 1.0 - smoothstep(0.05, 0.34, max(in.localPos.y, 0.0));
        albedo = mix(albedo, float3(0.20, 0.18, 0.16), dustH * 0.07);
        rough = clamp(mix(rough * 0.86, 0.62, dustH * 0.18), 0.13, 0.62);
        metal = clamp(metal, 0.08, 0.68);
    }
    else if (draw.matKind > 6.5 && draw.matKind < 7.5)
    {
        // 7: Signage / billboards / murals — self-lit print
        emissive += albedo * mix(0.04, 0.46, nightFactor);
        rough = 0.56;
    }
    else if (draw.matKind > 7.5 && draw.matKind < 8.5)
    {
        // 8: Human face & skin
        float skinM = clamp((albedo.r - albedo.b) * 2.6, 0.0, 1.0);
        rough = clamp(mix(max(rough, 0.58), 0.48, skinM * 0.55), 0.44, 0.80);
        metal = min(metal, 0.01);
    }
    else if (draw.matKind > 10.5 && draw.matKind < 11.5)
    {
        // 11.xx: Lacoste tracksuit on the 14-bone rig (fractional part = colorway preset 0..5)
        float pIdx = clamp(floor((draw.matKind - 11.0) * 12.5 + 0.5), 0.0, 5.0);
        float nx = in.restPos.x;
        float ny = in.restPos.y;
        float nz = in.restPos.z;
        float knit = 0.945 + 0.055 * sin(nx * 520.0) * cos(ny * 520.0);
        float foldShade = mix(0.82, 1.12, clamp(microH, 0.14, 0.96));
        float3 cWhite = float3(0.79, 0.80, 0.81) * knit * foldShade;
        float3 cBlack = float3(0.014, 0.016, 0.022) * knit * foldShade;
        float3 cLime  = float3(0.30, 0.58, 0.06) * knit;
        float3 cGold  = float3(0.68, 0.50, 0.10) * knit;
        float3 cAccent = float3(0.008, 0.098, 0.48);
        if (pIdx > 0.5 && pIdx < 1.5)      { cAccent = float3(0.006, 0.185, 0.068); }
        else if (pIdx > 1.5 && pIdx < 2.5) { cAccent = float3(0.62, 0.64, 0.66); }
        else if (pIdx > 2.5 && pIdx < 3.5) { cAccent = float3(0.032, 0.036, 0.045); }
        else if (pIdx > 3.5 && pIdx < 4.5) { cAccent = float3(0.24, 0.018, 0.042); }
        else if (pIdx > 4.5)               { cAccent = float3(0.024, 0.24, 0.48); }
        float3 cBlue = cAccent * knit * foldShade;

        bool isLowHand = (ny > 0.432 && ny < 0.548 && abs(nx) > 0.145);

        if (ny > 0.818)
        {
            rough = clamp(max(rough, 0.48), 0.45, 0.72);
            metal = 0.0;
        }
        else if (ny < 0.068)
        {
            if (ny < 0.024)               { albedo = float3(0.72, 0.72, 0.71); }
            else if (nz > 0.04 && ny < 0.050) { albedo = cAccent * 1.15; }
            else                          { albedo = float3(0.025, 0.028, 0.036); }
            rough = 0.58; metal = 0.02;
        }
        else if (ny >= 0.068 && ny < 0.495 && abs(nx) < 0.26 && !isLowHand)
        {
            float3 pants = cBlack;
            bool onOuterR = (nx > 0.066 && abs(nz) < 0.062);
            bool onOuterL = (nx < -0.066 && abs(nz) < 0.048);
            if (onOuterR)
            {
                if (ny > 0.315 && ny < 0.486)      { pants = (ny < 0.346) ? ((pIdx > 3.5 && pIdx < 4.5) ? cGold : cLime) : cWhite; }
                else if (ny <= 0.315 && ny > 0.078) { pants = cBlue; }
            }
            else if (onOuterL && abs(nz) < 0.024 && ny > 0.085 && ny < 0.482)
            {
                pants = (ny > 0.315) ? cWhite : cBlue;
            }
            if (nz < -0.015 && nx > 0.032 && nx < 0.062 && ny > 0.415 && ny < 0.436)
            {
                float cu = clamp(0.38 + (nx - 0.032) / 0.030 * 0.24, 0.0, 1.0);
                float cv = clamp(0.11 + (0.436 - ny) / 0.021 * 0.26, 0.0, 1.0);
                float3 ct = pow(max(lacosteTex.sample(linearSampler, float2(cu, cv)).rgb, float3(0.0)), float3(2.2));
                if (ct.g > ct.r + 0.02 && ct.g < 0.42) { pants = ct * 1.25; }
            }
            if (ny < 0.088) { pants *= 0.85; }
            albedo = pants;
            rough = 0.78; metal = 0.0;
        }
        else if (ny >= 0.495 && ny <= 0.818)
        {
            bool isHand = (ny < 0.548 && abs(nx) > 0.128);
            bool isZipMetal = false;
            if (!isHand)
            {
                if (nx < -0.098)
                {
                    if (ny < 0.568) { albedo = float3(0.022, 0.024, 0.030); }
                    else if (abs(nz) < 0.018 && ny > 0.59 && ny < 0.78) { albedo = cBlack; }
                    else { albedo = cWhite; }
                }
                else if (nx > 0.098)
                {
                    if (ny < 0.568 && ny > 0.558) { albedo = cWhite * 0.85; }
                    else if (ny > 0.755 && abs(nz) < 0.024) { albedo = cWhite; }
                    else { albedo = cBlack; }
                }
                else
                {
                    if (nz > 0.008)
                    {
                        float bu = clamp(0.50 + nx / 0.212, 0.02, 0.98);
                        float bv = clamp(1.0 - (ny - 0.500) / 0.312, 0.02, 0.98);
                        float3 lac = pow(max(lacosteTex.sample(linearSampler, float2(bu, bv)).rgb, float3(0.0)), float3(2.2));
                        if (pIdx > 0.5 && bv > 0.57 && lac.b > lac.r * 1.8 && lac.b > lac.g * 1.2)
                        {
                            float lumaB = clamp(lac.b / 0.46, 0.45, 1.25);
                            lac = cAccent * lumaB;
                        }
                        if (ny > 0.790) { lac = cWhite / max(foldShade, 0.1); }
                        if (ny < 0.518) { lac = mix(lac, cBlack / max(foldShade, 0.1), 0.78); }
                        albedo = lac * foldShade;
                    }
                    else
                    {
                        float3 front = (ny > 0.688) ? cWhite : cBlue;
                        if (abs(ny - 0.688) < 0.0045) { front = cBlack * 1.4; }
                        if (ny > 0.802) { front = cBlack; }
                        if (ny < 0.518) { front = mix(front, cBlack, 0.72); }
                        float pLine = abs((ny - 0.565) - (abs(nx) - 0.048) * 1.35);
                        if (abs(nx) > 0.046 && abs(nx) < 0.082 && pLine < 0.0032) { front = mix(front, cWhite, 0.55); }
                        if (nx > 0.022 && nx < 0.072 && ny > 0.712 && ny < 0.752)
                        {
                            float cu = clamp(0.375 + (nx - 0.022) / 0.050 * 0.250, 0.0, 1.0);
                            float cv = clamp(0.115 + (0.752 - ny) / 0.040 * 0.265, 0.0, 1.0);
                            float3 croc = pow(max(lacosteTex.sample(linearSampler, float2(cu, cv)).rgb, float3(0.0)), float3(2.2));
                            float isCroc = 1.0 - smoothstep(0.28, 0.55, (croc.r + croc.b) * 0.5);
                            front = mix(front, croc * foldShade * 1.15, isCroc);
                        }
                        if (abs(nx) < 0.0042)
                        {
                            front = (ny > 0.772 && ny < 0.790) ? float3(0.75, 0.77, 0.80) : float3(0.55, 0.57, 0.60);
                            isZipMetal = true; metal = 0.78; rough = 0.24;
                        }
                        else if (abs(nx) < 0.0075)
                        {
                            front *= 0.26;
                        }
                        albedo = front;
                    }
                }
                if (!isZipMetal) { rough = 0.76; metal = 0.0; }
            }
            else
            {
                rough = 0.52; metal = 0.0;
            }
        }
        else
        {
            // Head, face, fade haircut & neck — Algerian Black Moustache + stubble + brows
            rough = 0.50; metal = 0.0;
            if (nz < -0.018 && abs(nx) < 0.068 && ny > 0.838 && ny < 0.968)
            {
                float strand = 0.78 + 0.22 * sin(nx * 1450.0 + ny * 260.0 + sin(ny * 820.0) * 1.4);
                float pore   = 0.97 + 0.03 * sin(nx * 920.0) * cos(ny * 980.0);
                float3 hairCol = float3(0.014, 0.011, 0.009) * strand;

                float archY = 0.892 - 0.145 * (nx * nx) * 32.0;
                float mHalfH = mix(0.0072, 0.0038, clamp(abs(nx) / 0.029, 0.0, 1.0));
                float mDx = abs(nx) / 0.0295;
                float mDy = abs(ny - archY) / max(mHalfH, 0.001);
                float notch = exp(-((nx * nx) / 0.000018 + pow(ny - (archY + mHalfH * 0.85), 2.0) / 0.000012)) * 0.42;
                float mMask = (1.0 - smoothstep(0.68, 1.06, sqrt(mDx * mDx * 0.92 + mDy * mDy)))
                            * (1.0 - smoothstep(-0.040, -0.018, nz))
                            * clamp(1.0 - notch, 0.0, 1.0);
                float cornerL = exp(-(pow((abs(nx) - 0.0255) / 0.0055, 2.0) + pow((ny - 0.879) / 0.0095, 2.0)))
                              * (1.0 - smoothstep(-0.042, -0.022, nz)) * 0.58;
                float stache = clamp(max(mMask * 0.94, cornerL), 0.0, 0.95);

                float jawY = 0.862 + abs(nx) * 0.34;
                float chinDist = length(float2(nx / 0.038, (ny - 0.864) / 0.018));
                float soulPatch = exp(-(pow(nx / 0.0085, 2.0) + pow((ny - 0.871) / 0.0048, 2.0))) * 0.52;
                float stubbleNoise = 0.65 + 0.35 * fract(sin(dot(floor(float2(nx, ny) * 1900.0), float2(12.9898, 78.233))) * 43758.5453);
                float beard = clamp((1.0 - smoothstep(0.55, 1.08, chinDist)) * (1.0 - smoothstep(jawY - 0.004, jawY + 0.016, ny)) * 0.36
                                  + soulPatch, 0.0, 0.62) * (1.0 - smoothstep(-0.034, -0.016, nz)) * stubbleNoise;
                float lipHole = 1.0 - smoothstep(0.65, 1.0, length(float2(nx / 0.019, (ny - 0.879) / 0.0046)));
                beard *= (1.0 - lipHole * 0.85);

                float browX = abs(nx) - 0.0215;
                float browY = ny - (0.9315 - pow(browX * 14.0, 2.0) * 0.0032);
                float brow = (1.0 - smoothstep(0.62, 1.05, length(float2(browX / 0.0145, browY / 0.0032))))
                           * (1.0 - smoothstep(-0.045, -0.024, nz)) * 0.68 * strand;

                float totalHair = clamp(max(stache, max(beard, brow)), 0.0, 0.95);
                albedo = mix(albedo * pore, hairCol, totalHair);
                rough = mix(rough, 0.38, stache * 0.75 + brow * 0.4);
                rough = mix(rough, 0.34, lipHole * 0.55);
            }
        }
    }
    else if (draw.matKind > 11.5)
    {
        // 12: Embroidered ripstop Algerian flag cloth
        float rip = 0.94 + 0.06 * sin(in.uv.x * 240.0) * sin(in.uv.y * 160.0);
        albedo *= rip;
        rough = 0.82;
        metal = 0.0;
    }
    else if (draw.matKind > 8.5)
    {
        // 9: Woven cotton pique cloth
        float knit = 0.96 + 0.04 * sin(in.uv.x * 160.0) * cos(in.uv.y * 160.0);
        albedo *= knit;
        rough = clamp(max(rough, 0.72), 0.68, 0.92);
        metal = 0.0;
    }
    else
    {
        // 0/6: micro-grain so nothing reads as flat plastic
        albedo *= (0.96 + 0.04 * macroN);
    }

    // Warm anti-whiteout clamps (facades never chalk to blown white)
    if (draw.matKind < 4.5)
    {
        albedo = min(albedo, float3(0.56, 0.53, 0.48));
        float lumW = dot(albedo, float3(0.3, 0.59, 0.11));
        albedo = mix(albedo, albedo * float3(0.96, 0.92, 0.85), smoothstep(0.38, 0.56, lumW));
    }
    else if (draw.matKind < 6.5)
    {
        albedo = min(albedo, float3(0.64, 0.63, 0.61));
    }

    float3 V = normalize(frame.camPosExposure.xyz - in.worldPos);
    float geomNdv = max(dot(geomN, V), 0.0);

    // Derivative micro-relief (faded by distance so facades stay clean)
    float3 N = geomN;
    if (draw.hasTex > 0.5 && draw.bumpStrength > 0.001 && draw.matKind < 4.5)
    {
        float3 dPdx = dfdx(in.worldPos);
        float3 dPdy = dfdy(in.worldPos);
        float dHdx = dfdx(microH);
        float dHdy = dfdy(microH);
        float3 r1 = cross(dPdy, geomN);
        float3 r2 = cross(geomN, dPdx);
        float det = dot(dPdx, r1);
        float absDet = abs(det);
        if (absDet > 1e-5)
        {
            float3 surfGrad = sign(det) * (dHdx * r1 + dHdy * r2);
            float gradLen = length(surfGrad);
            float maxGrad = absDet * 0.48;
            if (gradLen > maxGrad) { surfGrad *= (maxGrad / max(gradLen, 1e-6)); }
            float distFade = (1.0 - smoothstep(14.0, 56.0, length(frame.camPosExposure.xyz - in.worldPos)))
                           * smoothstep(0.20, 0.56, geomNdv);
            N = normalize(absDet * geomN - draw.bumpStrength * 0.40 * distFade * surfGrad);
        }
    }

    float aaRough = filamentSpecularAA(N, rough);
    float aaCoatRough = filamentSpecularAA(geomN, 0.14);

    float3 H = normalize(L + V);
    float ndl = max(dot(N, L), 0.0);
    float ndv = max(dot(N, V), 0.001);
    float ndh = max(dot(N, H), 0.0);
    float hdv = max(dot(H, V), 0.0);

    float D = filamentD_GGX(aaRough, ndh, N, H);
    float3 F0 = mix(float3(0.04), albedo, metal);
    float3 F = F0 + (1.0 - F0) * pow(1.0 - hdv, 5.0);
    float k = (aaRough + 1.0) * (aaRough + 1.0) * 0.125;
    float G = (ndv / (ndv * (1.0 - k) + k)) * (ndl / (ndl * (1.0 - k) + k));
    float3 spec = (D * F * G) / (4.0 * ndv * ndl + 0.004);

    float3 R = reflect(-V, N);
    float baseCavity = clamp(smoothstep(0.0, 0.45, max(in.localPos.y, 0.0)) * 0.35 + 0.65, 0.45, 1.0);
    float specAO = filamentSpecularAO(ndv, baseCavity, aaRough);
    float3 envSpecRaw = envMap.sample(linearSampler, R, level(clamp(aaRough * 4.0, 0.0, 4.0))).rgb * 2.4 * specAO;
    float3 envIrradRaw = envMap.sample(linearSampler, N, level(4.0)).rgb * 2.85;

    float3 clearcoatEnv = float3(0.0);
    if (draw.clearcoat > 0.01)
    {
        float ccD = filamentD_GGX(aaCoatRough, max(dot(geomN, H), 0.0), geomN, H);
        float ccF = 0.04 + 0.96 * pow(1.0 - hdv, 5.0);
        spec += float3(min(ccD * ccF * 0.24 * draw.clearcoat, 0.85));
        float fresRim = (0.04 + 0.56 * pow(1.0 - ndv, 4.5)) * draw.clearcoat * specAO;
        float3 ccCube = envMap.sample(linearSampler, R, level(clamp(aaCoatRough * 3.2, 0.25, 3.0))).rgb * 2.3;
        float ccLuma = dot(ccCube, float3(0.299, 0.587, 0.114));
        float3 ccBalanced = mix(float3(ccLuma), ccCube, 0.38);
        clearcoatEnv = ccBalanced * fresRim * mix(isVehicleMat ? 0.22 : 0.30, 0.14, nightFactor);
    }
    spec = min(spec, float3(1.15));

    float3 kD = (float3(1.0) - F) * (1.0 - metal);
    float shadow = (ndl > 0.001) ? calcShadow(shadowMap, shadowSampler, in.lightSpace, in.lightSpace1,
                                              max(dot(geomN, L), 0.0), frame.shadowTexel,
                                              frame.hasCascade1, frame.useShadow, in.position.xy) : 0.0;
    float3 direct = (kD * albedo / 3.14159265 + spec) * frame.sunColor.rgb * ndl * mix(0.04, 1.0, shadow);

    // Glass windows & grounded vehicle sheen bands
    if (draw.matKind > 3.5 && draw.matKind < 4.5)
    {
        float fresWin = 0.12 + 0.62 * pow(1.0 - ndv, 3.6);
        float3 winRefl = mix(frame.skyColor.rgb * 1.05, frame.fogColorFogStart.rgb * 0.88, clamp(1.0 - max(R.y, 0.0) * 1.8, 0.0, 1.0));
        direct += winRefl * fresWin * (1.0 - nightFactor * 0.72) * 0.36;
        direct += frame.sunColor.rgb * min(filamentD_GGX(aaCoatRough, ndh, N, H) * 0.09, 0.45) * mix(0.1, 1.0, shadow);
    }
    else if (draw.matKind > 4.5 && draw.matKind < 5.5)
    {
        float fresCar = 0.03 + 0.36 * pow(1.0 - ndv, 4.0) * specAO;
        float horizBand = smoothstep(-0.12, 0.18, R.y);
        float3 groundDark = mix(float3(0.08, 0.085, 0.095), float3(0.14, 0.13, 0.12), 1.0 - nightFactor);
        float3 skyBand = mix(frame.fogColorFogStart.rgb * 0.58, frame.skyColor.rgb * 0.68, clamp(R.y * 1.4, 0.0, 1.0));
        float3 groundedRefl = mix(groundDark, skyBand, horizBand);
        direct += groundedRefl * fresCar * mix(0.28, 0.18, nightFactor);
    }
    // Foliage subsurface transmission
    if (draw.matKind > 5.5 && draw.matKind < 6.5)
    {
        float wrapLeaf = clamp((dot(N, L) + 0.45) / 1.45, 0.0, 1.0);
        float backLit = pow(max(dot(-L, V), 0.0), 3.2) * 0.38;
        direct += albedo * float3(1.08, 1.24, 0.62) * frame.sunColor.rgb * (backLit * 0.34 + max(wrapLeaf - ndl, 0.0) * 0.22) * mix(0.35, 1.0, shadow);
    }
    // Human skin dual-lobe SSS + rim
    else if (draw.matKind > 7.5 && draw.matKind < 8.5)
    {
        float wrap = clamp((dot(N, L) + 0.54) / 1.54, 0.0, 1.0);
        float sssBand = clamp(wrap - ndl, 0.0, 1.0);
        float skinMask = clamp((albedo.r - albedo.b) * 2.8, 0.0, 1.0);
        float3 sssTint = mix(float3(0.92, 0.90, 0.88), float3(1.30, 0.56, 0.36), skinMask);
        direct += albedo * sssTint * frame.sunColor.rgb * sssBand * mix(0.14, 0.32, skinMask) * mix(0.28, 1.0, shadow);
        float skinOil = pow(ndh, 28.0) * skinMask * 0.11 * mix(0.15, 1.0, shadow);
        direct += frame.sunColor.rgb * float3(1.0, 0.92, 0.84) * skinOil;
        float rimLit = pow(1.0 - ndv, 3.0) * (0.38 + 0.62 * max(dot(V, -L), 0.0));
        direct += mix(frame.skyColor.rgb * 0.55, frame.sunColor.rgb * float3(1.08, 0.80, 0.58), max(dot(V, -L), 0.0)) * rimLit * 0.22 * mix(0.35, 1.0, shadow);
    }
    // Flag backlit translucency
    else if (draw.matKind > 11.5)
    {
        float backGlow = pow(max(dot(-L, V), 0.0), 2.4) * 0.72 + 0.22 * max(dot(-N, L), 0.0);
        direct += albedo * float3(1.06, 1.03, 0.96) * frame.sunColor.rgb * backGlow * mix(0.45, 1.0, shadow);
        float fabricRim = pow(1.0 - ndv, 2.8) * 0.18;
        direct += mix(albedo, float3(0.95), 0.35) * frame.skyColor.rgb * fabricRim;
    }
    // Woven cloth micro-sheen
    else if (draw.matKind > 8.5)
    {
        float isHeadSkin = smoothstep(0.80, 0.84, in.restPos.y);
        float sheen = pow(1.0 - ndv, 3.1) * mix(0.20, 0.08, isHeadSkin);
        direct += mix(albedo, float3(0.96), 0.28) * frame.skyColor.rgb * sheen;
        if (isHeadSkin > 0.05)
        {
            float wrapH = clamp((dot(N, L) + 0.48) / 1.48, 0.0, 1.0);
            float sssH = clamp(wrapH - ndl, 0.0, 1.0);
            direct += albedo * float3(1.22, 0.56, 0.38) * frame.sunColor.rgb * sssH * 0.26 * isHeadSkin * mix(0.25, 1.0, shadow);
        }
        float heroRim = pow(1.0 - ndv, 3.4) * (0.28 + 0.72 * max(dot(V, -L), 0.0));
        direct += frame.sunColor.rgb * float3(1.0, 0.88, 0.72) * heroRim * 0.16 * mix(0.30, 1.0, shadow);
    }
    // Brushed-steel glint (9mm slide / Krondari blade)
    if (metal > 0.72 && rough < 0.34)
    {
        float steelStreak = pow(max(dot(normalize(N + float3(0.0, 0.14 * sin(in.localPos.z * 90.0), 0.0)), H), 0.0), 96.0);
        direct += frame.sunColor.rgb * mix(float3(0.88, 0.92, 0.98), albedo, 0.4) * steelStreak * 0.38 * mix(0.25, 1.0, shadow);
    }

    // IBL ambient (energy-conserving) + clearcoat
    float hemi = N.y * 0.5 + 0.5;
    float cavityAO = mix(0.52, 1.0, clamp(microH * 0.62 + 0.38, 0.0, 1.0));
    float3 shadowCol = mix(float3(0.34, 0.40, 0.52), float3(1.0), shadow);
    float3 baseHemi = mix(frame.bounceColor.rgb, frame.skyColor.rgb, hemi);
    float3 envDiff = mix(baseHemi, envIrradRaw * 0.48, 0.36) * cavityAO * shadowCol;
    float3 ambient = albedo * envDiff * (1.0 - metal * 0.62);

    float3 F_ibl = F0 + (max(float3(1.0 - rough), F0) - F0) * pow(1.0 - ndv, 5.0);
    float specLuma = dot(envSpecRaw, float3(0.299, 0.587, 0.114));
    float3 envSpecCol = mix(float3(specLuma), envSpecRaw, mix(0.54, 0.78, metal));
    float iblGain = mix(0.52, 0.92, metal) * mix(1.0, 0.42, rough * rough);
    ambient += envSpecCol * F_ibl * iblGain * mix(0.58, 1.0, shadow) + clearcoatEnv;

    // Dynamic point lights (0 = flame/muzzle, 1 = vehicle LEDs, 2 = police beacon)
    float3 ptLight = float3(0.0);
    if (frame.pointLightPosR0.w > 0.01)
    {
        float3 d0 = frame.pointLightPosR0.xyz - in.worldPos;
        float dist0 = length(d0);
        float att0 = clamp(1.0 - dist0 / frame.pointLightPosR0.w, 0.0, 1.0);
        att0 = att0 * att0;
        ptLight += albedo * frame.pointLightCol0.rgb * max(dot(N, d0 / max(dist0, 0.001)), 0.16) * att0;
    }
    if (frame.pointLightPosR1.w > 0.01)
    {
        float3 d1 = frame.pointLightPosR1.xyz - in.worldPos;
        float dist1 = length(d1);
        float att1 = clamp(1.0 - dist1 / frame.pointLightPosR1.w, 0.0, 1.0);
        att1 = att1 * att1;
        ptLight += albedo * frame.pointLightCol1.rgb * max(dot(N, d1 / max(dist1, 0.001)), 0.22) * att1;
    }
    if (frame.pointLightPosR2.w > 0.01)
    {
        float3 d2 = frame.pointLightPosR2.xyz - in.worldPos;
        float dist2 = length(d2);
        float att2 = clamp(1.0 - dist2 / frame.pointLightPosR2.w, 0.0, 1.0);
        att2 = att2 * att2;
        ptLight += albedo * frame.pointLightCol2.rgb * max(dot(N, d2 / max(dist2, 0.001)), 0.25) * att2;
    }

    float3 color = direct + ambient + ptLight + emissive;

    // Ground-contact AO anchoring props & feet
    float contactAO = mix(0.70, 1.0, smoothstep(0.0, 0.52, max(in.localPos.y, 0.0)));
    if (draw.matKind < 2.5 || draw.matKind > 7.5) { color *= mix(1.0, contactAO, 0.52); }

    // HDR highlight rolloff (LEDs/sun halos only)
    float hiLum = max(dot(color, float3(0.2126, 0.7152, 0.0722)) - 1.35, 0.0);
    color += float3(1.04, 0.92, 0.76) * min(hiLum * 0.045, 0.11) * mix(1.0, 0.55, nightFactor);

    // Mediterranean aerial perspective + sun-shaft glow
    float camDistP = length(frame.camPosExposure.xyz - in.worldPos);
    float fogLinear = clamp((camDistP - frame.fogColorFogStart.w * 0.60) / max(frame.fogEnd - frame.fogColorFogStart.w * 0.60, 1.0), 0.0, 1.0);
    float heightMist = exp(-max(in.worldPos.y - 2.0, 0.0) * 0.030) * (1.0 - exp(-camDistP * 0.0018)) * 0.14;
    float fogT = clamp(smoothstep(0.0, 1.0, fogLinear) * 0.54 + heightMist, 0.0, 0.58);
    if (isVehicleMat) { fogT *= 0.62; }
    float sunAlign = pow(max(dot(-V, L), 0.0), 4.0);
    float dayAmt = 1.0 - nightFactor;
    float shaftGlow = 0.0;
    if (frame.screenParams.w > 0.5 && dayAmt > 0.08)
    {
        float lowSun = clamp(1.22 - L.y * 1.65, 0.10, 1.0);
        float distMask = clamp((camDistP - 18.0) / 160.0, 0.0, 1.0);
        shaftGlow = pow(max(dot(-V, L), 0.0), 7.5) * lowSun * distMask * dayAmt * mix(0.45, 1.0, shadow);
    }
    float3 coolDist = mix(frame.fogColorFogStart.rgb, frame.skyColor.rgb * 0.92, 0.22 * dayAmt);
    float3 dustyHazeCol = mix(coolDist, float3(0.96, 0.85, 0.68), (0.18 + 0.36 * sunAlign) * dayAmt)
                        + frame.sunColor.rgb * sunAlign * (0.28 * dayAmt);
    color = mix(color, dustyHazeCol, fogT) + frame.sunColor.rgb * float3(1.02, 0.89, 0.70) * shaftGlow * 0.08;

    // Khronos PBR Neutral + soft ACES + warm balance + vignette/dither
    float3 warmBalance = mix(float3(1.015, 0.995, 0.955), float3(0.95, 0.97, 1.04), nightFactor);
    float3 outCol = filmicGrade(color * warmBalance, frame.camPosExposure.w,
                                mix(1.05, 1.13, nightFactor) * clamp(frame.vibrance, 0.90, 1.12));
    if (frame.screenParams.z > 0.5)
    {
        float2 sc = in.position.xy * frame.screenParams.xy * 2.0 - 1.0;
        float vig = clamp(dot(sc, sc) * 0.095, 0.0, 0.15);
        outCol *= (1.0 - vig);
        float dither = (hash12(in.position.xy) - 0.5) * (0.35 / 255.0);
        outCol = clamp(outCol + float3(dither), 0.0, 0.985);
    }
    return float4(outCol, isVehicleMat ? 1.0 : alpha);
}

// ============================================================================
// Shadow-pass entry points (depth-only). Reuses the full vertex rig so skinned /
// wheel / wind casters match the camera pass exactly; fragment writes nothing.
// ============================================================================
fragment float4 fataka_shadow_fragment()
{
    return float4(0.0);
}
