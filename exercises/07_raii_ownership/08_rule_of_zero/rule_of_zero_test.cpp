#include "rule_of_zero.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <regex>
#include <string>
#include <type_traits>
#include <utility>

namespace {
// The learner's file without its // comments.
std::string code() {
    std::ifstream in("rule_of_zero.hpp");
    std::string all;
    for (std::string line; std::getline(in, line);) all += line.substr(0, line.find("//")) + "\n";
    return all;
}
bool has(const std::string& pattern) { return std::regex_search(code(), std::regex(pattern)); }
}  // namespace

TEST_CASE("a player remembers name and scores") {
    Player p("Ada");
    CHECK(p.name() == "Ada");
    CHECK(p.games() == 0);
    CHECK_MESSAGE(p.best() == 0, "without a game the best score is 0");
    for (int s : {30, 70, 50, 10, 60}) p.add_score(s);
    CHECK(p.games() == 5);
    CHECK(p.best() == 70);
}

TEST_CASE("the best score can be negative") {
    Player p("Unlucky");
    p.add_score(-5);
    p.add_score(-2);
    CHECK(p.best() == -2);
}

TEST_CASE("copies are independent") {
    Player a("Ada");
    a.add_score(10);
    Player b = a;
    b.add_score(99);
    CHECK(a.games() == 1);
    CHECK(a.best() == 10);
    CHECK(b.games() == 2);
    Player c("Somebody with a rather long name");
    c = b;
    CHECK(c.name() == "Ada");
    CHECK(c.best() == 99);
}

TEST_CASE("a player can be moved cheaply") {
    CHECK_MESSAGE(std::is_nothrow_move_constructible_v<Player>,
                  "the compiler makes move functions only for classes without a hand-written destructor or copy");
    CHECK(std::is_nothrow_move_assignable_v<Player>);
    Player a("Ada");
    a.add_score(1);
    Player b = std::move(a);
    CHECK(b.name() == "Ada");
    CHECK(b.games() == 1);
}

TEST_CASE("nothing is managed by hand") {
    REQUIRE_FALSE(code().empty());
    CHECK_FALSE_MESSAGE(has(R"(\bnew\b)"), "there is still a `new`");
    CHECK_FALSE_MESSAGE(has(R"(\b(delete|malloc|free)\b)"), "there is still a `delete` (or something like it)");
    CHECK_FALSE_MESSAGE(has(R"(~\s*Player)"), "there is still a destructor");
    CHECK_FALSE_MESSAGE(has(R"(Player\s*\(\s*(const\s+Player|Player\s+const)\s*&)"), "there is still a copy constructor");
    CHECK_FALSE_MESSAGE(has(R"(operator\s*=\s*\()"), "there is still an assignment operator");
}
