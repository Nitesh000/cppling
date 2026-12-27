#include "error_boundaries.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <vector>

static Accounts bank() {
    Accounts a;
    a.balance["ada"] = 100;
    return a;
}

static std::string show(const std::expected<long, TransferError>& r) {
    if (r) return std::to_string(*r);
    switch (r.error()) {
        case TransferError::InvalidAmount: return "InvalidAmount";
        case TransferError::UnknownAccount: return "UnknownAccount";
        case TransferError::NotEnoughMoney: return "NotEnoughMoney";
    }
    return "?";
}

TEST_CASE("withdraw returns the new balance") {
    auto a = bank();
    CHECK(show(withdraw(a, "ada", 30)) == "70");
    CHECK(a.balance["ada"] == 70);
    CHECK_MESSAGE(show(withdraw(a, "ada", 70)) == "0", "taking everything is allowed");
}

TEST_CASE("expected problems are values, and nothing is stored") {
    auto a = bank();
    CHECK(show(withdraw(a, "ada", 101)) == "NotEnoughMoney");
    CHECK(show(withdraw(a, "eve", 1)) == "UnknownAccount");
    CHECK_MESSAGE(show(withdraw(a, "ada", 0)) == "InvalidAmount", "0 is not a payment");
    CHECK_MESSAGE(show(withdraw(a, "ada", -50)) == "InvalidAmount", "otherwise anybody can print money");
    CHECK(a.writes == 0);
    CHECK(a.balance["ada"] == 100);
    CHECK(a.balance.size() == 1);
}

TEST_CASE("withdraw doesn't hide a broken database") {
    auto a = bank();
    a.broken = DatabaseError("disk full", false);
    CHECK_THROWS_AS((void)withdraw(a, "ada", 1), DatabaseError);
}

TEST_CASE("every expected result has its answer, and the log stays clean") {
    auto a = bank();
    std::vector<std::string> log;
    struct Row { const char* id; long amount; int status; const char* body; };
    for (auto [id, amount, status, body] : {Row{"ada", 30, 200, "balance: 70"}, Row{"ada", 0, 400, "the amount must be positive"},
                                            Row{"eve", 1, 404, "unknown account"}, Row{"ada", 1000, 409, "not enough money"}}) {
        CAPTURE(id);
        CAPTURE(amount);
        auto r = handle_withdraw(a, id, amount, log);
        CHECK(r.status == status);
        CHECK(r.body == body);
    }
    CHECK_MESSAGE(log.empty(), "a customer without money is no reason to wake up a developer");
}

TEST_CASE("a temporary problem asks the client to come back") {
    auto a = bank();
    std::vector<std::string> log;
    a.broken = DatabaseError("connection to 10.0.0.5 lost", true);
    auto r = handle_withdraw(a, "ada", 1, log);
    CHECK(r.status == 503);
    CHECK(r.body == "please try again later");
    REQUIRE(log.size() == 1);
    CHECK_MESSAGE(log[0].find("connection to 10.0.0.5 lost") != std::string::npos, "the log needs the details; got: ", log[0]);
}

TEST_CASE("the user never sees internal details") {
    auto a = bank();
    std::vector<std::string> log;
    a.broken = DatabaseError("syntax error near SELECT secret", false);
    auto r = handle_withdraw(a, "ada", 1, log);
    CHECK(r.status == 500);
    CHECK(r.body == "internal error");
    REQUIRE(log.size() == 1);
    CHECK_MESSAGE(log[0].find("syntax error near SELECT secret") != std::string::npos, "the log needs the details; got: ", log[0]);
}

// A storage with a bug. It isn't an Accounts, so the tests bring their own withdraw.
struct Buggy { bool strange; };
static std::expected<long, TransferError> withdraw(Buggy& b, const std::string&, long) {
    if (b.strange) throw "a pointer to some text";
    throw std::out_of_range("vector::at: 7 >= 3");
}

TEST_CASE("nothing gets past the border") {
    std::vector<std::string> log;
    Buggy bug{false}, strange{true};
    CHECK(handle_withdraw(bug, "ada", 1, log).status == 500);
    Response r;
    CHECK_NOTHROW(r = handle_withdraw(strange, "ada", 1, log));
    CHECK(r.status == 500);
    CHECK(r.body == "internal error");
    REQUIRE(log.size() == 2);
    CHECK(log[0].find("vector::at: 7 >= 3") != std::string::npos);
    CHECK(log[1].find("unknown exception") != std::string::npos);
}
