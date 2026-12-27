// subcases: A fresh start for every test
//
// Tests must not depend on each other. If one test leaves something behind that
// the next one needs, a single failure makes everything red. But preparing the
// same objects again and again is boring. doctest solves this with SUBCASE:
//
//     TEST_CASE("a bank account") {
//         Account account(100);                    // 1. runs again for every subcase
//
//         SUBCASE("a deposit raises the balance") {
//             account.deposit(50);                 // 2. first run: only this one
//             CHECK(account.balance() == 150);
//         }
//         SUBCASE("too much can't be taken out") { // 3. second run: only this one
//             CHECK_THROWS(account.withdraw(101));
//             CHECK(account.balance() == 100);     //    and nothing has changed
//         }
//     }
//
// The whole test case runs once per subcase, from the top. So every subcase gets a
// fresh account.
//
// REQUIRE is a strict CHECK: if it fails, the test case stops. Use it when the
// lines after it make no sense otherwise.
//
// YOUR TASK: test the class in cart.hpp. Its comments are the promise; test every
// sentence. After a call that throws, also check that the cart is as it was.
//
// Check it:  ./cppling check subcases
// Stuck?     ./cppling hint subcases

#include "cart.hpp"

#include <doctest/doctest.h>

#include <stdexcept>

TEST_CASE("a cart with some fruit") {
    Cart cart;
    cart.add("apple", 50, 2);
    cart.add("melon", 300);
    REQUIRE(cart.products() == 2);

    SUBCASE("the total is price times quantity, added up") {
        CHECK(cart.total() == 400);
    }

    // TODO: more subcases
}
