// coroutine_lifetimes: solution

#pragma once

#include <cstddef>
#include <string>
#include <utility>

#include "generator.hpp"

// By value: the text now lives in the coroutine frame. Callers who don't need theirs any more can std::move it in, so it
// costs next to nothing. Rule of thumb: coroutine parameters are values. The exception is something that surely outlives
// the coroutine, such as the event loop itself. A std::string_view is a reference in disguise, with the same problem.
inline Generator<std::string> words(std::string text) {
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find(' ', start);
        if (end == std::string::npos) end = text.size();
        co_yield text.substr(start, end - start);
        start = end + 1;
    }
}

// The lambda captured prefix, but captures live in the lambda object, not in the coroutine frame. `generate` was destroyed
// when numbered() returned, before the first line of its body had run. Making the prefix a parameter moves it into the
// frame. Simply writing numbered() itself as a coroutine works just as well, and is shorter.
// See CppCoreGuidelines CP.51: "Do not use capturing lambdas that are coroutines".
inline Generator<std::string> numbered(std::string prefix, int n) {
    for (int i = 1; i <= n; ++i) co_yield prefix + ' ' + std::to_string(i);
}

// This one is on the reader's side. A yielded value lives until the generator is asked for the next one. To keep it longer,
// copy it, or move it out as we do here: nobody else needs it.
inline std::string longest(Generator<std::string> texts) {
    std::string best;
    for (std::string& t : texts)
        if (t.size() > best.size()) best = std::move(t);
    return best;
}
