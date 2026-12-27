#include "magic_enum_names.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string>

// Enums that magic_enum_names.hpp knows nothing about.
enum class Direction { north, east, south, west };
enum class Mood : unsigned char { good = 3, bad = 7 };
enum class Lonely { only };

TEST_CASE("every order status has a name") {
    CHECK(name_of(OrderStatus::created) == "created");
    CHECK(name_of(OrderStatus::packed) == "packed");
    CHECK(name_of(OrderStatus::sent) == "sent");
}

TEST_CASE("any other enum works too") {
    CHECK(name_of(Direction::west) == "west");
    CHECK(name_of(Mood::bad) == "bad");
    CHECK(parse<Direction>("east") == Direction::east);
    CHECK(parse<Mood>("good") == Mood::good);
}

TEST_CASE("enums with large numbers") {
    CHECK(name_of(HttpStatus::ok) == "ok");
    CHECK(name_of(HttpStatus::teapot) == "teapot");
    CHECK(parse<HttpStatus>("unavailable") == HttpStatus::unavailable);
}

TEST_CASE("numbers without a name") {
    CHECK(name_of(static_cast<OrderStatus>(17)) == "unknown(17)");
    CHECK(name_of(static_cast<HttpStatus>(299)) == "unknown(299)");
}

TEST_CASE("reading ignores upper and lower case") {
    CHECK(parse<OrderStatus>("Packed") == OrderStatus::packed);
    CHECK(parse<OrderStatus>("SENT") == OrderStatus::sent);
    CHECK(parse<OrderStatus>("send") == std::nullopt);
    CHECK(parse<OrderStatus>("") == std::nullopt);
}

TEST_CASE("the choices for an error message") {
    CHECK(choices<OrderStatus>() == "created, paid, packed or sent");
    CHECK(choices<Mood>() == "good or bad");
    CHECK(choices<Lonely>() == "only");
    CHECK(choices<HttpStatus>() == "ok, created, not_found, teapot or unavailable");
}
