// checkpoint_stdlib: Checkpoint: Room for new backups
//
// Every night a computer writes a backup, such as photos-2030-01-31.bak. After a year the
// disk is full. So somebody has to delete old ones, but wisely: yesterday's are needed
// most, and from time to time you want to go far back. A common rule keeps
//
//     - all backups of the last 7 days (today and the 6 days before)
//     - and of every month the earliest backup that exists, for ever
//     - and backups from the future. The clock may be wrong, so better touch nothing
//
//     Jan 1 .. 2 .. 3 ..... 31 | Feb 1 .. 2 ........ 18 .. 19 .. 20 ... 24 (today)
//     keep                       keep                [ last 7 days       ]
//
// This program deletes files. Such programs deserve extra care: it looks only at names
// that fit exactly, it never touches folders, and it can say what it *would* do (a dry
// run) without doing it.
//
// YOUR TASK: write the five functions, with <chrono>, <filesystem>, <charconv> or <regex>,
// and <format>.
//
// Check it:  ./cppling check checkpoint_stdlib
// Stuck?     ./cppling hint checkpoint_stdlib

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
    std::vector<std::string> deleted;  // file names, oldest backup first
    std::uintmax_t bytes = 0;          // how much room they used

    bool operator==(const Report&) const = default;
};

// backup_name("photos", 31 January 2030) is "photos-2030-01-31.bak". Years have 4 digits.
inline std::string backup_name(const std::string& prefix, Day day) {
    return "";  // TODO
}

// The way back. Nothing if the name has another form or prefix, or if there is no such day.
inline std::optional<Day> backup_day(const std::string& prefix, std::string_view name) {
    return std::nullopt;  // TODO
}

// Which of these days may be deleted, by the rule above? From old to new.
inline std::vector<Day> expired(const std::vector<Day>& days, Day today) {
    return {};  // TODO
}

// Deletes the expired backups with this prefix, directly in `folder` (not in folders
// inside). With dry_run nothing is deleted, but the report is the same.
inline Report clean_up(const std::filesystem::path& folder, const std::string& prefix, Day today, bool dry_run) {
    return {};  // TODO
}

// "3 backups deleted, 1.5 KiB freed". Below 1024 bytes: "512 B". Then KiB, and from
// 1024 KiB on MiB, both with one digit behind the point. One is "1 backup deleted".
inline std::string summary(const Report& report) {
    return "";  // TODO
}
