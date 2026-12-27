// spdlog_lazy: Logging that costs nothing when it is off
//
// spdlog is the most popular logging library for C++. A logger has a name, a
// level (messages below it are dropped), and sinks, which are the places the
// text goes to: the terminal, files, or here a stream.
//
//     auto sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
//     auto log = std::make_shared<spdlog::logger>("shop", sink);
//     log->set_level(spdlog::level::info);
//     log->set_pattern("%H:%M:%S [%l] %v");      // %n name, %l level, %v text
//     log->info("sold {} cups to {}", 3, "Ada"); // formats like {fmt}
//
// spdlog formats only if the message is really wanted. But everything you do
// BEFORE the call is done always, also for dropped messages:
//
//     log->debug("state: " + very_long_dump());  // expensive, even when off
//
// YOUR TASK:
// 1. make_logger: a logger called `name`, which writes to `out` with
//    spdlog::sinks::ostream_sink_mt. The pattern is "[level] name: text". It
//    starts at level info, and flushes at once for errors and worse.
// 2. Importer: the messages stay as they are, but Row::dump() must not run
//    for messages that nobody sees.
//
// Check it:  ./cppling check spdlog_lazy
// Stuck?     ./cppling hint spdlog_lazy
#pragma once

#include <spdlog/logger.h>
#include <spdlog/sinks/ostream_sink.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "row.hpp"

inline std::shared_ptr<spdlog::logger> make_logger(const std::string& name, std::ostream& out) {
    // TODO
    (void)out;
    return std::make_shared<spdlog::logger>(name);
}

class Importer {
public:
    explicit Importer(std::shared_ptr<spdlog::logger> log) : log_(std::move(log)) {}

    // Returns how many rows were good.
    int import(const std::vector<Row>& rows) {
        int good = 0;
        for (const Row& row : rows) {
            log_->debug("reading " + row.dump());
            std::string problem = "row " + std::to_string(row.id) + " has no cells: " + row.dump();
            if (row.cells.empty()) {
                log_->warn(problem);
            } else {
                ++good;
            }
        }
        log_->info("imported " + std::to_string(good) + " of " + std::to_string(rows.size()) + " rows");
        return good;
    }

private:
    std::shared_ptr<spdlog::logger> log_;
};
