#include "secret_redaction.hpp"

#include <doctest/doctest.h>

#include <format>
#include <sstream>
#include <string>
#include <type_traits>

TEST_CASE("a Secret never shows itself") {
    for (const char* value : {"", "x", "a very long secret"}) {
        CAPTURE(value);
        const Secret s{std::string(value)};
        std::ostringstream out;
        out << s;
        CHECK_MESSAGE(out.str() == "***", "the length is a hint as well");
        CHECK(std::format("{}", s) == "***");
        CHECK(s.reveal() == value);
    }
}

TEST_CASE("a Secret doesn't turn into a string, and a string not into a Secret") {
    CHECK_MESSAGE((!std::is_convertible_v<Secret, std::string>), "std::string text = key; must not compile");
    CHECK_MESSAGE((!std::is_convertible_v<std::string, Secret>), "make the constructor explicit, so that creating a Secret is a decision");
}

TEST_CASE("comparing takes the same time wherever the difference is") {
    const Secret right(std::string("abcdefgh"));
    auto steps = [&](std::string guess) {
        Secret::comparisons = 0;
        CHECK((right == Secret(guess)) == (guess == "abcdefgh"));
        return Secret::comparisons;
    };
    CHECK(steps("abcdefgh") == 8);
    CHECK_MESSAGE(steps("xbcdefgh") == 8, "a wrong first byte must not be quicker");
    CHECK(steps("abcdefgx") == 8);
    CHECK(steps("abc") == 8);
    CHECK_MESSAGE(steps("abcdefghijkl") == 12, "the longer length counts");
    CHECK(steps("") == 8);
    CHECK_FALSE(Secret(std::string("a")) == Secret(std::string("a\0", 2)));
}

TEST_CASE("names with = are found") {
    CHECK(redact("password=hunter2 user=ada") == "password=*** user=ada");
    CHECK(redact("a passwd=1 secret=2 token=3 api_key=4 z") == "a passwd=*** secret=*** token=*** api_key=*** z");
    CHECK(redact("password=1, password=2; password=3") == "password=***, password=***; password=***");
    CHECK(redact("/login?token=abc&lang=de") == "/login?token=***&lang=de");
}

TEST_CASE("upper case and longer names") {
    CHECK(redact("DB_PASSWORD=hunter2") == "DB_PASSWORD=***");
    CHECK(redact("Access_Token = x9") == "Access_Token = ***");
}

TEST_CASE("JSON and YAML") {
    CHECK(redact(R"({"password":"hun ter2","user":"ada"})") == R"({"password":"***","user":"ada"})");
    CHECK(redact(R"({"token": 12345})") == R"({"token": ***})");
    CHECK(redact("api_key: 'a b'") == "api_key: '***'");
}

TEST_CASE("HTTP headers") {
    CHECK(redact("Authorization: Bearer eyJhbGciOi.x-y_z") == "Authorization: Bearer ***");
    CHECK(redact("authorization: basic YWRhOng=, next") == "authorization: basic ***, next");
}

TEST_CASE("passwords in URLs") {
    CHECK(redact("connect to postgres://ada:hunter2@db/shop now") == "connect to postgres://ada:***@db/shop now");
    CHECK(redact("https://example.com:8080/a@b") == "https://example.com:8080/a@b");
}

TEST_CASE("harmless text stays as it is") {
    for (std::string s : {"the password was changed", "tokens=5 were used", "user=ada", "secretary: Bob", "a bearer of news", ""}) CHECK(redact(s) == s);
}
