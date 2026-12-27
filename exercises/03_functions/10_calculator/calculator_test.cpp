#include "calculator.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <vector>

static void check_apply(double left, char op, double right, double expected) {
    const std::string calculation = std::to_string(left) + " " + op + " " + std::to_string(right);
    CAPTURE(calculation);
    const Result r = apply(left, op, right);
    CHECK_MESSAGE(r.ok, "this is a valid calculation, so ok should be true");
    CHECK(r.value == doctest::Approx(expected));
}

TEST_CASE("apply knows four operators") {
    check_apply(2, '+', 3, 5);
    check_apply(2, '-', 3, -1);
    check_apply(2, '*', 3, 6);
    check_apply(3, '/', 2, 1.5);
}

TEST_CASE("apply can divide 0, but not divide by 0") {
    check_apply(0, '/', 5, 0);
    const Result r = apply(5, '/', 0);
    CHECK_FALSE_MESSAGE(r.ok, "5 / 0 has no result");
    CHECK_MESSAGE(r.value == 0, "when a calculation fails, value is 0");
}

TEST_CASE("apply refuses unknown operators") {
    CHECK_FALSE(apply(1, '%', 2).ok);
    CHECK_FALSE(apply(1, 'x', 2).ok);
}

static void check_line(const std::string& line, double expected) {
    CAPTURE(line);
    const Result r = calculate(line);
    CHECK_MESSAGE(r.ok, "this is a valid calculation, so ok should be true");
    CHECK(r.value == doctest::Approx(expected));
}

static void check_error(const std::string& line) {
    CAPTURE(line);
    const Result r = calculate(line);
    CHECK_FALSE_MESSAGE(r.ok, "this isn't a valid calculation, so ok should be false");
    CHECK_MESSAGE(r.value == 0, "when a calculation fails, value is 0");
}

TEST_CASE("calculate works out simple lines") {
    check_line("2 + 3", 5);
    check_line("7.5 / 3", 2.5);
    check_line("-4 * 2", -8);
    check_line("42", 42);
}

TEST_CASE("calculate goes from left to right") {
    check_line("2 + 3 * 4", 20);
    check_line("100 / 10 / 5", 2);
    check_line("10 - 3 - 2 - 1", 4);
}

TEST_CASE("spaces at the ends don't matter") { check_line("  1 + 1  ", 2); }

TEST_CASE("calculate notices lines that make no sense") {
    check_error("");
    check_error("   ");
    check_error("hello");
    check_error("3 +");
    check_error("3 + x");
    check_error("3 ? 4");
}

TEST_CASE("one bad step spoils the whole line") {
    check_error("1 / 0");
    check_error("8 / 0 + 3");
    check_error("3 ? 4 + 1");
}

TEST_CASE("show uses two digits, unless you ask for another number") {
    CHECK(show(2.5) == "2.50");
    CHECK(show(0.126) == "0.13");
    CHECK(show(1.0, 3) == "1.000");
    CHECK(show(12.75, 1) == "12.8");
    CHECK(show(7.0, 0) == "7");
}

TEST_CASE("show knows results too") {
    CHECK(show(Result{true, 2.5}) == "= 2.50");
    CHECK(show(Result{true, 0}) == "= 0.00");
    CHECK(show(Result{}) == "error");
    CHECK(show(calculate("2 + 3 * 4")) == "= 20.00");
}

static void check_table(const std::vector<double>& actual, const std::vector<double>& expected) {
    REQUIRE_MESSAGE(actual.size() == expected.size(), "the table has the wrong number of entries");
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CAPTURE(i);
        CHECK(actual[i] == doctest::Approx(expected[i]));
    }
}

TEST_CASE("table calls the function for every number") {
    const auto square = [](double x) { return x * x; };
    check_table(table(square, 1, 4), {1, 4, 9, 16});
    check_table(table(square, -1, 1), {1, 0, 1});
    check_table(table(square, 3, 3), {9});
}

TEST_CASE("table can take bigger steps and never goes past the end") {
    const auto square = [](double x) { return x * x; };
    check_table(table(square, 0, 5, 2), {0, 4, 16});
    check_table(table(square, 0, 4, 2), {0, 4, 16});
}

TEST_CASE("a table that ends before it starts is empty") {
    check_table(table([](double x) { return x; }, 5, 1), {});
}

TEST_CASE("table and apply work together") {
    const double rate{1.2};
    check_table(table([rate](double euros) { return apply(euros, '*', rate).value; }, 10, 30, 10), {12, 24, 36});
}
