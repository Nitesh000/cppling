// config_validation: All mistakes at once, at the start
//
// Programs in containers get their settings from environment variables. They are
// only text, and text can be wrong: PORT=808O, with a letter O. The worst answer is
// to start anyway and to fail at night, when the setting is used for the first
// time. The second worst is to report one mistake, wait for the next deployment,
// and then report the next one.
//
//     read the text --> turn it into real types --> check the rules
//            all problems are collected, then: a valid Config, or a full list
//
// After that, no other part of the program reads the environment. It gets a
// Config with proper types, which is known to be valid: "parse, don't validate".
//
// std::from_chars reads numbers strictly. Look at both parts of the result:
//
//     int n = 0;
//     auto [end, error] = std::from_chars(first, last, n);
//     // error == std::errc{} and end == last: all of it was a number
//
// YOUR TASK: write load_config. It throws ConfigError with all problems, in the
// order of this list. Texts are compared exactly.
//   PORT          a whole number, 1 to 65535, default 8080
//                     PORT: "808O" is not a number
//                     PORT: 70000 is not between 1 and 65535
//   DATABASE_URL  required, and not empty    DATABASE_URL: is missing
//   LOG_LEVEL     default "info"
//                     LOG_LEVEL: "loud" is not one of debug, info, warn, error
//   TIMEOUT       a number and a unit: 250ms, 30s or 2m. Default 30s. It must be
//                 more than 0 and at most 5m, and must not overflow
//                     TIMEOUT: "30" is not a duration such as 250ms, 30s or 2m
//                     TIMEOUT: "0s" is not between 1ms and 5m
//   every other name that begins with "APP_" is probably a typing mistake:
//                     APP_PROT: is not a known setting       (in alphabetical order)
//                 The only one that is allowed is APP_NAME. Its default is "app"
// A number is digits only: no sign, no spaces. If it's too big for its type, it
// counts as "not between".
//
// Check it:  ./cppling check config_validation
// Stuck?     ./cppling hint config_validation

#pragma once

#include <charconv>
#include <chrono>
#include <cstdlib>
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

inline Config load_config(const Environment& env) {
    // TODO
    Config c;
    if (auto it = env.find("PORT"); it != env.end()) c.port = std::atoi(it->second.c_str());
    if (auto it = env.find("DATABASE_URL"); it != env.end()) c.database_url = it->second;
    return c;
}
