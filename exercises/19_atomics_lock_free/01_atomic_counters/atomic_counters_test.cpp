#include "atomic_counters.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <barrier>
#include <functional>
#include <latch>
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

TEST_CASE("a single thread") {
    RequestStats s;
    CHECK(s.next_ticket() == 1);
    CHECK(s.next_ticket() == 2);
    s.begin(100);
    s.begin(50);
    CHECK(s.open() == 2);
    CHECK(s.bytes() == 150);
    CHECK_FALSE_MESSAGE(s.finish(), "one request is still open");
    CHECK_MESSAGE(s.finish(), "this was the last one");
    CHECK(s.open() == 0);
}

TEST_CASE("nothing gets lost with four threads") {
    RequestStats s;
    together(4, [&](int) {
        for (int i = 0; i < 5000; ++i) s.begin(3);
    });
    CHECK(s.open() == 20'000);
    CHECK(s.bytes() == 60'000);
}

TEST_CASE("every ticket is unique") {
    RequestStats s;
    std::vector<std::vector<int>> got(4);
    together(4, [&](int t) {
        for (int i = 0; i < 10'000; ++i) got[t].push_back(s.next_ticket());
    });
    std::vector<int> times(40'001, 0);
    int outside = 0;
    for (auto& tickets : got)
        for (int n : tickets) n >= 1 && n <= 40'000 ? ++times[n] : ++outside;
    int twice = 0;
    for (int n : times) twice += n > 1;
    CHECK(outside == 0);
    CHECK_MESSAGE(twice == 0, "some ticket numbers were given to two threads");
}

TEST_CASE("exactly one thread finishes the last request") {
    Watchdog dog("4 threads finish requests in many rounds");
    constexpr int rounds = 3000;
    RequestStats s;
    std::atomic<int> last = 0;
    std::barrier sync(4);
    together(4, [&](int) {
        for (int r = 0; r < rounds; ++r) {
            s.begin(1);
            sync.arrive_and_wait();
            if (s.finish()) ++last;
            sync.arrive_and_wait();
        }
    });
    CHECK_MESSAGE(last == rounds, "in every round, finish() should return true once, not more and not less");
}
