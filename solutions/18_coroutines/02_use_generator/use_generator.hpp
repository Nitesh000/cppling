// use_generator: solution

#pragma once

#include <functional>
#include <memory>
#include <utility>

#include "generator.hpp"

// 0, 1, 1, 2, 3, 5, 8 ... Every number is the sum of the two before it. The series never ends.
inline Generator<long> fibonacci() {
    long a = 0, b = 1;
    while (true) {
        co_yield a;
        a = std::exchange(b, a + b);
        // `long` overflows after 93 numbers. Adding only when the next number is needed keeps us safe until then.
    }
}

// Only the numbers for which `keep` is true. The source is taken by value: the coroutine frame has to own everything
// it still needs after the first stop. References would point to objects that may be gone.
inline Generator<long> filter(Generator<long> numbers, std::function<bool(long)> keep) {
    for (long n : numbers)
        if (keep(n)) co_yield n;
}

// The first n numbers, or fewer if there aren't that many. Doesn't ask the source for more than it hands out.
inline Generator<long> take(Generator<long> numbers, int n) {
    if (n <= 0) co_return;  // begin() would already ask for the first number
    for (long x : numbers) {
        co_yield x;
        if (--n == 0) co_return;  // leave before the loop asks for one more
    }
}

struct Tree {
    long value;
    std::unique_ptr<Tree> left, right;
};

// Recursion works too: every level of the tree has its own generator. Without coroutines you'd have to manage a stack
// of nodes by hand. The price: each value passes through all levels. std::generator avoids that with
// `co_yield std::ranges::elements_of(in_order(...))`.
inline Generator<long> in_order(const Tree* tree) {
    if (!tree) co_return;
    for (long x : in_order(tree->left.get())) co_yield x;
    co_yield tree->value;
    for (long x : in_order(tree->right.get())) co_yield x;
}
