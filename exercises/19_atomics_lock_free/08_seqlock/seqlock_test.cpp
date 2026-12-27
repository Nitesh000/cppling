#include "seqlock.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <thread>
#include <vector>

#include "watchdog.hpp"

namespace {
// All three fields belong together, so a mixture of two quotes can be recognised.
Quote quote(long n) { return {n, n + 1, 2 * n}; }
bool consistent(const Quote& q) { return q.ask == q.bid + 1 && q.volume == 2 * q.bid; }
}  // namespace

TEST_CASE("a quote comes back as it was stored") {
    Watchdog dog("load() without any writer");
    QuoteBoard b;
    CHECK(b.sequence() == 0);
    for (long n : {5L, 7L}) {
        b.store(quote(n));
        const Quote q = b.load();
        CHECK(q.bid == n);
        CHECK(q.ask == n + 1);
        CHECK(q.volume == 2 * n);
        CHECK_MESSAGE(b.try_load().has_value(), "nobody is writing, so the first attempt should succeed");
    }
    CHECK_MESSAGE(b.sequence() == 4, "2 stores, and each moves the sequence by 2");
}

TEST_CASE("readers never see a mixture of two quotes") {
    Watchdog dog("one writer and 3 readers");
    QuoteBoard b;
    b.store(quote(0));
    std::atomic<bool> stop = false;
    std::atomic<int> mixed = 0, backwards = 0, ready = 0;
    {
        std::vector<std::jthread> readers;
        for (int r = 0; r < 3; ++r)
            readers.emplace_back([&, r] {
                long last = 0;
                for (int i = 0; i == 0 || !stop; ++i) {
                    Quote q;
                    if (r == 0) {
                        auto maybe = b.try_load();
                        if (i == 0) ++ready;
                        if (!maybe) continue;
                        q = *maybe;
                    } else {
                        q = b.load();
                        if (i == 0) ++ready;
                    }
                    if (!consistent(q)) ++mixed;
                    if (q.bid < last) ++backwards;
                    last = q.bid;
                }
            });
        while (ready < 3) std::this_thread::yield();
        for (long n = 1; n <= 40'000; ++n) {
            b.store(quote(n));
            if (n % 64 == 0) std::this_thread::yield();
        }
        stop = true;
    }
    CHECK_MESSAGE(mixed == 0, "a reader got fields from different quotes");
    CHECK_MESSAGE(backwards == 0, "a reader saw an old quote after a newer one");
    CHECK(b.load().bid == 40'000);
    CHECK(b.sequence() == 2 * 40'001);
}
