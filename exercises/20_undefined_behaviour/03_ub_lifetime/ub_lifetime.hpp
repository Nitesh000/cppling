// ub_lifetime: Bug hunt: letters from the dead
//
// A reference, a pointer, a string_view, a span, a lambda with [&]: none of
// them keeps an object alive. They only know where it is, or where it was.
//
//     std::string_view v = std::string("temporary");   // v dangles after the ;
//
// Before you store or return one of them, ask: who owns the object, and does
// the owner live longer? AddressSanitizer finds these bugs when the code runs.
// Its report has the kind of bug, and a list of functions. Look for the first
// line with a file of yours.
//
// YOUR TASK: there are four lifetime bugs in this file, one in each function.
// Run the check, read the report, repair, and repeat. You may change the types
// of results if that is the honest solution.
//
// Check it:  ./cppling check ub_lifetime
// Stuck?     ./cppling hint ub_lifetime
#pragma once

#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// "Anna" -> "Dear Anna,"
inline std::string_view greeting(std::string_view name) {
    std::string text = "Dear ";
    text += name;
    text += ",";
    return text;
}

// The value for the key, or the fallback if there is none.
inline const std::string& lookup(const std::map<std::string, std::string>& settings, const std::string& key,
                                 const std::string& fallback) {
    auto it = settings.find(key);
    return it != settings.end() ? it->second : fallback;
}

// Adds copies of the first word at the end, until there are `count` words.
inline void fill_with_first(std::vector<std::string>& words, std::size_t count) {
    const std::string& first = words.front();
    while (words.size() < count) {
        std::string copy = first;
        words.push_back(copy);
    }
}

// One function for each name. Calling it gives "Anna has 4 letters".
inline std::vector<std::function<std::string()>> letter_reports(const std::vector<std::string>& names) {
    std::vector<std::function<std::string()>> reports;
    for (const std::string& name : names) {
        std::string line = name + " has " + std::to_string(name.size()) + " letters";
        reports.push_back([&] { return line; });
    }
    return reports;
}
