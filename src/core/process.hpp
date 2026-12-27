// Starting other programs: compilers, and what the learner wrote.
#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace cppling {

struct ProcessResult {
    int exit_code = -1;
    int signal = 0;          // the signal that ended it, or 0
    bool timed_out = false;
    bool not_found = false;  // the program doesn't exist
    std::string output;      // standard output and standard error, in order
    std::chrono::milliseconds took{0};
    bool ok() const { return exit_code == 0 && signal == 0 && !timed_out; }
};

struct ProcessOptions {
    std::filesystem::path cwd;
    std::string input;
    std::chrono::seconds timeout{120};
    std::vector<std::string> env;  // extra "NAME=value" entries
    std::size_t max_output = 256 * 1024;
    // Loads the program at the same address every time. The sanitizers of older
    // compilers need this on kernels that randomise addresses a lot.
    bool fixed_addresses = false;
};

// Setting this stops every running process; run_process then throws Cancelled.
// It is safe to set from a signal handler.
extern std::atomic<bool> cancel_requested;
struct Cancelled : std::runtime_error {
    Cancelled() : std::runtime_error("stopped") {}
};

ProcessResult run_process(const std::vector<std::string>& argv, const ProcessOptions& options = {});
bool have_program(const std::string& name);

}  // namespace cppling
