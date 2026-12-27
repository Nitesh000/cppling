#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

// Run-length encoding: a run of equal characters becomes a digit and the character.
//
//     "aaab"  ->  "3a1b"
//
// The digit is always between 1 and 9, so longer runs are split: twelve times x
// becomes "9x3x". The result is always the shortest one that these rules allow.
inline std::string encode(std::string_view text) {
    std::string out;
    std::size_t i = 0;
    while (i < text.size()) {
        std::size_t run = 1;
        while (i + run < text.size() && text[i + run] == text[i] && run < 9) ++run;
        out += static_cast<char>('0' + run);
        out += text[i];
        i += run;
    }
    return out;
}

// The way back. `code` must come from encode.
inline std::string decode(std::string_view code) {
    std::string out;
    for (std::size_t i = 0; i + 1 < code.size(); i += 2) {
        const auto count = static_cast<std::size_t>(code[i] - '0');
        out.append(count, code[i + 1]);
    }
    return out;
}
