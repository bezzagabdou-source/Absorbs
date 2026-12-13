#pragma once
// REDER BALL — player: locomotion, stamina, actions (kick/tackle/fall/getup/celebrate/save),
// procedural animation phase for the renderer.
#include "vec3.h"

namespace reder {

enum class Anim : int {
    Idle = 0, Run = 1, Sprint = 2, Kick = 3, Tackle = 4,
    Fall = 5, GetUp = 6, Celebrate = 7, Save = 8, Dribble = 9, Pass = 10
};

struct Input {
    float mx = 0.f, my = 0.f;       // desired move direction (screen space, -1..1)
    bool shoot = false;             // hold to charge power
    float power = 0.f;              // 0..1 charged power
    bool pass = false;
    bool skill = false;             // trick: step-over / roulette
    bool tackle = false;
    bool sprint = false;
};

enum class Action : int { None = 0, Kick = 1, Tackle = 2, Fall = 3, GetUp = 4,
                          Celebrate = 5, Save = 6, Skill = 7 };

struct Player {
    Vec3 pos{0.f, 0.f, 0.f};
    Vec3 vel{0.f, 0.f, 0.f};
    float facing = 0.f;             // radians, 0 = +x
    float stamina = 1.f;            // 0..1
    int team = 0;                   // 0 | 1
    int slot = 0;                   // 0..4 inside team (0 = keeper)
    bool keeper = false;
    bool controlled = false;
    float radius = 0.42f;
    float height = 1.78f;

    Anim anim = Anim::Idle;
    float animPhase = 0.f;          // stride phase for renderer
    Action action = Action::None;
    float actionT = 0.f;            // remaining action time
    float kickCooldown = 0.f;       // ball-touch lock
    float skillT = 0.f;             // active trick window (dribble feint)
    float fallAng = 0.f;            // visual tilt while fallen
    int number = 7;
    float speedNow = 0.f;

    // config
    float maxSpeed = 6.4f;          // m/s jog
    float sprintSpeed = 8.6f;       // m/s
    float accel = 22.f;

    void step(float dt, const Input& in, const Vec3& worldMove);
    void startKick(float power);
    void startTackle();
    void startFall();
    void startCelebrate();
    void startSave();
    void startSkill();
    bool busy() const { return action == Action::Fall || action == Action::GetUp ||
                              action == Action::Celebrate || action == Action::Save; }
    bool canAct() const { return action == Action::None || action == Action::Kick ||
                                 action == Action::Skill; }
};

} // namespace reder
