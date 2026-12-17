// HOMTI FOOT — command line entry point.
//
// The engine is headless-first: every mode below runs without a window or a GPU
// so CI can prove the same build the phones ship.
//
//   homti --version              print version and exit
//   homti --smoke [ticks]        run the bootstrap scene, assert health, exit 0/1
//   homti --bench [frames]       print a JSON perf block (docs/PERF.md)
//   homti --shot <out.png>       render N frames and save a screenshot
//   homti --soak [matches]       long-running stability run
//
// Exit codes: 0 ok · 1 health check failed · 2 bad usage.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "core/log.hpp"
#include "core/memory.hpp"
#include "core/version.hpp"
#include "gameplay/game.hpp"
#include "render/quality.hpp"

namespace {

int usage() {
    std::fprintf(stderr,
                 "usage: homti [--version] [--smoke [ticks]] [--bench [frames]]\n"
                 "             [--shot <out.png>] [--soak [matches]]\n"
                 "             [--size WxH] [--tier low|medium|high] [--no-overlay]\n");
    return 2;
}

struct Options {
    bool version = false;
    bool smoke = false;
    bool bench = false;
    bool soak = false;
    std::string shotPath;
    int ticks = 600;
    int frames = 600;
    int soakMatches = 4;
    int width = 1280;
    int height = 720;
    homti::render::Tier tier = homti::render::Tier::Medium;
    bool overlay = true;
};

bool parseInt(const char* s, int& out) {
    if (s == nullptr || *s == '\0')
        return false;
    char* end = nullptr;
    const long v = std::strtol(s, &end, 10);
    if (end == nullptr || *end != '\0')
        return false;
    out = static_cast<int>(v);
    return true;
}

} // namespace

int main(int argc, char** argv) {
    Options opt;

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (std::strcmp(a, "--version") == 0) {
            opt.version = true;
        } else if (std::strcmp(a, "--smoke") == 0) {
            opt.smoke = true;
            if (i + 1 < argc && argv[i + 1][0] != '-')
                parseInt(argv[++i], opt.ticks);
        } else if (std::strcmp(a, "--bench") == 0) {
            opt.bench = true;
            if (i + 1 < argc && argv[i + 1][0] != '-')
                parseInt(argv[++i], opt.frames);
        } else if (std::strcmp(a, "--soak") == 0) {
            opt.soak = true;
            if (i + 1 < argc && argv[i + 1][0] != '-')
                parseInt(argv[++i], opt.soakMatches);
        } else if (std::strcmp(a, "--shot") == 0) {
            if (i + 1 >= argc)
                return usage();
            opt.shotPath = argv[++i];
        } else if (std::strcmp(a, "--size") == 0) {
            if (i + 1 >= argc)
                return usage();
            int w = 0, h = 0;
            if (std::sscanf(argv[++i], "%dx%d", &w, &h) != 2 || w < 16 || h < 16) {
                return usage();
            }
            opt.width = w;
            opt.height = h;
        } else if (std::strcmp(a, "--tier") == 0) {
            if (i + 1 >= argc)
                return usage();
            opt.tier = homti::render::tierFromName(argv[++i]);
        } else if (std::strcmp(a, "--no-overlay") == 0) {
            opt.overlay = false;
        } else {
            std::fprintf(stderr, "unknown argument: %s\n", a);
            return usage();
        }
    }

    if (opt.version) {
        std::printf("homti-foot %s\n", homti::core::versionString());
        return 0;
    }
    if (!opt.smoke && !opt.bench && !opt.soak && opt.shotPath.empty()) {
        // default: a smoke run so a bare `homti` invocation is still a valid,
        // self-checking program (no window system on the build host).
        opt.smoke = true;
    }

    homti::game::GameConfig cfg;
    cfg.width = opt.width;
    cfg.height = opt.height;
    cfg.tier = opt.tier;
    cfg.enableOverlay = opt.overlay;

    homti::game::Game game;
    if (!game.init(cfg)) {
        std::fprintf(stderr, "engine init failed\n");
        return 1;
    }

    int rc = 0;

    if (opt.shotPath.empty() && (opt.smoke || opt.bench || opt.soak)) {
        // drive some input first so the screenshot shows a live scene
        game.touchDown(
            1, static_cast<float>(opt.width) * 0.2f, static_cast<float>(opt.height) * 0.6f);
        game.touchMove(
            1, static_cast<float>(opt.width) * 0.3f, static_cast<float>(opt.height) * 0.55f);
    }

    if (opt.smoke) {
        const int ticks = opt.ticks > 0 ? opt.ticks : 600;
        // Feed frames at 60 Hz so the fixed step runs exactly one tick per frame.
        for (int i = 0; i < ticks; ++i) {
            game.update(1.0 / 60.0);
            if (i == ticks / 2) {
                // change direction halfway: exercises turn inertia + deceleration
                game.touchMove(1,
                               static_cast<float>(opt.width) * 0.12f,
                               static_cast<float>(opt.height) * 0.5f);
            }
        }
        const homti::game::FrameReport& r = game.report();

        const bool finite = r.stateHash != 0;
        const bool noDrop = r.droppedTicks == 0;
        const bool drawsOk = r.drawCalls > 0 && r.drawCalls < 100000;
        const bool entsOk = r.aliveEntities >= 2;

        std::printf(
            "{\"mode\":\"smoke\",\"ticks\":%d,\"fps\":%.1f,\"frame_ms\":%.3f,"
            "\"sim_ms\":%.3f,\"render_ms\":%.3f,\"draws\":%d,\"tris\":%d,"
            "\"dropped\":%llu,\"ents\":%d,\"hash\":\"0x%016llx\",\"tier\":\"%s\"}\n",
            ticks,
            static_cast<double>(r.fps),
            static_cast<double>(r.frameMs),
            static_cast<double>(r.simMs),
            static_cast<double>(r.renderMs),
            r.drawCalls,
            r.triangles,
            static_cast<unsigned long long>(r.droppedTicks),
            r.aliveEntities,
            static_cast<unsigned long long>(r.stateHash),
            homti::render::tierName(r.tier));

        if (!finite || !noDrop || !drawsOk || !entsOk) {
            std::fprintf(stderr,
                         "SMOKE FAILED: finite=%d noDrop=%d drawsOk=%d entsOk=%d\n",
                         finite ? 1 : 0,
                         noDrop ? 1 : 0,
                         drawsOk ? 1 : 0,
                         entsOk ? 1 : 0);
            rc = 1;
        }
    }

    if (opt.bench) {
        const int frames = opt.frames > 0 ? opt.frames : 600;
        double sumSim = 0.0, sumRender = 0.0, sumFrame = 0.0;
        double maxFrame = 0.0;
        std::vector<double> simSamples;
        simSamples.reserve(static_cast<std::size_t>(frames));
        for (int i = 0; i < frames; ++i) {
            game.update(1.0 / 60.0);
            const homti::game::FrameReport& r = game.report();
            sumSim += static_cast<double>(r.simMs);
            sumRender += static_cast<double>(r.renderMs);
            sumFrame += static_cast<double>(r.frameMs);
            simSamples.push_back(static_cast<double>(r.simMs));
            if (static_cast<double>(r.frameMs) > maxFrame) {
                maxFrame = static_cast<double>(r.frameMs);
            }
        }
        // p95 of the simulation step, the number the CPU budget is written on
        std::sort(simSamples.begin(), simSamples.end());
        const std::size_t p95Index =
            simSamples.empty()
                ? 0u
                : static_cast<std::size_t>(0.95 * static_cast<double>(simSamples.size() - 1));
        const double simP95 = simSamples.empty() ? 0.0 : simSamples[p95Index];

        const homti::game::FrameReport& r = game.report();
        std::printf(
            "{\"mode\":\"bench\",\"frames\":%d,\"frame_ms_mean\":%.3f,"
            "\"frame_ms_max\":%.3f,\"sim_ms_mean\":%.3f,\"sim_ms_p95\":%.3f,"
            "\"render_ms_mean\":%.3f,"
            "\"draws\":%d,\"tris\":%d,\"pixels\":%d,\"dropped\":%llu,\"tier\":\"%s\","
            "\"resolution_scale\":%.2f,\"peak_rss_kb\":%llu,"
            "\"version\":\"%s\"}\n",
            frames,
            sumFrame / frames,
            maxFrame,
            sumSim / frames,
            simP95,
            sumRender / frames,
            r.drawCalls,
            r.triangles,
            r.pixelsShaded,
            static_cast<unsigned long long>(r.droppedTicks),
            homti::render::tierName(r.tier),
            static_cast<double>(r.resolutionScale),
            static_cast<unsigned long long>(homti::memory::peakRSSBytes() / 1024u),
            homti::core::version());
    }

    if (opt.soak) {
        const int matches = opt.soakMatches > 0 ? opt.soakMatches : 4;
        for (int m = 0; m < matches; ++m) {
            game.resetScene();
            for (int i = 0; i < 60 * 60; ++i) { // 60 s of sim per "match"
                game.update(1.0 / 60.0);
            }
            const homti::game::FrameReport& r = game.report();
            if (r.droppedTicks > 0 || r.stateHash == 0) {
                std::fprintf(stderr, "SOAK FAILED at match %d\n", m);
                rc = 1;
                break;
            }
        }
        if (rc == 0) {
            std::printf("{\"mode\":\"soak\",\"matches\":%d,\"result\":\"ok\"}\n", matches);
        }
    }

    if (!opt.shotPath.empty()) {
        // settle the scene first so the frame shows a composed shot
        for (int i = 0; i < 180; ++i)
            game.update(1.0 / 60.0);
        if (!game.screenshot(opt.shotPath)) {
            std::fprintf(stderr, "failed to write %s\n", opt.shotPath.c_str());
            rc = 1;
        } else {
            const homti::game::FrameReport& r = game.report();
            std::printf(
                "{\"mode\":\"shot\",\"path\":\"%s\",\"draws\":%d,\"tris\":%d,"
                "\"fps\":%.1f}\n",
                opt.shotPath.c_str(),
                r.drawCalls,
                r.triangles,
                static_cast<double>(r.fps));
        }
    }

    game.shutdown();
    return rc;
}
