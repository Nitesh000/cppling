#include "optional_values.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <vector>

namespace {
const std::vector<Member> club = {
    {"Ada", "ada@engines.org", 120},
    {"Bob", std::nullopt, 0},
    {"Cleo", "cleo-at-home", 7},
};

// For readable messages.
std::string show(const std::optional<std::string>& s) { return s ? "\"" + *s + "\"" : "nothing"; }
}  // namespace

TEST_CASE("find_member finds people by name") {
    auto ada = find_member(club, "Ada");
    REQUIRE_MESSAGE(ada.has_value(), "Ada is a member");
    CHECK(ada->points == 120);
    auto cleo = find_member(club, "Cleo");
    REQUIRE_MESSAGE(cleo.has_value(), "Cleo is the last member of the list");
    CHECK(cleo->name == "Cleo");
}

TEST_CASE("find_member returns nothing for strangers") {
    CHECK_FALSE(find_member(club, "Dan").has_value());
    CHECK_FALSE(find_member(club, "").has_value());
    CHECK_FALSE(find_member({}, "Ada").has_value());
}

TEST_CASE("domain_of returns what follows the @") {
    CHECK(show(domain_of("ada@engines.org")) == show("engines.org"));
    CHECK(show(domain_of("@x")) == show("x"));
}

TEST_CASE("domain_of returns nothing when there is no domain") {
    CHECK(show(domain_of("nobody")) == "nothing");
    CHECK(show(domain_of("")) == "nothing");
    CHECK(show(domain_of("ada@")) == "nothing");
}

TEST_CASE("domain_of_member handles every missing piece") {
    CHECK(show(domain_of_member(club, "Ada")) == show("engines.org"));
    CHECK_MESSAGE(show(domain_of_member(club, "Bob")) == "nothing", "Bob has no email address");
    CHECK_MESSAGE(show(domain_of_member(club, "Cleo")) == "nothing", "Cleo's address has no @");
    CHECK_MESSAGE(show(domain_of_member(club, "Dan")) == "nothing", "Dan is not a member");
}

TEST_CASE("only members get a bonus") {
    CHECK(points_after_bonus(club, "Ada") == 130);
    CHECK_MESSAGE(points_after_bonus(club, "Bob") == 10, "Bob is a member with 0 points");
    CHECK_MESSAGE(points_after_bonus(club, "Dan") == 0, "Dan is not a member");
}
