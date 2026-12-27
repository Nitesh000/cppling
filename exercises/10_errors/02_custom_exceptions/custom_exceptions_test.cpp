#include "custom_exceptions.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct StolenCard : Card {
    StolenCard() : Card(1000, 2099) {}
    void pay(int, int) override { throw PaymentError("card reported stolen"); }
};
struct BrokenReader : Card {
    BrokenReader() : Card(1000, 2099) {}
    void pay(int, int) override { throw std::logic_error("reader is not plugged in"); }
};
}  // namespace

TEST_CASE("InsufficientFunds knows how much is missing") {
    InsufficientFunds e(20, 50);
    CHECK(e.missing() == 30);
    CHECK(std::string(e.what()) == "missing 30 euros");
}

TEST_CASE("CardExpired knows the year") {
    CardExpired e(2019);
    CHECK(e.year() == 2019);
    CHECK(std::string(e.what()) == "card expired in 2019");
}

TEST_CASE("a good payment takes the money") {
    Card card(100, 2030);
    card.pay(60, 2025);
    CHECK(card.balance() == 40);
    card.pay(40, 2030);  // everything that is left, in the last valid year
    CHECK(card.balance() == 0);
}

TEST_CASE("a failed payment throws and takes nothing") {
    Card poor(20, 2030);
    CHECK_THROWS_AS(poor.pay(21, 2025), InsufficientFunds);
    CHECK(poor.balance() == 20);

    Card old(20, 2019);
    CHECK_THROWS_AS(old.pay(5, 2020), CardExpired);
    CHECK_MESSAGE(old.balance() == 20, "an expired card must not be charged");
}

TEST_CASE("an expired card is reported before missing money") {
    Card card(1, 2019);
    CHECK_THROWS_AS(card.pay(50, 2025), CardExpired);
}

TEST_CASE("explain reacts to each kind of error") {
    Card good(100, 2030), poor(20, 2030), old(100, 2019);
    StolenCard stolen;
    CHECK(explain(good, 10, 2025) == "paid");
    CHECK(explain(poor, 50, 2025) == "top up 30 euros");
    CHECK(explain(old, 10, 2025) == "order a new card");
    CHECK(explain(stolen, 10, 2025) == "payment failed: card reported stolen");
}

TEST_CASE("explain leaves errors alone that have nothing to do with payments") {
    BrokenReader broken;
    CHECK_THROWS_AS(explain(broken, 1, 2025), std::logic_error);
}

TEST_CASE("audited_pay writes the log and passes on the complete exception") {
    Card poor(20, 2030);
    std::vector<std::string> log;
    try {
        audited_pay(poor, 50, 2025, log);
        FAIL_CHECK("the exception should have reached the caller");
    } catch (const InsufficientFunds& e) {
        CHECK(e.missing() == 30);
    } catch (const PaymentError&) {
        FAIL_CHECK("the caller received a plain PaymentError, not the InsufficientFunds that pay had thrown");
    }
    CHECK(log == std::vector<std::string>{"missing 30 euros"});
}
