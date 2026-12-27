#include "higher_order.hpp"

#include <doctest/doctest.h>

#include <functional>
#include <string>
#include <vector>

static std::string show(const std::vector<int>& numbers) {
    std::string text;
    for (int n : numbers) text += std::to_string(n) + " ";
    return text;
}

#define REQUIRE_FUNCTION(f) REQUIRE_MESSAGE(static_cast<bool>(f), "an empty std::function came back, nothing is in it")

TEST_CASE("multiplier returns a function that multiplies") {
    const auto triple = multiplier(3);
    REQUIRE_FUNCTION(triple);
    CHECK(triple(5) == 15);
    CHECK(triple(-2) == -6);
}

TEST_CASE("two multipliers don't get in each other's way") {
    const auto twice = multiplier(2);
    const auto tenfold = multiplier(10);
    REQUIRE_FUNCTION(twice);
    REQUIRE_FUNCTION(tenfold);
    CHECK(twice(7) == 14);
    CHECK(tenfold(7) == 70);
    CHECK(twice(8) == 16);
}

TEST_CASE("chain applies the first function first") {
    const auto add_one = [](int n) { return n + 1; };
    const auto triple = [](int n) { return n * 3; };
    const auto add_then_triple = chain(add_one, triple);
    const auto triple_then_add = chain(triple, add_one);
    REQUIRE_FUNCTION(add_then_triple);
    REQUIRE_FUNCTION(triple_then_add);
    CHECK_MESSAGE(add_then_triple(4) == 15, "4 + 1 is 5, times 3 is 15");
    CHECK_MESSAGE(triple_then_add(4) == 13, "4 times 3 is 12, plus 1 is 13");
}

TEST_CASE("a chain can be part of another chain") {
    const auto add_one = [](int n) { return n + 1; };
    const auto add_two = chain(add_one, add_one);
    REQUIRE_FUNCTION(add_two);
    const auto add_four = chain(add_two, add_two);
    REQUIRE_FUNCTION(add_four);
    CHECK(add_four(10) == 14);
}

TEST_CASE("a counter remembers how often it was called") {
    const auto count = make_counter();
    REQUIRE_FUNCTION(count);
    CHECK(count() == 1);
    CHECK(count() == 2);
    CHECK(count() == 3);
}

TEST_CASE("every counter counts for itself") {
    const auto a = make_counter();
    REQUIRE_FUNCTION(a);
    a();
    a();
    const auto b = make_counter();
    CHECK_MESSAGE(b() == 1, "a new counter starts at 1");
    CHECK_MESSAGE(a() == 3, "and the old one goes on where it was");
}

TEST_CASE("filter keeps what the function wants") {
    CHECK(show(filter({1, 2, 3, 4, 5, 6}, [](int n) { return n % 2 == 0; })) == "2 4 6 ");
    const int limit{3};
    CHECK(show(filter({5, 1, 4, 3}, [limit](int n) { return n > limit; })) == "5 4 ");
}

TEST_CASE("filter can keep nothing or everything") {
    CHECK(show(filter({1, 2}, [](int) { return false; })) == "");
    CHECK(show(filter({1, 2}, [](int) { return true; })) == "1 2 ");
    CHECK(show(filter({}, [](int) { return true; })) == "");
}
