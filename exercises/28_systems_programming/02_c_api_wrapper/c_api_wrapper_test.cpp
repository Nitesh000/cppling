#include "c_api_wrapper.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

extern int kv_open_count;
extern int kv_string_count;

TEST_CASE("what goes in comes out again") {
    Store store;
    store.set("colour", "blue");
    CHECK(store.get("colour").value_or("(nothing)") == "blue");
    store.set("colour", "green");
    CHECK(store.get("colour").value_or("(nothing)") == "green");
}

TEST_CASE("a missing key is nullopt, not an exception") {
    Store store;
    store.set("a", "");
    CHECK_FALSE(store.get("b").has_value());
    CHECK_MESSAGE(store.get("a").value_or("(nothing)") == "", "an empty value is still a value");
}

TEST_CASE("errors become exceptions with the text of the library") {
    Store store;
    CHECK_THROWS_WITH_AS(store.set("", "x"), "bad key", std::runtime_error);
}

TEST_CASE("the store is opened once and closed by itself") {
    const int before = kv_open_count;
    {
        Store store;
        CHECK_MESSAGE(kv_open_count == before + 1, "the constructor should call kv_open");
    }
    CHECK_MESSAGE(kv_open_count == before, "every kv_open needs exactly one kv_close");
}

TEST_CASE("a store can be moved but not copied") {
    CHECK_FALSE(std::is_copy_constructible_v<Store>);
    CHECK_FALSE(std::is_copy_assignable_v<Store>);
    REQUIRE(std::is_move_constructible_v<Store>);

    const int before = kv_open_count;
    {
        Store a;
        a.set("k", "v");
        Store b = std::move(a);
        CHECK(b.get("k").value_or("(nothing)") == "v");
    }
    CHECK(kv_open_count == before);
}

TEST_CASE("strings from the library go back to the library") {
    const int before = kv_string_count;
    Store store;
    store.set("k", "a value that is long enough not to be stored inside the string");
    for (int i = 0; i < 10; ++i) (void)store.get("k");
    CHECK_MESSAGE(kv_string_count == before, "strings from kv_get must be given to kv_free_string");
}

TEST_CASE("for_each accepts a lambda with captures") {
    Store store;
    store.set("b", "2");
    store.set("a", "1");
    std::string all;
    store.for_each([&all](std::string_view k, std::string_view v) {
        all += k;
        all += '=';
        all += v;
        all += ';';
    });
    CHECK(all == "a=1;b=2;");
}

TEST_CASE("an exception from the callback arrives, and the store survives it") {
    struct MyError : std::runtime_error {
        using std::runtime_error::runtime_error;
    };
    Store store;
    store.set("a", "1");
    store.set("b", "2");
    int calls = 0;
    CHECK_THROWS_AS(store.for_each([&](std::string_view, std::string_view) {
        ++calls;
        throw MyError("stop");
    }), MyError);
    CHECK_MESSAGE(calls == 1, "after an exception the iteration should stop");
    CHECK_NOTHROW_MESSAGE(store.set("c", "3"),
                          "the store is still locked: the exception flew through the C code of kv_each");
}

TEST_CASE("calling the store inside for_each is reported by the library") {
    Store store;
    store.set("a", "1");
    CHECK_THROWS_WITH_AS(
        store.for_each([&](std::string_view, std::string_view) { store.set("b", "2"); }),
        "store is busy", std::runtime_error);
    CHECK_FALSE(store.get("b").has_value());
}
