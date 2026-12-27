#include "checkpoint_log_report.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <vector>

#include "counting_new.hpp"

TEST_CASE("an empty log gives an empty report") {
    const auto r = analyse("");
    CHECK(r.requests == 0);
    CHECK(r.broken == 0);
    CHECK(r.top.empty());
}

TEST_CASE("the report adds everything up") {
    const auto r = analyse(
        "GET /products/chairs 200 5120\n"
        "POST /login 401 87\n"
        "GET /products/chairs 304 0\n"
        "POST /login 200 100\n"
        "GET /products/chairs 500 13");  // the last line has no '\n'
    CHECK(r.requests == 5);
    CHECK(r.broken == 0);
    CHECK(r.errors == 2);
    CHECK(r.bytes == 5120 + 87 + 100 + 13);
    REQUIRE(r.top.size() == 2);
    CHECK(r.top[0].path == "/products/chairs");
    CHECK(r.top[0].requests == 3);
    CHECK(r.top[0].errors == 1);
    CHECK(r.top[0].bytes == 5133);
    CHECK(r.top[1].path == "/login");
    CHECK(r.top[1].requests == 2);
    CHECK(r.top[1].errors == 1);
    CHECK(r.top[1].bytes == 187);
}

TEST_CASE("broken lines are counted and otherwise ignored") {
    for (const char* line : {"", "hello", "GET /a 200", "GET /a 200 5 extra", "GET /a 200 5 ", " GET /a 200 5", "GET  200 5", "GET /a  5", "GET /a abc 5",
                             "GET /a 200 5x", "GET /a 200 -5", "GET /a +200 5", "GET /a 99 5", "GET /a 600 5", "GET /a 2e2 5",
                             "GET /a 200 99999999999999999999999", "GET /a 99999999999999999999999 5", "GET /a 200 5\r"}) {
        CAPTURE(line);
        const auto r = analyse("GET /good 200 1\n" + std::string(line) + "\nGET /good 200 2\n");
        CHECK(r.broken == 1);
        CHECK(r.requests == 2);
        CHECK(r.bytes == 3);
        CHECK(r.top.size() == 1);
    }
}

TEST_CASE("the smallest and largest numbers are fine") {
    const auto r = analyse("GET /a 100 0\nGET /a 399 007\nGET /a 400 1\nGET /a 599 9000000000\n");
    CHECK(r.requests == 4);
    CHECK(r.errors == 2);
    CHECK(r.bytes == 9000000008);
}

TEST_CASE("top has three paths, equal ones in alphabetical order") {
    const auto r = analyse(
        "GET /d 200 1\nGET /b 200 1\nGET /c 200 1\nGET /a 200 1\n"
        "GET /d 200 1\nGET /z 200 1\nGET /z 200 1\n");
    REQUIRE(r.top.size() == 3);
    CHECK(r.top[0].path == "/d");
    CHECK(r.top[1].path == "/z");
    CHECK(r.top[2].path == "/a");
}

TEST_CASE("the report survives the log") {
    std::string log = "GET /a/path/that/is/longer/than/the/small/buffer 200 1\n";
    const auto r = analyse(log);
    log.assign(log.size(), '#');
    REQUIRE(r.top.size() == 1);
    CHECK(r.top[0].path == "/a/path/that/is/longer/than/the/small/buffer");
}

TEST_CASE("the heap is used per path, not per line") {
    std::string log;
    for (int i = 0; i < 20000; ++i) {
        const int path = i % 3 == 0 ? 0 : i % 25;
        log += "GET /shop/departments/furniture/item-" + std::to_string(100 + path) + (i % 10 == 0 ? " 404 " : " 200 ") + std::to_string(i % 5000) + "\n";
    }
    Report r;
    const auto use = heap_use_of([&] { r = analyse(log); });
    CHECK(r.requests == 20000);
    CHECK(r.errors == 2000);
    REQUIRE(r.top.size() == 3);
    CHECK(r.top[0].path == "/shop/departments/furniture/item-100");
    CHECK_MESSAGE(use.allocations <= 100, "20000 lines with 25 paths used the heap " << use.allocations << " times");
    CHECK_MESSAGE(use.bytes <= log.size() / 4, "the log has " << log.size() << " bytes, and the program asked for " << use.bytes << ". Is the text copied?");
}
