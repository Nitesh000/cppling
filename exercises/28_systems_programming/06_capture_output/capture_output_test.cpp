#include "capture_output.hpp"

#include <doctest/doctest.h>
#include <fcntl.h>
#include <unistd.h>

#include <string>

namespace {
int lowest_free_fd() {
    const int fd = ::open("/dev/null", O_RDONLY);
    ::close(fd);
    return fd;
}
}  // namespace

TEST_CASE("short output comes back") {
    const auto r = capture_output({"echo", "hello", "pipes"});
    CHECK(r.output == "hello pipes\n");
    CHECK(r.exit_code == 0);
}

TEST_CASE("no output is fine too") {
    CHECK(capture_output({"true"}).output.empty());
}

TEST_CASE("the exit code is the one the program gave") {
    const auto r = capture_output({"sh", "-c", "echo oops; exit 3"});
    CHECK(r.output == "oops\n");
    CHECK(r.exit_code == 3);
}

TEST_CASE("long output is complete, and the program can finish") {
    const auto r = capture_output({"sh", "-c", "head -c 300000 /dev/zero | tr '\\0' 'x'; exit 5"});
    CHECK_MESSAGE(r.output.size() == 300'000, "the program printed 300000 bytes, more than a pipe can hold");
    CHECK_MESSAGE(r.exit_code == 5, "the program should end by itself, not be killed by the alarm. Who waits for whom?");
}

TEST_CASE("output in several steps is collected") {
    CHECK(capture_output({"sh", "-c", "echo one; sleep 0.1; echo two"}).output == "one\ntwo\n");
}

TEST_CASE("binary data survives") {
    const auto r = capture_output({"printf", "a\\000b\\000c"});
    CHECK_MESSAGE(r.output == std::string("a\0b\0c", 5), "zero bytes are data like any other");
}

TEST_CASE("no file descriptor stays open") {
    const int before = lowest_free_fd();
    for (int i = 0; i < 5; ++i) capture_output({"true"});
    CHECK_MESSAGE(lowest_free_fd() == before, "every call leaves a file descriptor open");
}
