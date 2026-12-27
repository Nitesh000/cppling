#include <doctest/doctest.h>

#include "order.hpp"
#include "customer.hpp"
#include "money.hpp"
#include "customer.hpp"

Order gift();  // from only_order.cpp

TEST_CASE("orders and customers know each other") {
    Customer ada{"Ada", {}};
    ada.buy("kettle", Money{2500});
    ada.buy("spoon", Money{305});

    REQUIRE(ada.orders.size() == 2);
    CHECK(ada.orders[0].buyer == &ada);
    CHECK(describe(ada.orders[0]) == "Ada buys a kettle for 25.00");
    CHECK(describe(ada.orders[1]) == "Ada buys a spoon for 3.05");
    CHECK(to_text(total(ada)) == "28.05");
}

TEST_CASE("an order without a buyer is possible") {
    CHECK(gift().item == "mug");
    CHECK(gift().buyer == nullptr);
}
