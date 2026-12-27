// stream_hunt: solution

#pragma once

#include <format>
#include <istream>
#include <limits>
#include <ostream>
#include <string>
#include <vector>

inline std::vector<int> read_numbers(std::istream& in) {
    // "Try, check, use". The old loop used n without checking whether the reading had
    // worked. `while (!in.eof())` has the same problem, and you will see it often.
    std::vector<int> numbers;
    for (int n; in >> n;) numbers.push_back(n);
    return numbers;
}

inline std::vector<std::string> read_names(std::istream& in) {
    int count = 0;
    in >> count;
    // The rest of the first line has to go, up to and including the line break.
    // `in >> std::ws` would be shorter, but it swallows *all* white space: empty names
    // and spaces at the start of the first name would be lost.
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::vector<std::string> names;
    std::string name;
    for (int i = 0; i < count && std::getline(in, name); ++i) names.push_back(name);
    return names;
}

inline void write_color(std::ostream& out, int red, int green, int blue) {
    // The simplest way not to leave a mess is not to touch the settings. std::format
    // knows nothing about the stream, and the text comes out in one piece.
    // With streams only, you would save out.flags() and out.fill(), and restore them.
    out << std::format("#{:02x}{:02x}{:02x}", red, green, blue);
}
