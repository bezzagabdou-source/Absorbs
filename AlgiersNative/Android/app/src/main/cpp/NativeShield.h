#pragma once

// =============================================================================
// DZAIR-SHIELD · Native Android/Linux Runtime Anti-Tamper & Anti-Hook Engine
// Raw syscalls bypass libc open/fopen hooks · Zero plaintext detection strings
// =============================================================================

#include "DzairShield.h"
#include <cstdint>
#include <string>

namespace ElBahdja::Shield
{

struct NativeScanResult
{
    uint32_t    flags = FLAG_NONE;
    std::string summary;
    std::string selfTextHashHex;
    bool        baselineReady = false;
    int         rwxAnonPages  = 0;
};

class NativeRuntimeScanner
{
public:
    // Called once on startup: disables core-dump / external ptrace attach & hashes self .text segment
    void InitAndLockProcess(const void* probeSymbolAddr);

    // Executes comprehensive scan (debugger, Frida threads/ports, /proc/self/maps, environ,
    // root advisory, virtual space, self ELF .text SHA-256 re-verification, function prologue hooks)
    NativeScanResult RunFullScan(const void* const* guardedFnAddrs, size_t guardedFnCount,
                                 const void* jniFunctionsTablePtr = nullptr);

    // Fast monotonic raw & boottime clocks (independent of Java System.nanoTime & gettimeofday!)
    static void ReadMonotonicClocks(double& outMonoRawS, double& outBootS) noexcept;

    // Hardware/OS entropy seed for SecureValue vault & save nonces
    static uint64_t ReadOsEntropy64() noexcept;

    const std::string& BaselineHashHex() const noexcept { return baselineHashHex_; }

private:
    bool         hasBaseline_    = false;
    uintptr_t    textStart_      = 0;
    size_t       textSize_       = 0;
    Sha256Digest baselineDigest_{};
    std::string  baselineHashHex_{};
};

} // namespace ElBahdja::Shield
