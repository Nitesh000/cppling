#include "run_program.hpp"

#include <doctest/doctest.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace {
// open() always returns the lowest free number, so a leak makes it go up.
int lowest_free_fd() {
    const int fd = ::open("/dev/null", O_RDONLY);
    ::close(fd);
    return fd;
}
}  // namespace

TEST_CASE("the exit code comes back") {
    CHECK(run_program({"true"}).code == 0);
    CHECK(run_program({"sh", "-c", "exit 7"}) == ExitStatus{7, 0});
}

TEST_CASE("arguments arrive one by one, spaces included") {
    CHECK(run_program({"sh", "-c", "[ \"$1\" = 'two words' ] && [ $# = 2 ]", "sh", "two words", ""}).code == 0);
}

TEST_CASE("a killed program reports its signal") {
    CHECK(run_program({"sh", "-c", "kill -9 $$"}) == ExitStatus{-1, SIGKILL});
}

TEST_CASE("exit code 127 is not the same as a missing program") {
    CHECK(run_program({"sh", "-c", "exit 127"}) == ExitStatus{127, 0});
}

TEST_CASE("a program that does not exist throws ENOENT") {
    try {
        run_program({"/no/such/program"});
        FAIL("run_program should throw std::system_error");
    } catch (const std::system_error& e) {
        CHECK_MESSAGE(e.code().value() == ENOENT, "got: ", std::string(e.what()));
    }
}

TEST_CASE("a file that is not a program throws EACCES") {
    try {
        run_program({"/dev/null"});
        FAIL("run_program should throw std::system_error");
    } catch (const std::system_error& e) {
        CHECK_MESSAGE(e.code().value() == EACCES, "got: ", std::string(e.what()));
    }
}

TEST_CASE("no zombies and no open files stay behind") {
    const int before = lowest_free_fd();
    for (int i = 0; i < 5; ++i) {
        CHECK(run_program({"true"}).code == 0);
        CHECK_THROWS_AS(run_program({"/no/such/program"}), std::system_error);
    }
    CHECK_MESSAGE(lowest_free_fd() == before, "some file descriptors were not closed");
    errno = 0;
    const pid_t left = ::waitpid(-1, nullptr, WNOHANG);
    CHECK_MESSAGE((left == -1 && errno == ECHILD), "there is still a child that nobody waited for");
}
