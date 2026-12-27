// meeting_points: solution

#pragma once

#include <barrier>
#include <functional>
#include <semaphore>
#include <thread>
#include <vector>

inline void simulate(int workers, int rounds, const std::function<void(int worker, int round)>& step,
                     const std::function<void(int round)>& round_done) {
    // The completion function must be noexcept: no thread could sensibly receive its exception. It runs in one of the
    // waiting threads while all others stand still, so `round` needs no protection.
    int round = 0;
    std::barrier end_of_round(workers, [&]() noexcept { round_done(round++); });

    std::vector<std::jthread> threads;  // after the barrier, so that the threads end before it is destroyed
    threads.reserve(workers);
    for (int w = 0; w < workers; ++w)
        threads.emplace_back([&, w] {
            for (int r = 0; r < rounds; ++r) {
                step(w, r);
                end_of_round.arrive_and_wait();
            }
        });
}

inline void run_limited(const std::vector<std::function<void()>>& jobs, int limit) {
    // The number in <...> would be the largest possible count. The default is big enough for everything.
    std::counting_semaphore<> permits(limit);
    std::vector<std::jthread> threads;
    threads.reserve(jobs.size());
    for (const auto& job : jobs)
        threads.emplace_back([&] {
            permits.acquire();
            // A semaphore has no lock_guard. When more can go wrong than here, write a small RAII class that
            // releases in its destructor. A forgotten permit is gone for good.
            try {
                job();
            } catch (...) {
                // The task says so. In real code at least log it: silent errors cost somebody a weekend.
            }
            permits.release();
        });
    // Alternative: `limit` threads that take jobs from a queue. That is a thread pool, and better for many jobs.
}
