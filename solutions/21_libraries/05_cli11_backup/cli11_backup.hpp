// cli11_backup: solution
#pragma once

#include <CLI/CLI.hpp>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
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
    std::optional<Options> options;
    int exit_code = 0;
    std::string output;
};

// A function that returns everything, instead of calling std::exit. So tests
// can check the command line without starting a process. main() only prints
// `output` and returns `exit_code`.
inline ParseResult parse_args(int argc, const char* const* argv) {
    Options o;
    CLI::App app{"Copies folders to a safe place", "backup"};
    // capture_default_str shows [6] in the help text, taken from the struct.
    app.add_option("source", o.sources, "Folders to save")->required();
    app.add_option("-t,--target", o.target, "Where to put the copy")->required();
    app.add_option("-l,--level", o.level, "Compression")->check(CLI::Range(1, 9))->capture_default_str();
    // An option with a vector is greedy: it would swallow `docs` and `music` in
    // `-x *.tmp docs music`. This limits it to one value each time.
    app.add_option("-x,--exclude", o.excludes, "Pattern to skip")->allow_extra_args(false);
    app.add_flag("-n,--dry-run", o.dry_run, "Only show what would happen");
    // Bound to an int, a flag counts.
    app.add_flag("-v,--verbose", o.verbosity, "Say more (repeat for even more)");

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) {
        // --help arrives here as well, with the exit code 0.
        std::ostringstream text;
        const int code = app.exit(e, text, text);
        return {.options = std::nullopt, .exit_code = code, .output = text.str()};
    }
    return {.options = std::move(o), .exit_code = 0, .output = ""};
}
