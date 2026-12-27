// module_boundaries: solution

#pragma once

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using Rules = std::map<std::string, std::set<std::string>>;
using Files = std::map<std::string, std::string>;  // path -> content

// "modules/orders/internal/tax.hpp" -> {"orders", "internal/tax.hpp"}
inline std::optional<std::pair<std::string, std::string>> split_module(const std::string& path) {
    static const std::regex re("modules/([^/]+)/(.+)");
    std::smatch m;
    if (!std::regex_match(path, m, re)) return std::nullopt;
    return std::pair{m[1].str(), m[2].str()};
}

inline std::vector<std::string> check_includes(const Rules& rules, const Files& files) {
    // A regular expression per line is enough here. A tool for real life asks the
    // compiler instead (g++ -MM, or clang's JSON output), because only the
    // preprocessor knows which includes are really active.
    static const std::regex include(R"re(\s*#\s*include\s*"([^"]+)".*)re");
    std::vector<std::string> problems;
    for (auto& [path, content] : files) {  // a std::map is sorted by path already
        auto from = split_module(path);
        if (!from) continue;
        const auto allowed = rules.find(from->first);

        std::istringstream in(content);
        std::string line;
        for (int number = 1; std::getline(in, line); ++number) {
            std::smatch m;
            if (!std::regex_match(line, m, include)) continue;
            auto to = split_module(m[1]);
            if (!to || to->first == from->first) continue;

            const std::string where = path + ":" + std::to_string(number) + ": ";
            if (allowed == rules.end() || !allowed->second.contains(to->first))
                problems.push_back(where + from->first + " must not use " + to->first);
            else if (to->second.starts_with("internal/"))
                problems.push_back(where + to->second + " is private to " + to->first);
        }
    }
    return problems;
}

// Depth-first search with three colours:
//   new       not visited yet
//   on path   we are inside of it right now. Seeing it again IS the circle
//   finished  everything below it is clean. Never look again, or a graph with
//             many diamonds takes exponential time
inline std::vector<std::string> find_cycle(const Rules& rules) {
    std::vector<std::string> path;
    std::set<std::string> finished;

    std::function<bool(const std::string&)> visit = [&](const std::string& module) {
        if (finished.contains(module)) return false;
        if (auto seen = std::ranges::find(path, module); seen != path.end()) {
            path.erase(path.begin(), seen);  // the way that led into the circle
            return true;
        }
        path.push_back(module);
        if (auto it = rules.find(module); it != rules.end())
            for (auto& next : it->second)
                if (visit(next)) return true;
        path.pop_back();
        finished.insert(module);
        return false;
    };

    for (auto& [module, _] : rules) {
        if (!visit(module)) continue;
        std::ranges::rotate(path, std::ranges::min_element(path));
        path.push_back(path.front());
        return path;
    }
    return {};
}
