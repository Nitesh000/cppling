#include "spaceship.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <vector>

namespace {

Version version(int big, int small, int patch) { return {big, small, patch}; }
Card card(Suit suit, int rank) { return {suit, rank}; }

}  // namespace

TEST_CASE("versions are compared from left to right") {
    CHECK_MESSAGE(version(1, 0, 0) < version(2, 0, 0), "1.0.0 is older than 2.0.0");
    CHECK_MESSAGE(version(1, 9, 9) < version(2, 0, 0), "1.9.9 is older than 2.0.0");
    CHECK_MESSAGE(version(1, 9, 3) < version(1, 10, 0), "1.9.3 is older than 1.10.0");
    CHECK_MESSAGE(version(1, 2, 3) < version(1, 2, 4), "1.2.3 is older than 1.2.4");
}

TEST_CASE("the other comparisons of versions agree") {
    CHECK(version(2, 0, 0) > version(1, 9, 9));
    CHECK(version(1, 2, 3) >= version(1, 2, 3));
    CHECK(version(1, 2, 3) <= version(1, 2, 3));
    CHECK_FALSE(version(1, 2, 3) < version(1, 2, 3));
    CHECK(version(1, 2, 3) == version(1, 2, 3));
    CHECK(version(1, 2, 3) != version(1, 2, 4));
}

TEST_CASE("the rank of a card decides first") {
    CHECK_MESSAGE(card(Suit::spades, 3) < card(Suit::clubs, 14), "the ace of clubs beats the 3 of spades");
    CHECK_MESSAGE(card(Suit::hearts, 11) > card(Suit::spades, 10), "the jack of hearts beats the 10 of spades");
}

TEST_CASE("the suit decides between equal ranks") {
    CHECK(card(Suit::clubs, 9) < card(Suit::diamonds, 9));
    CHECK(card(Suit::diamonds, 9) < card(Suit::hearts, 9));
    CHECK(card(Suit::hearts, 9) < card(Suit::spades, 9));
}

TEST_CASE("equal cards are neither smaller nor greater") {
    const Card a{Suit::hearts, 9};
    const Card b{Suit::hearts, 9};
    CHECK(a == b);
    CHECK_FALSE(a < b);
    CHECK_FALSE(a > b);
    CHECK(a <= b);
}

TEST_CASE("cards can be sorted") {
    std::vector<Card> hand{{Suit::spades, 2}, {Suit::clubs, 14}, {Suit::clubs, 2}, {Suit::hearts, 10}};
    std::ranges::sort(hand);
    const std::vector<Card> expected{{Suit::clubs, 2}, {Suit::spades, 2}, {Suit::hearts, 10}, {Suit::clubs, 14}};
    const bool sorted = hand == expected;
    CHECK_MESSAGE(sorted, "expected the order: 2 of clubs, 2 of spades, 10 of hearts, ace of clubs");
}

TEST_CASE("the highest card wins, wherever it is in the hand") {
    const Card ace{Suit::diamonds, 14};
    CHECK((winner({ace, {Suit::spades, 13}, {Suit::clubs, 14}}) == ace));
    CHECK((winner({{Suit::spades, 13}, {Suit::clubs, 14}, ace}) == ace));
    CHECK((winner({{Suit::spades, 13}, ace, {Suit::clubs, 14}}) == ace));
    CHECK((winner({ace}) == ace));
}
