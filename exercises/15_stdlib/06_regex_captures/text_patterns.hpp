// regex_captures: Patterns in text
//
// A regular expression describes what a text looks like:
//
//     \d digit    \w letter, digit or _    \s space    . any character    [A-Z] one of these
//     + one or more    * any number    {3} exactly three    {2,4} two to four    ? maybe
//     ( ) a group, whose text you can ask for afterwards    ^ start    $ end    \. a real dot
//
// Write patterns as raw strings, R"(...)", in which a backslash is just a backslash.
//
//     static const std::regex time(R"((\d+):(\d\d))");
//     std::smatch m;
//     if (std::regex_match(text, m, time)) hours = m[1], minutes = m[2];   // m[0] is all
//
//     regex_match      the *whole* text has to fit
//     regex_search     is it somewhere in the text?
//     sregex_iterator  one match after the other
//     regex_replace    $1, $2 ... in the new text stand for the groups
//
// Building a std::regex is slow, so make it once (static const). std::regex isn't fast
// in general, and a long text can use up the stack. For big data there are RE2 and CTRE.
//
// YOUR TASK: write the four functions with regular expressions.
//
// Check it:  ./cppling check regex_captures
// Stuck?     ./cppling hint regex_captures

#pragma once

#include <iterator>
#include <optional>
#include <regex>
#include <string>
#include <vector>

// Two capital letters, a dash, 4 to 6 digits: "AB-12345". Nothing before or after it.
inline bool is_order_number(const std::string& text) {
    return false;  // TODO
}

struct LogLine {
    std::string level;
    std::string module;
    std::string message;
};

// "[WARN] disk: 93% full: act now" has the level WARN, the module disk, and the message
// "93% full: act now". The level has only capital letters. The module has letters,
// digits and _. One space after ] and after the first colon. The message isn't empty.
inline std::optional<LogLine> parse_log_line(const std::string& line) {
    return std::nullopt;  // TODO
}

// All hashtags of a text, without the #: "I #love #cpp23!" gives love and cpp23.
inline std::vector<std::string> hashtags(const std::string& text) {
    return {};  // TODO
}

// Turns all dates like 31.12.2030 into 2030-12-31, and leaves the rest as it is.
inline std::string iso_dates(const std::string& text) {
    return "";  // TODO
}
