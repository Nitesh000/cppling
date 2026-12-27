// logs_correlation: One request, a hundred lines
//
// At three in the morning you search the logs of a server that handles 500
// requests at the same time. Their lines are all mixed up. Two habits save you:
//
//   STRUCTURED LOGS   each line is a JSON object, so a machine can filter it:
//       {"level":"info","msg":"paid","request":"r-17","cents":1200}
//   CORRELATION ID    every line of one request carries the same id. It is also
//                     sent on to other services, so that you can follow a request
//                     through the whole system
//
// Nobody wants to pass that id through every function. So we keep it in a
// `thread_local` variable, which every thread has a copy of, and an RAII object
// adds a field at the start of a scope and takes it away at the end:
//
//     LogContext ctx("request", "r-17");
//     log.info("paid", {{"cents", 1200}});      // the request is added by itself
//
// YOUR TASK:
//   - write json_text: the text in quotes, with \" \\ \n \r \t, and \u00XX (four
//     hex digits, lower case) for the other characters below 32
//   - Logger writes one line for each call into the sink: level, msg, then the
//     fields of the context (outermost first), then the fields of the call
//   - if a name appears twice, the inner value wins, and it appears once, at the
//     position of the first one. "level" and "msg" can't be replaced: such fields
//     are left out
//   - lines below the minimum level are not written, and cost nothing: their fields
//     aren't turned into text
//   - when a thread is started, its context is empty. LogContext::capture() takes a
//     copy of the fields, and LogContext(captured) puts them back in another thread
//
// Check it:  ./cppling check logs_correlation
// Stuck?     ./cppling hint logs_correlation

#pragma once

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

inline std::string json_text(std::string_view s) {
    // TODO
    return "\"" + std::string(s) + "\"";
}

using Value = std::variant<bool, long, double, std::string>;

struct Field {
    std::string name;
    Value value;
    Field(std::string n, bool v) : name(std::move(n)), value(v) {}
    Field(std::string n, int v) : name(std::move(n)), value(static_cast<long>(v)) {}
    Field(std::string n, long v) : name(std::move(n)), value(v) {}
    Field(std::string n, double v) : name(std::move(n)), value(v) {}
    Field(std::string n, const char* v) : name(std::move(n)), value(std::string(v)) {}
    Field(std::string n, std::string v) : name(std::move(n)), value(std::move(v)) {}
    Field(std::string n, Value v) : name(std::move(n)), value(std::move(v)) {}
};
using Fields = std::vector<Field>;

// Turns a value into JSON. Doubles are never "nan" here.
inline std::string json_value(const Value& v) {
    // TODO
    return "null";
}

class LogContext {
public:
    LogContext(std::string name, Value value) {
        // TODO
    }
    explicit LogContext(const Fields& captured) {
        // TODO
    }
    ~LogContext() {
        // TODO
    }
    LogContext(const LogContext&) = delete;
    LogContext& operator=(const LogContext&) = delete;

    static Fields capture() {
        // TODO
        return {};
    }
};

enum class Level { Debug, Info, Warn, Error };

class Logger {
public:
    using Sink = std::function<void(const std::string& line)>;

    Logger(Level minimum, Sink sink) : minimum_(minimum), sink_(std::move(sink)) {}

    void debug(std::string_view msg, std::initializer_list<Field> f = {}) { write(Level::Debug, "debug", msg, f); }
    void info(std::string_view msg, std::initializer_list<Field> f = {}) { write(Level::Info, "info", msg, f); }
    void warn(std::string_view msg, std::initializer_list<Field> f = {}) { write(Level::Warn, "warn", msg, f); }
    void error(std::string_view msg, std::initializer_list<Field> f = {}) { write(Level::Error, "error", msg, f); }

private:
    void write(Level level, std::string_view name, std::string_view msg, std::initializer_list<Field> fields) {
        // TODO. The sink is called by one thread at a time.
    }

    Level minimum_;
    Sink sink_;
};
