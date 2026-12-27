// random_hunt: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

// The old version created a new engine for each roll, so it always started at the
// beginning of the same list. The engine is state, so it belongs into the object.
class Dice {
public:
    explicit Dice(unsigned seed) : gen_(seed) {}

    int roll() { return side_(gen_); }

private:
    std::mt19937 gen_;
    std::uniform_int_distribution<int> side_{1, 6};
};

// The missing & made a copy of the engine. The copy moved on, the caller's engine
// didn't, and the next call got the same number. Engines go by reference, always.
inline const std::string& pick(const std::vector<std::string>& prizes, std::mt19937& gen) {
    std::uniform_int_distribution<std::size_t> position(0, prizes.size() - 1);
    return prizes[position(gen)];
}

// Swapping with *any* position looks random, but has 3 * 3 * 3 = 27 paths for 6
// orders of three cards. 27 can't be divided by 6, so some orders must appear more
// often. The right way (Fisher-Yates) swaps only with positions that aren't finished.
// Or simply use the library:
inline void shuffle_cards(std::vector<int>& cards, std::mt19937& gen) { std::ranges::shuffle(cards, gen); }

// Independent draws can repeat a number. std::sample draws without putting back. An
// alternative is a loop that fills a std::set until it holds 6 numbers.
inline std::vector<int> lottery(std::mt19937& gen) {
    std::vector<int> all(49);
    std::iota(all.begin(), all.end(), 1);
    std::vector<int> numbers;
    std::ranges::sample(all, std::back_inserter(numbers), 6, gen);
    std::ranges::sort(numbers);
    return numbers;
}

// In a real program, seed with std::random_device. For passwords, keys and tokens
// none of this is good enough: mt19937 can be predicted after 624 outputs. Use the
// random numbers of a crypto library or of the operating system there.
