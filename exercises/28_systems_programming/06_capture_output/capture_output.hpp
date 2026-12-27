// capture_output: Bug hunt: the log that stops at 64 KiB
//
// A PIPE is a small buffer inside the operating system, with two ends:
//
//     child: write(fds[1]) ──> [ about 64 KiB ] ──> read(fds[0]) :parent
//
//   - `read` waits until there is SOMETHING, then returns what is there. That
//     can be less than you asked for. 0 means that nobody can write any more.
//   - `write` waits while the buffer is full.
//
// With `dup2(fds[1], 1)` the child makes its standard output go into the pipe
// before it starts the program.
//
// `capture_output` runs a program and returns what it printed. In production it
// works for `date`, but long logs come back cut off after a long pause, binary
// data is damaged, and after a day the server says "Too many open files".
//
// YOUR TASK: find and fix the bugs in `capture_output`. Keep the `alarm` line,
// it is a safety net: the system kills a child that runs for more than 2
// seconds. No correct run ever needs it.
//
// Check it:  ./cppling check capture_output
// Stuck?     ./cppling hint capture_output

#pragma once

#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <string>
#include <system_error>
#include <vector>

struct Captured {
    std::string output;
    int exit_code = -1;  // -1 if the program was killed
};

inline Captured capture_output(const std::vector<std::string>& args) {
    std::vector<char*> argv;
    for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);

    int fds[2];
    if (::pipe(fds) == -1) throw std::system_error(errno, std::generic_category(), "pipe");

    const pid_t child = ::fork();
    if (child == -1) throw std::system_error(errno, std::generic_category(), "fork");
    if (child == 0) {
        ::alarm(2);
        ::dup2(fds[1], STDOUT_FILENO);
        ::close(fds[0]);
        ::close(fds[1]);
        ::execvp(argv[0], argv.data());
        ::_exit(127);
    }
    ::close(fds[1]);

    Captured result;
    int status = 0;
    ::waitpid(child, &status, 0);
    result.exit_code = status;

    char buffer[4096];
    ssize_t n;
    while ((n = ::read(fds[0], buffer, sizeof buffer - 1)) > 0) {
        buffer[n] = '\0';
        result.output += buffer;
    }
    return result;
}
