#include "fixed_string.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>

namespace {

using Product = Record<Field<"name", std::string>, Field<"price", double>, Field<"stock", int>>;

template <FixedString Name, typename R>
constexpr bool can_get = requires(R& r) { r.template get<Name>(); };

template <FixedString Name>
struct Tag {};

template <typename R>
void check_reading(const R& p) {
    if constexpr (can_get<"name", const R> && can_get<"price", const R> && can_get<"stock", const R>) {
        CHECK(p.template get<"name">() == "tea");
        CHECK(p.template get<"price">() == 2.5);
        CHECK(p.template get<"stock">() == 7);
        CHECK_MESSAGE((std::is_same_v<decltype(p.template get<"name">()), const std::string&>),
                      "get on a const record should return a const reference");
    } else {
        FAIL_CHECK("get<\"name\">() doesn't exist yet for a const record");
    }
}

template <typename R>
void check_writing(R p) {
    if constexpr (can_get<"stock", R>) {
        CHECK_MESSAGE((std::is_same_v<decltype(p.template get<"stock">()), int&>),
                      "get on a record that isn't const should return a reference, so that the value can be changed");
        if constexpr (std::is_same_v<decltype(p.template get<"stock">()), int&>) {
            p.template get<"stock">() = 6;
            CHECK(p.template get<"stock">() == 6);
        }
    } else {
        FAIL_CHECK("get<\"stock\">() doesn't exist yet");
    }
}

const Product tea{{"tea"}, {2.5}, {7}};

}  // namespace

TEST_CASE("a FixedString holds its text") {
    constexpr FixedString hello("hello");
    CHECK(hello.view() == "hello");
    CHECK(FixedString("").view() == "");
    CHECK(Field<"price", int>::name == "price");
}

TEST_CASE("the text is part of the type") {
    CHECK((std::is_same_v<Tag<"a">, Tag<"a">>));
    CHECK_MESSAGE((!std::is_same_v<Tag<"a">, Tag<"b">>), "Tag<\"a\"> and Tag<\"b\"> must be different types");
}

TEST_CASE("has knows the fields") {
    CHECK(Product::has<"name">());
    CHECK(Product::has<"stock">());
    CHECK_FALSE(Product::has<"nam">());
    CHECK_FALSE(Product::has<"colour">());
    CHECK_FALSE(Record<>::has<"name">());
}

TEST_CASE("get reads fields by name") {
    check_reading(tea);
}

TEST_CASE("get can change a field") {
    check_writing(tea);
}

TEST_CASE("get refuses unknown names") {
    CHECK_FALSE((can_get<"prize", Product>));
    CHECK_FALSE((can_get<"prize", const Product>));
}

TEST_CASE("names lists all fields") {
    CHECK(Product::names() == "name, price, stock");
    CHECK((Record<Field<"x", int>>::names()) == "x");
    CHECK(Record<>::names() == "");
}

TEST_CASE("a record is no larger than a plain struct") {
    struct Plain {
        std::string name;
        double price;
        int stock;
    };
    CHECK(sizeof(Product) == sizeof(Plain));
}
