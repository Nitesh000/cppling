// run_program: Starting another program
//
// How does a shell start `ls`? On Linux and macOS it takes three system calls:
//
//     fork()      makes a copy of this process. Both copies continue after the
//                 call: in the child it returns 0, in the parent the child's id.
//     execvp()    replaces the program in this process by another one. It only
//                 returns if that failed.
//     waitpid()   waits for a child and tells how it ended.
//
//     parent ──fork──┬─────────── waitpid ──> status
//                    └─ child ─ execvp("ls") ─ ... ─ exit
//
// The status packs two cases into one int: WIFEXITED(s) and WEXITSTATUS(s) for
// a normal end, WIFSIGNALED(s) and WTERMSIG(s) for a child killed by a signal.
//
// One question is harder: exec fails in the CHILD, how does the parent learn
// about it? With a pipe that has the flag "close on exec". The child writes
// errno into it if exec fails. If exec works, the system closes the pipe, and
// the parent reads "end of file", which means: all good.
//
// YOUR TASK: complete `run_program`. args[0] is the program, found through PATH.
//   - Return how the program ended. Leave no zombies and no open files behind.
//   - If the program can't be started, throw std::system_error with the errno of
//     the child, for example ENOENT.
//   - In the child, leave with `_exit`, never with `return`, `exit` or an
//     exception: it is a copy of YOUR program, and must not run its cleanup.
//   - Repeat waitpid and read if they fail with EINTR.
//
// Check it:  ./cppling check run_program
// Stuck?     ./cppling hint run_program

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

    // TODO: pipe, fork, exec, read, wait
    return {};
}
