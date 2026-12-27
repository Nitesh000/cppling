// loaded_dice: Bug hunt: the unfair casino
//
// Computers can't throw dice. A random number GENERATOR is a formula that makes a
// long row of numbers that look random. The same start, called the SEED, always
// gives the same row. That is useful: a simulation, a game level or a failed test
// can be repeated exactly.
//
// `Pcg32` below is a good modern generator. It returns 32 random bits, so any
// number from 0 to 4294967295. The hard part is what comes next: turning these
// bits into a dice throw, a shuffled deck, or a prize, so that each result has
// exactly the chance it should have.
//
//     Rng rng(42);  rng() -> 0 ... 4294967295
//
// YOUR TASK: `Pcg32` is fine. The four functions behind it are not. An inspector has
// measured the results, and the tests repeat these measurements. Find out what is
// unfair and repair it. Always take your random bits from `rng`.
//
// Check it:  ./cppling check loaded_dice
// Stuck?     ./cppling hint loaded_dice

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

class Pcg32 {
public:
    explicit Pcg32(std::uint64_t seed) : state_(seed + increment) { (*this)(); }

    std::uint32_t operator()() {
        const std::uint64_t old = state_;
        state_ = old * 6364136223846793005u + increment;
        const auto mixed = static_cast<std::uint32_t>(((old >> 18) ^ old) >> 27);
        const auto turn = static_cast<std::uint32_t>(old >> 59);
        return (mixed >> turn) | (mixed << ((32 - turn) & 31));
    }

private:
    static constexpr std::uint64_t increment = 1442695040888963407u;
    std::uint64_t state_;
};

// A whole number from 0 to n - 1, each with the same chance. n > 0.
template <class Rng>
std::uint32_t below(Rng& rng, std::uint32_t n) {
    return rng() % n;
}

// A number from 0 up to 1, where 1 itself never comes up.
template <class Rng>
float unit(Rng& rng) {
    return static_cast<float>(rng()) / 4294967296.0f;
}

// Puts the elements into a random order. Each order has the same chance.
template <class T, class Rng>
void shuffle(std::span<T> items, Rng& rng) {
    for (std::size_t i = 0; i < items.size(); ++i)
        std::swap(items[i], items[below(rng, static_cast<std::uint32_t>(items.size()))]);
}

// Chooses an index. weights {1, 3} means: index 1 is three times as likely as
// index 0. A weight of 0 is never chosen. At least one weight is not 0.
template <class Rng>
std::size_t pick_weighted(Rng& rng, std::span<const std::uint32_t> weights) {
    std::uint32_t total = 0;
    for (auto w : weights) total += w;
    std::uint32_t ticket = below(rng, total);
    for (std::size_t i = 0; i < weights.size(); ++i) {
        if (ticket <= weights[i]) return i;
        ticket -= weights[i];
    }
    return weights.size() - 1;
}
