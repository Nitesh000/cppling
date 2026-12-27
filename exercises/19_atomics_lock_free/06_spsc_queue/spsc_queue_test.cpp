#include "spsc_queue.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "watchdog.hpp"

TEST_CASE("first in, first out") {
    SpscQueue<std::string> q(4);
    CHECK_FALSE_MESSAGE(q.try_pop().has_value(), "a new queue is empty");
    CHECK(q.try_push("a"));
    CHECK(q.try_push("b"));
    CHECK(q.try_pop().value_or("nothing") == "a");
    CHECK(q.try_pop().value_or("nothing") == "b");
    CHECK_FALSE(q.try_pop().has_value());
}

TEST_CASE("a full queue") {
    SpscQueue<int> q(3);
    CHECK(q.try_push(1));
    CHECK(q.try_push(2));
    CHECK_MESSAGE(q.try_push(3), "a queue with capacity 3 has room for three, not for two");
    CHECK_FALSE_MESSAGE(q.try_push(4), "the queue is full");
    CHECK(q.try_pop().value_or(-1) == 1);
    CHECK_MESSAGE(q.try_push(5), "one slot is free again");
    CHECK(q.try_pop().value_or(-1) == 2);
    CHECK(q.try_pop().value_or(-1) == 3);
    CHECK(q.try_pop().value_or(-1) == 5);
    CHECK_FALSE(q.try_pop().has_value());
}

TEST_CASE("a refused value isn't lost") {
    SpscQueue<std::unique_ptr<int>> q(1);
    CHECK(q.try_push(std::make_unique<int>(1)));
    auto mine = std::make_unique<int>(2);
    CHECK_FALSE(q.try_push(std::move(mine)));
    REQUIRE_MESSAGE(mine != nullptr, "try_push took the value although the queue was full");
    CHECK(*mine == 2);
}

TEST_CASE("many times around the ring") {
    SpscQueue<int> q(3);
    int wrong = 0;
    for (int i = 0; i < 1000; ++i) {
        wrong += !q.try_push(2 * i);
        wrong += !q.try_push(2 * i + 1);
        wrong += q.try_pop().value_or(-1) != 2 * i;
        wrong += q.try_pop().value_or(-1) != 2 * i + 1;
    }
    CHECK(wrong == 0);
}

TEST_CASE("two threads") {
    Watchdog dog("20000 values from one thread to the other");
    constexpr int count = 20'000;
    SpscQueue<std::unique_ptr<int>> q(8);
    REQUIRE(q.try_push(std::make_unique<int>(0)));
    REQUIRE(q.try_pop().has_value());
    int wrong = 0;
    {
        std::jthread producer([&] {
            for (int i = 0; i < count; ++i) {
                auto p = std::make_unique<int>(i);
                while (!q.try_push(std::move(p))) std::this_thread::yield();
            }
        });
        for (int i = 0; i < count; ++i) {
            auto p = q.try_pop();
            while (!p) {
                std::this_thread::yield();
                p = q.try_pop();
            }
            wrong += !*p || **p != i;
        }
    }
    CHECK_MESSAGE(wrong == 0, "values are missing, doubled or in the wrong order");
}
