// ub_lifetime: solution
#pragma once

#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// string_view is a fine parameter: the caller's text lives during the call. As
// a result it is only right when it points into something that stays. Here the
// text is new, so its new owner must be the caller.
inline std::string greeting(std::string_view name) {
    std::string text = "Dear ";
    text += name;
    text += ",";
    return text;
}

// This one is sneaky, because the function itself is fine. But the caller may
// pass a literal, which creates a temporary std::string, and that dies at the
// end of the line. std::max has the same trap. Returning a copy costs a little
// and ends the discussion.
inline std::string lookup(const std::map<std::string, std::string>& settings, const std::string& key,
                          const std::string& fallback) {
    auto it = settings.find(key);
    return it != settings.end() ? it->second : fallback;
}

// When the vector grows, all elements move to new memory, and the reference
// still points to the old one. So take a real copy.
inline void fill_with_first(std::vector<std::string>& words, std::size_t count) {
    const std::string first = words.front();
    while (words.size() < count) words.push_back(first);
}

// Rule of thumb: [&] for lambdas that are used up right here (std::sort), and
// explicit captures by value for those that are stored or returned.
inline std::vector<std::function<std::string()>> letter_reports(const std::vector<std::string>& names) {
    std::vector<std::function<std::string()>> reports;
    for (const std::string& name : names) {
        std::string line = name + " has " + std::to_string(name.size()) + " letters";
        reports.push_back([line] { return line; });
    }
    return reports;
}
