#include "meeting_points.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <atomic>
#include <barrier>
#include <functional>
#include <stdexcept>
#include <thread>
#include <vector>

#include "watchdog.hpp"

TEST_CASE("round_done runs once after every round") {
    Watchdog dog("a simulation with 3 workers and 4 rounds");
    std::atomic<int> steps = 0;
    std::vector<int> rounds, steps_so_far;
    simulate(3, 4, [&](int, int) { ++steps; },
             [&](int round) {
                 rounds.push_back(round);
                 steps_so_far.push_back(steps);
             });
    CHECK(rounds == std::vector<int>{0, 1, 2, 3});
    const std::vector<int> expected{3, 6, 9, 12};
    CHECK_MESSAGE(steps_so_far == expected,
                  "round_done must run after all steps of its round, and before the first step of the next");
}

TEST_CASE("workers use what their neighbours computed in the previous round") {
    Watchdog dog("a simulation with 4 workers and 100 rounds");
    // Every cell becomes the maximum of itself and its left neighbour. The 7 travels around the circle.
    std::vector<int> now{7, 0, 0, 0}, next(4);
    simulate(4, 100, [&](int w, int) { next[w] = std::max(now[w], now[(w + 3) % 4]) + 1; }, [&](int) { now = next; });
    CHECK(now == std::vector<int>{107, 107, 107, 107});
}

TEST_CASE("at most 3 jobs are active, and all 3 permits are used") {
    Watchdog dog("9 jobs with limit 3, which meet in groups of 3");
    std::barrier group(3);
    std::atomic<int> active = 0, too_many = 0, finished = 0;
    std::vector<std::function<void()>> jobs(9, [&] {
        if (++active > 3) ++too_many;
        group.arrive_and_wait();
        --active;
        ++finished;
    });
    run_limited(jobs, 3);
    CHECK(finished == 9);
    CHECK_MESSAGE(too_many == 0, "more than 3 jobs were active at the same time");
}

TEST_CASE("with limit 1 the jobs never overlap") {
    Watchdog dog("20 jobs with limit 1");
    int unprotected = 0;  // no atomic, no mutex: the limit is the protection
    run_limited(std::vector<std::function<void()>>(20, [&] { ++unprotected; }), 1);
    CHECK(unprotected == 20);
}

TEST_CASE("a job that throws gives its permit back") {
    Watchdog dog("5 jobs throw, with limit 2. Then 5 more jobs want a permit");
    std::atomic<int> finished = 0;
    std::vector<std::function<void()>> jobs(5, [] { throw std::runtime_error("oops"); });
    jobs.insert(jobs.end(), 5, [&] { ++finished; });
    run_limited(jobs, 2);
    CHECK(finished == 5);
}
