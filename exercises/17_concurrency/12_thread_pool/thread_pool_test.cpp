#include "thread_pool.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <future>
#include <latch>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "watchdog.hpp"

TEST_CASE("results of different types") {
    Watchdog dog("get() on the futures of three jobs");
    ThreadPool pool(2);
    auto number = pool.submit([] { return 42; });
    auto text = pool.submit([] { return std::string("done"); });
    bool ran = false;
    auto nothing = pool.submit([&] { ran = true; });
    CHECK(number.get() == 42);
    CHECK(text.get() == "done");
    nothing.get();
    CHECK(ran);
}

TEST_CASE("submit doesn't wait for the job") {
    Watchdog dog("submit() of a job that waits for something that happens after submit()");
    ThreadPool pool(1);
    std::latch go(1);
    auto f = pool.submit([&] {
        go.wait();
        return 1;
    });
    go.count_down();
    CHECK(f.get() == 1);
}

TEST_CASE("all workers work at the same time, and there are no more than asked for") {
    Watchdog dog("3 jobs meet, so 3 workers must be active at once");
    std::set<std::thread::id> ids;
    std::mutex m;
    {
        ThreadPool pool(3);
        std::latch all_here(3);
        for (int i = 0; i < 3; ++i) pool.submit([&] { all_here.arrive_and_wait(); });
        for (int i = 0; i < 200; ++i)
            pool.submit([&] {
                std::lock_guard lock(m);
                ids.insert(std::this_thread::get_id());
            });
    }
    CHECK(ids.size() <= 3);
    CHECK_MESSAGE(!ids.contains(std::this_thread::get_id()), "a job ran in the thread that called submit()");
}

TEST_CASE("jobs start in order") {
    std::vector<int> order;  // one worker, so no protection needed
    {
        Watchdog dog("the destructor of a pool with one worker and 100 jobs");
        ThreadPool pool(1);
        for (int i = 0; i < 100; ++i) pool.submit([&order, i] { order.push_back(i); });
    }
    REQUIRE_MESSAGE(order.size() == 100, "the destructor finishes all submitted jobs");
    for (int i = 0; i < 100; ++i) REQUIRE(order[i] == i);
}

TEST_CASE("the destructor lets a slow start finish") {
    Watchdog dog("the destructor while 50 jobs are waiting");
    std::atomic<int> finished = 0;
    std::latch go(1);
    std::jthread starter;
    {
        ThreadPool pool(2);
        for (int i = 0; i < 50; ++i)
            pool.submit([&] {
                go.wait();
                ++finished;
            });
        starter = std::jthread([&] { go.count_down(); });
    }
    CHECK(finished == 50);
}

TEST_CASE("an exception travels to the future, and the worker survives") {
    Watchdog dog("a job after a job that threw");
    ThreadPool pool(1);
    auto bad = pool.submit([]() -> int { throw std::invalid_argument("no"); });
    auto good = pool.submit([] { return 1; });
    CHECK_THROWS_AS(bad.get(), std::invalid_argument);
    CHECK(good.get() == 1);
}

TEST_CASE("a job can submit another job") {
    Watchdog dog("submit() from inside a job");
    ThreadPool pool(1);
    auto outer = pool.submit([&] { return pool.submit([] { return 7; }); });
    CHECK(outer.get().get() == 7);
}

TEST_CASE("jobs that own something that can't be copied") {
    Watchdog dog("a job with a unique_ptr");
    ThreadPool pool(1);
    auto f = pool.submit([p = std::make_unique<int>(3)] { return *p; });
    CHECK(f.get() == 3);
}

TEST_CASE("submitting from several threads") {
    Watchdog dog("4 threads submit 250 jobs each");
    std::atomic<int> sum = 0;
    {
        ThreadPool pool(3);
        std::vector<std::jthread> clients;
        for (int t = 0; t < 4; ++t)
            clients.emplace_back([&] {
                for (int i = 0; i < 250; ++i) pool.submit([&] { ++sum; });
            });
    }
    CHECK(sum == 1000);
}
