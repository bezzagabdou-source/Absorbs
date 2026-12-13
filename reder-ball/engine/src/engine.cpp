#include "reder/engine.h"
#include "reder/match.h"
#include <cstring>
#include <vector>

using namespace reder;

namespace {
struct Context {
    Match match;
    Input input;
    int controlled = 1;
};
} // namespace

extern "C" {

void* rb_create(void) { return new Context(); }
void  rb_destroy(void* ctx) { delete static_cast<Context*>(ctx); }

void rb_reset(void* ctx, int teamA, int teamB) {
    static_cast<Context*>(ctx)->match.reset(teamA, teamB);
}

void rb_step(void* ctx, float dt) {
    Context* c = static_cast<Context*>(ctx);
    Input inputs[10];
    if (c->controlled >= 0 && c->controlled < 10) inputs[c->controlled] = c->input;
    c->match.step(dt, inputs, c->controlled);
}

void rb_set_input(void* ctx, float mx, float my, int shoot, float power,
                  int passBtn, int skillBtn, int tackleBtn, int sprintBtn) {
    Input& in = static_cast<Context*>(ctx)->input;
    // clamp joystick
    float m = std::sqrt(mx * mx + my * my);
    if (m > 1.f) { mx /= m; my /= m; }
    in.mx = mx; in.my = my;
    in.shoot = shoot != 0;
    in.power = power;
    in.pass = passBtn != 0;
    in.skill = skillBtn != 0;
    in.tackle = tackleBtn != 0;
    in.sprint = sprintBtn != 0;
}

void rb_set_controlled(void* ctx, int playerIndex) {
    static_cast<Context*>(ctx)->controlled = playerIndex;
}

// Snapshot layout (floats):
// [0] scoreA  [1] scoreB  [2] clock  [3] state  [4] half  [5] ballX [6] ballY [7] ballZ
// [8] ballVX [9] ballVY [10] ballVZ [11] controlled [12] netShake [13] playerCount
// then playerCount * 9: x,y,z,facing,anim,animPhase,team,keeper,action
int rb_pack_snapshot(void* ctx, float* out, int cap) {
    Context* c = static_cast<Context*>(ctx);
    const Match& m = c->match;
    const Ball& b = m.ball();
    const auto& ps = m.players();
    int need = 14 + (int)ps.size() * 9;
    if (cap < need) return -need;
    float* p = out;
    *p++ = (float)m.score(0);
    *p++ = (float)m.score(1);
    *p++ = m.clock();
    *p++ = (float)(int)m.state();
    *p++ = (float)m.half();
    *p++ = b.pos.x; *p++ = b.pos.y; *p++ = b.pos.z;
    *p++ = b.vel.x; *p++ = b.vel.y; *p++ = b.vel.z;
    *p++ = (float)c->controlled;
    *p++ = b.netShake;
    *p++ = (float)ps.size();
    for (const auto& pl : ps) {
        *p++ = pl.pos.x; *p++ = pl.pos.y; *p++ = pl.pos.z;
        *p++ = pl.facing;
        *p++ = (float)(int)pl.anim;
        *p++ = pl.animPhase;
        *p++ = (float)pl.team;
        *p++ = pl.keeper ? 1.f : 0.f;
        *p++ = (float)(int)pl.action;
    }
    return need;
}

int rb_poll_events(void* ctx, int* outTypes, int* outTeams, int* outPlayers,
                   float* outPowers, int cap) {
    Context* c = static_cast<Context*>(ctx);
    auto evs = c->match.drainEvents();
    int n = 0;
    for (const auto& e : evs) {
        if (n >= cap) break;
        outTypes[n] = (int)e.type;
        outTeams[n] = e.team;
        outPlayers[n] = e.player;
        if (outPowers) outPowers[n] = e.power;
        ++n;
    }
    return n;
}

float rb_score_a(void* ctx) { return (float)static_cast<Context*>(ctx)->match.score(0); }
float rb_score_b(void* ctx) { return (float)static_cast<Context*>(ctx)->match.score(1); }
float rb_clock(void* ctx)  { return static_cast<Context*>(ctx)->match.clock(); }
int   rb_state(void* ctx)  { return (int)static_cast<Context*>(ctx)->match.state(); }
const char* rb_version(void) { return "REDER BALL engine 1.0.0"; }

} // extern "C"
