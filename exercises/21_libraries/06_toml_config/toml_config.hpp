// toml_config: Settings that people like to write
//
// JSON has no comments and hates forgotten commas. TOML is made for humans, and
// this course uses it too: look into the folder curriculum/. With toml++:
//
//     toml::table t = toml::parse(text);                    // or toml::parse_file
//     int size = t["font"]["size"].value_or(12);            // 12 if it is missing
//     if (auto list = t["plugins"].as_array())
//         for (const toml::node& n : *list) ...
//     t.get("title")->source().begin.line                   // where it was written
//
// value_or has a trap: with size = "big" you get 12, and the user wonders why
// the setting is ignored. A good program says what is wrong, and in which line.
//
// YOUR TASK: write load_config.
//     host = "0.0.0.0"          # text, default "127.0.0.1"
//     port = 9000               # 1 to 65535, default 8080
//     [[route]]                 # any number of them, order matters
//     path = "/api"             # required, starts with /
//     target = "http://a:1"     # required
// A problem throws ConfigError. Its message begins with the line: "line 3: ".
// That includes broken TOML, wrong types, and a port or path that makes no
// sense. If a key is missing in a route, use the line of its [[route]].
//
// Check it:  ./cppling check toml_config
// Stuck?     ./cppling hint toml_config
#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <toml.hpp>
#include <vector>

struct ConfigError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Route {
    std::string path;
    std::string target;
};

struct Config {
    std::string host = "127.0.0.1";
    int port = 8080;
    std::vector<Route> routes;
};

inline Config load_config(std::string_view text) {
    // TODO
    (void)text;
    return {};
}
