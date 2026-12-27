// signal_watcher: Signals without fear
//
// Ctrl+C sends SIGINT, `kill` and Kubernetes send SIGTERM. A good server then
// finishes its work and stops. But a signal handler interrupts your program
// ANYWHERE, maybe in the middle of `malloc`, while its lock is held. If the
// handler needs memory too, the program hangs. So a handler may only call a few
// functions, called "async-signal-safe". `write` is one. `printf`, `new` and
// mutexes are not.
//
// The classic way out is the SELF-PIPE trick: the handler only writes one byte
// into a pipe. The normal program reads the other end when it has time:
//
//     signal ─> handler ─ write(1 byte) ─> [pipe] ─> poll()/read() in main loop
//
// A server waits in `poll` for its sockets anyway, so it simply adds this
// descriptor to the list. The handler is a plain function and can't capture
// anything, so the descriptor to write to lives in a global variable.
//
// YOUR TASK: complete `SignalWatcher`.
//   - The constructor creates a pipe with both ends non-blocking and
//     close-on-exec, and uses `sigaction` to install one handler for each
//     signal. The number of the signal is the byte that is written.
//   - `next` returns the oldest signal that was not fetched yet, or nullopt.
//     It never waits.
//   - The handler must leave `errno` as it found it: the interrupted code may be
//     just about to look at it. If the pipe is full, it must not wait.
//   - The destructor restores the old handlers and closes the pipe.
// Only one watcher exists at a time, so you don't need to check for that.
//
// Check it:  ./cppling check signal_watcher
// Stuck?     ./cppling hint signal_watcher

#pragma once

#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

#include <cerrno>
#include <initializer_list>
#include <optional>
#include <system_error>
#include <utility>
#include <vector>

namespace detail {
// The pipe end the handler writes to, or -1. `volatile sig_atomic_t` is the type
// that a handler and the normal code of a thread can share.
inline volatile sig_atomic_t signal_pipe = -1;

extern "C" inline void on_signal(int number) {
    (void)number;  // TODO
}
}  // namespace detail

class SignalWatcher {
public:
    explicit SignalWatcher(std::initializer_list<int> signals) {
        (void)signals;  // TODO
    }

    ~SignalWatcher() {
        // TODO
    }

    SignalWatcher(const SignalWatcher&) = delete;
    SignalWatcher& operator=(const SignalWatcher&) = delete;

    // Becomes readable when a signal has arrived. For poll().
    int fd() const { return fds_[0]; }

    std::optional<int> next() {
        return std::nullopt;  // TODO
    }

private:
    int fds_[2] = {-1, -1};
    std::vector<std::pair<int, struct sigaction>> old_;  // signal, what was there before
};
