#include "stop_politely.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <latch>
#include <optional>
#include <semaphore>
#include <stop_token>
#include <thread>

#include "watchdog.hpp"

TEST_CASE("find_first finds the first match") {
    CHECK(find_first({}, 1, [](long n) { return n * n > 50; }) == 8);
    CHECK_MESSAGE(find_first({}, 10, [](long n) { return n % 5 == 0; }) == 10, "the start counts too");
}

TEST_CASE("find_first gives up on request") {
    Watchdog dog("find_first was asked to stop, but goes on searching");
    std::stop_source source;
    std::latch searching(1);
    std::optional<long> result = 1;
    {
        std::jthread t([&] {
            result = find_first(source.get_token(), 0, [&](long n) {
                if (n == 100) searching.count_down();
                return false;
            });
        });
        searching.wait();
        source.request_stop();
    }
    CHECK(result == std::nullopt);
}

TEST_CASE("the job runs once per trigger, in another thread") {
    Watchdog dog("waiting until the job has run 3 times");
    std::atomic<int> runs = 0;
    std::counting_semaphore<> ran(0);
    std::thread::id worker;
    {
        Background b([&] {
            worker = std::this_thread::get_id();
            ++runs;
            ran.release();
        });
        for (int i = 0; i < 3; ++i) b.trigger();
        for (int i = 0; i < 3; ++i) ran.acquire();
    }
    CHECK(runs == 3);
    CHECK_MESSAGE(worker != std::this_thread::get_id(), "the job ran in the thread that called trigger()");
}

TEST_CASE("without a trigger, no job") {
    Watchdog dog("the destructor of a Background that has never done anything");
    std::atomic<int> runs = 0;
    { Background b([&] { ++runs; }); }
    CHECK(runs == 0);
}

TEST_CASE("trigger doesn't wait for a running job") {
    Watchdog dog("trigger() while the job is running");
    std::binary_semaphore started(0), go_on(0);
    std::atomic<int> runs = 0;
    Background b([&] {
        started.release();
        go_on.acquire();
        ++runs;
    });
    b.trigger();
    started.acquire();
    b.trigger();  // the first job is stuck until go_on
    CHECK(runs == 0);
    go_on.release();
    started.acquire();  // the second trigger was not forgotten
    CHECK(runs == 1);
    go_on.release();
}

TEST_CASE("the destructor finishes the running job") {
    Watchdog dog("the destructor while a job is running");
    std::latch started(1);
    int steps = 0;
    {
        Background b([&] {
            started.count_down();
            for (int i = 0; i < 1000; ++i) ++steps;
        });
        b.trigger();
        started.wait();
    }
    CHECK_MESSAGE(steps == 1000, "after the destructor, no job may be running any more");
}
