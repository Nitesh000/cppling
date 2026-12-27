#include "number_text.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdlib>
#include <limits>
#include <new>
#include <optional>
#include <string>
#include <vector>

namespace {
long allocations = 0;
}

// Every `new` in this program comes through here, so we can count.
void* operator new(std::size_t size) {
    ++allocations;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

TEST_CASE("numbers are added up") {
    CHECK(sum_csv("10,-20,30") == 20);
    CHECK(sum_csv("7") == 7);
    CHECK(sum_csv("0,0") == 0);
    CHECK_MESSAGE(sum_csv("") == 0, "an empty text has no numbers");
    CHECK_MESSAGE(sum_csv("2147483647,2147483647") == 4294967294, "each fits into an int, the sum doesn't have to");
    CHECK(sum_csv("-2147483648") == -2147483648LL);
}

TEST_CASE("parts that aren't exactly a number are refused") {
    for (const std::string bad : {"x", "1,x,2", "12abc", "1,2 ", " 1", "1, 2", "+5", "1.5", "0x10", "-", "--1"}) {
        CAPTURE(bad);
        CHECK_FALSE(sum_csv(bad).has_value());
    }
}

TEST_CASE("empty parts are refused") {
    for (const std::string bad : {",", "1,", ",1", "1,,2"}) {
        CAPTURE(bad);
        CHECK_FALSE(sum_csv(bad).has_value());
    }
}

TEST_CASE("numbers that don't fit into an int are refused") {
    CHECK_FALSE(sum_csv("2147483648").has_value());
    CHECK_FALSE(sum_csv("1,99999999999999999999999").has_value());
}

TEST_CASE("only the given characters are read") {
    const std::string text = "1,2,345";
    CHECK_MESSAGE(sum_csv(std::string_view(text).substr(0, 5)) == 6, "a string_view of 1,2,3 without the 45");
}

TEST_CASE("numbers are appended") {
    std::string out = "row:";
    append_csv(out, std::vector<int>{1, -22, 333});
    CHECK(out == "row:1,-22,333");
    append_csv(out, {});
    CHECK(out == "row:1,-22,333");
    std::string extremes;
    append_csv(extremes, std::vector<int>{std::numeric_limits<int>::min(), std::numeric_limits<int>::max()});
    CHECK(extremes == "-2147483648,2147483647");
}

TEST_CASE("reading allocates nothing") {
    std::string text = "1";
    for (int i = 2; i <= 1000; ++i) text += "," + std::to_string(i);
    const long before = allocations;
    const auto sum = sum_csv(text);
    const long used = allocations - before;
    CHECK(sum == 500'500);
    CHECK_MESSAGE(used == 0, "allocations while reading 1000 numbers. Can you work on the original characters?");
}

TEST_CASE("writing allocates nothing when there is room") {
    const std::vector<int> numbers(1000, -123456);
    std::string out;
    out.reserve(20'000);
    const long before = allocations;
    append_csv(out, numbers);
    const long used = allocations - before;
    CHECK(out.size() == 7999);
    CHECK_MESSAGE(used == 0, "allocations while writing 1000 numbers into a string with enough room");
}
