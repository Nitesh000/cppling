// signal_watcher: solution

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
    // write() may change errno, for example to EAGAIN when the pipe is full.
    const int saved = errno;
    const auto byte = static_cast<unsigned char>(number);
    // A full pipe means that nobody fetched thousands of signals. Losing one more
    // doesn't matter then, blocking here would hang the program for ever.
    [[maybe_unused]] auto n = ::write(signal_pipe, &byte, 1);
    errno = saved;
}
}  // namespace detail

class SignalWatcher {
public:
    explicit SignalWatcher(std::initializer_list<int> signals) {
        if (::pipe(fds_) == -1) throw std::system_error(errno, std::generic_category(), "pipe");
        for (int fd : fds_) {
            ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) | O_NONBLOCK);
            ::fcntl(fd, F_SETFD, FD_CLOEXEC);
        }
        // First the pipe, then the handlers. A signal can arrive at any moment,
        // also between two lines of this constructor.
        detail::signal_pipe = fds_[1];

        struct sigaction action {};
        action.sa_handler = detail::on_signal;
        ::sigemptyset(&action.sa_mask);
        // Ask the system to repeat interrupted reads and writes by itself, so the
        // rest of the program sees fewer EINTR errors. (poll is never repeated.)
        action.sa_flags = SA_RESTART;
        for (int number : signals) {
            struct sigaction old {};
            ::sigaction(number, &action, &old);
            old_.emplace_back(number, old);
        }
    }

    ~SignalWatcher() {
        // The reverse order: first make sure that nobody writes any more.
        for (const auto& [number, old] : old_) ::sigaction(number, &old, nullptr);
        detail::signal_pipe = -1;
        ::close(fds_[0]);
        ::close(fds_[1]);
    }

    SignalWatcher(const SignalWatcher&) = delete;
    SignalWatcher& operator=(const SignalWatcher&) = delete;

    // Becomes readable when a signal has arrived. For poll().
    int fd() const { return fds_[0]; }

    std::optional<int> next() {
        unsigned char byte = 0;
        ssize_t n;
        do n = ::read(fds_[0], &byte, 1);
        while (n == -1 && errno == EINTR);
        if (n == 1) return byte;
        return std::nullopt;  // EAGAIN: the pipe is empty
    }

private:
    int fds_[2] = {-1, -1};
    std::vector<std::pair<int, struct sigaction>> old_;  // signal, what was there before
};

// Alternatives: Linux has signalfd, macOS and BSD have kqueue, and libraries such
// as Asio (asio::signal_set) use this very trick inside. In programs with
// threads, another popular way is to block the signals everywhere and let one
// thread wait in sigwait().
