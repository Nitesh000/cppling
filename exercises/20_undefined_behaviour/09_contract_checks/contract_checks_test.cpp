#include "contract_checks.hpp"

#include <doctest/doctest.h>

#include <source_location>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Stopped {
    Violation violation;
};

// In tests, a violation throws, so that we can look at it.
struct ThrowOnViolation {
    ViolationHandler before = violation_handler;
    ThrowOnViolation() {
        violation_handler = [](const Violation& v) { throw Stopped{v}; };
    }
    ~ThrowOnViolation() { violation_handler = before; }
};

template <class F>
std::vector<Violation> violations(F f) {
    ThrowOnViolation guard;
    try {
        f();
    } catch (const Stopped& s) {
        return {s.violation};
    }
    return {};
}

bool is_this_file(const std::source_location& where) {
    return std::string_view(where.file_name()).ends_with("contract_checks_test.cpp");
}

}  // namespace

TEST_CASE("a rule that holds does nothing") {
    CHECK(violations([] { expects(true, "fine"); }).empty());
    CHECK(violations([] { ensures(true, "fine"); }).empty());
}

TEST_CASE("a broken rule reaches the handler, with the line of the caller") {
    auto line = std::source_location::current().line();
    auto found = violations([] { expects(false, "x is positive"); });  // one line below
    REQUIRE_MESSAGE(found.size() == 1, "expects(false, ...) didn't call the handler");
    CHECK(found[0].kind == "precondition");
    CHECK(found[0].rule == "x is positive");
    CHECK(is_this_file(found[0].where));
    CHECK(found[0].where.line() == line + 1);

    found = violations([] { ensures(false, "sorted"); });
    REQUIRE_MESSAGE(found.size() == 1, "ensures(false, ...) didn't call the handler");
    CHECK(found[0].kind == "postcondition");
}

TEST_CASE("if the handler comes back, the program goes on") {
    static int calls;
    calls = 0;
    auto before = violation_handler;
    violation_handler = [](const Violation&) { ++calls; };
    expects(false, "one");
    expects(true, "two");
    ensures(false, "three");
    violation_handler = before;
    CHECK(calls == 2);
}

TEST_CASE("a queue that is used correctly") {
    auto found = violations([] {
        BoundedQueue q(2);
        q.push(1);
        q.push(2);
        CHECK(q.full());
        CHECK(q.pop() == 1);
        q.push(3);
        CHECK(q.pop() == 2);
        CHECK(q.pop() == 3);
        CHECK(q.size() == 0);
    });
    CHECK_MESSAGE(found.empty(), "correct use was reported as a violation");
}

TEST_CASE("pop from an empty queue blames the caller") {
    BoundedQueue q(2);
    auto line = std::source_location::current().line();
    auto found = violations([&] { q.pop(); });  // one line below
    REQUIRE_MESSAGE(found.size() == 1, "pop() accepted an empty queue");
    CHECK(found[0].kind == "precondition");
    CHECK(found[0].rule == "the queue isn't empty");
    CHECK_MESSAGE(is_this_file(found[0].where), "the violation should point to the code that called pop()");
    CHECK(found[0].where.line() == line + 1);
    CHECK_MESSAGE(q.size() == 0, "the check came after the damage");
}

TEST_CASE("push into a full queue blames the caller") {
    BoundedQueue q(1);
    q.push(7);
    auto line = std::source_location::current().line();
    auto found = violations([&] { q.push(8); });  // one line below
    REQUIRE_MESSAGE(found.size() == 1, "push() accepted a full queue");
    CHECK(found[0].rule == "the queue isn't full");
    CHECK(is_this_file(found[0].where));
    CHECK(found[0].where.line() == line + 1);
    CHECK(q.size() == 1);
    CHECK_MESSAGE(q.pop() == 7, "the check came after the damage");
}

TEST_CASE("a queue without any room makes no sense") {
    auto line = std::source_location::current().line();
    auto found = violations([] { BoundedQueue q(0); });  // one line below
    REQUIRE_MESSAGE(found.size() == 1, "the constructor accepted the capacity 0");
    CHECK(found[0].rule == "the capacity is positive");
    CHECK(is_this_file(found[0].where));
    CHECK(found[0].where.line() == line + 1);
}
