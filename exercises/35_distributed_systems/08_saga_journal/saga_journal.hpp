// saga_journal: Undoing a trip that was half booked
//
// Booking a trip means three calls to three companies: hotel, flight, car. In
// one database you would use a transaction. Across companies there is none. If
// there's no car, the hotel and the flight are already booked.
//
// A SAGA gives every step an opposite, its COMPENSATION. If a step fails, the
// steps that are done are undone, the last one first:
//
//     book hotel -> book flight -> rent car FAILS
//     cancel hotel <- cancel flight <-
//
// And if the program that does all this crashes in the middle? It keeps a
// JOURNAL on disk. After a restart it reads the journal and goes on. It can
// crash between doing something and writing it down, so a step may run twice.
// That's unavoidable, so all steps must be IDEMPOTENT: doing them twice has
// the same effect as doing them once. Temporal and AWS Step Functions are
// built around this idea.
//
// YOUR TASK: write run_saga. It is called at the start, and called again with
// the same journal after every crash, until it returns.
//
//   * Write "start NAME" BEFORE an action and "done NAME" after it succeeds.
//     If an action returns false, write "failed NAME".
//   * After a failure, compensate the steps that are done, the last one first,
//     and write "undone NAME" after each. The failed step had no effect.
//   * A step with "start" but nothing after it: the program crashed, and
//     nobody knows whether the action happened. Run the action again.
//   * Never run an action again that is "done", nor a compensation that is
//     "undone". Never go forward again once something has failed.
//   * A compensation that returns false is tried again, up to 5 times in one
//     run. If it still fails, throw std::runtime_error: a human must look.
//   * Return true if all steps are done, false if all was undone.
//
// Any call, also journal.write, may throw a Crash. Don't catch it.
//
// Check it:  ./cppling check saga_journal
// Stuck?     ./cppling hint saga_journal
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
    // TODO
    return false;
}
