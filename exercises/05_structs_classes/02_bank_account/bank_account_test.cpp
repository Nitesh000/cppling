#include "bank_account.hpp"

#include <doctest/doctest.h>

#include <initializer_list>

namespace {

// True when code outside the class can reach the member cents_.
template <typename T>
concept has_open_vault = requires(T account) { account.cents_; };

Account account_with(int cents) {
    Account account;
    if (cents > 0) account.deposit(cents);
    return account;
}

}  // namespace

TEST_CASE("nobody outside the class can reach the money") {
    const bool open = has_open_vault<Account>;
    CHECK_MESSAGE(!open, "any code can still write account.cents_ = 1000000");
}

TEST_CASE("a new account is empty") {
    CHECK(Account{}.balance() == 0);
}

TEST_CASE("deposit adds money") {
    Account account;
    CHECK(account.deposit(500));
    CHECK(account.deposit(1));
    CHECK(account.balance() == 501);
}

TEST_CASE("deposit refuses zero and negative amounts") {
    Account account = account_with(500);
    CHECK_FALSE(account.deposit(0));
    CHECK_FALSE(account.deposit(-100));
    CHECK(account.balance() == 500);
}

TEST_CASE("withdraw takes money out, up to the last cent") {
    Account account = account_with(500);
    CHECK(account.withdraw(200));
    CHECK(account.balance() == 300);
    CHECK(account.withdraw(300));
    CHECK(account.balance() == 0);
}

TEST_CASE("withdraw never goes below zero") {
    Account account = account_with(500);
    CHECK_FALSE(account.withdraw(501));
    CHECK(account.balance() == 500);
}

TEST_CASE("withdrawing a negative amount is not a secret deposit") {
    Account account = account_with(500);
    CHECK_FALSE(account.withdraw(-1000));
    CHECK_FALSE(account.withdraw(0));
    CHECK(account.balance() == 500);
}

TEST_CASE("transfer moves money") {
    Account ada = account_with(500);
    Account bob = account_with(100);
    CHECK(transfer(ada, bob, 400));
    CHECK(ada.balance() == 100);
    CHECK(bob.balance() == 500);
}

TEST_CASE("a refused transfer changes neither account") {
    Account ada = account_with(500);
    Account bob = account_with(100);
    for (int cents : {501, 0, -50}) {
        CAPTURE(cents);
        CHECK_FALSE(transfer(ada, bob, cents));
        CHECK(ada.balance() == 500);
        CHECK(bob.balance() == 100);
    }
}
