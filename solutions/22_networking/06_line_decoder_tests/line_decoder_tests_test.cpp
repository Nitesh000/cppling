// line_decoder_tests: solution
#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "line_decoder.hpp"

using Lines = std::vector<std::string>;

TEST_CASE("one complete line") {
    LineDecoder decoder(100);
    CHECK(decoder.feed("hello\n") == Lines{"hello"});
    CHECK(decoder.feed("") == Lines{});
}

TEST_CASE("several lines in one piece come out in order, empty ones too") {
    LineDecoder decoder(100);
    CHECK(decoder.feed("one\n\ntwo\n") == Lines{"one", "", "two"});
}

// One test for all cuts is worth more than ten examples: whatever the network does,
// the result has to be the same.
TEST_CASE("it doesn't matter where the network cuts the stream") {
    const std::string stream = "GET /\r\nHost: x\n\r\nend\n";
    const Lines expected{"GET /", "Host: x", "", "end"};
    for (std::size_t cut = 0; cut <= stream.size(); ++cut) {
        CAPTURE(cut);
        LineDecoder decoder(100);
        Lines got = decoder.feed(stream.substr(0, cut));
        for (auto& line : decoder.feed(stream.substr(cut))) got.push_back(line);
        CHECK(got == expected);
    }
}

TEST_CASE("the beginning of a line waits for its end") {
    LineDecoder decoder(100);
    CHECK(decoder.feed("one\ntw") == Lines{"one"});
    CHECK(decoder.feed("o") == Lines{});
    CHECK(decoder.feed("\n") == Lines{"two"});
}

TEST_CASE("a \\r is removed only at the end of a line, and only one") {
    LineDecoder decoder(100);
    CHECK(decoder.feed("a\rb\r\n") == Lines{"a\rb"});
    CHECK(decoder.feed("c\r\r\n") == Lines{"c\r"});
}

// Limits have two sides: check the last value that is allowed and the first that isn't.
TEST_CASE("a line may have exactly the maximal length") {
    LineDecoder decoder(5);
    CHECK(decoder.feed("12345\n") == Lines{"12345"});
    CHECK(decoder.feed("12345\r\n") == Lines{"12345"});
    CHECK(decoder.feed("12345\r") == Lines{});
    CHECK(decoder.feed("\n") == Lines{"12345"});
    CHECK_THROWS_AS(LineDecoder(5).feed("123456\n"), std::length_error);
}

TEST_CASE("an endless line is refused before its end arrives") {
    LineDecoder decoder(5);
    CHECK_THROWS_AS(decoder.feed("1234567"), std::length_error);
}
