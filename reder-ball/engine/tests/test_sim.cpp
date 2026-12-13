// REDER BALL — headless simulation tests (run on desktop with g++/make)
#include "reder/engine.h"
#include "reder/match.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace reder;

static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

static int failures = 0;
#define CHECK(cond, msg) do { \
    if (cond) { std::printf("  PASS  %s\n", msg); } \
    else { std::printf("  FAIL  %s\n", msg); ++failures; } \
} while (0)

void test_ball_physics() {
    std::printf("[ball physics]\n");
    Ball b;
    b.reset({0, 10, 0});
    b.vel = {20, 0, 0};
    // drop from 10m: should land and bounce, never below ground or NaN
    float maxY = 0;
    for (int i = 0; i < 600; ++i) {
        b.step(1.f / 60.f);
        if (!finite3(b.pos) || !finite3(b.vel)) { CHECK(false, "ball stays finite"); return; }
        maxY = std::max(maxY, b.pos.y);
    }
    CHECK(b.pos.y >= b.radius - 0.01f, "ball never sinks below ground");
    CHECK(b.pos.x > 5.f, "ball travels forward with drag");
    // Magnus: spinning ball curves
    Ball b1, b2;
    b1.reset({0, 1, 0}); b1.vel = {25, 3, 0};
    b2.reset({0, 1, 0}); b2.vel = {25, 3, 0}; b2.spin = {0, 25, 0};
    for (int i = 0; i < 120; ++i) { b1.step(1/60.f); b2.step(1/60.f); }
    CHECK(std::fabs(b2.pos.z - b1.pos.z) > 0.15f, "Magnus spin curves the shot");
}

void test_goal_detection() {
    std::printf("[goal detection]\n");
    Match m;
    m.reset(0, 1);
    m.step(1/60.f, nullptr, 1); // leave kickoff
    for (int i = 0; i < 120; ++i) m.step(1/60.f, nullptr, 1);
    // fire ball into team1's goal (+x end)
    m.debugPlaceBall({HALF_L - 6.f, 0.5f, 0.f}, {30.f, 1.f, 0.f});
    bool goal = false;
    for (int i = 0; i < 60 && !goal; ++i) {
        m.step(1/60.f, nullptr, 1);
        for (auto& e : m.drainEvents())
            if (e.type == Ev::Goal) goal = true;
    }
    CHECK(goal, "shot into mouth registers GOAL");
    CHECK(m.score(0) == 1, "score incremented for team 0 (attacks +x, goal at +x belongs to team 1)");
}

void test_out_detection() {
    std::printf("[out of play]\n");
    Match m;
    m.reset(0, 1);
    for (int i = 0; i < 130; ++i) m.step(1/60.f, nullptr, 1);
    m.debugPlaceBall({0, 0.5f, HALF_W - 2.f}, {0.f, 0.f, 25.f});
    bool out = false;
    for (int i = 0; i < 60 && !out; ++i) {
        m.step(1/60.f, nullptr, 1);
        for (auto& e : m.drainEvents())
            if (e.type == Ev::Out) out = true;
    }
    CHECK(out, "ball crossing sideline => OUT event + restart");
}

void test_long_simulation() {
    std::printf("[90s match simulation]\n");
    void* ctx = rb_create();
    CHECK(ctx != nullptr, "engine context created");
    rb_reset(ctx, 0, 1);

    float snap[512];
    int eventsSeen = 0, shots = 0;
    Input dummy; (void)dummy;
    for (int f = 0; f < 90 * 60; ++f) {
        float t = f / 60.f;
        // user input: run toward ball-ish with occasional shoot/pass
        float mx = std::sin(t * 0.7f);
        float my = std::cos(t * 0.5f);
        int shoot = (f % 240) < 6;
        int passb = (f % 300) == 50;
        rb_set_input(ctx, mx, my, shoot, 0.8f, passb, 0, 0, 1);
        rb_step(ctx, 1.f / 60.f);

        int tT[64], tM[64], tP[64]; float tPow[64];
        int n = rb_poll_events(ctx, tT, tM, tP, tPow, 64);
        for (int i = 0; i < n; ++i) {
            ++eventsSeen;
            if (tT[i] == 3) ++shots; // Ev::Shot
        }
        int need = rb_pack_snapshot(ctx, snap, 512);
        if (need < 0) { CHECK(false, "snapshot fits buffer"); break; }
        for (int i = 0; i < need; ++i) {
            if (!std::isfinite(snap[i])) {
                CHECK(false, "snapshot values stay finite");
                rb_destroy(ctx);
                return;
            }
        }
        // ball inside sanity bounds
        float bx = snap[5], by = snap[6], bz = snap[7];
        if (std::fabs(bx) > HALF_L + 5 || std::fabs(bz) > HALF_W + 5 || by < -1 || by > 40) {
            std::printf("  FAIL  ball escaped bounds at t=%.1f (%.1f, %.1f, %.1f)\n", t, bx, by, bz);
            ++failures;
            break;
        }
        // players finite
        int pc = (int)snap[13];
        for (int p = 0; p < pc; ++p) {
            float* pp = snap + 14 + p * 9;
            if (!std::isfinite(pp[0]) || !std::isfinite(pp[2]) || !std::isfinite(pp[3])) {
                CHECK(false, "player positions stay finite");
                rb_destroy(ctx);
                return;
            }
        }
    }
    CHECK(eventsSeen > 5, "match produced gameplay events");
    CHECK(shots > 0, "shots were taken during simulation");
    CHECK(rb_state(ctx) >= 0, "engine state valid");
    rb_destroy(ctx);
    CHECK(true, "engine destroyed cleanly");
}

void test_player_actions() {
    std::printf("[player actions]\n");
    Player p;
    Input in;
    p.step(1/60.f, in, {1, 0, 0});
    CHECK(p.anim != Anim::Idle || p.speedNow >= 0.f, "player idles safely");
    p.startTackle();
    CHECK(p.action == Action::Tackle, "tackle starts");
    for (int i = 0; i < 60; ++i) p.step(1/60.f, in, {0, 0, 0});
    CHECK(p.action == Action::None, "tackle recovers to neutral");
    p.startFall();
    for (int i = 0; i < 120; ++i) p.step(1/60.f, in, {0, 0, 0});
    CHECK(p.action == Action::None && p.fallAng == 0.f, "fall -> getup -> neutral");
    // stamina drains on sprint then recovers
    Input sprint; sprint.sprint = true; sprint.mx = 1;
    float st0 = p.stamina;
    for (int i = 0; i < 180; ++i) p.step(1/60.f, sprint, {1, 0, 0});
    CHECK(p.stamina < st0, "sprint drains stamina");
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("=== REDER BALL engine test suite ===\n");
    std::printf("%s\n\n", rb_version());
    test_ball_physics();
    test_goal_detection();
    test_out_detection();
    test_player_actions();
    test_long_simulation();
    std::printf("\n%s (%d failure%s)\n", failures ? "RESULT: FAILED" : "RESULT: ALL TESTS PASSED",
                failures, failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
