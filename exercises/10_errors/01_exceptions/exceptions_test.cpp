#include "exceptions.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>

TEST_CASE("good numbers are returned") {
    for (int n = 1; n <= 8; ++n) {
        CAPTURE(n);
        CHECK(parse_seats(std::to_string(n)) == n);
    }
}

TEST_CASE("text that is not a number throws std::invalid_argument") {
    for (std::string text : {"abc", "", "3x", "2 4", "1.5"}) {
        CAPTURE(text);
        CHECK_THROWS_AS(parse_seats(text), std::invalid_argument);
    }
}

TEST_CASE("numbers that make no sense throw std::out_of_range") {
    for (std::string text : {"0", "-1", "9", "100", "99999999999999"}) {
        CAPTURE(text);
        CHECK_THROWS_AS(parse_seats(text), std::out_of_range);
    }
}

TEST_CASE("an error has a message") {
    try {
        parse_seats("9");
    } catch (const std::exception& e) {
        CHECK_MESSAGE(std::string(e.what()) != "", "what() should tell the reader what went wrong");
    }
}

TEST_CASE("book confirms good input") {
    CHECK(book("3") == "booked 3 seats");
    CHECK(book("1") == "booked 1 seat");
}

TEST_CASE("book turns every error into a friendly sentence") {
    CHECK(book("abc") == "please type a number");
    CHECK(book("") == "please type a number");
    CHECK(book("4 or 5") == "please type a number");
    CHECK(book("0") == "you can book 1 to 8 seats");
    CHECK(book("99999999999999") == "you can book 1 to 8 seats");
}
