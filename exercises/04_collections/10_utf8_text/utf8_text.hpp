// utf8_text: Text is trickier than it looks
//
// A `char` is one byte, and one byte has only 256 values. The world has far more
// letters. Nearly all text today is UTF-8, where a character takes 1 to 4 bytes:
//
//     "a"   1 byte    0xxxxxxx
//     "é"   2 bytes   110xxxxx 10xxxxxx
//     "€"   3 bytes   1110xxxx 10xxxxxx 10xxxxxx
//     "🐱"  4 bytes   11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
//
// So `std::string("é").size()` is 2: a string counts bytes, not characters. But
// there is a pattern: every byte that continues a character starts with the bits
// 10, and the first byte of a character never does. The function below checks
// that. `&` keeps only the bits that are 1 in both numbers, and `0b` starts a
// number written in bits.
//
// YOUR TASK: write the three functions with the help of `continues_character`.
// All texts in the tests are correct UTF-8.
//
// Check it:  ./cppling check utf8_text
// Stuck?     ./cppling hint utf8_text

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

// True for the second, third and fourth byte of a long character.
inline bool continues_character(char byte) {
    return (byte & 0b1100'0000) == 0b1000'0000;
}

// Returns the number of characters: "né" has 2.
inline std::size_t count_characters(std::string_view text) {
    // TODO
    return text.size();
}

// Returns the characters one by one: "né" gives "n", "é".
inline std::vector<std::string> characters(std::string_view text) {
    // TODO
    std::vector<std::string> result;
    for (char byte : text) result.push_back(std::string(1, byte));
    return result;
}

// Returns the longest start of the text that fits into `max_bytes` bytes, without
// cutting a character in two. Databases and network messages often have a limit
// like that. shorten("né", 2) gives "n", because "né" needs 3 bytes.
inline std::string_view shorten(std::string_view text, std::size_t max_bytes) {
    // TODO
    return text.substr(0, max_bytes);
}
