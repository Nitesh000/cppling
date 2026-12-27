// jthread_basics: solution

#pragma once

#include <cstddef>
#include <functional>
#include <thread>
#include <vector>

// Runs all jobs at the same time.
inline void run_all(const std::vector<std::function<void()>>& jobs) {
    std::vector<std::jthread> threads;
    threads.reserve(jobs.size());
    // Capturing `job` by reference is safe here, because `jobs` lives longer than the threads. In general, be
    // suspicious of [&] in a thread: the thread may outlive what it refers to.
    for (const auto& job : jobs) threads.emplace_back([&job] { job(); });
}  // ~vector destroys the jthreads, and each of them joins. With the older std::thread we'd have to call join().

// Calls f for every number, all at the same time. The results have the order of the numbers.
inline std::vector<long> map_parallel(const std::vector<int>& numbers, const std::function<long(int)>& f) {
    // The full size first: push_back from several threads would be a data race, writing to separate elements isn't.
    std::vector<long> results(numbers.size());
    {
        std::vector<std::jthread> threads;
        threads.reserve(numbers.size());
        for (std::size_t i = 0; i < numbers.size(); ++i) threads.emplace_back([&, i] { results[i] = f(numbers[i]); });
    }  // This inner scope matters: all threads must have finished before `return` reads the results.
    return results;
    // One thread per item is fine for a handful of slow jobs. For thousands of small ones, use a fixed number of
    // threads (a thread pool, later in this chapter): each thread costs memory and time to start.
}
