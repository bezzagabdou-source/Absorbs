#include "CoreMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace
{

constexpr uint32_t kSampleRate = 44100;
constexpr float kTwoPi = ElBahdja::Core::kTwoPi;

bool WriteWavMono16(const std::string& path, const std::vector<float>& samples)
{
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs) return false;

    const uint16_t channels = 1;
    const uint16_t bits = 16;
    const uint32_t byteRate = kSampleRate * channels * (bits / 8);
    const uint16_t blockAlign = channels * (bits / 8);
    const uint32_t dataSize = static_cast<uint32_t>(samples.size() * sizeof(int16_t));
    const uint32_t chunkSize = 36u + dataSize;

    auto w16 = [&](uint16_t v) { ofs.write(reinterpret_cast<const char*>(&v), 2); };
    auto w32 = [&](uint32_t v) { ofs.write(reinterpret_cast<const char*>(&v), 4); };

    ofs.write("RIFF", 4);
    w32(chunkSize);
    ofs.write("WAVE", 4);
    ofs.write("fmt ", 4);
    w32(16u);
    w16(1u); // PCM
    w16(channels);
    w32(kSampleRate);
    w32(byteRate);
    w16(blockAlign);
    w16(bits);
    ofs.write("data", 4);
    w32(dataSize);

    std::vector<int16_t> pcm(samples.size());
    for (size_t i = 0; i < samples.size(); ++i)
    {
        const float s = std::tanh(samples[i]); // Soft analog limiter prevents harsh clipping
        pcm[i] = static_cast<int16_t>(ElBahdja::Core::Clamp(s, -0.99f, 0.99f) * 32767.0f);
    }
    ofs.write(reinterpret_cast<const char*>(pcm.data()), static_cast<std::streamsize>(dataSize));
    return ofs.good();
}

float SoftPulse(float phase, float warmth)
{
    const float s = std::sin(phase);
    return std::tanh(s * warmth) + 0.45f * std::sin(phase * 2.0f + 0.4f) + 0.22f * std::sin(phase * 3.0f);
}

std::vector<float> SynthTMAXLoop(float baseHz, float revSweepHz, float seconds, bool withBurble)
{
    const size_t n = static_cast<size_t>(seconds * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(withBurble ? 5602u : 5601u);
    float phase = 0.0f;
    float lp = 0.0f;

    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float u = t / seconds;
        const float freq = baseHz + revSweepHz * std::sin(u * ElBahdja::Core::kPi) + 0.8f * std::sin(t * 9.0f);
        phase += kTwoPi * freq / kSampleRate;

        // 360-degree parallel-twin deep Akrapovic exhaust signature
        const float firing = SoftPulse(phase, 2.4f) * 0.48f + 0.28f * std::sin(phase * 0.5f);
        const float noise = (rng.NextFloat01() * 2.0f - 1.0f);
        lp = lp * 0.88f + noise * 0.12f;
        float s = firing + lp * 0.35f;

        if (withBurble && u > 0.62f && rng.NextFloat01() > 0.9992f)
        {
            s += 1.4f * (rng.NextFloat01() * 2.0f - 1.0f);
        }
        // Seamless micro-fade for clean loop boundaries
        const float env = ElBahdja::Core::Smoothstep(0.0f, 0.02f, u) * (1.0f - ElBahdja::Core::Smoothstep(0.98f, 1.0f, u));
        out[i] = s * 0.65f * env;
    }
    return out;
}

std::vector<float> SynthCarLoop(float baseHz, bool isGTI, float seconds)
{
    const size_t n = static_cast<size_t>(seconds * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(isGTI ? 7007u : 1601u);
    float ph = 0.0f, turboPh = 0.0f, lp = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float u = t / seconds;
        const float f = baseHz * (1.0f + (isGTI ? 0.55f : 0.22f) * std::sin(u * ElBahdja::Core::kPi));
        ph += kTwoPi * f / kSampleRate;
        turboPh += kTwoPi * (1450.0f + f * 9.5f) / kSampleRate;
        const float noise = rng.NextFloat01() * 2.0f - 1.0f;
        lp = lp * 0.91f + noise * 0.09f;
        float s = SoftPulse(ph, isGTI ? 2.8f : 1.5f) * 0.42f + lp * (isGTI ? 0.28f : 0.16f);
        if (isGTI) s += std::sin(turboPh) * 0.045f * std::sin(u * ElBahdja::Core::kPi);
        const float env = ElBahdja::Core::Smoothstep(0.0f, 0.02f, u) * (1.0f - ElBahdja::Core::Smoothstep(0.98f, 1.0f, u));
        out[i] = s * 0.65f * env;
    }
    return out;
}

std::vector<float> SynthHorn(float f1, float f2, float seconds, bool doubleTap)
{
    const size_t n = static_cast<size_t>(seconds * kSampleRate);
    std::vector<float> out(n, 0.0f);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        float gate = 1.0f;
        if (doubleTap)
        {
            const bool on1 = (t >= 0.02f && t <= 0.18f);
            const bool on2 = (t >= 0.26f && t <= 0.58f);
            gate = (on1 || on2) ? 1.0f : 0.0f;
        }
        else
        {
            gate = (t >= 0.01f && t <= seconds - 0.04f) ? 1.0f : 0.0f;
        }
        const float raw = std::tanh((std::sin(kTwoPi * f1 * t) + std::sin(kTwoPi * f2 * t)) * 2.1f);
        const float edge = ElBahdja::Core::Smoothstep(0.0f, 0.015f, t) * (1.0f - ElBahdja::Core::Smoothstep(seconds - 0.04f, seconds, t));
        out[i] = raw * gate * edge * 0.58f;
    }
    return out;
}

std::vector<float> SynthTireScreech(float seconds)
{
    const size_t n = static_cast<size_t>(seconds * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(9911u);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float u = t / seconds;
        const float fm = 28.0f * std::sin(kTwoPi * 19.0f * t) + (rng.NextFloat01() - 0.5f) * 90.0f;
        const float s = std::sin(kTwoPi * (1120.0f + fm) * t) * 0.45f +
                        std::sin(kTwoPi * (1640.0f - fm * 0.7f) * t) * 0.30f +
                        (rng.NextFloat01() * 2.0f - 1.0f) * 0.18f;
        const float env = ElBahdja::Core::Smoothstep(0.0f, 0.08f, u) * (1.0f - ElBahdja::Core::Smoothstep(0.75f, 1.0f, u));
        out[i] = s * env * 0.45f;
    }
    return out;
}

std::vector<float> SynthLighterFlick()
{
    const float sec = 0.65f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(3116u);
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float wn = rng.NextFloat01() * 2.0f - 1.0f;
        float s = 0.0f;
        // 1. Metallic flint wheel scrape + click (0.04s - 0.14s)
        if (t >= 0.04f && t <= 0.14f)
        {
            const float lt = (t - 0.04f) / 0.10f;
            s += (wn * 0.7f + std::sin(kTwoPi * 3600.0f * t) * 0.4f) * std::exp(-lt * 8.0f);
        }
        // 2. Warm butane gas ignition "fwoosh" (0.14s - 0.58s)
        if (t >= 0.13f)
        {
            const float lt = t - 0.13f;
            lp = lp * 0.94f + wn * 0.06f;
            s += lp * 3.8f * std::exp(-lt * 6.5f) * ElBahdja::Core::Smoothstep(0.0f, 0.03f, lt);
        }
        out[i] = s * 0.75f;
    }
    return out;
}

std::vector<float> SynthSmokeBreath(bool inhale)
{
    const float sec = inhale ? 0.95f : 1.35f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(inhale ? 4101u : 4102u);
    float lp = 0.0f, prev = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float u = t / sec;
        const float wn = rng.NextFloat01() * 2.0f - 1.0f;
        lp = lp * (inhale ? 0.85f : 0.93f) + wn * (inhale ? 0.15f : 0.07f);
        const float hp = wn - prev;
        prev = wn;
        float crackle = (inhale && rng.NextFloat01() > 0.996f) ? hp * 0.55f : 0.0f;
        const float env = std::sin(u * ElBahdja::Core::kPi) * (1.0f - 0.35f * u);
        out[i] = (lp * 1.4f + crackle) * env * 0.45f;
    }
    return out;
}

// Signature Okapi / Krondari 3-notch scalloped tang metallic ratchet deployment ("CLACK-CLACK-CLACK!")
std::vector<float> SynthKrondariRatchet()
{
    const float sec = 0.48f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(9070u);
    const float clicks[3] = {0.06f, 0.16f, 0.27f};
    const float pitch[3]  = {1.00f, 1.14f, 1.32f};
    const float gain[3]   = {0.68f, 0.82f, 1.05f}; // Final ring-lock snap is crispest & loudest!

    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        float s = 0.0f;
        for (int c = 0; c < 3; ++c)
        {
            if (t >= clicks[c])
            {
                const float dt = t - clicks[c];
                const float f = pitch[c];
                const float env = std::exp(-dt * 78.0f);
                const float ring = std::sin(kTwoPi * 2420.0f * f * dt) * 0.45f +
                                   std::sin(kTwoPi * 4180.0f * f * dt) * 0.35f +
                                   std::sin(kTwoPi * 6850.0f * f * dt) * 0.20f;
                const float snap = (rng.NextFloat01() * 2.0f - 1.0f) * std::exp(-dt * 260.0f) * 0.85f;
                s += (ring * env + snap) * gain[c];
            }
        }
        out[i] = s * 0.85f;
    }
    return out;
}

std::vector<float> SynthBladeSlash()
{
    const float sec = 0.34f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(9071u);
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float u = t / sec;
        const float wn = rng.NextFloat01() * 2.0f - 1.0f;
        const float cut = 0.08f + 0.45f * std::sin(u * ElBahdja::Core::kPi);
        lp += (wn - lp) * cut;
        const float steel = std::sin(kTwoPi * (2800.0f - 1100.0f * u) * t) * 0.14f;
        out[i] = (lp * 1.4f + steel) * std::pow(std::sin(u * ElBahdja::Core::kPi), 1.4f) * 0.72f;
    }
    return out;
}

std::vector<float> SynthPistol9mm()
{
    const float sec = 0.72f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(919u);
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float wn = rng.NextFloat01() * 2.0f - 1.0f;
        // Supersonic crack + chest punch boom
        const float crack = wn * std::exp(-t * 42.0f) * 1.45f;
        const float boom  = std::sin(kTwoPi * (145.0f * std::exp(-t * 18.0f) + 42.0f) * t) * std::exp(-t * 16.0f) * 0.95f;
        lp = lp * 0.92f + wn * 0.08f;
        const float tail  = lp * std::exp(-t * 5.2f) * 0.90f;
        // Algiers narrow street slapback echo
        const float echo = (t > 0.16f) ? out[i - static_cast<size_t>(0.16f * kSampleRate)] * 0.28f : 0.0f;
        out[i] = (crack + boom + tail) * 0.85f + echo;
    }
    return out;
}

std::vector<float> SynthPistolReload()
{
    const float sec = 0.90f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(920u);
    const float hits[4]  = {0.08f, 0.36f, 0.58f, 0.71f}; // Mag out, mag in, slide back, slide forward
    const float freqs[4] = {1150.0f, 680.0f, 1980.0f, 2550.0f};
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        float s = 0.0f;
        for (int k = 0; k < 4; ++k)
        {
            if (t >= hits[k])
            {
                const float dt = t - hits[k];
                const float wn = rng.NextFloat01() * 2.0f - 1.0f;
                s += (std::sin(kTwoPi * freqs[k] * dt) * 0.45f + wn * 0.65f) * std::exp(-dt * 65.0f);
            }
        }
        out[i] = s * 0.75f;
    }
    return out;
}

std::vector<float> SynthCasingClink()
{
    const float sec = 0.42f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    const float bounces[3] = {0.02f, 0.15f, 0.24f};
    const float amp[3]     = {0.80f, 0.48f, 0.25f};
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        float s = 0.0f;
        for (int b = 0; b < 3; ++b)
        {
            if (t >= bounces[b])
            {
                const float dt = t - bounces[b];
                s += (std::sin(kTwoPi * 5240.0f * dt) + 0.6f * std::sin(kTwoPi * 7820.0f * dt)) * std::exp(-dt * 52.0f) * amp[b];
            }
        }
        out[i] = s * 0.5f;
    }
    return out;
}

std::vector<float> SynthAlgiersAmbience()
{
    const float sec = 4.0f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    ElBahdja::Core::DeterministicRng rng(1616u);
    float lp1 = 0.0f, lp2 = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float u = t / sec;
        const float wn = rng.NextFloat01() * 2.0f - 1.0f;
        lp1 = lp1 * 0.992f + wn * 0.008f; // Warm city rumble
        lp2 = lp2 * 0.965f + wn * 0.035f; // Mediterranean sea breeze swell
        const float breeze = 0.5f + 0.5f * std::sin(kTwoPi * 0.25f * t);
        const float env = ElBahdja::Core::Smoothstep(0.0f, 0.05f, u) * (1.0f - ElBahdja::Core::Smoothstep(0.95f, 1.0f, u));
        out[i] = (lp1 * 4.5f + lp2 * 1.4f * breeze) * env * 0.65f;
    }
    return out;
}

std::vector<float> SynthMosqueSerenity()
{
    const float sec = 4.0f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    // Warm peaceful reverberant Hijaz fifth + octave harmonic pad (D3, A3, D4, F#4)
    const float freqs[4] = {146.83f, 220.00f, 293.66f, 369.99f};
    const float amps[4]  = {0.35f, 0.26f, 0.18f, 0.10f};
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float u = t / sec;
        float s = 0.0f;
        for (int k = 0; k < 4; ++k)
        {
            s += std::sin(kTwoPi * freqs[k] * t) * amps[k] * (0.85f + 0.15f * std::sin(kTwoPi * (0.3f + k * 0.12f) * t));
        }
        const float env = ElBahdja::Core::Smoothstep(0.0f, 0.18f, u) * (1.0f - ElBahdja::Core::Smoothstep(0.72f, 1.0f, u));
        out[i] = s * env * 0.55f;
    }
    return out;
}

std::vector<float> SynthStinger(bool isMeme)
{
    const float sec = isMeme ? 0.55f : 0.28f;
    const size_t n = static_cast<size_t>(sec * kSampleRate);
    std::vector<float> out(n, 0.0f);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        if (isMeme)
        {
            // Punchy sub-bass boom drop (classic viral meme punctuation cue)
            const float f = 115.0f * std::exp(-t * 6.5f) + 36.0f;
            out[i] = std::tanh(std::sin(kTwoPi * f * t) * 2.2f) * std::exp(-t * 5.2f) * 0.78f;
        }
        else
        {
            // Crisp gentle dialogue chime (clean Andalusi/Maghrebi two-note interval)
            const float f = (t < 0.11f) ? 587.33f : 739.99f;
            out[i] = std::sin(kTwoPi * f * t) * std::exp(-t * 11.0f) * 0.45f;
        }
    }
    return out;
}

using ElBahdja::Core::DeterministicRng;

std::vector<float> SynthShopBell()
{
    const size_t n = static_cast<size_t>(0.78f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float d1 = std::exp(-t * 6.2f) * (std::sin(kTwoPi * 1568.0f * t) * 0.55f + std::sin(kTwoPi * 3142.0f * t) * 0.25f + std::sin(kTwoPi * 4712.0f * t) * 0.12f);
        const float t2 = t - 0.14f;
        const float d2 = (t2 > 0.0f) ? std::exp(-t2 * 5.4f) * (std::sin(kTwoPi * 2093.0f * t2) * 0.58f + std::sin(kTwoPi * 4190.0f * t2) * 0.26f) : 0.0f;
        out[i] = (d1 + d2) * 0.58f;
    }
    return out;
}

std::vector<float> SynthCashRegister()
{
    const size_t n = static_cast<size_t>(0.72f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    DeterministicRng rng(9126u);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float noise = rng.Range(-1.0f, 1.0f);
        const float mech = (t < 0.14f) ? noise * std::exp(-t * 28.0f) * 0.45f + std::sin(kTwoPi * 320.0f * t) * std::exp(-t * 35.0f) * 0.35f : 0.0f;
        const float tb = t - 0.11f;
        const float bell = (tb > 0.0f) ? std::exp(-tb * 5.8f) * (std::sin(kTwoPi * 2349.3f * tb) * 0.50f + std::sin(kTwoPi * 3520.0f * tb) * 0.32f + std::sin(kTwoPi * 5873.0f * tb) * 0.16f) : 0.0f;
        out[i] = std::tanh((mech + bell) * 1.15f) * 0.72f;
    }
    return out;
}

std::vector<float> SynthSodaOpen()
{
    const size_t n = static_cast<size_t>(0.68f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    DeterministicRng rng(9127u);
    float prev = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float w = rng.Range(-1.0f, 1.0f);
        const float hp = w - prev * 0.86f;
        prev = w;
        const float pop = (t < 0.05f) ? std::sin(kTwoPi * (680.0f + 900.0f * std::exp(-t * 80.0f)) * t) * std::exp(-t * 65.0f) * 0.65f : 0.0f;
        const float tf = t - 0.03f;
        const float fizz = (tf > 0.0f) ? hp * std::exp(-tf * 5.2f) * (0.42f + 0.18f * std::sin(kTwoPi * 22.0f * tf)) : 0.0f;
        out[i] = std::tanh((pop + fizz) * 1.2f) * 0.68f;
    }
    return out;
}

std::vector<float> SynthFoodCrunch()
{
    const size_t n = static_cast<size_t>(0.55f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    DeterministicRng rng(9128u);
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-std::pow((t - 0.09f) / 0.055f, 2.0f))
                        + 0.82f * std::exp(-std::pow((t - 0.27f) / 0.065f, 2.0f))
                        + 0.55f * std::exp(-std::pow((t - 0.41f) / 0.050f, 2.0f));
        const float w = rng.Range(-1.0f, 1.0f);
        lp = lp * 0.45f + w * 0.55f;
        const float grit = (w - lp * 0.6f) * (0.55f + 0.45f * std::sin(kTwoPi * 95.0f * t));
        out[i] = std::tanh(grit * env * 1.35f) * 0.62f;
    }
    return out;
}

std::vector<float> SynthDodaneThump()
{
    const size_t n = static_cast<size_t>(0.44f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    DeterministicRng rng(9129u);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        auto hit = [&](float dt) -> float {
            if (dt < 0.0f) return 0.0f;
            const float f = 48.0f + 78.0f * std::exp(-dt * 28.0f);
            return (std::sin(kTwoPi * f * dt) * 0.85f + rng.Range(-0.18f, 0.18f) * std::exp(-dt * 42.0f)) * std::exp(-dt * 18.0f);
        };
        // Front tire + rear tire realistic Algerian speedbump ba-dump!
        out[i] = std::tanh((hit(t) + 0.82f * hit(t - 0.145f)) * 1.4f) * 0.84f;
    }
    return out;
}

std::vector<float> SynthScooterRev()
{
    const size_t n = static_cast<size_t>(1.15f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    float ph = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::min(1.0f, t * 14.0f) * std::exp(-std::max(0.0f, t - 0.42f) * 3.1f);
        const float rpmHz = 54.0f + 92.0f * std::sin(std::min(1.0f, t * 1.45f) * 3.14159265f);
        ph += rpmHz / kSampleRate;
        const float s = std::sin(kTwoPi * ph) * 0.48f
                      + std::sin(kTwoPi * ph * 2.0f) * 0.34f
                      + std::sin(kTwoPi * ph * 3.0f) * 0.22f
                      + std::sin(kTwoPi * ph * 5.0f) * 0.10f;
        out[i] = std::tanh(s * 1.9f) * env * 0.64f;
    }
    return out;
}

std::vector<float> SynthFlagFlap()
{
    const size_t n = static_cast<size_t>(0.90f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    DeterministicRng rng(9131u);
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        lp = lp * 0.88f + rng.Range(-1.0f, 1.0f) * 0.12f;
        const float env = std::sin(std::min(1.0f, t / 0.90f) * 3.14159265f);
        const float flutter = 0.45f + 0.55f * std::abs(std::sin(kTwoPi * 7.8f * t + std::sin(kTwoPi * 2.1f * t)));
        out[i] = lp * env * flutter * 1.45f;
    }
    return out;
}

std::vector<float> SynthFootstepConcrete()
{
    const size_t n = static_cast<size_t>(0.13f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    DeterministicRng rng(9132u);
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float w = rng.Range(-1.0f, 1.0f);
        lp = lp * 0.72f + w * 0.28f;
        const float heel = std::sin(kTwoPi * (145.0f * std::exp(-t * 48.0f) + 55.0f) * t) * std::exp(-t * 46.0f) * 0.52f;
        const float grit = (w - lp * 0.5f) * std::exp(-t * 36.0f) * 0.34f;
        out[i] = (heel + grit) * 0.55f;
    }
    return out;
}

std::vector<float> SynthWeaponEquip()
{
    const size_t n = static_cast<size_t>(0.28f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    DeterministicRng rng(9133u);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float c1 = std::exp(-t * 58.0f) * (std::sin(kTwoPi * 1920.0f * t) * 0.4f + rng.Range(-0.4f, 0.4f));
        const float t2 = t - 0.095f;
        const float c2 = (t2 > 0.0f) ? std::exp(-t2 * 48.0f) * (std::sin(kTwoPi * 2680.0f * t2) * 0.48f + std::sin(kTwoPi * 940.0f * t2) * 0.30f) : 0.0f;
        out[i] = std::tanh((c1 + c2) * 1.4f) * 0.62f;
    }
    return out;
}

std::vector<float> SynthCarDoorSlam()
{
    const size_t n = static_cast<size_t>(0.34f * kSampleRate);
    std::vector<float> out(n, 0.0f);
    DeterministicRng rng(9134u);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float latch = std::sin(kTwoPi * 880.0f * t) * std::exp(-t * 85.0f) * 0.38f;
        const float td = t - 0.025f;
        const float thud = (td > 0.0f) ? (std::sin(kTwoPi * (56.0f + 95.0f * std::exp(-td * 34.0f)) * td) * 0.90f
                                        + rng.Range(-0.22f, 0.22f) * std::exp(-td * 38.0f)) * std::exp(-td * 21.0f) : 0.0f;
        out[i] = std::tanh((latch + thud) * 1.5f) * 0.80f;
    }
    return out;
}

} // namespace

int main(int argc, char** argv)
{
    const std::string outDir = (argc > 1) ? argv[1] : "Content/Audio";
    std::filesystem::create_directories(outDir);

    auto emit = [&](const std::string& file, const std::vector<float>& buf) -> bool
    {
        const std::string p = outDir + "/" + file;
        if (!WriteWavMono16(p, buf))
        {
            std::cerr << "[FAIL] " << p << "\n";
            return false;
        }
        std::cout << "[WAV] " << std::left << std::setw(28) << file
                  << " | " << std::fixed << std::setprecision(2)
                  << (static_cast<float>(buf.size()) / kSampleRate) << "s | "
                  << (std::filesystem::file_size(p) / 1024) << " KB\n";
        return true;
    };

    bool ok = true;
    ok &= emit("sfx_tmax_idle.wav",        SynthTMAXLoop(21.5f, 2.5f, 2.0f, false));
    ok &= emit("sfx_tmax_rev.wav",         SynthTMAXLoop(46.0f, 68.0f, 2.0f, true));
    ok &= emit("sfx_car_sedan.wav",        SynthCarLoop(36.0f, false, 2.0f));
    ok &= emit("sfx_car_gti.wav",          SynthCarLoop(48.0f, true, 2.0f));
    ok &= emit("sfx_tire_screech.wav",     SynthTireScreech(1.2f));
    ok &= emit("sfx_horn_dz.wav",          SynthHorn(410.0f, 515.0f, 0.65f, true));
    ok &= emit("sfx_tmax_beep.wav",        SynthHorn(620.0f, 780.0f, 0.35f, false));
    ok &= emit("sfx_lighter_flick.wav",    SynthLighterFlick());
    ok &= emit("sfx_smoke_inhale.wav",     SynthSmokeBreath(true));
    ok &= emit("sfx_smoke_exhale.wav",     SynthSmokeBreath(false));
    ok &= emit("sfx_krondari_ratchet.wav", SynthKrondariRatchet());
    ok &= emit("sfx_krondari_slash.wav",   SynthBladeSlash());
    ok &= emit("sfx_pistol_shot.wav",      SynthPistol9mm());
    ok &= emit("sfx_pistol_reload.wav",    SynthPistolReload());
    ok &= emit("sfx_casing_clink.wav",     SynthCasingClink());
    ok &= emit("amb_algiers_city.wav",     SynthAlgiersAmbience());
    ok &= emit("amb_mosque_serenity.wav",  SynthMosqueSerenity());
    ok &= emit("voice_stinger_dz.wav",     SynthStinger(false));
    ok &= emit("meme_stinger_dz.wav",      SynthStinger(true));
    // v9.0.0: 10 authentic physical street, Hanout Ammi Omar, dodane, scooter & weapon SFX!
    ok &= emit("sfx_shop_bell.wav",        SynthShopBell());
    ok &= emit("sfx_cash_register.wav",    SynthCashRegister());
    ok &= emit("sfx_soda_open.wav",        SynthSodaOpen());
    ok &= emit("sfx_food_crunch.wav",      SynthFoodCrunch());
    ok &= emit("sfx_dodane_thump.wav",     SynthDodaneThump());
    ok &= emit("sfx_scooter_rev.wav",      SynthScooterRev());
    ok &= emit("sfx_flag_flap.wav",        SynthFlagFlap());
    ok &= emit("sfx_footstep_concrete.wav",SynthFootstepConcrete());
    ok &= emit("sfx_weapon_equip.wav",     SynthWeaponEquip());
    ok &= emit("sfx_car_door_slam.wav",    SynthCarDoorSlam());

    if (!ok) return 1;
    std::cout << "\n==> Synthesized 29 native 16-bit 44.1kHz PCM WAV assets in " << outDir << "\n";
    return 0;
}
