#include "visitor_expression.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <iterator>
#include <regex>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

template <class T>
constexpr int kinds_in_node() {
    if constexpr (requires(const T& t) { std::variant_size<std::remove_cvref_t<decltype(t.node)>>::value; })
        return static_cast<int>(std::variant_size_v<std::remove_cvref_t<decltype(std::declval<const T&>().node)>>);
    else
        return 0;
}

// The learner's code without comments.
static std::string code() {
    std::ifstream in("visitor_expression.hpp");
    std::string all{std::istreambuf_iterator<char>(in), {}};
    return std::regex_replace(all, std::regex("//[^\n]*"), "");
}

TEST_CASE("numbers, sums and products work as before") {
    auto e = add(num(1), mul(num(2), num(3)));
    CHECK(evaluate(e) == 7);
    CHECK(to_text(e) == "(1 + 2 * 3)");
    CHECK(count_numbers(e) == 3);
    CHECK(evaluate(mul(add(num(1), num(2)), num(3))) == 9);
    CHECK(to_text(mul(add(num(1), num(2)), num(3))) == "(1 + 2) * 3");
}

TEST_CASE("negate works in every operation") {
    auto e = mul(neg(add(num(1), num(2))), neg(num(3)));
    CHECK(evaluate(e) == 9);
    CHECK(to_text(e) == "-(1 + 2) * -3");
    CHECK(count_numbers(e) == 3);
}

TEST_CASE("deep trees are fine") {
    auto e = num(0);
    for (int i = 1; i <= 500; ++i) e = add(std::move(e), num(i));
    CHECK(evaluate(e) == 125'250);
    CHECK(count_numbers(e) == 501);
}

TEST_CASE("the compiler knows all kinds of nodes") {
    CHECK_MESSAGE(kinds_in_node<Expr>() == 4, "Expr needs a member `node`: a std::variant with the 4 kinds");
    CHECK_MESSAGE(!std::is_polymorphic_v<Number>, "a Number needs no virtual functions any more");
    CHECK_MESSAGE(code().find("dynamic_cast") == std::string::npos, "no dynamic_cast should be left");
    CHECK_MESSAGE(code().find("std::visit") != std::string::npos, "use std::visit for the operations");
    CHECK_MESSAGE(!std::regex_search(code(), std::regex(R"(\[[^\]]*\]\s*\(\s*(const\s+)?auto\b)")),
                  "a generic `auto` lambda accepts every kind, also a new one that somebody forgot");
}
