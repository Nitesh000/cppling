// config_validation: solution

#pragma once

#include <algorithm>
#include <charconv>
#include <chrono>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

using Environment = std::map<std::string, std::string>;

enum class LogLevel { Debug, Info, Warn, Error };

struct Config {
    std::string name = "app";
    int port = 8080;
    std::string database_url;
    LogLevel log_level = LogLevel::Info;
    std::chrono::milliseconds timeout{30'000};
};

struct ConfigError : std::runtime_error {
    std::vector<std::string> problems;
    explicit ConfigError(std::vector<std::string> p) : std::runtime_error("invalid configuration"), problems(std::move(p)) {}
};

// Digits only. Nothing: not a number. A number above `most`, however big, becomes
// most + 1, so that every caller can say "too big" without fear of an overflow.
inline std::optional<long> parse_digits(std::string_view s, long most) {
    if (s.empty() || s.find_first_not_of("0123456789") != std::string_view::npos) return std::nullopt;
    long n = 0;
    auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), n);
    if (error == std::errc::result_out_of_range || n > most) return most + 1;
    return n;
}

inline Config load_config(const Environment& env) {
    Config c;
    std::vector<std::string> problems;
    auto get = [&](const std::string& name) -> std::optional<std::string> {
        auto it = env.find(name);
        return it == env.end() ? std::nullopt : std::optional(it->second);
    };
    auto quoted = [](const std::string& s) { return "\"" + s + "\""; };

    if (auto text = get("PORT")) {
        auto n = parse_digits(*text, 65535);
        if (!n) problems.push_back("PORT: " + quoted(*text) + " is not a number");
        else if (*n < 1 || *n > 65535) problems.push_back("PORT: " + *text + " is not between 1 and 65535");
        else c.port = static_cast<int>(*n);
    }

    // No default here. A guess such as "localhost" would connect the production
    // server to the wrong database, or hide that somebody forgot the setting.
    c.database_url = get("DATABASE_URL").value_or("");
    if (c.database_url.empty()) problems.push_back("DATABASE_URL: is missing");

    if (auto text = get("LOG_LEVEL")) {
        static const std::map<std::string, LogLevel> levels{
            {"debug", LogLevel::Debug}, {"info", LogLevel::Info}, {"warn", LogLevel::Warn}, {"error", LogLevel::Error}};
        if (auto it = levels.find(*text); it != levels.end()) c.log_level = it->second;
        else problems.push_back("LOG_LEVEL: " + quoted(*text) + " is not one of debug, info, warn, error");
    }

    if (auto text = get("TIMEOUT")) {
        constexpr long most = 300'000;  // 5 minutes in ms
        const auto split = std::min(text->find_first_not_of("0123456789"), text->size());
        const std::string unit = text->substr(split);
        const long factor = unit == "ms" ? 1 : unit == "s" ? 1000 : unit == "m" ? 60'000 : 0;
        const auto n = parse_digits(text->substr(0, split), most);
        if (!n || factor == 0) problems.push_back("TIMEOUT: " + quoted(*text) + " is not a duration such as 250ms, 30s or 2m");
        // n is at most 300001 here, so the product fits easily.
        else if (*n * factor < 1 || *n * factor > most) problems.push_back("TIMEOUT: " + quoted(*text) + " is not between 1ms and 5m");
        else c.timeout = std::chrono::milliseconds(*n * factor);
    }

    c.name = get("APP_NAME").value_or(c.name);
    for (auto& [name, _] : env)  // sorted, because it's a std::map
        if (name.starts_with("APP_") && name != "APP_NAME") problems.push_back(name + ": is not a known setting");

    if (!problems.empty()) throw ConfigError(std::move(problems));
    return c;
}

// main catches ConfigError, prints every line and exits with a code that isn't 0.
// Then the platform keeps the old version running, and nobody notices the mistake
// except you. Never print the values of secrets, though: see secret_redaction.
