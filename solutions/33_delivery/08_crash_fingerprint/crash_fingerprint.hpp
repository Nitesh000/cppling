// crash_fingerprint: solution

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

inline std::optional<std::string> parse_frame(std::string_view line) {
    // A regular expression is good for the beginning of the line...
    static const std::regex start(R"(\s*#\d+\s+(?:0x[0-9a-fA-F]+ in )?)");
    std::cmatch m;
    if (!std::regex_search(line.data(), line.data() + line.size(), m, start, std::regex_constants::match_continuous)) return std::nullopt;
    const std::string_view rest = line.substr(static_cast<std::size_t>(m.length()));

    // ... but it can't count brackets. A loop with a depth can.
    int depth = 0;
    for (std::size_t i = 0; i < rest.size(); ++i) {
        if (depth == 0 && i > 0 && rest.substr(i).starts_with(" (")) return std::string(rest.substr(0, i));
        if (rest[i] == '(' || rest[i] == '<') ++depth;
        if ((rest[i] == ')' || rest[i] == '>') && depth > 0) --depth;
    }
    return std::nullopt;
}

inline std::string normalize(std::string_view function) {
    std::string out;
    int depth = 0;  // how many < are open
    for (std::size_t i = 0; i < function.size();) {
        const std::string_view rest = function.substr(i);
        if (depth == 0) {
            // Things with brackets that belong to the name are taken as a whole.
            // Longer ones first, or operator<< would be read as operator<.
            static constexpr std::array<std::string_view, 12> names{"(anonymous namespace)", "operator()",  "operator<=>", "operator<<=",
                                                                    "operator>>=",           "operator<<",  "operator>>",  "operator->*",
                                                                    "operator->",            "operator<=",  "operator>=",  "operator<"};
            const auto whole = std::ranges::find_if(names, [&](auto n) { return rest.starts_with(n); });
            if (whole != names.end()) {
                out += *whole;
                i += whole->size();
                continue;
            }
            if (rest.starts_with("operator>")) {
                out += "operator>";
                i += 9;
                continue;
            }
            if (rest[0] == '(') break;  // here the parameters begin
        }
        if (rest[0] == '<') ++depth;
        else if (rest[0] == '>') --depth;
        else if (depth == 0) out += rest[0];
        ++i;
    }
    while (out.ends_with(' ')) out.pop_back();  // "operator<< <char>" leaves one
    return out;
}

inline std::string fingerprint(const std::string& trace) {
    auto boring = [](const std::string& f) {
        static constexpr std::array<std::string_view, 5> exact{"??", "abort", "raise", "std::terminate", "std::rethrow_exception"};
        return f.starts_with("__") || f.starts_with("std::__") || std::ranges::contains(exact, std::string_view(f));
    };
    std::string out;
    int frames = 0;
    std::istringstream in(trace);
    for (std::string line; frames < 3 && std::getline(in, line);) {
        const auto function = parse_frame(line);
        if (!function) continue;
        const std::string name = normalize(*function);
        if (boring(name)) continue;
        out += (frames++ ? "|" : "") + name;
    }
    // Three frames are a compromise. With one, all bugs in std::vector::at are the
    // same. With all of them, one bug has a hundred fingerprints.
    return frames ? out : "unknown";
}

inline std::vector<std::pair<std::string, int>> group(const std::vector<std::string>& reports) {
    std::map<std::string, int> count;
    for (auto& r : reports) ++count[fingerprint(r)];
    std::vector<std::pair<std::string, int>> out(count.begin(), count.end());
    // The map was sorted by name, and a stable sort keeps that order for equals.
    std::ranges::stable_sort(out, std::ranges::greater{}, &std::pair<std::string, int>::second);
    return out;
}

// To get readable traces at all, keep the debug symbols of every release (they can
// be split off with objcopy --only-keep-debug) under the build id of the program.
