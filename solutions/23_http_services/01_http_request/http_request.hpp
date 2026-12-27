// http_request: solution
#pragma once

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <expected>
#include <map>
#include <string>
#include <string_view>

enum class ParseError { incomplete, bad_request, bad_version };

struct Request {
    std::string method;
    std::string target;
    std::string version;
    std::map<std::string, std::string> headers;
    std::string body;
    std::size_t consumed = 0;
};

// The text before the separator. Removes both from `rest`.
inline std::string_view take_until(std::string_view& rest, std::string_view separator) {
    auto at = rest.find(separator);
    auto part = rest.substr(0, at);
    rest.remove_prefix(at == std::string_view::npos ? rest.size() : at + separator.size());
    return part;
}

inline std::string_view trim(std::string_view s) {
    auto first = s.find_first_not_of(" \t");
    if (first == std::string_view::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t") - first + 1);
}

// Not std::tolower: header names are ASCII, whatever the locale says.
inline std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

inline std::expected<Request, ParseError> parse_request(std::string_view input) {
    const auto bad = std::unexpected(ParseError::bad_request);

    // A real server also limits the size of the headers: whoever never sends the
    // empty line would otherwise fill the memory.
    auto end = input.find("\r\n\r\n");
    if (end == std::string_view::npos) return std::unexpected(ParseError::incomplete);
    std::string_view head = input.substr(0, end);

    Request r;
    std::string_view line = take_until(head, "\r\n");
    // Three parts mean exactly two spaces.
    if (std::ranges::count(line, ' ') != 2) return bad;
    r.method = take_until(line, " ");
    r.target = take_until(line, " ");
    r.version = line;
    if (r.method.empty() || !std::ranges::all_of(r.method, [](char c) { return c >= 'A' && c <= 'Z'; })) return bad;
    if (!r.target.starts_with('/') || r.version.empty()) return bad;
    if (r.version != "HTTP/1.1" && r.version != "HTTP/1.0") return std::unexpected(ParseError::bad_version);

    while (!head.empty()) {
        std::string_view header = take_until(head, "\r\n");
        auto colon = header.find(':');
        if (colon == std::string_view::npos || colon == 0) return bad;
        std::string_view name = header.substr(0, colon);
        if (name.find_first_of(" \t") != std::string_view::npos) return bad;
        std::string value(trim(header.substr(colon + 1)));
        auto [it, is_new] = r.headers.try_emplace(lower(name), value);
        // The joined "5, 5" of two lengths isn't a number, so it is refused below. We
        // get that rule for nothing.
        if (!is_new) it->second += ", " + value;
    }

    std::size_t length = 0;
    if (auto it = r.headers.find("content-length"); it != r.headers.end()) {
        const std::string& text = it->second;
        // from_chars is strict: no spaces, no '+', and it reports an overflow. Compare
        // that with std::stoi, which accepts " 5x". The end pointer finds leftovers.
        auto [stop, error] = std::from_chars(text.data(), text.data() + text.size(), length);
        if (error != std::errc{} || stop != text.data() + text.size() || length > 1'000'000) return bad;
    }

    std::size_t start = end + 4;
    if (input.size() - start < length) return std::unexpected(ParseError::incomplete);
    r.body = input.substr(start, length);
    r.consumed = start + length;
    return r;
}

// Now you know what is inside. At work, use a library that has survived years of
// attacks: Boost.Beast, llhttp, or cpp-httplib from the next exercise.
