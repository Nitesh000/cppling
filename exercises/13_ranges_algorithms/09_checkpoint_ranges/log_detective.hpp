// checkpoint_ranges: Checkpoint: The log detective
//
// The web shop was slow last night. All we have is its log, one request per line:
//
//     GET /cart 200 35
//     ^method   ^status
//         ^path     ^milliseconds
//
// Questions like "which pages are slowest?" are what algorithms and views are made
// for. Everything in this task was in the chapter, except the percentile: "p95 is
// 300 ms" means that 95 % of the requests needed 300 ms or less. Averages hide the
// unlucky users, so operations teams look at p95 and p99. We use the *nearest rank*:
// sort the n times and take number ceil(p * n / 100), counted from 1. In whole
// numbers that is (p * n + 99) / 100.
//
// YOUR TASK: write the six functions. Prefer algorithms to loops where one fits.
// A line is valid when it has exactly four parts, separated by single spaces, and
// the last two are whole numbers without a sign. Each has 1 to 6 digits.
//
// Check it:  ./cppling check checkpoint_ranges
// Stuck?     ./cppling hint checkpoint_ranges

#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct Request {
    std::string method;
    std::string path;
    int status = 0;
    int millis = 0;

    bool operator==(const Request&) const = default;
};

// One line, or nothing if it isn't valid.
inline std::optional<Request> parse_line(std::string_view line) {
    return std::nullopt;  // TODO
}

// All valid lines of the text, in order. Other lines are skipped.
inline std::vector<Request> parse_log(std::string_view text) {
    return {};  // TODO
}

// A *lazy view* of the requests with a status of 500 or more. It must not copy
// requests, and must see changes made to `log` later.
inline auto server_errors(const std::vector<Request>& log) {
    return log | std::views::filter([](const Request&) { return false; });  // TODO
}

// The k slowest requests, slowest first. Equally slow ones keep the log's order.
inline std::vector<Request> slowest(std::vector<Request> log, std::size_t k) {
    return {};  // TODO
}

// How often each path was requested: most requested first, and for equal numbers
// the paths from A to Z.
inline std::vector<std::pair<std::string, int>> popular_paths(const std::vector<Request>& log) {
    return {};  // TODO
}

// The percentile p (1 to 100) of all times. Throws std::invalid_argument if the log
// is empty or p is out of range.
inline int percentile(const std::vector<Request>& log, int p) {
    return -1;  // TODO
}
