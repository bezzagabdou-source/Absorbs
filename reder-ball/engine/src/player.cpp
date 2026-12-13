#include "reder/player.h"

namespace reder {

void Player::startKick(float /*power*/) {
    if (action == Action::Fall || action == Action::GetUp) return;
    action = Action::Kick;
    actionT = 0.34f;
    kickCooldown = 0.30f;
    anim = Anim::Kick;
}

void Player::startTackle() {
    if (!canAct() || action == Action::Kick) return;
    action = Action::Tackle;
    actionT = 0.55f;
    anim = Anim::Tackle;
}

void Player::startFall() {
    action = Action::Fall;
    actionT = 0.85f;
    anim = Anim::Fall;
    fallAng = 0.f;
    // knock some velocity out of the player
    vel *= 0.35f;
}

void Player::startCelebrate() {
    action = Action::Celebrate;
    actionT = 2.6f;
    anim = Anim::Celebrate;
    fallAng = 0.f;
}

void Player::startSave() {
    action = Action::Save;
    actionT = 0.55f;
    anim = Anim::Save;
}

void Player::startSkill() {
    if (!canAct()) return;
    action = Action::Skill;
    actionT = 0.5f;
    skillT = 0.5f;
    anim = Anim::Dribble;
}

void Player::step(float dt, const Input& in, const Vec3& worldMove) {
    if (dt <= 0.f) return;
    kickCooldown = std::max(0.f, kickCooldown - dt);
    skillT = std::max(0.f, skillT - dt);

    // --- action timers / state machine ---
    if (actionT > 0.f) {
        actionT -= dt;
        switch (action) {
            case Action::Fall: {
                // body rotates to ground then holds
                fallAng = moveToward(fallAng, 1.45f, dt * 5.5f);
                vel *= std::max(0.f, 1.f - 6.f * dt);
                if (actionT <= 0.f) { action = Action::GetUp; actionT = 0.55f; anim = Anim::GetUp; }
                break;
            }
            case Action::GetUp: {
                fallAng = moveToward(fallAng, 0.f, dt * 4.5f);
                if (actionT <= 0.f) { action = Action::None; fallAng = 0.f; anim = Anim::Idle; }
                break;
            }
            case Action::Celebrate: {
                if (actionT <= 0.f) { action = Action::None; anim = Anim::Idle; }
                break;
            }
            case Action::Save:
            case Action::Tackle:
            case Action::Kick:
            case Action::Skill: {
                if (actionT <= 0.f) { action = Action::None; anim = Anim::Idle; }
                break;
            }
            default: break;
        }
    }

    bool falling = (action == Action::Fall || action == Action::GetUp);
    bool celebrating = (action == Action::Celebrate);

    // --- locomotion ---
    Vec3 wish = worldMove;
    float wishMag = clampf(wish.flatLen(), 0.f, 1.f);
    if (falling || celebrating) wishMag = 0.f;
    if (action == Action::Tackle) wishMag *= 0.4f;
    if (action == Action::Kick) wishMag *= 0.55f;

    // stamina: sprint drains, else recovers
    bool wantSprint = in.sprint && wishMag > 0.1f && stamina > 0.05f && !falling;
    if (wantSprint) stamina = std::max(0.f, stamina - 0.14f * dt);
    else stamina = std::min(1.f, stamina + 0.09f * dt);

    float target = (wantSprint ? sprintSpeed : maxSpeed) * wishMag *
                   (0.75f + 0.25f * stamina);
    Vec3 dir = wish.flat().normalized();
    Vec3 targetVel = dir * target;

    float a = accel * dt;
    vel.x = moveToward(vel.x, targetVel.x, a);
    vel.z = moveToward(vel.z, targetVel.z, a);
    vel.y = 0.f;
    pos += vel * dt;

    // facing: toward movement, or toward ball-ish hold; skill keeps facing
    float sp = vel.flatLen();
    speedNow = sp;
    if (action != Action::Skill && sp > 0.4f) {
        float want = std::atan2(vel.z, vel.x);
        facing = turnToward(facing, want, dt * 9.f);
    } else if (wishMag > 0.1f) {
        float want = std::atan2(dir.z, dir.x);
        facing = turnToward(facing, want, dt * 9.f);
    }

    // --- animation selection ---
    if (!falling && !celebrating) {
        if (action == Action::Kick) anim = Anim::Kick;
        else if (action == Action::Tackle) anim = Anim::Tackle;
        else if (action == Action::Skill) anim = Anim::Dribble;
        else if (action == Action::Save) anim = Anim::Save;
        else if (sp > sprintSpeed * 0.82f) anim = Anim::Sprint;
        else if (sp > 0.6f) anim = Anim::Run;
        else anim = Anim::Idle;
    }

    // stride phase advances with distance travelled (foot planting looks grounded)
    float strideRate = keeper ? 6.f : 9.f;
    if (anim == Anim::Idle) animPhase += dt * 1.6f;
    else animPhase += dt * strideRate * (0.5f + sp / std::max(1.f, sprintSpeed));
}

} // namespace reder
