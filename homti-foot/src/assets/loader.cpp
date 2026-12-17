#include "assets/loader.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>

#include "core/log.hpp"

namespace homti::assets {
namespace {

namespace fs = std::filesystem;

std::uint64_t fileMtime(const fs::path& p) {
    std::error_code ec;
    const auto t = fs::last_write_time(p, ec);
    if (ec)
        return 0;
    return static_cast<std::uint64_t>(t.time_since_epoch().count());
}

} // namespace

Loader::Loader(std::string root) : root_(std::move(root)) {}

std::string Loader::resolve(const std::string& path) const {
    if (path.empty())
        return path;
    if (path.front() == '/' || (path.size() > 1 && path[1] == ':'))
        return path;
    if (root_.empty())
        return path;
    if (root_.back() == '/')
        return root_ + path;
    return root_ + "/" + path;
}

LoadResult Loader::load(const std::string& path) {
    return loadWithProgress(path, 0, 0);
}

LoadResult Loader::loadWithProgress(const std::string& path,
                                    std::uint64_t expectedBytes,
                                    std::uint64_t bytesBefore) {
    LoadResult result;
    const fs::path full = resolve(path);

    std::error_code ec;
    if (!fs::exists(full, ec)) {
        ++stats_.failures;
        result.error = "missing: " + full.string();
        log::error("assets", "%s", result.error.c_str());
        return result;
    }

    const std::uint64_t mtime = fileMtime(full);
    auto it = cache_.find(path);
    if (it != cache_.end() && it->second.mtime == mtime) {
        ++stats_.cacheHits;
        result.ok = true;
        result.fromCache = true;
        result.data = it->second.data;
        if (progress_ && expectedBytes > 0) {
            progress_(static_cast<float>(bytesBefore + result.data.size()) /
                          static_cast<float>(expectedBytes),
                      path);
        }
        return result;
    }

    int attempt = 0;
    for (;;) {
        ++attempt;
        std::ifstream in(full, std::ios::binary | std::ios::ate);
        if (in) {
            const auto size = in.tellg();
            in.seekg(0, std::ios::beg);
            std::vector<std::uint8_t> data(static_cast<std::size_t>(size));
            // streampos is 64-bit everywhere but streamsize is 32-bit on
            // armeabi-v7a: cast explicitly so -Wshorten-64-to-32 stays quiet.
            if (size > 0 &&
                in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size))) {
                stats_.bytesRead += static_cast<std::uint64_t>(size);
                ++stats_.filesRead;
                cache_[path] = CacheEntry{data, mtime};
                result.ok = true;
                result.data = std::move(data);
                if (progress_ && expectedBytes > 0) {
                    progress_(static_cast<float>(bytesBefore + result.data.size()) /
                                  static_cast<float>(expectedBytes),
                              path);
                }
                return result;
            }
        }
        if (attempt > retries_)
            break;
        ++stats_.retries;
        log::warn("assets", "retry %d for %s", attempt, full.string().c_str());
    }

    ++stats_.failures;
    result.error = "read failed: " + full.string();
    log::error("assets", "%s", result.error.c_str());
    return result;
}

std::string Loader::loadText(const std::string& path, bool* ok) {
    LoadResult r = load(path);
    if (ok != nullptr)
        *ok = r.ok;
    if (!r.ok)
        return {};
    return std::string(r.data.begin(), r.data.end());
}

void Loader::clearCache() {
    cache_.clear();
}

Loader& globalLoader() {
    static Loader loader;
    return loader;
}

} // namespace homti::assets
