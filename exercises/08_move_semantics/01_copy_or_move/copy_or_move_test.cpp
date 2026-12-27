#include "copy_or_move.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {
void ask(Count answer, void (*run)(), const std::string& message) {
    counted = {0, 0};
    run();
    const bool right = counted == answer;
    CHECK_MESSAGE(right, message);
}
}  // namespace

TEST_CASE("question 1: from a variable") {
    ask(answer1, from_a_variable, "question 1: wrong, `a` has a name and nobody gave permission to empty it");
}
TEST_CASE("question 2: with std::move") {
    ask(answer2, with_std_move, "question 2: wrong, which constructor accepts something labelled with std::move?");
}
TEST_CASE("question 3: only a reference") {
    ask(answer3, only_a_reference, "question 3: wrong, how many Probe objects are there in this function?");
}
TEST_CASE("question 4: from a const object") {
    ask(answer4, from_a_const, "question 4: wrong, can anybody take something out of an object that is const?");
}
TEST_CASE("question 5: from a function") {
    ask(answer5, from_a_function,
        "question 5: wrong, since C++17 a returned temporary is built directly in its final place");
}
TEST_CASE("question 6: into a function") {
    ask(answer6, into_a_function, "question 6: wrong, look at each of the three calls: how is the parameter p made?");
}
TEST_CASE("question 7: through a name") {
    ask(answer7, through_a_name,
        "question 7: wrong, inside the function p has a name. Is anything that has a name \"about to go away\"?");
}
