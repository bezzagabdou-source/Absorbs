#include <catch.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>

#include "assets/loader.hpp"

using namespace homti::assets;
namespace fs = std::filesystem;

namespace {

struct TempDir {
    fs::path path;
    explicit TempDir(const char* name) {
        path = fs::temp_directory_path() / name;
        fs::remove_all(path);
        fs::create_directories(path);
    }
    ~TempDir() { fs::remove_all(path); }

    void write(const char* file, const std::string& content) const {
        std::ofstream out(path / file, std::ios::binary);
        out << content;
    }
};

}  // namespace

TEST_CASE("loading a file returns its bytes and counts it") {
    TempDir tmp("homti_assets_a");
    tmp.write("hello.txt", "yalla nlaabou");

    Loader loader(tmp.path.string());
    const LoadResult r = loader.load("hello.txt");
    REQUIRE(r.ok);
    REQUIRE_FALSE(r.fromCache);
    REQUIRE(std::string(r.data.begin(), r.data.end()) == "yalla nlaabou");
    REQUIRE(loader.stats().filesRead == 1);
    REQUIRE(loader.stats().bytesRead == 13);
    REQUIRE(loader.stats().failures == 0);
}

TEST_CASE("second read of the same file comes from the cache") {
    TempDir tmp("homti_assets_b");
    tmp.write("cfg.json", "{\"a\":1}");

    Loader loader(tmp.path.string());
    const LoadResult first = loader.load("cfg.json");
    REQUIRE(first.ok);
    REQUIRE_FALSE(first.fromCache);

    const LoadResult second = loader.load("cfg.json");
    REQUIRE(second.ok);
    REQUIRE(second.fromCache);
    REQUIRE(second.data == first.data);
    REQUIRE(loader.stats().cacheHits == 1);
    REQUIRE(loader.stats().filesRead == 1);   // only one physical read
}

TEST_CASE("a missing file fails cleanly instead of crashing") {
    Loader loader("/nonexistent/homti/path");
    const LoadResult r = loader.load("nothing.txt");
    REQUIRE_FALSE(r.ok);
    REQUIRE(r.data.empty());
    REQUIRE_FALSE(r.error.empty());
    REQUIRE(loader.stats().failures == 1);
}

TEST_CASE("loadText reports failure through the out parameter") {
    Loader loader("/nonexistent/homti/path");
    bool ok = true;
    const std::string s = loader.loadText("nope.json", &ok);
    REQUIRE_FALSE(ok);
    REQUIRE(s.empty());
}

TEST_CASE("progress callback reports monotonically increasing fractions") {
    TempDir tmp("homti_assets_c");
    tmp.write("big.bin", std::string(4096, 'x'));

    Loader loader(tmp.path.string());
    float last = 0.0f;
    int calls = 0;
    loader.setProgressCallback([&](float f, const std::string&) {
        ++calls;
        REQUIRE(f >= last);
        last = f;
    });
    const LoadResult r = loader.loadWithProgress("big.bin", 4096, 0);
    REQUIRE(r.ok);
    REQUIRE(calls >= 1);
    REQUIRE(last == Approx(1.0f));
}

TEST_CASE("absolute paths bypass the configured root") {
    Loader loader("/some/root");
    const std::string resolved = loader.resolve("/etc/hostname");
    REQUIRE(resolved == "/etc/hostname");
    REQUIRE(loader.resolve("rel.txt") == "/some/root/rel.txt");
}

TEST_CASE("the project balance file loads through the shared loader") {
    Loader loader;
    bool ok = false;
    const std::string text = loader.loadText("data/balance.json", &ok);
    REQUIRE(ok);
    REQUIRE(text.find("mass_kg") != std::string::npos);
    REQUIRE(text.find("sprint_speed") != std::string::npos);
}

TEST_CASE("clearing the cache forces a fresh read") {
    TempDir tmp("homti_assets_d");
    tmp.write("x.txt", "one");
    Loader loader(tmp.path.string());
    REQUIRE(loader.load("x.txt").ok);
    REQUIRE(loader.load("x.txt").fromCache);
    loader.clearCache();
    const LoadResult r = loader.load("x.txt");
    REQUIRE(r.ok);
    REQUIRE_FALSE(r.fromCache);
}
