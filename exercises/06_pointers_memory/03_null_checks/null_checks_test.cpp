#include "null_checks.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {

const Employee ada{"Ada", nullptr};
const Employee bob{"Bob", &ada};
const Employee dan{"Dan", &bob};
const Employee eve{"Eve", &ada};

std::string name_of(const Employee* e) {
    return e == nullptr ? "(nullptr)" : e->name;
}

}  // namespace

TEST_CASE("find returns the employee inside the list") {
    const std::vector<Employee> staff{ada, bob, dan};
    CHECK(name_of(find(staff, "Ada")) == "Ada");
    CHECK(name_of(find(staff, "Dan")) == "Dan");
    CHECK_MESSAGE(find(staff, "Bob") == &staff[1], "the pointer must lead to the element in the list, not to a copy");
}

TEST_CASE("find returns nullptr for an unknown name") {
    CHECK(name_of(find({ada, bob}, "Zed")) == "(nullptr)");
}

TEST_CASE("find works with an empty list") {
    CHECK(name_of(find({}, "Ada")) == "(nullptr)");
}

TEST_CASE("boss_name says who the boss is") {
    CHECK(boss_name(&dan) == "Bob");
    CHECK(boss_name(&bob) == "Ada");
}

TEST_CASE("boss_name says nobody when there is no boss") {
    CHECK(boss_name(&ada) == "nobody");
    CHECK(boss_name(nullptr) == "nobody");
}

TEST_CASE("top_boss climbs to the top") {
    CHECK(name_of(top_boss(&dan)) == "Ada");
    CHECK(name_of(top_boss(&bob)) == "Ada");
}

TEST_CASE("whoever has no boss is the top") {
    CHECK(name_of(top_boss(&ada)) == "Ada");
}

TEST_CASE("top_boss of nullptr is nullptr") {
    CHECK(name_of(top_boss(nullptr)) == "(nullptr)");
}

TEST_CASE("is_above looks at all levels") {
    CHECK(is_above(&bob, &dan));
    CHECK(is_above(&ada, &dan));
    CHECK_FALSE(is_above(&dan, &bob));
    CHECK_FALSE(is_above(&eve, &dan));
}

TEST_CASE("nobody is their own boss") {
    CHECK_FALSE(is_above(&dan, &dan));
    CHECK_FALSE(is_above(&ada, &ada));
}

TEST_CASE("is_above with nullptr is false") {
    CHECK_FALSE(is_above(&ada, nullptr));
    CHECK_FALSE(is_above(nullptr, &dan));
    CHECK_FALSE(is_above(nullptr, nullptr));
}
