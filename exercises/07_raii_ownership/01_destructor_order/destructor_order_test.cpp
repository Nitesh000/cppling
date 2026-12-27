#include "destructor_order.hpp"

#include <doctest/doctest.h>

#include <string>
#include <string_view>

namespace {
void ask(std::string_view answer, void (*run)(), const std::string& message) {
    trace.clear();
    run();
    const bool right = trace == answer;
    CHECK_MESSAGE(right, message);
}
}  // namespace

TEST_CASE("question 1: three local variables") {
    ask(answer1, three_locals, "question 1: wrong, think about a stack of plates: which one can you take away first?");
}
TEST_CASE("question 2: a block inside a function") {
    ask(answer2, inner_scope, "question 2: wrong, look for the closing brace that ends the life of each variable");
}
TEST_CASE("question 3: members of a class") {
    ask(answer3, members,
        "question 3: wrong, the destructor's own body may still use the members, so what must come last? And in which order "
        "do the members go?");
}
TEST_CASE("question 4: an object without a name") {
    ask(answer4, no_name, "question 4: wrong, how long does a temporary live if nobody gives it a name?");
}
TEST_CASE("question 5: an exception flies through") {
    ask(answer5, exception,
        "question 5: wrong, follow the exception outwards: which objects exist already, and are they gone before or after the "
        "catch block runs?");
}
TEST_CASE("question 6: unique_ptr") {
    ask(answer6, owners, "question 6: wrong, one object goes early. What about the owners that remain at the closing brace?");
}
