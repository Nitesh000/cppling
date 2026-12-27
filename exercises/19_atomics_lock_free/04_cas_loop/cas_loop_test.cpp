#include "cas_loop.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <functional>
#include <latch>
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

TEST_CASE("update returns the old value and stores the new one") {
    std::atomic<int> a = 7;
    CHECK(update(a, [](int n) { return n * 3; }) == 7);
    CHECK(a.load() == 21);
}

TEST_CASE("update notices a change that happens while it computes") {
    Watchdog dog("update() after somebody else changed the value");
    std::atomic<int> a = 1;
    int calls = 0;
    int old = update(a, [&](int n) {
        if (++calls == 1) a = 100;  // plays the part of another thread
        return n + 1;
    });
    CHECK_MESSAGE(a.load() == 101, "the other thread wrote 100, and we wanted to add one to whatever is there");
    CHECK_MESSAGE(old == 100, "the old value is the one that was really replaced");
}

TEST_CASE("update with four threads") {
    Watchdog dog("4 threads update one number");
    std::atomic<long> a = 0;
    together(4, [&](int) {
        for (int i = 0; i < 20'000; ++i) update(a, [](long n) { return n + 3; });
    });
    CHECK_MESSAGE(a.load() == 240'000, "changes were lost");
}

TEST_CASE("raise_to") {
    std::atomic<int> highest = 5;
    raise_to(highest, 3);
    CHECK(highest.load() == 5);
    raise_to(highest, 8);
    CHECK(highest.load() == 8);
    raise_to(highest, 8);
    CHECK(highest.load() == 8);
}

TEST_CASE("raise_to never goes down") {
    Watchdog dog("4 threads raise one number");
    std::atomic<int> highest = 0;
    std::atomic<int> too_low = 0;
    together(4, [&](int t) {
        for (int i = 0; i < 20'000; ++i) {
            raise_to(highest, 4 * i + t);
            if (highest < 4 * i + t) ++too_low;
        }
    });
    CHECK(highest.load() == 79'999);
    CHECK_MESSAGE(too_low.load() == 0, "a smaller value has replaced a larger one");
}

TEST_CASE("take_tickets") {
    std::atomic<int> left = 5;
    CHECK(take_tickets(left, 3));
    CHECK(left.load() == 2);
    CHECK_FALSE(take_tickets(left, 3));
    CHECK_MESSAGE(left.load() == 2, "a refused customer takes nothing");
    CHECK_MESSAGE(take_tickets(left, 2), "exactly as many as are left");
    CHECK(left.load() == 0);
}

TEST_CASE("no ticket is sold twice") {
    Watchdog dog("3 threads buy tickets");
    std::atomic<int> left = 50'000;
    std::atomic<int> sold = 0, negative = 0;
    together(4, [&](int t) {
        if (t == 3) {
            while (left > 0)
                if (left < 0) ++negative;
            for (int i = 0; i < 1000; ++i)
                if (left < 0) ++negative;
            return;
        }
        while (take_tickets(left, 1)) ++sold;
        for (int i = 0; i < 1000; ++i)
            if (take_tickets(left, 2)) ++sold;
    });
    CHECK_MESSAGE(sold.load() == 50'000, "50000 tickets were for sale");
    CHECK(left.load() == 0);
    CHECK_MESSAGE(negative.load() == 0, "somebody has seen a negative number of tickets");
}
