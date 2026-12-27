// checkpoint_log_report: solution

#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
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

// Cuts off and returns everything before the next separator. All pieces are views into the log: no copies.
inline std::string_view cut(std::string_view& text, char separator) {
    const auto at = text.find(separator);
    const auto piece = text.substr(0, at);
    text.remove_prefix(at == std::string_view::npos ? text.size() : at + 1);
    return piece;
}

// from_chars accepts a minus sign, so look at the first character. It reports overflow, and `end` shows whether something
// follows the digits.
inline std::optional<long> parse_number(std::string_view text) {
    long value = 0;
    if (text.empty() || text.front() < '0' || text.front() > '9') return {};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) return {};
    return value;
}

struct Request {
    std::string_view path;
    long status;
    long bytes;
};

inline std::optional<Request> parse_line(std::string_view line) {
    if (std::ranges::count(line, ' ') != 3) return {};
    const auto method = cut(line, ' ');
    const auto path = cut(line, ' ');
    const auto status = parse_number(cut(line, ' '));
    const auto bytes = parse_number(line);
    if (method.empty() || path.empty() || !status || !bytes || *status < 100 || *status > 599) return {};
    return Request{path, *status, *bytes};
}

inline Report analyse(std::string_view log) {
    struct Counts {
        long requests = 0, errors = 0, bytes = 0;
    };
    // string_view as the key type of a map is usually a trap. Here it is safe, because the log outlives the map. The key
    // costs nothing, and one allocation per different path remains for its node.
    std::unordered_map<std::string_view, Counts> paths;
    Report report;

    while (!log.empty()) {
        const auto request = parse_line(cut(log, '\n'));
        if (!request) {
            ++report.broken;
            continue;
        }
        const bool error = request->status >= 400;
        auto& counts = paths[request->path];  // a reference: one search, and no copying back and forth
        ++counts.requests;
        counts.errors += error;
        counts.bytes += request->bytes;
        ++report.requests;
        report.errors += error;
        report.bytes += request->bytes;
    }

    // We need the best three in order, not a sorted list of all paths. partial_sort does only that. It isn't stable, so
    // the comparison has to decide ties itself. (A hash map has no useful order anyway.)
    using Entry = std::pair<std::string_view, Counts>;
    std::vector<Entry> all(paths.begin(), paths.end());
    const auto n = std::min<std::size_t>(3, all.size());
    std::ranges::partial_sort(all, all.begin() + static_cast<std::ptrdiff_t>(n), [](const Entry& a, const Entry& b) {
        return a.second.requests != b.second.requests ? a.second.requests > b.second.requests : a.first < b.first;
    });
    // Only the three winners become real strings, because the report must outlive the log.
    report.top.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const auto& [path, c] = all[i];
        report.top.push_back({std::string(path), c.requests, c.errors, c.bytes});
    }
    return report;
}

// What comes next in the real world: map the file into memory (mmap) instead of reading it, cut it into one piece per CPU
// core at line ends, let each thread fill its own map, and add the maps up at the end.
