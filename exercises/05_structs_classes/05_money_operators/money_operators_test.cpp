#include "money_operators.hpp"

#include <doctest/doctest.h>

#include <sstream>
#include <string>

namespace {

std::string printed(const Money& money) {
    std::ostringstream out;
    out << money;
    return out.str();
}

}  // namespace

TEST_CASE("+ adds two amounts") {
    CHECK((Money{250} + Money{325}).cents() == 575);
    CHECK((Money{250} + Money{}).cents() == 250);
    CHECK((Money{5} + Money{5}).cents() == 10);
}

TEST_CASE("- subtracts, and the result can be a debt") {
    CHECK((Money{250} - Money{100}).cents() == 150);
    CHECK((Money{100} - Money{250}).cents() == -150);
    CHECK((Money{5} - Money{5}).cents() == 0);
}

TEST_CASE("* multiplies an amount by a number") {
    CHECK((Money{250} * 3).cents() == 750);
    CHECK((Money{250} * 0).cents() == 0);
}

TEST_CASE("+= changes the left side") {
    Money sum;
    sum += Money{100};
    sum += Money{23};
    CHECK(sum.cents() == 123);
}

TEST_CASE("+= returns the object itself, so it can be used in a chain") {
    Money a{1};
    Money b{10};
    a += b += Money{100};
    CHECK(b.cents() == 110);
    CHECK(a.cents() == 111);
    CHECK_MESSAGE(&(a += b) == &a, "+= must return *this, by reference");
}

TEST_CASE("+ leaves both amounts alone") {
    const Money a{1};
    const Money b{2};
    CHECK((a + b).cents() == 3);
    CHECK(a.cents() == 1);
    CHECK(b.cents() == 2);
}

TEST_CASE("printing always shows two digits after the point") {
    CHECK(printed(Money{1234}) == "12.34");
    CHECK(printed(Money{1200}) == "12.00");
    CHECK(printed(Money{1205}) == "12.05");
}

TEST_CASE("printing small amounts") {
    CHECK(printed(Money{50}) == "0.50");
    CHECK(printed(Money{7}) == "0.07");
    CHECK(printed(Money{}) == "0.00");
}

TEST_CASE("printing debts") {
    CHECK(printed(Money{-320}) == "-3.20");
    CHECK(printed(Money{-50}) == "-0.50");
    CHECK(printed(Money{-7}) == "-0.07");
}

TEST_CASE("prints can be chained") {
    std::ostringstream out;
    out << Money{100} << " and " << Money{200};
    CHECK(out.str() == "1.00 and 2.00");
}
