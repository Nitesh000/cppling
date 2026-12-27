// string_tools: Cutting text into pieces
//
// A `std::string` holds text, and you can treat it like a vector of `char`:
// `s[0]`, `s.size()`, `s.push_back('!')`. It has some extra tools:
//
//     std::string s = "key=value";
//     s.find('=')              // 3, the position of the first '='
//     s.find('?')              // std::string::npos, which means "not found"
//     s.substr(4)              // "value": from position 4 to the end
//     s.substr(0, 2)           // "ke": from position 0, two characters
//     s += "!"                 // adds to the end
//
// Single quotes make one character ('a'), double quotes make text ("a").
//
// YOUR TASK: write the three functions. Programs that read configuration files
// or web requests are full of functions like these.
//
// Check it:  ./cppling check string_tools
// Stuck?     ./cppling hint string_tools

#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Removes the spaces at the start and at the end. Spaces in the middle stay.
//     trim("  hello world ")  gives  "hello world"
inline std::string trim(const std::string& text) {
    // TODO
    return text;
}

// Cuts the text at every separator. The separators are not in the result.
//     split("a,b,,c", ',')  gives  "a", "b", "", "c"
// Two separators next to each other have an empty piece between them. The
// number of pieces is always the number of separators plus one.
inline std::vector<std::string> split(const std::string& text, char separator) {
    // TODO
    return {text, std::string(1, separator)};
}

// The opposite: puts the glue between the pieces, but not before the first or
// after the last one.
//     join({"a", "b", "c"}, " + ")  gives  "a + b + c"
inline std::string join(const std::vector<std::string>& pieces, const std::string& glue) {
    // TODO
    return pieces.empty() ? glue : pieces[0];
}
