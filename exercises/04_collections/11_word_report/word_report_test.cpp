#include "word_report.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {

std::string show(const std::vector<std::string>& list) {
    std::string text;
    for (const std::string& w : list) text += w + " ";
    return text;
}

std::string show(const std::vector<WordCount>& counts) {
    std::string text;
    for (const WordCount& c : counts) text += c.word + "=" + std::to_string(c.count) + " ";
    return text;
}

}  // namespace

TEST_CASE("words are rows of letters in lower case") {
    CHECK(show(words("Tea, please! TEA?")) == "tea please tea ");
}

TEST_CASE("the last word counts even without anything after it") {
    CHECK(show(words("one two")) == "one two ");
    CHECK(show(words("one")) == "one ");
}

TEST_CASE("several separators in a row don't make empty words") {
    CHECK(show(words("  a -- b\n\n\tc  ")) == "a b c ");
}

TEST_CASE("digits and other signs separate words") {
    CHECK(show(words("r2d2 don't")) == "r d don t ");
}

TEST_CASE("a text without letters has no words") {
    CHECK(words("").empty());
    CHECK(words("1, 2, 3!").empty());
}

TEST_CASE("bytes outside a to z are no problem") {
    CHECK(show(words("caf\xC3\xA9 au lait")) == "caf au lait ");
}

TEST_CASE("the most frequent word comes first") {
    CHECK(show(top("tea coffee tea milk tea coffee", 10, {})) == "tea=3 coffee=2 milk=1 ");
}

TEST_CASE("words with the same count are in alphabetical order") {
    CHECK(show(top("pear fig apple fig pear kiwi", 10, {})) == "fig=2 pear=2 apple=1 kiwi=1 ");
}

TEST_CASE("top returns at most `limit` words") {
    CHECK(show(top("c b a a b c a", 2, {})) == "a=3 b=2 ");
    CHECK(show(top("a b", 0, {})) == "");
}

TEST_CASE("ignored words are left out, however they are written in the text") {
    CHECK(show(top("The cat and THE dog and the cat", 2, {"the", "and"})) == "cat=2 dog=1 ");
}

TEST_CASE("the report lines up the stars") {
    CHECK(report({{"coffee", 3}, {"tea", 2}}) == "coffee ***\ntea    **\n");
    CHECK(report({{"a", 1}, {"long", 1}}) == "a    *\nlong *\n");
}

TEST_CASE("an empty report has no lines") {
    CHECK(report({}) == "");
}

TEST_CASE("all parts work together") {
    CHECK(report(top("Row, row, row your boat, gently down the stream. Row your boat!", 3, {"the"})) == "row  ****\nboat **\nyour **\n");
}
