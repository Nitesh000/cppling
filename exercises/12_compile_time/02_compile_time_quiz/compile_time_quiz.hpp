// compile_time_quiz: Quiz: when does it run?
//
// Three words, easily mixed up:
//
//     constexpr function   MAY run at compile time, if its arguments are known
//     consteval function   MUST run at compile time, or the program doesn't build
//     constinit variable   gets its first value at compile time, may change later
//
//     consteval int kib(int n) { return n * 1024; }
//     constinit int limit = kib(4);
//
// When does a constexpr function really run at compile time? For certain only
// where the language needs a constant: the value of a constexpr variable, an
// array size, a template argument, a static_assert. C++ also tries it for the
// first value of global and static variables, and of const integers.
//
// At compile time there is no undefined behaviour: the compiler refuses to go
// on. That makes constexpr tests a very strict checker.
//
// YOUR TASK: predict. `where()` below returns "compiler" or "program", depending
// on who runs it. Change only the answers.
//
// Check it:  ./cppling check compile_time_quiz
// Stuck?     ./cppling hint compile_time_quiz

#pragma once

#include <limits>
#include <numeric>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <vector>

constexpr int who() { return std::is_constant_evaluated() ? 1 : 2; }
constexpr std::string_view where(int w) { return w == 1 ? "compiler" : "program"; }

// ---- Part 1: "compiler" or "program"? ---------------------------------------

inline std::string_view question1a() {
    constexpr int w = who();
    return where(w);
}
inline constexpr std::string_view answer1a = "?";

inline std::string_view question1b() {
    int w = who();
    return where(w);
}
inline constexpr std::string_view answer1b = "?";

inline std::string_view question1c() {
    const int w = who();
    return where(w);
}
inline constexpr std::string_view answer1c = "?";

inline std::string_view question1d() {
    static int w = who();
    return where(w);
}
inline constexpr std::string_view answer1d = "?";

inline std::string_view question1e(int zero) {
    const int w = who() + zero;  // zero is 0, but only known at run time
    return where(w);
}
inline constexpr std::string_view answer1e = "?";

// ---- Part 2: is the compiler able to calculate it? "yes" or "no" ------------

constexpr int divide(int a, int b) {
    if (b == 0) throw std::invalid_argument("division by zero");
    return a / b;
}
inline constexpr std::string_view answer2a = "?";  // divide(6, 2)
inline constexpr std::string_view answer2b = "?";  // divide(6, 0)

constexpr int next(int x) { return x + 1; }
inline constexpr std::string_view answer2c = "?";  // next(std::numeric_limits<int>::max())

constexpr int sum_to(int n) {
    std::vector<int> numbers(static_cast<std::size_t>(n));
    std::iota(numbers.begin(), numbers.end(), 1);
    return std::accumulate(numbers.begin(), numbers.end(), 0);
}
inline constexpr std::string_view answer2d = "?";  // sum_to(10)

constexpr int forgetful() {
    int* p = new int(5);
    return *p;  // no delete
}
inline constexpr std::string_view answer2e = "?";  // forgetful()

// ---- Part 3: constinit. "yes" or "no" ---------------------------------------

inline constinit int lives = 3;
inline constexpr std::string_view answer3a = "?";  // Is the type of `lives` const?
inline constexpr std::string_view answer3b = "?";  // Can `lives` be used in a constant, as in `constexpr int x = lives;`?
