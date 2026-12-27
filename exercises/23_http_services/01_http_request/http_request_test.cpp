#include "http_request.hpp"

#include <doctest/doctest.h>

#include <string>
#include <string_view>

namespace {
std::string result(std::string_view input) {
    auto r = parse_request(input);
    if (r) return "ok";
    switch (r.error()) {
        case ParseError::incomplete: return "incomplete";
        case ParseError::bad_request: return "bad_request";
        case ParseError::bad_version: return "bad_version";
    }
    return "?";
}
const std::string post = "POST /notes?draft=1 HTTP/1.1\r\nHost: example.org\r\nContent-Length: 5\r\n\r\nhello";
}  // namespace

TEST_CASE("a complete request") {
    auto r = parse_request(post);
    REQUIRE(r.has_value());
    CHECK(r->method == "POST");
    CHECK(r->target == "/notes?draft=1");
    CHECK(r->version == "HTTP/1.1");
    CHECK(r->headers["host"] == "example.org");
    CHECK(r->headers.size() == 2);
    CHECK(r->body == "hello");
    CHECK(r->consumed == post.size());
}

TEST_CASE("no headers and no body are fine") {
    auto r = parse_request("GET / HTTP/1.0\r\n\r\n");
    REQUIRE(r.has_value());
    CHECK(r->headers.empty());
    CHECK(r->body == "");
}

TEST_CASE("the next request may follow at once") {
    auto r = parse_request(post + "GET /next HTTP/1.1\r\n\r\n");
    REQUIRE(r.has_value());
    CHECK(r->body == "hello");
    CHECK(r->consumed == post.size());
    auto next = parse_request((post + "GET /next HTTP/1.1\r\n\r\n").substr(r->consumed));
    REQUIRE(next.has_value());
    CHECK(next->target == "/next");
}

TEST_CASE("until everything is there, the request is incomplete") {
    for (std::size_t n = 0; n < post.size(); ++n) {
        CAPTURE(n);
        CHECK(result(std::string_view(post).substr(0, n)) == "incomplete");
    }
}

TEST_CASE("headers: capital letters, spaces and repetition") {
    auto r = parse_request("GET / HTTP/1.1\r\nX-TaG:one\r\nx-tag: \t two words \t \r\nEmpty:\r\nTime: 12:30\r\n\r\n");
    REQUIRE(r.has_value());
    CHECK(r->headers["x-tag"] == "one, two words");
    CHECK(r->headers.count("empty") == 1);
    CHECK(r->headers["empty"] == "");
    CHECK_MESSAGE(r->headers["time"] == "12:30", "only the first colon separates name and value");
}

TEST_CASE("a broken request line") {
    for (std::string line : {"", "GET", "GET /", "GET  / HTTP/1.1", " GET / HTTP/1.1", "GET / HTTP/1.1 ", "GET / x HTTP/1.1", "get / HTTP/1.1",
                             "G3T / HTTP/1.1", "GET index.html HTTP/1.1"}) {
        CAPTURE(line);
        CHECK(result(line + "\r\n\r\n") == "bad_request");
    }
}

TEST_CASE("an unknown version") {
    CHECK(result("GET / HTTP/2.0\r\n\r\n") == "bad_version");
    CHECK(result("GET / http/1.1\r\n\r\n") == "bad_version");
}

TEST_CASE("broken headers") {
    for (std::string line : {"no colon", ": no name", "Host : space before the colon", " folded: line", "a\tb: tab"}) {
        CAPTURE(line);
        CHECK(result("GET / HTTP/1.1\r\n" + line + "\r\n\r\n") == "bad_request");
    }
}

TEST_CASE("the length of the body has to be clear") {
    for (std::string value : {"", "-1", "+5", "5x", "0x5", "5, 5", "1000001", "99999999999999999999999"}) {
        CAPTURE(value);
        CHECK(result("POST / HTTP/1.1\r\nContent-Length: " + value + "\r\n\r\nhello") == "bad_request");
    }
    CHECK_MESSAGE(result("POST / HTTP/1.1\r\nContent-Length: 5\r\ncontent-length: 5\r\n\r\nhello") == "bad_request",
                  "two lengths: refuse, even if they are equal");
    CHECK(result("POST / HTTP/1.1\r\nContent-Length: 1000000\r\n\r\nhello") == "incomplete");
}
