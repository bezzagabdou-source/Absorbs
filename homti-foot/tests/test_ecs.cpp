#include <catch.hpp>

#include "ecs/world.hpp"

using namespace homti::ecs;

TEST_CASE("entities are created and destroyed with a stable count") {
    World w;
    REQUIRE(w.count() == 0);
    Entity a = w.create();
    Entity b = w.create();
    REQUIRE(w.alive(a));
    REQUIRE(w.alive(b));
    REQUIRE(w.count() == 2);
    w.destroy(a);
    REQUIRE_FALSE(w.alive(a));
    REQUIRE(w.count() == 1);
}

TEST_CASE("destroyed slots are recycled") {
    World w;
    Entity a = w.create();
    w.destroy(a);
    Entity b = w.create();
    REQUIRE(b == a);
    REQUIRE(w.count() == 1);
}

TEST_CASE("creating more than the capacity returns the invalid entity") {
    World w;
    for (int i = 0; i < kMaxEntities; ++i)
        REQUIRE(w.create() != kInvalidEntity);
    REQUIRE(w.create() == kInvalidEntity);
    REQUIRE(w.count() == kMaxEntities);
}

TEST_CASE("fresh entities have sane component defaults") {
    World w;
    const Entity e = w.create();
    REQUIRE(w.body().kind[e] == BodyKind::None);
    REQUIRE(w.stamina().value[e] == Approx(100.0f));
    REQUIRE(w.anim().state[e] == AnimState::Idle);
    REQUIRE(w.team().team[e] == Team::None);
    REQUIRE(w.stats().pace[e] == 50);
}

TEST_CASE("state hash changes when state changes and is stable otherwise") {
    World w;
    Entity e = w.create();
    w.transform().px[e] = 1.0f;
    const std::uint64_t h1 = w.stateHash();
    const std::uint64_t h2 = w.stateHash();
    REQUIRE(h1 == h2);

    w.transform().px[e] = 1.5f;
    const std::uint64_t h3 = w.stateHash();
    REQUIRE(h3 != h1);
}

TEST_CASE("event ring buffers in FIFO order and reports overflow") {
    World w;
    for (int i = 0; i < 5; ++i) {
        Event e;
        e.type = EventType::BallKick;
        e.a = i;
        w.emit(e);
    }
    REQUIRE(w.pendingEvents() == 5);

    Event out[8];
    const int n = w.pollEvents(out, 8);
    REQUIRE(n == 5);
    for (int i = 0; i < n; ++i)
        REQUIRE(out[i].a == i);
    REQUIRE(w.pendingEvents() == 0);
}

TEST_CASE("poll respects the caller buffer size") {
    World w;
    for (int i = 0; i < 10; ++i)
        w.emit(Event{});
    Event out[4];
    REQUIRE(w.pollEvents(out, 4) == 4);
    REQUIRE(w.pendingEvents() == 6);
}

TEST_CASE("interpolation snapshots the previous tick") {
    World w;
    Entity e = w.create();
    w.transform().px[e] = 1.0f;
    w.beginInterpolation();
    w.transform().px[e] = 2.0f;
    REQUIRE(w.transform().prevPx[e] == Approx(1.0f));
    REQUIRE(w.transform().px[e] == Approx(2.0f));
}

TEST_CASE("anim and event names cover every enum value") {
    for (int i = 0; i < static_cast<int>(AnimState::Count); ++i) {
        const char* n = animStateName(static_cast<AnimState>(i));
        REQUIRE(n != nullptr);
        REQUIRE(std::string(n) != "unknown");
    }
    REQUIRE(std::string(animStateName(static_cast<AnimState>(200))) == "unknown");

    const char* ev = eventTypeName(EventType::GoalScored);
    REQUIRE(std::string(ev) == "goal_scored");
    REQUIRE(std::string(eventTypeName(EventType::None)) == "none");
}
