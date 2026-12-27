// secret_redaction: Bug hunt: the password in the log
//
// Nobody writes a password into a log on purpose. It happens by accident: somebody
// logs a whole config, a URL, or an exception text. Logs are copied to many systems,
// and many people can read them. If a secret was there once, it has to be replaced.
//
// Two protections work together:
//
//   1. A TYPE that can't be printed by accident. Only a function whose name catches
//      the eye in a review hands out the value:
//          Secret key("abc");
//          log << key;              prints ***
//          connect(key.reveal());
//   2. A FILTER as the last net, which looks for patterns in the finished text:
//          password=hunter2 user=ada   -->   password=*** user=ada
//
// YOUR TASK: both are here, and both have holes. Find them all.
//   Secret
//     - neither << nor std::format show the value or its LENGTH: always ***
//     - it doesn't convert to std::string by itself
//     - == compares two secrets in a time that doesn't depend on WHERE they differ.
//       Otherwise an attacker can guess the value byte by byte with a stopwatch.
//       `comparisons` counts the bytes for the tests: always the longer length
//   redact(text)
//     - the names password, passwd, secret, token and api_key, in upper or lower
//       case, also as the end of a longer name (db_password), followed by = or :
//       with or without spaces and with or without quotes around the name and
//       around the value. The value ends at a space, comma, semicolon, & or }, or,
//       if it begins with a quote, at the next quote. The quotes stay
//     - "Authorization: Bearer abc" and "Basic abc" become "Authorization: Bearer
//       ***" and "Basic ***"
//     - in URLs only the password disappears: postgres://ada:***@db/shop
//     - every appearance is replaced, not only the first
//
// Check it:  ./cppling check secret_redaction
// Stuck?     ./cppling hint secret_redaction

#pragma once

#include <algorithm>
#include <cstddef>
#include <format>
#include <ostream>
#include <regex>
#include <string>
#include <utility>

class Secret {
public:
    static inline std::size_t comparisons = 0;

    Secret(std::string value) : value_(std::move(value)) {}

    operator std::string() const { return value_; }
    const std::string& reveal() const { return value_; }

    friend bool operator==(const Secret& a, const Secret& b) {
        if (a.value_.size() != b.value_.size()) return false;
        for (std::size_t i = 0; i < a.value_.size(); ++i) {
            ++comparisons;
            if (a.value_[i] != b.value_[i]) return false;
        }
        return true;
    }

    friend std::ostream& operator<<(std::ostream& out, const Secret& s) { return out << std::string(s.value_.size(), '*'); }

private:
    std::string value_;
};

template <>
struct std::formatter<Secret> : std::formatter<std::string> {
    auto format(const Secret& s, std::format_context& ctx) const { return std::formatter<std::string>::format(s.reveal(), ctx); }
};

inline std::string redact(const std::string& text) {
    static const std::regex names(R"((password|token)=(\S+))");
    return std::regex_replace(text, names, "$1=***", std::regex_constants::format_first_only);
}
