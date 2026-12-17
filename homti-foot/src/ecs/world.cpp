#include "ecs/world.hpp"

namespace homti::ecs {

const char* animStateName(AnimState s) {
    switch (s) {
        case AnimState::Idle:
            return "idle";
        case AnimState::Walk:
            return "walk";
        case AnimState::Jog:
            return "jog";
        case AnimState::Sprint:
            return "sprint";
        case AnimState::Dribble:
            return "dribble";
        case AnimState::Kick:
            return "kick";
        case AnimState::Tackle:
            return "tackle";
        case AnimState::Fall:
            return "fall";
        case AnimState::Celebrate:
            return "celebrate";
        case AnimState::KeeperDive:
            return "keeper_dive";
        case AnimState::Count:
            break;
    }
    return "unknown";
}

const char* eventTypeName(EventType t) {
    switch (t) {
        case EventType::None:
            return "none";
        case EventType::BallKick:
            return "ball_kick";
        case EventType::BallBounce:
            return "ball_bounce";
        case EventType::BallHitObject:
            return "ball_hit_object";
        case EventType::BallLost:
            return "ball_lost";
        case EventType::BallRecovered:
            return "ball_recovered";
        case EventType::PlayerTackle:
            return "player_tackle";
        case EventType::PlayerFall:
            return "player_fall";
        case EventType::SprintStart:
            return "sprint_start";
        case EventType::SprintEnd:
            return "sprint_end";
        case EventType::GoalScored:
            return "goal_scored";
        case EventType::ShotSaved:
            return "shot_saved";
        case EventType::PassCompleted:
            return "pass_completed";
        case EventType::PassIntercepted:
            return "pass_intercepted";
        case EventType::FoulCalled:
            return "foul_called";
        case EventType::ArgumentStart:
            return "argument_start";
        case EventType::ArgumentEnd:
            return "argument_end";
        case EventType::CarPassStart:
            return "car_pass_start";
        case EventType::CarPassEnd:
            return "car_pass_end";
        case EventType::KidFetchStart:
            return "kid_fetch_start";
        case EventType::KidFetchEnd:
            return "kid_fetch_end";
        case EventType::WhistleStreet:
            return "whistle_street";
        case EventType::MatchStart:
            return "match_start";
        case EventType::MatchEnd:
            return "match_end";
        case EventType::MomentumShift:
            return "momentum_shift";
        case EventType::HighlightMarked:
            return "highlight_marked";
    }
    return "unknown";
}

} // namespace homti::ecs
