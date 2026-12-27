#include "builder_request.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <stdexcept>
#include <string>
#include <type_traits>

using namespace std::chrono_literals;

static std::string problem(const Request::Builder& b) {
    try {
        (void)b.build();
    } catch (const std::invalid_argument& e) {
        return e.what();
    }
    return "(no exception)";
}

TEST_CASE("only the url is needed") {
    auto r = Request::Builder("https://example.com/").build();
    CHECK(r.url() == "https://example.com/");
    CHECK(r.method() == "GET");
    CHECK(r.body() == "");
    CHECK(r.timeout() == 30s);
    CHECK(r.headers().empty());
}

TEST_CASE("the steps can be chained in any order") {
    auto r = Request::Builder("http://localhost/items").timeout(250ms).body("x=1").header("X-Trace", "abc").method("POST").build();
    CHECK(r.method() == "POST");
    CHECK(r.body() == "x=1");
    CHECK(r.timeout() == 250ms);
    CHECK(r.header("X-Trace").value_or("(missing)") == "abc");
}

TEST_CASE("chaining works on the same builder, not on copies") {
    Request::Builder b("http://a");
    CHECK(&b.header("A", "1") == &b);
    static_assert(std::is_same_v<decltype(b.method("PUT")), Request::Builder&>);
}

TEST_CASE("header names ignore upper and lower case") {
    auto r = Request::Builder("http://a").header("Accept", "text/html").header("X-Id", "7").header("ACCEPT", "*/*").build();
    REQUIRE_MESSAGE(r.headers().size() == 2, "the second Accept replaces the first");
    CHECK(r.headers()[0].first == "Accept");
    CHECK(r.headers()[0].second == "*/*");
    CHECK(r.header("accept").value_or("(missing)") == "*/*");
    CHECK_FALSE(r.header("Accep").has_value());
    CHECK_FALSE(r.header("Accepts").has_value());
}

TEST_CASE("json sets the body and the content type") {
    auto r = Request::Builder("http://a").method("PUT").header("content-type", "text/plain").json("{}").build();
    CHECK(r.body() == "{}");
    CHECK(r.header("Content-Type").value_or("(missing)") == "application/json");
    CHECK(r.headers().size() == 1);
}

TEST_CASE("every rule has its message") {
    CHECK(problem(Request::Builder("ftp://a")) == "url must start with http:// or https://");
    CHECK(problem(Request::Builder("")) == "url must start with http:// or https://");
    CHECK(problem(Request::Builder("see http://a")) == "url must start with http:// or https://");
    CHECK(problem(Request::Builder("http://a").body("x")) == "GET can't have a body");
    CHECK(problem(Request::Builder("http://a").method("DELETE").body("x")) == "DELETE can't have a body");
    CHECK(problem(Request::Builder("http://a").method("HEAD").json("1")) == "HEAD can't have a body");
    CHECK(problem(Request::Builder("http://a").method("PATCH").body("x")) == "(no exception)");
    CHECK(problem(Request::Builder("http://a").timeout(0ms)) == "timeout must be positive");
}

TEST_CASE("all problems are reported together") {
    CHECK(problem(Request::Builder("a").body("x").timeout(-1ms)) ==
          "url must start with http:// or https://; GET can't have a body; timeout must be positive");
}

TEST_CASE("a builder can be used again, and finished requests don't change") {
    Request::Builder b("http://a");
    auto first = b.header("N", "1").build();
    auto second = b.header("N", "2").build();
    CHECK(first.header("N").value_or("(missing)") == "1");
    CHECK(second.header("N").value_or("(missing)") == "2");
}
