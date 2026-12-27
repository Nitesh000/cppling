#include "if_else.hpp"

#include <doctest/doctest.h>

static void check_price(int age, bool is_student, int expected) {
    CAPTURE(age);
    CAPTURE(is_student);
    CHECK(ticket_price(age, is_student) == expected);
}

TEST_CASE("an adult pays the full price") {
    check_price(18, false, 12);
    check_price(40, false, 12);
    check_price(64, false, 12);
}

TEST_CASE("small children get in free, also when somebody ticks 'student'") {
    check_price(0, false, 0);
    check_price(5, false, 0);
    check_price(5, true, 0);
}

TEST_CASE("from 6 to 17 a ticket costs 8") {
    check_price(6, false, 8);
    check_price(17, false, 8);
}

TEST_CASE("students of any age pay 8") {
    check_price(18, true, 8);
    check_price(30, true, 8);
    check_price(70, true, 8);
}

TEST_CASE("from 65 on a ticket costs 9") {
    check_price(65, false, 9);
    check_price(90, false, 9);
}

TEST_CASE("a negative age is a typing mistake") {
    check_price(-1, false, -1);
    check_price(-20, true, -1);
}

TEST_CASE("the museum is cheap on weekend mornings only") {
    for (int day = 1; day <= 7; ++day) {
        for (int hour = 0; hour <= 23; ++hour) {
            const bool weekend = day > 5;
            const bool morning = hour < 12;
            CAPTURE(day);
            CAPTURE(hour);
            REQUIRE(is_cheap(day, hour) == (weekend && morning));
        }
    }
}
