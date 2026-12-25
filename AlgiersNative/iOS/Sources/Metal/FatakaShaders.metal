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
    float    pad0;           // rainAmount (0..1)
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
    float coatScale = 1.0; // v21.0.0 FORZA-GRADE: paint finish scales the clearcoat layer
    float rainWetRoad = 0.0;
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
        float puddleField = sin(in.worldPos.x * 0.11 + sin(in.worldPos.z * 0.07) * 1.4)
                          * cos(in.worldPos.z * 0.095 - sin(in.worldPos.x * 0.06) * 1.2);
        rainWetRoad = clamp(frame.pad0, 0.0, 1.0) * smoothstep(0.48, 0.82, puddleField);
        albedo *= mix(1.0, 0.73, rainWetRoad * 0.42);
        rough = clamp(mix(0.86, 0.52, dampPatch * 0.50), 0.48, 0.94);
        rough = mix(rough, 0.20, rainWetRoad * 0.82);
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
        // 5.x: v21.0.0 FORZA-GRADE Paint Finish Classes (fractional band selects finish)
        //   5.0 Metallic, 5.1 Pearlescent, 5.2 Candy tri-coat, 5.3 Matte, 5.4 Frozen Pearl
        float paintFinish = clamp(floor((draw.matKind - 5.0) * 10.0 + 0.5), 0.0, 4.0);
        float dustH = 1.0 - smoothstep(0.05, 0.34, max(in.localPos.y, 0.0));
        albedo = mix(albedo, float3(0.20, 0.18, 0.16), dustH * 0.07);
        float3 V5 = normalize(frame.camPosExposure.xyz - in.worldPos);
        float ndvF = max(dot(geomN, V5), 0.0);
        if (paintFinish < 0.5)
        {
            metal = clamp(max(metal, 0.62), 0.55, 0.78);
            rough = clamp(rough * 0.82, 0.14, 0.50);
            rough *= (0.90 + 0.20 * microH);           // orange-peel depth under clear
        }
        else if (paintFinish < 1.5)
        {
            metal = clamp(max(metal, 0.30), 0.22, 0.45);
            rough = clamp(rough * 0.70, 0.16, 0.45);
            float hue = pow(1.0 - ndvF, 1.7);
            float3 irid = 0.5 + 0.5 * cos(6.28318 * (float3(0.0, 0.33, 0.67) + hue * 1.28 + 0.12));
            albedo = mix(albedo, albedo * (0.72 + 0.55 * irid) + irid * 0.055, 0.62);
        }
        else if (paintFinish < 2.5)
        {
            metal = clamp(max(metal, 0.34), 0.25, 0.50);
            rough = clamp(rough * 0.62, 0.12, 0.40);
            float lum = dot(albedo, float3(0.3333));
            albedo = clamp(float3(lum) + (albedo - float3(lum)) * 1.42, 0.0, 1.0) * 0.82;
            coatScale = 1.35;
        }
        else if (paintFinish < 3.5)
        {
            metal = clamp(metal, 0.0, 0.12);
            rough = clamp(rough * 2.50 + 0.18, 0.48, 0.68);
            coatScale = 0.0;
        }
        else
        {
            metal = clamp(max(metal, 0.22), 0.15, 0.34);
            rough = clamp(rough * 1.55 + 0.08, 0.36, 0.55);
            coatScale = 0.35;
            float hue = pow(1.0 - ndvF, 2.1);
            float3 irid = 0.5 + 0.5 * cos(6.28318 * (float3(0.15, 0.48, 0.81) + hue * 0.90));
            albedo = mix(albedo, albedo * (0.82 + 0.30 * irid), 0.50);
        }
        rough = clamp(mix(rough, 0.62, dustH * 0.18), 0.10, 0.72);
        metal = clamp(metal, 0.0, 0.78);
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
    float ccAmount = draw.clearcoat * coatScale;
    if (ccAmount > 0.01)
    {
        float ccD = filamentD_GGX(aaCoatRough, max(dot(geomN, H), 0.0), geomN, H);
        float ccF = 0.04 + 0.96 * pow(1.0 - hdv, 5.0);
        spec += float3(min(ccD * ccF * 0.24 * ccAmount, 0.85));
        float fresRim = (0.04 + 0.56 * pow(1.0 - ndv, 4.5)) * ccAmount * specAO;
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
    if (rainWetRoad > 0.01)
    {
        float wetFresnel = 0.025 + 0.72 * pow(1.0 - ndv, 5.0);
        float3 wetSky = envMap.sample(linearSampler, reflect(-V, N), level(mix(2.6, 0.65, rainWetRoad))).rgb * 2.0;
        ambient += wetSky * wetFresnel * rainWetRoad * 0.22;
    }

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

// ============================================================================
// Sky dome — fullscreen procedural sky (Rayleigh + Mie + cumulus/cirrus + sun/moon)
// Faithful port of kSkyFrag. Runs before any opaque geometry; depth test off.
// ============================================================================
struct FatakaSky
{
    float4 camFwd;      // xyz
    float4 camRight;    // xyz
    float4 camUp;       // xyz
    float4 zenithCol;   // rgb
    float4 horizonCol;  // rgb
    float4 sunDiscCol;  // rgb
    float4 misc;        // x = tanHalfFov, y = aspect, z = time (seconds), w = nightFactor 0..1
    float4 sunDir;      // xyz
    float4 screenParams; // x = 1/viewW, y = 1/viewH, z = polishOn, w = shaftsOn
};

struct SkyVertexOut
{
    float4 position [[position]];
    float2 ndc;
};

vertex SkyVertexOut fataka_sky_vertex(uint vid [[vertex_id]])
{
    // Explicit selects — never dynamically index a local array in MSL.
    SkyVertexOut out;
    float2 p = float2(-1.0, -1.0);
    if (vid == 1u)      { p = float2(1.0, -1.0); }
    else if (vid == 2u) { p = float2(-1.0, 1.0); }
    else if (vid >= 3u) { p = float2(1.0, 1.0); }
    out.position = float4(p, 0.9999, 1.0);
    out.ndc = p;
    return out;
}

static float hash21(float2 p)
{
    p = fract(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

static float noise2(float2 p)
{
    float2 i = floor(p);
    float2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash21(i), hash21(i + float2(1.0, 0.0)), f.x),
               mix(hash21(i + float2(0.0, 1.0)), hash21(i + float2(1.0, 1.0)), f.x), f.y);
}

// 4-octave rotated domain-warped fbm for soft photographic cumulus clouds
static float fbmSky(float2 p)
{
    const float2x2 kSkyRot = float2x2(float2(0.80, -0.60), float2(0.60, 0.80));
    float v = 0.500 * noise2(p); p = kSkyRot * p * 2.03 + float2(1.7, 9.2);
    v += 0.265 * noise2(p);      p = kSkyRot * p * 2.05 + float2(8.3, 2.8);
    v += 0.145 * noise2(p);      p = kSkyRot * p * 2.02 + float2(3.1, 6.4);
    v += 0.090 * noise2(p);
    return v;
}

// Physical Rayleigh + Cornette-Shanks Mie scattering (wwwtyro/glsl-atmosphere, Unlicense)
static float2 raySphereAtmo(float3 r0, float3 rd, float sr)
{
    float b = 2.0 * dot(rd, r0);
    float c = dot(r0, r0) - sr * sr;
    float d = b * b - 4.0 * c;
    if (d < 0.0) { return float2(1e5, -1e5); }
    float s = sqrt(d);
    return float2((-b - s) * 0.5, (-b + s) * 0.5);
}

static float3 physicalAtmosphere(float3 rd, float3 sunDir)
{
    const float rPlanet = 6371e3;
    const float rAtmos  = 6471e3;
    const float3 kRlh   = float3(5.5e-6, 13.0e-6, 22.4e-6);
    const float kMie    = 18.0e-6;
    const float shRlh   = 8.0e3;
    const float shMie   = 1.2e3;
    const float g       = 0.78;
    const float iSun    = 21.0;

    float3 r0 = float3(0.0, rPlanet + 140.0, 0.0);
    float2 p = raySphereAtmo(r0, rd, rAtmos);
    if (p.x > p.y) { return float3(0.0); }
    float stepSz = (p.y - max(p.x, 0.0)) / 6.0;
    float tCur = max(p.x, 0.0);
    float3 totRlh = float3(0.0);
    float3 totMie = float3(0.0);
    float iOdR = 0.0, iOdM = 0.0;

    float mu = dot(rd, sunDir);
    float mumu = mu * mu;
    float gg = g * g;
    float pRlh = 3.0 / (16.0 * 3.14159265) * (1.0 + mumu);
    float pMie = 3.0 / (8.0 * 3.14159265) * ((1.0 - gg) * (mumu + 1.0)) / (pow(max(1.0 + gg - 2.0 * mu * g, 0.02), 1.5) * (2.0 + gg));

    for (int i = 0; i < 6; ++i)
    {
        float3 ip = r0 + rd * (tCur + stepSz * 0.5);
        float ih = max(length(ip) - rPlanet, 0.0);
        float odR = exp(-ih / shRlh) * stepSz;
        float odM = exp(-ih / shMie) * stepSz;
        iOdR += odR; iOdM += odM;

        float jStep = raySphereAtmo(ip, sunDir, rAtmos).y * 0.5;
        float jOdR = 0.0, jOdM = 0.0;
        for (int j = 0; j < 2; ++j)
        {
            float3 jp = ip + sunDir * ((float(j) + 0.5) * jStep);
            float jh = max(length(jp) - rPlanet, 0.0);
            jOdR += exp(-jh / shRlh) * jStep;
            jOdM += exp(-jh / shMie) * jStep;
        }
        float3 attn = exp(-(kMie * (iOdM + jOdM) * 1.11 + kRlh * (iOdR + jOdR)));
        totRlh += odR * attn;
        totMie += odM * attn;
        tCur += stepSz;
    }
    return iSun * (pRlh * kRlh * totRlh + pMie * kMie * totMie);
}

fragment float4 fataka_sky_fragment(
    SkyVertexOut in                     [[stage_in]],
    constant FatakaSky& sky             [[buffer(4)]])
{
    const float tanHalfFov = sky.misc.x;
    const float aspect = sky.misc.y;
    const float timeS = sky.misc.z;
    const float nightFactor = sky.misc.w;
    const float3 fwd = sky.camFwd.xyz;
    const float3 right = sky.camRight.xyz;
    const float3 up = sky.camUp.xyz;
    const float3 L = normalize(sky.sunDir.xyz);

    float3 dir = normalize(fwd + in.ndc.x * aspect * tanHalfFov * right + in.ndc.y * tanHalfFov * up);
    float elev = clamp(dir.y, 0.0, 1.0);
    float sunCos = max(dot(dir, L), 0.0);
    float antiSunCos = max(dot(dir, -L), 0.0);
    float dayAmt = 1.0 - nightFactor;
    float sunsetBand = clamp(1.0 - abs(L.y - 0.17) * 3.0, 0.0, 1.0) * (1.0 - nightFactor * 0.72);

    // True physical Rayleigh + Mie sky blended with the Algiers artistic palette
    float3 physDir = normalize(float3(dir.x, max(dir.y, 0.008), dir.z));
    float3 physSky = physicalAtmosphere(physDir, normalize(float3(L.x, max(L.y, 0.025), L.z)));
    float3 artMid = mix(sky.horizonCol.rgb, sky.zenithCol.rgb, 0.52);
    float3 artSky = mix(sky.horizonCol.rgb, artMid, smoothstep(0.0, 0.22, elev));
    artSky = mix(artSky, sky.zenithCol.rgb, pow(elev, 0.56));
    float3 col = mix(artSky, mix(artSky, physSky * 0.86, 0.68), dayAmt);

    // Warm humid Mediterranean marine horizon + sodium/LED night city glow
    float marineBand = exp(-elev * 13.0);
    float3 marineTint = mix(float3(0.84, 0.89, 0.94), float3(0.085, 0.078, 0.095), nightFactor);
    marineTint = mix(marineTint, float3(0.98, 0.74, 0.48), sunsetBand * 0.74);
    col = mix(col, marineTint * (0.82 + 0.18 * sunCos), marineBand * mix(0.32, 0.55, nightFactor));

    // Golden-rose sunset arc + anti-solar Belt of Venus
    float3 sunsetGlow = mix(float3(1.02, 0.46, 0.18), float3(0.46, 0.24, 0.50), smoothstep(0.02, 0.30, elev));
    col += sunsetGlow * (0.20 + 0.48 * pow(sunCos, 2.2)) * sunsetBand * (1.0 - smoothstep(0.0, 0.44, elev));
    float venusBand = smoothstep(0.01, 0.09, elev) * (1.0 - smoothstep(0.09, 0.26, elev)) * pow(antiSunCos, 1.6);
    col += float3(0.38, 0.20, 0.32) * venusBand * sunsetBand * 0.34;

    // Clean photospheric solar disc & natural soft corona
    float sunHalo = pow(sunCos, 160.0) * 0.52 + pow(sunCos, 18.0) * 0.11;
    col += sky.sunDiscCol.rgb * sunHalo * dayAmt;
    float discMask = smoothstep(0.9990, 0.99968, sunCos);
    col += sky.sunDiscCol.rgb * float3(1.10, 1.03, 0.92) * discMask * 2.60 * dayAmt;

    // Layer 1: high-altitude silky Mediterranean cirrus streaks
    if (dir.y > 0.025)
    {
        float2 cuv = dir.xz / (dir.y + 0.18) * 0.72 + float2(timeS * 0.0014, timeS * 0.0007);
        float warpC = noise2(cuv * 1.4);
        float ci = fbmSky(cuv * float2(0.84, 2.55) + float2(warpC * 0.35, -warpC * 0.20));
        float ciMask = smoothstep(0.55, 0.84, ci) * smoothstep(0.025, 0.22, dir.y) * (1.0 - smoothstep(0.66, 0.99, dir.y));
        float3 ciCol = mix(float3(0.94, 0.96, 1.00), float3(0.11, 0.13, 0.20), nightFactor);
        ciCol = mix(ciCol, sky.sunDiscCol.rgb * 1.04, clamp(sunsetBand * 0.74 + pow(sunCos, 3.0) * 0.26, 0.0, 0.88));
        col = mix(col, ciCol, ciMask * 0.30);
    }

    // Layer 2: soft volumetric 2-tap sun-marched Mediterranean cumulus
    if (dir.y > 0.03)
    {
        float2 baseUv = dir.xz / (dir.y + 0.22) * 1.18 + float2(timeS * 0.0032, -timeS * 0.0014);
        float2 qWarp = float2(noise2(baseUv * 1.15 + 3.1), noise2(baseUv * 1.15 - 2.4)) - 0.5;
        float c0 = fbmSky(baseUv + qWarp * 0.42);
        float dens = smoothstep(0.49, 0.80, c0);
        float horizFade = smoothstep(0.03, 0.24, dir.y);
        float cloudAlpha = dens * horizFade;
        if (cloudAlpha > 0.005)
        {
            float2 sunStep = L.xz * (0.12 / max(L.y + 0.38, 0.38));
            float cS1 = fbmSky(baseUv + qWarp * 0.42 + sunStep * 0.65);
            float cS2 = fbmSky(baseUv + qWarp * 0.42 + sunStep * 1.55);
            float optDepth = max(0.0, (cS1 - 0.45) * 1.85) + max(0.0, (cS2 - 0.45) * 1.45);
            float beer = exp(-optDepth * 1.18);
            float powder = 1.0 - exp(-dens * 3.0);
            float hgCloud = 0.28 + 0.72 * pow(sunCos, 3.5);
            float litFactor = clamp(mix(beer, beer * powder * 1.65, 0.50) * 0.88 + 0.22, 0.0, 1.0);
            float silverRim = smoothstep(0.47, 0.59, c0) * (1.0 - smoothstep(0.59, 0.75, c0)) * pow(sunCos, 4.5);

            float3 litCol  = mix(float3(0.99, 0.99, 0.98), float3(0.10, 0.12, 0.19), nightFactor);
            float3 nightBelly = float3(0.055, 0.052, 0.072);
            float3 ambBase = mix(mix(sky.zenithCol.rgb * 0.68, float3(0.52, 0.62, 0.76), 0.66), nightBelly, nightFactor);
            litCol  = mix(litCol,  sky.sunDiscCol.rgb * 1.08, clamp(pow(sunCos, 2.2) * 0.38 + sunsetBand * 0.68, 0.0, 0.88));
            ambBase = mix(ambBase, float3(0.48, 0.34, 0.40), sunsetBand * 0.46);

            float3 cloudCol = mix(ambBase, litCol, litFactor)
                            + sky.sunDiscCol.rgb * (silverRim * 0.95 + dens * (1.0 - dens) * hgCloud * 0.20) * dayAmt;
            cloudCol = mix(sky.horizonCol.rgb, cloudCol, smoothstep(0.03, 0.30, dir.y));
            col = mix(col, cloudCol, cloudAlpha * 0.80);
        }
    }

    // Layer 3: lunar mare moon + multi-temperature stars
    if (nightFactor > 0.12 && dir.y > 0.03)
    {
        float3 moonDir = normalize(float3(-0.42, 0.52, -0.74));
        float moonCos = max(dot(dir, moonDir), 0.0);
        float moonDisc = smoothstep(0.9988, 0.99945, moonCos);
        if (moonDisc > 0.001)
        {
            float2 mUv = (dir.xz - moonDir.xz) * 42.0;
            float mare = 0.74 + 0.26 * noise2(mUv * 2.4 + 4.2) * noise2(mUv * 5.2 - 1.3);
            col += float3(0.92, 0.95, 1.0) * mare * moonDisc * 1.65 * nightFactor;
        }
        float moonHalo = pow(moonCos, 72.0) * 0.24 + pow(moonCos, 12.0) * 0.045;
        col += float3(0.76, 0.84, 0.98) * moonHalo * nightFactor;

        float2 starP = dir.xz / (dir.y + 0.32) * 155.0;
        float2 sg = floor(starP);
        float2 sf = fract(starP) - 0.5;
        float st = hash21(sg);
        if (st > 0.987)
        {
            float rStar = length(sf - (float2(fract(st * 19.3), fract(st * 43.7)) - 0.5) * 0.45);
            float dotSoft = 1.0 - smoothstep(0.04, 0.24, rStar);
            float tw = 0.76 + 0.24 * sin(timeS * 1.9 + st * 140.0);
            float mag = mix(0.32, 1.05, fract(st * 137.5));
            float3 starCol = mix(float3(0.78, 0.87, 1.0), float3(1.0, 0.90, 0.76), fract(st * 519.3));
            col += starCol * dotSoft * tw * mag * nightFactor * smoothstep(0.05, 0.30, dir.y);
        }
    }

    // Below horizon: deep Mediterranean sea backdrop
    if (dir.y < 0.0)
    {
        float3 seaDeep = mix(float3(0.016, 0.12, 0.30), float3(0.009, 0.020, 0.058), nightFactor);
        col = mix(sky.horizonCol.rgb * 0.78, seaDeep, clamp(-dir.y * 5.6, 0.0, 1.0));
    }

    // Photographic filmic rolloff + static debanding
    float3 x = max(col, float3(0.0)) * 0.94;
    float3 mapped = clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 0.99);
    float dither = (hash21(in.position.xy) - 0.5) * (0.40 / 255.0);
    float3 outSky = clamp(pow(mapped, float3(1.0 / 2.2)) + float3(dither), 0.0, 0.985);
    if (sky.screenParams.z > 0.5)
    {
        float vig = clamp(dot(in.ndc, in.ndc) * 0.095, 0.0, 0.15);
        outSky *= (1.0 - vig);
    }
    return float4(outSky, 1.0);
}

// ============================================================================
// Terrain — 4-texture splat (plaza granite / med-grass-ochre dirt / limestone /
// cracked asphalt), Maqam qibla-esplanade ring, cliff-band slope rock reveal,
// wet-puddle damp polish + IBL, 2-cascade Vogel PCF shadows, filmic grade.
// Faithful port of kTerrainFrag (GLES3). Reuses fataka_pbr_vertex (model = identity).
// ============================================================================
fragment float4 fataka_terrain_fragment(
    VertexOut in                       [[stage_in]],
    texture2d<float> plazaTex          [[texture(0)]],
    texture2d<float> grassTex          [[texture(1)]],
    texture2d<float> rockTex           [[texture(2)]],
    texture2d<float> asphaltTex        [[texture(3)]],
    depth2d<float> shadowMap           [[texture(4)]],
    texturecube<float> envMap          [[texture(5)]],
    sampler linearSampler              [[sampler(0)]],
    sampler shadowSampler              [[sampler(1)]],
    constant FatakaFrame& frame        [[buffer(2)]],
    bool frontFacing                   [[front_facing]])
{
    float3 geomN = normalize(frontFacing ? in.worldNormal : -in.worldNormal);
    float2 wp = in.worldPos.xz;

    // Dual-scale anti-tiling splat (zero flat repetition)
    const float2x2 rotA = float2x2(float2(0.80, -0.60), float2(0.60, 0.80));
    const float2x2 rotB = float2x2(float2(0.52,  0.85), float2(-0.85, 0.52));
    // Worn Algiers concrete / travertine plaza slabs (fine Sahara sand & hairline cracks)
    float3 tPlaza = mix(plazaTex.sample(linearSampler, wp * 0.24).rgb,
                        plazaTex.sample(linearSampler, rotA * wp * 0.062 + 0.17).rgb, 0.24);
    // Pale dusty Algerian 'tuf' ochre-beige urban dirt & crushed white limestone gravel
    float3 tGrass = mix(grassTex.sample(linearSampler, wp * 0.26).rgb,
                        grassTex.sample(linearSampler, rotB * wp * 0.054 + 0.37).rgb, 0.36);
    float3 tRock  = mix(rockTex.sample(linearSampler,  wp * 0.16).rgb,
                        rockTex.sample(linearSampler,  rotA * wp * 0.036 + 0.19).rgb, 0.36);
    // Sun-bleached cracked Algerian street asphalt
    float3 tAsph  = mix(asphaltTex.sample(linearSampler, wp * 0.28).rgb,
                        asphaltTex.sample(linearSampler, rotA * wp * 0.068 + 0.11).rgb, 0.26);

    // Maqam Echahid honed travertine esplanade + esplanade joint ring
    float rMaqam = length(wp);
    float maqamRing = 1.0 - smoothstep(42.0, 82.0, rMaqam);
    float borderBand = (1.0 - smoothstep(0.0, 0.055, abs(fract(rMaqam * 0.125) - 0.5))) * maqamRing;
    tPlaza *= mix(float3(0.88, 0.84, 0.78), float3(0.96, 0.92, 0.85), maqamRing);
    tPlaza = mix(tPlaza, float3(0.34, 0.35, 0.36), borderBand * 0.42);
    // Warm dusty North African ochre limestone tones (no neon green / mud-brown shift)
    tGrass *= float3(0.92, 0.89, 0.83);
    tRock  *= float3(0.80, 0.72, 0.58);
    tAsph  *= float3(0.76, 0.76, 0.77);
    // Smooth low-frequency wind-swept Algiers dust tonal variation
    float dustPatch = smoothstep(0.28, 0.82, sin(wp.x * 0.048 + cos(wp.y * 0.042) * 1.2) * 0.5 + 0.5);
    tPlaza = mix(tPlaza, tPlaza * float3(0.93, 0.89, 0.82), dustPatch * 0.26);
    tGrass = mix(tGrass, tGrass * float3(0.90, 0.86, 0.78), dustPatch * 0.20);
    tAsph  = mix(tAsph, mix(tAsph, float3(0.58, 0.54, 0.48), 0.16), dustPatch * 0.22);

    // Steep Algiers hillside cliffs reveal warm Mediterranean limestone rock
    float slope = clamp((0.86 - geomN.y) * 4.5, 0.0, 1.0);
    float4 w = max(in.color, float4(0.0));
    w.g *= (1.0 - slope * 0.82);
    w.b += slope * 0.88;
    float wSum = max(w.r + w.g + w.b + w.a, 1e-4);
    w /= wSum;

    float3 srgbCol = tPlaza * w.r + tGrass * w.g + tRock * w.b + tAsph * w.a;

    // Warm golden sand strip only near the Algiers Bay waterline (-355 .. -395)
    float sandMask = (1.0 - smoothstep(-372.0, -340.0, in.worldPos.z)) * (1.0 - w.a) * step(in.worldPos.y, 4.5);
    srgbCol = mix(srgbCol, float3(0.66, 0.56, 0.39) * (0.88 + 0.20 * tRock.r), clamp(sandMask * 0.72, 0.0, 0.72));

    // Distant Bouzareah/Sahel macro tonal variation
    float macro = 0.90 + 0.10 * sin(wp.x * 0.017 + cos(wp.y * 0.013)) * cos(wp.y * 0.019);
    srgbCol *= macro;

    float3 albedo = min(pow(max(srgbCol, float3(0.0)), float3(2.2)), float3(0.56, 0.55, 0.52));
    float microH = dot(srgbCol, float3(0.299, 0.587, 0.114));

    float3 V = normalize(frame.camPosExposure.xyz - in.worldPos);
    float geomNdv = max(dot(geomN, V), 0.0);

    // Anti-shimmer soft terrain micro-relief (rapid distance fade)
    float3 N = geomN;
    float3 dPdx = dfdx(in.worldPos);
    float3 dPdy = dfdy(in.worldPos);
    float3 r1 = cross(dPdy, geomN);
    float3 r2 = cross(geomN, dPdx);
    float det = dot(dPdx, r1);
    float absDet = abs(det);
    if (absDet > 1e-5)
    {
        float3 surfGrad = ((det >= 0.0) ? 1.0 : -1.0) * (dfdx(microH) * r1 + dfdy(microH) * r2);
        float gradLen = length(surfGrad);
        float maxGrad = absDet * 0.36;
        if (gradLen > maxGrad) { surfGrad *= (maxGrad / max(gradLen, 1e-6)); }
        float distFade = (1.0 - smoothstep(10.0, 44.0, length(frame.camPosExposure.xyz - in.worldPos)))
                       * smoothstep(0.22, 0.58, geomNdv);
        N = normalize(absDet * geomN - 0.28 * distFade * surfGrad);
    }

    float3 L = normalize(frame.sunDirNight.xyz);
    float3 H = normalize(L + V);
    float ndl = max(dot(N, L), 0.0);
    // Satin-matte street patina + specular AA (zero fireflies)
    float3 dNdx = dfdx(N);
    float3 dNdy = dfdy(N);
    float tRoughVar = min(0.45 * (dot(dNdx, dNdx) + dot(dNdy, dNdy)), 0.35);
    float damp = smoothstep(0.78, 0.95, sin(wp.x * 0.09 + cos(wp.y * 0.08) * 1.6) * cos(wp.y * 0.07 - sin(wp.x * 0.06))) * (w.a * 0.55 + w.r * 0.14);
    // Rain settles into broken asphalt and shallow depressions; keep the effect road-local.
    float rainPuddle = smoothstep(0.48, 0.82, sin(wp.x * 0.11 + sin(wp.y * 0.07) * 1.4)
                                               * cos(wp.y * 0.095 - sin(wp.x * 0.06) * 1.2));
    float rainWet = clamp(frame.pad0, 0.0, 1.0) * rainPuddle * clamp(w.a * 1.35, 0.0, 1.0);
    damp = max(damp, rainWet * 0.92);
    albedo *= mix(1.0, 0.70, rainWet * 0.62);
    albedo *= mix(1.0, 0.84, damp * 0.45);
    N = normalize(mix(N, geomN, damp * 0.78));
    float specExp = mix(18.0, 46.0, damp) / (1.0 + tRoughVar * 8.0);
    float spec = pow(max(dot(N, H), 0.0), specExp) * mix(mix(0.008, 0.018, w.r), 0.075, damp);

    float shadow = (ndl > 0.001) ? calcShadow(shadowMap, shadowSampler, in.lightSpace, in.lightSpace1,
                                              max(dot(geomN, L), 0.0), frame.shadowTexel,
                                              frame.hasCascade1, frame.useShadow, in.position.xy) : 0.0;
    float3 direct = (albedo / 3.14159265 + float3(spec)) * frame.sunColor.rgb * ndl * mix(0.04, 1.0, shadow);

    float hemi = N.y * 0.5 + 0.5;
    float cavity = mix(0.72, 1.0, clamp(microH * 0.55 + 0.45, 0.0, 1.0));
    float3 shadowCol = mix(float3(0.40, 0.46, 0.57), float3(1.0), shadow);
    float3 envIrrT = envMap.sample(linearSampler, N, level(4.0)).rgb * 2.8;
    float3 envDiffT = mix(mix(frame.bounceColor.rgb, frame.skyColor.rgb, hemi), envIrrT * 0.42, 0.32);
    float3 ambient = albedo * envDiffT * cavity * shadowCol;
    if (damp > 0.06)
    {
        float3 Rt = reflect(-V, N);
        float ndvT = max(dot(N, V), 0.001);
        float fresT = 0.02 + 0.65 * pow(1.0 - ndvT, 4.6);
        float3 pudRefl = envMap.sample(linearSampler, Rt, level(mix(2.8, 1.1, damp))).rgb * 2.2;
        ambient += pudRefl * fresT * damp * 0.18 * mix(0.45, 1.0, shadow);
    }

    // Dynamic vehicle headlights, eternal flame & flashing police beacon on the ground
    float3 pt = float3(0.0);
    if (frame.pointLightPosR0.w > 0.01)
    {
        float3 d0 = frame.pointLightPosR0.xyz - in.worldPos;
        float a0 = clamp(1.0 - length(d0) / frame.pointLightPosR0.w, 0.0, 1.0);
        pt += albedo * frame.pointLightCol0.rgb * (a0 * a0);
    }
    if (frame.pointLightPosR1.w > 0.01)
    {
        float3 d1 = frame.pointLightPosR1.xyz - in.worldPos;
        float a1 = clamp(1.0 - length(d1) / frame.pointLightPosR1.w, 0.0, 1.0);
        pt += albedo * frame.pointLightCol1.rgb * (a1 * a1);
    }
    if (frame.pointLightPosR2.w > 0.01)
    {
        float3 d2 = frame.pointLightPosR2.xyz - in.worldPos;
        float a2 = clamp(1.0 - length(d2) / frame.pointLightPosR2.w, 0.0, 1.0);
        pt += albedo * frame.pointLightCol2.rgb * (a2 * a2);
    }

    float3 color = direct + ambient + pt;
    float camDist = length(frame.camPosExposure.xyz - in.worldPos);
    float fogT = clamp((camDist - frame.fogColorFogStart.w * 0.56) / max(frame.fogEnd - frame.fogColorFogStart.w * 0.56, 1.0), 0.0, 1.0);
    float valleyMist = exp(-max(in.worldPos.y - 2.0, 0.0) * 0.028) * (1.0 - exp(-camDist * 0.0020)) * 0.16;
    float fMix = clamp(fogT * fogT * 0.56 + valleyMist, 0.0, 0.62);
    float sunIn = pow(max(dot(-V, L), 0.0), 4.0);
    float isDay = clamp(frame.sunDirNight.y * 4.0 + 0.2, 0.0, 1.0);
    float3 tFogCol = mix(frame.fogColorFogStart.rgb, float3(0.96, 0.85, 0.68), (0.18 + 0.34 * sunIn) * isDay)
                   + frame.sunColor.rgb * sunIn * (0.26 * isDay);
    color = mix(color, tFogCol, fMix);

    float3 outCol = filmicGrade(color, frame.camPosExposure.w, frame.vibrance);
    if (frame.screenParams.z > 0.5)
    {
        float2 sc = in.position.xy * frame.screenParams.xy * 2.0 - 1.0;
        float vig = clamp(dot(sc, sc) * 0.095, 0.0, 0.15);
        outCol *= (1.0 - vig);
        float dither = (hash12(in.position.xy) - 0.5) * (0.35 / 255.0);
        outCol = clamp(outCol + float3(dither), 0.0, 0.985);
    }
    return float4(outCol, 1.0);
}

// ============================================================================
// Bay of Algiers water — Gerstner swells + multi-octave normal + caustics +
// jewel-tone depth gradient + cube-map sky reflection + filmic grade.
// Faithful port of kWaterVert/kWaterFrag (GLES3). Blend on, depth LessEqual.
// ============================================================================
struct WaterVertexOut
{
    float4 position [[position]];
    float3 worldPos;
    float crest;
};

vertex WaterVertexOut fataka_water_vertex(
    uint vertexID                      [[vertex_id]],
    device const GpuVertex* vertices   [[buffer(0)]],
    constant FatakaFrame& frame        [[buffer(2)]])
{
    GpuVertex v = vertices[vertexID];
    float3 p = float3(v.position);
    float t = frame.time;
    // 4 directional Gerstner swells rolling toward the Algiers corniche (-Z -> +Z)
    float ph1 = dot(p.xz, float2(0.055,  0.072)) - t * 1.45;
    float ph2 = dot(p.xz, float2(-0.088, 0.064)) - t * 1.18;
    float ph3 = dot(p.xz, float2(0.145, -0.095)) - t * 1.92;
    float ph4 = dot(p.xz, float2(-0.210, 0.175)) - t * 2.35;
    float dy = sin(ph1) * 0.24 + sin(ph2) * 0.17 + sin(ph3) * 0.09 + sin(ph4) * 0.05;
    p.x += cos(ph1) * 0.14 - cos(ph2) * 0.11;
    p.z += cos(ph1) * 0.18 + cos(ph2) * 0.08;
    p.y += dy;
    WaterVertexOut out;
    out.worldPos = p;
    out.crest = clamp((dy + 0.12) * 1.65, 0.0, 1.0);
    out.position = frame.viewProj * float4(p, 1.0);
    return out;
}

static float waveHeight(float2 p, float t, float rain)
{
    float h = 0.0;
    // Cross-swell field + progressively finer capillary ripples; rain strengthens short wind-skewed rings.
    h += sin(p.x * 0.16 + p.y * 0.12 - t * 1.75) * 0.34;
    h += cos(p.y * 0.24 - p.x * 0.18 - t * 1.42) * 0.26;
    h += sin((p.x + p.y * 1.25) * 0.48 + t * 2.45) * 0.14;
    h += cos((p.x * 1.35 - p.y) * 0.86 - t * 3.10) * 0.08;
    h += sin((p.x * 2.1 + p.y * 1.9) * 0.92 + t * 3.85) * 0.04;
    h += sin(p.x * 1.75 + p.y * 1.31 - t * 5.4) * (0.018 + 0.018 * clamp(rain, 0.0, 1.0));
    h += cos(p.x * 3.1 - p.y * 2.4 + t * 6.2) * (0.010 + 0.010 * clamp(rain, 0.0, 1.0));
    return h;
}

fragment float4 fataka_water_fragment(
    WaterVertexOut in                  [[stage_in]],
    texturecube<float> envMap          [[texture(0)]],
    sampler linearSampler              [[sampler(0)]],
    constant FatakaFrame& frame        [[buffer(2)]])
{
    float2 p = in.worldPos.xz;
    const float3 camPos = frame.camPosExposure.xyz;
    const float t = frame.time;
    float dist = length(camPos - in.worldPos);
    // Analytic multi-octave normal attenuated gracefully with distance
    float eps = 0.35;
    float rain = clamp(frame.pad0, 0.0, 1.0);
    float hC = waveHeight(p, t, rain);
    float hX = waveHeight(p + float2(eps, 0.0), t, rain);
    float hZ = waveHeight(p + float2(0.0, eps), t, rain);
    float normFade = mix(0.24, 0.06, clamp((dist - 120.0) / 700.0, 0.0, 1.0));
    float3 N = normalize(float3((hC - hX) / eps * normFade, 1.0, (hC - hZ) / eps * normFade));
    float3 V = normalize(camPos - in.worldPos);
    float3 L = normalize(frame.sunDirNight.xyz);
    float3 H = normalize(L + V);

    float ndv = max(dot(N, V), 0.001);
    float fres = 0.02 + 0.98 * pow(1.0 - ndv, 4.2);

    // Jewel-toned Bay of Algiers depth gradient: abyssal cobalt -> azure -> emerald-turquoise
    float3 abyssSea   = float3(0.004, 0.052, 0.21);
    float3 midAzure   = float3(0.008, 0.145, 0.36);
    float3 shallowTur = float3(0.014, 0.34,  0.47);
    float midT   = smoothstep(-820.0, -470.0, in.worldPos.z);
    float shoreT = smoothstep(-490.0, -360.0, in.worldPos.z);
    float3 waterCol = mix(mix(abyssSea, midAzure, midT), shallowTur, shoreT);

    // Dual-layer sunlit shallow-water caustics near the corniche & harbor seawall
    if (shoreT > 0.01)
    {
        float c1 = abs(sin(p.x * 0.62 + sin(p.y * 0.45 + t * 1.4)) * cos(p.y * 0.58 - t * 1.1));
        float c2 = abs(sin(p.x * 0.94 - t * 1.6) * cos((p.x + p.y) * 0.72 + t * 1.3));
        float caust = pow(clamp(1.0 - min(c1, c2), 0.0, 1.0), 4.0);
        waterCol += float3(0.09, 0.28, 0.30) * caust * shoreT * (1.0 - clamp(dist / 450.0, 0.0, 1.0));
    }

    // Translucent emerald subsurface wave-crest scatter toward the sun
    float sss = pow(max(dot(V, -L + N * 0.4), 0.0), 3.0) * in.crest;
    waterCol += float3(0.02, 0.32, 0.38) * frame.sunColor.rgb * sss * 0.24;

    // Real sky cubemap reflection + warm horizon mirror + dual-lobe Mediterranean sun glitter
    float3 R = reflect(-V, N);
    float3 cubeSky = envMap.sample(linearSampler, float3(R.x, max(R.y, 0.015), R.z), level(0.35)).rgb * 3.0;
    float3 skyRefl = mix(mix(frame.fogColorFogStart.rgb * 0.92, frame.skyColor.rgb * 1.18,
                             smoothstep(0.0, 0.55, max(R.y, 0.0))), cubeSky * 0.72, 0.68);
    float3 col = mix(waterCol, skyRefl, clamp(fres * 0.86 + 0.06, 0.0, 0.92));
    col += frame.sunColor.rgb * (pow(max(dot(N, H), 0.0), 320.0) * 2.15 + pow(max(dot(N, H), 0.0), 48.0) * 0.14);

    // Wind whitecaps on open-sea swells + lacy shoreline breaking foam
    float cap = smoothstep(0.76, 0.98, in.crest) * smoothstep(0.32, 0.68, hC + 0.3) * (1.0 - clamp(dist / 650.0, 0.0, 1.0));
    float surfWave = 0.5 + 0.5 * sin(in.worldPos.z * 0.62 - t * 3.1 + sin(p.x * 0.19) * 1.8);
    float foamDetail = 0.5 + 0.5 * sin(p.x * 1.10 + sin(p.y * 0.62 + t * 1.35) * 1.8)
                                  * cos(p.y * 1.34 - t * 1.16);
    float shoreBand = smoothstep(-405.0, -388.0, in.worldPos.z) * (1.0 - smoothstep(-372.0, -359.0, in.worldPos.z));
    float shoreFoam = shoreBand * smoothstep(0.26, 0.78, surfWave) * smoothstep(0.22, 0.76, foamDetail);
    float rainFoam = rain * smoothstep(0.72, 0.96, in.crest) * 0.12;
    float foamAmt = clamp(shoreFoam * 0.70 + cap * 0.24 + rainFoam, 0.0, 0.78);
    float3 foamColor = mix(float3(0.78, 0.89, 0.94), float3(0.62, 0.73, 0.82), rain * 0.32);
    col = mix(col, foamColor, foamAmt);

    float fogT = clamp((dist - 460.0) / 1780.0, 0.0, 0.82);
    col = mix(col, frame.fogColorFogStart.rgb, fogT);
    return float4(pow(clamp(col, 0.0, 0.96), float3(1.0 / 2.2)), 0.97);
}

// ============================================================================
// Billboard particles — soft 3D smoke/flame/spark/halo quads (smoke wisps,
// drift smoke, muzzle flashes, eternal flame embers, lamp halos, DGSN beacons).
// Faithful port of kParticleVert/kParticleFrag (GLES3). Per-particle uniforms.
// ============================================================================
struct FatakaParticle
{
    float4 worldPosSize;   // xyz = world pos, w = size (meters, half-extent)
    float4 color;          // rgba (alpha premultiplied at draw time)
    float4 camRight;       // xyz
    float4 camUp;          // xyz
    float4 misc;           // x = rot (radians), y = softness
};

struct ParticleVertexOut
{
    float4 position [[position]];
    float2 uv;
};

vertex ParticleVertexOut fataka_particle_vertex(
    uint vid                             [[vertex_id]],
    constant FatakaFrame& frame          [[buffer(2)]],
    constant FatakaParticle& billboard   [[buffer(5)]])
{
    // Corner (-1..1) synthesized from vertex_id — indexed draw of 4 corners.
    float2 corner = float2(-1.0, -1.0);
    if (vid == 1u)      { corner = float2(1.0, -1.0); }
    else if (vid == 2u) { corner = float2(-1.0, 1.0); }
    else if (vid >= 3u) { corner = float2(1.0, 1.0); }

    float c = cos(billboard.misc.x), s = sin(billboard.misc.x);
    float2 r = float2(corner.x * c - corner.y * s, corner.x * s + corner.y * c);
    float3 wp = billboard.worldPosSize.xyz + (billboard.camRight.xyz * r.x + billboard.camUp.xyz * r.y) * billboard.worldPosSize.w;

    ParticleVertexOut out;
    out.uv = corner;
    out.position = frame.viewProj * float4(wp, 1.0);
    return out;
}

fragment float4 fataka_particle_fragment(
    ParticleVertexOut in                [[stage_in]],
    constant FatakaParticle& billboard  [[buffer(5)]])
{
    float2 vUV = in.uv;
    float r = length(vUV);
    if (r >= 1.0) { discard_fragment(); }
    float falloff = pow(1.0 - r * r, max(billboard.misc.y, 0.5));
    // Subtle swirling noise inside smoke wisps
    float wisp = 0.80 + 0.20 * sin(vUV.x * 4.5 + vUV.y * 3.8);
    return float4(billboard.color.rgb, billboard.color.a * falloff * wisp);
}
