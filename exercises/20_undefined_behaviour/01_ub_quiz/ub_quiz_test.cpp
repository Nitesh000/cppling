#include "ub_quiz.hpp"

#include <doctest/doctest.h>

#include <climits>
#include <type_traits>

// True if F() can be calculated at compile time, which means: without UB.
template <auto F>
concept calculable = requires { typename std::bool_constant<(static_cast<void>(F()), true)>; };

template <auto F>
constexpr Answer truth = calculable<F> ? Defined : Undefined;

#define QUESTION(n, thought, ...)                                                            \
    TEST_CASE("question " #n) {                                                              \
        REQUIRE_MESSAGE(answer_##n != Todo, "question " #n " has no answer yet");              \
        CHECK_MESSAGE((answer_##n == truth<(__VA_ARGS__)>), "question " #n ": wrong. " thought); \
    }

QUESTION(1, "Which numbers wrap around: signed or unsigned ones?", [] { int x = INT_MAX; return x + 1; })
QUESTION(2, "Which numbers wrap around: signed or unsigned ones?", [] { unsigned x = UINT_MAX; return x + 1; })
QUESTION(3, "How many different positions does an int have? The first one is 0", [] { int bits = 32; return 1 << bits; })
QUESTION(4, "Calculate it on paper. Does the result fit into an int?", [] { int x = INT_MIN; return x / -1; })
QUESTION(5, "C++20 settled how negative numbers are stored", [] { int x = -8; return x >> 1; })
QUESTION(6, "Think of end() of a container", [] { int a[3] = {1, 2, 3}; int* p = a + 3; return p == a; })
QUESTION(7, "Which elements does the array have?", [] { int a[3] = {1, 2, 3}; int* p = a + 3; return *p; })
QUESTION(8, "What value would it be?", [] { int x; return x; })
QUESTION(9, "Conversions between integer types are not calculations. C++20 has a rule for them", [] { int x = 300; return static_cast<signed char>(x); })
QUESTION(10, "From a floating point number, different rules apply than between integers", [] { double x = 1e20; return static_cast<int>(x); })
