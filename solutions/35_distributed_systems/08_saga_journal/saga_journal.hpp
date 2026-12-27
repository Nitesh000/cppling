// saga_journal: solution
#pragma once

#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

struct Step {
    std::string name;
    std::function<bool()> action;
    std::function<bool()> compensate;
};

// Survives crashes: a line that was written is there after a restart.
class Journal {
public:
    virtual ~Journal() = default;
    virtual void write(const std::string& line) = 0;

    bool contains(const std::string& line) const {
        for (const auto& l : lines)
            if (l == line) return true;
        return false;
    }

    std::vector<std::string> lines;
};

inline bool run_saga(const std::vector<Step>& steps, Journal& journal) {
    // The journal is the only state. There is no variable "where was I" that
    // could disagree with it after a crash, so starting and recovering are the
    // same code. That matters: separate recovery code is hardly ever run, and
    // therefore hardly ever right.
    bool failed = false;
    std::size_t reached = 0;  // steps before this one are done
    for (; reached < steps.size() && !failed; ++reached) {
        const auto& step = steps[reached];
        if (journal.contains("done " + step.name)) continue;
        if (!journal.contains("failed " + step.name)) {
            // Write the intention first. Without it, a crash after the action
            // would leave a booking that nobody knows about.
            if (!journal.contains("start " + step.name)) journal.write("start " + step.name);
            if (step.action()) {
                journal.write("done " + step.name);
                continue;
            }
            journal.write("failed " + step.name);
        }
        failed = true;
        break;
    }
    if (!failed) return true;

    while (reached > 0) {
        const auto& step = steps[--reached];
        if (journal.contains("undone " + step.name)) continue;
        // Giving up is not an option here, there is no way back from the way
        // back. Production code waits longer and longer between the attempts
        // and finally alerts a human.
        int attempts = 5;
        while (!step.compensate())
            if (--attempts == 0) throw std::runtime_error("cannot undo " + step.name);
        journal.write("undone " + step.name);
    }
    return false;
}
