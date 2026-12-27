#include "override_final.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <iterator>
#include <regex>
#include <string>
#include <type_traits>

namespace {
std::string code() {
    std::ifstream in("override_final.hpp");
    std::string all;
    for (std::string line; std::getline(in, line);) all += line.substr(0, line.find("//")) + "\n";
    return all;
}
}  // namespace

TEST_CASE("normal customers") {
    CHECK(checkout(Pricing{}, 1000, 2) == 2490);
    CHECK(checkout(Pricing{}, 1000, 5) == 5000);
}

TEST_CASE("students pay 20 % less") {
    CHECK_MESSAGE(checkout(Student{}, 1000, 2) == 2090, "1600 for the goods and 490 for shipping");
    const Student s;
    const Pricing& p = s;
    CHECK(p.label() == "student");
}

TEST_CASE("sale: buy three, pay two, free shipping") {
    CHECK_MESSAGE(checkout(Sale{}, 1000, 3) == 2000, "two are paid, one is free, and so is the shipping");
    CHECK(checkout(Sale{}, 100, 1) == 100);
    CHECK(checkout(Sale{}, 100, 7) == 500);
    const Sale s;
    const Pricing& p = s;
    CHECK(p.label() == "sale");
}

TEST_CASE("members get free shipping from 2000 cents") {
    CHECK(checkout(Member{}, 1000, 1) == 1490);
    CHECK_MESSAGE(checkout(Member{}, 1000, 2) == 2000, "2000 is enough for a member");
    const Member m;
    const Pricing& p = m;
    CHECK(p.label() == "member");
}

TEST_CASE("the doors are closed") {
    CHECK_MESSAGE(std::is_final_v<Sale>, "nobody should be able to derive from Sale");
    CHECK_FALSE_MESSAGE(std::is_final_v<Member>, "only one function of Member is final, not the whole class");
    CHECK_MESSAGE(std::regex_search(code(), std::regex(R"(label\s*\(\s*\)\s*const\s+(override\s+final|final\s+override|final)\b)")),
                  "Member::label should be final");
}

TEST_CASE("every replacement says so") {
    const std::string text = code();
    const std::regex word(R"(\boverride\b)");
    const auto n = std::distance(std::sregex_iterator(text.begin(), text.end(), word), std::sregex_iterator());
    CHECK_MESSAGE(n >= 6, "Student has 2 functions, Sale 3 and Member 2. (`final` alone may stand in for one.) Found: " << n);
}
