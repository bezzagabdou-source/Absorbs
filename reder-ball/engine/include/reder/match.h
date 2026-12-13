#pragma once
// REDER BALL — match simulation: pitch, rules, AI, ball control, events.
#include "ball.h"
#include "player.h"
#include <vector>

namespace reder {

// Pitch: street square. x = length [-HALF_L, HALF_L], z = width [-HALF_W, HALF_W]
constexpr float HALF_L = 32.f;
constexpr float HALF_W = 21.f;
constexpr float GOAL_HALF_W = 3.2f;   // goal mouth half-width (z)
constexpr float GOAL_HEIGHT = 2.25f;
constexpr float POST_R = 0.06f;

enum class GameState : int { Kickoff = 0, Play = 1, Goal = 2, Out = 3, Foul = 4,
                             Halftime = 5, Finished = 6 };

enum class Ev : int {
    None = 0, Kickoff = 1, Goal = 2, Shot = 3, Save = 4, Tackle = 5,
    Foul = 6, Out = 7, Post = 8, Halftime = 9, Fulltime = 10,
    Skill = 11, DribbleRun = 12, NearMiss = 13
};

struct GameEvent {
    Ev type = Ev::None;
    int team = -1;
    int player = -1;
    float power = 0.f;
};

struct TeamAI {
    // formation base positions (team 0 attacks +x, team 1 attacks -x)
    static void base(int team, int slot, Vec3& out);
};

class Match {
public:
    Match();
    void reset(int teamA, int teamB);

    // inputs: 10 players (team0 slots 0-4, team1 slots 0-4). controlled = index of user player.
    void step(float dt, const Input inputs[10], int controlled);
    std::vector<GameEvent> drainEvents();

    GameState state() const { return state_; }
    int score(int t) const { return score_[t]; }
    float clock() const { return clock_; }
    int half() const { return half_; }
    const Ball& ball() const { return ball_; }
    const std::vector<Player>& players() const { return players_; }
    Player& player(int i) { return players_[i]; }
    int controlledIndex() const { return controlled_; }

    // testing hooks
    void debugPlaceBall(const Vec3& p, const Vec3& v);

private:
    Ball ball_;
    std::vector<Player> players_;
    int score_[2] = {0, 0};
    float clock_ = 0.f;
    int half_ = 1;
    GameState state_ = GameState::Kickoff;
    float stateT_ = 0.f;          // timer inside non-play states
    float eventCd_ = 0.f;         // debounce between events
    int controlled_ = 0;
    int kickoffTeam_ = 0;
    int lastTouchTeam_ = 0;
    int lastTouchPlayer_ = -1;
    float passCd_ = 0.f;
    std::vector<GameEvent> events_;

    void push(Ev t, int team, int player, float power = 0.f);
    void kickoff(int team);
    void updateAI(float dt, Input inputs[10]);
    void playerBallInteractions(float dt, const Input inputs[10]);
    void keeperLogic(float dt);
    void resolvePlayerCollisions();
    void checkBounds(float prevX, float prevZ);
    int nearestToBall(int team, int exclude = -1) const;
    int nearestOpponent(int team, const Vec3& p, int exclude = -1) const;
    Vec3 goalCenter(int attackTeam) const;
    float difficulty_ = 0.62f; // AI reaction/aggression 0..1
};

} // namespace reder
