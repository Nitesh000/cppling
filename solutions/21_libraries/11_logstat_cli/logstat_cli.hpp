// logstat_cli: solution
#pragma once

#include <fmt/format.h>
#include <fmt/ranges.h>

#include <CLI/CLI.hpp>
#include <algorithm>
#include <functional>
#include <istream>
#include <magic_enum/magic_enum.hpp>
#include <map>
#include <nlohmann/json.hpp>
#include <optional>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <toml.hpp>
#include <utility>
#include <vector>

enum class Level { debug, info, warning, error };
enum class Format { text, json };

// Each step has its own types and its own function: settings, counting, output.
// So you can change the output without reading the parser.
struct Settings {
    Level min_level = Level::debug;
    Format format = Format::text;
    std::set<std::string> ignore;
};

struct ServiceStats {
    std::string name;
    int count = 0;
    int measured = 0;  // lines with "ms"
    double total_ms = 0;
    std::optional<double> average() const {
        return measured ? std::optional(total_ms / measured) : std::nullopt;
    }
};

struct Report {
    std::vector<ServiceStats> services;
    int skipped = 0;
};

template <class E>
std::optional<E> parse_enum(std::string_view text) {
    return magic_enum::enum_cast<E>(text, magic_enum::case_insensitive);
}

// --- settings -----------------------------------------------------------------

template <class E>
void read_enum(const toml::table& t, std::string_view key, E& target) {
    const toml::node* node = t.get(key);
    if (!node) return;
    const auto text = node->value<std::string>();
    const auto value = text ? parse_enum<E>(*text) : std::nullopt;
    if (!value)
        throw std::runtime_error(fmt::format("line {}: '{}' must be one of: {}", node->source().begin.line, key,
                                             fmt::join(magic_enum::enum_names<E>(), ", ")));
    target = *value;
}

// Changes only what the file mentions. That is the whole trick behind "the
// later ones win": apply the sources one after the other to the same struct.
inline void apply_file(const std::string& path, Settings& s) {
    const toml::table t = toml::parse_file(path);  // throws if there is no file
    read_enum(t, "min_level", s.min_level);
    read_enum(t, "format", s.format);
    if (const toml::node* node = t.get("ignore")) {
        const toml::array* list = node->as_array();
        if (!list) throw std::runtime_error("'ignore' must be a list");
        for (const toml::node& entry : *list) {
            const auto name = entry.value<std::string>();
            if (!name) throw std::runtime_error("'ignore' may only contain texts");
            s.ignore.insert(*name);
        }
    }
}

// --- counting -----------------------------------------------------------------

struct Line {
    Level level;
    std::string service;
    std::optional<double> ms;
};

inline std::optional<Line> parse_line(const std::string& text) {
    // With these arguments, parse returns "discarded" instead of throwing. Bad
    // lines are normal in log files, and exceptions are slow.
    const auto j = nlohmann::json::parse(text, nullptr, false);
    if (!j.is_object()) return std::nullopt;
    const auto level = j.find("level"), service = j.find("service"), ms = j.find("ms");
    if (level == j.end() || !level->is_string() || service == j.end() || !service->is_string()) return std::nullopt;
    const auto parsed = parse_enum<Level>(level->get<std::string>());
    if (!parsed) return std::nullopt;
    Line line{*parsed, service->get<std::string>(), std::nullopt};
    if (ms != j.end()) {
        if (!ms->is_number()) return std::nullopt;
        line.ms = ms->get<double>();
    }
    return line;
}

// Reads line by line: a log file of 50 GB needs no more memory than a small one.
inline Report count(std::istream& in, const Settings& settings) {
    Report report;
    std::map<std::string, ServiceStats> by_name;
    for (std::string text; std::getline(in, text);) {
        if (text.empty()) continue;
        const auto line = parse_line(text);
        if (!line) {
            ++report.skipped;
            continue;
        }
        if (line->level < settings.min_level || settings.ignore.contains(line->service)) continue;
        ServiceStats& s = by_name[line->service];
        s.name = line->service;
        ++s.count;
        if (line->ms) {
            ++s.measured;
            s.total_ms += *line->ms;
        }
    }
    for (auto& [name, stats] : by_name) report.services.push_back(std::move(stats));
    // The map has sorted the names already. stable_sort keeps that order for
    // services with the same count.
    std::ranges::stable_sort(report.services, std::ranges::greater{}, &ServiceStats::count);
    return report;
}

// --- output -------------------------------------------------------------------

inline void print_text(const Report& report, std::ostream& out) {
    for (const auto& s : report.services) {
        if (const auto average = s.average()) out << fmt::format("{:<12}{:>5}{:>10.1f} ms\n", s.name, s.count, *average);
        else out << fmt::format("{:<12}{:>5}{:>10}\n", s.name, s.count, "-");
    }
    if (report.skipped) out << fmt::format("{} line{} skipped\n", report.skipped, report.skipped == 1 ? "" : "s");
}

inline void print_json(const Report& report, std::ostream& out) {
    auto services = nlohmann::json::array();  // a plain `json` would be null when empty
    for (const auto& s : report.services) {
        nlohmann::json entry = {{"name", s.name}, {"count", s.count}, {"average_ms", nullptr}};
        if (const auto average = s.average()) entry["average_ms"] = *average;
        services.push_back(std::move(entry));
    }
    out << nlohmann::json{{"services", std::move(services)}, {"skipped", report.skipped}}.dump(2) << '\n';
}

// --- all together -------------------------------------------------------------

// Lets CLI11 check the text, so that its error message names the option.
template <class E>
CLI::Validator one_of() {
    return CLI::Validator(
        [](std::string& text) {
            return parse_enum<E>(text) ? std::string() : "'" + text + "' is unknown";
        },
        fmt::format("{}", fmt::join(magic_enum::enum_names<E>(), "|")));
}

inline int run(int argc, const char* const* argv, std::istream& in, std::ostream& out, std::ostream& err) {
    CLI::App app{"Sums up log lines by service", "logstat"};
    // Texts, not the final values: empty means "not given". With the default in
    // here we couldn't tell `--min-level debug` from no option at all, and the
    // file would win over the command line.
    std::string config, min_level, format;
    app.add_option("-c,--config", config, "Configuration file (TOML)");
    app.add_option("-m,--min-level", min_level, "Leave out less important lines")->check(one_of<Level>());
    app.add_option("-f,--format", format, "How to print the report")->check(one_of<Format>());
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) {
        return app.exit(e, out, err);
    }

    Settings settings;
    try {
        if (!config.empty()) apply_file(config, settings);
    } catch (const std::exception& e) {  // toml::parse_error is one, too
        err << "logstat: " << config << ": " << e.what() << '\n';
        return 2;
    }
    if (!min_level.empty()) settings.min_level = *parse_enum<Level>(min_level);
    if (!format.empty()) settings.format = *parse_enum<Format>(format);

    const Report report = count(in, settings);
    settings.format == Format::json ? print_json(report, out) : print_text(report, out);
    return 0;
}
