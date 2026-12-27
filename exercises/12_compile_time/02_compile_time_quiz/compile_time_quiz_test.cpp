#include "compile_time_quiz.hpp"

#include <doctest/doctest.h>

#include <limits>
#include <string_view>
#include <type_traits>

namespace {

void grade(std::string_view question, std::string_view answer, std::string_view real, std::string_view think) {
    if (answer == "?")
        FAIL_CHECK("question " << question << ": not answered yet");
    else if (answer != real)
        FAIL_CHECK("question " << question << ": \"" << answer << "\" is wrong. " << think);
}

template <auto F>
constexpr bool at_compile_time = requires { typename std::bool_constant<(F(), true)>; };

constexpr std::string_view yes_no(bool b) { return b ? "yes" : "no"; }

}  // namespace

TEST_CASE("part 1: who runs it?") {
    grade("1a", answer1a, question1a(), "What does constexpr demand of a variable?");
    grade("1b", answer1b, question1b(), "Does anything here need a constant? An optimiser doesn't count.");
    grade("1c", answer1c, question1c(), "Const integers are special: they may be used as constants later.");
    grade("1d", answer1d, question1d(), "When does a static variable get its first value, if that is possible?");
    grade("1e", answer1e, question1e(0), "Can the compiler know the complete value?");
}

TEST_CASE("part 2: is the compiler able to calculate it?") {
    constexpr int max = std::numeric_limits<int>::max();
    grade("2a", answer2a, yes_no(at_compile_time<[] { return divide(6, 2); }>), "Is the throw ever reached?");
    grade("2b", answer2b, yes_no(at_compile_time<[] { return divide(6, 0); }>), "Is the throw ever reached?");
    grade("2c", answer2c, yes_no(at_compile_time<[] { return next(max); }>), "What is the name for this in C++, and what does the compiler do then?");
    grade("2d", answer2d, yes_no(at_compile_time<[] { return sum_to(10); }>), "When does the vector give its memory back?");
    grade("2e", answer2e, yes_no(at_compile_time<[] { return forgetful(); }>), "What happens to the memory?");
}

TEST_CASE("part 3: constinit") {
    grade("3a", answer3a, yes_no(std::is_const_v<decltype(lives)>), "constinit says something about the first value only.");
    grade("3b", answer3b, yes_no(at_compile_time<[] { return lives; }>), "Could the value be a different one by now?");
}
