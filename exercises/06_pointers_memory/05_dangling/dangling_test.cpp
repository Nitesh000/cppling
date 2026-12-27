#include "dangling.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

TEST_CASE("full_name joins both names") {
    const std::string name = full_name("Ada", "Lovelace");
    CHECK(name == "Ada Lovelace");
}

TEST_CASE("two full names don't disturb each other") {
    const auto& ada = full_name("Ada", "Lovelace");
    const auto& grace = full_name("Grace", "Hopper");
    CHECK(ada == "Ada Lovelace");
    CHECK(grace == "Grace Hopper");
}

TEST_CASE("badge works with short and long names") {
    CHECK(badge("Ada") == "[Dr. Ada]");
    CHECK(badge("Wolfeschlegelsteinhausenbergerdorff the Elder") == "[Dr. Wolfeschlegelsteinhausenbergerdorff the Elder]");
}

TEST_CASE("best_bonus finds the highest bonus") {
    CHECK(best_bonus({10, 30, 20}) == 60);
    CHECK(best_bonus({30, 20, 10}) == 60);
    CHECK(best_bonus({7}) == 14);
    CHECK(best_bonus({-5, -9}) == -10);
}

TEST_CASE("a bonus is never more than 100") {
    CHECK(best_bonus({10, 70, 60}) == 100);
}

TEST_CASE("no scores, no bonus") {
    CHECK(best_bonus({}) == 0);
}

TEST_CASE("a banished ghost says goodbye") {
    CHECK(banish(new Ghost{"Casper"}) == "Goodbye, Casper!");
    CHECK(banish(new Ghost{"The Headless Horseman of Sleepy Hollow"}) == "Goodbye, The Headless Horseman of Sleepy Hollow!");
}
