#include "exception_safety.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>

namespace {
Warehouse sample() { return Warehouse({{"lamp", 5}, {"chair", 2}, {"table", 1}}); }

void check_untouched(const Warehouse& w) {
    CHECK_MESSAGE(w.in_stock("lamp") == 5, "a failed order must not take any lamps");
    CHECK_MESSAGE(w.in_stock("chair") == 2, "a failed order must not take any chairs");
    CHECK_MESSAGE(w.in_stock("table") == 1, "a failed order must not take any tables");
    CHECK_MESSAGE(w.shipped() == 0, "a failed order is not a shipped order");
    CHECK_MESSAGE(!w.busy(), "nobody is working any more, so the warehouse is not busy");
}
}  // namespace

TEST_CASE("a possible order is shipped") {
    Warehouse w = sample();
    CHECK(w.ship({{"lamp", 2}, {"chair", 2}}, "Ada, London") == "To: Ada, London\n2 x lamp\n2 x chair\n");
    CHECK(w.in_stock("lamp") == 3);
    CHECK(w.in_stock("chair") == 0);
    CHECK(w.shipped() == 1);
    CHECK_FALSE(w.busy());
}

TEST_CASE("when the last item is missing, nothing changes") {
    Warehouse w = sample();
    CHECK_THROWS_AS(w.ship({{"lamp", 1}, {"chair", 1}, {"sofa", 1}}, "Ada"), std::runtime_error);
    check_untouched(w);
}

TEST_CASE("when the address is refused, nothing changes") {
    Warehouse w = sample();
    CHECK_THROWS_AS(w.ship({{"lamp", 1}}, ""), std::invalid_argument);
    check_untouched(w);
}

TEST_CASE("the same item twice in one order counts twice") {
    Warehouse w = sample();
    CHECK_THROWS_AS(w.ship({{"lamp", 3}, {"lamp", 3}}, "Ada"), std::runtime_error);
    check_untouched(w);
    CHECK(w.ship({{"lamp", 2}, {"lamp", 3}}, "Ada") == "To: Ada\n2 x lamp\n3 x lamp\n");
    CHECK(w.in_stock("lamp") == 0);
}

TEST_CASE("life goes on after a failed order") {
    Warehouse w = sample();
    CHECK_THROWS(w.ship({{"sofa", 1}}, "Ada"));
    CHECK_NOTHROW(w.ship({{"table", 1}}, "Bob"));
    CHECK(w.in_stock("table") == 0);
    CHECK(w.shipped() == 1);
}
