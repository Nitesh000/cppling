#include "constructors.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>

TEST_CASE("a ticket without a seat is for any seat") {
    const Ticket ticket{7};
    CHECK(ticket.number() == 7);
    CHECK(ticket.seat() == "any");
}

TEST_CASE("a ticket can have a seat") {
    const Ticket ticket{8, "12A"};
    CHECK(ticket.number() == 8);
    CHECK(ticket.seat() == "12A");
}

TEST_CASE("the number of a ticket never changes") {
    // An object with a const member can't be assigned to.
    const bool assignable = std::is_copy_assignable_v<Ticket>;
    CHECK_MESSAGE(!assignable, "number_ must stay a const member");
}

TEST_CASE("a plain number is not a ticket") {
    const bool converts = std::is_convertible_v<int, Ticket>;
    CHECK_MESSAGE(!converts, "a function that wants a Ticket still accepts a number such as 42");
}

TEST_CASE("a room knows its area from the start") {
    for (int width = 1; width <= 6; ++width) {
        const Room room{width, 5};
        CAPTURE(width);
        CHECK(room.width() == width);
        CHECK(room.length() == 5);
        CHECK_MESSAGE(room.area() == width * 5, "which member is created first, and what does it need?");
    }
}
