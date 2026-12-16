#pragma once

// =============================================================================
// DZAIR-SHIELD v14.0.0 — Pure C++20 Multi-Layer Anti-Cheat & Integrity Core
// -----------------------------------------------------------------------------
//  Layer 1: Self-contained SHA-256 / HMAC-SHA256 / ChaCha20-AEAD (AntiCheatCrypto.h)
//  Layer 2: Rotating-Key Split-Share RAM Vault (SecureValue<T>) + Honeypot Traps
//  Layer 3: Hash-Chained Authoritative Economy Ledger
//  Layer 4: Multi-Clock Anti-Speedhack / Anti-SlowMo Guard
//  Layer 5: Physics Anti-Teleport / Anti-Fly / Anti-RapidFire / Anti-Godmode
//  Layer 6: Authenticated Encrypted Anti-Rollback Save Codec (DZS1:...)
//  Layer 7: JNI Command Firewall, Token-Bucket Rate Limiter & NaN/Inf Filter
//  Layer 8: GLB Binary Header & Geometry Bounds Sanitizer
//  Layer 9: Mutual Java <-> C++20 Rolling Challenge-Response & Heartbeat Watchdog
//  Layer 10: Signed Server-Ready Attestation Receipt Generator
// =============================================================================

#include "AntiCheatCrypto.h"
#include "CoreMath.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace ElBahdja::Shield
{

// ---- Integrity Tiers (graduated non-false-positive policy) ----
enum class IntegrityLevel : uint8_t
{
    Trusted    = 0, // score 0..19   -> green shield, normal play & saves
    Watch      = 1, // score 20..44  -> amber shield, advisory monitoring (e.g., rooted device/emulator)
    Quarantine = 2, // score 45..74  -> orange alert, rollback active values & block saving
    Lockdown   = 3, // score >= 75   -> red shield, freeze gameplay & display tamper report
};

// ---- 32-bit Threat Detection Bitmask ----
enum ThreatFlags : uint32_t
{
    FLAG_NONE                 = 0u,
    FLAG_RAM_VAULT_TAMPER     = 1u << 0,  // SecureValue share/canary/MAC mismatch
    FLAG_RAW_FIELD_DESYNC     = 1u << 1,  // GameGuardian edited plaintext field vs encrypted Vault
    FLAG_HONEYPOT_TRIPPED     = 1u << 2,  // External scanner poked decoy trap RAM address
    FLAG_MEMORY_FREEZE        = 1u << 3,  // Health/ammo refused authorized decrease (freeze godmode)
    FLAG_SPEEDHACK_FAST       = 1u << 4,  // Sustained clock acceleration (>1.38x)
    FLAG_SPEEDHACK_SLOW       = 1u << 5,  // Sustained slow-motion clock manipulation (<0.58x)
    FLAG_TELEPORT_HACK        = 1u << 6,  // Unauthorized position jump without TeleportToken
    FLAG_OUT_OF_BOUNDS        = 1u << 7,  // Position outside Algiers world limits or NaN/Inf
    FLAG_VEHICLE_SPEED_HACK   = 1u << 8,  // Impossible sustained velocity beyond class limit
    FLAG_RAPID_FIRE_HACK      = 1u << 9,  // Weapon fired faster than physical cooldown
    FLAG_INFINITE_AMMO_HACK   = 1u << 10, // Ammo count increased without reload/purchase
    FLAG_ECONOMY_ANOMALY      = 1u << 11, // Impossible dinar/respect delta or ledger break
    FLAG_SAVE_TAMPER          = 1u << 12, // Forged/corrupted save HMAC or wrong device binding
    FLAG_SAVE_ROLLBACK        = 1u << 13, // Replayed older save sequence counter
    FLAG_FORGED_JNI_CALL      = 1u << 14, // Blocked legacy plaintext SET_SAVE_* or invalid JNI call
    FLAG_RATE_LIMIT_FLOOD     = 1u << 15, // Script flooding actions/purchases/teleports
    FLAG_DEBUGGER_ATTACHED    = 1u << 16, // TracerPid != 0 or Java debugger attached
    FLAG_FRIDA_DETECTED       = 1u << 17, // Frida thread, port 27042/27043, or gadget map
    FLAG_HOOK_FRAMEWORK       = 1u << 18, // Xposed / LSPosed / Substrate / Dobby / SandHook / GG
    FLAG_SCRIPT_ENGINE_MAP    = 1u << 19, // Injected Lua / CLEO / ModMenu / RWX shellcode map
    FLAG_CODE_HASH_TAMPER     = 1u << 20, // Self ELF .text SHA-256 changed / inline trampoline
    FLAG_JNI_TABLE_HOOK       = 1u << 21, // JNIEnv->functions outside legitimate runtime
    FLAG_APK_SIGNATURE_BAD    = 1u << 22, // Repackaged APK certificate SHA-256 mismatch
    FLAG_ASSET_TAMPER         = 1u << 23, // Staged JSON/GLB/texture SHA-256 mismatch or bad manifest MAC
    FLAG_DEX_TAMPER           = 1u << 24, // classes.dex anomaly or package/debuggable mismatch
    FLAG_HEARTBEAT_DEAD       = 1u << 25, // Java security guard patched out (missed challenge)
    FLAG_SYNTHETIC_INPUT      = 1u << 26, // Autoclicker / macro / accessibility injected touch burst
    FLAG_OVERLAY_OBSCURED     = 1u << 27, // Tapjacking / floating cheat overlay obscuring touch (advisory)
    FLAG_ROOT_ADVISORY        = 1u << 28, // Root / Magisk / su binaries present (advisory only)
    FLAG_VIRTUAL_SPACE        = 1u << 29, // Running inside dual-space / clone / virtual hook app
    FLAG_ENV_INJECTION        = 1u << 30, // LD_PRELOAD / unsafe dynamic loader environment
    FLAG_GLB_MALFORMED        = 1u << 31, // Blocked corrupted/crafted GLB mod injection
};

enum class EconomyReason : uint16_t
{
    InitialSpawn    = 1,
    SignedSaveLoad  = 2,
    LegacyMigration = 3,
    PickupDinar     = 4,
    MissionReward   = 5,
    CombatBounty    = 6,
    SalatBlessing   = 7,
    ShopUpgradeBuy  = 8,
    HanoutBuy       = 9,
    AmmoBuy         = 10,
    PoliceFine      = 11,
    HospitalRespawn = 12,
    RespectGain     = 13,
    EscapeBonus     = 14,
};

struct AuditEvent
{
    uint32_t tick   = 0;
    uint32_t flag   = 0;
    int32_t  weight = 0;
    char     code[24]{};
    char     detail[64]{};
};

// ---- Helper: convert raw float/int to/from uint64_t deterministically ----
template <typename T>
inline uint64_t PackBits64(T v) noexcept
{
    static_assert(sizeof(T) <= 8);
    uint64_t r = 0;
    std::memcpy(&r, &v, sizeof(T));
    return r;
}

template <typename T>
inline T UnpackBits64(uint64_t r) noexcept
{
    static_assert(sizeof(T) <= 8);
    T v{};
    std::memcpy(&v, &r, sizeof(T));
    return v;
}

// =============================================================================
// Layer 2: SecureValue<T> — Dual-Split Rotating-Key Encrypted RAM Vault Cell
// Defeats static value scans, increased/decreased scans & single-word RAM edits
// =============================================================================
template <typename T>
class SecureValue
{
public:
    SecureValue() noexcept { Init(T{}, 0x16D2A16B4E5F9123ULL); }

    void Init(T initial, uint64_t seed) noexcept
    {
        rng_ = SplitMix64(seed ^ reinterpret_cast<uintptr_t>(this));
        salt_ = rng_.Next() | 1ULL;
        seq_ = 1u;
        Write(initial);
    }

    void Write(T value) noexcept
    {
        const uint64_t bits = PackBits64(value);
        const uint64_t kA = rng_.Next();
        const uint64_t kB = rng_.Next();
        const uint64_t split = rng_.Next();
        ++seq_;
        keyA_    = kA;
        keyB_    = kB;
        shareA_  = (bits ^ split) ^ kA;
        shareB_  = split ^ kB;
        canary_  = (~bits) ^ RotL64(salt_, static_cast<uint32_t>(seq_ & 63u));
        backup_  = (bits + 0x517CC1B727220A95ULL) ^ KeyedMix64(kA, kB, salt_, 0x16161616u);
        mac_     = KeyedMix64(bits, kA ^ kB, seq_, salt_);
    }

    // Re-encrypts the stored value with brand new random keys without changing logical value!
    bool ReKey() noexcept
    {
        T cur{};
        if (!ReadVerified(cur)) return false;
        Write(cur);
        return true;
    }

    bool ReadVerified(T& out) const noexcept
    {
        const uint64_t bits   = (shareA_ ^ keyA_) ^ (shareB_ ^ keyB_);
        const uint64_t expCan = (~bits) ^ RotL64(salt_, static_cast<uint32_t>(seq_ & 63u));
        const uint64_t expMac = KeyedMix64(bits, keyA_ ^ keyB_, seq_, salt_);
        const uint64_t bakBit = (backup_ ^ KeyedMix64(keyA_, keyB_, salt_, 0x16161616u)) - 0x517CC1B727220A95ULL;
        if (canary_ != expCan || mac_ != expMac || bakBit != bits)
        {
            // Attempt majority recovery from backup if only one share was flipped
            const uint64_t bakCan = (~bakBit) ^ RotL64(salt_, static_cast<uint32_t>(seq_ & 63u));
            const uint64_t bakMac = KeyedMix64(bakBit, keyA_ ^ keyB_, seq_, salt_);
            if (canary_ == bakCan && mac_ == bakMac)
            {
                out = UnpackBits64<T>(bakBit);
            }
            return false;
        }
        out = UnpackBits64<T>(bits);
        return true;
    }

    T GetUncheckedOrZero() const noexcept
    {
        T v{};
        if (ReadVerified(v)) return v;
        return T{};
    }

    uint64_t Sequence() const noexcept { return seq_; }

    // Exposed ONLY for red-team unit test simulation of external RAM tamper
    void DebugCorruptShareAForTest(uint64_t xorMask) noexcept { shareA_ ^= xorMask; }

private:
    uint64_t   shareA_ = 0;
    uint64_t   keyA_   = 0;
    uint64_t   canary_ = 0;
    uint64_t   shareB_ = 0;
    uint64_t   mac_    = 0;
    uint64_t   keyB_   = 0;
    uint64_t   backup_ = 0;
    uint64_t   salt_   = 0;
    uint64_t   seq_    = 0;
    SplitMix64 rng_{};
};

// ---- Honeypot decoy cell (mimics exact plaintext dinar/hp value to bait GameGuardian!) ----
struct HoneypotBank
{
    volatile int32_t decoyDinarA  = 3000;
    volatile int32_t decoyDinarB  = 3000;
    volatile float   decoyHealth  = 100.0f;
    volatile int32_t decoyAmmo    = 15;
    volatile int32_t decoyRespect = 0;
    uint64_t         expectHash   = 0;

    void Sync(int32_t dinar, float hp, int32_t ammo, int32_t respect, uint64_t salt) noexcept
    {
        decoyDinarA  = dinar;
        decoyDinarB  = dinar;
        decoyHealth  = hp;
        decoyAmmo    = ammo;
        decoyRespect = respect;
        expectHash   = Compute(salt);
    }

    bool Verify(uint64_t salt) const noexcept
    {
        return Compute(salt) == expectHash;
    }

private:
    uint64_t Compute(uint64_t salt) const noexcept
    {
        const uint64_t a = (static_cast<uint64_t>(static_cast<uint32_t>(decoyDinarA)) << 32) |
                           static_cast<uint32_t>(decoyDinarB);
        const uint32_t hb = static_cast<uint32_t>(PackBits64(static_cast<float>(decoyHealth)));
        const uint64_t b = (static_cast<uint64_t>(hb) << 32) | static_cast<uint32_t>(decoyAmmo);
        const uint64_t c = static_cast<uint64_t>(static_cast<uint32_t>(decoyRespect));
        return KeyedMix64(a, b, c, salt ^ 0x484F4E4559504F54ULL);
    }
};

// =============================================================================
// Layer 3: Hash-Chained Authoritative Economy Ledger
// =============================================================================
class EconomyLedger
{
public:
    static constexpr int32_t kMaxDinarBalance       = 50'000'000;
    static constexpr int32_t kMaxSingleRewardDzd    = 50'000;
    static constexpr int32_t kMaxSingleSpendDzd     = 500'000;
    static constexpr int32_t kMaxRespectBalance     = 1'000'000;
    static constexpr int32_t kMaxSingleRespectDelta = 2'500;

    void Reset(uint64_t sessionSeed, int32_t startDinar, int32_t startRespect) noexcept
    {
        count_ = 0;
        tip_ = Sha256::Hash(&sessionSeed, sizeof(sessionSeed));
        AppendInternal(0, EconomyReason::InitialSpawn, startDinar, 0, startDinar);
        if (startRespect > 0)
            AppendInternal(0, EconomyReason::RespectGain, startRespect, 0, startRespect);
    }

    bool RecordDinar(uint32_t tick, EconomyReason reason, int32_t prevBal, int32_t delta, int32_t& outNew) noexcept
    {
        const bool isBootstrap = (reason == EconomyReason::SignedSaveLoad || reason == EconomyReason::LegacyMigration);
        if (!isBootstrap)
        {
            if (delta > kMaxSingleRewardDzd) return false;
            if (delta < -kMaxSingleSpendDzd) return false;
        }
        const int64_t sum = static_cast<int64_t>(prevBal) + static_cast<int64_t>(delta);
        if (sum < 0 || sum > kMaxDinarBalance)
        {
            if (delta < 0 && (reason == EconomyReason::PoliceFine || reason == EconomyReason::HospitalRespawn))
                outNew = 0;
            else
                return false;
        }
        else
        {
            outNew = static_cast<int32_t>(sum);
        }
        AppendInternal(tick, reason, delta, prevBal, outNew);
        return true;
    }

    bool RecordRespect(uint32_t tick, EconomyReason reason, int32_t prevXp, int32_t delta, int32_t& outNew) noexcept
    {
        const bool isBootstrap = (reason == EconomyReason::SignedSaveLoad || reason == EconomyReason::LegacyMigration);
        if (!isBootstrap && (delta < 0 || delta > kMaxSingleRespectDelta)) return false;
        const int64_t sum = static_cast<int64_t>(prevXp) + static_cast<int64_t>(delta);
        if (sum < 0 || sum > kMaxRespectBalance) return false;
        outNew = static_cast<int32_t>(sum);
        AppendInternal(tick, reason, delta, prevXp, outNew);
        return true;
    }

    uint32_t Count() const noexcept { return count_; }
    const Sha256Digest& TipHash() const noexcept { return tip_; }

private:
    void AppendInternal(uint32_t tick, EconomyReason reason, int32_t delta, int32_t prevV, int32_t newV) noexcept
    {
        uint8_t rec[52]{};
        std::memcpy(rec, tip_.data(), 32);
        StoreLE32(rec + 32, tick);
        StoreLE32(rec + 36, static_cast<uint32_t>(reason));
        StoreLE32(rec + 40, static_cast<uint32_t>(delta));
        StoreLE32(rec + 44, static_cast<uint32_t>(prevV));
        StoreLE32(rec + 48, static_cast<uint32_t>(newV));
        tip_ = Sha256::Hash(rec, sizeof(rec));
        ++count_;
    }

    Sha256Digest tip_{};
    uint32_t     count_ = 0;
};

// =============================================================================
// Layer 4: Multi-Clock Anti-Speedhack / Anti-SlowMo Guard
// Compares caller dtSec vs CLOCK_MONOTONIC_RAW vs CLOCK_BOOTTIME!
// =============================================================================
class ClockGuard
{
public:
    struct Result
    {
        float safeDtSec     = 1.0f / 60.0f;
        bool  speedFastHit  = false;
        bool  speedSlowHit  = false;
        float lastRatio     = 1.0f;
    };

    void Reset(double monoRawS, double bootS) noexcept
    {
        initialized_ = true;
        prevRawS_ = monoRawS;
        prevBootS_ = bootS;
        winCallerS_ = 0.0;
        winRawS_ = 0.0;
        winBootS_ = 0.0;
        fastStreak_ = 0;
        slowStreak_ = 0;
        lastRatio_ = 1.0f;
    }

    Result Step(float callerDtSec, double monoRawS, double bootS, bool paused) noexcept
    {
        Result r{};
        if (!std::isfinite(callerDtSec) || callerDtSec < 0.0f) callerDtSec = 1.0f / 60.0f;
        if (!initialized_)
        {
            Reset(monoRawS, bootS);
            r.safeDtSec = std::clamp(callerDtSec, 0.001f, 0.05f);
            return r;
        }

        const double dRaw  = monoRawS - prevRawS_;
        const double dBoot = bootS - prevBootS_;
        prevRawS_  = monoRawS;
        prevBootS_ = bootS;

        // App resumed from sleep/pause or OS hiccup (>1.5s) or backwards glitch -> soft resync, zero false positive!
        if (paused || dRaw < -0.05 || dRaw > 1.5 || dBoot < -0.05 || dBoot > 1.5)
        {
            winCallerS_ = winRawS_ = winBootS_ = 0.0;
            fastStreak_ = slowStreak_ = 0;
            r.safeDtSec = std::clamp(callerDtSec, 0.001f, 0.05f);
            return r;
        }

        const double refDt = std::max(dRaw, 0.0005);
        // Clamp effective simulation dt against raw monotonic clock (+12% jitter headroom)
        const float maxAllowedDt = static_cast<float>(std::min(0.12, refDt * 1.12 + 0.004));
        r.safeDtSec = std::clamp(std::min(callerDtSec, maxAllowedDt), 0.001f, 0.12f);

        winCallerS_ += static_cast<double>(callerDtSec);
        winRawS_    += dRaw;
        winBootS_   += dBoot;

        // Evaluate every ~1.25 real seconds of active gameplay
        if (winRawS_ >= 1.25)
        {
            const double ratioCallerVsRaw  = winCallerS_ / std::max(winRawS_, 0.1);
            const double ratioBootVsRaw    = winBootS_   / std::max(winRawS_, 0.1);
            lastRatio_ = static_cast<float>(ratioCallerVsRaw);

            // Detect caller-dt speedhack OR hooked clock_gettime(MONOTONIC_RAW vs BOOTTIME divergence!)
            const bool isFast = (ratioCallerVsRaw > 1.38) || (ratioBootVsRaw > 1.45) || (ratioBootVsRaw < 0.62);
            const bool isSlow = (ratioCallerVsRaw < 0.58) && (winCallerS_ > 0.05);

            if (isFast)
            {
                ++fastStreak_;
                slowStreak_ = 0;
                if (fastStreak_ >= 4) { r.speedFastHit = true; fastStreak_ = 2; }
            }
            else if (isSlow)
            {
                ++slowStreak_;
                fastStreak_ = 0;
                if (slowStreak_ >= 4) { r.speedSlowHit = true; slowStreak_ = 2; }
            }
            else
            {
                if (fastStreak_ > 0) --fastStreak_;
                if (slowStreak_ > 0) --slowStreak_;
            }
            winCallerS_ = winRawS_ = winBootS_ = 0.0;
        }
        r.lastRatio = lastRatio_;
        return r;
    }

    float LastRatio() const noexcept { return lastRatio_; }

private:
    bool   initialized_ = false;
    double prevRawS_    = 0.0;
    double prevBootS_   = 0.0;
    double winCallerS_  = 0.0;
    double winRawS_     = 0.0;
    double winBootS_    = 0.0;
    int    fastStreak_  = 0;
    int    slowStreak_  = 0;
    float  lastRatio_   = 1.0f;
};

// =============================================================================
// Layer 5: Token-Bucket Rate Limiter (blocks JNI & macro script floods)
// =============================================================================
struct RateBucket
{
    double tokens     = 10.0;
    double capacity   = 10.0;
    double refillPerS = 4.0;
    double lastTimeS  = 0.0;
    bool   inited     = false;

    void Configure(double cap, double refill) noexcept
    {
        capacity = cap;
        tokens = cap;
        refillPerS = refill;
        inited = false;
    }

    bool Consume(double nowS, double cost = 1.0) noexcept
    {
        if (!inited) { lastTimeS = nowS; tokens = capacity; inited = true; }
        const double dt = std::max(0.0, std::min(10.0, nowS - lastTimeS));
        lastTimeS = nowS;
        tokens = std::min(capacity, tokens + dt * refillPerS);
        if (tokens + 1e-6 < cost) return false;
        tokens -= cost;
        return true;
    }
};

// =============================================================================
// Layer 6: Authenticated Encrypted Anti-Rollback Save Blob Codec ("DZS1:...")
// =============================================================================
struct SignedSavePayload
{
    uint32_t version           = 1u;
    uint32_t saveSeq           = 1u;   // Strictly monotonic anti-rollback counter
    int32_t  dinar             = 3000;
    int32_t  respectXp         = 0;
    int32_t  currentMissionIdx = 0;    // 0..23
    int32_t  completedMissions = 0;    // 0..24
    int32_t  upgradesPacked    = 0;    // turbo(4) | tmax(4) | outfits(8)
    uint32_t pickupsMask       = 0u;
    uint64_t ledgerTipLo64     = 0ULL; // Binds save directly to verified EconomyLedger
    uint32_t flagsAtSave       = 0u;
};

class SignedSaveCodec
{
public:
    static constexpr const char* kPrefix = "DZS1:";
    static constexpr size_t kPlainSize   = 44; // 11 x 4-byte packed fields

    // Split-key obfuscated derivation (never holds a single contiguous literal key!)
    static Sha256Digest DeriveDeviceKey(std::string_view deviceSalt, uint32_t buildTag = 0x140016D2u) noexcept
    {
        uint8_t kMaterial[32];
        static constexpr uint8_t pA[16] = {
            0x44, 0xA9, 0x16, 0x7E, 0xC3, 0x58, 0x91, 0x0F,
            0xB2, 0x3D, 0x67, 0xE4, 0x2A, 0x8C, 0x51, 0xD7
        };
        static constexpr uint8_t pB[16] = {
            0x9B, 0x24, 0xE7, 0x53, 0x18, 0xAC, 0x6F, 0x30,
            0x75, 0xD1, 0x4E, 0x89, 0xC2, 0x06, 0xFB, 0x43
        };
        for (size_t i = 0; i < 16; ++i)
        {
            kMaterial[i]      = static_cast<uint8_t>(pA[i] ^ ((i * 29u + 0x5Cu) & 0xFFu));
            kMaterial[16 + i] = static_cast<uint8_t>(pB[i] ^ ((buildTag >> ((i & 3u) * 8u)) & 0xFFu));
        }
        Sha256 s;
        s.Update(kMaterial, sizeof(kMaterial));
        s.Update("DZAIR-SHIELD-SAVE-KDF-v14", 25);
        s.Update(deviceSalt);
        auto out = s.Final();
        SecureZero(kMaterial, sizeof(kMaterial));
        return out;
    }

    static bool ValidateRanges(const SignedSavePayload& p) noexcept
    {
        if (p.version != 1u) return false;
        if (p.dinar < 0 || p.dinar > EconomyLedger::kMaxDinarBalance) return false;
        if (p.respectXp < 0 || p.respectXp > EconomyLedger::kMaxRespectBalance) return false;
        if (p.currentMissionIdx < 0 || p.currentMissionIdx > 24) return false;
        if (p.completedMissions < 0 || p.completedMissions > 24) return false;
        const int turbo = p.upgradesPacked & 0xF;
        const int tmax  = (p.upgradesPacked >> 4) & 0xF;
        if (turbo < 0 || turbo > 3 || tmax < 0 || tmax > 3) return false;
        return true;
    }

    static std::string Encode(const SignedSavePayload& p, std::string_view deviceSalt,
                              const uint8_t nonce[12], uint32_t buildTag = 0x140016D2u)
    {
        uint8_t plain[kPlainSize]{};
        StoreLE32(plain + 0,  p.version);
        StoreLE32(plain + 4,  p.saveSeq);
        StoreLE32(plain + 8,  static_cast<uint32_t>(p.dinar));
        StoreLE32(plain + 12, static_cast<uint32_t>(p.respectXp));
        StoreLE32(plain + 16, static_cast<uint32_t>(p.currentMissionIdx));
        StoreLE32(plain + 20, static_cast<uint32_t>(p.completedMissions));
        StoreLE32(plain + 24, static_cast<uint32_t>(p.upgradesPacked));
        StoreLE32(plain + 28, p.pickupsMask);
        StoreLE32(plain + 32, static_cast<uint32_t>(p.ledgerTipLo64 & 0xFFFFFFFFULL));
        StoreLE32(plain + 36, static_cast<uint32_t>((p.ledgerTipLo64 >> 32) & 0xFFFFFFFFULL));
        StoreLE32(plain + 40, p.flagsAtSave);

        auto key = DeriveDeviceKey(deviceSalt, buildTag);
        auto blob = EncryptThenMac(key, nonce, plain, kPlainSize, "ALGER-HOMTI-SAVE-V1");
        SecureZero(key.data(), key.size());
        SecureZero(plain, sizeof(plain));
        return std::string(kPrefix) + ToBase64Url(blob.data(), blob.size());
    }

    static bool Decode(std::string_view token, std::string_view deviceSalt,
                       SignedSavePayload& out, uint32_t buildTag = 0x140016D2u)
    {
        if (token.size() <= 5 || token.substr(0, 5) != kPrefix) return false;
        std::vector<uint8_t> blob;
        if (!FromBase64Url(token.substr(5), blob)) return false;

        auto key = DeriveDeviceKey(deviceSalt, buildTag);
        std::vector<uint8_t> plain;
        const bool ok = VerifyAndDecrypt(key, blob.data(), blob.size(), plain, "ALGER-HOMTI-SAVE-V1");
        SecureZero(key.data(), key.size());
        if (!ok || plain.size() != kPlainSize) return false;

        out.version           = LoadLE32(plain.data() + 0);
        out.saveSeq           = LoadLE32(plain.data() + 4);
        out.dinar             = static_cast<int32_t>(LoadLE32(plain.data() + 8));
        out.respectXp         = static_cast<int32_t>(LoadLE32(plain.data() + 12));
        out.currentMissionIdx = static_cast<int32_t>(LoadLE32(plain.data() + 16));
        out.completedMissions = static_cast<int32_t>(LoadLE32(plain.data() + 20));
        out.upgradesPacked    = static_cast<int32_t>(LoadLE32(plain.data() + 24));
        out.pickupsMask       = LoadLE32(plain.data() + 28);
        out.ledgerTipLo64     = static_cast<uint64_t>(LoadLE32(plain.data() + 32)) |
                                (static_cast<uint64_t>(LoadLE32(plain.data() + 36)) << 32);
        out.flagsAtSave       = LoadLE32(plain.data() + 40);
        SecureZero(plain.data(), plain.size());
        return ValidateRanges(out);
    }
};

// =============================================================================
// Layer 7: GLB Binary Header & Uploaded Mesh Geometry Bounds Sanitizer
// Blocks crafted/modded .glb injection and NaN/Inf/DoS vertex explosions
// =============================================================================
struct GlbSanitizer
{
    static constexpr int32_t kMaxVerts   = 120'000;
    static constexpr int32_t kMaxIndices = 360'000;
    static constexpr int32_t kMaxTexDim  = 4096;
    static constexpr float   kMaxCoord   = 100'000.0f;

    static bool ValidateGlbHeader(const uint8_t* bytes, size_t len) noexcept
    {
        if (!bytes || len < 20) return false;
        const uint32_t magic   = LoadLE32(bytes + 0);
        const uint32_t version = LoadLE32(bytes + 4);
        const uint32_t total   = LoadLE32(bytes + 8);
        const uint32_t c0Len   = LoadLE32(bytes + 12);
        const uint32_t c0Type  = LoadLE32(bytes + 16);
        if (magic != 0x46546C67u) return false; // "glTF"
        if (version != 2u) return false;
        if (total < 20u || static_cast<size_t>(total) > len) return false;
        if (c0Type != 0x4E4F534Au) return false; // "JSON"
        if (20u + static_cast<uint64_t>(c0Len) > total) return false;
        return true;
    }

    static bool ValidateUploadedMesh(int slot, int maxSlots,
                                     const float* pnuVerts, int vertCount,
                                     const uint32_t* indices, int indexCount,
                                     int texW, int texH) noexcept
    {
        if (slot < 0 || slot >= maxSlots) return false;
        if (!pnuVerts || !indices) return false;
        if (vertCount <= 0 || vertCount > kMaxVerts) return false;
        if (indexCount <= 0 || indexCount > kMaxIndices || (indexCount % 3) != 0) return false;
        if (texW < 0 || texH < 0 || texW > kMaxTexDim || texH > kMaxTexDim) return false;

        // Spot-check indices bounds strictly across entire index buffer
        const uint32_t vLim = static_cast<uint32_t>(vertCount);
        for (int i = 0; i < indexCount; ++i)
            if (indices[i] >= vLim) return false;

        // Strided + boundary check for NaN/Inf or extreme injected coordinates (8 floats/vert: p3 n3 u2)
        const int step = std::max(1, vertCount / 128);
        for (int v = 0; v < vertCount; v += step)
        {
            const float* p = pnuVerts + static_cast<size_t>(v) * 8u;
            if (!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2])) return false;
            if (std::abs(p[0]) > kMaxCoord || std::abs(p[1]) > kMaxCoord || std::abs(p[2]) > kMaxCoord) return false;
        }
        return true;
    }
};

// =============================================================================
// Asset Integrity Manifest HMAC Verifier (split-key matching CI generator!)
// =============================================================================
inline Sha256Digest DeriveAssetManifestKey() noexcept
{
    static constexpr uint8_t sA[16] = {
        0x71, 0xC4, 0x38, 0xE2, 0x19, 0x5B, 0xA6, 0x0D,
        0x8E, 0x42, 0xF5, 0x67, 0x2C, 0xB3, 0x90, 0x4A
    };
    static constexpr uint8_t sB[16] = {
        0x55, 0x1A, 0x9F, 0x3C, 0xD0, 0x84, 0x6E, 0x27,
        0xB8, 0x03, 0x49, 0xE1, 0x7D, 0xC6, 0x12, 0xAB
    };
    uint8_t buf[32];
    for (size_t i = 0; i < 16; ++i)
    {
        buf[i]      = static_cast<uint8_t>(sA[i] ^ 0x3Du);
        buf[16 + i] = static_cast<uint8_t>(sB[i] ^ 0xA5u);
    }
    auto d = Sha256::Hash(buf, sizeof(buf));
    SecureZero(buf, sizeof(buf));
    return d;
}

inline bool VerifyManifestHmacHex(std::string_view canonicalRootPayload, std::string_view macHex) noexcept
{
    std::vector<uint8_t> provided;
    if (!FromHex(macHex, provided) || provided.size() != 32) return false;
    auto key = DeriveAssetManifestKey();
    auto expected = HmacSha256(key, canonicalRootPayload);
    const bool ok = SecureEquals(expected.data(), provided.data(), 32);
    SecureZero(key.data(), key.size());
    SecureZero(expected.data(), expected.size());
    return ok;
}

// =============================================================================
// Layer 8: DZAIR-SHIELD Master Orchestrator (`ShieldEngine`)
// =============================================================================
class ShieldEngine
{
public:
    static constexpr size_t  kMaxAuditEvents      = 48;
    static constexpr float   kWorldMinX           = -530.0f;
    static constexpr float   kWorldMaxX           =  530.0f;
    static constexpr float   kWorldMinZ           = -365.0f;
    static constexpr float   kWorldMaxZ           =  525.0f;
    static constexpr float   kWorldMinY           =  -30.0f;
    static constexpr float   kWorldMaxY           =  280.0f;
    static constexpr double  kMinPistolShotSec    =  0.105; // Physically realistic semi-auto cap
    static constexpr double  kMinKrondariSlashSec =  0.180;
    static constexpr int32_t kLegacyMigrationCap  = 150'000; // Prevents tampering old v13 prefs pre-upgrade

    void Initialize(uint64_t entropySeed, int32_t startDinar = 3000, float startHp = 100.0f,
                    int32_t startMag = 15, int32_t startReserve = 75, int32_t startRespect = 0)
    {
        rng_ = SplitMix64(entropySeed ^ 0xD2A16F0474E55014ULL);
        sessionId_ = rng_.Next();
        vaultSalt_ = rng_.Next() | 1ULL;

        dinarVault_.Init(startDinar, rng_.Next());
        respectVault_.Init(startRespect, rng_.Next());
        healthVault_.Init(startHp, rng_.Next());
        ammoMagVault_.Init(startMag, rng_.Next());
        ammoResVault_.Init(startReserve, rng_.Next());
        wantedVault_.Init(0, rng_.Next());
        missionIdxVault_.Init(0, rng_.Next());
        completedVault_.Init(0, rng_.Next());
        upgradesVault_.Init(0, rng_.Next());

        honeypots_.Sync(startDinar, startHp, startMag, startRespect, vaultSalt_);
        ledger_.Reset(sessionId_, startDinar, startRespect);

        flags_ = FLAG_NONE;
        threatScore_ = 0;
        tick_ = 0;
        rekeyCount_ = 0;
        saveSeq_ = 0;
        saveBootstrapDone_ = false;
        hasLastPos_ = false;
        teleportGraceTicks_ = 12;
        lastPistolShotS_ = -10.0;
        lastSlashS_ = -10.0;
        expectedHealthDrop_ = 0.0f;
        freezeStrikes_ = 0;
        speedStrikes_ = 0;
        rapidFireStrikes_ = 0;
        activeChallenge_ = rng_.Next();
        challengeEpoch_ = 1u;
        lastHeartbeatS_ = 0.0;
        heartbeatEnabled_ = false;
        heartbeatMissed_ = 0;
        javaVerifiedCount_ = 0;
        assetCheckState_ = 0; // 0=pending, 1=ok, 2=failed
        auditLog_.clear();

        // Configure per-channel JNI token buckets
        bucketAction_.Configure(14.0, 6.0);    // normal user triggers <= 4/sec
        bucketShop_.Configure(6.0, 1.8);       // purchases
        bucketTeleport_.Configure(4.0, 0.8);   // fast-travel
        bucketClearWanted_.Configure(2.0, 0.2);// max once per 5s
        bucketSetting_.Configure(40.0, 18.0);  // sliders/settings
    }

    // ---- Threat recording (idempotent bit flags + capped score stacking) ----
    void RaiseThreat(uint32_t flag, int32_t weight, const char* code, const char* detail = "")
    {
        const bool isNew = (flags_ & flag) == 0u;
        flags_ |= flag;
        // First hit adds full weight; repeated same flag adds reduced weight to prevent overflow while still escalating
        const int32_t add = isNew ? weight : std::max(1, weight / 3);
        threatScore_ = std::min(150, threatScore_ + add);

        AuditEvent ev{};
        ev.tick = tick_;
        ev.flag = flag;
        ev.weight = add;
        if (code)   std::snprintf(ev.code, sizeof(ev.code), "%s", code);
        if (detail) std::snprintf(ev.detail, sizeof(ev.detail), "%s", detail);
        if (auditLog_.size() >= kMaxAuditEvents) auditLog_.pop_front();
        auditLog_.push_back(ev);
    }

    IntegrityLevel GetLevel() const noexcept
    {
        if (threatScore_ >= 75) return IntegrityLevel::Lockdown;
        if (threatScore_ >= 45) return IntegrityLevel::Quarantine;
        if (threatScore_ >= 20) return IntegrityLevel::Watch;
        return IntegrityLevel::Trusted;
    }

    bool IsSaveAllowed() const noexcept { return GetLevel() < IntegrityLevel::Quarantine; }
    bool IsLockedDown()  const noexcept { return GetLevel() == IntegrityLevel::Lockdown; }
    bool IsQuarantined() const noexcept { return GetLevel() >= IntegrityLevel::Quarantine; }

    uint32_t Flags()       const noexcept { return flags_; }
    int32_t  ThreatScore() const noexcept { return threatScore_; }
    uint32_t Tick()        const noexcept { return tick_; }
    uint32_t RekeyCount()  const noexcept { return rekeyCount_; }
    uint32_t LedgerCount() const noexcept { return ledger_.Count(); }
    uint64_t SessionId()   const noexcept { return sessionId_; }
    uint32_t SaveSeq()     const noexcept { return saveSeq_; }
    int      AssetCheckState() const noexcept { return assetCheckState_; }
    uint32_t JavaVerifiedCount() const noexcept { return javaVerifiedCount_; }
    float    ClockRatio() const noexcept { return clockGuard_.LastRatio(); }
    const std::deque<AuditEvent>& AuditLog() const noexcept { return auditLog_; }

    // ---- Authorized Economy & Player State Mutations ----
    bool AuthorizeDinarDelta(int32_t& rawDinar, int32_t delta, EconomyReason reason)
    {
        if (IsQuarantined() && delta > 0 && reason != EconomyReason::SignedSaveLoad)
            return false; // Lock reward gains during quarantine!

        int32_t vaulted = 0;
        if (!dinarVault_.ReadVerified(vaulted))
        {
            RaiseThreat(FLAG_RAM_VAULT_TAMPER, 35, "VAULT_DZD", "Dinar share/MAC corrupted");
            return false;
        }
        if (rawDinar != vaulted)
        {
            RaiseThreat(FLAG_RAW_FIELD_DESYNC, 30, "DESYNC_DZD", "External RAM edit on dinar");
            rawDinar = vaulted; // Snap back BEFORE applying legitimate delta!
        }
        int32_t nextBal = vaulted;
        if (!ledger_.RecordDinar(tick_, reason, vaulted, delta, nextBal))
        {
            RaiseThreat(FLAG_ECONOMY_ANOMALY, 28, "ECON_DZD", "Out-of-range dinar delta");
            rawDinar = vaulted;
            return false;
        }
        rawDinar = nextBal;
        dinarVault_.Write(nextBal);
        SyncHoneypots();
        return true;
    }

    bool AuthorizeRespectDelta(int32_t& rawRespect, int32_t delta, EconomyReason reason = EconomyReason::RespectGain)
    {
        if (IsQuarantined() && delta > 0 && reason != EconomyReason::SignedSaveLoad)
            return false;
        int32_t vaulted = 0;
        if (!respectVault_.ReadVerified(vaulted))
        {
            RaiseThreat(FLAG_RAM_VAULT_TAMPER, 30, "VAULT_XP", "Respect share/MAC corrupted");
            return false;
        }
        if (rawRespect != vaulted)
        {
            RaiseThreat(FLAG_RAW_FIELD_DESYNC, 24, "DESYNC_XP", "External RAM edit on respect");
            rawRespect = vaulted;
        }
        int32_t nextXp = vaulted;
        if (!ledger_.RecordRespect(tick_, reason, vaulted, delta, nextXp))
        {
            RaiseThreat(FLAG_ECONOMY_ANOMALY, 22, "ECON_XP", "Out-of-range respect delta");
            rawRespect = vaulted;
            return false;
        }
        rawRespect = nextXp;
        respectVault_.Write(nextXp);
        SyncHoneypots();
        return true;
    }

    void SetAuthorizedHealth(float& rawHp, float newHp, bool isDamage = false)
    {
        float vaulted = 100.0f;
        if (!healthVault_.ReadVerified(vaulted))
        {
            RaiseThreat(FLAG_RAM_VAULT_TAMPER, 32, "VAULT_HP", "Health share/MAC corrupted");
            vaulted = 100.0f;
        }
        else if (std::abs(rawHp - vaulted) > 0.75f || !std::isfinite(rawHp))
        {
            RaiseThreat(FLAG_RAW_FIELD_DESYNC, 28, "DESYNC_HP", "External RAM edit on health");
            // Check memory-freeze godmode if previous authorized call dropped health!
            if (expectedHealthDrop_ > 0.5f && rawHp > vaulted + 0.5f)
            {
                if (++freezeStrikes_ >= 2)
                    RaiseThreat(FLAG_MEMORY_FREEZE, 35, "FREEZE_HP", "Health memory freeze detected");
            }
            rawHp = vaulted;
        }
        const float clamped = std::isfinite(newHp) ? std::clamp(newHp, 0.0f, 100.0f) : vaulted;
        expectedHealthDrop_ = (isDamage && clamped < vaulted) ? (vaulted - clamped) : 0.0f;
        rawHp = clamped;
        healthVault_.Write(clamped);
        SyncHoneypots();
    }

    void SetAuthorizedAmmo(int32_t mag, int32_t reserve)
    {
        ammoMagVault_.Write(std::clamp(mag, 0, 15));
        ammoResVault_.Write(std::clamp(reserve, 0, 240));
        SyncHoneypots();
    }

    void SetAuthorizedWanted(int32_t stars)
    {
        wantedVault_.Write(std::clamp(stars, 0, 5));
    }

    void SetAuthorizedMissionState(int32_t curIdx, int32_t completed, int32_t upgradesPacked)
    {
        missionIdxVault_.Write(std::clamp(curIdx, 0, 24));
        completedVault_.Write(std::clamp(completed, 0, 24));
        upgradesVault_.Write(upgradesPacked);
    }

    // ---- Per-Tick Continuous RAM Vault & Honeypot Audit (auto-rolls back any GameGuardian edit!) ----
    void AuditAndHealState(int32_t& rawDinar, int32_t& rawRespect, float& rawHp,
                           int32_t& rawMag, int32_t& rawReserve, int32_t& rawWanted)
    {
        ++tick_;

        // 1. Check Honeypot decoys FIRST (catches blind GameGuardian batch-edits!)
        if (!honeypots_.Verify(vaultSalt_))
        {
            RaiseThreat(FLAG_HONEYPOT_TRIPPED, 48, "HONEYPOT", "Decoy RAM trap overwritten");
            SyncHoneypots();
        }

        // 2. Verify & heal Dinar
        int32_t vD = 0;
        if (!dinarVault_.ReadVerified(vD))
            RaiseThreat(FLAG_RAM_VAULT_TAMPER, 40, "VAULT_DZD", "Dinar vault MAC failed");
        else if (rawDinar != vD)
        {
            RaiseThreat(FLAG_RAW_FIELD_DESYNC, 32, "DESYNC_DZD", "Dinar edited in RAM - rolled back");
            rawDinar = vD;
        }

        // 3. Verify & heal Respect XP
        int32_t vR = 0;
        if (!respectVault_.ReadVerified(vR))
            RaiseThreat(FLAG_RAM_VAULT_TAMPER, 30, "VAULT_XP", "Respect vault MAC failed");
        else if (rawRespect != vR)
        {
            RaiseThreat(FLAG_RAW_FIELD_DESYNC, 26, "DESYNC_XP", "Respect edited in RAM - rolled back");
            rawRespect = vR;
        }

        // 4. Verify & heal Health (+ freeze detection!)
        float vHp = 100.0f;
        if (!healthVault_.ReadVerified(vHp))
            RaiseThreat(FLAG_RAM_VAULT_TAMPER, 35, "VAULT_HP", "Health vault MAC failed");
        else if (!std::isfinite(rawHp) || std::abs(rawHp - vHp) > 0.75f)
        {
            if (expectedHealthDrop_ > 0.5f && rawHp > vHp + 0.5f && ++freezeStrikes_ >= 2)
                RaiseThreat(FLAG_MEMORY_FREEZE, 36, "FREEZE_HP", "Godmode RAM freeze detected");
            else
                RaiseThreat(FLAG_RAW_FIELD_DESYNC, 28, "DESYNC_HP", "Health edited in RAM - rolled back");
            rawHp = vHp;
        }
        expectedHealthDrop_ = 0.0f;

        // 5. Verify & heal Ammo (detects infinite ammo freeze / poke! Allows valid reload transfer mag+res == const)
        int32_t vMag = 15, vRes = 75;
        if (ammoMagVault_.ReadVerified(vMag) && ammoResVault_.ReadVerified(vRes))
        {
            const int32_t vTotal = vMag + vRes;
            const int32_t rTotal = rawMag + rawReserve;
            if (rTotal > vTotal || rawMag < 0 || rawMag > 15 || rawReserve < 0 || rawReserve > 240)
            {
                RaiseThreat(FLAG_INFINITE_AMMO_HACK, 28, "AMMO_EDIT", "Ammo inflated in RAM - rolled back");
                rawMag = vMag;
                rawReserve = vRes;
            }
            else if (rawMag != vMag || rawReserve != vRes)
            {
                // Legitimate consumption or reload transfer (total rounds unchanged or decreased!)
                ammoMagVault_.Write(rawMag);
                ammoResVault_.Write(rawReserve);
            }
        }
        else
        {
            RaiseThreat(FLAG_RAM_VAULT_TAMPER, 30, "VAULT_AMMO", "Ammo vault MAC failed");
        }

        // 6. Verify & heal Wanted Stars (detects external zeroing)
        int32_t vW = 0;
        if (wantedVault_.ReadVerified(vW))
        {
            if (rawWanted != vW)
            {
                RaiseThreat(FLAG_RAW_FIELD_DESYNC, 18, "DESYNC_WNT", "Wanted edited in RAM - rolled back");
                rawWanted = vW;
            }
        }

        // 7. Periodic key rotation every 90 ticks (~1.5s) — defeats GameGuardian fuzzy scans!
        if ((tick_ % 90u) == 0u)
        {
            dinarVault_.ReKey();
            respectVault_.ReKey();
            healthVault_.ReKey();
            ammoMagVault_.ReKey();
            ammoResVault_.ReKey();
            wantedVault_.ReKey();
            missionIdxVault_.ReKey();
            completedVault_.ReKey();
            upgradesVault_.ReKey();
            ++rekeyCount_;
        }
        SyncHoneypots();
    }

    // ---- Clock Guard wrapper ----
    float ValidateFrameDt(float callerDtSec, double monoRawS, double bootS, bool paused)
    {
        auto res = clockGuard_.Step(callerDtSec, monoRawS, bootS, paused);
        if (res.speedFastHit)
            RaiseThreat(FLAG_SPEEDHACK_FAST, 34, "SPEED_FAST", "Sustained clock speedhack >1.38x");
        if (res.speedSlowHit)
            RaiseThreat(FLAG_SPEEDHACK_SLOW, 22, "SPEED_SLOW", "Sustained clock slow-mo <0.58x");
        return res.safeDtSec;
    }

    // ---- Physics / Anti-Teleport / Anti-OOB / Anti-Speed ----
    void GrantTeleportToken(int graceTicks = 10) noexcept
    {
        teleportGraceTicks_ = std::max(teleportGraceTicks_, graceTicks);
    }

    // Returns false and writes last safe pos into pos if unauthorized teleport/OOB occurred!
    bool ValidatePositionAndSpeed(Core::Vec3& pos, float speedMs, float dtSec, int vehicleMode)
    {
        // Reject NaN/Inf immediately
        if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z))
        {
            RaiseThreat(FLAG_OUT_OF_BOUNDS, 32, "POS_NAN", "NaN/Inf player position");
            pos = hasLastPos_ ? lastSafePos_ : Core::Vec3{0.0f, 42.5f, 46.5f};
            return false;
        }
        // Reject extreme out-of-world coordinates
        if (pos.x < kWorldMinX || pos.x > kWorldMaxX ||
            pos.z < kWorldMinZ || pos.z > kWorldMaxZ ||
            pos.y < kWorldMinY || pos.y > kWorldMaxY)
        {
            RaiseThreat(FLAG_OUT_OF_BOUNDS, 24, "POS_OOB", "Player outside Algiers map bounds");
            pos = hasLastPos_ ? lastSafePos_ : Core::Vec3{0.0f, 42.5f, 46.5f};
            return false;
        }

        if (!hasLastPos_ || teleportGraceTicks_ > 0)
        {
            lastSafePos_ = pos;
            hasLastPos_ = true;
            if (teleportGraceTicks_ > 0) --teleportGraceTicks_;
            return true;
        }

        // Generous physical class caps (zero false positives on bumps, ramps, nitro, downhill!)
        // vehicleMode: 0=foot, 1=TMAX/moto, 2=car/hypercar
        const float maxSpeedMs = (vehicleMode == 0) ? 18.0f : (vehicleMode == 1 ? 96.0f : 118.0f);
        const float safeDt = std::max(dtSec, 0.008f);
        const float dx = pos.x - lastSafePos_.x;
        const float dz = pos.z - lastSafePos_.z;
        const float distXZ = std::sqrt(dx * dx + dz * dz);
        const float maxStepXZ = maxSpeedMs * safeDt * 2.2f + 5.5f; // +5.5m slope/collision nudge margin

        if (distXZ > maxStepXZ)
        {
            RaiseThreat(FLAG_TELEPORT_HACK, 30, "TELEPORT", "Unauthorized coordinate jump blocked");
            pos = lastSafePos_;
            return false;
        }

        // Upward fly hack check (downward fall has generous margin)
        const float dy = pos.y - lastSafePos_.y;
        const float maxStepUp = (vehicleMode == 0 ? 18.0f : 28.0f) * safeDt + 4.5f;
        if (dy > maxStepUp)
        {
            RaiseThreat(FLAG_TELEPORT_HACK, 26, "FLY_HACK", "Unauthorized upward teleport blocked");
            pos = lastSafePos_;
            return false;
        }

        // Sustained impossible speedometer check
        if (std::isfinite(speedMs) && speedMs > maxSpeedMs * 1.15f)
        {
            if (++speedStrikes_ >= 18) // ~0.3s sustained over limit
            {
                RaiseThreat(FLAG_VEHICLE_SPEED_HACK, 26, "SPD_CAP", "Sustained impossible velocity");
                speedStrikes_ = 6;
            }
        }
        else if (speedStrikes_ > 0)
        {
            --speedStrikes_;
        }

        lastSafePos_ = pos;
        return true;
    }

    // ---- Combat Anti-Rapid-Fire ----
    bool ValidatePistolShot(double nowS, double minSec = -1.0)
    {
        const double minS = (minSec > 0.0) ? minSec : kMinPistolShotSec; // v15.13.0: UZI passes its own physical cadence
        if (nowS - lastPistolShotS_ < minS)
        {
            if (++rapidFireStrikes_ >= 3)
                RaiseThreat(FLAG_RAPID_FIRE_HACK, 24, "RAPID_9MM", "Sub-physical pistol fire rate");
            return false;
        }
        lastPistolShotS_ = nowS;
        if (rapidFireStrikes_ > 0) --rapidFireStrikes_;
        return true;
    }

    bool ValidateKrondariSlash(double nowS)
    {
        if (nowS - lastSlashS_ < kMinKrondariSlashSec)
        {
            if (++rapidFireStrikes_ >= 3)
                RaiseThreat(FLAG_RAPID_FIRE_HACK, 20, "RAPID_KNIFE", "Sub-physical melee slash rate");
            return false;
        }
        lastSlashS_ = nowS;
        if (rapidFireStrikes_ > 0) --rapidFireStrikes_;
        return true;
    }

    // ---- JNI Command Firewall ----
    bool AllowAction(double nowS)
    {
        if (!bucketAction_.Consume(nowS))
        {
            RaiseThreat(FLAG_RATE_LIMIT_FLOOD, 8, "FLOOD_ACT", "JNI action burst rate-limited");
            return false;
        }
        return true;
    }

    bool AllowShop(double nowS)
    {
        if (!bucketShop_.Consume(nowS))
        {
            RaiseThreat(FLAG_RATE_LIMIT_FLOOD, 10, "FLOOD_SHOP", "Shop purchase burst rate-limited");
            return false;
        }
        return true;
    }

    bool AllowTeleport(double nowS)
    {
        if (!bucketTeleport_.Consume(nowS))
        {
            RaiseThreat(FLAG_RATE_LIMIT_FLOOD, 8, "FLOOD_TP", "Teleport burst rate-limited");
            return false;
        }
        return true;
    }

    bool AllowClearWanted(double nowS)
    {
        if (!bucketClearWanted_.Consume(nowS))
        {
            RaiseThreat(FLAG_RATE_LIMIT_FLOOD, 10, "FLOOD_WNT", "Clear-wanted burst rate-limited");
            return false;
        }
        return true;
    }

    bool AllowSetting(double nowS) { return bucketSetting_.Consume(nowS); }

    void RejectLegacySaveCall(const char* name)
    {
        RaiseThreat(FLAG_FORGED_JNI_CALL, 28, "LEGACY_JNI", name);
    }

    // ---- Signed Save Load / Export (one-time bootstrap per session + anti-rollback!) ----
    bool LoadSignedSave(std::string_view token, std::string_view deviceSalt, uint32_t knownMinSeq,
                        SignedSavePayload& outPayload)
    {
        if (saveBootstrapDone_)
        {
            RaiseThreat(FLAG_FORGED_JNI_CALL, 30, "SAVE_REPLAY", "Duplicate mid-game save injection");
            return false;
        }
        SignedSavePayload p{};
        if (!SignedSaveCodec::Decode(token, deviceSalt, p))
        {
            RaiseThreat(FLAG_SAVE_TAMPER, 46, "SAVE_HMAC", "Forged or modified save token");
            return false;
        }
        if (p.saveSeq < knownMinSeq)
        {
            RaiseThreat(FLAG_SAVE_ROLLBACK, 32, "SAVE_ROLLBK", "Older save sequence replayed");
            return false;
        }
        saveBootstrapDone_ = true;
        saveSeq_ = p.saveSeq;
        dinarVault_.Write(p.dinar);
        respectVault_.Write(p.respectXp);
        missionIdxVault_.Write(p.currentMissionIdx);
        completedVault_.Write(p.completedMissions);
        upgradesVault_.Write(p.upgradesPacked);
        int32_t tmp = 0;
        ledger_.Reset(sessionId_, p.dinar, p.respectXp);
        (void)tmp;
        SyncHoneypots();
        outPayload = p;
        return true;
    }

    // One-time safe migration from legacy plaintext v13.0.0 SharedPreferences (strict sanity cap!)
    bool MigrateLegacySaveOnce(int32_t dinar, int32_t respect, int32_t missionId,
                               int32_t completed, int32_t upgrades, SignedSavePayload& outClamped)
    {
        if (saveBootstrapDone_)
        {
            RaiseThreat(FLAG_FORGED_JNI_CALL, 28, "MIG_REPLAY", "Duplicate legacy save attempt");
            return false;
        }
        saveBootstrapDone_ = true;
        saveSeq_ = 1u;
        outClamped = {};
        outClamped.version           = 1u;
        outClamped.saveSeq           = 1u;
        outClamped.dinar             = std::clamp(dinar, 0, kLegacyMigrationCap);
        outClamped.respectXp         = std::clamp(respect, 0, 25'000);
        outClamped.currentMissionIdx = std::clamp(missionId, 0, 23);
        outClamped.completedMissions = std::clamp(completed, 0, 24);
        const int t = std::clamp(upgrades & 0xF, 0, 3);
        const int m = std::clamp((upgrades >> 4) & 0xF, 0, 3);
        const int o = std::clamp((upgrades >> 8) & 0x3F, 1, 63);
        outClamped.upgradesPacked    = t | (m << 4) | (o << 8);
        if (dinar > kLegacyMigrationCap || dinar < 0 || respect > 25'000 || respect < 0)
            RaiseThreat(FLAG_SAVE_TAMPER, 20, "MIG_CLAMP", "Legacy v13 save out-of-range clamped");

        dinarVault_.Write(outClamped.dinar);
        respectVault_.Write(outClamped.respectXp);
        missionIdxVault_.Write(outClamped.currentMissionIdx);
        completedVault_.Write(outClamped.completedMissions);
        upgradesVault_.Write(outClamped.upgradesPacked);
        ledger_.Reset(sessionId_, outClamped.dinar, outClamped.respectXp);
        SyncHoneypots();
        return true;
    }

    void MarkSaveBootstrapClosed() noexcept { saveBootstrapDone_ = true; }

    std::string ExportSignedSave(std::string_view deviceSalt, uint32_t pickupsMask, uint64_t timeEntropy)
    {
        if (!IsSaveAllowed()) return {};
        SignedSavePayload p{};
        p.version = 1u;
        p.saveSeq = ++saveSeq_;
        if (!dinarVault_.ReadVerified(p.dinar) ||
            !respectVault_.ReadVerified(p.respectXp) ||
            !missionIdxVault_.ReadVerified(p.currentMissionIdx) ||
            !completedVault_.ReadVerified(p.completedMissions) ||
            !upgradesVault_.ReadVerified(p.upgradesPacked))
        {
            RaiseThreat(FLAG_RAM_VAULT_TAMPER, 40, "SAVE_VAULT", "Vault corrupt during save export");
            return {};
        }
        p.pickupsMask = pickupsMask;
        const auto& tip = ledger_.TipHash();
        p.ledgerTipLo64 = static_cast<uint64_t>(LoadLE32(tip.data())) |
                          (static_cast<uint64_t>(LoadLE32(tip.data() + 4)) << 32);
        p.flagsAtSave = flags_;

        rng_.MixEntropy(timeEntropy ^ p.saveSeq);
        uint8_t nonce[12];
        const uint64_t n0 = rng_.Next();
        const uint64_t n1 = rng_.Next();
        std::memcpy(nonce, &n0, 8);
        std::memcpy(nonce + 8, &n1, 4);
        return SignedSaveCodec::Encode(p, deviceSalt, nonce);
    }

    // ---- Mutual Java <-> C++20 Rolling Challenge-Response & Heartbeat ----
    uint64_t GetCurrentChallenge() const noexcept { return activeChallenge_; }

    static std::string ComputeChallengeMacHex(uint64_t challenge, uint32_t javaFlags,
                                              std::string_view certSha256, std::string_view assetRoot)
    {
        auto key = DeriveAssetManifestKey();
        std::string msg = std::to_string(challenge) + "|" + std::to_string(javaFlags) + "|"
                        + std::string(certSha256) + "|" + std::string(assetRoot);
        auto mac = HmacSha256(key, msg);
        SecureZero(key.data(), key.size());
        return ToHex(mac.data(), 16); // 128-bit truncated HMAC hex (32 chars)
    }

    bool SubmitJavaHeartbeat(double nowS, uint64_t echoedChallenge, uint32_t javaFlags,
                             std::string_view certSha256, std::string_view assetRoot,
                             std::string_view responseMacHex, bool verifyMac)
    {
        heartbeatEnabled_ = true;
        if (echoedChallenge != activeChallenge_)
        {
            RaiseThreat(FLAG_HEARTBEAT_DEAD, 22, "HB_NONCE", "Stale/wrong challenge nonce");
            return false;
        }
        if (verifyMac)
        {
            const std::string exp = ComputeChallengeMacHex(echoedChallenge, javaFlags, certSha256, assetRoot);
            if (responseMacHex.size() != exp.size() ||
                !SecureEquals(reinterpret_cast<const uint8_t*>(responseMacHex.data()),
                              reinterpret_cast<const uint8_t*>(exp.data()), exp.size()))
            {
                RaiseThreat(FLAG_HEARTBEAT_DEAD, 36, "HB_MAC", "Forged Java attestation response");
                return false;
            }
        }

        lastHeartbeatS_ = nowS;
        heartbeatMissed_ = 0;
        ++javaVerifiedCount_;
        certPrefix_ = std::string(certSha256.substr(0, std::min<size_t>(16, certSha256.size())));
        if (!assetRoot.empty())
            assetRootPrefix_ = std::string(assetRoot.substr(0, std::min<size_t>(16, assetRoot.size())));

        // Rotate challenge for next round
        rng_.MixEntropy(static_cast<uint64_t>(nowS * 1e6) ^ javaFlags ^ (++challengeEpoch_));
        activeChallenge_ = rng_.Next();

        // Merge verified Java-detected flags with proper calibrated weights (neutral log codes, zero plaintext sigs)
        if (javaFlags & FLAG_DEBUGGER_ATTACHED) RaiseThreat(FLAG_DEBUGGER_ATTACHED, 50, "J_DBG",   "Runtime debugger connected");
        if (javaFlags & FLAG_APK_SIGNATURE_BAD) RaiseThreat(FLAG_APK_SIGNATURE_BAD, 80, "J_SIG",   "APK signing cert mismatch");
        if (javaFlags & FLAG_HOOK_FRAMEWORK)    RaiseThreat(FLAG_HOOK_FRAMEWORK,    65, "J_HOOK",  "Runtime hook framework");
        if (javaFlags & FLAG_FRIDA_DETECTED)    RaiseThreat(FLAG_FRIDA_DETECTED,    80, "J_AGNT",  "Injection agent detected");
        if (javaFlags & FLAG_DEX_TAMPER)        RaiseThreat(FLAG_DEX_TAMPER,        55, "J_DEX",   "Package/debuggable anomaly");
        if (javaFlags & FLAG_ASSET_TAMPER)      { assetCheckState_ = 2; RaiseThreat(FLAG_ASSET_TAMPER, 52, "J_ASSET", "Asset SHA-256 mismatch"); }
        if (javaFlags & FLAG_SYNTHETIC_INPUT)   RaiseThreat(FLAG_SYNTHETIC_INPUT,   24, "J_MACRO", "Synthetic input burst");
        if (javaFlags & FLAG_OVERLAY_OBSCURED)  RaiseThreat(FLAG_OVERLAY_OBSCURED,  10, "J_OVLY",  "Obscured touch overlay");
        if (javaFlags & FLAG_ROOT_ADVISORY)     RaiseThreat(FLAG_ROOT_ADVISORY,     10, "J_ENV",   "Elevated OS environment");
        if (javaFlags & FLAG_VIRTUAL_SPACE)     RaiseThreat(FLAG_VIRTUAL_SPACE,     35, "J_VSP",   "Virtual/clone container");
        return true;
    }

    void MarkAssetsVerifiedOk(std::string_view rootHex)
    {
        assetCheckState_ = 1;
        assetRootPrefix_ = std::string(rootHex.substr(0, std::min<size_t>(16, rootHex.size())));
    }

    void SetBinaryHashPrefix(std::string_view hex)
    {
        binaryHashPrefix_ = std::string(hex.substr(0, std::min<size_t>(16, hex.size())));
    }

    void CheckHeartbeatWatchdog(double nowS, bool paused)
    {
        if (!heartbeatEnabled_ || paused) return;
        // Legitimate heartbeat posts every ~5s; allow generous 26s window before flagging smali removal!
        if (nowS - lastHeartbeatS_ > 26.0)
        {
            lastHeartbeatS_ = nowS;
            if (++heartbeatMissed_ >= 2)
                RaiseThreat(FLAG_HEARTBEAT_DEAD, 32, "HB_DEAD", "Java security heartbeat silenced");
        }
    }

    // ---- Server-Ready Signed Attestation Report (JSON + HMAC-SHA256) ----
    std::string ExportAttestationReport() const
    {
        int32_t d = 0, r = 0;
        (void)dinarVault_.ReadVerified(d);
        (void)respectVault_.ReadVerified(r);
        const std::string tipHex = ToHex(ledger_.TipHash().data(), 8);

        char core[512];
        std::snprintf(core, sizeof(core),
            "{\"v\":14,\"sid\":\"%016llx\",\"lvl\":%u,\"score\":%d,\"flags\":\"0x%08x\","
            "\"dzd\":%d,\"xp\":%d,\"tx\":%u,\"rk\":%u,\"clk\":%.3f,"
            "\"asset\":%d,\"hb\":%u,\"tip\":\"%s\",\"bin\":\"%s\",\"cert\":\"%s\",\"aroot\":\"%s\"}",
            static_cast<unsigned long long>(sessionId_),
            static_cast<unsigned>(GetLevel()),
            threatScore_, flags_, d, r, ledger_.Count(), rekeyCount_,
            static_cast<double>(clockGuard_.LastRatio()),
            assetCheckState_, javaVerifiedCount_,
            tipHex.c_str(), binaryHashPrefix_.c_str(),
            certPrefix_.c_str(), assetRootPrefix_.c_str());

        auto k = DeriveAssetManifestKey();
        auto sig = HmacSha256(k, core);
        SecureZero(k.data(), k.size());
        return std::string("{\"report\":") + core + ",\"hmac\":\"" + ToHex(sig.data(), 16) + "\"}";
    }

    // Human-readable bilingual Arabic/English status summary for Settings Security Center
    std::string FormatAuditSummary() const
    {
        std::ostringstream os;
        static constexpr const char* kLvlAr[4] = {
            "🟢 موثّق وآمن (TRUSTED)",
            "🟡 مراقبة وقائية (WATCH)",
            "🟠 وضع الحجر — الحفظ موقوف (QUARANTINE)",
            "🔴 قفل أمني — تلاعب مؤكّد (LOCKDOWN)"
        };
        os << "DZAIR-SHIELD v14.0 · " << kLvlAr[static_cast<int>(GetLevel())] << "\n";
        char line[160];
        std::snprintf(line, sizeof(line),
            "Score: %d/100  |  Flags: 0x%08X  |  Clock: %.2fx\n"
            "Vault Re-Keys: %u  |  Ledger Tx: %u  |  Heartbeats: %u\n"
            "ELF .text: %s..  |  Assets: %s (%s..)",
            threatScore_, flags_, static_cast<double>(clockGuard_.LastRatio()),
            rekeyCount_, ledger_.Count(), javaVerifiedCount_,
            binaryHashPrefix_.empty() ? "init" : binaryHashPrefix_.c_str(),
            assetCheckState_ == 1 ? "OK ✓" : (assetCheckState_ == 2 ? "FAIL ✗" : "SCAN.."),
            assetRootPrefix_.empty() ? "pending" : assetRootPrefix_.c_str());
        os << line;
        if (!auditLog_.empty())
        {
            os << "\n--- آخر التنبيهات (" << auditLog_.size() << ") ---";
            const size_t start = auditLog_.size() > 6 ? auditLog_.size() - 6 : 0;
            for (size_t i = start; i < auditLog_.size(); ++i)
            {
                const auto& e = auditLog_[i];
                os << "\n[t=" << e.tick << "] " << e.code << " (+" << e.weight << "): " << e.detail;
            }
        }
        return os.str();
    }

    // Direct reference accessors for unit tests
    HoneypotBank& MutableHoneypotsForTest() noexcept { return honeypots_; }
    SecureValue<int32_t>& MutableDinarVaultForTest() noexcept { return dinarVault_; }

private:
    void SyncHoneypots() noexcept
    {
        int32_t d = 0, r = 0, m = 15;
        float hp = 100.0f;
        (void)dinarVault_.ReadVerified(d);
        (void)respectVault_.ReadVerified(r);
        (void)healthVault_.ReadVerified(hp);
        (void)ammoMagVault_.ReadVerified(m);
        honeypots_.Sync(d, hp, m, r, vaultSalt_);
    }

    SplitMix64           rng_{};
    uint64_t             sessionId_ = 0;
    uint64_t             vaultSalt_ = 1;

    SecureValue<int32_t> dinarVault_{};
    SecureValue<int32_t> respectVault_{};
    SecureValue<float>   healthVault_{};
    SecureValue<int32_t> ammoMagVault_{};
    SecureValue<int32_t> ammoResVault_{};
    SecureValue<int32_t> wantedVault_{};
    SecureValue<int32_t> missionIdxVault_{};
    SecureValue<int32_t> completedVault_{};
    SecureValue<int32_t> upgradesVault_{};
    HoneypotBank         honeypots_{};
    EconomyLedger        ledger_{};
    ClockGuard           clockGuard_{};

    RateBucket           bucketAction_{};
    RateBucket           bucketShop_{};
    RateBucket           bucketTeleport_{};
    RateBucket           bucketClearWanted_{};
    RateBucket           bucketSetting_{};

    uint32_t             flags_              = 0;
    int32_t              threatScore_        = 0;
    uint32_t             tick_               = 0;
    uint32_t             rekeyCount_         = 0;
    uint32_t             saveSeq_            = 0;
    bool                 saveBootstrapDone_  = false;

    Core::Vec3           lastSafePos_{};
    bool                 hasLastPos_         = false;
    int                  teleportGraceTicks_ = 12;
    double               lastPistolShotS_    = -10.0;
    double               lastSlashS_         = -10.0;
    float                expectedHealthDrop_ = 0.0f;
    int                  freezeStrikes_      = 0;
    int                  speedStrikes_       = 0;
    int                  rapidFireStrikes_   = 0;

    uint64_t             activeChallenge_    = 0;
    uint64_t             challengeEpoch_     = 0;
    double               lastHeartbeatS_     = 0.0;
    bool                 heartbeatEnabled_   = false;
    int                  heartbeatMissed_    = 0;
    uint32_t             javaVerifiedCount_  = 0;
    int                  assetCheckState_    = 0;
    std::string          binaryHashPrefix_{};
    std::string          certPrefix_{};
    std::string          assetRootPrefix_{};

    std::deque<AuditEvent> auditLog_{};
};

} // namespace ElBahdja::Shield
