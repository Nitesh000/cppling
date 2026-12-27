// google_benchmark: Measure the right thing
//
// "It feels faster" is no argument. Google Benchmark runs a piece of code as
// often as needed for a stable result:
//
//     static void BM_reverse(benchmark::State& state) {
//         std::string text(state.range(0), 'x');     // once, NOT measured
//         for (auto _ : state) {                     // this loop is measured
//             std::string copy = reversed(text);
//             benchmark::DoNotOptimize(copy);        // pretend to need it
//         }
//         state.SetItemsProcessed(state.iterations() * state.range(0));
//     }
//     BENCHMARK(BM_reverse)->Arg(8)->Arg(8000);      // range(0) is 8, then 8000
//
// Without DoNotOptimize, the compiler may notice that nobody uses the result,
// and remove the work: 0.2 ns, a wonderful and worthless number. If something
// has to be prepared in each round, state.PauseTiming() and ResumeTiming()
// stop the clock.
//
// YOUR TASK: both benchmarks run, and both measure the wrong thing. Repair them:
// - Measure only count_words, or only sort_numbers. Prepare BM_count_words
//   once, not in every round.
// - The size of the input is state.range(0).
// - Every round of BM_sort gets numbers that are not sorted yet.
// - The result can't be optimised away.
// - Both report how many items they processed: words, or numbers.
//
// Check it:  ./cppling check google_benchmark
// Stuck?     ./cppling hint google_benchmark
#pragma once

#include <benchmark/benchmark.h>

#include <string>
#include <vector>

#include "work.hpp"

inline void BM_count_words(benchmark::State& state) {
    for (auto _ : state) {
        std::string text = make_text(1000);
        count_words(text);
    }
}

inline void BM_sort(benchmark::State& state) {
    std::vector<int> numbers = make_numbers(1000);
    for (auto _ : state) sort_numbers(numbers);
}
