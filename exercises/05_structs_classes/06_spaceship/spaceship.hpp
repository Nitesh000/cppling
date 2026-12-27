// spaceship: The spaceship operator
//
// To sort your own type, C++ must know what "smaller" means. Instead of writing
// <, >, <= and >= one by one, you write a single operator, `<=>`. People call it
// the spaceship. It answers "how do a and b compare?":
//
//     3 <=> 5        // std::strong_ordering::less
//     5 <=> 5        // std::strong_ordering::equal
//     7 <=> 5        // std::strong_ordering::greater
//
// Compare the answer with 0: `(a <=> b) < 0` means "a is smaller", and
// `(a <=> b) != 0` means "they differ".
//
// Often the members should simply be compared one after the other, from top to
// bottom. The compiler can write that for you, == included:
//
//     struct Date {
//         int year = 0, month = 0, day = 0;
//         friend auto operator<=>(const Date&, const Date&) = default;
//     };
//
// When another member decides first, write the operator yourself.
//
// YOUR TASK:
//   1. Version: 1.10.0 is newer than 1.9.3. Change one member function so that
//      versions are compared from left to right.
//   2. Card: the rank decides first. When the ranks are equal, the suit decides,
//      in the order in which the enum lists them. Don't move the members.
//   3. winner: returns the highest card. The hand is not empty.
//
// Check it:  ./cppling check spaceship
// Stuck?     ./cppling hint spaceship

#pragma once

#include <compare>
#include <vector>

struct Version {
    int big = 0;
    int small = 0;
    int patch = 0;

    friend bool operator==(const Version&, const Version&) = default;
    // TODO
    friend std::strong_ordering operator<=>(const Version&, const Version&) { return std::strong_ordering::equal; }
};

enum class Suit { clubs, diamonds, hearts, spades };

struct Card {
    Suit suit = Suit::clubs;
    int rank = 2;  // 2 to 14, where 11 is the jack and 14 the ace

    friend bool operator==(const Card&, const Card&) = default;
    // TODO
    friend std::strong_ordering operator<=>(const Card& a, const Card& b) { return a.suit <=> b.suit; }
};

inline Card winner(const std::vector<Card>& hand) {
    // TODO
    return hand[0];
}
