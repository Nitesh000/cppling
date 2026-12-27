// higher_order: Functions that make functions
//
// A function can take other functions as arguments, and it can return one. The type for
// "any function with these parameters and this result" is std::function:
//
//     std::function<int(int)> change;            // takes an int, returns an int
//     change = [](int n) { return n + 1; };
//     change(4);                                 // 5
//
//     void twice(const std::function<void()>& action) { action(); action(); }
//     twice([] { std::cout << "knock "; });      // knock knock
//
// Buttons in a window, plugins, event handlers and undo functions are all built like this.
//
// Take care when you return a lambda. The local variables and parameters of your
// function are gone as soon as it ends. A lambda that still refers to them has a
// reference to nothing. What a returned lambda needs, it has to own: capture copies.
//
// YOUR TASK: write the four functions.
//
// Check it:  ./cppling check higher_order
// Stuck?     ./cppling hint higher_order

#pragma once

#include <functional>
#include <vector>

// Returns a function that multiplies its argument by `factor`.
//     auto triple = multiplier(3);    triple(5) is 15
inline std::function<int(int)> multiplier(int factor) {
    // TODO
    return {};
}

// Returns a function that first applies `first`, and then `second` to the result.
//     chain(add_one, triple)(4) is 15
inline std::function<int(int)> chain(std::function<int(int)> first, std::function<int(int)> second) {
    // TODO
    return {};
}

// Returns a function that counts: 1 on the first call, then 2, then 3. Every counter
// counts for itself.
inline std::function<int()> make_counter() {
    // TODO
    return {};
}

// Returns a new list with only those numbers for which `keep` returns true, in the same
// order. (kept.push_back(n) adds n to the end of a list.)
inline std::vector<int> filter(const std::vector<int>& numbers, const std::function<bool(int)>& keep) {
    std::vector<int> kept;
    // TODO
    return kept;
}
