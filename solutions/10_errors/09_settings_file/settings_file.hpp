// settings_file: solution

#pragma once

#include <charconv>
#include <exception>
#include <expected>
#include <functional>
#include <optional>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

struct Settings {
    std::string host = "localhost";
    int port = 8080;
    std::optional<std::string> log_file;
    bool verbose = false;
};

struct Problem {
    int line;
    std::string text;
};

namespace detail {

inline std::string_view trim(std::string_view s) {
    const auto first = s.find_first_not_of(" \t\r");  // \r: files from Windows
    if (first == std::string_view::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

inline std::optional<int> parse_port(std::string_view s) {
    int port = 0;
    auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), port);
    if (error != std::errc{} || end != s.data() + s.size() || port < 1 || port > 65535) return std::nullopt;
    return port;
}

// Handles one line. Having "a problem or nothing" as the result lets every
// check leave early, and "at most one problem per line" comes for free.
inline std::optional<std::string> apply_line(std::string_view line, Settings& settings, std::set<std::string>& seen) {
    const auto equals = line.find('=');
    if (equals == std::string_view::npos) return "expected key = value";
    const std::string key(trim(line.substr(0, equals)));
    const std::string value(trim(line.substr(equals + 1)));

    if (key != "host" && key != "port" && key != "log_file" && key != "verbose") return "unknown setting: " + key;
    if (!seen.insert(key).second) return "duplicate setting: " + key;

    if (key == "host") {
        if (value.empty()) return "host must not be empty";
        settings.host = value;
    } else if (key == "port") {
        const auto port = parse_port(value);
        if (!port) return "port must be 1 to 65535, not " + value;
        settings.port = *port;
    } else if (key == "log_file") {
        if (!value.empty()) settings.log_file = value;
    } else {
        if (value != "yes" && value != "no") return "verbose must be yes or no, not " + value;
        settings.verbose = value == "yes";
    }
    return std::nullopt;
}

}  // namespace detail

inline std::expected<Settings, std::vector<Problem>> parse_settings(std::string_view text) {
    Settings settings;
    std::set<std::string> seen;
    std::vector<Problem> problems;

    for (int number = 1; !text.empty(); ++number) {
        const auto end = text.find('\n');
        const std::string_view line = detail::trim(text.substr(0, end));
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);

        if (line.empty() || line.starts_with('#')) continue;
        if (auto problem = detail::apply_line(line, settings, seen)) problems.push_back({number, *problem});
    }
    // Never return half-read settings: the caller gets all or nothing.
    if (!problems.empty()) return std::unexpected(std::move(problems));
    return settings;
}

class SettingsError : public std::runtime_error {
public:
    // The base class is initialised before the members, so `problems` must
    // still be complete when the message is built. Then it can be moved.
    explicit SettingsError(std::vector<Problem> problems)
        : std::runtime_error(summary(problems)), problems_(std::move(problems)) {}
    const std::vector<Problem>& problems() const { return problems_; }

private:
    static std::string summary(const std::vector<Problem>& problems) {
        if (problems.empty()) return "no problems";
        return std::to_string(problems.size()) + (problems.size() == 1 ? " problem" : " problems") +
               ", first in line " + std::to_string(problems.front().line) + ": " + problems.front().text;
    }

    std::vector<Problem> problems_;
};

inline Settings load_settings(std::string_view text) {
    auto settings = parse_settings(text);
    if (!settings) throw SettingsError(std::move(settings.error()));
    return *std::move(settings);
}

// The boundary. Every program and every thread should have one place like this,
// because an exception that nobody catches ends the whole process. It is also
// what you need where exceptions can't pass: callbacks from C code, for example.
inline int run(std::string_view text, const std::function<void(const Settings&)>& server, std::ostream& err) noexcept {
    try {
        server(load_settings(text));
        return 0;
    } catch (const SettingsError& e) {
        for (const Problem& p : e.problems()) err << "line " << p.line << ": " << p.text << '\n';
        return 1;
    } catch (const std::exception& e) {
        err << "fatal: " << e.what() << '\n';
    } catch (...) {
        err << "fatal: unknown error\n";
    }
    return 2;
}
