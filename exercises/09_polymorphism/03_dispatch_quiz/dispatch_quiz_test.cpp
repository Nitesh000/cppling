#include "dispatch_quiz.hpp"

#include <doctest/doctest.h>

#include <string>
#include <string_view>

namespace {
void ask(std::string_view answer, const std::string& real, const std::string& message) {
    const bool right = answer == real;
    CHECK_MESSAGE(right, message);
}
}  // namespace

TEST_CASE("question 1: virtual and not virtual") {
    ask(answer1, question1(), "question 1: wrong, one of the two functions is chosen by the type of the reference");
}
TEST_CASE("question 2: a virtual call inside a base function") {
    ask(answer2, question2(), "question 2: wrong, twice() isn't virtual, but what about the function that it calls?");
}
TEST_CASE("question 3: three generations") {
    ask(answer3, question3(), "question 3: wrong, the pointer says Cat, the object is a Kitten. And what does `Cat::voice()` do?");
}
TEST_CASE("question 4: default arguments") {
    ask(answer4, question4(),
        "question 4: wrong, the function is chosen while the program runs, but who fills in a missing argument, and when?");
}
TEST_CASE("question 5: half built objects") {
    ask(answer5, question5(),
        "question 5: wrong, while the constructor or destructor of Base runs, does the Derived part exist? Count four calls");
}
