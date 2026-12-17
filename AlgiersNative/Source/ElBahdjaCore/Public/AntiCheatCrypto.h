#pragma once

// =============================================================================
// DZAIR-SHIELD · Pure C++20 Self-Contained Cryptography & String Obfuscation
// Zero third-party dependencies · Standard RFC 6234 SHA-256 · RFC 2104 HMAC
// ChaCha20-inspired Stream Cipher + Encrypt-then-MAC · Compile-Time XOR Strings
// =============================================================================

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace ElBahdja::Shield
{

// ---- Constant-time utilities & secure memory wiping ----
inline void SecureZero(void* ptr, size_t len) noexcept
{
    volatile uint8_t* p = static_cast<volatile uint8_t*>(ptr);
    for (size_t i = 0; i < len; ++i) p[i] = 0;
}

inline bool SecureEquals(const uint8_t* a, const uint8_t* b, size_t len) noexcept
{
    uint8_t diff = 0;
    for (size_t i = 0; i < len; ++i)
        diff |= static_cast<uint8_t>(a[i] ^ b[i]);
    return diff == 0;
}

inline uint32_t RotR32(uint32_t x, uint32_t n) noexcept { return (x >> n) | (x << (32u - n)); }
inline uint32_t RotL32(uint32_t x, uint32_t n) noexcept { return (x << n) | (x >> (32u - n)); }
inline uint64_t RotL64(uint64_t x, uint32_t n) noexcept { return (x << n) | (x >> (64u - n)); }

// ---- SplitMix64 fast deterministic / entropy-seeded PRNG ----
struct SplitMix64
{
    uint64_t state = 0x9E3779B97F4A7C15ULL;

    explicit SplitMix64(uint64_t seed = 0xD2A16E1BA4D1A516ULL) noexcept : state(seed) {}

    uint64_t Next() noexcept
    {
        uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    void MixEntropy(uint64_t e) noexcept
    {
        state ^= e + 0x9E3779B97F4A7C15ULL + (state << 6) + (state >> 2);
        (void)Next();
    }
};

// ---- Fast 64-bit keyed hash for hot-path RAM Vault MACs ----
inline uint64_t KeyedMix64(uint64_t a, uint64_t b, uint64_t c, uint64_t key) noexcept
{
    uint64_t h = key ^ 0xA0761D6478BD642FULL;
    h ^= a * 0xE7037ED1A0B428DBULL;
    h = RotL64(h, 27) * 0x9E3779B185EBCA87ULL;
    h ^= b * 0x8EBC6AF09C88C6E3ULL;
    h = RotL64(h, 31) * 0xC2B2AE3D27D4EB4FULL;
    h ^= c * 0x589965CC75374CC3ULL;
    h ^= h >> 33;
    h *= 0xFF51AFD7ED558CCDULL;
    h ^= h >> 33;
    h *= 0xC4CEB9FE1A85EC53ULL;
    h ^= h >> 33;
    return h;
}

inline uint64_t Fnv1a64(const void* data, size_t len, uint64_t seed = 14695981039346656037ULL) noexcept
{
    const auto* p = static_cast<const uint8_t*>(data);
    uint64_t h = seed;
    for (size_t i = 0; i < len; ++i)
    {
        h ^= static_cast<uint64_t>(p[i]);
        h *= 1099511628211ULL;
    }
    return h;
}

// ---- RFC 6234 SHA-256 ----
using Sha256Digest = std::array<uint8_t, 32>;

class Sha256
{
public:
    Sha256() noexcept { Reset(); }

    void Reset() noexcept
    {
        h_[0] = 0x6A09E667u; h_[1] = 0xBB67AE85u; h_[2] = 0x3C6EF372u; h_[3] = 0xA54FF53Au;
        h_[4] = 0x510E527Fu; h_[5] = 0x9B05688Cu; h_[6] = 0x1F83D9ABu; h_[7] = 0x5BE0CD19u;
        totalBits_ = 0;
        bufLen_ = 0;
    }

    void Update(const void* data, size_t len) noexcept
    {
        if (!data || len == 0) return;
        const auto* p = static_cast<const uint8_t*>(data);
        totalBits_ += static_cast<uint64_t>(len) * 8ULL;

        if (bufLen_ > 0)
        {
            const size_t need = 64 - bufLen_;
            const size_t take = (len < need) ? len : need;
            std::memcpy(buf_ + bufLen_, p, take);
            bufLen_ += take;
            p += take;
            len -= take;
            if (bufLen_ == 64)
            {
                Compress(buf_);
                bufLen_ = 0;
            }
        }
        while (len >= 64)
        {
            Compress(p);
            p += 64;
            len -= 64;
        }
        if (len > 0)
        {
            std::memcpy(buf_, p, len);
            bufLen_ = len;
        }
    }

    void Update(std::string_view sv) noexcept { Update(sv.data(), sv.size()); }

    Sha256Digest Final() noexcept
    {
        buf_[bufLen_++] = 0x80u;
        if (bufLen_ > 56)
        {
            std::memset(buf_ + bufLen_, 0, 64 - bufLen_);
            Compress(buf_);
            bufLen_ = 0;
        }
        std::memset(buf_ + bufLen_, 0, 56 - bufLen_);
        for (int i = 0; i < 8; ++i)
            buf_[56 + i] = static_cast<uint8_t>((totalBits_ >> (56 - i * 8)) & 0xFFu);
        Compress(buf_);

        Sha256Digest out{};
        for (int i = 0; i < 8; ++i)
        {
            out[static_cast<size_t>(i * 4 + 0)] = static_cast<uint8_t>((h_[i] >> 24) & 0xFFu);
            out[static_cast<size_t>(i * 4 + 1)] = static_cast<uint8_t>((h_[i] >> 16) & 0xFFu);
            out[static_cast<size_t>(i * 4 + 2)] = static_cast<uint8_t>((h_[i] >> 8)  & 0xFFu);
            out[static_cast<size_t>(i * 4 + 3)] = static_cast<uint8_t>((h_[i])       & 0xFFu);
        }
        SecureZero(buf_, sizeof(buf_));
        return out;
    }

    static Sha256Digest Hash(const void* data, size_t len) noexcept
    {
        Sha256 s;
        s.Update(data, len);
        return s.Final();
    }

    static Sha256Digest Hash(std::string_view sv) noexcept { return Hash(sv.data(), sv.size()); }

private:
    void Compress(const uint8_t block[64]) noexcept
    {
        static constexpr uint32_t K[64] = {
            0x428A2F98u, 0x71374491u, 0xB5C0FBCFu, 0xE9B5DBA5u, 0x3956C25Bu, 0x59F111F1u, 0x923F82A4u, 0xAB1C5ED5u,
            0xD807AA98u, 0x12835B01u, 0x243185BEu, 0x550C7DC3u, 0x72BE5D74u, 0x80DEB1FEu, 0x9BDC06A7u, 0xC19BF174u,
            0xE49B69C1u, 0xEFBE4786u, 0x0FC19DC6u, 0x240CA1CCu, 0x2DE92C6Fu, 0x4A7484AAu, 0x5CB0A9DCu, 0x76F988DAu,
            0x983E5152u, 0xA831C66Du, 0xB00327C8u, 0xBF597FC7u, 0xC6E00BF3u, 0xD5A79147u, 0x06CA6351u, 0x14292967u,
            0x27B70A85u, 0x2E1B2138u, 0x4D2C6DFCu, 0x53380D13u, 0x650A7354u, 0x766A0ABBu, 0x81C2C92Eu, 0x92722C85u,
            0xA2BFE8A1u, 0xA81A664Bu, 0xC24B8B70u, 0xC76C51A3u, 0xD192E819u, 0xD6990624u, 0xF40E3585u, 0x106AA070u,
            0x19A4C116u, 0x1E376C08u, 0x2748774Cu, 0x34B0BCB5u, 0x391C0CB3u, 0x4ED8AA4Au, 0x5B9CCA4Fu, 0x682E6FF3u,
            0x748F82EEu, 0x78A5636Fu, 0x84C87814u, 0x8CC70208u, 0x90BEFFFAu, 0xA4506CEBu, 0xBEF9A3F7u, 0xC67178F2u,
        };
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
        {
            w[i] = (static_cast<uint32_t>(block[i * 4 + 0]) << 24) |
                   (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(block[i * 4 + 2]) << 8)  |
                   (static_cast<uint32_t>(block[i * 4 + 3]));
        }
        for (int i = 16; i < 64; ++i)
        {
            const uint32_t s0 = RotR32(w[i - 15], 7) ^ RotR32(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const uint32_t s1 = RotR32(w[i - 2], 17) ^ RotR32(w[i - 2], 19)  ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3];
        uint32_t e = h_[4], f = h_[5], g = h_[6], h = h_[7];
        for (int i = 0; i < 64; ++i)
        {
            const uint32_t S1 = RotR32(e, 6) ^ RotR32(e, 11) ^ RotR32(e, 25);
            const uint32_t ch = (e & f) ^ ((~e) & g);
            const uint32_t temp1 = h + S1 + ch + K[i] + w[i];
            const uint32_t S0 = RotR32(a, 2) ^ RotR32(a, 13) ^ RotR32(a, 22);
            const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t temp2 = S0 + maj;
            h = g; g = f; f = e; e = d + temp1;
            d = c; c = b; b = a; a = temp1 + temp2;
        }
        h_[0] += a; h_[1] += b; h_[2] += c; h_[3] += d;
        h_[4] += e; h_[5] += f; h_[6] += g; h_[7] += h;
        SecureZero(w, sizeof(w));
    }

    uint32_t h_[8]{};
    uint64_t totalBits_ = 0;
    uint8_t  buf_[64]{};
    size_t   bufLen_ = 0;
};

// ---- RFC 2104 HMAC-SHA256 ----
inline Sha256Digest HmacSha256(const uint8_t* key, size_t keyLen,
                               const uint8_t* msg, size_t msgLen) noexcept
{
    uint8_t kPad[64]{};
    if (keyLen > 64)
    {
        auto kh = Sha256::Hash(key, keyLen);
        std::memcpy(kPad, kh.data(), 32);
        SecureZero(kh.data(), kh.size());
    }
    else if (key && keyLen > 0)
    {
        std::memcpy(kPad, key, keyLen);
    }

    uint8_t iPad[64], oPad[64];
    for (size_t i = 0; i < 64; ++i)
    {
        iPad[i] = static_cast<uint8_t>(kPad[i] ^ 0x36u);
        oPad[i] = static_cast<uint8_t>(kPad[i] ^ 0x5Cu);
    }

    Sha256 inner;
    inner.Update(iPad, 64);
    if (msg && msgLen > 0) inner.Update(msg, msgLen);
    auto innerHash = inner.Final();

    Sha256 outer;
    outer.Update(oPad, 64);
    outer.Update(innerHash.data(), 32);
    auto mac = outer.Final();

    SecureZero(kPad, sizeof(kPad));
    SecureZero(iPad, sizeof(iPad));
    SecureZero(oPad, sizeof(oPad));
    SecureZero(innerHash.data(), innerHash.size());
    return mac;
}

inline Sha256Digest HmacSha256(const Sha256Digest& key, std::string_view msg) noexcept
{
    return HmacSha256(key.data(), key.size(),
                      reinterpret_cast<const uint8_t*>(msg.data()), msg.size());
}

// ---- RFC 8439 ChaCha20 Stream Cipher (20 rounds, 256-bit key, 96-bit nonce) ----
inline void ChaCha20QuarterRound(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d) noexcept
{
    a += b; d ^= a; d = RotL32(d, 16);
    c += d; b ^= c; b = RotL32(b, 12);
    a += b; d ^= a; d = RotL32(d, 8);
    c += d; b ^= c; b = RotL32(b, 7);
}

inline uint32_t LoadLE32(const uint8_t* p) noexcept
{
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

inline void StoreLE32(uint8_t* p, uint32_t v) noexcept
{
    p[0] = static_cast<uint8_t>(v & 0xFFu);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    p[2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
    p[3] = static_cast<uint8_t>((v >> 24) & 0xFFu);
}

inline void ChaCha20Xor(const uint8_t key[32], const uint8_t nonce[12],
                        uint32_t counter, uint8_t* data, size_t len) noexcept
{
    uint32_t st[16];
    st[0] = 0x61707865u; st[1] = 0x3320646Eu; st[2] = 0x79622D32u; st[3] = 0x6B206574u;
    for (int i = 0; i < 8; ++i) st[4 + i] = LoadLE32(key + i * 4);
    st[12] = counter;
    st[13] = LoadLE32(nonce + 0);
    st[14] = LoadLE32(nonce + 4);
    st[15] = LoadLE32(nonce + 8);

    uint8_t block[64];
    size_t off = 0;
    while (off < len)
    {
        uint32_t x[16];
        std::memcpy(x, st, sizeof(st));
        for (int r = 0; r < 10; ++r)
        {
            ChaCha20QuarterRound(x[0], x[4], x[8],  x[12]);
            ChaCha20QuarterRound(x[1], x[5], x[9],  x[13]);
            ChaCha20QuarterRound(x[2], x[6], x[10], x[14]);
            ChaCha20QuarterRound(x[3], x[7], x[11], x[15]);
            ChaCha20QuarterRound(x[0], x[5], x[10], x[15]);
            ChaCha20QuarterRound(x[1], x[6], x[11], x[12]);
            ChaCha20QuarterRound(x[2], x[7], x[8],  x[13]);
            ChaCha20QuarterRound(x[3], x[4], x[9],  x[14]);
        }
        for (int i = 0; i < 16; ++i) StoreLE32(block + i * 4, x[i] + st[i]);
        const size_t take = (len - off < 64) ? (len - off) : 64;
        for (size_t i = 0; i < take; ++i) data[off + i] ^= block[i];
        off += take;
        ++st[12];
        SecureZero(x, sizeof(x));
    }
    SecureZero(block, sizeof(block));
    SecureZero(st, sizeof(st));
}

// ---- Authenticated Encrypt-Then-MAC: [12-byte nonce][ciphertext][32-byte HMAC-SHA256] ----
inline std::vector<uint8_t> EncryptThenMac(const Sha256Digest& masterKey,
                                           const uint8_t nonce[12],
                                           const uint8_t* plain, size_t plainLen,
                                           std::string_view aad = {})
{
    // Derive independent encryption and MAC subkeys via HMAC domain separation
    auto encKey = HmacSha256(masterKey, "DZSHIELD-ENC-V1");
    auto macKey = HmacSha256(masterKey, "DZSHIELD-MAC-V1");

    std::vector<uint8_t> out(12 + plainLen + 32);
    std::memcpy(out.data(), nonce, 12);
    if (plainLen > 0)
    {
        std::memcpy(out.data() + 12, plain, plainLen);
        ChaCha20Xor(encKey.data(), nonce, 1u, out.data() + 12, plainLen);
    }

    // MAC over (aad || nonce || ciphertext || lenLE64)
    std::vector<uint8_t> macBuf;
    macBuf.reserve(aad.size() + 12 + plainLen + 8);
    macBuf.insert(macBuf.end(), aad.begin(), aad.end());
    macBuf.insert(macBuf.end(), out.begin(), out.begin() + static_cast<ptrdiff_t>(12 + plainLen));
    const uint64_t l64 = static_cast<uint64_t>(plainLen);
    for (int i = 0; i < 8; ++i) macBuf.push_back(static_cast<uint8_t>((l64 >> (i * 8)) & 0xFFu));

    auto tag = HmacSha256(macKey.data(), 32, macBuf.data(), macBuf.size());
    std::memcpy(out.data() + 12 + plainLen, tag.data(), 32);

    SecureZero(encKey.data(), 32);
    SecureZero(macKey.data(), 32);
    SecureZero(macBuf.data(), macBuf.size());
    SecureZero(tag.data(), 32);
    return out;
}

inline bool VerifyAndDecrypt(const Sha256Digest& masterKey,
                             const uint8_t* blob, size_t blobLen,
                             std::vector<uint8_t>& outPlain,
                             std::string_view aad = {})
{
    if (!blob || blobLen < 44) return false;
    const size_t ctLen = blobLen - 44;
    const uint8_t* nonce = blob;
    const uint8_t* ct    = blob + 12;
    const uint8_t* tag   = blob + 12 + ctLen;

    auto encKey = HmacSha256(masterKey, "DZSHIELD-ENC-V1");
    auto macKey = HmacSha256(masterKey, "DZSHIELD-MAC-V1");

    std::vector<uint8_t> macBuf;
    macBuf.reserve(aad.size() + 12 + ctLen + 8);
    macBuf.insert(macBuf.end(), aad.begin(), aad.end());
    macBuf.insert(macBuf.end(), blob, blob + 12 + ctLen);
    const uint64_t l64 = static_cast<uint64_t>(ctLen);
    for (int i = 0; i < 8; ++i) macBuf.push_back(static_cast<uint8_t>((l64 >> (i * 8)) & 0xFFu));

    auto expect = HmacSha256(macKey.data(), 32, macBuf.data(), macBuf.size());
    const bool ok = SecureEquals(expect.data(), tag, 32);

    SecureZero(macKey.data(), 32);
    SecureZero(macBuf.data(), macBuf.size());
    SecureZero(expect.data(), 32);

    if (!ok)
    {
        SecureZero(encKey.data(), 32);
        outPlain.clear();
        return false;
    }

    outPlain.assign(ct, ct + ctLen);
    if (ctLen > 0)
        ChaCha20Xor(encKey.data(), nonce, 1u, outPlain.data(), ctLen);
    SecureZero(encKey.data(), 32);
    return true;
}

// ---- Hex & Base64URL encoding helpers ----
inline std::string ToHex(const uint8_t* data, size_t len)
{
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.resize(len * 2);
    for (size_t i = 0; i < len; ++i)
    {
        out[i * 2 + 0] = kHex[(data[i] >> 4) & 0xFu];
        out[i * 2 + 1] = kHex[data[i] & 0xFu];
    }
    return out;
}

inline bool FromHex(std::string_view hex, std::vector<uint8_t>& out)
{
    if (hex.size() % 2 != 0) return false;
    out.resize(hex.size() / 2);
    auto nib = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < out.size(); ++i)
    {
        const int hi = nib(hex[i * 2]);
        const int lo = nib(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) { out.clear(); return false; }
        out[i] = static_cast<uint8_t>((hi << 4) | lo);
    }
    return true;
}

inline std::string ToBase64Url(const uint8_t* data, size_t len)
{
    static constexpr char kTbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    for (size_t i = 0; i < len; i += 3)
    {
        const uint32_t b0 = data[i];
        const uint32_t b1 = (i + 1 < len) ? data[i + 1] : 0u;
        const uint32_t b2 = (i + 2 < len) ? data[i + 2] : 0u;
        const uint32_t t = (b0 << 16) | (b1 << 8) | b2;
        out.push_back(kTbl[(t >> 18) & 63u]);
        out.push_back(kTbl[(t >> 12) & 63u]);
        if (i + 1 < len) out.push_back(kTbl[(t >> 6) & 63u]);
        if (i + 2 < len) out.push_back(kTbl[t & 63u]);
    }
    return out;
}

inline bool FromBase64Url(std::string_view s, std::vector<uint8_t>& out)
{
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '-' || c == '+') return 62;
        if (c == '_' || c == '/') return 63;
        return -1;
    };
    while (!s.empty() && s.back() == '=') s.remove_suffix(1);
    if (s.size() % 4 == 1) return false;
    out.clear();
    out.reserve((s.size() * 3) / 4);
    uint32_t acc = 0;
    int bits = 0;
    for (char c : s)
    {
        const int v = val(c);
        if (v < 0) { out.clear(); return false; }
        acc = (acc << 6) | static_cast<uint32_t>(v);
        bits += 6;
        if (bits >= 8)
        {
            bits -= 8;
            out.push_back(static_cast<uint8_t>((acc >> bits) & 0xFFu));
        }
    }
    return true;
}

// ---- Compile-time XOR + rolling stream string obfuscator (zero plaintext in .rodata!) ----
template <size_t N, uint8_t K0, uint8_t K1>
struct ObfString
{
    std::array<uint8_t, N> enc{};

    consteval explicit ObfString(const char (&lit)[N]) noexcept
    {
        for (size_t i = 0; i < N; ++i)
        {
            const uint8_t mask = static_cast<uint8_t>((K0 ^ static_cast<uint8_t>(i * 37u + K1)) + static_cast<uint8_t>(i * 13u));
            enc[i] = static_cast<uint8_t>(static_cast<uint8_t>(lit[i]) ^ mask);
        }
    }

    std::string Decrypt() const
    {
        static_assert(N >= 1);
        std::string s(N - 1, '\0');
        for (size_t i = 0; i < N - 1; ++i)
        {
            const uint8_t mask = static_cast<uint8_t>((K0 ^ static_cast<uint8_t>(i * 37u + K1)) + static_cast<uint8_t>(i * 13u));
            volatile uint8_t b = enc[i];
            s[i] = static_cast<char>(b ^ mask);
        }
        return s;
    }
};

#define DZ_OBF(lit)                                                                                \
    ([]() -> std::string {                                                                         \
        constexpr ::ElBahdja::Shield::ObfString<                                                   \
            sizeof(lit),                                                                           \
            static_cast<uint8_t>((__LINE__ * 73u + 0x5Au) & 0xFFu),                                \
            static_cast<uint8_t>((__COUNTER__ * 41u + sizeof(lit) * 19u + 0xA7u) & 0xFFu)>         \
            kObf(lit);                                                                             \
        return kObf.Decrypt();                                                                     \
    }())

} // namespace ElBahdja::Shield
