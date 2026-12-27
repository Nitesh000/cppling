#include "const_pointers.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <type_traits>

namespace {

template <typename Pointer>
constexpr bool value_can_change = !std::is_const_v<std::remove_pointer_t<Pointer>>;

template <typename Pointer>
constexpr bool target_can_change = !std::is_const_v<Pointer>;

std::string show(const int* numbers, std::size_t size) {
    std::string text;
    for (std::size_t i = 0; i < size; ++i) text += std::to_string(numbers[i]) + " ";
    return text;
}

}  // namespace

TEST_CASE("ReadOnly protects the value, not the pointer") {
    const bool value = value_can_change<ReadOnly>;
    const bool target = target_can_change<ReadOnly>;
    CHECK_MESSAGE(!value, "*p = 5 is still possible with a ReadOnly");
    CHECK_MESSAGE(target, "a ReadOnly must be able to move on to another int");
}

TEST_CASE("Fixed protects the pointer, not the value") {
    const bool value = value_can_change<Fixed>;
    const bool target = target_can_change<Fixed>;
    CHECK_MESSAGE(value, "*p = 5 must be possible with a Fixed");
    CHECK_MESSAGE(!target, "a Fixed can still be pointed at another int");
}

TEST_CASE("Frozen protects both") {
    const bool value = value_can_change<Frozen>;
    const bool target = target_can_change<Frozen>;
    CHECK_MESSAGE(!value, "*p = 5 is still possible with a Frozen");
    CHECK_MESSAGE(!target, "a Frozen can still be pointed at another int");
}

TEST_CASE("the functions that only read accept const data") {
    const bool count = std::is_invocable_v<decltype(&count_zeros), const int*, std::size_t>;
    const bool small = std::is_invocable_v<decltype(&smallest), const int*, std::size_t>;
    CHECK_MESSAGE(count, "count_zeros doesn't accept a const int*, so it doesn't promise only to read");
    CHECK_MESSAGE(small, "smallest doesn't accept a const int*, so it doesn't promise only to read");
}

TEST_CASE("smallest doesn't hand out a way to change const data") {
    const bool read_only = std::is_same_v<decltype(smallest(nullptr, 0)), const int*>;
    CHECK_MESSAGE(read_only, "the result should be a pointer through which nothing can be changed");
}

TEST_CASE("remove_negatives changes data, and says so") {
    const bool accepts_const = std::is_invocable_v<decltype(&remove_negatives), const int*, std::size_t>;
    CHECK_MESSAGE(!accepts_const, "remove_negatives can't promise only to read");
    int numbers[] = {3, -1, 0, -7};
    remove_negatives(numbers, 4);
    CHECK(show(numbers, 4) == "3 0 0 0 ");
}

TEST_CASE("count_zeros counts the zeros, and only them") {
    int numbers[] = {4, 0, 5, 0, 0, 1};
    CHECK(count_zeros(numbers, 6) == 3);
    CHECK(count_zeros(numbers, 1) == 0);
    CHECK(count_zeros(numbers, 0) == 0);
}

TEST_CASE("counting leaves the numbers alone") {
    int numbers[] = {4, 0, 5};
    count_zeros(numbers, 3);
    CHECK(show(numbers, 3) == "4 0 5 ");
}

TEST_CASE("smallest leads to the first smallest number") {
    int numbers[] = {4, 2, 8, 2};
    CHECK_MESSAGE(smallest(numbers, 4) == numbers + 1, "expected a pointer to the 2 at position 1");
    CHECK_MESSAGE(smallest(numbers, 1) == numbers, "expected a pointer to the only number");
}
