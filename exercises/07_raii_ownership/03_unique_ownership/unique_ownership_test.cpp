#include "unique_ownership.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <utility>

TEST_CASE("build_robot gives you a charged robot") {
    auto r = build_robot("Marvin");
    REQUIRE_MESSAGE(r != nullptr, "build_robot returned an empty pointer");
    CHECK(r->name == "Marvin");
    CHECK(r->battery == 100);
}

TEST_CASE("a parked robot belongs to the garage") {
    REQUIRE(Robot::alive == 0);
    {
        Garage g;
        auto r = std::make_unique<Robot>("Wall-E", 40);
        const Robot* address = r.get();
        g.park(std::move(r));
        CHECK(g.size() == 1);
        CHECK_MESSAGE(Robot::alive == 1, "the robot should live on inside the garage");
        CHECK_MESSAGE(g.find("Wall-E") == address, "it must be the same robot, not a new one");
    }
    CHECK_MESSAGE(Robot::alive == 0, "when the garage goes, its robots go too");
}

TEST_CASE("the garage has no parking spots for nobody") {
    Garage g;
    g.park(nullptr);
    CHECK(g.size() == 0);
    CHECK(g.find("anybody") == nullptr);
}

TEST_CASE("find only lends the robot") {
    Garage g;
    g.park(std::make_unique<Robot>("A", 10));
    g.park(std::make_unique<Robot>("B", 20));
    Robot* b = g.find("B");
    REQUIRE(b != nullptr);
    CHECK(b->battery == 20);
    b->battery = 99;
    REQUIRE(g.find("B") != nullptr);
    CHECK_MESSAGE(g.find("B")->battery == 99, "changes through the borrowed pointer reach the robot in the garage");
    CHECK(g.find("C") == nullptr);
    CHECK(g.size() == 2);
}

TEST_CASE("release hands the robot over") {
    REQUIRE(Robot::alive == 0);
    std::unique_ptr<Robot> mine;
    {
        Garage g;
        g.park(std::make_unique<Robot>("A", 10));
        g.park(std::make_unique<Robot>("B", 20));
        g.park(std::make_unique<Robot>("C", 30));
        mine = g.release("B");
        REQUIRE(mine != nullptr);
        CHECK(mine->name == "B");
        CHECK_MESSAGE(g.size() == 2, "no empty pointer should stay behind in the vector");
        CHECK(g.find("B") == nullptr);
        CHECK(g.find("A") != nullptr);
        CHECK(g.find("C") != nullptr);
        CHECK_MESSAGE(g.release("B") == nullptr, "it is gone already");
        CHECK(Robot::alive == 3);
    }
    CHECK_MESSAGE(Robot::alive == 1, "the released robot outlives the garage");
    CHECK(mine->battery == 20);
}
