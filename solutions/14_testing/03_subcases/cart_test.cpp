// subcases: solution

#include "cart.hpp"

#include <doctest/doctest.h>

#include <stdexcept>

TEST_CASE("a new cart is empty") {
    // A different start, so a test case of its own.
    const Cart cart;
    CHECK(cart.products() == 0);
    CHECK(cart.total() == 0);
    CHECK(cart.quantity("apple") == 0);
}

TEST_CASE("a cart with some fruit") {
    Cart cart;
    cart.add("apple", 50, 2);
    cart.add("melon", 300);
    // If this is wrong, none of the subcases can tell us anything useful.
    REQUIRE(cart.products() == 2);

    SUBCASE("the total is price times quantity, added up") {
        CHECK(cart.total() == 400);
    }

    SUBCASE("the default quantity is one") {
        CHECK(cart.quantity("melon") == 1);
    }

    SUBCASE("adding a product again raises its quantity, and the new price counts") {
        cart.add("apple", 60, 3);
        CHECK(cart.products() == 2);
        CHECK(cart.quantity("apple") == 5);
        CHECK(cart.total() == 5 * 60 + 300);
    }

    SUBCASE("removing takes away one piece") {
        cart.remove_one("apple");
        CHECK(cart.quantity("apple") == 1);
        CHECK(cart.products() == 2);
        CHECK(cart.total() == 350);
    }

    SUBCASE("a product without pieces disappears") {
        cart.remove_one("melon");
        CHECK(cart.products() == 1);
        CHECK(cart.quantity("melon") == 0);
        CHECK_THROWS_AS(cart.remove_one("melon"), std::out_of_range);
    }

    SUBCASE("an unknown product can't be removed") {
        CHECK_THROWS_AS(cart.remove_one("pear"), std::out_of_range);
        CHECK(cart.products() == 2);
    }

    SUBCASE("impossible numbers are refused and change nothing") {
        CHECK_THROWS_AS(cart.add("pear", 80, 0), std::invalid_argument);
        CHECK_THROWS_AS(cart.add("pear", 80, -1), std::invalid_argument);
        CHECK_THROWS_AS(cart.add("pear", -1, 1), std::invalid_argument);
        // This line caught the planted bug that made a line before checking.
        CHECK(cart.products() == 2);
        CHECK(cart.total() == 400);
    }

    SUBCASE("a gift may cost nothing") {
        // 0 is the last allowed price. Borders again!
        cart.add("sticker", 0);
        CHECK(cart.products() == 3);
        CHECK(cart.total() == 400);
    }
}
