#include "bits_quiz.hpp"

#include <doctest/doctest.h>

#include <bit>
#include <cstdint>
#include <string>

namespace {
void compare(int question, long long answer, long long real, const std::string& think) {
    const bool right = answer == real;
    CAPTURE(question);
    CHECK_MESSAGE(right, think);
}
}  // namespace

TEST_CASE("question 1: popcount") { compare(1, answer1, std::popcount(44u), "not yet. Count the ones"); }

TEST_CASE("question 2: countr_zero") {
    compare(2, answer2, std::countr_zero(44u), "not yet. Start at the right end, and stop at the first 1");
}

TEST_CASE("question 3: countl_zero") {
    compare(3, answer3, std::countl_zero(std::uint32_t{44}), "not yet. How many bits does the type have in total?");
}

TEST_CASE("question 4: bit_width") {
    compare(4, answer4, std::bit_width(44u), "not yet. Zeros in front don't have to be written");
}

TEST_CASE("question 5: bit_ceil") {
    compare(5, answer5, std::bit_ceil(44u), "not yet. Powers of two are 1, 2, 4, 8, ... Which is the first that isn't smaller?");
}

TEST_CASE("question 6: x & (x - 1)") {
    compare(6, answer6, 44u & (44u - 1), "not yet. Write 44 and 43 below each other in bits");
}

TEST_CASE("question 7: rotl") {
    compare(7, answer7, std::rotl(std::uint8_t{0b1000'0001}, 1), "not yet. Where does the bit on the left end go?");
}

TEST_CASE("question 8: ~ of a small type") {
    const std::uint8_t one = 1;
    const int result = ~one;
    compare(8, answer8, result, "not yet. Small types become int before anything is calculated");
}
