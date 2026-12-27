// stream_hunt: Bug hunt: The last number twice
//
// std::cin, files and std::istringstream are all streams, and one function can read
// from each of them. A stream remembers things between two calls:
//
//   - its state. When reading fails, it says "no" from then on. Nobody knows in advance
//     that the end has come: a stream finds out by *trying to read*. That's why reading
//     returns the stream, which can be used as a condition:
//
//         while (in >> word) use(word);           // try, check, use
//         while (std::getline(in, line)) ...
//
//   - its position. `in >> n` stops right behind the number. The line break after it is
//     still there, waiting for whoever reads next.
//
//   - its format. std::hex and std::setfill stay switched on for everybody who uses the
//     stream later. Only std::setw is over after one output.
//
// YOUR TASK: three functions, and each has forgotten one of these. Repair them.
//
// Check it:  ./cppling check stream_hunt
// Stuck?     ./cppling hint stream_hunt

#pragma once

#include <iomanip>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

// Reads whole numbers until the end, or until something that isn't a number.
inline std::vector<int> read_numbers(std::istream& in) {
    std::vector<int> numbers;
    int n = 0;
    while (in.good()) {
        in >> n;
        numbers.push_back(n);
    }
    return numbers;
}

// The first line says how many names follow, one per line. Names can contain spaces,
// and an empty line is an empty name. If there are fewer lines: just those.
inline std::vector<std::string> read_names(std::istream& in) {
    int count = 0;
    in >> count;
    std::vector<std::string> names;
    std::string name;
    for (int i = 0; i < count && std::getline(in, name); ++i) names.push_back(name);
    return names;
}

// Writes a colour as in web pages: 255, 10, 0 is #ff0a00.
inline void write_color(std::ostream& out, int red, int green, int blue) {
    out << '#' << std::hex << std::setfill('0');
    for (int part : {red, green, blue}) out << std::setw(2) << part;
}
