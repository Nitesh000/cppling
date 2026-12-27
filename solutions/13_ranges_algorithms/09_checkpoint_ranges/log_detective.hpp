// checkpoint_ranges: solution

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

namespace detail {

// split gives a small range per piece. A string_view of it is nicer to work with.
inline std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> out;
    for (auto piece : text | std::views::split(separator)) out.emplace_back(piece.begin(), piece.end());
    return out;
}

inline std::optional<int> number(std::string_view text) {
    // Check first, convert second. std::stoi alone would accept "35ms" and "-5".
    // At most 6 digits also means: this can't overflow.
    const auto is_digit = [](char c) { return c >= '0' && c <= '9'; };
    if (text.empty() || text.size() > 6 || !std::ranges::all_of(text, is_digit)) return std::nullopt;
    return std::stoi(std::string(text));
}

}  // namespace detail

inline std::optional<Request> parse_line(std::string_view line) {
    const auto parts = detail::split(line, ' ');
    if (parts.size() != 4 || std::ranges::any_of(parts, &std::string_view::empty)) return std::nullopt;
    const auto status = detail::number(parts[2]);
    const auto millis = detail::number(parts[3]);
    if (!status || !millis) return std::nullopt;
    return Request{std::string(parts[0]), std::string(parts[1]), *status, *millis};
}

inline std::vector<Request> parse_log(std::string_view text) {
    // It is tempting to write split | transform(parse_line) | filter(has_value) |
    // transform(value). That works, but parses every good line twice, as the quiz
    // showed. A short loop is clearer and faster here. Algorithms are a tool, not a religion.
    std::vector<Request> out;
    for (auto line : detail::split(text, '\n'))
        if (auto request = parse_line(line)) out.push_back(std::move(*request));
    return out;
}

inline auto server_errors(const std::vector<Request>& log) {
    // The return type has no name that you would want to write, hence auto. The
    // view refers to `log`, so the caller must keep the log alive.
    return log | std::views::filter([](const Request& r) { return r.status >= 500; });
}

inline std::vector<Request> slowest(std::vector<Request> log, std::size_t k) {
    // partial_sort would be faster for small k, but it isn't stable. With millions
    // of lines, partial_sort a vector of (millis, index) pairs: the index makes
    // every element different, so ties are decided too.
    std::ranges::stable_sort(log, std::ranges::greater{}, &Request::millis);
    if (log.size() > k) log.resize(k);
    return log;
}

inline std::vector<std::pair<std::string, int>> popular_paths(const std::vector<Request>& log) {
    std::map<std::string, int> hits;
    for (const auto& path : log | std::views::transform(&Request::path)) ++hits[path];
    // The map is sorted by path already, so a stable sort by count is enough.
    std::vector<std::pair<std::string, int>> out(hits.begin(), hits.end());
    std::ranges::stable_sort(out, std::ranges::greater{}, &std::pair<std::string, int>::second);
    return out;
}

inline int percentile(const std::vector<Request>& log, int p) {
    if (log.empty()) throw std::invalid_argument("percentile of an empty log");
    if (p < 1 || p > 100) throw std::invalid_argument("a percentile is between 1 and 100");
    std::vector<int> times;
    times.reserve(log.size());
    std::ranges::transform(log, std::back_inserter(times), &Request::millis);
    // Whole numbers round up reliably. With doubles, 0.95 * 100 may be a tiny bit
    // more than 95, and ceil would then pick the wrong element.
    const std::size_t rank = (static_cast<std::size_t>(p) * times.size() + 99) / 100;
    const auto wanted = times.begin() + static_cast<std::ptrdiff_t>(rank - 1);
    std::ranges::nth_element(times, wanted);  // one position is all we need
    return *wanted;
}
