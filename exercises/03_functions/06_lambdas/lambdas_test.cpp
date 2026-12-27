#include "lambdas.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

using Words = std::vector<std::string>;

static std::string show(const Words& words) {
    std::string text;
    for (const auto& w : words) text += "[" + w + "] ";
    return text;
}

TEST_CASE("count_longer_than counts the long words") {
    const Words words{"sun", "house", "a", "elephant"};
    CHECK(count_longer_than(words, 3) == 2);
    CHECK(count_longer_than(words, 0) == 4);
    CHECK(count_longer_than(words, 100) == 0);
}

TEST_CASE("a word of exactly the limit isn't longer") {
    CHECK(count_longer_than({"four", "words", "here"}, 4) == 1);
}

TEST_CASE("longest_first puts the longest word first") {
    CHECK(show(longest_first({"a", "ccc", "bb"})) == show({"ccc", "bb", "a"}));
}

TEST_CASE("words of the same length are sorted alphabetically") {
    CHECK(show(longest_first({"pear", "kiwi", "banana", "plum", "fig"})) == show({"banana", "kiwi", "pear", "plum", "fig"}));
}

TEST_CASE("the same word twice is no problem") {
    CHECK(show(longest_first({"b", "aa", "b", "aa"})) == show({"aa", "aa", "b", "b"}));
}

TEST_CASE("join puts a dash between the words") {
    CHECK(join({"a", "b", "c"}) == "a-b-c");
    CHECK(join({"left", "right"}) == "left-right");
}

TEST_CASE("join has no dash for a single word, and nothing for an empty list") {
    CHECK(join({"alone"}) == "alone");
    CHECK(join({}) == "");
}
