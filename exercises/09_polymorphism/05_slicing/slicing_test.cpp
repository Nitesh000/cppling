#include "slicing.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

TEST_CASE("a badge shows the real title") {
    CHECK(badge(Employee("Bob", 100)) == "Bob (employee)");
    CHECK_MESSAGE(badge(Manager("Ada", 200, 50)) == "Ada (manager)", "Ada is a manager when badge is called. What arrives inside?");
}

TEST_CASE("a manager gets the bonus") {
    Company c;
    CHECK(c.total_pay() == 0);
    c.hire(Employee("Bob", 100));
    CHECK(c.total_pay() == 100);
    c.hire(Manager("Ada", 200, 50));
    CHECK_MESSAGE(c.total_pay() == 350, "100 for Bob, 200 for Ada and the bonus of 50");
}

TEST_CASE("the company remembers who is a manager") {
    Company c;
    c.hire(Manager("Ada", 200, 50));
    c.hire(Employee("Bob", 100));
    REQUIRE(c.badges().size() == 2);
    CHECK(c.badges()[0] == "Ada (manager)");
    CHECK(c.badges()[1] == "Bob (employee)");
}

TEST_CASE("hire stores a copy") {
    Company c;
    {
        Manager ada("Ada", 200, 50);
        c.hire(ada);
        ada.raise(1000);
        CHECK_MESSAGE(c.total_pay() == 250, "the raise came after the copy was made");
    }
    CHECK_MESSAGE(c.total_pay() == 250, "the original is gone, but the company has its own copy");
}

TEST_CASE("the same person can be hired by two companies") {
    Manager ada("Ada", 200, 50);
    Company a, b;
    a.hire(ada);
    b.hire(ada);
    b.hire(ada);
    CHECK(a.total_pay() == 250);
    CHECK(b.total_pay() == 500);
}
