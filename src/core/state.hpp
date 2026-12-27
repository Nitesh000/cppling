// What the learner has done so far, kept in .cppling/progress.json.
#pragma once

#include <ctime>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "core/course.hpp"

namespace cppling {

struct Record {
    std::string solved;   // the date, e.g. "2026-01-31", or empty
    int attempts = 0;
    int hints = 0;        // hints revealed so far
    bool peeked = false;  // looked at the solution before solving it
    int xp = 0;
};

class State {
public:
    // Reads the progress file. A damaged one is kept under another name, and
    // `warning` says so.
    static State load(const fs::path& root);

    // Applies a change to what is on disk now, and stores it. That way a
    // dashboard and a command in another terminal don't undo each other.
    void update(const std::function<void(State&)>& change);
    void reload();

    bool solved(const std::string& id) const;
    const Record& record(const std::string& id) const;
    Record& edit(const std::string& id) { return records[id]; }

    int reward(const Exercise& e) const;  // XP for solving it now
    int mark_solved(const Exercise& e);   // the XP earned, 0 when already solved

    Exercise& current_exercise(const Course& c) const;
    // The next one after `e`, then anything skipped earlier; null when done.
    Exercise* next_unsolved(const Course& c, const Exercise* e) const;
    int solved_in(const std::vector<Exercise*>& list) const;
    int solved_in(const Chapter& ch) const;

    int xp() const;
    int streak() const;  // days in a row, ending today or yesterday

    std::string current;    // id of the exercise being worked on
    bool advanced = false;  // solving moved `current` on, so `next` shouldn't skip it
    std::map<std::string, Record> records;
    std::vector<std::string> days;  // sorted dates on which something was solved
    std::string warning;
    std::string today;  // for tests; empty means the real date

    fs::path file;

private:
    std::string date_today() const;
    void parse(const std::string& json);
    std::string to_json() const;
};

std::string rank(int solved, int total);
std::string day_before(const std::string& date);

}  // namespace cppling
