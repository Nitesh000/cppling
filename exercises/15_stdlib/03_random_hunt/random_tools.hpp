// random_hunt: Bug hunt: The predictable dice
//
// Random numbers in C++ come from two parts. An *engine* produces raw random bits,
// and a *distribution* forms them into what you need:
//
//     std::mt19937 gen(12345);                          // 12345 is the seed
//     std::uniform_real_distribution<double> height(1.5, 2.1);
//     double h = height(gen);
//
// An engine isn't really random. It is a long, fixed list of numbers, and the seed
// says where to start. The same seed always gives the same list, which is great for
// tests and games. It also means: an engine has a *memory* of how far it has got.
// Create one, keep it, and hand it around.
//
// YOUR TASK: a small casino has four functions, and its guests complain about each
// of them. Each function has one mistake. The tests try them many thousand times and
// look at the numbers. Find the mistakes. The comments say how it should be.
//
// Check it:  ./cppling check random_hunt
// Stuck?     ./cppling hint random_hunt

#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <string>
#include <utility>
#include <vector>

// Rolls 1 to 6. The same seed gives the same series of rolls.
class Dice {
public:
    explicit Dice(unsigned seed) : seed_(seed) {}

    int roll() {
        std::mt19937 gen(seed_);
        return std::uniform_int_distribution<int>(1, 6)(gen);
    }

private:
    unsigned seed_;
};

// Picks one of the prizes, all with the same chance. There is at least one.
inline const std::string& pick(const std::vector<std::string>& prizes, std::mt19937 gen) {
    std::uniform_int_distribution<std::size_t> position(0, prizes.size() - 1);
    return prizes[position(gen)];
}

// Mixes the cards. Every possible order has the same chance.
inline void shuffle_cards(std::vector<int>& cards, std::mt19937& gen) {
    if (cards.empty()) return;
    std::uniform_int_distribution<std::size_t> position(0, cards.size() - 1);
    for (std::size_t i = 0; i < cards.size(); ++i) std::swap(cards[i], cards[position(gen)]);
}

// Six different lottery numbers between 1 and 49, sorted.
inline std::vector<int> lottery(std::mt19937& gen) {
    std::uniform_int_distribution<int> number(1, 49);
    std::vector<int> numbers(6);
    for (int& n : numbers) n = number(gen);
    std::ranges::sort(numbers);
    return numbers;
}
