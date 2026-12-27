#include "own_optional.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <utility>

#include "tracked.hpp"

namespace {
using Opt = Optional<Tracked>;

struct Checked {  // starts and ends a test with a clean slate
    Checked() { Tracked::reset(); }
    ~Checked() {
        CHECK_MESSAGE(Tracked::alive == 0, "objects were created but never destroyed, or destroyed more often than created");
        CHECK_MESSAGE(Tracked::misuse == 0, "raw memory was used as if there were an object in it");
    }
};
}  // namespace

TEST_CASE("empty and full") {
    Checked c;
    Opt empty;
    CHECK_FALSE(empty.has_value());
    CHECK_FALSE(empty);
    CHECK(Tracked::alive == 0);
    CHECK_THROWS_AS(empty.value(), std::logic_error);
    CHECK(empty.value_or(Tracked(9)).value == 9);
    Opt full(Tracked(5));
    CHECK(full.has_value());
    CHECK(full.value().value == 5);
    CHECK((*full).value == 5);
    CHECK(full->value == 5);
    CHECK(full.value_or(Tracked(9)).value == 5);
    full.reset();
    CHECK_FALSE(full);
    full.reset();
}

TEST_CASE("copy construction") {
    Checked c;
    const Opt empty;
    const Opt full(Tracked(5));
    Opt a = empty;
    CHECK_FALSE(a);
    CHECK_MESSAGE(Tracked::copies == 0, "copying an empty optional copied a value that doesn't exist");
    Opt b = full;
    REQUIRE(b);
    CHECK(b->value == 5);
    CHECK(full.has_value());
}

TEST_CASE("move construction") {
    Checked c;
    Opt full(Tracked(5));
    Opt a = std::move(full);
    REQUIRE(a);
    CHECK(a->value == 5);
    CHECK_MESSAGE(full.has_value(), "like std::optional: the value was moved out, but the object is still there");
    Opt empty;
    Opt b = std::move(empty);
    CHECK_FALSE(b);
}

TEST_CASE("copy assignment in all four combinations") {
    for (bool from : {false, true})
        for (bool to : {false, true}) {
            CAPTURE(from);
            CAPTURE(to);
            Checked c;
            const Opt source = from ? Opt(Tracked(1)) : Opt();
            Opt target = to ? Opt(Tracked(2)) : Opt();
            target = source;
            CHECK(target.has_value() == from);
            if (target) CHECK(target->value == 1);
            CHECK(source.has_value() == from);
        }
}

TEST_CASE("move assignment in all four combinations") {
    for (bool from : {false, true})
        for (bool to : {false, true}) {
            CAPTURE(from);
            CAPTURE(to);
            Checked c;
            Opt source = from ? Opt(Tracked(1)) : Opt();
            Opt target = to ? Opt(Tracked(2)) : Opt();
            target = std::move(source);
            CHECK(target.has_value() == from);
            if (target) CHECK(target->value == 1);
        }
}

TEST_CASE("assigning an optional to itself changes nothing") {
    Checked c;
    Opt a(Tracked(5));
    const Opt& same = a;
    a = same;
    REQUIRE_MESSAGE(a.has_value(), "the value was lost");
    CHECK(a->value == 5);
}

TEST_CASE("emplace replaces the value") {
    Checked c;
    Opt a;
    CHECK(a.emplace(1).value == 1);
    CHECK(a.emplace(2).value == 2);
    CHECK(Tracked::alive == 1);
    Optional<std::string> text;
    text.emplace(100, 'x');
    text.emplace(200, 'y');
    CHECK(text->size() == 200);
}

TEST_CASE("a value that can't be constructed leaves the optional empty") {
    Checked c;
    const Tracked source(7);
    Opt a(Tracked(1));
    Tracked::copies_left = 0;
    CHECK_THROWS_AS(a.emplace(source), std::runtime_error);
    CHECK_FALSE_MESSAGE(a.has_value(), "the constructor threw, so there is no object");
    Opt b;
    CHECK_THROWS_AS(b.emplace(source), std::runtime_error);
    CHECK_FALSE(b.has_value());
}

TEST_CASE("a copy that fails doesn't produce a half-finished optional") {
    Checked c;
    const Opt source(Tracked(7));
    Tracked::copies_left = 0;
    CHECK_THROWS_AS(Opt{source}, std::runtime_error);
    Opt target;
    CHECK_THROWS_AS(target = source, std::runtime_error);
    CHECK_FALSE(target.has_value());
}
