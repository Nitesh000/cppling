#include "tiny_ecs.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace {
struct Position {
    double x = 0;
};
struct Speed {
    double x = 0;
};
struct Name {
    std::string text;
};
}  // namespace

TEST_CASE("a sparse set finds what was put in") {
    SparseSet<std::string> set;
    set.set(7, "seven");
    set.set(2, "two");
    REQUIRE(set.get(7) != nullptr);
    REQUIRE(set.get(2) != nullptr);
    CHECK(*set.get(7) == "seven");
    CHECK(*set.get(2) == "two");
    CHECK(set.get(3) == nullptr);
    CHECK(set.get(1'000'000) == nullptr);
}

TEST_CASE("setting a component again replaces it") {
    SparseSet<int> set;
    set.set(3, 10);
    set.set(3, 20) += 1;
    REQUIRE(set.get(3) != nullptr);
    CHECK(*set.get(3) == 21);
    CHECK(set.data().size() == 1);
}

TEST_CASE("after a removal the data has no holes") {
    SparseSet<std::vector<int>> set;
    for (std::uint32_t e : {10u, 20u, 30u, 40u}) set.set(e, {static_cast<int>(e)});
    set.remove(20);
    set.remove(40);
    set.remove(99);
    CHECK(set.data().size() == 2);
    CHECK(set.owners().size() == 2);
    CHECK(set.get(20) == nullptr);
    CHECK(set.get(40) == nullptr);
    for (std::uint32_t e : {10u, 30u}) {
        CAPTURE(e);
        REQUIRE(set.get(e) != nullptr);
        CHECK(*set.get(e) == std::vector<int>{static_cast<int>(e)});
    }
    set.set(20, {1});
    REQUIRE(set.get(20) != nullptr);
    CHECK(*set.get(20) == std::vector<int>{1});
}

TEST_CASE("entities are different from each other") {
    Registry world;
    const Entity a = world.create();
    const Entity b = world.create();
    CHECK_FALSE((a == b));
    CHECK(world.alive(a));
    CHECK(world.alive(b));
    CHECK_FALSE(world.alive({1000, 0}));
}

TEST_CASE("a dead entity stays dead, even if its number is used again") {
    Registry world;
    const Entity old = world.create();
    world.add(old, Name{"old"});
    world.destroy(old);
    CHECK_FALSE(world.alive(old));

    const Entity fresh = world.create();
    CHECK_MESSAGE(fresh.index == old.index, "the number of the dead entity should be used again");
    CHECK(world.alive(fresh));
    CHECK_FALSE(world.alive(old));
    CHECK_MESSAGE(world.get<Name>(fresh) == nullptr, "a new entity must not inherit old components");

    world.add(fresh, Name{"new"});
    CHECK(world.get<Name>(old) == nullptr);
    REQUIRE(world.get<Name>(fresh) != nullptr);
    CHECK(world.get<Name>(fresh)->text == "new");
}

TEST_CASE("destroying twice is harmless") {
    Registry world;
    const Entity a = world.create();
    world.destroy(a);
    world.destroy(a);
    const Entity b = world.create();
    const Entity c = world.create();
    CHECK_MESSAGE(b.index != c.index, "two living entities share a number");
    world.destroy(a);
    CHECK(world.alive(b));
}

TEST_CASE("a system visits the entities that have all components") {
    Registry world;
    std::vector<Entity> all;
    for (int i = 0; i < 6; ++i) {
        const Entity e = world.create();
        all.push_back(e);
        world.add(e, Position{static_cast<double>(i)});
        if (i % 2 == 0) world.add(e, Speed{10});
        if (i % 3 == 0) world.add(e, Name{"thing"});
    }
    int moved = 0;
    world.each<Position, Speed>([&](Entity, Position& p, Speed& s) {
        p.x += s.x;
        ++moved;
    });
    CHECK(moved == 3);
    REQUIRE(world.get<Position>(all[4]) != nullptr);
    CHECK(world.get<Position>(all[4])->x == 14);
    CHECK(world.get<Position>(all[5])->x == 5);

    std::set<std::uint32_t> seen;
    world.each<Speed, Position, Name>([&](Entity e, Speed&, Position&, Name&) {
        CHECK(world.alive(e));
        seen.insert(e.index);
    });
    CHECK((seen == std::set<std::uint32_t>{all[0].index}));
}

TEST_CASE("destroyed and changed entities are not visited") {
    Registry world;
    const Entity a = world.create();
    const Entity b = world.create();
    const Entity c = world.create();
    for (Entity e : {a, b, c}) world.add(e, Position{1});
    world.destroy(a);
    world.remove<Position>(b);
    int count = 0;
    world.each<Position>([&](Entity e, Position&) {
        CHECK((e == c));
        ++count;
    });
    CHECK(count == 1);
}
