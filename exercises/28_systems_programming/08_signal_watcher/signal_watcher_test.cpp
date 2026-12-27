#include "signal_watcher.hpp"

#include <doctest/doctest.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>

#include <cerrno>
#include <optional>

namespace {
volatile sig_atomic_t old_handler_runs = 0;
void old_handler(int) { old_handler_runs = old_handler_runs + 1; }

// Installs harmless handlers, so that an unfinished watcher doesn't end the tests.
struct SafetyNet {
    SafetyNet() {
        old_handler_runs = 0;
        ::signal(SIGTERM, old_handler);
        ::signal(SIGUSR1, old_handler);
        ::signal(SIGUSR2, old_handler);
    }
    ~SafetyNet() {
        ::signal(SIGTERM, SIG_DFL);
        ::signal(SIGUSR1, SIG_DFL);
        ::signal(SIGUSR2, SIG_DFL);
    }
};

int lowest_free_fd() {
    const int fd = ::open("/dev/null", O_RDONLY);
    ::close(fd);
    return fd;
}
}  // namespace

TEST_CASE("without a signal, next returns nothing at once") {
    SafetyNet net;
    SignalWatcher watcher{SIGTERM};
    CHECK_FALSE(watcher.next().has_value());
}

TEST_CASE("signals arrive in order, each one once") {
    SafetyNet net;
    SignalWatcher watcher{SIGTERM, SIGUSR1};
    ::raise(SIGUSR1);
    ::raise(SIGTERM);
    ::raise(SIGUSR1);
    CHECK(watcher.next() == std::optional<int>(SIGUSR1));
    CHECK(watcher.next() == std::optional<int>(SIGTERM));
    CHECK(watcher.next() == std::optional<int>(SIGUSR1));
    CHECK_FALSE(watcher.next().has_value());
}

TEST_CASE("poll wakes up when a signal has arrived") {
    SafetyNet net;
    SignalWatcher watcher{SIGTERM};
    REQUIRE_MESSAGE(watcher.fd() >= 0, "fd() should return the reading end of the pipe");
    pollfd p{watcher.fd(), POLLIN, 0};
    CHECK_MESSAGE(::poll(&p, 1, 0) == 0, "nothing has happened yet");
    ::raise(SIGTERM);
    CHECK_MESSAGE(::poll(&p, 1, 1000) == 1, "the descriptor should be readable now");
}

TEST_CASE("only the signals in the list are caught") {
    SafetyNet net;
    SignalWatcher watcher{SIGTERM};
    ::raise(SIGUSR2);
    CHECK_FALSE(watcher.next().has_value());
    CHECK(old_handler_runs == 1);
}

TEST_CASE("the pipe doesn't block and isn't inherited by other programs") {
    SafetyNet net;
    SignalWatcher watcher{SIGTERM};
    REQUIRE(watcher.fd() >= 0);
    for (int fd : {watcher.fd(), static_cast<int>(detail::signal_pipe)}) {
        CHECK_MESSAGE((::fcntl(fd, F_GETFL) & O_NONBLOCK) != 0, "O_NONBLOCK is missing on descriptor ", fd);
        CHECK_MESSAGE((::fcntl(fd, F_GETFD) & FD_CLOEXEC) != 0, "FD_CLOEXEC is missing on descriptor ", fd);
    }
}

TEST_CASE("a full pipe neither hangs the program nor changes errno") {
    SafetyNet net;
    SignalWatcher watcher{SIGUSR1};
    // Without this check, a blocking pipe would hang the test for ever.
    REQUIRE((::fcntl(static_cast<int>(detail::signal_pipe), F_GETFL) & O_NONBLOCK) != 0);
    REQUIRE(detail::signal_pipe >= 0);
    const char junk[1024] = {};
    while (::write(static_cast<int>(detail::signal_pipe), junk, sizeof junk) > 0) {
    }
    while (::write(static_cast<int>(detail::signal_pipe), junk, 1) > 0) {
    }
    errno = ENOENT;
    ::raise(SIGUSR1);
    const int after = errno;
    CHECK_MESSAGE(after == ENOENT, "the handler changed errno behind the back of the interrupted code");
}

TEST_CASE("the old handlers come back and nothing stays open") {
    SafetyNet net;
    const int before = lowest_free_fd();
    {
        SignalWatcher watcher{SIGUSR1};
        ::raise(SIGUSR1);
        CHECK_MESSAGE(old_handler_runs == 0, "while the watcher lives, its handler should run, not the old one");
    }
    ::raise(SIGUSR1);
    CHECK_MESSAGE(old_handler_runs == 1, "after the watcher is gone, the old handler should run again");
    CHECK_MESSAGE(lowest_free_fd() == before, "both ends of the pipe must be closed");
}
