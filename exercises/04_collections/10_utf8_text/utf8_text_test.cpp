#include "utf8_text.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace {

std::string show(const std::vector<std::string>& pieces) {
    std::string text;
    for (const std::string& p : pieces) text += "[" + p + "]";
    return text;
}

}  // namespace

TEST_CASE("simple letters need one byte each") {
    CHECK(count_characters("hello") == 5);
    CHECK(count_characters("") == 0);
}

TEST_CASE("longer characters count once") {
    CHECK(count_characters("né") == 2);
    CHECK(count_characters("5 €") == 3);
    CHECK(count_characters("🐱") == 1);
    CHECK(count_characters("日本語") == 3);
}

TEST_CASE("characters splits text into whole characters") {
    CHECK(show(characters("abc")) == "[a][b][c]");
    CHECK(show(characters("né€!")) == "[n][é][€][!]");
    CHECK(show(characters("🐱🐶")) == "[🐱][🐶]");
    CHECK(show(characters("")) == "");
}

TEST_CASE("shorten leaves text alone that fits") {
    CHECK(shorten("hello", 5) == "hello");
    CHECK(shorten("hello", 100) == "hello");
    CHECK(shorten("né", 3) == "né");
    CHECK(shorten("", 0) == "");
}

TEST_CASE("shorten cuts simple text at the limit") {
    CHECK(shorten("hello", 2) == "he");
    CHECK(shorten("hello", 0) == "");
}

TEST_CASE("shorten never cuts a character in two") {
    const std::string_view text = "a€🐱b";  // 1 + 3 + 4 + 1 bytes
    const std::vector<std::string> expected{"", "a", "a", "a", "a€", "a€", "a€", "a€", "a€🐱", "a€🐱b"};
    for (std::size_t limit = 0; limit < expected.size(); ++limit) {
        CAPTURE(limit);
        CHECK(shorten(text, limit) == expected[limit]);
    }
}

TEST_CASE("shorten gives nothing when not even the first character fits") {
    CHECK(shorten("🐱", 3) == "");
}
