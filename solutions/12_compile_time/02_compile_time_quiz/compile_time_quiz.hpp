// compile_time_quiz: solution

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
inline constexpr std::string_view answer1a = "compiler";
// A constexpr variable must be calculated by the compiler.

inline std::string_view question1b() {
    int w = who();
    return where(w);
}
inline constexpr std::string_view answer1b = "program";
// Nothing needs a constant. The optimiser may still calculate it early,
// but officially it happens at run time.

inline std::string_view question1c() {
    const int w = who();
    return where(w);
}
inline constexpr std::string_view answer1c = "compiler";
// A const integer with a constant value is a constant, a rule from the days
// before constexpr. Write constexpr when you mean it.

inline std::string_view question1d() {
    static int w = who();
    return where(w);
}
inline constexpr std::string_view answer1d = "compiler";
// Static and global variables get a constant first value if possible.

inline std::string_view question1e(int zero) {
    const int w = who() + zero;  // zero is 0, but only known at run time
    return where(w);
}
inline constexpr std::string_view answer1e = "program";
// The attempt fails because of `zero`, so everything runs in the program.

// ---- Part 2: is the compiler able to calculate it? "yes" or "no" ------------

constexpr int divide(int a, int b) {
    if (b == 0) throw std::invalid_argument("division by zero");
    return a / b;
}
inline constexpr std::string_view answer2a = "yes";  // divide(6, 2)
// A throw is allowed in the function, as long as it is not reached.
inline constexpr std::string_view answer2b = "no";  // divide(6, 0)
// Reached. This is the usual way to report errors at compile time.

constexpr int next(int x) { return x + 1; }
inline constexpr std::string_view answer2c = "no";  // next(std::numeric_limits<int>::max())
// Signed overflow is undefined behaviour, and the compiler has to notice.

constexpr int sum_to(int n) {
    std::vector<int> numbers(static_cast<std::size_t>(n));
    std::iota(numbers.begin(), numbers.end(), 1);
    return std::accumulate(numbers.begin(), numbers.end(), 0);
}
inline constexpr std::string_view answer2d = "yes";  // sum_to(10)
// The vector is destroyed before the function ends.

constexpr int forgetful() {
    int* p = new int(5);
    return *p;  // no delete
}
inline constexpr std::string_view answer2e = "no";  // forgetful()
// A leak is an error at compile time.

// ---- Part 3: constinit. "yes" or "no" ---------------------------------------

inline constinit int lives = 3;
inline constexpr std::string_view answer3a = "no";  // Is the type of `lives` const?
// It is an ordinary variable. constinit only guarantees that it is ready
// before any code runs.
inline constexpr std::string_view answer3b = "no";  // Can `lives` be used in a constant, as in `constexpr int x = lives;`?
// It may have changed, so it is no constant.
