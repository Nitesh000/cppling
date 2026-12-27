// checkpoint_log_report: Checkpoint: a million lines, please
//
// A web server writes one line per request into its log: the method, the path, the status and the size of the answer.
//
//     GET /products/chairs 200 5120
//     POST /login 401 87
//
// analyse() turns such a log into a short report. It was written by somebody who learned C++ last month. It is correct,
// but for every line it creates a stream, several strings and a copy of the statistics. On the real log, which has
// gigabytes, it runs for a quarter of an hour.
//
// A log like this has many lines but few different paths. So a good program needs the heap a few dozen times, for the
// table of paths, and not once per line. The text is already in memory. A std::string_view can point into it, and
// std::from_chars (from <charconv>) reads a number directly out of characters:
//
//     int port = 0;
//     auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), port);
//     // error == std::errc{} means success, end points behind the last character that was used
//
// YOUR TASK: rewrite analyse. The rules, which the current version already follows:
//   - Lines end with '\n', the last one perhaps without. Parts are separated by exactly one space.
//   - A good line has exactly four parts, none of them empty. Status and size are whole numbers of digits only, the
//     status from 100 to 599. The size fits into a long. All other lines count as `broken`, also empty ones.
//   - An answer with a status of 400 or more is an error.
//   - `top` has the 3 paths with the most requests, or fewer if there are fewer paths. If two have the same number, the
//     one that comes first in the alphabet wins.
//   - The report must stay valid when the log is gone.
// The goal: at most 100 allocations for 20 000 lines with 25 different paths.
//
// Check it:  ./cppling check checkpoint_log_report
// Stuck?     ./cppling hint checkpoint_log_report

#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

struct PathStats {
    std::string path;
    long requests = 0;
    long errors = 0;
    long bytes = 0;
};

struct Report {
    long requests = 0;  // without the broken lines
    long broken = 0;
    long errors = 0;
    long bytes = 0;
    std::vector<PathStats> top;
};

inline std::vector<std::string> split(std::string text, char separator) {
    std::vector<std::string> parts(1);
    for (char c : text) {
        if (c == separator)
            parts.push_back("");
        else
            parts.back() = parts.back() + c;
    }
    return parts;
}

inline bool is_number(std::string text) {
    for (char c : text)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    return !text.empty();
}

inline Report analyse(std::string_view log) {
    Report report;
    std::map<std::string, PathStats> paths;
    std::istringstream stream{std::string(log)};
    std::string line;
    while (std::getline(stream, line)) {
        std::vector<std::string> parts = split(line, ' ');
        bool good = parts.size() == 4 && !parts[0].empty() && !parts[1].empty() && is_number(parts[2]) && is_number(parts[3]);
        long status = 0, bytes = 0;
        try {
            if (good) {
                status = std::stol(parts[2]);
                bytes = std::stol(parts[3]);
            }
        } catch (const std::out_of_range&) {
            good = false;
        }
        if (!good || status < 100 || status > 599) {
            report.broken++;
            continue;
        }
        PathStats stats = paths[parts[1]];
        stats.path = parts[1];
        stats.requests++;
        stats.bytes += bytes;
        if (status >= 400) stats.errors++;
        paths[parts[1]] = stats;

        report.requests++;
        report.bytes += bytes;
        if (status >= 400) report.errors++;
    }

    std::vector<PathStats> all;
    for (auto entry : paths) all.push_back(entry.second);
    std::stable_sort(all.begin(), all.end(), [](PathStats a, PathStats b) { return a.requests > b.requests; });
    for (std::size_t i = 0; i < all.size() && i < 3; ++i) report.top.push_back(all[i]);
    return report;
}
