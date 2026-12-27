// toml_config: solution
#pragma once

#include <cstdint>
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

// One function that knows how an error looks. Everything else just uses it.
[[noreturn]] inline void config_error(const toml::source_region& where, const std::string& what) {
    throw ConfigError("line " + std::to_string(where.begin.line) + ": " + what);
}

// Text that must be there. `parent` is the table, for the line if it isn't.
inline std::string required_text(const toml::table& parent, std::string_view key) {
    const toml::node* node = parent.get(key);
    if (!node) config_error(parent.source(), "'" + std::string(key) + "' is missing");
    // as_string() gives a pointer, and it is null for any other type.
    const auto* text = node->as_string();
    if (!text) config_error(node->source(), "'" + std::string(key) + "' must be a text in quotes");
    return text->get();
}

inline Config load_config(std::string_view text) {
    toml::table root;
    try {
        root = toml::parse(text);
    } catch (const toml::parse_error& e) {
        config_error(e.source(), std::string(e.description()));
    }

    Config config;  // begins with the defaults
    if (root.contains("host")) config.host = required_text(root, "host");

    if (const toml::node* node = root.get("port")) {
        // is_integer, because value<int>() would accept 80.0 as well. Compare
        // as 64 bits, before the number is made smaller.
        const auto* port = node->as_integer();
        if (!port) config_error(node->source(), "'port' must be a whole number");
        const std::int64_t value = port->get();
        if (value < 1 || value > 65535) config_error(node->source(), "'port' must be 1 to 65535");
        config.port = static_cast<int>(value);
    }

    if (const toml::node* node = root.get("route")) {
        const toml::array* routes = node->as_array();
        if (!routes) config_error(node->source(), "write routes as [[route]]");
        for (const toml::node& entry : *routes) {
            const toml::table* route = entry.as_table();
            if (!route) config_error(entry.source(), "write routes as [[route]]");
            Route r{required_text(*route, "path"), required_text(*route, "target")};
            if (!r.path.starts_with('/')) config_error(route->get("path")->source(), "'path' must start with /");
            config.routes.push_back(std::move(r));
        }
    }
    // Real projects often go one step further and report unknown keys, because
    // `prot = 9000` is a typo that nobody finds otherwise.
    return config;
}
