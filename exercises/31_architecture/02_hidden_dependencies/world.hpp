// The outside world: the clock of the computer, one global configuration, and
// something that writes to a printer. Not part of the task.
#pragma once

#include <ctime>
#include <string>
#include <vector>

struct Config {
    int vat_percent = 19;
    int days_to_pay = 14;
    // The famous singleton: every function can reach it, and every test
    // disturbs all others with it.
    static Config& instance() {
        static Config c;
        return c;
    }
};

struct Printer {
    static inline int printers_created = 0;
    Printer() { ++printers_created; }
    virtual ~Printer() = default;
    virtual void print(const std::string& page) { pages.push_back(page); }
    std::vector<std::string> pages;
};

// Days since 1970-01-01.
inline long today() { return static_cast<long>(std::time(nullptr) / 86'400); }
