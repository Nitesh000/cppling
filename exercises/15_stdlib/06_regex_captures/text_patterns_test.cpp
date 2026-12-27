#include "text_patterns.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

TEST_CASE("order numbers") {
    for (const std::string good : {"AB-1234", "XY-12345", "ZZ-000000"}) {
        CAPTURE(good);
        CHECK(is_order_number(good));
    }
}

TEST_CASE("other texts aren't order numbers") {
    for (const std::string bad : {"", "AB-123", "AB-1234567", "ab-1234", "A-1234", "ABC-1234", "AB1234", "AB-12x4", " AB-1234",
                            "AB-1234 ", "order AB-1234 please"}) {
        CAPTURE(bad);
        CHECK_FALSE(is_order_number(bad));
    }
}

TEST_CASE("a log line is taken apart") {
    const auto line = parse_log_line("[WARN] disk: 93% full: act now");
    REQUIRE(line.has_value());
    CHECK(line->level == "WARN");
    CHECK_MESSAGE(line->module == "disk", "the module ends at the first colon");
    CHECK(line->message == "93% full: act now");

    const auto other = parse_log_line("[INFO] user_2: [x] logged in");
    REQUIRE(other.has_value());
    CHECK(other->module == "user_2");
    CHECK(other->message == "[x] logged in");
}

TEST_CASE("lines of another shape give nothing") {
    for (const std::string bad : {"", "WARN disk: full", "[warn] disk: full", "[] disk: full", "[WARN] disk full", "[WARN]disk: full",
                            "[WARN] my disk: full", "[WARN] : full", "[WARN] disk: ", "> [WARN] disk: full"}) {
        CAPTURE(bad);
        CHECK_FALSE(parse_log_line(bad).has_value());
    }
}

TEST_CASE("hashtags are collected in order") {
    CHECK(hashtags("I #love #cpp23!") == std::vector<std::string>{"love", "cpp23"});
    CHECK(hashtags("#a#b # #c_d.") == std::vector<std::string>{"a", "b", "c_d"});
    CHECK(hashtags("nothing here").empty());
}

TEST_CASE("dates are turned around") {
    CHECK(iso_dates("from 31.12.2030 to 01.02.2031.") == "from 2030-12-31 to 2031-02-01.");
    CHECK(iso_dates("no date") == "no date");
    CHECK_MESSAGE(iso_dates("version 1.2.2030") == "version 1.2.2030", "a date has two digits for day and month");
    CHECK_MESSAGE(iso_dates("31x12y2030") == "31x12y2030", "only real dots count");
}
