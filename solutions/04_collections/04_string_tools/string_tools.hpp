// string_tools: solution

#pragma once

#include <cstddef>
#include <string>
#include <vector>

inline std::string trim(const std::string& text) {
    // The string class can search for the first character that is NOT a space.
    const std::size_t first = text.find_first_not_of(' ');
    // Nothing but spaces, or empty. Without this line, substr(npos) would throw.
    if (first == std::string::npos) return "";
    const std::size_t last = text.find_last_not_of(' ');
    // From first to last, both included: that's where the + 1 comes from.
    return text.substr(first, last - first + 1);
    // Two loops that move `first` and `last` towards each other work as well.
    // Real programs usually also remove '\t', '\r' and '\n': all functions with
    // "of" in their name accept several characters, such as " \t\r\n".
}

inline std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> pieces;
    std::string current;
    for (char c : text) {
        if (c == separator) {
            pieces.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    // The last piece has no separator after it. Forgetting it is the most
    // common mistake in functions like this one.
    pieces.push_back(current);
    return pieces;
    // Using find(separator, start) and substr in a loop is a good alternative.
}

inline std::string join(const std::vector<std::string>& pieces, const std::string& glue) {
    std::string result;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        // "Before every piece except the first" is easier than "after every
        // piece except the last". Testing `result.empty()` instead of the
        // position would go wrong when the first piece is empty.
        if (i > 0) result += glue;
        result += pieces[i];
    }
    return result;
}
