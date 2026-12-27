// dependency_chains: solution

#pragma once

#include <array>
#include <cstddef>
#include <span>

// Both functions have the same shape, so it is written once. term(i) gives the value to add for index i.
template <class T, class Term>
T sum_in_lanes(std::size_t n, Term term) {
    constexpr std::size_t lanes = 8;
    std::array<T, lanes> partial{};

    // The inner loop has a fixed length and no connection between its rounds. That is the pattern that compilers turn into
    // SIMD instructions. Try it on godbolt.org with -O3 -march=native and look for `vaddpd` with ymm or zmm registers.
    std::size_t i = 0;
    for (; i + lanes <= n; i += lanes)
        for (std::size_t lane = 0; lane < lanes; ++lane) partial[lane] += term(i + lane);

    // The rest, fewer than 8 values.
    for (; i < n; ++i) partial[i % lanes] += term(i);

    T total{};
    for (const T& p : partial) total += p;
    return total;
}

template <class T>
T sum(std::span<const T> a) {
    return sum_in_lanes<T>(a.size(), [=](std::size_t i) { return a[i]; });
}

template <class T>
T dot(std::span<const T> a, std::span<const T> b) {
    return sum_in_lanes<T>(a.size(), [=](std::size_t i) { return a[i] * b[i]; });
}

// Alternatives: std::reduce is allowed to change the order, std::accumulate isn't. The flag -ffast-math gives the
// compiler this freedom for the whole program, but it also breaks NaN checks, so be careful with it. A nice side
// effect of several lanes: the rounding error usually gets smaller, because each partial sum stays smaller.
//
// The second enemy of SIMD is aliasing. In `void scale(float* out, const float* in, const float& factor)`, writing out[i]
// might change factor, so the compiler has to read it again each time. Copy it into a local variable first.
