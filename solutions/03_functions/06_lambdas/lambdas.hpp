// lambdas: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

inline int count_longer_than(const std::vector<std::string>& words, std::size_t limit) {
    // `limit` is small and only read, so capture a copy. The words come as const&, as
    // in every function. count_if returns a bigger whole-number type than int, so we
    // say that we want an int.
    return static_cast<int>(std::ranges::count_if(words, [limit](const std::string& word) { return word.size() > limit; }));
}

inline std::vector<std::string> longest_first(std::vector<std::string> words) {
    // The lambda answers one question: must a stand before b? For two equal words the
    // answer has to be false. With >= instead of >, sort may read outside of the
    // list and crash: a well-known and nasty bug.
    std::ranges::sort(words, [](const std::string& a, const std::string& b) {
        if (a.size() != b.size()) {
            return a.size() > b.size();
        }
        return a < b;
    });
    return words;
}

inline std::string join(const std::vector<std::string>& words) {
    std::string text;
    // [&text], because the lambda has to change our variable and not a copy of it.
    // [&] would capture everything it uses by reference. Naming the variables tells
    // the reader more.
    std::ranges::for_each(words, [&text](const std::string& word) {
        if (!text.empty()) {
            text += '-';
        }
        text += word;
    });
    return text;
    // Honestly: a range-for is just as good here and easier to read. Lambdas are at
    // their best when an algorithm needs a question answered, as in the two above.
}
