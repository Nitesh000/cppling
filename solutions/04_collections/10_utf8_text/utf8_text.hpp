// utf8_text: solution

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

inline bool continues_character(char byte) {
    return (byte & 0b1100'0000) == 0b1000'0000;
}

inline std::size_t count_characters(std::string_view text) {
    // Every character has exactly one first byte, so count those.
    std::size_t count = 0;
    for (char byte : text) {
        if (!continues_character(byte)) ++count;
    }
    return count;
}

inline std::vector<std::string> characters(std::string_view text) {
    std::vector<std::string> result;
    for (char byte : text) {
        // A first byte opens a new character, the others join the last one. In
        // correct UTF-8 the text starts with a first byte, so back() is safe.
        // The test for empty() protects us from broken text anyway.
        if (!continues_character(byte) || result.empty()) result.emplace_back();
        result.back() += byte;
    }
    return result;
}

inline std::string_view shorten(std::string_view text, std::size_t max_bytes) {
    if (text.size() <= max_bytes) return text;
    // text[end] is the first byte that we drop. If it continues a character, that
    // character would be cut, so go back to where it begins.
    std::size_t end = max_bytes;
    while (end > 0 && continues_character(text[end])) --end;
    return text.substr(0, end);
}

// Even this is not the whole truth: what a reader sees as one character can be
// several of them, such as a flag, a family emoji, or a letter followed by a
// separate accent. Libraries like ICU know those rules. Professionals don't
// write them by hand, but they do know that size() counts bytes.
