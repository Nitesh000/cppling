// coroutine_lifetimes: Bug hunt: gone before the wake-up
//
// In a normal function, `const std::string&` is the best way to pass a text. The text lives until the call returns, and by
// then we are done with it. A coroutine is different: the call returns at the first stop, and the body goes on later.
// Whatever a reference pointed to may be gone by then.
//
//     auto g = f(make_text());      // make_text()'s result is destroyed at this semicolon
//     g.begin();                    // ... and only now the body of f starts to run
//
// The frame copies the PARAMETERS exactly as they are declared: a value stays alive in the frame, a reference is copied as a
// reference. It doesn't save the object of a member function or a lambda either: those are reached through a pointer.
//
// These are the most common coroutine bugs in real programs. Compilers rarely warn. AddressSanitizer finds them, if a test
// takes that path.
//
// YOUR TASK: there is one lifetime bug in each of the three functions. Find and repair them. The callers don't change.
//
// Check it:  ./cppling check coroutine_lifetimes
// Stuck?     ./cppling hint coroutine_lifetimes

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "generator.hpp"

// The words of a text, separated by single spaces.
inline Generator<std::string> words(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find(' ', start);
        if (end == std::string::npos) end = text.size();
        co_yield text.substr(start, end - start);
        start = end + 1;
    }
}

// "chapter 1", "chapter 2" ... "chapter n" for the prefix "chapter".
inline Generator<std::string> numbered(std::string prefix, int n) {
    auto generate = [prefix](int last) -> Generator<std::string> {
        for (int i = 1; i <= last; ++i) co_yield prefix + ' ' + std::to_string(i);
    };
    return generate(n);
}

// The longest of the texts, the first one if several have the same length. Empty if there are none.
inline std::string longest(Generator<std::string> texts) {
    std::string_view best;
    for (const std::string& t : texts)
        if (t.size() > best.size()) best = t;
    return std::string(best);
}
