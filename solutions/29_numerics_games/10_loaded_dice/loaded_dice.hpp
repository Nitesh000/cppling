// loaded_dice: solution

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
    // 2^32 can't be divided evenly by most n, so with a plain `% n` the first few
    // results come up more often. The way out is rejection: throw away the numbers
    // in the incomplete last group and try again. For a dice this happens once in a
    // billion throws, in the worst case for every second one.
    //
    // (0 - n) % n equals 2^32 % n, calculated without leaving 32 bits.
    const std::uint32_t surplus = (0u - n) % n;
    while (true) {
        const std::uint32_t x = rng();
        if (x >= surplus) return x % n;
    }
}

// A number from 0 up to 1, where 1 itself never comes up.
template <class Rng>
float unit(Rng& rng) {
    // A float has 24 digits in base 2. Use exactly 24 random bits, and no rounding
    // happens. With all 32 bits the biggest numbers are rounded UP to 1, and an
    // index like `size * unit()` is then out of range.
    return static_cast<float>(rng() >> 8) * 0x1p-24f;
}

// Puts the elements into a random order. Each order has the same chance.
template <class T, class Rng>
void shuffle(std::span<T> items, Rng& rng) {
    // Fisher-Yates: choose who gets the last place, then never touch it again.
    // Swapping each element with ANY other one gives n^n equally likely ways. For 3
    // cards these are 27, and 27 can't be shared evenly by 6 orders.
    for (std::size_t i = items.size(); i > 1; --i)
        std::swap(items[i - 1], items[below(rng, static_cast<std::uint32_t>(i))]);
}

// Chooses an index. weights {1, 3} means: index 1 is three times as likely as
// index 0. A weight of 0 is never chosen. At least one weight is not 0.
template <class Rng>
std::size_t pick_weighted(Rng& rng, std::span<const std::uint32_t> weights) {
    std::uint32_t total = 0;
    for (auto w : weights) total += w;
    std::uint32_t ticket = below(rng, total);
    // Tickets 0 to w-1 belong to the first one, so `ticket < w`, not `<=`: with `<=`
    // each weight would be one ticket too big, and even a 0 could win.
    for (std::size_t i = 0; i < weights.size(); ++i) {
        if (ticket < weights[i]) return i;
        ticket -= weights[i];
    }
    return weights.size() - 1;
}

// The standard library has std::uniform_int_distribution, std::shuffle and
// std::discrete_distribution. They are fair, but the standard doesn't say HOW they
// work, so the same seed gives other results with another compiler. That's why games
// and simulations often bring their own. For passwords and keys use neither: ask the
// operating system (getentropy, /dev/urandom), because a seed can be guessed.
