// The code under test. It is correct: write your tests, don't change it.
#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

// Reads a percentage: one or more digits, then an optional '%'.
// Throws std::invalid_argument when the text looks different, and
// std::out_of_range when the number is larger than 100.
inline int parse_percent(std::string_view text) {
    if (text.ends_with('%')) text.remove_suffix(1);
    if (text.empty()) throw std::invalid_argument("no number");
    int value = 0;
    for (char c : text) {
        if (c < '0' || c > '9') throw std::invalid_argument("not a number: " + std::string(text));
        value = value * 10 + (c - '0');
        if (value > 100) throw std::out_of_range("more than 100 percent");
    }
    return value;
}

// The volume of a loudspeaker, which starts at 20.
class Volume {
public:
    // Sets the volume and counts the change. If the text is refused, the
    // exception reaches the caller, and neither level nor changes are different.
    void set(std::string_view text) {
        int level = parse_percent(text);
        level_ = level;
        ++changes_;
    }
    int level() const { return level_; }
    int changes() const { return changes_; }

private:
    int level_ = 20;
    int changes_ = 0;
};
