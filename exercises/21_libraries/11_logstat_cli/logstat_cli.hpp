// logstat_cli: Checkpoint: a tool with a configuration
//
// Real tools are glue: a command line, a configuration file, data in, a report
// out. You know a good library for each part. `logstat` reads log lines from
// its input, one JSON object per line, and sums them up by service:
//
//     {"level": "error", "service": "shop", "ms": 120}
//
//     $ logstat --config logstat.toml --min-level warning < app.log
//     shop            2     110.0 ms
//     mail            1       7.5 ms
//     1 line skipped
//
// Settings come from three places. The later ones win:
//     built-in defaults  <  configuration file  <  command line
//
// YOUR TASK: write run(). It is main() without the global things, for tests.
//
// Command line (CLI11)       Configuration (toml++)        Default
//   -c, --config FILE
//   -m, --min-level LEVEL      min_level = "info"           debug
//   -f, --format text|json     format = "text"              text
//                              ignore = ["healthcheck"]     none
//
// - Levels: debug, info, warning, error (upper or lower case). Lines below the
//   minimum and services in `ignore` are left out, without a comment.
// - A line is skipped, and counted, if it is no JSON object, if level or service
//   is missing or wrong, or if "ms" is there but no number. Without "ms", a line
//   counts, but not for the average. Empty lines mean nothing at all.
// - Order: most lines first, then by name.
// - text: "{:<12}{:>5}{:>10.1f} ms", or "{:<12}{:>5}         -" without any ms.
//   At the end "1 line skipped" or "5 lines skipped", but nothing for 0.
// - json: {"services": [{"name": "shop", "count": 2, "average_ms": 110.0}],
//   "skipped": 1}. average_ms is null if there is no ms.
// - Returns 0 if all went well. For --help and mistakes on the command line, what
//   CLI11 returns. For a bad or missing configuration file 2. Errors go to err,
//   and out stays empty.
//
// Check it:  ./cppling check logstat_cli
// Stuck?     ./cppling hint logstat_cli
#pragma once

#include <fmt/format.h>

#include <CLI/CLI.hpp>
#include <istream>
#include <magic_enum/magic_enum.hpp>
#include <nlohmann/json.hpp>
#include <ostream>
#include <toml.hpp>

enum class Level { debug, info, warning, error };
enum class Format { text, json };

inline int run(int argc, const char* const* argv, std::istream& in, std::ostream& out, std::ostream& err) {
    // TODO
    (void)argc;
    (void)argv;
    (void)in;
    (void)out;
    (void)err;
    return 0;
}
