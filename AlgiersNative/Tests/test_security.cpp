#include "AntiCheatCrypto.h"
#include "DzairShield.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace ElBahdja::Shield;
using ElBahdja::Core::Vec3;

static int gPass = 0;
static int gFail = 0;

#define CHECK(expr, msg)                                                      \
    do {                                                                      \
        if (expr) {                                                           \
            ++gPass;                                                          \
        } else {                                                              \
            ++gFail;                                                          \
            std::printf("[FAIL] line %d: %s\n", __LINE__, (msg));             \
        }                                                                     \
    } while (0)

int main()
{
    std::printf("=== DZAIR-SHIELD v14.0.0 Red-Team Security Suite ===\n");

    // 1. SHA-256 known-answer vectors
    {
        auto d0 = Sha256::Hash(nullptr, 0);
        CHECK(ToHex(d0.data(), d0.size()) ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
              "SHA-256 empty vector");
        const uint8_t abc[3] = {'a', 'b', 'c'};
        auto d1 = Sha256::Hash(abc, 3);
        CHECK(ToHex(d1.data(), d1.size()) ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
              "SHA-256 'abc' vector");
    }

    // 2. HMAC-SHA256 RFC 4231 test case #2 ("Jefe")
    {
        const auto* key = reinterpret_cast<const uint8_t*>("Jefe");
        const char* msg = "what do ya want for nothing?";
        auto m = HmacSha256(key, 4, reinterpret_cast<const uint8_t*>(msg), std::strlen(msg));
        CHECK(ToHex(m.data(), m.size()) ==
              "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843",
              "HMAC-SHA256 RFC 4231 vector #2");
    }

    // 3. ChaCha20 EncryptThenMac + tamper rejection + Base64URL
    {
        Sha256Digest key{};
        for (size_t i = 0; i < 32; ++i) key[i] = static_cast<uint8_t>(i * 7 + 3);
        const uint8_t nonce[12]{1,2,3,4,5,6,7,8,9,10,11,12};
        const std::string pt = "ALGER-HOMTI-16-SECRET-PAYLOAD";
        auto blob = EncryptThenMac(key, nonce,
                                   reinterpret_cast<const uint8_t*>(pt.data()), pt.size(),
                                   "ALGER-HOMTI-SAVE-V1");
        CHECK(blob.size() == 12 + pt.size() + 32, "AEAD envelope length");

        std::vector<uint8_t> out;
        CHECK(VerifyAndDecrypt(key, blob.data(), blob.size(), out, "ALGER-HOMTI-SAVE-V1"),
              "AEAD decrypt valid");
        CHECK(std::string(out.begin(), out.end()) == pt, "AEAD plaintext roundtrip");

        auto bad = blob;
        bad[15] ^= 0x01;
        CHECK(!VerifyAndDecrypt(key, bad.data(), bad.size(), out, "ALGER-HOMTI-SAVE-V1"),
              "AEAD rejects 1-bit ciphertext flip");

        auto badTag = blob;
        badTag.back() ^= 0x80;
        CHECK(!VerifyAndDecrypt(key, badTag.data(), badTag.size(), out, "ALGER-HOMTI-SAVE-V1"),
              "AEAD rejects 1-bit HMAC flip");

        CHECK(!VerifyAndDecrypt(key, blob.data(), blob.size(), out, "WRONG-AAD"),
              "AEAD rejects wrong AAD");

        auto b64 = ToBase64Url(blob.data(), blob.size());
        std::vector<uint8_t> dec;
        CHECK(FromBase64Url(b64, dec) && dec == blob, "Base64URL roundtrip");
    }

    // 4. Compile-time string obfuscator DZ_OBF
    {
        auto s = DZ_OBF("dzair_shield_v14");
        CHECK(s == "dzair_shield_v14", "DZ_OBF runtime decode");
    }

    // 5. Encrypted RAM Vault + key rotation + tamper detection
    {
        SecureValue<int32_t> sv;
        sv.Init(3000, 0x123456789ABCDEF0ULL);
        int32_t v = 0;
        CHECK(sv.ReadVerified(v) && v == 3000, "SecureValue initial read");
        sv.Write(12500);
        CHECK(sv.ReKey(), "SecureValue ReKey returns true");
        CHECK(sv.ReadVerified(v) && v == 12500, "SecureValue survives ReKey");
        auto* raw = reinterpret_cast<uint8_t*>(&sv);
        raw[0] ^= 0x42;
        CHECK(!sv.ReadVerified(v), "SecureValue detects raw RAM poke");
    }

    // 6. ShieldEngine RAM audit & rollback (dinar, HP, ammo, legit reload)
    {
        ShieldEngine sh;
        sh.Initialize(0xCAFEBABE12345678ULL, 3000, 100.0f, 15, 75, 0);
        CHECK(sh.GetLevel() == IntegrityLevel::Trusted, "Initial level is Trusted");

        // Legitimate reload transfer (12+75=87 -> 15+72=87) must NEVER raise threat!
        int32_t din = 3000, rsp = 0, mag = 12, res = 75, wnt = 0;
        float hp = 100.0f;
        sh.AuditAndHealState(din, rsp, hp, mag, res, wnt);
        mag = 15; res = 72;
        sh.AuditAndHealState(din, rsp, hp, mag, res, wnt);
        CHECK(sh.ThreatScore() == 0 && mag == 15 && res == 72, "Legit reload transfer allowed");

        // Dinar inflation poke -> rolled back
        din = 999999;
        sh.AuditAndHealState(din, rsp, hp, mag, res, wnt);
        CHECK(din == 3000, "Dinar RAM edit rolled back");
        CHECK((sh.Flags() & FLAG_RAW_FIELD_DESYNC) != 0, "Dinar desync flag raised");

        // Infinite ammo poke -> rolled back
        mag = 15; res = 240;
        sh.AuditAndHealState(din, rsp, hp, mag, res, wnt);
        CHECK(res == 72, "Ammo RAM edit rolled back");
        CHECK((sh.Flags() & FLAG_INFINITE_AMMO_HACK) != 0, "Ammo tamper flag raised");

        // God-mode HP poke -> rolled back
        hp = 500.0f;
        sh.AuditAndHealState(din, rsp, hp, mag, res, wnt);
        CHECK(std::fabs(hp - 100.0f) < 0.01f, "HP RAM edit rolled back");
    }

    // 7. Economy Ledger + legacy save block
    {
        ShieldEngine sh;
        sh.Initialize(0x1122334455667788ULL, 3000, 100.0f, 15, 75, 0);
        int32_t d = 3000;
        CHECK(sh.AuthorizeDinarDelta(d, 4000, EconomyReason::MissionReward) && d == 7000,
              "Legit mission reward authorized");
        CHECK(sh.AuthorizeDinarDelta(d, -1200, EconomyReason::ShopUpgradeBuy) && d == 5800,
              "Legit shop purchase authorized");
        CHECK(!sh.AuthorizeDinarDelta(d, 500000, EconomyReason::MissionReward) && d == 5800,
              "Huge fake reward rejected");
        CHECK(sh.LedgerCount() >= 2, "Hash-chained ledger records valid entries");
        sh.RejectLegacySaveCall("SET_SAVE_DINAR");
        CHECK((sh.Flags() & FLAG_FORGED_JNI_CALL) != 0, "Legacy SET_SAVE_* abuse flagged");
    }

    // 8. Signed Save (DZS1) + device binding + anti-rollback + capped legacy migration
    {
        ShieldEngine sh;
        sh.Initialize(0x778899AABBCCDDEEULL, 3000, 100.0f, 15, 75, 0);
        int32_t d = 3000;
        sh.AuthorizeDinarDelta(d, 5000, EconomyReason::MissionReward);
        std::string tok1 = sh.ExportSignedSave("device-salt-A", 0x3u, 0x9999ULL);
        uint32_t seq1 = sh.SaveSeq();
        CHECK(tok1.rfind("DZS1:", 0) == 0 && seq1 >= 1, "Signed save DZS1 exported");

        SignedSavePayload out{};
        ShieldEngine sh2;
        sh2.Initialize(0x13572468ULL, 3000, 100.0f, 15, 75, 0);
        CHECK(sh2.LoadSignedSave(tok1, "device-salt-A", 0, out) && out.dinar == 8000,
              "Valid DZS1 save loads on same device");
        CHECK(!sh2.LoadSignedSave(tok1, "device-salt-B", 0, out),
              "Cross-device save transplant rejected");
        CHECK(!sh2.LoadSignedSave(tok1, "device-salt-A", seq1 + 1, out),
              "Save rollback rejected by monotonic minSeq");

        std::string tampered = tok1;
        tampered[12] = (tampered[12] == 'A') ? 'B' : 'A';
        CHECK(!sh2.LoadSignedSave(tampered, "device-salt-A", 0, out),
              "Tampered DZS1 blob rejected");

        ShieldEngine sh3;
        sh3.Initialize(0xABCDEF01ULL, 3000, 100.0f, 15, 75, 0);
        SignedSavePayload mig{};
        CHECK(sh3.MigrateLegacySaveOnce(9999999, 999999, 2, 1, 0x111, mig),
              "First legacy migration succeeds");
        CHECK(mig.dinar <= 150000 && mig.respectXp <= 25000,
              "Legacy migration enforces anti-cheat caps");
        CHECK(!sh3.MigrateLegacySaveOnce(5000, 100, 1, 0, 0, mig),
              "Second legacy migration blocked");
    }

    // 9. Anti-teleport with authorized token
    {
        ShieldEngine sh;
        sh.Initialize(0x55556666ULL, 3000, 100.0f, 15, 75, 0);
        Vec3 p{0.0f, 1.0f, 0.0f};
        for (int i = 0; i < 16; ++i) {
            p.x += 0.05f;
            CHECK(sh.ValidatePositionAndSpeed(p, 3.0f, 0.016f, 0), "Normal walk step accepted");
        }
        const float safeX = p.x;
        Vec3 jump{300.0f, 1.0f, 300.0f};
        CHECK(!sh.ValidatePositionAndSpeed(jump, 4.0f, 0.016f, 0), "Unauth teleport rejected");
        CHECK(std::fabs(jump.x - safeX) < 1.0f && std::fabs(jump.z) < 1.0f, "Teleport snapped back");

        sh.GrantTeleportToken(3);
        Vec3 legit{245.0f, 1.0f, -255.0f};
        CHECK(sh.ValidatePositionAndSpeed(legit, 0.0f, 0.016f, 0), "Authorized district teleport allowed");
    }

    // 10. Asset manifest HMAC & GLB sanitizer
    {
        const std::string canonical = "DZSHIELD-MANIFEST-V1|14.0.0|12|123456|deadbeef";
        auto key = DeriveAssetManifestKey();
        auto m = HmacSha256(key, canonical);
        std::string mac = ToHex(m.data(), m.size());
        CHECK(VerifyManifestHmacHex(canonical, mac), "Asset manifest HMAC verifies");
        mac[0] = (mac[0] == 'a') ? 'b' : 'a';
        CHECK(!VerifyManifestHmacHex(canonical, mac), "Bad asset manifest HMAC rejected");

        float okV[24]{0,0,0, 0,1,0, 0,0,  1,0,0, 0,1,0, 1,0,  0,1,0, 0,1,0, 0,1};
        uint32_t okI[3]{0,1,2};
        uint32_t badI[3]{0,1,99};
        CHECK(GlbSanitizer::ValidateUploadedMesh(0, 100, okV, 3, okI, 3, 64, 64), "Valid GLB passes sanitizer");
        CHECK(!GlbSanitizer::ValidateUploadedMesh(0, 100, okV, 3, badI, 3, 64, 64), "OOB index rejected");
        CHECK(!GlbSanitizer::ValidateUploadedMesh(105, 100, okV, 3, okI, 3, 64, 64), "OOB slot rejected");
        okV[0] = NAN;
        CHECK(!GlbSanitizer::ValidateUploadedMesh(0, 100, okV, 3, okI, 3, 64, 64), "NaN vertex rejected");
    }

    std::printf("[RESULT] %d passed, %d failed\n", gPass, gFail);
    return gFail == 0 ? 0 : 1;
}
