#include "noexcept_quiz.hpp"

#include <doctest/doctest.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <exception>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {

void grade(std::string_view question, std::string_view answer, std::string_view real, std::string_view think) {
    if (answer == "?")
        FAIL_CHECK("question " << question << ": not answered yet");
    else if (answer != real)
        FAIL_CHECK("question " << question << ": \"" << answer << "\" is wrong. " << think);
}

// Runs the code in a second process, so that a crash doesn't end the tests.
std::string_view survives(void (*code)()) {
    std::cout.flush();
    std::fflush(nullptr);
    pid_t child = fork();
    REQUIRE(child >= 0);
    if (child == 0) {
        std::set_terminate([] { _exit(3); });
        code();
        _exit(0);
    }
    int status = 0;
    REQUIRE(waitpid(child, &status, 0) == child);
    return WIFEXITED(status) && WEXITSTATUS(status) == 0 ? "yes" : "no";
}

}  // namespace

TEST_CASE("question 1: unwinding") {
    grade("1", answer1, question1(),
          "Which objects existed at the moment of the throw? In which order are local objects destroyed? "
          "Does the handler run before or after that?");
}

TEST_CASE("question 2: a constructor that throws") {
    grade("2", answer2, question2(),
          "An object exists only when its constructor has finished. Was `rocket` ever complete? Was its member?");
}

TEST_CASE("question 3: who made the promise?") {
    std::vector<int> numbers;
    Plain plain;
    grade("3a", answer3a, noexcept(numbers.push_back(1)) ? "yes" : "no", "What if there is no memory left?");
    grade("3b", answer3b, noexcept(numbers.size()) ? "yes" : "no", "What could go wrong when reading a size?");
    grade("3c", answer3c, noexcept(plain.~Plain()) ? "yes" : "no", "Destructors have a rule of their own.");
}

TEST_CASE("question 4: does the program survive?") {
    grade("4a", answer4a, survives(question4a), "Does the exception ever get as far as the handler?");
    grade("4b", answer4b, survives(question4b), "How many exceptions are travelling, and who promised what?");
    grade("4c", answer4c, survives(question4c), "The destructor runs because an exception is on its way already.");
}

TEST_CASE("question 5: copy or move?") {
    const char* think =
        "Imagine something throws when half of the elements have been brought over. "
        "Could the vector still go back to how it was?";
    grade("5a", answer5a, question5<true>(), think);
    grade("5b", answer5b, question5<false>(), think);
}
