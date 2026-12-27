// secret_redaction: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <format>
#include <ostream>
#include <regex>
#include <string>
#include <string_view>
#include <utility>

class Secret {
public:
    static inline std::size_t comparisons = 0;

    explicit Secret(std::string value) : value_(std::move(value)) {}

    // You can search a whole code base for "reveal". You can't search for an
    // implicit conversion, so that one is gone.
    const std::string& reveal() const { return value_; }

    friend bool operator==(const Secret& a, const Secret& b) {
        // Collect all differences and look at the result only at the end. No early
        // return, not even for the length. Libraries have ready functions for it,
        // for example CRYPTO_memcmp in OpenSSL: use those in real code, because a
        // clever compiler could shorten a loop like this one.
        const std::size_t n = std::max(a.value_.size(), b.value_.size());
        unsigned difference = a.value_.size() != b.value_.size();
        for (std::size_t i = 0; i < n; ++i) {
            ++comparisons;
            const unsigned x = i < a.value_.size() ? static_cast<unsigned char>(a.value_[i]) : 0;
            const unsigned y = i < b.value_.size() ? static_cast<unsigned char>(b.value_[i]) : 0;
            difference |= x ^ y;
        }
        return difference == 0;
    }

    friend std::ostream& operator<<(std::ostream& out, const Secret&) { return out << "***"; }

private:
    std::string value_;
};

template <>
struct std::formatter<Secret> : std::formatter<std::string_view> {
    auto format(const Secret&, std::format_context& ctx) const { return std::formatter<std::string_view>::format("***", ctx); }
};

inline std::string redact(const std::string& text) {
    constexpr auto flags = std::regex::icase | std::regex::ECMAScript;
    // name, perhaps a quote, = or :, spaces, and then one of three kinds of value.
    // The name must be followed directly by the separator, so "secretary: Bob" and
    // "tokens=5" don't match.
    static const std::regex quoted2(R"re(((?:password|passwd|secret|token|api_key)["']?\s*[=:]\s*)"[^"]*")re", flags);
    static const std::regex quoted1(R"re(((?:password|passwd|secret|token|api_key)["']?\s*[=:]\s*)'[^']*')re", flags);
    static const std::regex plain(R"re(((?:password|passwd|secret|token|api_key)["']?\s*[=:]\s*)[^\s,;&}"'][^\s,;&}]*)re", flags);
    static const std::regex header(R"re((authorization["']?\s*[=:]\s*["']?(?:bearer|basic)\s+)[^\s,;"']+)re", flags);
    static const std::regex url(R"re((://[^\s/:@]+:)[^\s/@]+@)re");

    std::string out = std::regex_replace(text, quoted2, "$1\"***\"");
    out = std::regex_replace(out, quoted1, "$1'***'");
    out = std::regex_replace(out, plain, "$1***");
    out = std::regex_replace(out, header, "$1***");
    return std::regex_replace(out, url, "$1***@");
}

// A filter can only find what it knows, so the type is the better protection. And
// secrets don't belong into the repository at all: use a secret manager, and a
// scanner such as gitleaks in the CI.
