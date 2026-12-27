#include "scope_guard.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <regex>
#include <stdexcept>
#include <string>
#include <type_traits>

TEST_CASE("the guard acts at the end of the block, not earlier") {
    std::string log;
    {
        ScopeGuard g([&] { log += "undo"; });
        log += "work,";
    }
    CHECK(log == "work,undo");
}

TEST_CASE("the guard acts when an exception passes") {
    int undone = 0;
    try {
        ScopeGuard g([&] { ++undone; });
        throw std::runtime_error("boom");
    } catch (const std::runtime_error&) {
    }
    CHECK(undone == 1);
}

TEST_CASE("a dismissed guard does nothing") {
    int undone = 0;
    {
        ScopeGuard g([&] { ++undone; });
        g.dismiss();
        g.dismiss();
    }
    CHECK(undone == 0);
}

TEST_CASE("several guards undo the last step first") {
    std::string log;
    {
        ScopeGuard a([&] { log += "a"; });
        ScopeGuard b([&] { log += "b"; });
        ScopeGuard c([&] { log += "c"; });
        b.dismiss();
    }
    CHECK(log == "ca");
}

TEST_CASE("a guard can't be copied") {
    CHECK_FALSE(std::is_copy_constructible_v<ScopeGuard>);
    CHECK_FALSE(std::is_copy_assignable_v<ScopeGuard>);
}

TEST_CASE("a transfer moves the money") {
    Account a{100}, b{5};
    transfer(a, b, 30);
    CHECK_MESSAGE(a.balance == 70, "a successful transfer must not be undone");
    CHECK(b.balance == 35);
}

TEST_CASE("a failed deposit undoes the withdrawal") {
    Account a{100}, b{5, true};
    CHECK_THROWS_WITH_AS(transfer(a, b, 30), "this account is frozen", std::runtime_error);
    CHECK_MESSAGE(a.balance == 100, "30 have left one account and never arrived in the other");
    CHECK(b.balance == 5);
}

TEST_CASE("a failed withdrawal has nothing to undo") {
    Account a{10}, b{5};
    CHECK_THROWS_WITH_AS(transfer(a, b, 30), "not enough money", std::runtime_error);
    CHECK_MESSAGE(a.balance == 10, "the guard must not give back money that was never taken");
    CHECK(b.balance == 5);
}

TEST_CASE("transfer uses a guard instead of try and catch") {
    std::ifstream in("scope_guard.hpp");
    std::string code;
    for (std::string line; std::getline(in, line);) code += line.substr(0, line.find("//")) + "\n";
    CHECK_FALSE(std::regex_search(code, std::regex(R"(\bcatch\b)")));
}
