// capture_output: solution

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
    if (child == -1) {
        const int error = errno;
        ::close(fds[0]);
        ::close(fds[1]);
        throw std::system_error(error, std::generic_category(), "fork");
    }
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
    // Read FIRST, wait afterwards. The other way round, a child with more output
    // than the pipe can hold waits for us to read, while we wait for it to end:
    // a deadlock between two processes.
    //
    // The loop ends at 0, "end of file". That happens when the last writing end
    // is closed, which is why the parent closes its own copy above.
    char buffer[4096];
    while (true) {
        const ssize_t n = ::read(fds[0], buffer, sizeof buffer);
        if (n == 0) break;
        if (n == -1) {
            if (errno == EINTR) continue;
            break;
        }
        // Append exactly n bytes. `+= buffer` would stop at the first zero byte.
        result.output.append(buffer, static_cast<std::size_t>(n));
    }
    ::close(fds[0]);

    int status = 0;
    while (::waitpid(child, &status, 0) == -1 && errno == EINTR) {
    }
    // The status is a packed number, not the exit code: `exit 3` arrives as 768.
    if (WIFEXITED(status)) result.exit_code = WEXITSTATUS(status);
    return result;
}
