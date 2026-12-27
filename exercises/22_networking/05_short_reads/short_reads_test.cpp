#include "short_reads.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>

namespace {
// A pretended connection that is as unfriendly as we like.
struct Fake : Stream {
    std::string incoming;
    std::string sent;
    std::size_t at = 0;
    std::size_t chunk = 1'000'000'000;  // at most this many bytes per call
    int interrupt_every = 0;            // every n-th call fails with EINTR
    int broken = 0;                     // errno of all calls
    int calls = 0;
    int calls_after_end = 0;

    bool fails() {
        ++calls;
        if (calls > 5'000'000) throw std::logic_error("endless loop?");
        if (broken) {
            errno = broken;
            return true;
        }
        if (interrupt_every && calls % interrupt_every == 1) {
            errno = EINTR;
            return true;
        }
        return false;
    }
    long read(char* buffer, std::size_t size) override {
        if (size == 0) return 0;
        if (fails()) return -1;
        auto n = std::min({size, chunk, incoming.size() - at});
        if (n == 0 && ++calls_after_end > 1000) throw std::logic_error("keeps on reading after the end of the stream");
        std::memcpy(buffer, incoming.data() + at, n);
        at += n;
        return static_cast<long>(n);
    }
    long write(const char* data, std::size_t size) override {
        if (size == 0) return 0;
        if (fails()) return -1;
        auto n = std::min(size, chunk);
        sent.append(data, n);
        return static_cast<long>(n);
    }
};
std::string framed(const std::string& text) {
    std::string s(3, '\0');
    s += static_cast<char>(text.size());
    return s + text;
}
}  // namespace

TEST_CASE("messages in one piece work") {
    Fake s;
    write_message(s, "hello");
    CHECK(s.sent == framed("hello"));
    s.incoming = framed("hello") + framed("") + framed("hi");
    CHECK(read_message(s) == "hello");
    CHECK(read_message(s) == "");
    CHECK(read_message(s) == "hi");
    CHECK_MESSAGE(read_message(s) == std::nullopt, "a clean end is not an error");
}

TEST_CASE("the stream may be cut anywhere when reading") {
    for (std::size_t chunk : {1, 2, 3, 5, 7}) {
        CAPTURE(chunk);
        Fake s;
        s.chunk = chunk;
        s.incoming = framed("hello") + framed("a longer message");
        CHECK(read_message(s) == "hello");
        CHECK(read_message(s) == "a longer message");
        CHECK(read_message(s) == std::nullopt);
    }
}

TEST_CASE("write may take only a part of the data") {
    for (std::size_t chunk : {1, 3, 6}) {
        CAPTURE(chunk);
        Fake s;
        s.chunk = chunk;
        write_message(s, "hello world");
        CHECK(s.sent == framed("hello world"));
    }
}

TEST_CASE("an interrupted call is repeated") {
    Fake s;
    s.interrupt_every = 2;
    s.chunk = 3;
    s.incoming = framed("hello");
    write_message(s, "good morning");
    CHECK(s.sent == framed("good morning"));
    s.calls = 0;
    CHECK(read_message(s) == "hello");
    CHECK(read_message(s) == std::nullopt);
}

TEST_CASE("other errors are reported") {
    Fake s;
    s.broken = ECONNRESET;
    s.incoming = framed("hello");
    CHECK_THROWS_AS(read_message(s), std::system_error);
    CHECK_THROWS_AS(write_message(s, "hello"), std::system_error);
    try {
        write_message(s, "x");
    } catch (const std::system_error& e) {
        CHECK_MESSAGE(e.code().value() == ECONNRESET, "the exception should carry the value of errno");
    }
}

TEST_CASE("an end in the middle of a message is an error") {
    auto whole = framed("hello");
    for (std::size_t length = 1; length < whole.size(); ++length) {
        CAPTURE(length);
        Fake s;
        s.incoming = whole.substr(0, length);
        CHECK_THROWS_AS(read_message(s), std::runtime_error);
    }
}

TEST_CASE("a gigantic length is refused") {
    Fake s;
    s.incoming = std::string("\xFF\xFF\xFF\xFF", 4) + "tiny";
    CHECK_THROWS_AS(read_message(s), std::length_error);
    Fake just_above;
    just_above.incoming = std::string("\x00\x10\x00\x01", 4) + std::string(max_message + 1, 'x');
    CHECK_THROWS_AS(read_message(just_above), std::length_error);
}

TEST_CASE("the largest message allowed goes through, one byte more doesn't") {
    Fake s;
    s.chunk = 1000;
    std::string largest(max_message, 'x');
    write_message(s, largest);
    s.incoming = s.sent;
    auto back = read_message(s);
    REQUIRE(back.has_value());
    CHECK(back->size() == max_message);
    CHECK_THROWS_AS(write_message(s, largest + 'x'), std::length_error);
}
