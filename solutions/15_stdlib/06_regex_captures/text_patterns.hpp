// regex_captures: solution

#pragma once

#include <iterator>
#include <optional>
#include <regex>
#include <string>
#include <vector>

inline bool is_order_number(const std::string& text) {
    // regex_match wants the whole text to fit, so ^ and $ aren't needed. With
    // regex_search, "order AB-1234 please" would be accepted: a very common hole in
    // checks of user input.
    static const std::regex pattern(R"([A-Z]{2}-\d{4,6})");
    return std::regex_match(text, pattern);
}

struct LogLine {
    std::string level;
    std::string module;
    std::string message;
};

inline std::optional<LogLine> parse_log_line(const std::string& line) {
    // \w can't match a colon or a space, so the module must end at the first colon.
    // With (.+) for the module, the pattern would take as much as possible and stop
    // at the *last* colon. Precise classes are better than dots.
    static const std::regex pattern(R"(\[([A-Z]+)\] (\w+): (.+))");
    std::smatch m;
    if (!std::regex_match(line, m, pattern)) return std::nullopt;
    // The groups point into `line`. .str() makes strings of our own. For the same
    // reason you can't pass a temporary string to regex_match together with m.
    return LogLine{m[1].str(), m[2].str(), m[3].str()};
}

inline std::vector<std::string> hashtags(const std::string& text) {
    static const std::regex pattern(R"(#(\w+))");
    std::vector<std::string> tags;
    // An iterator without arguments is the end.
    for (std::sregex_iterator it(text.begin(), text.end(), pattern), end; it != end; ++it) tags.push_back((*it)[1].str());
    return tags;
}

inline std::string iso_dates(const std::string& text) {
    // The dots need a backslash, or they would stand for any character. \b is the
    // border of a word: it keeps us from cutting a date out of a longer number.
    static const std::regex pattern(R"(\b(\d{2})\.(\d{2})\.(\d{4})\b)");
    return std::regex_replace(text, pattern, "$3-$2-$1");
}
