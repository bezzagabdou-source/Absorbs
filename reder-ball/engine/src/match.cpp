#include "reder/match.h"
#include <cstdlib>
#include <cmath>

namespace reder {

void TeamAI::base(int team, int slot, Vec3& out) {
    // team 0 attacks +x, team 1 attacks -x. dir = attack direction sign.
    float dir = (team == 0) ? 1.f : -1.f;
    float x0 = -dir; // placeholder
    (void)x0;
    struct F { float x, z; };
    static const F formation[5] = {
        {-27.5f, 0.f},   // keeper
        {-16.f, -7.5f},  // defender left
        {-16.f, 7.5f},   // defender right
        {-6.f, -4.f},    // mid
        {-6.f, 6.f}      // striker-ish
    };
    F f = formation[slot];
    out.x = f.x * -dir; // mirror: slot x negative meaning own half for team0
    out.z = f.z;
    // convert: for team 0 own half is negative x already; formation x are "own half" values with dir applied:
    out.x = f.x * (team == 0 ? 1.f : -1.f);
}

Match::Match() { reset(0, 1); }

void Match::push(Ev t, int team, int player, float power) {
    events_.push_back(GameEvent{t, team, player, power});
}

std::vector<GameEvent> Match::drainEvents() {
    std::vector<GameEvent> out;
    out.swap(events_);
    return out;
}

void Match::debugPlaceBall(const Vec3& p, const Vec3& v) {
    ball_.reset(p);
    ball_.vel = v;
}

void Match::reset(int teamA, int teamB) {
    (void)teamA; (void)teamB;
    players_.assign(10, Player{});
    for (int t = 0; t < 2; ++t) {
        for (int s = 0; s < 5; ++s) {
            Player& p = players_[t * 5 + s];
            p.team = t; p.slot = s; p.keeper = (s == 0);
            p.number = (s == 0) ? 1 : (s * 2 + 7);
            if (s == 0) { p.maxSpeed = 6.0f; p.sprintSpeed = 7.4f; }
            Vec3 base; TeamAI::base(t, s, base);
            p.pos = base;
            p.facing = (t == 0) ? 0.f : 3.14159265f;
        }
    }
    score_[0] = score_[1] = 0;
    clock_ = 0.f; half_ = 1;
    state_ = GameState::Kickoff; stateT_ = 0.f;
    kickoffTeam_ = 0; lastTouchTeam_ = 0; lastTouchPlayer_ = 1;
    controlled_ = 1;
    events_.clear();
    kickoff(0);
}

void Match::kickoff(int team) {
    Vec3 spot{0.f, 0.11f, 0.f};
    ball_.reset(spot);
    // put kickoff team's striker on the ball, others in positions
    for (auto& p : players_) {
        Vec3 base; TeamAI::base(p.team, p.slot, base);
        p.pos = base;
        p.vel = {0, 0, 0};
        p.action = Action::None; p.actionT = 0.f; p.fallAng = 0.f;
        p.anim = Anim::Idle;
    }
    int striker = team * 5 + 4;
    players_[striker].pos = {-0.9f, 0.f, 0.f};
    players_[team * 5 + 3].pos = {-3.5f, 0.f, 2.5f};
    state_ = GameState::Kickoff;
    stateT_ = 1.2f;
    push(Ev::Kickoff, team, striker);
}

int Match::nearestToBall(int team, int exclude) const {
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < 10; ++i) {
        const Player& p = players_[i];
        if (p.team != team || i == exclude || p.keeper) continue;
        float d = (p.pos - ball_.pos).flatLenSq();
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

int Match::nearestOpponent(int team, const Vec3& p, int exclude) const {
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < 10; ++i) {
        const Player& q = players_[i];
        if (q.team == team || i == exclude) continue;
        float d = (q.pos - p).flatLenSq();
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

Vec3 Match::goalCenter(int attackTeam) const {
    float x = (attackTeam == 0) ? HALF_L : -HALF_L;
    return {x, 0.f, 0.f};
}

void Match::resolvePlayerCollisions() {
    for (int i = 0; i < 10; ++i) {
        for (int j = i + 1; j < 10; ++j) {
            Player& a = players_[i]; Player& b = players_[j];
            Vec3 d = b.pos - a.pos; d.y = 0;
            float dist = d.len();
            float minD = a.radius + b.radius;
            if (dist < minD && dist > 1e-4f) {
                Vec3 n = d / dist;
                float push = (minD - dist) * 0.5f;
                if (a.action != Action::Fall) a.pos -= n * push;
                if (b.action != Action::Fall) b.pos += n * push;
                // hard body contact at speed: bump, occasionally tumble on strong slide contact
                float relSpeed = (a.vel - b.vel).flatLen();
                if (relSpeed > 7.f && (a.action == Action::Tackle || b.action == Action::Tackle)) {
                    Player* victim = (a.action == Action::Tackle) ? &b : &a;
                    Player* tackler = (a.action == Action::Tackle) ? &a : &b;
                    if (victim->action != Action::Fall && victim->canAct()) {
                        victim->startFall();
                        tackler->vel *= 0.5f;
                    }
                }
            }
        }
    }
}

void Match::keeperLogic(float dt) {
    for (int t = 0; t < 2; ++t) {
        Player& gk = players_[t * 5];
        if (gk.busy()) continue;
        float ownX = (t == 0) ? -HALF_L + 1.1f : HALF_L - 1.1f;
        // track ball z, stay on line, come out if ball close
        float zTarget = clampf(ball_.pos.z * 0.75f, -GOAL_HALF_W + 0.4f, GOAL_HALF_W - 0.4f);
        float distToOwn = std::fabs(ball_.pos.x - ownX);
        float xTarget = ownX;
        if (distToOwn < 7.f && std::fabs(ball_.pos.x) > std::fabs(ownX) - 7.f) {
            xTarget = ownX + ((t == 0) ? 1.f : -1.f) * clampf(6.f - distToOwn, 0.f, 4.5f);
        }
        Vec3 want{xTarget, 0.f, zTarget};
        Vec3 d = want - gk.pos;
        Input gi; // keeper never "sprints"
        gi.mx = clampf(d.x, -1, 1); gi.my = clampf(d.z, -1, 1);
        float mag = d.flatLen();
        if (mag > 0.15f) { gi.mx /= std::max(1.f, mag); gi.my /= std::max(1.f, mag); }
        Vec3 wm{gi.mx, 0.f, gi.my};
        gk.step(dt, gi, wm);

        // keeper save: dive at ball if it's moving toward his goal & within reach
        Vec3 ownGoal{(t == 0) ? -HALF_L : HALF_L, 0.f, 0.f};
        float dGoal = (gk.pos - ball_.pos).flatLen();
        bool ballComing = ((t == 0) ? ball_.vel.x < -2.f : ball_.vel.x > 2.f);
        if (dGoal < 2.6f && ballComing && gk.canAct() && ball_.pos.y < 2.4f) {
            gk.startSave();
            // strong hand: deflect ball away from goal
            Vec3 away = (ball_.pos - ownGoal).normalized();
            Vec3 impulse = away * (5.5f + rand01() * 3.f);
            impulse.y = 2.5f + rand01() * 2.f;
            impulse.z += (rand01() - 0.5f) * 4.f;
            ball_.kick(impulse, Vec3{(rand01() - .5f) * 8, (rand01() - .5f) * 8, (rand01() - .5f) * 8}, 0.7f);
            lastTouchTeam_ = t; lastTouchPlayer_ = t * 5;
            push(Ev::Save, t, t * 5, 0.8f);
            eventCd_ = 0.6f;
        }
    }
}

void Match::playerBallInteractions(float dt, const Input inputs[10]) {
    Ball& b = ball_;
    float prevX = b.pos.x, prevZ = b.pos.z;

    for (int i = 0; i < 10; ++i) {
        Player& p = players_[i];
        const Input& in = inputs[i];
        Vec3 toBall = b.pos - p.pos; toBall.y = 0;
        float d = toBall.len();
        float reach = p.radius + b.radius + 0.55f;

        if (d < reach && p.kickCooldown <= 0.f && !p.busy()) {
            bool ownHalfRule = true; (void)ownHalfRule;
            // ---- SHOOT ----
            if (in.shoot && in.power > 0.12f && state_ == GameState::Play) {
                Vec3 target = goalCenter(p.team);
                // aim: blend facing with goal direction, lateral input bends the shot
                float aimZ = clampf(in.my, -1.f, 1.f) * (GOAL_HALF_W - 0.35f);
                target.z = aimZ;
                Vec3 dir = (target - b.pos);
                dir.y = 0.f;
                dir = dir.normalized();
                // lift: power gives height, close range keeps it lower
                float power = clampf(in.power, 0.15f, 1.f);
                float distGoal = (target - b.pos).flatLen();
                float lift = clampf(0.35f + power * 1.5f - distGoal * 0.02f, 0.15f, 1.7f);
                Vec3 vel = dir * (14.f + power * 17.f);
                vel.y = lift * (6.f + power * 6.f);
                // spin from lateral input => curling shots (Magnus in ball.cpp)
                Vec3 spin{0.f, 0.f, 0.f};
                spin.y = -in.my * (6.f + power * 9.f) * ((p.team == 0) ? 1.f : -1.f);
                b.kick(vel, spin, power);
                p.startKick(power);
                lastTouchTeam_ = p.team; lastTouchPlayer_ = i;
                if (eventCd_ <= 0.f) {
                    push(Ev::Shot, p.team, i, power);
                    eventCd_ = 0.35f;
                }
                continue;
            }
            // ---- PASS ----
            if (in.pass && state_ == GameState::Play) {
                int best = -1; float bestScore = -1e9f;
                Vec3 fwd{std::cos(p.facing), 0.f, std::sin(p.facing)};
                for (int j = 0; j < 10; ++j) {
                    if (j == i || players_[j].team != p.team) continue;
                    Vec3 dvec = players_[j].pos - p.pos; dvec.y = 0;
                    float dist = dvec.len();
                    if (dist < 1.5f || dist > 34.f) continue;
                    float align = dvec.normalized().dot(fwd);
                    float score = align * 3.f - dist * 0.05f;
                    if (score > bestScore) { bestScore = score; best = j; }
                }
                if (best >= 0) {
                    Vec3 aim = players_[best].pos + players_[best].vel * 0.35f;
                    Vec3 dir = (aim - b.pos); dir.y = 0; dir = dir.normalized();
                    float dist = (aim - b.pos).flatLen();
                    float speed = clampf(9.f + dist * 0.55f, 9.f, 22.f);
                    Vec3 vel = dir * speed;
                    vel.y = (dist > 14.f) ? 3.2f : 0.6f; // lofted through-ball if far
                    b.kick(vel, Vec3{0, 0, 0}, 0.4f);
                    p.startKick(0.4f);
                    lastTouchTeam_ = p.team; lastTouchPlayer_ = best;
                    passCd_ = 0.4f;
                }
                continue;
            }
            // ---- SKILL (step-over / roulette) ----
            if (in.skill && state_ == GameState::Play) {
                p.startSkill();
                // knock the ball past the opponent with a feint touch
                Vec3 fwd{std::cos(p.facing), 0.f, std::sin(p.facing)};
                b.kick(fwd * 6.5f + Vec3{0, 0.8f, 0}, Vec3{0, 9.f, 0}, 0.5f);
                lastTouchTeam_ = p.team; lastTouchPlayer_ = i;
                if (eventCd_ <= 0.f) { push(Ev::Skill, p.team, i, 0.5f); eventCd_ = 0.5f; }
                continue;
            }
            // ---- TACKLE / steal ----
            if (in.tackle && p.canAct() && p.action != Action::Kick) {
                p.startTackle();
                int opp = nearestOpponent(p.team, b.pos, i);
                bool ownsBall = (lastTouchTeam_ != p.team);
                if (d < reach * 0.85f && (ownsBall || opp >= 0)) {
                    // successful poke
                    Vec3 fwd{std::cos(p.facing), 0.f, std::sin(p.facing)};
                    b.kick(fwd * 7.f + Vec3{(rand01() - .5f) * 2.f, 1.2f, (rand01() - .5f) * 2.f},
                           Vec3{0, 0, 0}, 0.5f);
                    lastTouchTeam_ = p.team; lastTouchPlayer_ = i;
                    if (eventCd_ <= 0.f) { push(Ev::Tackle, p.team, i, 0.6f); eventCd_ = 0.45f; }
                    // victim tumbles
                    if (opp >= 0 && (players_[opp].pos - p.pos).flatLen() < 1.6f &&
                        players_[opp].canAct()) {
                        players_[opp].startFall();
                        // tackle from behind = foul
                        Vec3 oppFwd{std::cos(players_[opp].facing), 0, std::sin(players_[opp].facing)};
                        Vec3 toOpp = (players_[opp].pos - p.pos).normalized();
                        if (oppFwd.dot(toOpp) > 0.55f && eventCd_ <= 0.f) {
                            push(Ev::Foul, p.team, i, 0.5f);
                            state_ = GameState::Foul; stateT_ = 1.1f;
                            b.vel *= 0.1f;
                        }
                    }
                }
                continue;
            }
        }

        // ---- dribble: soft ball guidance when running with it ----
        if (d < reach && !p.busy() && p.kickCooldown <= 0.f &&
            state_ == GameState::Play && !in.shoot && !in.pass && !in.tackle) {
            Vec3 fwd{std::cos(p.facing), 0.f, std::sin(p.facing)};
            float ahead = toBall.normalized().dot(fwd);
            if (ahead > 0.25f && b.vel.flatLen() < p.speedNow + 6.f) {
                // ball stays glued slightly ahead of the feet
                Vec3 targetPos = p.pos + fwd * (p.radius + b.radius + 0.32f);
                targetPos.y = b.radius;
                Vec3 corr = (targetPos - b.pos);
                b.vel += corr * (9.f * dt);
                b.vel *= std::max(0.f, 1.f - 1.4f * dt);
                lastTouchTeam_ = p.team; lastTouchPlayer_ = i;
            }
        }
    }

    keeperLogic(dt);
    resolvePlayerCollisions();

    // integrate ball
    b.step(dt);
    checkBounds(prevX, prevZ);
}

void Match::checkBounds(float prevX, float prevZ) {
    Ball& b = ball_;

    // ---- GOAL detection ----
    if (state_ == GameState::Play) {
        for (int t = 0; t < 2; ++t) {
            float lineX = (t == 0) ? -HALF_L : HALF_L; // goal of team t
            bool crossed = (prevX - lineX) * (b.pos.x - lineX) < 0.f;
            if (!crossed) continue;
            bool insideMouth = std::fabs(b.pos.z) < GOAL_HALF_W - POST_R &&
                               b.pos.y < GOAL_HEIGHT;
            bool wasPrevInside = std::fabs(prevZ) < GOAL_HALF_W;
            if (insideMouth && wasPrevInside) {
                // GOAL against team t
                int scorer = lastTouchTeam_ == 1 - t ? lastTouchPlayer_ : (1 - t) * 5 + 4;
                if (lastTouchTeam_ == t) scorer = t * 5 + 4; // own goal
                score_[1 - t]++;
                b.inNet = true;
                b.netShake = 1.f;
                b.vel *= 0.25f;
                state_ = GameState::Goal; stateT_ = 3.4f;
                push(Ev::Goal, 1 - t, scorer, b.lastKickPower);
                for (auto& p : players_) {
                    if (p.team == 1 - t && !p.keeper) p.startCelebrate();
                    else if (p.team == t) { p.action = Action::None; p.anim = Anim::Idle; }
                }
                kickoffTeam_ = t;
                return;
            }
            // hit the woodwork
            bool hitPost = std::fabs(std::fabs(b.pos.z) - GOAL_HALF_W) < 0.14f &&
                           b.pos.y < GOAL_HEIGHT + 0.1f;
            if (hitPost && eventCd_ <= 0.f) {
                push(Ev::Post, 1 - t, lastTouchPlayer_, 0.7f);
                eventCd_ = 0.8f;
                b.vel.z = (b.pos.z > 0 ? 1.f : -1.f) * std::fabs(b.vel.z) * 0.7f;
                b.vel.x *= -0.6f;
            }
        }
    }

    // ---- net containment (stop ball inside goal box) ----
    for (int t = 0; t < 2; ++t) {
        float goalX = (t == 0) ? -HALF_L : HALF_L;
        float depth = 1.6f;
        bool inX = (t == 0) ? (b.pos.x < goalX && b.pos.x > goalX - depth)
                            : (b.pos.x > goalX && b.pos.x < goalX + depth);
        if (inX && std::fabs(b.pos.z) < GOAL_HALF_W && b.pos.y < GOAL_HEIGHT) {
            if (state_ != GameState::Goal) {
                // ball resting in net without goal state (post-goal rolls) -> keep
            }
            b.pos.x = clampf(b.pos.x, goalX - depth + 0.1f,
                             t == 0 ? goalX - 0.05f : goalX + depth - 0.1f);
            if (t == 0 && b.pos.x > goalX) b.pos.x = goalX - 0.05f;
            if (t == 1 && b.pos.x < goalX) b.pos.x = goalX + 0.05f;
            b.vel *= 0.86f;
        }
    }

    // ---- OUT detection (only during play) ----
    if (state_ != GameState::Play) return;
    bool out = false;
    Ev why = Ev::Out;
    float newX = b.pos.x, newZ = b.pos.z;
    if (std::fabs(newZ) > HALF_W + 0.4f) out = true;
    if (std::fabs(newX) > HALF_L + 0.4f) out = true; // behind goal lines (non-goal)
    if (std::fabs(newX) > HALF_L && std::fabs(newZ) >= GOAL_HALF_W) out = true;
    if (out) {
        // restart: place ball just inside, give to opposing team of last touch
        float clampedX = clampf(newX, -HALF_L + 0.5f, HALF_L - 0.5f);
        float clampedZ = clampf(newZ, -HALF_W + 0.5f, HALF_W - 0.5f);
        b.reset({clampedX, b.radius, clampedZ});
        int restartTeam = 1 - lastTouchTeam_;
        int n = nearestToBall(restartTeam);
        if (n >= 0) {
            Vec3 away = (players_[n].pos - b.pos).normalized();
            players_[n].pos = b.pos + away * -1.1f; // stand over the ball
        }
        state_ = GameState::Out; stateT_ = 0.9f;
        push(why, restartTeam, n, 0.f);
        eventCd_ = 0.5f;
    }
}

void Match::updateAI(float /*dt*/, Input inputs[10]) {
    // choose AI targets: team's closest field player to ball chases (unless user controls one)
    int chaser[2];
    for (int t = 0; t < 2; ++t) {
        chaser[t] = nearestToBall(t);
        if (chaser[t] == controlled_ && controlled_ >= 0 && players_[controlled_].team == t) {
            chaser[t] = nearestToBall(t, controlled_);
        }
    }

    for (int i = 0; i < 10; ++i) {
        if (i == controlled_) continue;
        Player& p = players_[i];
        Input in = inputs[i]; // mostly empty; AI fills it
        if (p.busy()) { inputs[i] = in; continue; } // animation timers run in main loop

        Vec3 target;
        bool isChaser = (i == chaser[p.team]);

        if (p.keeper) { inputs[i] = in; continue; } // stepped in keeperLogic

        if (isChaser) {
            // predict ball position
            Vec3 pred = ball_.pos + ball_.vel * 0.22f;
            target = pred;
            // AI decision with the ball
            float dBall = (p.pos - ball_.pos).flatLen();
            if (dBall < 1.1f && p.kickCooldown <= 0.f && state_ == GameState::Play) {
                Vec3 goal = goalCenter(p.team);
                float dGoal = (goal - p.pos).flatLen();
                float oppDist = 1e9f;
                int opp = nearestOpponent(p.team, p.pos);
                if (opp >= 0) oppDist = (players_[opp].pos - p.pos).flatLen();

                bool shootNow = (dGoal < 16.f && (oppDist < 2.2f || rand01() < 0.02f)) ||
                                (dGoal < 9.f && rand01() < 0.08f);
                if (shootNow) {
                    in.shoot = true;
                    in.power = clampf(0.55f + difficulty_ * 0.4f + (rand01() * 0.15f), 0.f, 1.f);
                    in.my = (rand01() - 0.5f) * 1.4f;
                    inputs[i] = in;
                    continue;
                }
                bool passNow = oppDist < 2.6f && rand01() < 0.05f;
                if (passNow) { in.pass = true; }
                bool skillNow = oppDist < 2.0f && oppDist > 1.1f && rand01() < 0.03f;
                if (skillNow) { in.skill = true; }
            }
        } else {
            // positional play: formation shifts toward ball
            Vec3 base; TeamAI::base(p.team, p.slot, base);
            Vec3 ballShift = (ball_.pos - Vec3{0, 0, 0});
            target = base + Vec3{ballShift.x * 0.42f, 0.f, ballShift.z * 0.30f};
            // strikers push up when own team attacks
            float attackX = (p.team == 0) ? clampf(ball_.pos.x, -HALF_L, HALF_L)
                                          : clampf(ball_.pos.x, -HALF_L, HALF_L);
            target.x += (attackX - target.x) * 0.18f;
            // mark nearest opponent loosely for defenders
            if (p.slot <= 2) {
                int opp = nearestOpponent(p.team, p.pos);
                if (opp >= 0) {
                    Vec3 od = (players_[opp].pos - goalCenter(p.team)).normalized();
                    Vec3 mark = players_[opp].pos + od * 1.6f;
                    target = Vec3::lerp(target, mark, 0.35f);
                }
            }
        }

        Vec3 want = target - p.pos; want.y = 0;
        float dist = want.len();
        float mag = clampf(dist / 2.2f, 0.f, 1.f);
        if (mag > 0.f) { want = want / dist * mag; }
        in.mx = want.x; in.my = want.z;
        in.sprint = (dist > 6.f);
        in.tackle = false;
        // AI tackle: when very close to opponent carrying ball
        if (isChaser && ball_.vel.flatLen() < 9.f) {
            int opp = nearestOpponent(p.team, p.pos);
            if (opp >= 0 && (players_[opp].pos - p.pos).flatLen() < 1.5f && rand01() < 0.06f) {
                in.tackle = true;
            }
        }
        inputs[i] = in;
    }
}

void Match::step(float dt, const Input inputs[10], int controlled) {
    if (dt <= 0.f) return;
    if (dt > 0.05f) dt = 0.05f;
    controlled_ = controlled;
    eventCd_ = std::max(0.f, eventCd_ - dt);
    passCd_ = std::max(0.f, passCd_ - dt);

    // state timers
    if (state_ == GameState::Kickoff) {
        stateT_ -= dt;
        if (stateT_ <= 0.f) state_ = GameState::Play;
    } else if (state_ == GameState::Goal) {
        stateT_ -= dt;
        if (stateT_ <= 0.f) kickoff(kickoffTeam_);
    } else if (state_ == GameState::Out || state_ == GameState::Foul) {
        stateT_ -= dt;
        if (stateT_ <= 0.f) state_ = GameState::Play;
    } else if (state_ == GameState::Halftime) {
        stateT_ -= dt;
        if (stateT_ <= 0.f) { half_ = 2; kickoff(1); }
    } else if (state_ == GameState::Finished) {
        return;
    }

    bool playing = (state_ == GameState::Play);

    // clock
    if (playing) {
        clock_ += dt;
        float halfLen = 150.f; // 2 x 2.5 min street match
        if (half_ == 1 && clock_ >= halfLen) {
            state_ = GameState::Halftime; stateT_ = 2.2f;
            push(Ev::Halftime, -1, -1, 0.f);
            clock_ = halfLen;
        } else if (half_ == 2 && clock_ >= halfLen * 2) {
            state_ = GameState::Finished;
            push(Ev::Fulltime, -1, -1, 0.f);
            return;
        }
    }

    // controlled player uses real input; others AI
    Input eff[10];
    for (int i = 0; i < 10; ++i) if (inputs) eff[i] = inputs[i];

    updateAI(dt, eff);

    // step all field players (keepers are stepped inside keeperLogic)
    for (int i = 0; i < 10; ++i) {
        Player& p = players_[i];
        if (p.keeper) continue;
        Input in = eff[i];
        Vec3 wm{in.mx, 0.f, in.my};
        if (wm.flatLen() > 1.f) wm = wm.normalized();
        // during dead ball, freeze user input movement a bit
        if (!playing && i == controlled_) { in.mx = in.my = 0; wm = {0, 0, 0}; }
        p.step(dt, in, wm);
    }

    // keep players inside pitch bounds
    for (auto& p : players_) {
        float margin = p.keeper ? 2.0f : 0.6f;
        p.pos.x = clampf(p.pos.x, -HALF_L - margin, HALF_L + margin);
        p.pos.z = clampf(p.pos.z, -HALF_W - margin, HALF_W + margin);
    }

    playerBallInteractions(dt, eff);
}

} // namespace reder
