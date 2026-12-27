// word_report: Checkpoint: what is this text about?
//
// Checkpoint! You now combine strings, maps, vectors and algorithms in one small
// program: it reads a text and reports the most frequent words. Search engines
// begin with exactly this step.
//
// Two helpers from <cctype> work on one character. Both want an unsigned char,
// so convert first:
//
//     std::isalpha(static_cast<unsigned char>(c))     // is it a letter?
//     std::tolower(static_cast<unsigned char>(c))     // returns an int
//
// YOUR TASK: write the three functions, from top to bottom. Each one can use the
// one before.
//
//   1. words:   cuts the text into words. A word is a row of letters (a to z, A
//               to Z). Everything else separates words. The result is in lower
//               case: "Tea, please! TEA?" gives "tea", "please", "tea".
//   2. top:     the `limit` most frequent words. The most frequent comes first,
//               and words with the same count are in alphabetical order. The words
//               in `ignored` don't count. The text says "The", `ignored` says
//               "the": that is the same word.
//   3. report:  one line per word, as in the example. The words are padded with
//               spaces to the length of the longest word in the report, and
//               there is one star per occurrence.
//
//                   coffee ***
//                   tea    **
//
//               Every line ends with '\n'. No words, no lines.
//
// Check it:  ./cppling check word_report
// Stuck?     ./cppling hint word_report

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

struct WordCount {
    std::string word;
    int count = 0;
};

inline std::vector<std::string> words(std::string_view text) {
    // TODO
    return {std::string(text)};
}

inline std::vector<WordCount> top(std::string_view text, std::size_t limit, const std::unordered_set<std::string>& ignored) {
    // TODO
    return {{std::string(text), static_cast<int>(limit + ignored.size())}};
}

inline std::string report(const std::vector<WordCount>& counts) {
    // TODO
    return "TODO: " + std::to_string(counts.size()) + " words\n";
}
