#include "render/textures.hpp"

#include <cmath>
#include <cstdint>

namespace homti::render {
namespace {

using math::clampf;
using math::lerpf;

std::uint32_t hashu(std::uint32_t x) {
    x ^= x >> 16u;
    x *= 0x7feb352du;
    x ^= x >> 15u;
    x *= 0x846ca68bu;
    x ^= x >> 16u;
    return x;
}

/// Deterministic 0..1 value at an integer lattice point (per-system RNG rule:
/// texture generation never touches the gameplay streams).
float hash01(int x, int y, int seed) {
    const std::uint32_t h = hashu(static_cast<std::uint32_t>(x) * 73856093u ^
                                  static_cast<std::uint32_t>(y) * 19349663u ^
                                  static_cast<std::uint32_t>(seed) * 83492791u);
    return static_cast<float>(h & 0x00FFFFFFu) / 16777215.0f;
}

float smoothstep01(float t) {
    return t * t * (3.0f - 2.0f * t);
}

/// Bilinear value noise on an integer lattice.
float valueNoise(float x, float y, int seed) {
    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));
    const float tx = smoothstep01(x - static_cast<float>(x0));
    const float ty = smoothstep01(y - static_cast<float>(y0));
    const float a = hash01(x0, y0, seed);
    const float b = hash01(x0 + 1, y0, seed);
    const float c = hash01(x0, y0 + 1, seed);
    const float d = hash01(x0 + 1, y0 + 1, seed);
    return lerpf(lerpf(a, b, tx), lerpf(c, d, tx), ty);
}

float fbm(float x, float y, int seed, int octaves = 4) {
    float sum = 0.0f;
    float amp = 0.5f;
    float freq = 1.0f;
    float norm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += amp * valueNoise(x * freq, y * freq, seed + i * 17);
        norm += amp;
        amp *= 0.5f;
        freq *= 2.0f;
    }
    return (norm > 0.0f) ? sum / norm : 0.0f;
}

void put(Texture& t, int x, int y, float r, float g, float b) {
    const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(t.width) +
                           static_cast<std::size_t>(x)) *
                          4u;
    const auto enc = [](float v) {
        return static_cast<std::uint8_t>(clampf(v, 0.0f, 1.0f) * 255.0f + 0.5f);
    };
    t.rgba[i + 0] = enc(r);
    t.rgba[i + 1] = enc(g);
    t.rgba[i + 2] = enc(b);
    t.rgba[i + 3] = 255;
}

Texture blank(int size) {
    Texture t;
    t.width = size;
    t.height = size;
    t.rgba.assign(static_cast<std::size_t>(size) * static_cast<std::size_t>(size) * 4u, 0);
    return t;
}

bool inside(int x, int y, int x0, int y0, int x1, int y1) {
    return x >= x0 && x < x1 && y >= y0 && y < y1;
}

} // namespace

void buildMips(Texture& tex) {
    tex.mips.clear();
    if (tex.width != tex.height || tex.width < 2)
        return;
    if ((tex.width & (tex.width - 1)) != 0)
        return; // the sampler wraps with a mask: powers of two only

    int size = tex.width;
    const std::uint8_t* src = tex.rgba.data();
    while (size >= 2) {
        const int half = size / 2;
        Texture::Mip mip;
        mip.size = half;
        mip.rgba.assign(static_cast<std::size_t>(half) * static_cast<std::size_t>(half) * 4u, 0);
        for (int y = 0; y < half; ++y) {
            for (int x = 0; x < half; ++x) {
                const std::size_t base =
                    (static_cast<std::size_t>(y * 2) * static_cast<std::size_t>(size) +
                     static_cast<std::size_t>(x * 2)) *
                    4u;
                const std::size_t out =
                    (static_cast<std::size_t>(y) * static_cast<std::size_t>(half) +
                     static_cast<std::size_t>(x)) *
                    4u;
                for (int c = 0; c < 3; ++c) {
                    const int sum = src[base + static_cast<std::size_t>(c)] +
                                    src[base + 4u + static_cast<std::size_t>(c)] +
                                    src[base + static_cast<std::size_t>(size) * 4u +
                                        static_cast<std::size_t>(c)] +
                                    src[base + static_cast<std::size_t>(size) * 4u + 4u +
                                        static_cast<std::size_t>(c)];
                    mip.rgba[out + static_cast<std::size_t>(c)] =
                        static_cast<std::uint8_t>((sum + 2) / 4);
                }
                mip.rgba[out + 3u] = 255;
            }
        }
        src = mip.rgba.data();
        tex.mips.push_back(std::move(mip));
        size = half;
    }
}

Texture makeAsphaltTexture(int size) {
    Texture t = blank(size);
    const float scale = 8.0f / static_cast<float>(size);
    const int seam = t.height / 2;

    for (int y = 0; y < t.height; ++y) {
        for (int x = 0; x < t.width; ++x) {
            const float fx = static_cast<float>(x) * scale;
            const float fy = static_cast<float>(y) * scale;
            const float blotch = fbm(fx, fy, 101);
            const float grain = hash01(x, y, 202);
            float base = 0.115f + 0.055f * blotch + 0.045f * (grain - 0.5f);

            // hairline cracks from thresholded ridged noise
            const float vein = fbm(fx * 0.7f + 11.0f, fy * 2.3f + 5.0f, 303, 3);
            if (vein > 0.72f)
                base *= 0.45f;

            // a repair seam across the middle of the tile
            if (y == seam || y == seam + 1)
                base *= 0.55f;
            else if (y == seam - 1 || y == seam + 2)
                base *= 1.18f;

            put(t, x, y, base * 1.03f, base, base * 0.97f);
        }
    }
    buildMips(t);
    return t;
}

Texture makeFacadeTexture(int size, bool lit) {
    Texture t = blank(size);
    const float scale = 4.0f / static_cast<float>(size);

    // window bay geometry inside one tile (tile ~= 2.4 m x 2.7 m)
    const int frameX0 = t.width * 60 / 256;
    const int frameX1 = t.width * 196 / 256;
    const int frameY0 = t.height * 36 / 256;
    const int frameY1 = t.height * 168 / 256;
    const int glassX0 = frameX0 + 6;
    const int glassX1 = frameX1 - 6;
    const int glassY0 = frameY0 + 6;
    const int glassY1 = frameY1 - 6;
    const int sillY0 = frameY1;
    const int sillY1 = frameY1 + 8;
    const int railY0 = t.height * 186 / 256;
    const int railY1 = t.height * 216 / 256;

    for (int y = 0; y < t.height; ++y) {
        for (int x = 0; x < t.width; ++x) {
            const float fx = static_cast<float>(x) * scale;
            const float fy = static_cast<float>(y) * scale;
            const float wallNoise = fbm(fx * 3.0f, fy * 3.0f, 411);
            // grime builds up towards the bottom of the wall
            const float grime = static_cast<float>(y) / static_cast<float>(t.height);

            float r = 0.40f + 0.07f * wallNoise;
            float g = 0.36f + 0.07f * wallNoise;
            float b = 0.30f + 0.06f * wallNoise;
            r *= 1.0f - 0.22f * grime;
            g *= 1.0f - 0.24f * grime;
            b *= 1.0f - 0.26f * grime;

            // floor slab band at the tile edge
            if (y < 6 || y >= t.height - 4) {
                r *= 0.72f;
                g *= 0.72f;
                b *= 0.74f;
            }

            // window frame
            if (inside(x, y, frameX0, frameY0, frameX1, frameY1)) {
                r = 0.58f;
                g = 0.57f;
                b = 0.55f;
            }

            // glass: dusk sky reflection by default, warm interior when lit
            if (inside(x, y, glassX0, glassY0, glassX1, glassY1)) {
                const float gy = static_cast<float>(y - glassY0) /
                                 static_cast<float>(glassY1 - glassY0 > 0 ? glassY1 - glassY0 : 1);
                if (lit) {
                    // curtains + TV flicker: bright at the top, deep amber below
                    r = 0.95f - 0.25f * gy;
                    g = 0.55f - 0.22f * gy;
                    b = 0.20f - 0.10f * gy;
                } else {
                    r = 0.10f - 0.05f * gy;
                    g = 0.14f - 0.07f * gy;
                    b = 0.22f - 0.10f * gy;
                }
                // mullions: four panes
                const int midX = (glassX0 + glassX1) / 2;
                const int midY = (glassY0 + glassY1) / 2;
                if (x == midX || y == midY) {
                    r = 0.50f;
                    g = 0.49f;
                    b = 0.47f;
                }
            }

            // sill under the window
            if (inside(x, y, frameX0 - 6, sillY0, frameX1 + 6, sillY1)) {
                r = 0.62f;
                g = 0.60f;
                b = 0.56f;
            }

            // black iron balcony railing in front of the wall
            if (inside(x, y, frameX0 - 20, railY0, frameX1 + 20, railY1)) {
                const int bar = (x - frameX0 + 20) % 12;
                if (bar < 4) {
                    r = 0.05f;
                    g = 0.05f;
                    b = 0.06f;
                }
            }

            put(t, x, y, r, g, b);
        }
    }
    buildMips(t);
    return t;
}

Texture makeConcreteTexture(int size) {
    Texture t = blank(size);
    const float scale = 6.0f / static_cast<float>(size);
    for (int y = 0; y < t.height; ++y) {
        for (int x = 0; x < t.width; ++x) {
            const float fx = static_cast<float>(x) * scale;
            const float fy = static_cast<float>(y) * scale;
            const float mottle = fbm(fx, fy, 517);
            const float stain = fbm(fx * 0.5f + 3.0f, fy * 0.5f + 7.0f, 518, 3);
            const float grain = hash01(x, y, 519);
            float base = 0.30f + 0.10f * mottle + 0.04f * (grain - 0.5f);
            base *= 1.0f - 0.28f * stain;
            if (hash01(x, y, 520) > 0.988f)
                base *= 0.55f; // pit
            put(t, x, y, base * 1.01f, base, base * 0.97f);
        }
    }
    buildMips(t);
    return t;
}

Texture makeDirtTexture(int size) {
    Texture t = blank(size);
    const float scale = 5.0f / static_cast<float>(size);
    for (int y = 0; y < t.height; ++y) {
        for (int x = 0; x < t.width; ++x) {
            const float fx = static_cast<float>(x) * scale;
            const float fy = static_cast<float>(y) * scale;
            const float patch = fbm(fx, fy, 613);
            const float grain = hash01(x, y, 614);
            float r = 0.20f + 0.11f * patch + 0.05f * (grain - 0.5f);
            float g = 0.15f + 0.09f * patch + 0.04f * (grain - 0.5f);
            float b = 0.10f + 0.06f * patch + 0.03f * (grain - 0.5f);
            if (hash01(x, y, 615) > 0.975f) {
                // small pale stone
                r = 0.42f;
                g = 0.40f;
                b = 0.36f;
            }
            put(t, x, y, r, g, b);
        }
    }
    buildMips(t);
    return t;
}

} // namespace homti::render
