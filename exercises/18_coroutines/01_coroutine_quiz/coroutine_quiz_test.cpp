#include "coroutine_quiz.hpp"

#include <doctest/doctest.h>

#include <coroutine>
#include <string>

#include "walk.hpp"

namespace {

Walk stroll(std::string& log) {
    log += 'a';
    co_await std::suspend_always{};
    log += 'b';
    co_await std::suspend_never{};
    log += 'c';
    co_await std::suspend_always{};
    log += 'd';
}

Walk polite(std::string& log) {
    Goodbye g{log};
    log += 'a';
    co_await std::suspend_always{};
    log += 'b';
}

Walk curious(std::string& log) {
    co_await Noisy{log, true};
    co_await Noisy{log, false};
}

}  // namespace

// The comparison happens outside of CHECK, so that a failure doesn't print the answer.

TEST_CASE("question 1: stop and go") {
    std::string log;
    Walk w = stroll(log);
    log += '1';
    w.resume();
    log += '2';
    w.resume();
    log += '3';
    const bool right = question_1 == log;
    CHECK_MESSAGE(right, "question 1: wrong. How much of the body runs when stroll() is called? See initial_suspend");
}

TEST_CASE("question 2: how many resumes") {
    std::string log;
    int count = 0;
    Walk w = stroll(log);
    while (!w.done()) {
        w.resume();
        ++count;
    }
    const bool right = question_2 == count;
    CHECK_MESSAGE(right, "question 2: wrong. Count the places where the coroutine really stops, also before the body");
}

TEST_CASE("question 3: destroyed in the middle") {
    std::string log;
    {
        Walk w = polite(log);
        w.resume();
    }
    const bool right = question_3 == log;
    CHECK_MESSAGE(right, "question 3: wrong. What happens to the local variables when a stopped coroutine is destroyed?");
}

TEST_CASE("question 4: never started") {
    std::string log;
    {
        Walk w = polite(log);
        log += '1';
    }
    const bool right = question_4 == log;
    CHECK_MESSAGE(right, "question 4: wrong. Has the Goodbye object been created?");
}

TEST_CASE("question 5: the three questions") {
    std::string log;
    Walk w = curious(log);
    w.resume();
    log += '|';
    w.resume();
    const bool right = question_5 == log;
    CHECK_MESSAGE(right, "question 5: wrong. Which questions are asked if the answer is ready, and which one waits for the resume?");
}
