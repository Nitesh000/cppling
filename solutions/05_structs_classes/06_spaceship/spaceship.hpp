// spaceship: solution

#pragma once

#include <algorithm>
#include <compare>
#include <vector>

struct Version {
    int big = 0;
    int small = 0;
    int patch = 0;

    // A defaulted <=> brings a defaulted == with it, so one line is enough. The
    // order of the members above now has a meaning!
    friend auto operator<=>(const Version&, const Version&) = default;
};

enum class Suit { clubs, diamonds, hearts, spades };

struct Card {
    Suit suit = Suit::clubs;
    int rank = 2;

    // With a hand-written <=>, the compiler does not invent ==. We need both.
    friend bool operator==(const Card&, const Card&) = default;
    friend std::strong_ordering operator<=>(const Card& a, const Card& b) {
        // The most important question first. Only a draw needs the next one.
        // `if (init; condition)` keeps the name `order` inside the if.
        if (const auto order = a.rank <=> b.rank; order != 0) return order;
        return a.suit <=> b.suit;  // enums compare in the order of their list
    }
    // Swapping the two members and using `= default` would be shorter, but the
    // task forbids it: Card{Suit::hearts, 9} would mean something else.
};

inline Card winner(const std::vector<Card>& hand) {
    // The algorithms use < and >, so they work with Card from now on.
    return std::ranges::max(hand);
}
