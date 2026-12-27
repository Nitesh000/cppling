#include "top_k.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::vector<Player> crowd(int n) {
    std::mt19937 gen(42);
    std::vector<Player> out;
    for (int i = 0; i < n; ++i) out.push_back({"p" + std::to_string(i), static_cast<int>(gen() % 50'000)});
    return out;
}
std::string names(const std::vector<Player>& players) {
    std::string out;
    for (const auto& p : players) out += (out.empty() ? "" : " ") + p.name;
    return out;
}
std::vector<Player> sorted(std::vector<Player> players) {
    std::ranges::sort(players, better);
    return players;
}
const std::vector<Player> small{{"Ada", 5}, {"Ben", 9}, {"Cleo", 7}, {"Dora", 9}, {"Emil", 1}};
}  // namespace

TEST_CASE("the best players, best first") {
    CHECK(names(best(small, 3)) == "Ben Dora Cleo");
    CHECK(names(best(small, 5)) == "Ben Dora Cleo Ada Emil");
    CHECK_MESSAGE(names(best(small, 99)) == "Ben Dora Cleo Ada Emil", "there are fewer than 99 players");
    CHECK(names(best(small, 0)) == "");
    CHECK(names(best({}, 3)) == "");
}

TEST_CASE("the median player") {
    CHECK(median(small).name == "Cleo");
    CHECK(median({{"Solo", 1}}).name == "Solo");
    CHECK_MESSAGE(median({{"Ada", 1}, {"Ben", 2}}).name == "Ada", "position 2 / 2 = 1, counted from 0, best first");
    CHECK_THROWS_AS(median({}), std::invalid_argument);
}

TEST_CASE("the leaderboard always knows the best so far") {
    Leaderboard board(2);
    CHECK(names(board.ranking()) == "");
    board.add({"Ada", 5});
    CHECK(names(board.ranking()) == "Ada");
    board.add({"Ben", 9});
    CHECK(names(board.ranking()) == "Ben Ada");
    board.add({"Emil", 1});
    CHECK(names(board.ranking()) == "Ben Ada");
    board.add({"Cleo", 7});
    CHECK(names(board.ranking()) == "Ben Cleo");
    CHECK_MESSAGE(names(board.ranking()) == "Ben Cleo", "asking twice must give the same answer");
}

TEST_CASE("a leaderboard with zero places stays empty") {
    Leaderboard board(0);
    board.add({"Ada", 5});
    board.add({"Ben", 6});
    CHECK(board.ranking().empty());
}

TEST_CASE("ten out of 100 000 needs few comparisons") {
    const auto players = crowd(100'000);
    auto expected = sorted(players);
    expected.resize(10);
    comparisons = 0;
    const auto result = best(players, 10);
    const long used = comparisons;
    CHECK(names(result) == names(expected));
    CAPTURE(used);
    CHECK_MESSAGE(used < 200'000, "looking at each player once or twice is enough");
}

TEST_CASE("the median doesn't need a sorted list") {
    const auto players = crowd(100'000);
    const auto expected = sorted(players)[50'000];
    comparisons = 0;
    const auto result = median(players);
    const long used = comparisons;
    CHECK(result.name == expected.name);
    CAPTURE(used);
    CHECK_MESSAGE(used < 1'000'000, "a full sort needs far more than a million comparisons here");
}

TEST_CASE("most newcomers are turned away at the door") {
    const auto players = crowd(20'000);
    auto expected = sorted(players);
    expected.resize(100);
    Leaderboard board(100);
    comparisons = 0;
    for (const auto& p : players) board.add(p);
    const long used = comparisons;
    CHECK(names(board.ranking()) == names(expected));
    CAPTURE(used);
    CHECK_MESSAGE(used < 100'000, "20 000 players arrived. For most of them, one comparison can decide");
}
