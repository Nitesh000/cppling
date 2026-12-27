#include "aba_stack.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cstdint>
#include <latch>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

#include "watchdog.hpp"

namespace {
constexpr std::uint32_t nothing = 999;

// Calls f once, at the dangerous moment of the next pop.
template <class F>
void disturb_next_pop(IndexStack& s, F f) {
    s.before_swap = [&s, f] {
        auto g = f;                // the assignment below destroys this lambda
        s.before_swap = nullptr;   // the pops inside f are not disturbed
        g();
    };
}
}  // namespace

TEST_CASE("last in, first out") {
    IndexStack s(3);
    CHECK_FALSE(s.pop().has_value());
    for (std::uint32_t i : {0u, 1u, 2u}) s.push(i);
    CHECK(s.pop().value_or(nothing) == 2);
    s.push(2);
    CHECK(s.pop().value_or(nothing) == 2);
    CHECK(s.pop().value_or(nothing) == 1);
    CHECK(s.pop().value_or(nothing) == 0);
    CHECK_FALSE(s.pop().has_value());
}

TEST_CASE("the tests can look into pop") {
    IndexStack s(1);
    s.push(0);
    int calls = 0;
    s.before_swap = [&] { ++calls; };
    CHECK(s.pop().value_or(nothing) == 0);
    CHECK_MESSAGE(calls >= 1, "pop() should still call before_swap");
}

TEST_CASE("another thread pops the head") {
    IndexStack s(3);
    for (std::uint32_t i : {2u, 1u, 0u}) s.push(i);
    std::uint32_t theirs = nothing;
    disturb_next_pop(s, [&] { theirs = s.pop().value_or(nothing); });
    CHECK(s.pop().value_or(nothing) == 1);
    CHECK(theirs == 0);
}

TEST_CASE("the head goes away and comes back") {
    Watchdog dog("pop() after the stack has changed in the meantime");
    IndexStack s(3);
    for (std::uint32_t i : {2u, 1u, 0u}) s.push(i);  // 0 is on top
    std::uint32_t theirs = nothing;
    disturb_next_pop(s, [&] {
        (void)s.pop();                       // 0
        theirs = s.pop().value_or(nothing);  // 1, and they keep it
        s.push(0);
    });
    std::uint32_t ours = s.pop().value_or(nothing);
    CHECK(theirs == 1);
    CHECK(ours == 0);
    auto next = s.pop().value_or(nothing);
    CHECK_MESSAGE(next != 1, "block 1 belongs to the other thread, and now it is given away a second time");
    CHECK_MESSAGE(next == 2, "only block 2 should be left");
    CHECK_FALSE(s.pop().has_value());
}

TEST_CASE("no block has two owners") {
    Watchdog dog("4 threads take blocks and give them back");
    IndexStack s(6);
    for (std::uint32_t i = 0; i < 6; ++i) s.push(i);
    std::vector<int> content(6);  // normal memory: only the owner of a block may touch it
    std::vector<std::atomic<bool>> taken(6);
    std::atomic<int> two_owners = 0;
    {
        std::latch start(4);
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&] {
                start.arrive_and_wait();
                for (int i = 0; i < 5000; ++i) {
                    auto a = s.pop();
                    auto b = s.pop();
                    for (auto& x : {a, b})
                        if (x) {
                            if (taken[*x].exchange(true, std::memory_order_relaxed)) ++two_owners;
                            ++content[*x];
                        }
                    for (auto& x : {a, b})
                        if (x) {
                            taken[*x].store(false, std::memory_order_relaxed);
                            s.push(*x);
                        }
                }
            });
    }
    CHECK(two_owners == 0);
    int left = 0;
    while (left < 100 && s.pop()) ++left;
    CHECK_MESSAGE(left == 6, "all 6 blocks should be back in the stack");
}
