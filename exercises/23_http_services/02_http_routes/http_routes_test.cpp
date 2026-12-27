#include "http_routes.hpp"

#include <doctest/doctest.h>

#include <string>

#include "running.hpp"

namespace {
// "status type body", so one comparison shows everything
std::string show(const httplib::Result& r) {
    if (!r) return "no answer: " + httplib::to_string(r.error());
    return std::to_string(r->status) + " " + r->get_header_value("Content-Type") + " " + r->body;
}
}  // namespace

TEST_CASE("GET /hello") {
    Running server(add_routes);
    auto c = server.client();
    CHECK(show(c.Get("/hello?name=Ada")) == "200 text/plain Hello, Ada!");
    CHECK(show(c.Get("/hello")) == "200 text/plain Hello, world!");
    CHECK(show(c.Get("/hello?name=")) == "200 text/plain Hello, world!");
    CHECK_MESSAGE(show(c.Get("/hello?name=Ada%20L%26co")) == "200 text/plain Hello, Ada L&co!", "the library decodes %20 and %26 for you");
}

TEST_CASE("GET /square") {
    Running server(add_routes);
    auto c = server.client();
    CHECK(show(c.Get("/square/12")) == "200 text/plain 144");
    CHECK(show(c.Get("/square/-3")) == "200 text/plain 9");
    CHECK(show(c.Get("/square/10000")) == "200 text/plain 100000000");
    for (std::string bad : {"x", "12x", "1.5", "10001", "-10001", "99999999999999999999"}) {
        CAPTURE(bad);
        CHECK(show(c.Get("/square/" + bad)) == R"(400 application/json {"error":400})");
    }
}

TEST_CASE("POST /reverse") {
    Running server(add_routes);
    auto c = server.client();
    CHECK(show(c.Post("/reverse", "stressed", "text/plain")) == "200 text/plain desserts");
    CHECK(show(c.Post("/reverse", "", "text/plain")) == R"(400 application/json {"error":400})");
    CHECK_MESSAGE(show(c.Get("/reverse")) == R"(404 application/json {"error":404})", "the route exists for POST only");
}

TEST_CASE("an unknown address") {
    Running server(add_routes);
    CHECK(show(server.client().Get("/nothing")) == R"(404 application/json {"error":404})");
}

TEST_CASE("a route that throws") {
    Running server(add_routes);
    auto c = server.client();
    auto r = c.Get("/crash");
    CHECK(show(r) == R"(500 application/json {"error":500})");
    REQUIRE(r);
    for (auto& [name, value] : r->headers) {
        CAPTURE(name);
        CHECK_MESSAGE(value.find("1234") == std::string::npos, "the password was sent to the client in a header");
    }
    CHECK_MESSAGE(show(c.Get("/hello")) == "200 text/plain Hello, world!", "the server goes on after an error");
}
