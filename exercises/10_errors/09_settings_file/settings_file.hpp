// settings_file: Checkpoint: the settings file
//
// Your program reads its settings from a text like this:
//
//     # the web server
//     host = example.org
//     port = 9000
//
//     log_file = /var/log/web.log
//     verbose = yes
//
// Bad settings are normal: people make typing mistakes. A program that reports
// one mistake, and after the repair the next one, is annoying. So collect them
// all. Three layers, each with the kind of error handling that suits it:
//
//     parse_settings   returns std::expected: settings, or a list of errors
//          |
//     load_settings    for callers who can't go on without: throws SettingsError
//          |
//     run              the outermost layer: noexcept, prints, returns an exit code
//
// YOUR TASK:
//   1. parse_settings
//      - Lines are counted from 1. Spaces and tabs around lines, keys and
//        values don't matter. Skip empty lines and lines starting with '#'.
//      - Everything else must be "key = value", split at the first '='. If not:
//        a Problem with that line number and the text "expected key = value".
//      - Text of the other problems, with the key or value in place of ...:
//          unknown setting: ...       (keys: host, port, log_file, verbose)
//          duplicate setting: ...     (the second time a known key appears)
//          host must not be empty
//          port must be 1 to 65535, not ...
//          verbose must be yes or no, not ...
//        At most one problem per line, in the order of the list above.
//      - An empty log_file is the same as none.
//      - Return all problems, sorted by line, or else the Settings. Settings
//        that don't appear keep their default values.
//   2. SettingsError keeps the problems. what() is for example
//      "2 problems, first in line 3: unknown setting: hots" ("1 problem, ...").
//      load_settings returns the settings or throws it.
//   3. run loads the settings and calls the server. It returns
//        0  after a normal end
//        1  for bad settings, one line for each problem in `err`:
//           "line 3: unknown setting: hots\n"
//        2  if the server fails, with "fatal: " + what() + "\n" in `err`, or
//           "fatal: unknown error\n" for things that aren't a std::exception.
//      No exception may leave it.
//
// Check it:  ./cppling check settings_file
// Stuck?     ./cppling hint settings_file

#pragma once

#include <exception>
#include <expected>
#include <functional>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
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

inline std::expected<Settings, std::vector<Problem>> parse_settings(std::string_view text) {
    (void)text;  // TODO
    return Settings{};
}

class SettingsError : public std::runtime_error {
public:
    explicit SettingsError(std::vector<Problem> problems) : std::runtime_error("TODO") {
        (void)problems;  // TODO
    }
    const std::vector<Problem>& problems() const { return problems_; }

private:
    std::vector<Problem> problems_;
};

inline Settings load_settings(std::string_view text) {
    (void)text;  // TODO
    return Settings{};
}

inline int run(std::string_view text, const std::function<void(const Settings&)>& server, std::ostream& err) noexcept {
    (void)text, (void)server, (void)err;  // TODO
    return -1;
}
