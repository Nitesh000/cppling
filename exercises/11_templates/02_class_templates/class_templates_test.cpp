#include "class_templates.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
// No default constructor and no ==.
struct Plate {
    int number;
    explicit Plate(int n) : number(n) {}
};
}  // namespace

TEST_CASE("a new stack is empty") {
    Stack<int> s;
    CHECK(s.empty());
    CHECK(s.size() == 0);
}

TEST_CASE("the last value in is the first value out") {
    Stack<int> s;
    s.push(1);
    s.push(2);
    s.push(3);
    CHECK_FALSE(s.empty());
    CHECK(s.size() == 3);
    CHECK(s.pop().value_or(-1) == 3);
    CHECK(s.pop().value_or(-1) == 2);
    CHECK(s.size() == 1);
    CHECK(s.pop().value_or(-1) == 1);
    CHECK(s.empty());
}

TEST_CASE("pop on an empty stack returns nothing") {
    Stack<std::string> s;
    CHECK_FALSE(s.pop().has_value());
    s.push("a");
    s.pop();
    CHECK_FALSE(s.pop().has_value());
}

TEST_CASE("top looks without removing") {
    Stack<std::string> s;
    CHECK_THROWS_AS(s.top(), std::out_of_range);
    s.push("first");
    s.push("second");
    REQUIRE_NOTHROW(s.top());
    CHECK(s.top() == "second");
    CHECK_MESSAGE(&s.top() == &s.top(), "top should return a reference to the stored value, not a copy");
    CHECK(s.size() == 2);
}

TEST_CASE("values that can only be moved are welcome") {
    Stack<std::unique_ptr<int>> s;
    s.push(std::make_unique<int>(7));
    auto p = s.pop();
    REQUIRE(p.has_value());
    REQUIRE(*p != nullptr);
    CHECK(**p == 7);
}

TEST_CASE("T needs neither a default constructor nor ==") {
    Stack<Plate> s;
    s.push(Plate(5));
    auto p = s.pop();
    REQUIRE(p.has_value());
    CHECK(p->number == 5);
}

TEST_CASE("stacks can be compared") {
    Stack<int> a, b;
    CHECK(a == b);
    a.push(1);
    a.push(2);
    b.push(2);
    CHECK(a != b);
    b.push(1);
    CHECK_MESSAGE(a != b, "same values, but in a different order");
    b.pop();
    b.pop();
    b.push(1);
    b.push(2);
    CHECK(a == b);
}
