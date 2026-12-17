// Homti Engine — asset loader with progress, retry and caching.
// Files are read through this one path so CI can count bytes, the loading screen
// can show progress, and a flaky read can be retried before falling back.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace homti::assets {

struct LoadStats {
    std::uint64_t bytesRead = 0;
    int filesRead = 0;
    int cacheHits = 0;
    int retries = 0;
    int failures = 0;
};

struct LoadResult {
    bool ok = false;
    bool fromCache = false;
    std::string error;
    std::vector<std::uint8_t> data;
};

class Loader {
public:
    using ProgressFn = std::function<void(float fraction, const std::string& path)>;

    /// `root` is prepended to relative paths (the pack/asset root).
    explicit Loader(std::string root = "");

    void setRoot(std::string root) { root_ = std::move(root); }
    const std::string& root() const { return root_; }

    void setRetries(int n) { retries_ = n < 0 ? 0 : n; }
    void setProgressCallback(ProgressFn fn) { progress_ = std::move(fn); }

    /// Read a file. Retries `retries` times before failing (brief: "asset load
    /// retry"). Successful reads are cached by path + size.
    LoadResult load(const std::string& path);

    /// Load with an explicit expected byte size used for progress reporting.
    LoadResult loadWithProgress(const std::string& path,
                                std::uint64_t expectedBytes,
                                std::uint64_t bytesBefore);

    /// Text convenience (returns empty string and sets ok=false on failure).
    std::string loadText(const std::string& path, bool* ok = nullptr);

    void clearCache();
    const LoadStats& stats() const { return stats_; }

    /// Full path for a relative asset path (exposed for tools/tests).
    std::string resolve(const std::string& path) const;

private:
    struct CacheEntry {
        std::vector<std::uint8_t> data;
        std::uint64_t mtime = 0;
    };

    std::string root_;
    int retries_ = 2;
    ProgressFn progress_;
    std::map<std::string, CacheEntry> cache_;
    LoadStats stats_{};
};

/// Global loader used by the engine (single instance, no per-frame allocation).
Loader& globalLoader();

} // namespace homti::assets
