// spdlog_lazy: solution
#pragma once

#include <spdlog/logger.h>
#include <spdlog/sinks/ostream_sink.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "row.hpp"

inline std::shared_ptr<spdlog::logger> make_logger(const std::string& name, std::ostream& out) {
    // "_mt" sinks have a mutex and may be shared by threads. "_st" ones are a
    // little faster, for programs with a single thread.
    auto sink = std::make_shared<spdlog::sinks::ostream_sink_mt>(out);
    auto log = std::make_shared<spdlog::logger>(name, sink);
    log->set_pattern("[%l] %n: %v");
    log->set_level(spdlog::level::info);
    // Flushing every line is slow, never flushing loses the lines you need most.
    log->flush_on(spdlog::level::err);
    return log;
}

// The nicest way: teach {fmt} to print a Row. We hand over the row itself, and
// dump() only runs when spdlog has decided to format the message.
// The alternative: `if (log->should_log(spdlog::level::debug)) ...` around it.
template <>
struct fmt::formatter<Row> : fmt::formatter<std::string_view> {
    auto format(const Row& row, format_context& ctx) const {
        return formatter<std::string_view>::format(row.dump(), ctx);
    }
};

class Importer {
public:
    // The logger is passed in, not taken from a global variable. So tests can
    // read the messages, as you see.
    explicit Importer(std::shared_ptr<spdlog::logger> log) : log_(std::move(log)) {}

    int import(const std::vector<Row>& rows) {
        int good = 0;
        for (const Row& row : rows) {
            log_->debug("reading {}", row);
            if (row.cells.empty()) {
                log_->warn("row {} has no cells: {}", row.id, row);
            } else {
                ++good;
            }
        }
        log_->info("imported {} of {} rows", good, rows.size());
        return good;
    }

private:
    std::shared_ptr<spdlog::logger> log_;
};
