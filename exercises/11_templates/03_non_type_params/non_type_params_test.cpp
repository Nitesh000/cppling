#include "non_type_params.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <type_traits>

namespace {

template <typename T, std::size_t N>
std::string show(const RingBuffer<T, N>& buffer) {
    std::string text;
    for (std::size_t i = 0; i < buffer.size(); ++i) text += (i ? " " : "") + std::to_string(buffer[i]);
    return text;
}

template <typename Array>
void check_last_of(const Array& array, std::size_t length, const std::string& expected) {
    if constexpr (requires { last_of(array); }) {
        auto buffer = last_of(array);
        CHECK(buffer.capacity == length);
        CHECK(show(buffer) == expected);
    } else {
        FAIL_CHECK("last_of doesn't exist yet, or doesn't accept a normal array with " << length << " elements");
    }
}

}  // namespace

TEST_CASE("the capacity is part of the type") {
    CHECK(RingBuffer<int, 3>::capacity == std::size_t{3});
    CHECK(RingBuffer<char, 100>::capacity == std::size_t{100});
}

TEST_CASE("a buffer fills up from old to new") {
    RingBuffer<int, 3> b;
    CHECK(b.size() == 0);
    b.push(1);
    b.push(2);
    CHECK(b.size() == 2);
    CHECK(show(b) == "1 2");
    b.push(3);
    CHECK(show(b) == "1 2 3");
}

TEST_CASE("a full buffer forgets the oldest value") {
    RingBuffer<int, 3> b;
    std::string expected[] = {"1", "1 2", "1 2 3", "2 3 4", "3 4 5", "4 5 6", "5 6 7", "6 7 8"};
    for (int i = 1; i <= 8; ++i) {
        CAPTURE(i);
        b.push(i);
        CHECK(show(b) == expected[i - 1]);
    }
    CHECK(b.size() == 3);
}

TEST_CASE("a buffer for one value holds the newest") {
    RingBuffer<int, 1> b;
    b.push(5);
    b.push(6);
    CHECK(show(b) == "6");
}

TEST_CASE("only positions in use can be read") {
    RingBuffer<int, 3> b;
    CHECK_THROWS_AS(b[0], std::out_of_range);
    b.push(1);
    CHECK_NOTHROW(b[0]);
    CHECK_THROWS_AS(b[1], std::out_of_range);
}

TEST_CASE("the values live inside of the object") {
    CHECK_MESSAGE(sizeof(RingBuffer<int, 100>) >= 100 * sizeof(int), "100 ints need 100 times the space of one int");
    CHECK_MESSAGE(sizeof(RingBuffer<int, 100>) <= 100 * sizeof(int) + 32, "two or three numbers of extra data are enough");
    CHECK_MESSAGE((std::is_trivially_copyable_v<RingBuffer<int, 100>>), "a std::array of ints can be copied byte by byte");
}

TEST_CASE("last_of finds out the length by itself") {
    int five[] = {1, 2, 3, 4, 5};
    long two[] = {8, 9};
    check_last_of(five, 5, "1 2 3 4 5");
    check_last_of(two, 2, "8 9");
}
