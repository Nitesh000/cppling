#include "cycle_hunt.hpp"

#include <doctest/doctest.h>

#include <memory>

TEST_CASE("an employee without a team") {
    auto ada = std::make_shared<Employee>("Ada");
    CHECK(ada->team_name() == "no team");
}

TEST_CASE("joining connects both sides") {
    auto ada = std::make_shared<Employee>("Ada");
    auto compilers = std::make_shared<Team>("Compilers");
    join(ada, compilers);
    CHECK(compilers->size() == 1);
    CHECK(ada->team_name() == "Compilers");
}

TEST_CASE("everything is deleted when nobody needs it any more") {
    Team::alive = 0;
    Employee::alive = 0;
    {
        auto team = std::make_shared<Team>("Kernel");
        auto a = std::make_shared<Employee>("Ada");
        auto b = std::make_shared<Employee>("Bob");
        join(a, team);
        join(b, team);
    }
    CHECK_MESSAGE(Team::alive == 0, "the team is still alive, so somebody must still own it");
    CHECK_MESSAGE(Employee::alive == 0, "employees are still alive, so somebody must still own them");
}

TEST_CASE("an employee outlives the team") {
    auto ada = std::make_shared<Employee>("Ada");
    {
        auto startup = std::make_shared<Team>("Startup");
        join(ada, startup);
        CHECK(ada->team_name() == "Startup");
    }
    CHECK_MESSAGE(ada->team_name() == "no team", "nobody owned the team any more, and Ada shouldn't keep it alive");
}

TEST_CASE("a team keeps its members alive") {
    auto team = std::make_shared<Team>("Tools");
    std::weak_ptr<Employee> watch;
    {
        auto bob = std::make_shared<Employee>("Bob");
        watch = bob;
        join(bob, team);
    }
    REQUIRE_MESSAGE(!watch.expired(), "Bob is a member, so the team should own him");
    CHECK(watch.lock()->team_name() == "Tools");
}

TEST_CASE("changing teams") {
    auto ada = std::make_shared<Employee>("Ada");
    auto one = std::make_shared<Team>("One");
    auto two = std::make_shared<Team>("Two");
    join(ada, one);
    join(ada, two);
    CHECK(one->size() == 0);
    CHECK(two->size() == 1);
    CHECK(ada->team_name() == "Two");

    one.reset();
    CHECK(ada->team_name() == "Two");
    two.reset();
    auto three = std::make_shared<Team>("Three");
    join(ada, three);
    CHECK_MESSAGE(ada->team_name() == "Three", "joining must also work when the old team is gone");
}
