// checkpoint_stdlib: solution

#pragma once

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <format>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using Day = std::chrono::sys_days;

struct Report {
    std::vector<std::string> deleted;
    std::uintmax_t bytes = 0;

    bool operator==(const Report&) const = default;
};

inline std::string backup_name(const std::string& prefix, Day day) {
    // Year first and with zeros: sorted by name is then sorted by time. (std::format
    // could also do "{}-{:%F}.bak" with the day itself.)
    const std::chrono::year_month_day date{day};
    return std::format("{}-{:04}-{:02}-{:02}.bak", prefix, static_cast<int>(date.year()),
                       static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()));
}

inline std::optional<Day> backup_day(const std::string& prefix, std::string_view name) {
    // Fixed positions make this easy without a regex. A regex built from the prefix would
    // even be wrong: in "c++" the plus signs would have a special meaning.
    constexpr std::string_view form = "-YYYY-MM-DD.bak";
    if (name.size() != prefix.size() + form.size() || !name.starts_with(prefix)) return std::nullopt;
    name.remove_prefix(prefix.size());

    const auto number = [&](std::size_t at, std::size_t length) {
        unsigned value = 0;
        const char* first = name.data() + at;
        std::from_chars(first, first + length, value);
        return value;
    };
    const std::chrono::year_month_day date{std::chrono::year{static_cast<int>(number(1, 4))},
                                           std::chrono::month{number(6, 2)}, std::chrono::day{number(9, 2)}};
    if (!date.ok()) return std::nullopt;
    // A strong trick: write the name for this day and compare. Every deviation (a missing
    // zero, a wrong separator, a letter) shows up here, so the reading above may be lazy.
    // Both functions can never disagree about the format.
    if (backup_name("", date) != name) return std::nullopt;
    return date;
}

inline std::vector<Day> expired(const std::vector<Day>& days, Day today) {
    // A set sorts, so the first day we meet of a month is its earliest.
    std::set<std::chrono::year_month> months;
    std::vector<Day> out;
    for (Day day : std::set<Day>(days.begin(), days.end())) {
        const std::chrono::year_month_day date{day};
        const bool earliest = months.insert(date.year() / date.month()).second;
        // One comparison covers the last 7 days and the future.
        const bool recent = day > today - std::chrono::days(7);
        if (!earliest && !recent) out.push_back(day);
    }
    return out;
}

inline Report clean_up(const std::filesystem::path& folder, const std::string& prefix, Day today, bool dry_run) {
    // First look, then decide, then delete. Deleting files while a directory_iterator is
    // running over the same folder has surprising results. The three steps also make sure
    // that the dry run takes exactly the same decisions.
    std::map<Day, std::filesystem::directory_entry> backups;
    std::vector<Day> days;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (!entry.is_regular_file()) continue;
        if (const auto day = backup_day(prefix, entry.path().filename().string())) {
            backups[*day] = entry;
            days.push_back(*day);
        }
    }

    Report report;
    for (Day day : expired(days, today)) {
        const auto& entry = backups.at(day);
        report.deleted.push_back(entry.path().filename().string());
        report.bytes += entry.file_size();  // before it is gone
        if (!dry_run) std::filesystem::remove(entry.path());
    }
    return report;
}

inline std::string summary(const Report& report) {
    const auto count = report.deleted.size();
    const double kib = static_cast<double>(report.bytes) / 1024;
    std::string size;
    if (report.bytes < 1024) {
        size = std::format("{} B", report.bytes);
    } else if (kib < 1024) {
        size = std::format("{:.1f} KiB", kib);
    } else {
        size = std::format("{:.1f} MiB", kib / 1024);
    }
    return std::format("{} {} deleted, {} freed", count, count == 1 ? "backup" : "backups", size);
}
