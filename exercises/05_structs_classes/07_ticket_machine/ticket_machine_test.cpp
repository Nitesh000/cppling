#include "ticket_machine.hpp"

#include <doctest/doctest.h>

#include <type_traits>

namespace {

template <typename T>
concept counts_without_an_object = requires { T::issued(); };

template <typename T>
constexpr bool is_enum_class = std::is_enum_v<T> && !std::is_convertible_v<T, int>;

}  // namespace

TEST_CASE("every ticket has the next number") {
    const Ticket first;
    const Ticket second;
    const Ticket third;
    CHECK(second.number() == first.number() + 1);
    CHECK(third.number() == first.number() + 2);
}

TEST_CASE("a ticket keeps its number when others are made") {
    const Ticket mine;
    const int number = mine.number();
    const Ticket other;
    CHECK(mine.number() == number);
    CHECK(other.number() != number);
}

TEST_CASE("all tickets agree on how many were issued") {
    const Ticket a;
    const Ticket b;
    CHECK(a.issued() == b.number());
    CHECK(b.issued() == b.number());
}

TEST_CASE("issued works without a ticket") {
    const bool ok = counts_without_an_object<Ticket>;
    CHECK_MESSAGE(ok, "Ticket::issued() doesn't work yet: the question is about all tickets, not about one");
}

TEST_CASE("both enums are enum classes") {
    const bool visitor = is_enum_class<Visitor>;
    const bool weekday = is_enum_class<Weekday>;
    CHECK_MESSAGE(visitor, "Visitor is still a plain enum");
    CHECK_MESSAGE(weekday, "Weekday is still a plain enum");
}

TEST_CASE("children never pay") {
    CHECK(price(Visitor::child, Weekday::monday) == 0);
    CHECK(price(Visitor::child, Weekday::tuesday) == 0);
    CHECK(price(Visitor::child, Weekday::sunday) == 0);
}

TEST_CASE("adults pay 12, or 15 at the weekend") {
    CHECK(price(Visitor::adult, Weekday::monday) == 12);
    CHECK(price(Visitor::adult, Weekday::tuesday) == 12);
    CHECK(price(Visitor::adult, Weekday::friday) == 12);
    CHECK(price(Visitor::adult, Weekday::saturday) == 15);
    CHECK(price(Visitor::adult, Weekday::sunday) == 15);
}

TEST_CASE("seniors pay 6, but only on Tuesday") {
    CHECK(price(Visitor::senior, Weekday::tuesday) == 6);
    CHECK(price(Visitor::senior, Weekday::monday) == 12);
    CHECK(price(Visitor::senior, Weekday::wednesday) == 12);
    CHECK(price(Visitor::senior, Weekday::saturday) == 15);
}
