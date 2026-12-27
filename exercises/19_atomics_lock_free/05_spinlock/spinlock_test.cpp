#include "spinlock.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <functional>
#include <latch>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "watchdog.hpp"

namespace {
void together(int n, const std::function<void(int)>& f) {
    std::latch start(n);
    std::vector<std::jthread> threads;
    for (int i = 0; i < n; ++i)
        threads.emplace_back([&, i] {
            start.arrive_and_wait();
            f(i);
        });
}
}  // namespace

TEST_CASE("try_lock") {
    Watchdog dog("try_lock() must never wait");
    SpinLock l;
    CHECK_MESSAGE(l.try_lock(), "a new lock is free");
    CHECK_FALSE_MESSAGE(l.try_lock(), "it is locked now");
    l.unlock();
    CHECK_MESSAGE(l.try_lock(), "after unlock() it is free again");
    l.unlock();
}

TEST_CASE("lock waits until the lock is free") {
    Watchdog dog("lock() after another thread has called unlock()");
    SpinLock l;
    std::string log;  // protected by l
    l.lock();
    {
        std::latch waiting(1);
        std::jthread t([&] {
            waiting.count_down();
            std::lock_guard guard(l);
            log += 'b';
        });
        waiting.wait();
        for (int i = 0; i < 100; ++i) std::this_thread::yield();
        log += 'a';
        l.unlock();
    }
    CHECK(log == "ab");
}

TEST_CASE("the lock protects normal variables") {
    Watchdog dog("4 threads take the lock in turns");
    SpinLock l;
    int counter = 0;
    std::string text;
    together(4, [&](int) {
        for (int i = 0; i < 3000; ++i) {
            std::lock_guard guard(l);
            ++counter;
            if (i % 1000 == 0) text += '.';
        }
    });
    CHECK(counter == 12'000);
    CHECK(text.size() == 12);
}

TEST_CASE("two locks with scoped_lock") {
    Watchdog dog("std::scoped_lock with two spinlocks, in both orders");
    SpinLock a, b;
    int counter = 0;
    together(2, [&](int t) {
        for (int i = 0; i < 2000; ++i) {
            if (t == 0) {
                std::scoped_lock guard(a, b);
                ++counter;
            } else {
                std::scoped_lock guard(b, a);
                ++counter;
            }
        }
    });
    CHECK(counter == 4000);
}
