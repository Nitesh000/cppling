// measure_time: solution

#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <format>
#include <string>
#include <vector>

struct Options {
    int warmup = 100;
    int samples = 11;
    int iterations = 1000;
};

struct Measurement {
    double best = 0;    // nanoseconds per call
    double median = 0;  // nanoseconds per call
};

// Tells the compiler that somebody might look at `value`, so it must really be computed. It costs nothing.
template <class T>
void keep(const T& value) {
    asm volatile("" : : "g"(&value) : "memory");
}

// steady_clock is the right default: system_clock can jump when the computer corrects its time.
template <class Clock = std::chrono::steady_clock, class Work>
Measurement measure(Work&& work, const Options& options = {}) {
    for (int i = 0; i < options.warmup; ++i) work();

    std::vector<double> samples;
    samples.reserve(static_cast<std::size_t>(options.samples));  // no allocations between the measurements
    for (int s = 0; s < options.samples; ++s) {
        const auto start = Clock::now();
        for (int i = 0; i < options.iterations; ++i) work();
        const auto stop = Clock::now();
        // duration<double> keeps fractions. duration_cast<nanoseconds> would cut them off before the division.
        const std::chrono::duration<double, std::nano> took = stop - start;
        samples.push_back(took.count() / options.iterations);
    }

    std::ranges::sort(samples);
    const std::size_t middle = samples.size() / 2;
    const double median = samples.size() % 2 == 1 ? samples[middle] : (samples[middle - 1] + samples[middle]) / 2;
    return {samples.front(), median};
}

inline std::string verdict(const Measurement& before, const Measurement& after) {
    const auto [fast, slow] = std::minmax(before.median, after.median);
    const double factor = slow / fast;
    if (factor < 1.05) return "no clear difference";
    return std::format("{:.1f}x {}", factor, after.median < before.median ? "faster" : "slower");
}

// At work, use a finished library: Google Benchmark, nanobench or Catch2. They choose the number of iterations on their
// own. To find out WHERE a whole program spends its time, use a profiler: perf on Linux, Instruments on macOS.
// Always measure an optimised build (-O2). Numbers from a debug build mean nothing.
