// Reading what compilers, sanitizers and test programs print. All paths are
// expected to be relative to the course already, so "ours" is a folder like
// "exercises/01_basics/01_hello".
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace cppling {

// One problem, ready to show. `file` is relative to the course root when it
// points at something the learner can open.
struct Problem {
    std::string file;
    int line = 0, column = 0;
    std::string message;  // what the compiler, sanitizer or test says
    bool warning = false;
    std::string label;               // "It was freed here", or the name of the test
    std::vector<std::string> notes;  // extra lines from the compiler
};

struct Diagnostics {
    std::vector<Problem> errors, warnings;
};
Diagnostics parse_diagnostics(std::string_view output, std::string_view ours);

bool is_sanitizer_report(std::string_view output);
// The first problem says what happened and where. The others lead to it: where
// the memory was allocated and freed, what the other thread did.
std::vector<Problem> parse_sanitizer(std::string_view output, std::string_view ours);

struct TestReport {
    std::vector<Problem> failures;  // label is the test, message the comparison
    int failed = 0, total = 0;      // tests, 0 when unknown
    std::string printed;            // what the learner's own code printed
};
TestReport parse_tests(std::string_view output);

// The exception that ended the program: "std::out_of_range: what() text".
std::string uncaught_exception(std::string_view output);

// Shorter names for well-known types: std::string instead of
// std::__cxx11::basic_string<char>, no default allocators.
std::string simplify(std::string message);

}  // namespace cppling
