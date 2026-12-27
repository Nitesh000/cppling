#include "closable_queue.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <optional>
#include <thread>
#include <vector>

#include "watchdog.hpp"

TEST_CASE("first in, first out") {
    Watchdog dog("push and pop in a single thread");
    ClosableQueue<int> q(3);
    CHECK(q.push(1));
    CHECK(q.push(2));
    CHECK(q.push(3));
    q.close();  // so that a pop too many doesn't wait
    CHECK(q.pop() == 1);
    CHECK(q.pop() == 2);
    CHECK_MESSAGE(q.pop() == 3, "items that were in the queue before close() are still delivered");
    CHECK_MESSAGE(q.pop() == std::nullopt, "closed and empty");
    CHECK(q.pop() == std::nullopt);
}

TEST_CASE("a closed queue takes nothing") {
    Watchdog dog("push after close");
    ClosableQueue<int> q(3);
    q.close();
    q.close();
    CHECK_FALSE(q.push(1));
    CHECK(q.pop() == std::nullopt);
}

TEST_CASE("pop waits for an item") {
    Watchdog dog("pop(), while another thread pushes");
    ClosableQueue<int> q(1);
    std::optional<int> got;
    {
        std::jthread consumer([&] { got = q.pop(); });
        CHECK(q.push(9));
    }
    CHECK(got == 9);
}

TEST_CASE("the queue never holds more than its capacity") {
    Watchdog dog("a fast producer, and a consumer that counts");
    // `pushed` is raised after each push, `popped` before each pop. So pushed - popped never exceeds the number of
    // items in the queue, and that number may not exceed the capacity.
    ClosableQueue<int> q(2);
    std::atomic<int> pushed = 0, popped = 0;
    int most = 0;
    std::jthread producer([&] {
        for (int i = 0; i < 1000; ++i) {
            q.push(i);
            ++pushed;
        }
        q.close();
    });
    // Give the producer every chance to go too far before we take the first item.
    while (pushed < 2) std::this_thread::yield();
    for (int i = 0; i < 2000; ++i) {
        std::this_thread::yield();
        most = std::max(most, pushed.load());
    }
    CHECK_MESSAGE(most == 2, "with capacity 2, the third push has to wait until somebody pops");
    int wrong = 0;
    for (int i = 0; i < 1000; ++i) {
        ++popped;
        wrong += q.pop() != i;
        most = std::max(most, pushed - popped);
    }
    CHECK(wrong == 0);
    CHECK(most == 2);
}

TEST_CASE("close wakes up all consumers") {
    Watchdog dog("3 consumers wait at an empty queue, then it is closed");
    ClosableQueue<int> q(1);
    std::atomic<int> got_nothing = 0;
    {
        std::vector<std::jthread> consumers;
        for (int i = 0; i < 3; ++i)
            consumers.emplace_back([&] {
                if (!q.pop()) ++got_nothing;
            });
        for (int i = 0; i < 2000; ++i) std::this_thread::yield();
        q.close();
    }
    CHECK(got_nothing == 3);
}

TEST_CASE("close wakes up producers that wait at a full queue") {
    Watchdog dog("2 producers wait at a full queue, then it is closed");
    ClosableQueue<int> q(1);
    CHECK(q.push(1));
    std::atomic<int> refused = 0;
    {
        std::vector<std::jthread> producers;
        for (int i = 0; i < 2; ++i)
            producers.emplace_back([&] {
                if (!q.push(2)) ++refused;
            });
        for (int i = 0; i < 2000; ++i) std::this_thread::yield();
        q.close();
    }
    CHECK(refused == 2);
    CHECK(q.pop() == 1);
    CHECK_MESSAGE(q.pop() == std::nullopt, "a refused item must not end up in the queue");
}

TEST_CASE("items that can't be copied") {
    Watchdog dog("push and pop a unique_ptr");
    ClosableQueue<std::unique_ptr<int>> q(1);
    CHECK(q.push(std::make_unique<int>(5)));
    q.close();
    auto p = q.pop();
    REQUIRE(p.has_value());
    CHECK(**p == 5);
}

TEST_CASE("many producers and many consumers") {
    Watchdog dog("3 producers, 3 consumers, 3000 items");
    ClosableQueue<int> q(4);
    std::atomic<long> sum = 0;
    std::atomic<int> count = 0;
    {
        std::vector<std::jthread> consumers;
        for (int i = 0; i < 3; ++i)
            consumers.emplace_back([&] {
                while (auto v = q.pop()) {
                    sum += *v;
                    ++count;
                }
            });
        {
            std::vector<std::jthread> producers;
            for (int i = 0; i < 3; ++i)
                producers.emplace_back([&] {
                    for (int n = 1; n <= 1000; ++n) q.push(n);
                });
        }
        q.close();
    }
    CHECK(count == 3000);
    CHECK(sum == 3 * 500'500L);
}
