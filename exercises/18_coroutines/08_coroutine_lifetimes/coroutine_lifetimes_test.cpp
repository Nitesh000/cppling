#include "coroutine_lifetimes.hpp"

#include <doctest/doctest.h>

#include <string>
#include <utility>
#include <vector>

namespace {
std::vector<std::string> all(Generator<std::string> g) {
    std::vector<std::string> out;
    for (const auto& s : g) out.push_back(s);
    return out;
}

using Texts = std::vector<std::string>;

std::string text() { return std::string("coroutines remember") + " everything except what is not theirs"; }
}  // namespace

TEST_CASE("the words of a text that lives long enough") {
    const std::string t = "to be or not";
    const Texts expected{"to", "be", "or", "not"};
    CHECK(all(words(t)) == expected);
    CHECK(all(words(std::string())).empty());
}

TEST_CASE("the words of a temporary text") {
    auto g = words(text());
    const Texts expected{"coroutines", "remember", "everything", "except", "what", "is", "not", "theirs"};
    CHECK(all(std::move(g)) == expected);
}

TEST_CASE("the words of a text that changes in the meantime") {
    std::string t = "one two";
    auto g = words(t);
    t = "something else";
    const Texts expected{"one", "two"};
    CHECK_MESSAGE(all(std::move(g)) == expected, "the generator should work with the text it was given");
}

TEST_CASE("numbered titles") {
    auto g = numbered("a prefix that doesn't fit into the small buffer of a string", 2);
    const Texts expected{"a prefix that doesn't fit into the small buffer of a string 1",
                         "a prefix that doesn't fit into the small buffer of a string 2"};
    CHECK(all(std::move(g)) == expected);
    CHECK(all(numbered("x", 0)).empty());
}

TEST_CASE("the longest text") {
    CHECK(longest(words(text())) == "coroutines");
    CHECK_MESSAGE(longest(words(std::string("aa bb c"))) == "aa", "the first one wins if the lengths are the same");
    CHECK(longest(words(std::string())) == "");
    const std::string first = "a text with more than sixteen characters 10";
    CHECK_MESSAGE(longest(numbered("a text with more than sixteen characters", 12)) == first, "10, 11 and 12 are equally long");
}
