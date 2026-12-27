#include "bank_deadlock.hpp"

#include <doctest/doctest.h>

#include <latch>
#include <thread>

#include "watchdog.hpp"

TEST_CASE("money moves from one account to the other") {
    Account a(100), b(50);
    CHECK(transfer(a, b, 30));
    CHECK(balance_of(a) == 70);
    CHECK(balance_of(b) == 80);
    CHECK_FALSE_MESSAGE(transfer(a, b, 71), "there are only 70 left");
    CHECK(balance_of(a) == 70);
    CHECK(balance_of(b) == 80);
}

TEST_CASE("transfers in both directions at the same time") {
    Watchdog dog("two threads transfer money between a and b, in opposite directions");
    Account a(10'000), b(10'000);
    std::latch start(2);
    {
        std::jthread there([&] {
            start.arrive_and_wait();
            for (int i = 0; i < 2000; ++i) transfer(a, b, 3);
        });
        std::jthread back([&] {
            start.arrive_and_wait();
            for (int i = 0; i < 2000; ++i) transfer(b, a, 2);
        });
    }
    CHECK_MESSAGE(balance_of(a) + balance_of(b) == 20'000, "money appeared or disappeared");
}

TEST_CASE("a transfer to the same account changes nothing") {
    Watchdog dog("transfer(a, a, 10) never returns");
    Account a(100);
    CHECK(transfer(a, a, 10));
    CHECK(balance_of(a) == 100);
    CHECK_FALSE_MESSAGE(transfer(a, a, 101), "there isn't enough money, even for a transfer to yourself");
}

TEST_CASE("emptying an account") {
    Watchdog dog("empty_account never returns");
    Account a(100);
    CHECK(empty_account(a) == 100);
    CHECK(balance_of(a) == 0);
}

TEST_CASE("nothing gets lost when an account is emptied during transfers") {
    Watchdog dog("one thread empties an account while another one fills it");
    Account source(2000), target(0);
    long taken = 0;
    std::latch start(2);
    {
        std::jthread fill([&] {
            start.arrive_and_wait();
            for (int i = 0; i < 2000; ++i) transfer(source, target, 1);
        });
        std::jthread drain([&] {
            start.arrive_and_wait();
            for (int i = 0; i < 2000; ++i) taken += empty_account(target);
        });
    }
    taken += empty_account(target);
    CHECK_MESSAGE(taken == 2000, "a transfer slipped in between reading the balance and setting it to 0");
}
