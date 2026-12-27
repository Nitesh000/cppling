#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

struct SyntaxError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// `sort -r < in.txt >> out.txt`
struct Command {
    std::vector<std::string> args;
    std::string input;    // file for standard input, or empty
    std::string output;   // file for standard output, or empty
    bool append = false;  // >> instead of >
};

// One or more commands, connected with |
using Pipeline = std::vector<Command>;

// When does a pipeline run? Depends on the exit code of the one before it.
enum class When { always, on_success, on_failure };  // ;  &&  ||

struct Step {
    When when = When::always;
    Pipeline pipeline;
};

// Part 1: text -> steps. Throws SyntaxError.
std::vector<Step> parse(std::string_view line);

class Shell {
public:
    // Parts 2 to 4. Runs one line and returns the exit code of the last pipeline
    // that ran. A syntax error prints a message to stderr and gives 2.
    int run(std::string_view line);

    bool exited() const { return exited_; }  // `exit` was called

private:
    int run_pipeline(const Pipeline& pipeline);

    int last_ = 0;
    bool exited_ = false;
};
