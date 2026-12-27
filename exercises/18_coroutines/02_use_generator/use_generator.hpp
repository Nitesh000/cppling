// use_generator: One at a time, please
//
// A generator is a coroutine that produces a series of values. `co_yield` hands out one value and stops, until somebody
// asks for the next one:
//
//     Generator<std::string> seasons() {
//         while (true) {
//             co_yield "spring";
//             co_yield "summer";
//             co_yield "autumn";
//             co_yield "winter";
//         }
//     }
//
//     for (const auto& s : seasons()) { ... break; }
//
// The series may be endless, because nothing is computed before it is needed. And generators can be plugged together
// like pipes, each one reading from the one before it. `co_return;` ends a series early.
//
// YOUR TASK: write the four generators. `Generator` itself is in generator.hpp. C++23 has std::generator for this,
// but not every compiler has it yet.
//
// Check it:  ./cppling check use_generator
// Stuck?     ./cppling hint use_generator

#pragma once

#include <functional>
#include <memory>
#include <utility>

#include "generator.hpp"

// 0, 1, 1, 2, 3, 5, 8 ... Every number is the sum of the two before it. The series never ends.
inline Generator<long> fibonacci() {
    co_return;  // TODO
}

// Only the numbers for which `keep` is true.
inline Generator<long> filter(Generator<long> numbers, std::function<bool(long)> keep) {
    co_return;  // TODO
}

// The first n numbers, or fewer if there aren't that many. Doesn't ask the source for more than it hands out.
inline Generator<long> take(Generator<long> numbers, int n) {
    co_return;  // TODO
}

struct Tree {
    long value;
    std::unique_ptr<Tree> left, right;
};

// All values of a sorted tree, from small to large: first the left part, then the value itself, then the right part.
inline Generator<long> in_order(const Tree* tree) {
    co_return;  // TODO
}
