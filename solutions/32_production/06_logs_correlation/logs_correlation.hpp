// logs_correlation: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <format>
#include <functional>
#include <initializer_list>
#include <mutex>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

inline std::string json_text(std::string_view s) {
    std::string out = "\"";
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                // The cast matters: the bytes of UTF-8 text are negative chars on
                // many machines, and would be "below 32" as well.
                if (static_cast<unsigned char>(c) < 32) out += std::format("\\u{:04x}", static_cast<unsigned>(c));
                else out += c;
        }
    }
    return out + "\"";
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

inline std::string json_value(const Value& v) {
    return std::visit(
        [](const auto& x) {
            if constexpr (std::is_same_v<std::decay_t<decltype(x)>, std::string>) return json_text(x);
            else return std::format("{}", x);  // true, 42 and 0.5 are valid JSON
        },
        v);
}

class LogContext {
public:
    LogContext(std::string name, Value value) { stack().emplace_back(std::move(name), std::move(value)); }
    explicit LogContext(const Fields& captured) { stack().insert(stack().end(), captured.begin(), captured.end()); }

    // Cut back to the old size. Scopes end in reverse order, so that is enough.
    ~LogContext() { stack().erase(stack().begin() + static_cast<std::ptrdiff_t>(before_), stack().end()); }

    LogContext(const LogContext&) = delete;
    LogContext& operator=(const LogContext&) = delete;

    static Fields capture() { return stack(); }

private:
    static Fields& stack() {
        thread_local Fields fields;
        return fields;
    }
    std::size_t before_ = stack().size();  // initialised before the constructor's body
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
        if (level < minimum_) return;

        Fields all;
        auto add = [&](const Field& f) {
            if (f.name == "level" || f.name == "msg") return;
            // A linear search is fine for the handful of fields that a line has.
            auto it = std::ranges::find(all, f.name, &Field::name);
            if (it == all.end()) all.push_back(f);
            else it->value = f.value;
        };
        for (auto& f : LogContext::capture()) add(f);
        for (auto& f : fields) add(f);

        std::string line = "{\"level\":" + json_text(name) + ",\"msg\":" + json_text(msg);
        for (auto& f : all) line += "," + json_text(f.name) + ":" + json_value(f.value);
        line += "}";

        // Build the line first and lock only for the output.
        std::scoped_lock lock(m_);
        sink_(line);
    }

    Level minimum_;
    Sink sink_;
    std::mutex m_;
};

// spdlog can do most of this for you. With coroutines or thread pools, a
// thread_local context gets lost at every jump, so capture it together with the
// job. The header "traceparent" is the standard for the id between services.
