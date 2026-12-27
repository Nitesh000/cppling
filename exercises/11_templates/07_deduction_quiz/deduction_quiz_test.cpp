#include "deduction_quiz.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>

namespace {

template <typename Answer, typename Real>
void grade(const std::string& question, const std::string& think) {
    if constexpr (std::is_same_v<Answer, NotAnswered>)
        FAIL_CHECK("question " << question << ": not answered yet");
    else if constexpr (!std::is_same_v<Answer, Real>)
        FAIL_CHECK("question " << question << ": wrong. " << think);
}

template <typename T>
using Unpack = typename T::type;

}  // namespace

TEST_CASE("part 1: what is T?") {
    grade<answer1a, Unpack<decltype(by_value(fixed))>>("1a", "The function gets a copy. Does the copy have to be const?");
    grade<answer1b, Unpack<decltype(by_ref(fixed))>>("1b", "Would the function be allowed to change x?");
    grade<answer1c, Unpack<decltype(by_const_ref(fixed))>>("1c", "The const is in the parameter already.");
    grade<answer1d, Unpack<decltype(by_forwarding_ref(number))>>("1d", "`number` has a name.");
    grade<answer1e, Unpack<decltype(by_forwarding_ref(5))>>("1e", "5 is a temporary.");
    grade<answer1f, Unpack<decltype(by_value("hi"))>>("1f", "An array can't be passed by value. What arrives?");
    grade<answer1g, Unpack<decltype(by_const_ref("hi"))>>(
        "1g", "A reference can refer to a whole array. Don't forget the invisible character at the end of a literal.");
}

TEST_CASE("part 2: what is the type of the variable?") {
    grade<answer2a, decltype(v2a)>("2a", "Look at the type of the elements.");
    grade<answer2b, decltype(v2b)>("2b", "Round brackets: which constructor is this? A count and a value.");
    grade<answer2c, decltype(v2c)>("2c", "std::pair stores its values, so it treats them like by_value does.");
    grade<answer2d, decltype(v2d)>("2d", "An array has two template parameters. What does the suffix L mean?");
    grade<answer2e, decltype(v2e)>("2e", "One vector in braces: is it an element, or something to copy?");
}

TEST_CASE("part 3: a class with a deduction guide") {
    grade<answer3a, decltype(v3a)>("3a", "Does the guide fit an int?");
    grade<answer3b, decltype(v3b)>("3b", "Does the guide fit a string literal?");
}
