#include "leaderboard.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {

std::string show(const std::vector<Player>& players) {
    std::string text;
    for (const Player& p : players) text += p.name + ":" + std::to_string(p.score) + " ";
    return text;
}

std::string show(const std::vector<std::string>& words) {
    std::string text;
    for (const std::string& w : words) text += w + " ";
    return text;
}

const std::vector<Player> game{{"Bob", 20}, {"Eve", 50}, {"Ada", 20}, {"Dan", 35}};

}  // namespace

TEST_CASE("the highest score comes first") {
    CHECK(show(ranking({{"low", 1}, {"high", 9}, {"middle", 5}})) == "high:9 middle:5 low:1 ");
}

TEST_CASE("players with the same score are in alphabetical order") {
    CHECK(show(ranking(game)) == "Eve:50 Dan:35 Ada:20 Bob:20 ");
    CHECK(show(ranking({{"c", 1}, {"a", 1}, {"b", 1}})) == "a:1 b:1 c:1 ");
}

TEST_CASE("ranking many equal players is safe") {
    const std::vector<Player> same(200, Player{"Zed", 7});
    CHECK(ranking(same).size() == 200);
}

TEST_CASE("ranking nobody gives nobody") {
    CHECK(show(ranking({})) == "");
}

TEST_CASE("count_at_least includes the score itself") {
    CHECK(count_at_least(game, 35) == 2);
    CHECK(count_at_least(game, 36) == 1);
    CHECK(count_at_least(game, 0) == 4);
    CHECK(count_at_least({}, 0) == 0);
}

TEST_CASE("score_of finds a player by name") {
    CHECK(score_of(game, "Dan") == 35);
    CHECK(score_of(game, "Bob") == 20);
}

TEST_CASE("score_of is -1 for an unknown name") {
    CHECK(score_of(game, "Mallory") == -1);
    CHECK(score_of({}, "Ada") == -1);
}

TEST_CASE("names are sorted and unique") {
    CHECK(show(names(game)) == "Ada Bob Dan Eve ");
    CHECK(show(names({{"b", 1}, {"a", 2}, {"b", 3}, {"a", 4}, {"b", 5}})) == "a b ");
    CHECK(show(names({})) == "");
}
