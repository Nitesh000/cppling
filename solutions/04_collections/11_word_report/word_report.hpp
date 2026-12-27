// word_report: solution

#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

struct WordCount {
    std::string word;
    int count = 0;
};

inline std::vector<std::string> words(std::string_view text) {
    std::vector<std::string> result;
    std::string current;
    for (char c : text) {
        // A plain char can be negative for bytes such as those of "é", and
        // isalpha must not get negative numbers. So the cast isn't decoration.
        const auto byte = static_cast<unsigned char>(c);
        if (std::isalpha(byte)) {
            current += static_cast<char>(std::tolower(byte));
        } else if (!current.empty()) {
            result.push_back(current);
            current.clear();
        }
    }
    if (!current.empty()) result.push_back(current);  // the last word
    return result;
}

inline std::vector<WordCount> top(std::string_view text, std::size_t limit, const std::unordered_set<std::string>& ignored) {
    std::map<std::string, int> counts;
    for (const std::string& word : words(text)) {
        if (!ignored.contains(word)) ++counts[word];
    }

    // A map is sorted by key and can't be sorted by count, so the pairs move to
    // a vector.
    std::vector<WordCount> result;
    for (const auto& [word, count] : counts) result.push_back({word, count});

    std::ranges::sort(result, [](const WordCount& a, const WordCount& b) {
        if (a.count != b.count) return a.count > b.count;
        return a.word < b.word;
    });
    // resize could also make the list longer, so only shorten it.
    if (result.size() > limit) result.resize(limit);
    return result;
    // An unordered_map would work too and be faster with huge texts. For the top
    // 10 of a million words, std::ranges::partial_sort avoids sorting the rest.
}

inline std::string report(const std::vector<WordCount>& counts) {
    std::size_t width = 0;
    for (const WordCount& c : counts) width = std::max(width, c.word.size());

    std::string result;
    for (const WordCount& c : counts) {
        result += c.word;
        result += std::string(width - c.word.size() + 1, ' ');  // n times ' '
        result += std::string(static_cast<std::size_t>(c.count), '*');
        result += '\n';
    }
    return result;
    // std::format("{:<{}} {:*<{}}\n", c.word, width, "", c.count) builds the
    // same line. Decide for yourself which one is easier to read.
}
