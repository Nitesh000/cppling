// higher_order: solution

#pragma once

#include <functional>
#include <vector>

inline std::function<int(int)> multiplier(int factor) {
    // [factor], a copy. [&factor] compiles too, but `factor` is gone when multiplier
    // returns, and the lambda would read memory that belongs to somebody else.
    return [factor](int n) { return n * factor; };
}

inline std::function<int(int)> chain(std::function<int(int)> first, std::function<int(int)> second) {
    // Functions are values like any others, so they can be captured. Read the call from
    // the inside out: first(n) is calculated before second gets it.
    return [first, second](int n) { return second(first(n)); };
}

inline std::function<int()> make_counter() {
    // `count = 0` in the brackets creates a variable that lives inside the lambda.
    // `mutable` allows it to change. The long way is `int count{0};` in the line above,
    // and [count]. A `static` variable would be wrong: all counters would share it.
    return [count = 0]() mutable { return ++count; };
}

inline std::vector<int> filter(const std::vector<int>& numbers, const std::function<bool(int)>& keep) {
    std::vector<int> kept;
    for (int n : numbers) {
        if (keep(n)) {
            kept.push_back(n);
        }
    }
    return kept;
    // std::function can store any function, and it costs a little time per call. Use it
    // when you have to store or return functions. For parameters that are only called,
    // the standard library uses templates (chapter 11), which cost nothing.
}
