#include "process_quiz.hpp"

#include <doctest/doctest.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace {
// Runs `work` in a child process and returns the raw status.
template <class F>
int in_child(F work) {
    const pid_t child = ::fork();
    if (child == 0) {
        work();
        ::_exit(0);
    }
    int status = 0;
    ::waitpid(child, &status, 0);
    return status;
}

struct TempFile {
    std::string path;
    TempFile() {
        std::string name = (std::filesystem::temp_directory_path() / "cppling_quiz_XXXXXX").string();
        const int fd = ::mkstemp(name.data());
        REQUIRE(fd != -1);
        ::close(fd);
        path = name;
    }
    ~TempFile() { std::filesystem::remove(path); }
};

Answer answer(bool b) { return b ? Answer::yes : Answer::no; }

volatile sig_atomic_t runs = 0;
void count_signal(int) { runs = runs + 1; }
void do_nothing(int) {}
}  // namespace

TEST_CASE("question 1") {
    volatile int x = 1;
    in_child([&] { x = 5; });
    CHECK_MESSAGE(q1_x_in_parent == x, "question 1: wrong, think about what fork does with the memory");
}

TEST_CASE("question 2") {
    TempFile file;
    const int fd = ::open(file.path.c_str(), O_RDWR);
    REQUIRE(::write(fd, "abc", 3) == 3);
    in_child([&] {
        if (::write(fd, "de", 2) != 2) ::_exit(1);
    });
    const auto position = ::lseek(fd, 0, SEEK_CUR);
    ::close(fd);
    CHECK_MESSAGE(q2_position == position, "question 2: wrong, who does the position belong to?");
}

TEST_CASE("question 3") {
    const int status = in_child([] { ::_exit(259); });
    CHECK_MESSAGE(q3_exit_status == WEXITSTATUS(status), "question 3: wrong, how many bits does an exit code have?");
}

TEST_CASE("question 4") {
    TempFile file;
    std::FILE* f = std::fopen(file.path.c_str(), "w");
    REQUIRE(f != nullptr);
    std::fputs("hi", f);
    in_child([&] { std::fclose(f); });
    std::fclose(f);
    CHECK_MESSAGE(q4_bytes_in_file == static_cast<int>(std::filesystem::file_size(file.path)),
                  "question 4: wrong, where is the text at the moment of the fork?");
}

TEST_CASE("question 5") {
    struct sigaction action {}, old {};
    action.sa_handler = count_signal;
    ::sigaction(SIGUSR1, &action, &old);
    sigset_t set, old_set;
    ::sigemptyset(&set);
    ::sigaddset(&set, SIGUSR1);
    ::sigprocmask(SIG_BLOCK, &set, &old_set);
    runs = 0;
    for (int i = 0; i < 3; ++i) ::kill(::getpid(), SIGUSR1);
    ::sigprocmask(SIG_SETMASK, &old_set, nullptr);
    ::sigaction(SIGUSR1, &old, nullptr);
    CHECK_MESSAGE(q5_handler_runs == runs, "question 5: wrong, how does the system remember a signal that must wait?");
}

TEST_CASE("questions 6 and 7") {
    // The new program is a shell that sends SIGTERM to itself.
    const auto run = [](void (*handler)(int)) {
        return in_child([=] {
            ::signal(SIGTERM, handler);
            ::execlp("sh", "sh", "-c", "kill -TERM $$; exit 0", static_cast<char*>(nullptr));
        });
    };
    CHECK_MESSAGE(q6_survives_with_handler == answer(WIFEXITED(run(do_nothing))),
                  "question 6: wrong, where is the code of the handler after execvp?");
    CHECK_MESSAGE(q7_survives_with_ignore == answer(WIFEXITED(run(SIG_IGN))),
                  "question 7: wrong, what does a process need to ignore something?");
}

TEST_CASE("question 8") {
    const int status = in_child([] {
        ::signal(SIGPIPE, SIG_DFL);
        int fds[2];
        if (::pipe(fds) != 0) ::_exit(1);
        ::close(fds[0]);
        [[maybe_unused]] auto n = ::write(fds[1], "x", 1);
    });
    CHECK_MESSAGE(q8_survives_broken_pipe == answer(WIFEXITED(status)),
                  "question 8: wrong, think of `yes | head -1`. How does `yes` learn that it can stop?");
}
