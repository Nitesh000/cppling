#include "spsc_cached_ring.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {
// Works like std::atomic, but counts the expensive loads and knows its address. The
// counters are only used in tests with one thread.
long acquire_loads = 0;
std::vector<std::uintptr_t> addresses;

template <class T>
class CountingAtomic {
public:
    CountingAtomic(T v = T{}) : value_(v) { addresses.push_back(reinterpret_cast<std::uintptr_t>(this)); }
    T load(std::memory_order order = std::memory_order_seq_cst) const {
        if (order != std::memory_order_relaxed) ++acquire_loads;
        return value_.load(order);
    }
    void store(T v, std::memory_order order = std::memory_order_seq_cst) { value_.store(v, order); }

private:
    std::atomic<T> value_;
};
}  // namespace

TEST_CASE("first in, first out") {
    SpscRing<std::string, 4> ring;
    std::string out;
    CHECK_FALSE(ring.pop(out));
    CHECK(ring.push("a"));
    CHECK(ring.push("b"));
    CHECK(ring.pop(out));
    CHECK(out == "a");
    CHECK(ring.pop(out));
    CHECK(out == "b");
    CHECK_FALSE(ring.pop(out));
}

TEST_CASE("a full ring refuses, and accepts again after a pop") {
    SpscRing<int, 4> ring;
    int out = 0;
    for (int round = 0; round < 10; ++round) {
        CAPTURE(round);
        for (int i = 0; i < 4; ++i) CHECK(ring.push(i));
        CHECK_FALSE(ring.push(99));
        CHECK(ring.pop(out));
        CHECK(out == 0);
        CHECK(ring.push(4));
        CHECK_FALSE(ring.push(99));
        for (int i = 1; i <= 4; ++i) {
            CHECK(ring.pop(out));
            CHECK(out == i);
        }
        CHECK_FALSE(ring.pop(out));
    }
}

TEST_CASE("nothing is lost or mixed up between two threads") {
    constexpr int n = 200'000;
    SpscRing<int, 1024> ring;
    std::thread producer([&] {
        for (int i = 0; i < n; ++i)
            while (!ring.push(i)) std::this_thread::yield();
    });
    int wrong = 0;
    for (int expected = 0; expected < n; ++expected) {
        int value = -1;
        while (!ring.pop(value)) std::this_thread::yield();
        if (value != expected) ++wrong;
    }
    producer.join();
    CHECK(wrong == 0);
}

TEST_CASE("the index of the other side is rarely loaded") {
    SpscRing<int, 1024, CountingAtomic> ring;
    acquire_loads = 0;
    for (int i = 0; i < 1000; ++i) REQUIRE(ring.push(i));
    const long by_push = acquire_loads;
    acquire_loads = 0;
    int out = 0;
    for (int i = 0; i < 1000; ++i) REQUIRE(ring.pop(out));
    const long by_pop = acquire_loads;
    CHECK_MESSAGE(by_push <= 5, "1000 pushes loaded an index of the other thread ", by_push, " times");
    CHECK_MESSAGE(by_pop <= 5, "1000 pops loaded an index of the other thread ", by_pop, " times");
}

TEST_CASE("the two sides don't share a cache line") {
    addresses.clear();
    const auto ring = std::make_unique<SpscRing<int, 8, CountingAtomic>>();
    REQUIRE_MESSAGE(addresses.size() == 2, "there should be two atomic indexes");
    const auto distance = addresses[0] < addresses[1] ? addresses[1] - addresses[0] : addresses[0] - addresses[1];
    CHECK_MESSAGE(distance >= 64, "the two indexes are only ", distance, " bytes apart");
}
