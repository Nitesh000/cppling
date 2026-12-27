// run_program: solution

#pragma once

#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

struct ExitStatus {
    int code = -1;   // the exit code, or -1 if the program was killed
    int signal = 0;  // the signal that killed it, or 0

    bool operator==(const ExitStatus&) const = default;
};

[[noreturn]] inline void throw_errno(int error, const std::string& what) {
    throw std::system_error(error, std::generic_category(), what);
}

inline ExitStatus run_program(const std::vector<std::string>& args) {
    if (args.empty()) throw std::invalid_argument("no program given");

    // exec wants a C array of char*, with a null pointer at the end.
    std::vector<char*> argv;
    for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);

    int fds[2];
    if (::pipe(fds) == -1) throw_errno(errno, "pipe");
    // Linux also has pipe2(fds, O_CLOEXEC), which closes the small gap in which
    // another thread could fork. macOS doesn't.
    ::fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    ::fcntl(fds[1], F_SETFD, FD_CLOEXEC);

    // argv was built BEFORE the fork. After a fork in a program with threads,
    // the child may only use async-signal-safe functions, and `new` is not one.
    const pid_t child = ::fork();
    if (child == -1) {
        const int error = errno;
        ::close(fds[0]);
        ::close(fds[1]);
        throw_errno(error, "fork");
    }

    if (child == 0) {
        ::execvp(argv[0], argv.data());
        const int error = errno;
        [[maybe_unused]] auto n = ::write(fds[1], &error, sizeof error);
        ::_exit(127);  // the code that shells use for "not found"
    }

    // The parent must close its own writing end first. Otherwise the pipe still
    // has a writer, and the read below would wait forever.
    ::close(fds[1]);
    int child_error = 0;
    ssize_t n;
    do n = ::read(fds[0], &child_error, sizeof child_error);
    while (n == -1 && errno == EINTR);
    ::close(fds[0]);

    // Wait in every case, also after a failed exec. Until somebody asks for its
    // status, a dead child stays in the process table as a "zombie".
    int status = 0;
    while (::waitpid(child, &status, 0) == -1)
        if (errno != EINTR) throw_errno(errno, "waitpid");

    if (n > 0) throw_errno(child_error, args[0]);
    if (WIFSIGNALED(status)) return {-1, WTERMSIG(status)};
    return {WEXITSTATUS(status), 0};
    // In real projects, look at posix_spawnp too: it does all of this in one
    // call, and it is faster for processes with a lot of memory.
}
