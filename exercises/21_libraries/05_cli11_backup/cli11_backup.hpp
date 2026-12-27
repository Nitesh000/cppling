// cli11_backup: A command line like the big ones
//
// Good command line tools explain themselves: --help, short and long names,
// clear errors. CLI11 does all of that. You bind options to variables:
//
//     CLI::App app{"Resizes pictures", "resize"};
//     int width = 100;
//     bool grey = false;
//     std::string file;
//     app.add_option("file", file, "The picture")->required();     // positional
//     app.add_option("-w,--width", width, "In pixels")->check(CLI::Range(1, 5000));
//     app.add_flag("-g,--grey", grey, "Without colours");
//     app.parse(argc, argv);     // throws CLI::ParseError, also for --help!
//
// app.exit(error, out, err) prints the message for such an exception (or the
// help text), and returns the exit code that main should return.
//
// YOUR TASK: write parse_args for this tool:
//     backup [options] source...
//     source             one or more folders, required
//     -t, --target       where to, required
//     -l, --level        compression, 1 to 9, normally 6
//     -x, --exclude      a pattern to skip; may be given several times
//     -n, --dry-run      only show what would happen
//     -v, --verbose      may be repeated: -vv gives 2
//
// Check it:  ./cppling check cli11_backup
// Stuck?     ./cppling hint cli11_backup
#pragma once

#include <CLI/CLI.hpp>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

struct Options {
    std::vector<std::string> sources;
    std::string target;
    int level = 6;
    std::vector<std::string> excludes;
    bool dry_run = false;
    int verbosity = 0;
};

struct ParseResult {
    std::optional<Options> options;  // empty if the program should stop now
    int exit_code = 0;               // for that case
    std::string output;              // what CLI11 printed: help or an error
};

inline ParseResult parse_args(int argc, const char* const* argv) {
    // TODO
    (void)argc;
    (void)argv;
    return {};
}
