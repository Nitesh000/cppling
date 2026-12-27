// measure_time: Measure before you optimise
//
// The first rule of performance: measure, don't guess. Even experts are often wrong about what is slow. But measuring a
// small function is harder than it looks:
//
//   - One call takes a few nanoseconds, and reading the clock takes about 20. So call the function many times between
//     two looks at the clock, and divide.
//   - The first calls are slow: caches are cold, memory is fetched from the system. So warm up first, without measuring.
//   - Other programs interrupt yours. A few samples come out much too slow. An average would mix them in. The MEDIAN
//     (the middle one after sorting) ignores them, and the BEST sample is the one with the least disturbance.
//
//     samples, sorted:   [102] [103] [103] [105] [890]
//                        best         median       somebody opened a web browser
//
//   - The compiler removes work whose result nobody uses. keep(value) below pretends to use it. Benchmark libraries
//     have the same function, called DoNotOptimize.
//
// The clock is a template parameter, so that the tests can use a fake one and don't depend on this computer.
//
// YOUR TASK: write measure and verdict.
//   measure(work, options)
//     - calls work() options.warmup times without measuring
//     - takes options.samples samples. Each one calls work() options.iterations times. Look at the clock exactly once
//       before and once after these calls.
//     - returns the best and the median sample, in nanoseconds PER CALL. For an even number of samples, the median is
//       the average of the two in the middle.
//   verdict(before, after) compares the medians:
//     - "2.0x faster" or "1.5x slower", with one digit after the point
//     - "no clear difference" if the bigger median is less than 1.05 times the smaller one: that may just be noise
//
// Check it:  ./cppling check measure_time
// Stuck?     ./cppling hint measure_time

#pragma once

#include <chrono>
#include <string>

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

template <class Clock = std::chrono::steady_clock, class Work>
Measurement measure(Work&& work, const Options& options = {}) {
    const auto start = Clock::now();
    work();
    const std::chrono::duration<double, std::nano> took = Clock::now() - start;
    return {took.count(), took.count()};  // TODO: one single sample proves nothing
}

inline std::string verdict(const Measurement& before, const Measurement& after) {
    return "";  // TODO
}
