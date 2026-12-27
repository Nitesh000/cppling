// string_building: Text without a thousand little strings
//
// Every std::string that is longer than about 15 characters owns a block on the heap. An expression with + creates a new
// string for each step:
//
//     line = line + name + ";";      // copy line, append name, append ";", throw the old line away
//
// Inside a loop it gets worse. The text so far is copied again in each round. For 1000 lines that adds up to
// 1 + 2 + 3 + ... + 1000 lines: half a million, instead of 1000.
//
// Appending in place, `text += name`, reuses the memory of the string. And like a vector, a string knows reserve():
// tell it the final size, and one single allocation is enough. A generous estimate is fine.
//
// YOUR TASK: make the three functions economical. The tests count each use of the heap. The goals:
//   - to_csv:      at most 3 allocations for 1000 rows (std::to_string of a small number is free: it fits into the
//                  small buffer inside the string)
//   - join:        at most 1 allocation
//   - replace_all: at most 2 allocations, and it has to walk over the text only once or twice
//
// Check it:  ./cppling check string_building
// Stuck?     ./cppling hint string_building

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

struct Row {
    std::string name;
    int year = 0;
    int stars = 0;
};

// name,year,stars
// Ada,1815,5
inline std::string to_csv(const std::vector<Row>& rows) {
    std::string csv = "name,year,stars\n";
    for (const auto& row : rows) csv = csv + row.name + "," + std::to_string(row.year) + "," + std::to_string(row.stars) + "\n";
    return csv;
}

// join({"a", "b", "c"}, ", ") is "a, b, c".
inline std::string join(const std::vector<std::string>& parts, std::string_view separator) {
    std::string result;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) result = result + std::string(separator);
        result = result + parts[i];
    }
    return result;
}

// Replaces each `from` by `to`, from left to right. Inserted text is not searched again. An empty `from` changes nothing.
inline std::string replace_all(std::string_view text, std::string_view from, std::string_view to) {
    if (from.empty()) return std::string(text);
    std::string result;
    while (!text.empty()) {
        if (text.starts_with(from)) {
            result = result + std::string(to);
            text.remove_prefix(from.size());
        } else {
            result = result + std::string(text.substr(0, 1));
            text.remove_prefix(1);
        }
    }
    return result;
}
