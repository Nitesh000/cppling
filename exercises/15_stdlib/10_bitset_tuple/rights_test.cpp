#include "rights.hpp"

#include <doctest/doctest.h>

#include <string>
#include <tuple>

TEST_CASE("without rights nothing is allowed") {
    const Rights none;
    CHECK(none.count() == 0);
    for (Right r : {Right::read, Right::write, Right::share, Right::remove}) CHECK_FALSE(none.has(r));
}

TEST_CASE("rights can be given and taken away") {
    Rights rights{Right::read, Right::remove};
    CHECK(rights.count() == 2);
    CHECK(rights.has(Right::read));
    CHECK(rights.has(Right::remove));
    CHECK_FALSE(rights.has(Right::write));

    rights.allow(Right::share);
    CHECK(rights.has(Right::share));
    rights.allow(Right::share);
    CHECK_MESSAGE(rights.count() == 3, "allowing something twice changes nothing");

    rights.forbid(Right::read);
    CHECK_FALSE(rights.has(Right::read));
    rights.forbid(Right::read);
    CHECK_MESSAGE(!rights.has(Right::read), "forbidding something twice changes nothing");
    CHECK(rights.count() == 2);
}

TEST_CASE("rights cover what is needed") {
    const Rights editor{Right::read, Right::write};
    CHECK(editor.covers({Right::write}));
    CHECK(editor.covers({Right::read, Right::write}));
    CHECK_MESSAGE(!editor.covers({Right::write, Right::share}), "one of two isn't enough");
    CHECK_MESSAGE(editor.covers({}), "if nothing is needed, everybody may do it");
    CHECK_FALSE(Rights{}.covers({Right::read}));
}

TEST_CASE("rights of two groups are combined") {
    const Rights a{Right::read}, b{Right::read, Right::share};
    const Rights both = a | b;
    CHECK(both.count() == 2);
    CHECK(both.has(Right::read));
    CHECK(both.has(Right::share));
    CHECK_MESSAGE(a.count() == 1, "the groups themselves stay as they are");
}

TEST_CASE("versions are compared part by part") {
    CHECK(older({1, 9, 0}, {1, 10, 0}));
    CHECK_FALSE(older({1, 10, 0}, {1, 9, 0}));
    CHECK(older({1, 9, 9}, {2, 0, 0}));
    CHECK_FALSE(older({2, 0, 0}, {1, 9, 9}));
    CHECK(older({1, 2, 3}, {1, 2, 4}));
    CHECK_FALSE(older({1, 3, 0}, {1, 2, 9}));
    CHECK_FALSE(older({1, 2, 3}, {1, 2, 3}));
}

TEST_CASE("tuples are joined") {
    CHECK(join(std::tuple{1, std::string("x"), 2.5}) == "1, x, 2.5");
    CHECK(join(std::tuple{"alone"}) == "alone");
    CHECK(join(std::tuple{}) == "");
    CHECK_MESSAGE(join(std::tuple{std::string(), 7}) == ", 7", "an empty text is a value too");
}
