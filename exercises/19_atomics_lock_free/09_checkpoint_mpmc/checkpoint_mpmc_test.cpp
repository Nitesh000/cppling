#include "checkpoint_mpmc.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cstddef>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "watchdog.hpp"

TEST_CASE("first in, first out") {
    Watchdog dog("a single thread");
    MpmcQueue<std::string> q(4);
    CHECK_FALSE_MESSAGE(q.try_pop().has_value(), "a new queue is empty");
    CHECK(q.try_push("a"));
    CHECK(q.try_push("b"));
    CHECK(q.try_pop().value_or("nothing") == "a");
    CHECK(q.try_push("c"));
    CHECK(q.try_pop().value_or("nothing") == "b");
    CHECK(q.try_pop().value_or("nothing") == "c");
    CHECK_FALSE(q.try_pop().has_value());
}

TEST_CASE("a full queue refuses, and counts") {
    Watchdog dog("a full queue");
    for (std::size_t capacity : {2u, 3u, 8u}) {
        CAPTURE(capacity);
        MpmcQueue<int> q(capacity);
        std::size_t stored = 0;
        while (stored < 100 && q.try_push(static_cast<int>(stored))) ++stored;
        CHECK_MESSAGE(stored == capacity, "the queue should hold exactly as many values as its capacity");
        CHECK(q.accepted() == capacity);
        CHECK(q.refused() == 1);
        CHECK(q.try_pop().value_or(-1) == 0);
        CHECK_MESSAGE(q.try_push(77), "one slot is free again");
        CHECK_FALSE(q.try_push(78));
        CHECK(q.accepted() == capacity + 1);
        CHECK(q.refused() == 2);
    }
}

TEST_CASE("a refused value isn't lost") {
    Watchdog dog("a full queue");
    MpmcQueue<std::unique_ptr<int>> q(2);
    CHECK(q.try_push(std::make_unique<int>(1)));
    CHECK(q.try_push(std::make_unique<int>(2)));
    auto mine = std::make_unique<int>(3);
    CHECK_FALSE(q.try_push(std::move(mine)));
    CHECK_MESSAGE(mine != nullptr, "try_push took the value although the queue was full");
}

TEST_CASE("many times around the ring") {
    Watchdog dog("1000 rounds in a single thread");
    MpmcQueue<int> q(3);
    int wrong = 0;
    for (int i = 0; i < 1000; ++i) {
        wrong += !q.try_push(2 * i);
        wrong += !q.try_push(2 * i + 1);
        wrong += q.try_pop().value_or(-1) != 2 * i;
        wrong += q.try_pop().value_or(-1) != 2 * i + 1;
        wrong += q.try_pop().has_value();
    }
    CHECK(wrong == 0);
}

TEST_CASE("three producers and three consumers") {
    Watchdog dog("15000 values through a small queue");
    constexpr int each = 5000;
    MpmcQueue<std::unique_ptr<int>> q(8);
    REQUIRE(q.try_push(std::make_unique<int>(0)));  // the threads would wait for ever if this didn't work
    REQUIRE(q.try_pop().has_value());
    std::vector<std::atomic<int>> seen(3 * each);
    std::atomic<int> popped = 0, out_of_order = 0, empty_values = 0;
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 3; ++t) {
            threads.emplace_back([&, t] {
                for (int i = 0; i < each; ++i) {
                    auto p = std::make_unique<int>(t * each + i);
                    while (!q.try_push(std::move(p))) std::this_thread::yield();
                }
            });
            threads.emplace_back([&] {
                std::vector<int> last(3, -1);  // per producer
                while (popped < 3 * each) {
                    auto p = q.try_pop();
                    if (!p) {
                        std::this_thread::yield();
                        continue;
                    }
                    ++popped;
                    if (!*p) {
                        ++empty_values;
                        continue;
                    }
                    int n = **p;
                    ++seen[n];
                    if (n <= last[n / each]) ++out_of_order;
                    last[n / each] = n;
                }
            });
        }
    }
    int not_once = 0;
    for (auto& s : seen) not_once += s != 1;
    CHECK(empty_values == 0);
    CHECK_MESSAGE(not_once == 0, "every value should come out exactly once");
    CHECK_MESSAGE(out_of_order == 0, "one consumer should see the values of one producer in their order");
    CHECK(q.accepted() == 3 * each + 1);
}
