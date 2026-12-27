// meeting_points: Meeting points
//
// Three small tools for the moments when threads have to wait for each other. All of them could be built from a
// mutex and a condition variable, but these are shorter, faster and hard to get wrong.
//
//     std::latch gate(3);                 // counts down to 0 once: "wait until all 3 are here"
//     gate.arrive_and_wait();
//
//     std::barrier lap(3, on_complete);   // a latch that starts again: "all wait here at the end of every lap".
//     lap.arrive_and_wait();              // on_complete runs once per lap, before anybody goes on
//
//     std::counting_semaphore seats(5);   // 5 permits: "at most 5 at a time"
//     seats.acquire();                    // takes one, and waits when none is left
//     seats.release();                    // gives it back
//
// Games and simulations use barriers (compute, exchange, next step). Semaphores protect limited resources, such as
// connections to a database.
//
// YOUR TASK:
//   simulate      starts `workers` threads. Each calls step(worker, round) for all rounds, 0 to rounds - 1. Nobody may
//                 begin a round before everybody has finished the previous one and round_done(round) has run, once.
//   run_limited   runs every job in a thread of its own, but at most `limit` jobs are active at the same time.
//                 A job may throw. The exception is swallowed, and must not make the others wait for ever.
//
// Check it:  ./cppling check meeting_points
// Stuck?     ./cppling hint meeting_points

#pragma once

#include <functional>
#include <thread>
#include <vector>

inline void simulate(int workers, int rounds, const std::function<void(int worker, int round)>& step,
                     const std::function<void(int round)>& round_done) {
    // TODO: the workers don't wait for each other yet
    std::vector<std::jthread> threads;
    for (int w = 0; w < workers; ++w)
        threads.emplace_back([&, w] {
            for (int r = 0; r < rounds; ++r) step(w, r);
        });
}

inline void run_limited(const std::vector<std::function<void()>>& jobs, int limit) {
    // TODO: no limit yet
    std::vector<std::jthread> threads;
    for (const auto& job : jobs) threads.emplace_back([&job] { job(); });
}
