// google_benchmark: solution
#pragma once

#include <benchmark/benchmark.h>

#include <cstddef>
#include <string>
#include <vector>

#include "work.hpp"

inline void BM_count_words(benchmark::State& state) {
    const std::string text = make_text(static_cast<std::size_t>(state.range(0)));
    for (auto _ : state) {
        std::size_t words = count_words(text);
        benchmark::DoNotOptimize(words);
    }
    // Now the output has a column items_per_second. If it stays the same for
    // all sizes, the function is O(n). `->Complexity()` can calculate that.
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

inline void BM_sort(benchmark::State& state) {
    const std::vector<int> original = make_numbers(static_cast<std::size_t>(state.range(0)));
    for (auto _ : state) {
        // Sorting sorted numbers is much faster, so the old benchmark was far
        // too optimistic: only its first round did the real work.
        state.PauseTiming();
        std::vector<int> numbers = original;
        state.ResumeTiming();

        sort_numbers(numbers);
        benchmark::DoNotOptimize(numbers.data());
        // The compiler must assume that somebody reads the memory now.
        benchmark::ClobberMemory();
    }
    // PauseTiming itself costs some hundred nanoseconds. For tiny inputs it is
    // better to measure the copy as well, and to subtract a second benchmark
    // that only copies.
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

// And always measure builds with optimisation. Numbers from -O0 say nothing.
