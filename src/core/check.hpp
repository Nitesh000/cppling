// Checking an exercise: build it, run it, and say what happened.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "core/course.hpp"

namespace cppling {

// One problem, ready to show. `file` is relative to the course root when it
// points at something the learner can open.
struct Problem {
    std::string file;
    int line = 0, column = 0;
    std::string message;  // what the compiler, sanitizer or test says
    bool warning = false;
};

enum class Stage {
    passed,
    build,      // doesn't compile or link
    output,     // run mode: printed something else
    tests,      // a test failed
    sanitizer,  // AddressSanitizer, UBSan or ThreadSanitizer found something
    crash,      // ended by a signal, or by an exception nobody caught
    timeout,
    survived,   // mutate mode: a planted bug got past the learner's tests
    setup,      // a tool is missing
};

struct CheckResult {
    Stage stage = Stage::setup;
    std::vector<Problem> problems;  // for build, sanitizer and tests
    std::string summary;            // one line for people
    std::string detail;             // test report, output or sanitizer report
    std::string expected, actual;   // for Stage::output
    std::string raw;                // everything the tools printed
    std::vector<std::string> warnings;
    bool passed() const { return stage == Stage::passed; }
};

struct Toolchain {
    std::string cxx, cc;
    std::string version;   // first line of --version
    bool clang = false;    // clang or Apple clang
    bool libcxx = false;   // uses LLVM's standard library
};
// Uses $CPPLING_CXX, then the compiler ./cppling was built with, then PATH.
const Toolchain& toolchain();

// Checks the learner's version.
CheckResult check(const Course& c, const Exercise& e);
// Checks our solution: the exercise folder with solutions/... laid over it.
CheckResult check_solution(const Course& c, const Exercise& e);

// The compiler flags for one exercise, e.g. for showing the command.
std::vector<std::string> compile_flags(const Course& c, const Exercise& e);

}  // namespace cppling
