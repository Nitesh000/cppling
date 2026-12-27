#include "log_detective.hpp"

#include <doctest/doctest.h>

#include <random>
#include <ranges>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
const std::string night =
    "GET /home 200 12\n"
    "GET /cart 200 35\n"
    "POST /pay 500 900\n"
    "-- log rotated --\n"
    "GET /home 304 3\n"
    "GET /cart 503 900\n"
    "GET /home 200 14\n"
    "GET /about 404 35\n";

std::string paths(auto&& requests) {
    std::string out;
    for (const Request& r : requests) out += (out.empty() ? "" : " ") + r.path + ":" + std::to_string(r.millis);
    return out;
}
std::string text(const std::vector<std::pair<std::string, int>>& v) {
    std::string out;
    for (const auto& [path, n] : v) out += (out.empty() ? "" : " ") + path + "=" + std::to_string(n);
    return out;
}
Request took(int millis) { return {"GET", "/", 200, millis}; }

const std::vector<Request> requests{
    {"GET", "/home", 200, 12},  {"GET", "/cart", 200, 35}, {"POST", "/pay", 500, 900},   {"GET", "/home", 304, 3},
    {"GET", "/cart", 503, 900}, {"GET", "/home", 200, 14}, {"GET", "/about", 404, 35},
};
}  // namespace

TEST_CASE("a valid line is taken apart") {
    const auto r = parse_line("GET /cart 200 35");
    REQUIRE(r.has_value());
    CHECK(r->method == "GET");
    CHECK(r->path == "/cart");
    CHECK(r->status == 200);
    CHECK(r->millis == 35);
}

TEST_CASE("lines that aren't valid give nothing") {
    for (const std::string line : {"", "GET", "GET /cart 200", "GET /cart 200 35 extra", "GET /cart 200 35 ", "GET /cart OK 35",
                             "GET /cart 200 35ms", "GET /cart 200 -5", "GET /cart +200 5", "GET  /cart 200", " GET /cart 200",
                             "GET /cart 200 ", "GET /cart  35", "GET /cart 200 99999999999", "GET /cart 0000200 35"}) {
        CAPTURE(line);
        CHECK_FALSE(parse_line(line).has_value());
    }
}

TEST_CASE("a log is read line by line, and strange lines are skipped") {
    CHECK(paths(parse_log(night)) == "/home:12 /cart:35 /pay:900 /home:3 /cart:900 /home:14 /about:35");
    CHECK(parse_log("").empty());
    CHECK_MESSAGE(parse_log("GET /a 200 1").size() == 1, "the last line may end without a line break");
    CHECK_MESSAGE(parse_log("\n\nGET /a 200 1\n\n").size() == 1, "empty lines are skipped");
}

TEST_CASE("server errors have a status of 500 or more") {
    CHECK(paths(server_errors(requests)) == "/pay:900 /cart:900");
}

TEST_CASE("server errors are a view: no copies, and later changes are visible") {
    std::vector<Request> log{{"GET", "/a", 200, 1}, {"GET", "/b", 500, 2}, {"GET", "/c", 200, 3}};
    auto errors = server_errors(log);
    log[0].status = 502;
    CHECK(paths(errors) == "/a:1 /b:2");
    REQUIRE(errors.begin() != errors.end());
    CHECK_MESSAGE(&*errors.begin() == &log[0], "the view must show the requests of the log itself");
}

TEST_CASE("the slowest requests come first, and ties keep the log's order") {
    CHECK(paths(slowest(requests, 3)) == "/pay:900 /cart:900 /cart:35");
    CHECK(paths(slowest(requests, 4)) == "/pay:900 /cart:900 /cart:35 /about:35");
    CHECK(slowest(requests, 0).empty());
    CHECK(slowest(requests, 100).size() == 7);
}

TEST_CASE("ties keep their order in a long log too") {
    std::vector<Request> log;
    for (int i = 0; i < 300; ++i) log.push_back({"GET", "/" + std::to_string(1000 + i), 200, i % 3});
    const auto top = slowest(log, 100);
    REQUIRE(top.size() == 100);
    bool ordered = true;
    for (std::size_t i = 1; i < top.size(); ++i) ordered = ordered && top[i - 1].path < top[i].path;
    CHECK_MESSAGE(ordered, "100 requests are equally slow, but they came out in another order than in the log");
}

TEST_CASE("popular paths are ranked") {
    CHECK(text(popular_paths(requests)) == "/home=3 /cart=2 /about=1 /pay=1");
    CHECK(popular_paths({}).empty());
}

TEST_CASE("percentiles use the nearest rank") {
    std::vector<Request> log;
    for (int i = 1; i <= 100; ++i) log.push_back(took(i * 10));
    std::ranges::shuffle(log, std::mt19937(7));
    CHECK(percentile(log, 50) == 500);
    CHECK(percentile(log, 95) == 950);
    CHECK(percentile(log, 100) == 1000);
    CHECK(percentile(log, 1) == 10);
    const std::vector<Request> three{took(30), took(10), took(20)};
    CHECK_MESSAGE(percentile(three, 50) == 20, "50 % of 3 is 1.5, rounded up to number 2");
    CHECK_MESSAGE(percentile(three, 34) == 20, "34 % of 3 is 1.02, rounded up to number 2");
    CHECK(percentile(three, 33) == 10);
    CHECK(percentile({took(42)}, 1) == 42);
}

TEST_CASE("percentiles refuse impossible questions") {
    CHECK_THROWS_AS(percentile({}, 50), std::invalid_argument);
    CHECK_THROWS_AS(percentile({took(1)}, 0), std::invalid_argument);
    CHECK_THROWS_AS(percentile({took(1)}, 101), std::invalid_argument);
}
