// Homti Engine — ECS: structure-of-arrays world + event bus.
// Components live in parallel arrays sized once at world creation; systems run
// in an explicit order; simulation events (goal, bounce, tackle, …) are pushed
// into a fixed ring the presentation layer drains (brief §A and §BG).
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/hash.hpp"
#include "core/math.hpp"

namespace homti::ecs {

inline constexpr int kMaxEntities = 128;

using Entity = std::int32_t;
inline constexpr Entity kInvalidEntity = -1;

enum class Team : std::uint8_t { None = 0, Home, Away };

// ---------------------------------------------------------------------------
// Components (SoA)
// ---------------------------------------------------------------------------
struct TransformSoA {
    float px[kMaxEntities] = {};
    float py[kMaxEntities] = {};
    float pz[kMaxEntities] = {};
    float yaw[kMaxEntities] = {};    // radians, facing
    float prevPx[kMaxEntities] = {}; // previous tick, for interpolation
    float prevPy[kMaxEntities] = {};
    float prevPz[kMaxEntities] = {};
    float prevYaw[kMaxEntities] = {};
};

struct VelocitySoA {
    float vx[kMaxEntities] = {};
    float vy[kMaxEntities] = {};
    float vz[kMaxEntities] = {};
};

enum class BodyKind : std::uint8_t { None = 0, Capsule, Sphere, StaticBox };

struct BodySoA {
    BodyKind kind[kMaxEntities] = {};
    float radius[kMaxEntities] = {}; // capsule radius / sphere radius
    float height[kMaxEntities] = {}; // capsule total height (0 for sphere)
    float invMass[kMaxEntities] = {};
    float restitution[kMaxEntities] = {};
    std::uint8_t collides[kMaxEntities] = {}; // 0 = static scenery
    std::uint8_t awake[kMaxEntities] = {};
};

enum class AnimState : std::uint8_t {
    Idle = 0,
    Walk,
    Jog,
    Sprint,
    Dribble,
    Kick,
    Tackle,
    Fall,
    Celebrate,
    KeeperDive,
    Count,
};

const char* animStateName(AnimState s);

struct AnimSoA {
    AnimState state[kMaxEntities] = {};
    float stateTime[kMaxEntities] = {};
    float blend[kMaxEntities] = {}; // 0..1 cross-fade progress
    AnimState prevState[kMaxEntities] = {};
    float footPhase[kMaxEntities] = {}; // stride phase for foot IK / events
};

struct StaminaSoA {
    float value[kMaxEntities] = {}; // 0..100
    float max[kMaxEntities] = {};
    // latched exhaustion: set at staminaExhaustedAt, cleared at
    // staminaRecoveredAt, so the sprint never flickers on one threshold
    std::uint8_t exhausted[kMaxEntities] = {};
};

struct TeamSoA {
    Team team[kMaxEntities] = {};
    std::uint8_t isKeeper[kMaxEntities] = {};
    std::uint8_t isHuman[kMaxEntities] = {};
};

struct StatsSoA {
    // 0..99 street attributes (docs/GDD.md §7 / brief appendix C)
    std::uint8_t pace[kMaxEntities] = {};
    std::uint8_t dribbling[kMaxEntities] = {};
    std::uint8_t passing[kMaxEntities] = {};
    std::uint8_t shooting[kMaxEntities] = {};
    std::uint8_t tackling[kMaxEntities] = {};
    std::uint8_t keeping[kMaxEntities] = {};
    std::uint8_t streetIq[kMaxEntities] = {};
    std::uint8_t heart[kMaxEntities] = {};
};

// ---------------------------------------------------------------------------
// Events (simulation → presentation). Fixed ring, no allocation.
// ---------------------------------------------------------------------------
enum class EventType : std::uint8_t {
    None = 0,
    BallKick,
    BallBounce,
    BallHitObject,
    BallLost,
    BallRecovered,
    PlayerTackle,
    PlayerFall,
    SprintStart,
    SprintEnd,
    GoalScored,
    ShotSaved,
    PassCompleted,
    PassIntercepted,
    FoulCalled,
    ArgumentStart,
    ArgumentEnd,
    CarPassStart,
    CarPassEnd,
    KidFetchStart,
    KidFetchEnd,
    WhistleStreet,
    MatchStart,
    MatchEnd,
    MomentumShift,
    HighlightMarked,
};

const char* eventTypeName(EventType t);

struct Event {
    EventType type = EventType::None;
    std::int32_t a = -1; // entity id / team
    std::int32_t b = -1;
    float pos[3] = {0.f, 0.f, 0.f};
    float power = 0.0f;
    std::uint8_t surface = 0; // physics material index
    std::uint8_t flags = 0;
    float time = 0.0f; // sim time when emitted
};

template <typename T, std::size_t N>
class Ring {
public:
    bool push(const T& v) {
        if (count_ == N)
            return false; // full: oldest is dropped
        items_[(head_ + count_) % N] = v;
        ++count_;
        return true;
    }

    bool pop(T& out) {
        if (count_ == 0)
            return false;
        out = items_[head_];
        head_ = (head_ + 1) % N;
        --count_;
        return true;
    }

    std::size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }
    void clear() {
        head_ = 0;
        count_ = 0;
    }

private:
    T items_[N] = {};
    std::size_t head_ = 0;
    std::size_t count_ = 0;
};

// ---------------------------------------------------------------------------
// World
// ---------------------------------------------------------------------------
class World {
public:
    World() { clear(); }

    void clear() {
        count_ = 0;
        events_.clear();
        for (int i = 0; i < kMaxEntities; ++i) {
            alive_[i] = 0;
            transform_.prevPx[i] = transform_.prevPy[i] = transform_.prevPz[i] = 0.0f;
            transform_.prevYaw[i] = 0.0f;
        }
    }

    Entity create() {
        // first free slot: destroys recycle immediately and deterministically
        for (int idx = 0; idx < kMaxEntities; ++idx) {
            if (!alive_[idx]) {
                alive_[idx] = 1;
                const Entity e = static_cast<Entity>(idx);
                // zero this slot's components
                transform_.px[e] = transform_.py[e] = transform_.pz[e] = 0.0f;
                transform_.yaw[e] = 0.0f;
                transform_.prevPx[e] = transform_.prevPy[e] = transform_.prevPz[e] = 0.0f;
                transform_.prevYaw[e] = 0.0f;
                velocity_.vx[e] = velocity_.vy[e] = velocity_.vz[e] = 0.0f;
                body_.kind[e] = BodyKind::None;
                body_.collides[e] = 1;
                body_.awake[e] = 1;
                anim_.state[e] = AnimState::Idle;
                anim_.prevState[e] = AnimState::Idle;
                anim_.stateTime[e] = anim_.blend[e] = anim_.footPhase[e] = 0.0f;
                stamina_.value[e] = stamina_.max[e] = 100.0f;
                team_.team[e] = Team::None;
                team_.isKeeper[e] = team_.isHuman[e] = 0;
                stats_.pace[e] = stats_.dribbling[e] = stats_.passing[e] = 50;
                stats_.shooting[e] = stats_.tackling[e] = stats_.keeping[e] = 50;
                stats_.streetIq[e] = stats_.heart[e] = 50;
                ++count_;
                return e;
            }
        }
        return kInvalidEntity;
    }

    void destroy(Entity e) {
        if (!alive(e))
            return;
        alive_[e] = 0;
        if (count_ > 0)
            --count_;
    }

    bool alive(Entity e) const { return e >= 0 && e < kMaxEntities && alive_[e] != 0; }

    int count() const { return count_; }
    int capacity() const { return kMaxEntities; }

    /// Snapshot current transforms into prev* so the renderer can interpolate.
    void beginInterpolation() {
        for (int i = 0; i < kMaxEntities; ++i) {
            if (!alive_[i])
                continue;
            transform_.prevPx[i] = transform_.px[i];
            transform_.prevPy[i] = transform_.py[i];
            transform_.prevPz[i] = transform_.pz[i];
            transform_.prevYaw[i] = transform_.yaw[i];
        }
    }

    void emit(const Event& e) { events_.push(e); }

    int pollEvents(Event* out, int maxEvents) {
        int n = 0;
        Event e;
        while (n < maxEvents && events_.pop(e)) {
            out[n++] = e;
        }
        return n;
    }

    std::size_t pendingEvents() const { return events_.size(); }
    void clearEvents() { events_.clear(); }

    /// Deterministic hash of the whole simulation state (determinism tests).
    std::uint64_t stateHash() const {
        hash::Hasher h;
        h.updateValue(count_);
        for (int i = 0; i < kMaxEntities; ++i) {
            if (!alive_[i])
                continue;
            h.updateValue(alive_[i]);
            h.updateFloat(transform_.px[i]);
            h.updateFloat(transform_.py[i]);
            h.updateFloat(transform_.pz[i]);
            h.updateFloat(transform_.yaw[i]);
            h.updateFloat(velocity_.vx[i]);
            h.updateFloat(velocity_.vy[i]);
            h.updateFloat(velocity_.vz[i]);
            h.updateValue(anim_.state[i]);
            h.updateFloat(stamina_.value[i]);
            h.updateValue(team_.team[i]);
        }
        return h.value();
    }

    // component access
    TransformSoA& transform() { return transform_; }
    const TransformSoA& transform() const { return transform_; }
    VelocitySoA& velocity() { return velocity_; }
    const VelocitySoA& velocity() const { return velocity_; }
    BodySoA& body() { return body_; }
    const BodySoA& body() const { return body_; }
    AnimSoA& anim() { return anim_; }
    const AnimSoA& anim() const { return anim_; }
    StaminaSoA& stamina() { return stamina_; }
    const StaminaSoA& stamina() const { return stamina_; }
    TeamSoA& team() { return team_; }
    const TeamSoA& team() const { return team_; }
    StatsSoA& stats() { return stats_; }
    const StatsSoA& stats() const { return stats_; }

private:
    std::uint8_t alive_[kMaxEntities] = {};
    int count_ = 0;

    TransformSoA transform_{};
    VelocitySoA velocity_{};
    BodySoA body_{};
    AnimSoA anim_{};
    StaminaSoA stamina_{};
    TeamSoA team_{};
    StatsSoA stats_{};

    Ring<Event, 256> events_{};
};

} // namespace homti::ecs
