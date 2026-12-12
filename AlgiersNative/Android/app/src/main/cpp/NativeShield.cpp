#include "NativeShield.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string_view>
#include <vector>

#if defined(__linux__) || defined(__ANDROID__)
#include <dirent.h>
#include <fcntl.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

namespace ElBahdja::Shield
{
namespace
{

inline std::string ToLowerCopy(std::string_view sv)
{
    std::string s(sv);
    for (char& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

#if defined(__linux__) || defined(__ANDROID__)
// Raw syscall wrappers bypass standard libc open()/fopen()/access() Frida/PLTHook interceptors!
inline int RawOpenReadOnly(const char* path) noexcept
{
#if defined(__NR_openat)
    return static_cast<int>(syscall(__NR_openat, AT_FDCWD, path, O_RDONLY | O_CLOEXEC, 0));
#else
    return open(path, O_RDONLY | O_CLOEXEC);
#endif
}

inline ssize_t RawRead(int fd, void* buf, size_t count) noexcept
{
#if defined(__NR_read)
    return static_cast<ssize_t>(syscall(__NR_read, fd, buf, count));
#else
    return read(fd, buf, count);
#endif
}

inline void RawClose(int fd) noexcept
{
    if (fd < 0) return;
#if defined(__NR_close)
    (void)syscall(__NR_close, fd);
#else
    close(fd);
#endif
}

inline bool RawFileExists(const char* path) noexcept
{
#if defined(__NR_faccessat)
    return syscall(__NR_faccessat, AT_FDCWD, path, F_OK, 0) == 0;
#else
    return access(path, F_OK) == 0;
#endif
}

std::string ReadSmallProcFile(const std::string& path, size_t maxBytes = 512 * 1024)
{
    const int fd = RawOpenReadOnly(path.c_str());
    if (fd < 0) return {};
    std::string out;
    out.reserve(4096);
    char chunk[4096];
    while (out.size() < maxBytes)
    {
        const ssize_t n = RawRead(fd, chunk, sizeof(chunk));
        if (n <= 0) break;
        out.append(chunk, static_cast<size_t>(n));
    }
    RawClose(fd);
    return out;
}

bool ContainsAnyLower(const std::string& hayLower, const std::vector<std::string>& needles)
{
    for (const auto& n : needles)
        if (!n.empty() && hayLower.find(n) != std::string::npos)
            return true;
    return false;
}

// Parse /proc/self/maps to locate the executable r-xp mapping containing `addr`
bool FindExecSegmentForAddr(const void* addr, uintptr_t& outStart, size_t& outSize, std::string* outPath = nullptr)
{
    const uintptr_t target = reinterpret_cast<uintptr_t>(addr);
    const std::string maps = ReadSmallProcFile(DZ_OBF("/proc/self/maps"), 2 * 1024 * 1024);
    size_t pos = 0;
    while (pos < maps.size())
    {
        size_t eol = maps.find('\n', pos);
        if (eol == std::string::npos) eol = maps.size();
        const std::string_view line(maps.data() + pos, eol - pos);
        pos = eol + 1;

        const size_t dash = line.find('-');
        const size_t sp1  = line.find(' ');
        if (dash == std::string_view::npos || sp1 == std::string_view::npos || dash > sp1) continue;

        char* endPtr = nullptr;
        const std::string sLo(line.substr(0, dash));
        const std::string sHi(line.substr(dash + 1, sp1 - dash - 1));
        const uintptr_t lo = static_cast<uintptr_t>(std::strtoull(sLo.c_str(), &endPtr, 16));
        const uintptr_t hi = static_cast<uintptr_t>(std::strtoull(sHi.c_str(), &endPtr, 16));
        if (target >= lo && target < hi)
        {
            if (sp1 + 4 <= line.size() && line[sp1 + 1] == 'r' && line[sp1 + 3] == 'x')
            {
                outStart = lo;
                outSize  = static_cast<size_t>(hi - lo);
                if (outPath)
                {
                    const size_t slash = line.find('/');
                    *outPath = (slash != std::string_view::npos) ? std::string(line.substr(slash)) : std::string{};
                }
                return true;
            }
            if (outPath)
            {
                const size_t slash = line.find('/');
                *outPath = (slash != std::string_view::npos) ? std::string(line.substr(slash)) : std::string{};
            }
            return false;
        }
    }
    return false;
}

// Check ARM64 / ARMv7 inline hook trampoline patterns at a function prologue!
bool HasInlineHookPrologue(const void* fnAddr) noexcept
{
    if (!fnAddr) return false;
#if defined(__aarch64__)
    const auto* ins = reinterpret_cast<const uint32_t*>(fnAddr);
    const uint32_t i0 = ins[0];
    const uint32_t i1 = ins[1];
    // Frida / Dobby / ShadowHook standard ARM64 absolute jump: LDR X16, #8 (0x58000050) + BR X16 (0xD61F0200)
    if (i0 == 0x58000050u && i1 == 0xD61F0200u) return true;
    // Variant using X17: LDR X17, #8 (0x58000051) + BR X17 (0xD61F0220)
    if (i0 == 0x58000051u && i1 == 0xD61F0220u) return true;
    // Unconditional software breakpoint BRK #imm right at prologue
    if ((i0 & 0xFFE0001Fu) == 0xD4200000u) return true;
#elif defined(__arm__)
    const uintptr_t raw = reinterpret_cast<uintptr_t>(fnAddr);
    if ((raw & 1u) == 0u) // ARM mode
    {
        const auto* ins = reinterpret_cast<const uint32_t*>(raw);
        // LDR PC, [PC, #-4] (0xE51FF004)
        if (ins[0] == 0xE51FF004u) return true;
    }
#endif
    return false;
}
#endif // __linux__ || __ANDROID__

} // namespace

void NativeRuntimeScanner::ReadMonotonicClocks(double& outMonoRawS, double& outBootS) noexcept
{
#if defined(__linux__) || defined(__ANDROID__)
    struct timespec tsRaw{}, tsBoot{};
#if defined(CLOCK_MONOTONIC_RAW)
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &tsRaw) != 0)
        clock_gettime(CLOCK_MONOTONIC, &tsRaw);
#else
    clock_gettime(CLOCK_MONOTONIC, &tsRaw);
#endif
#if defined(CLOCK_BOOTTIME)
    if (clock_gettime(CLOCK_BOOTTIME, &tsBoot) != 0)
        tsBoot = tsRaw;
#else
    tsBoot = tsRaw;
#endif
    outMonoRawS = static_cast<double>(tsRaw.tv_sec)  + static_cast<double>(tsRaw.tv_nsec)  * 1e-9;
    outBootS    = static_cast<double>(tsBoot.tv_sec) + static_cast<double>(tsBoot.tv_nsec) * 1e-9;
#else
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    const double s = std::chrono::duration<double>(now).count();
    outMonoRawS = s;
    outBootS    = s;
#endif
}

uint64_t NativeRuntimeScanner::ReadOsEntropy64() noexcept
{
    uint64_t val = 0;
#if defined(__linux__) || defined(__ANDROID__)
    const int fd = RawOpenReadOnly(DZ_OBF("/dev/urandom").c_str());
    if (fd >= 0)
    {
        (void)RawRead(fd, &val, sizeof(val));
        RawClose(fd);
    }
    val ^= static_cast<uint64_t>(getpid()) << 32;
#endif
    double r = 0.0, b = 0.0;
    ReadMonotonicClocks(r, b);
    uint64_t rb = 0;
    std::memcpy(&rb, &r, sizeof(rb));
    val ^= rb ^ reinterpret_cast<uintptr_t>(&val);
    return val;
}

void NativeRuntimeScanner::InitAndLockProcess(const void* probeSymbolAddr)
{
#if defined(__ANDROID__)
    // Disable core dumps & non-root ptrace attachment on Android release processes!
    (void)prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
#endif
#if defined(__linux__) || defined(__ANDROID__)
    uintptr_t lo = 0;
    size_t sz = 0;
    if (probeSymbolAddr && FindExecSegmentForAddr(probeSymbolAddr, lo, sz) && sz > 0 && sz <= 64u * 1024u * 1024u)
    {
        // Hash self executable .text segment baseline (cap at 8 MB for ultra-fast <4ms checks)
        textStart_ = lo;
        textSize_  = std::min<size_t>(sz, 8u * 1024u * 1024u);
        baselineDigest_ = Sha256::Hash(reinterpret_cast<const void*>(textStart_), textSize_);
        baselineHashHex_ = ToHex(baselineDigest_.data(), 16);
        hasBaseline_ = true;
    }
#else
    (void)probeSymbolAddr;
#endif
}

NativeScanResult NativeRuntimeScanner::RunFullScan(const void* const* guardedFnAddrs,
                                                   size_t guardedFnCount,
                                                   const void* jniFunctionsTablePtr)
{
    NativeScanResult res{};
    res.baselineReady   = hasBaseline_;
    res.selfTextHashHex = baselineHashHex_;

#if defined(__linux__) || defined(__ANDROID__)
    // -------------------------------------------------------------------------
    // 1. Anti-Debugger: parse TracerPid in /proc/self/status via raw syscall
    // -------------------------------------------------------------------------
    {
        const std::string st = ReadSmallProcFile(DZ_OBF("/proc/self/status"), 16384);
        const std::string key = DZ_OBF("TracerPid:");
        const size_t p = st.find(key);
        if (p != std::string::npos)
        {
            const char* num = st.c_str() + p + key.size();
            while (*num == ' ' || *num == '\t') ++num;
            const long tracer = std::strtol(num, nullptr, 10);
            if (tracer > 0)
            {
                res.flags |= FLAG_DEBUGGER_ATTACHED;
                res.summary += "TRACER ";
            }
        }
    }

    // -------------------------------------------------------------------------
    // 2. Anti-Frida Thread Names (/proc/self/task/*/comm)
    // -------------------------------------------------------------------------
    {
        const std::string taskDir = DZ_OBF("/proc/self/task");
        const std::vector<std::string> badThreads = {
            DZ_OBF("gum-js-loop"),
            DZ_OBF("gmain"),
            DZ_OBF("pool-frida"),
            DZ_OBF("frida-helper"),
            DZ_OBF("linjector"),
            DZ_OBF("gdbus"),
        };
        DIR* d = opendir(taskDir.c_str());
        if (d)
        {
            struct dirent* ent = nullptr;
            while ((ent = readdir(d)) != nullptr)
            {
                if (ent->d_name[0] == '.') continue;
                const std::string cPath = taskDir + "/" + ent->d_name + DZ_OBF("/comm");
                const std::string name = ToLowerCopy(ReadSmallProcFile(cPath, 128));
                if (!name.empty() && ContainsAnyLower(name, badThreads))
                {
                    res.flags |= FLAG_FRIDA_DETECTED;
                    res.summary += "F_THR ";
                    break;
                }
            }
            closedir(d);
        }
    }

    // -------------------------------------------------------------------------
    // 3. Anti-Frida Local TCP Listening Ports (/proc/net/tcp & /proc/net/tcp6)
    //    27042 = 0x69A2, 27043 = 0x69A3 (LISTEN state = 0A)
    // -------------------------------------------------------------------------
    {
        const std::string p27042 = DZ_OBF(":69a2 ");
        const std::string p27043 = DZ_OBF(":69a3 ");
        const std::string listenState = DZ_OBF(" 0a ");
        for (const std::string& pFile : {DZ_OBF("/proc/net/tcp"), DZ_OBF("/proc/net/tcp6")})
        {
            const std::string tbl = ToLowerCopy(ReadSmallProcFile(pFile, 131072));
            size_t pos = 0;
            while (pos < tbl.size())
            {
                size_t eol = tbl.find('\n', pos);
                if (eol == std::string::npos) eol = tbl.size();
                const std::string line = tbl.substr(pos, eol - pos);
                pos = eol + 1;
                if ((line.find(p27042) != std::string::npos || line.find(p27043) != std::string::npos) &&
                    line.find(listenState) != std::string::npos)
                {
                    res.flags |= FLAG_FRIDA_DETECTED;
                    res.summary += "F_PORT ";
                    break;
                }
            }
        }
    }

    // -------------------------------------------------------------------------
    // 4. Memory Maps Injection Scan (/proc/self/maps) — zero plaintext strings!
    // -------------------------------------------------------------------------
    {
        const std::string mapsRaw = ReadSmallProcFile(DZ_OBF("/proc/self/maps"), 2 * 1024 * 1024);
        const std::string maps = ToLowerCopy(mapsRaw);

        const std::vector<std::string> fridaSigs = {
            DZ_OBF("frida"), DZ_OBF("re.frida"), DZ_OBF("gadget"), DZ_OBF("gum-js"),
        };
        const std::vector<std::string> hookSigs = {
            DZ_OBF("xposed"), DZ_OBF("lsposed"), DZ_OBF("edxposed"), DZ_OBF("substrate"),
            DZ_OBF("sandhook"), DZ_OBF("libwhale"), DZ_OBF("libdobby"), DZ_OBF("cycript"),
            DZ_OBF("riru"), DZ_OBF("zygisk"), DZ_OBF("shadowhook"), DZ_OBF("bytehook"),
            DZ_OBF("gameguardian"), DZ_OBF("cheatengine"), DZ_OBF("libpine"),
        };
        const std::vector<std::string> scriptSigs = {
            DZ_OBF("libluajit"), DZ_OBF("moonloader"), DZ_OBF("libcleo"),
            DZ_OBF("modmenu"), DZ_OBF("libil2cpp"), DZ_OBF("libhook"),
        };
        const std::vector<std::string> vspaceSigs = {
            DZ_OBF("virtualapp"), DZ_OBF("parallel.space"), DZ_OBF("dualspace"),
            DZ_OBF("x8sandbox"), DZ_OBF("com.vmos"), DZ_OBF("f1vm"),
        };

        if (ContainsAnyLower(maps, fridaSigs))  { res.flags |= FLAG_FRIDA_DETECTED;  res.summary += "M_AGNT "; }
        if (ContainsAnyLower(maps, hookSigs))   { res.flags |= FLAG_HOOK_FRAMEWORK;  res.summary += "M_HOOK "; }
        if (ContainsAnyLower(maps, scriptSigs)) { res.flags |= FLAG_SCRIPT_ENGINE_MAP; res.summary += "M_SCR "; }
        if (ContainsAnyLower(maps, vspaceSigs)) { res.flags |= FLAG_VIRTUAL_SPACE;   res.summary += "M_VSP "; }

        // Count suspicious anonymous rwxp pages (excluding ART/dalvik/GPU/Vulkan/PowerVR/Adreno/Mali/JIT/scudo!)
        const std::string rwxTok  = DZ_OBF(" rwxp ");
        const std::string dalvik  = DZ_OBF("dalvik");
        const std::string kgsl    = DZ_OBF("kgsl");
        const std::string mali    = DZ_OBF("mali");
        const std::string pvr     = DZ_OBF("pvr");
        const std::string adreno  = DZ_OBF("adreno");
        const std::string jitTok  = DZ_OBF("jit");
        const std::string shader  = DZ_OBF("shader");
        const std::string scudo   = DZ_OBF("scudo");
        const std::string memfd   = DZ_OBF("memfd:");
        int rwxCount = 0;
        size_t pos = 0;
        while (pos < maps.size())
        {
            size_t eol = maps.find('\n', pos);
            if (eol == std::string::npos) eol = maps.size();
            const std::string_view line(maps.data() + pos, eol - pos);
            pos = eol + 1;
            if (line.find(rwxTok)  != std::string_view::npos &&
                line.find(dalvik)  == std::string_view::npos &&
                line.find(kgsl)    == std::string_view::npos &&
                line.find(mali)    == std::string_view::npos &&
                line.find(pvr)     == std::string_view::npos &&
                line.find(adreno)  == std::string_view::npos &&
                line.find(jitTok)  == std::string_view::npos &&
                line.find(shader)  == std::string_view::npos &&
                line.find(scudo)   == std::string_view::npos &&
                line.find(memfd)   == std::string_view::npos &&
                line.find('/')     == std::string_view::npos)
            {
                ++rwxCount;
            }
        }
        res.rwxAnonPages = rwxCount;
        // v17.0.0: Very high threshold (64+) eliminates false-positive freeze on MediaTek/Exynos/Mali/PowerVR shader JITs!
        if (rwxCount >= 64)
        {
            res.flags |= FLAG_SCRIPT_ENGINE_MAP;
            res.summary += "M_RWX ";
        }
    }

    // -------------------------------------------------------------------------
    // 5. Dynamic Loader Environment Injection (/proc/self/environ)
    // -------------------------------------------------------------------------
    {
        const std::string env = ReadSmallProcFile(DZ_OBF("/proc/self/environ"), 32768);
        if (env.find(DZ_OBF("LD_PRELOAD=")) != std::string::npos)
        {
            res.flags |= FLAG_ENV_INJECTION;
            res.summary += "ENV_INJ ";
        }
    }

    // -------------------------------------------------------------------------
    // 6. Self ELF .text SHA-256 Re-Verification (catches runtime code patching!)
    // -------------------------------------------------------------------------
    if (hasBaseline_ && textStart_ != 0 && textSize_ > 0)
    {
        const auto nowHash = Sha256::Hash(reinterpret_cast<const void*>(textStart_), textSize_);
        if (!SecureEquals(nowHash.data(), baselineDigest_.data(), 32))
        {
            res.flags |= FLAG_CODE_HASH_TAMPER;
            res.summary += "TEXT_HASH ";
        }
    }

    // -------------------------------------------------------------------------
    // 7. Critical Function Prologue Inline-Hook Inspection
    // -------------------------------------------------------------------------
    if (guardedFnAddrs && guardedFnCount > 0)
    {
        for (size_t i = 0; i < guardedFnCount; ++i)
        {
            if (HasInlineHookPrologue(guardedFnAddrs[i]))
            {
                res.flags |= FLAG_CODE_HASH_TAMPER;
                res.summary += "PROLOGUE ";
                break;
            }
        }
    }

    // -------------------------------------------------------------------------
    // 8. JNI Function Table Integrity (must live inside libart/libdvm/apex!)
    // -------------------------------------------------------------------------
#if defined(__ANDROID__)
    if (jniFunctionsTablePtr)
    {
        uintptr_t lo = 0;
        size_t sz = 0;
        std::string ownerPath;
        (void)FindExecSegmentForAddr(jniFunctionsTablePtr, lo, sz, &ownerPath);
        const std::string low = ToLowerCopy(ownerPath);
        if (!low.empty() &&
            low.find(DZ_OBF("libart")) == std::string::npos &&
            low.find(DZ_OBF("libdvm")) == std::string::npos &&
            low.find(DZ_OBF("libandroid")) == std::string::npos &&
            low.find(DZ_OBF("/apex/")) == std::string::npos &&
            low.find(DZ_OBF("/system/")) == std::string::npos)
        {
            res.flags |= FLAG_JNI_TABLE_HOOK;
            res.summary += "JNI_TBL ";
        }
    }
#else
    (void)jniFunctionsTablePtr;
#endif

    // -------------------------------------------------------------------------
    // 9. Root / Magisk / KernelSU Presence (advisory soft score only!)
    // -------------------------------------------------------------------------
#if defined(__ANDROID__)
    {
        const std::vector<std::string> rootPaths = {
            DZ_OBF("/system/bin/su"),
            DZ_OBF("/system/xbin/su"),
            DZ_OBF("/sbin/su"),
            DZ_OBF("/sbin/magisk"),
            DZ_OBF("/data/adb/magisk"),
            DZ_OBF("/data/adb/ksu"),
            DZ_OBF("/data/adb/apatch"),
            DZ_OBF("/vendor/bin/su"),
        };
        for (const auto& rp : rootPaths)
        {
            if (RawFileExists(rp.c_str()))
            {
                res.flags |= FLAG_ROOT_ADVISORY;
                res.summary += "ROOT_ADV ";
                break;
            }
        }
    }
#endif

#else
    (void)guardedFnAddrs;
    (void)guardedFnCount;
    (void)jniFunctionsTablePtr;
#endif

    return res;
}

} // namespace ElBahdja::Shield
