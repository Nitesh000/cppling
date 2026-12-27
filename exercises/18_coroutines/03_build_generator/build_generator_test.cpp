#include "build_generator.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace {

int alive = 0;  // how many Witness objects exist
struct Witness {
    Witness() { ++alive; }
    Witness(const Witness&) = delete;
    ~Witness() { --alive; }
};

Generator<int> count_to(int last, int& steps) {
    Witness w;
    for (int i = 1; i <= last; ++i) {
        ++steps;
        co_yield i;
    }
}

Generator<int> breaks_after_one() {
    co_yield 1;
    throw std::runtime_error("the machine is broken");
}

Generator<std::unique_ptr<int>> boxes() {
    co_yield std::make_unique<int>(1);
    co_yield std::make_unique<int>(2);
}

}  // namespace

TEST_CASE("the values come one after the other") {
    int steps = 0;
    auto g = count_to(3, steps);
    CHECK_MESSAGE(steps == 0, "nothing should run before the first next()");
    CHECK(g.next().value_or(-1) == 1);
    CHECK_MESSAGE(steps == 1, "next() should run to the first co_yield and stop there");
    CHECK(g.next().value_or(-1) == 2);
    CHECK(g.next().value_or(-1) == 3);
    CHECK_FALSE_MESSAGE(g.next().has_value(), "the series is over");
    CHECK_FALSE_MESSAGE(g.next().has_value(), "asking again at the end must be safe");
    CHECK(steps == 3);
}

TEST_CASE("an empty series") {
    int steps = 0;
    auto g = count_to(0, steps);
    CHECK_FALSE(g.next().has_value());
}

TEST_CASE("local variables are destroyed with the generator") {
    alive = 0;
    int steps = 0;
    {
        auto g = count_to(100, steps);
        REQUIRE(g.next().has_value());
        CHECK_MESSAGE(alive == 1, "the coroutine is stopped in the middle, its local variables exist");
    }
    CHECK_MESSAGE(alive == 0, "the generator is gone, so its frame and all local variables should be gone too");
}

TEST_CASE("an exception comes out of next") {
    auto g = breaks_after_one();
    CHECK(g.next().value_or(-1) == 1);
    CHECK_THROWS_AS(g.next(), std::runtime_error);
    CHECK_FALSE_MESSAGE(g.next().has_value(), "after an exception the series has ended");
}

TEST_CASE("moving a generator") {
    CHECK_MESSAGE(!std::is_copy_constructible_v<Generator<int>>, "two copies would destroy the same frame twice");
    CHECK(std::is_nothrow_move_constructible_v<Generator<int>>);
    alive = 0;
    int steps = 0;
    {
        auto a = count_to(5, steps);
        CHECK(a.next().value_or(-1) == 1);
        auto b = std::move(a);
        CHECK_MESSAGE(b.next().value_or(-1) == 2, "the new owner goes on where the old one stopped");
        CHECK_FALSE_MESSAGE(a.next().has_value(), "a generator that was moved from has nothing to give");
        auto c = count_to(5, steps);
        CHECK(c.next().value_or(-1) == 1);
        c = std::move(b);
        CHECK(c.next().value_or(-1) == 3);
    }
    CHECK(alive == 0);
}

TEST_CASE("values that can only be moved") {
    auto g = boxes();
    auto first = g.next();
    REQUIRE(first.has_value());
    CHECK(**first == 1);
    auto second = g.next();
    REQUIRE(second.has_value());
    CHECK(**second == 2);
}
