#include "random_tools.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <map>
#include <random>
#include <string>
#include <vector>

TEST_CASE("a dice shows every side about equally often") {
    Dice dice(7);
    std::map<int, int> seen;
    for (int i = 0; i < 60'000; ++i) ++seen[dice.roll()];
    for (int side = 1; side <= 6; ++side) {
        CAPTURE(side);
        const int times = seen[side];
        CHECK_MESSAGE(times > 9'000, "of 60 000 rolls, about 10 000 should show this side");
        CHECK(times < 11'000);
    }
    CHECK_MESSAGE(seen.size() == 6, "a dice has the sides 1 to 6");
}

TEST_CASE("the same seed gives the same rolls, another seed gives others") {
    Dice a(1), b(1), c(2);
    std::vector<int> as, bs, cs;
    for (int i = 0; i < 50; ++i) as.push_back(a.roll()), bs.push_back(b.roll()), cs.push_back(c.roll());
    CHECK_MESSAGE(as == bs, "tests need dice that can be repeated");
    CHECK(as != cs);
}

TEST_CASE("everybody has the same chance of winning a car") {
    const std::vector<std::string> prizes{"car", "goat", "pen"};
    std::mt19937 gen(99);
    std::map<std::string, int> won;
    for (int i = 0; i < 30'000; ++i) ++won[pick(prizes, gen)];
    for (const auto& prize : prizes) {
        CAPTURE(prize);
        const int times = won[prize];
        CHECK_MESSAGE(times > 9'000, "30 000 guests, three prizes: about 10 000 for each");
        CHECK(times < 11'000);
    }
}

TEST_CASE("mixing keeps all cards") {
    std::mt19937 gen(5);
    std::vector<int> cards{1, 2, 3, 4, 5, 6, 7, 8};
    shuffle_cards(cards, gen);
    std::ranges::sort(cards);
    CHECK(cards == std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8});
    std::vector<int> none;
    CHECK_NOTHROW(shuffle_cards(none, gen));
}

TEST_CASE("every order of the cards is equally likely") {
    std::mt19937 gen(31);
    std::map<std::string, int> orders;
    for (int i = 0; i < 60'000; ++i) {
        std::vector<int> cards{1, 2, 3};
        shuffle_cards(cards, gen);
        std::string order;
        for (int c : cards) order += std::to_string(c);
        ++orders[order];
    }
    for (const std::string order : {"123", "132", "213", "231", "312", "321"}) {
        CAPTURE(order);
        const int times = orders[order];
        CHECK_MESSAGE(times > 9'400, "three cards have 6 orders, so each should appear about 10 000 times");
        CHECK_MESSAGE(times < 10'600, "three cards have 6 orders, so each should appear about 10 000 times");
    }
}

TEST_CASE("lottery numbers are different, sorted, and all of them can win") {
    std::mt19937 gen(8);
    std::map<int, int> drawn;
    int wrong_size = 0, repeated = 0, unsorted = 0;
    for (int i = 0; i < 10'000; ++i) {
        const auto numbers = lottery(gen);
        wrong_size += numbers.size() != 6;
        unsorted += !std::ranges::is_sorted(numbers);
        repeated += std::ranges::adjacent_find(numbers) != numbers.end();
        for (int n : numbers) ++drawn[n];
    }
    CHECK(wrong_size == 0);
    CHECK(unsorted == 0);
    CHECK_MESSAGE(repeated == 0, "so many of 10 000 tickets had the same number twice");
    CHECK(drawn.size() == 49);
    CHECK(drawn.begin()->first == 1);
    for (const auto& [number, times] : drawn) {
        CAPTURE(number);
        CHECK_MESSAGE(times > 900, "each number should be drawn about 1224 times");
        CHECK_MESSAGE(times < 1'600, "each number should be drawn about 1224 times");
    }
}
