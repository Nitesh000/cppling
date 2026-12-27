#include "jthread_basics.hpp"

#include <doctest/doctest.h>

#include <functional>
#include <latch>
#include <thread>
#include <vector>

#include "watchdog.hpp"

TEST_CASE("run_all has finished every job when it returns") {
    std::vector<int> done(5, 0);
    std::vector<std::function<void()>> jobs;
    for (int i = 0; i < 5; ++i) jobs.push_back([&done, i] { done[i] += 1; });
    run_all(jobs);
    for (int i = 0; i < 5; ++i) {
        CAPTURE(i);
        CHECK_MESSAGE(done[i] == 1, "every job runs exactly once");
    }
}

TEST_CASE("run_all runs the jobs at the same time") {
    Watchdog dog("each of the 4 jobs waits until all 4 have started. One after the other, that never happens");
    std::latch all_here(4);
    run_all(std::vector<std::function<void()>>(4, [&] { all_here.arrive_and_wait(); }));
    CHECK_MESSAGE(all_here.try_wait(), "all 4 jobs should have started");
}

TEST_CASE("the jobs run in threads of their own") {
    std::thread::id job;
    run_all({[&] { job = std::this_thread::get_id(); }});
    CHECK(job != std::thread::id{});
    CHECK_MESSAGE(job != std::this_thread::get_id(), "the job ran in the thread of the caller");
}

TEST_CASE("no jobs, nothing to do") {
    run_all({});
    CHECK(map_parallel({}, [](int n) { return long{n}; }).empty());
}

TEST_CASE("map_parallel keeps the order") {
    CHECK(map_parallel({3, 1, 2}, [](int n) { return n * 10L; }) == std::vector<long>{30, 10, 20});
    // The first number is held back until the last one is finished.
    Watchdog dog("the call for the first number waits for the last one, so they must run at the same time");
    std::latch last_done(1);
    auto r = map_parallel({1, 2, 3, 4}, [&](int n) {
        if (n == 1) last_done.wait();
        if (n == 4) last_done.count_down();
        return n * n * 1L;
    });
    CHECK(r == std::vector<long>{1, 4, 9, 16});
}
