#include "return_values.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {
using Lines = std::vector<std::string>;

void reset() {
    Report::copies = 0;
    Report::moves = 0;
}
}  // namespace

TEST_CASE("daily") {
    reset();
    Report busy = daily(12);
    CHECK_MESSAGE(Report::copies == 0, "daily: copies");
    CHECK_MESSAGE(Report::moves == 0, "daily: the report could be built right in the caller's variable");
    CHECK(busy.lines() == Lines{"orders: 12"});
    CHECK(daily(0).lines() == Lines{"orders: 0", "a quiet day"});
}

TEST_CASE("weekly, normal week") {
    reset();
    Report r = weekly(70, false);
    CHECK_MESSAGE(Report::copies == 0, "weekly: copies");
    CHECK_MESSAGE(Report::moves == 0,
                  "weekly: two local reports compete for one place, and the compiler can't put both there");
    CHECK(r.lines() == Lines{"weekly report", "orders: 70"});
}

TEST_CASE("weekly, holiday week") {
    reset();
    Report r = weekly(0, true);
    CHECK_MESSAGE(Report::copies == 0, "weekly: copies");
    CHECK_MESSAGE(Report::moves == 0, "weekly in a holiday week should need no move either");
    CHECK(r.lines() == Lines{"closed for holidays"});
}

TEST_CASE("extract") {
    reset();
    Report r = extract(5);
    CHECK_MESSAGE(Report::copies == 0, "extract: the envelope is thrown away anyway, so its report needn't be copied");
    CHECK_MESSAGE(Report::moves == 1, "extract: one move out of the envelope is needed, and enough");
    CHECK(r.lines() == Lines{"orders: 5"});
}
