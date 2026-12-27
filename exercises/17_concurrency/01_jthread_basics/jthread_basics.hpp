// jthread_basics: Many hands
//
// A thread is a second line of execution inside your program: it runs at the same time as the code that
// started it, and sees the same memory. `std::jthread` starts one:
//
//     std::jthread helper([] { water_the_plants(); });
//     cook_dinner();              // happens at the same time
//     // at the end of the scope, helper's destructor waits for the thread ("joins" it)
//
// Threads finish in any order. So how do you collect their results without them getting in each other's way?
// Give every thread its own place to write to. Two threads may change two different elements of a vector at
// the same time, as long as nobody changes the size of the vector.
//
// YOUR TASK: write the two functions. Start one thread per job. Both functions return only when all their
// threads are done.
//
// Check it:  ./cppling check jthread_basics
// Stuck?     ./cppling hint jthread_basics

#pragma once

#include <functional>
#include <thread>
#include <vector>

// Runs all jobs at the same time.
inline void run_all(const std::vector<std::function<void()>>& jobs) {
    // TODO
}

// Calls f for every number, all at the same time. The results have the order of the numbers.
inline std::vector<long> map_parallel(const std::vector<int>& numbers, const std::function<long(int)>& f) {
    // TODO
    return {};
}
